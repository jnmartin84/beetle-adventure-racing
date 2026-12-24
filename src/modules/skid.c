// skid.o: tyre skid marks, up to 32 trails sharing a ring of 160 quad-strip points (skid)
#include "common.h"
#include "kernel.h"

#define ABS(x) ((x) > 0 ? (x) : -(x))

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct SkidPoint {
    /* 0x00 */ Vec3F a; // the two edges of the strip, in world units times 15
    /* 0x0C */ Vec3F b;
    /* 0x18 */ u8 color[4];
    /* 0x1C */ s16 t; // texture coordinate along the trail
    /* 0x1E */ s16 bright;
    /* 0x20 */ struct SkidPoint *next;
    /* 0x24 */ struct SkidPoint *prev;
} SkidPoint; // size = 0x28

typedef struct {
    /* 0x00 */ u8 free;
    /* 0x04 */ f32 time; // of allocation
    /* 0x08 */ f32 intensity;
    /* 0x0C */ SkidPoint node; // list sentinel: node.next is the newest point
    /* 0x34 */ u8 flip; // texture coordinate running backwards
    /* 0x38 */ Vec3F last; // position of the newest point
    /* 0x44 */ Vec3F prev; // position of the previous call
    /* 0x50 */ f32 extent;
} Skid; // size = 0x54

typedef struct {
    void (*unload)(void);
    void (*init)(s32 channel);
    Skid *(*alloc)(void);
    void (*release)(Skid *t);
    s32 (*add)(Skid *t, Vec3F *pos, Vec3F *side, u8 *color, f32 intensity, s16 bright, f32 width);
    s32 *hidden;
} SkidInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
    void *unk08[(0x2C - 0x08) / 4];
    s32 (*unk2C)(s32 ch, f32 x, f32 y, f32 z, f32 radius);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Mtx4F *dst, Mtx4F *src); // dst: the fixed-point Mtx, word aligned here
    void *unk0C[(0x68 - 0x0C) / 4];
    void (*unk68)(Mtx4F *mtx, s32);
    void *unk6C;
    void (*unk70)(void);
} FmtxInterface;

// interface table of uvtex_rom.o (D_80025C20)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(s32 texture, s32, s32 *width, s32 *height, s32);
} TexInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08[(0x14 - 0x08) / 4];
    void (*unk14)(void);
    void (*unk18)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x3C - 0x18) / 4];
    void (*unk3C)(void);
    void *unk40;
    void (*unk44)(f32, f32);
    void (*unk48)(f32 *, f32 *);
    void *unk4C;
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern TexInterface *D_80025C20;
extern DgeoInterface *D_80025C38; // uvdgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern f32 D_80025D6C;            // time in seconds

// strip placement: scale by 1/15 back to world units
Mtx4F D_skid_D00000 = { {
    { 0.06666667f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.06666667f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.06666667f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
} };

static s32 D_skid_B00000;
static s32 D_skid_B00004; // hidden
static SkidPoint D_skid_B00008[160];
static Skid D_skid_B01908[32];
static s32 D_skid_B02388; // next point to use

void func_skid_0010C(void);
void func_skid_00134(s32 channel);
Skid *func_skid_0018C(void);
void func_skid_002CC(Skid *t);
s32 func_skid_002E0(Skid *t, Vec3F *pos, Vec3F *side, u8 *color, f32 intensity, s16 bright, f32 width);
void func_skid_00788(s32 channel);
void func_skid_00968(Skid *t);

void func_skid_00000(SkidInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_skid_0010C;
    iface->init = func_skid_00134;
    iface->alloc = func_skid_0018C;
    iface->release = func_skid_002CC;
    iface->add = func_skid_002E0;
    iface->hidden = &D_skid_B00004;
    uvFtAcquire('UVTX', 0x1B8);
    D_skid_B02388 = 0;
    for (i = 0; i < 32; i++) {
        D_skid_B01908[i].free = TRUE;
        D_skid_B01908[i].time = 0.0f;
        D_skid_B01908[i].intensity = 0.0f;
        D_skid_B01908[i].node.next = NULL;
        D_skid_B01908[i].node.prev = NULL;
        D_skid_B01908[i].flip = 0;
        D_skid_B01908[i].extent = 0.0f;
    }
    for (i = 0; i < 160; i++) {
        D_skid_B00008[i].next = NULL;
        D_skid_B00008[i].prev = NULL;
        D_skid_B00008[i].bright = 0;
    }
}

void func_skid_0010C(void) {
    uvFtRelease('UVTX', 0x1B8);
}

void func_skid_00134(s32 channel) {
    s32 cb;

    D_80025BDC->unk04(channel, 6, &cb, 0);
    D_80025BE0->unk10(cb, func_skid_00788, 0, 0x2E);
}

Skid *func_skid_0018C(void) {
    Skid *best;
    f32 oldest;
    s32 i;

    best = NULL;
    oldest = D_skid_B01908[0].time;
    for (i = 0; i < 32; i++) {
        if (D_skid_B01908[i].time <= oldest && D_skid_B01908[i].free) {
            best = D_skid_B01908 + i;
            oldest = best->time;
        }
    }
    if (best == NULL) {
        return NULL;
    }
    if (best->node.next != NULL) {
        best->node.next->prev = NULL;
    }
    if (best->node.prev != NULL) {
        best->node.prev->next = NULL;
    }
    best->free = FALSE;
    best->time = D_80025D6C;
    best->intensity = 0.0f;
    best->node.next = NULL;
    best->node.prev = NULL;
    best->flip = 0;
    best->extent = 0;
    return best;
}

void func_skid_002CC(Skid *t) {
    t->free = TRUE;
    t->intensity = 0.0f;
}

s32 func_skid_002E0(Skid *t, Vec3F *pos, Vec3F *side, u8 *color, f32 intensity, s16 bright, f32 width) {
    SkidPoint *p;
    SkidPoint *q;
    s32 i;
    s32 k;
    s32 a;
    f32 step;
    s32 w;
    s32 h;
    f32 len;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 unused0; // two unused locals: the ROM frame is 0x78
    f32 unused1;

    if (t == NULL) {
        return 0;
    }
    if (t->node.next != NULL) {
        dx = pos->x - t->prev.x;
        dy = pos->y - t->prev.y;
        dz = pos->z - t->prev.z;
        dist = ABS(dx) + ABS(dy) + ABS(dz);
        if (dist < 0.3f) {
            return 0;
        }
    }
    p = &D_skid_B00008[D_skid_B02388++];
    if (D_skid_B02388 >= 160) {
        D_skid_B02388 = 0;
    }
    if (p->prev != NULL) {
        p->prev->next = NULL;
    }
    if (p->next != NULL) {
        p->next->prev = NULL;
    }
    i = 0;
    do {
        k = D_skid_B02388 + i;
        if (k >= 160) {
            k -= 160;
        }
        q = &D_skid_B00008[k];
        a = (i / 75.0f) * 255.0f;
        if (a < q->color[3]) {
            q->color[3] = a;
        }
        i++;
    } while (i != 75);
    dx = side->x * width;
    dy = side->y * width;
    dz = side->z * width;
    p->a.x = (pos->x + dx) * 15.0f;
    p->a.y = (pos->y + dy) * 15.0f;
    p->a.z = (pos->z + dz) * 15.0f;
    p->b.x = (pos->x - dx) * 15.0f;
    p->b.y = (pos->y - dy) * 15.0f;
    p->b.z = (pos->z - dz) * 15.0f;
    p->color[0] = color[0];
    p->color[1] = color[1];
    p->color[2] = color[2];
    p->color[3] = (s32)(color[3] * intensity);
    p->t = 0;
    p->bright = bright;
    p->prev = &t->node;
    p->next = p->prev->next;
    p->prev->next = p;
    if (p->next == NULL) {
        t->last = *pos;
        t->extent = 0.0f;
    } else {
        p->next->prev = p;
        dx = t->last.x - pos->x;
        dy = t->last.y - pos->y;
        dz = t->last.z - pos->z;
        len = ABS(dx) + ABS(dy) + ABS(dz);
        if (t->extent < len) {
            t->extent = len;
        }
        D_80025C20->unk1C(0x1B8, 1, &w, &h, 0);
        step = dist / 6.0f * h;
        if (!t->flip) {
            if (p->next->t + step > 1024.0f) {
                t->flip = 1;
                step = -step;
            }
        } else {
            if (p->next->t - step < -1024.0f) {
                t->flip = 0;
            }
            step = -step;
        }
        p->t = p->next->t + step;
    }
    t->intensity = intensity;
    t->prev = *pos;
    return 1;
}

void func_skid_00788(s32 channel) {
    Skid *t;
    s32 i;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 r;
    s32 visible; // unused: places cam at 0x50 as in the ROM
    Vec3F cam;
    f32 fogNear;
    f32 fogFar;

    if (D_skid_B00004 == 0) {
        D_80025C44->unk50();
        D_80025C44->unk48(&fogNear, &fogFar);
        D_80025C44->unk3C();
        D_80025C44->unk44(0.0f, 0.0f);
        D_80025C44->unk0C(0x04A80000);
        D_80025C44->unk10(0x100000);
        D_80025C44->unk14(0x1B8);
        for (i = 0; i < 32; i++) {
            t = &D_skid_B01908[i];
            if (t->node.next == NULL || t->node.next->next == NULL) {
                continue;
            }
            D_80025BDC->unk04(channel, 7, &cam, 0);
            r = t->extent;
            r += 1.0f;
            dx = t->last.x - cam.x;
            dy = t->last.y - cam.y;
            dz = t->last.z - cam.z;
            if (D_80025BDC->unk2C(channel, dx, dy, dz, r)) {
                func_skid_00968(t);
            }
        }
        D_80025C44->unk44(fogNear, fogFar);
        D_80025C44->unk54();
    }
}

void func_skid_00968(Skid *t) {
    s32 w;
    s32 h;
    s32 i;
    s32 v[3];
    s32 o[3];
    SkidPoint *p;
    u8 *col;
    s16 c[3];
    Mtx4F mtx;

    o[0] = t->last.x * 15.0f;
    o[1] = t->last.y * 15.0f;
    o[2] = t->last.z * 15.0f;
    D_skid_D00000.m[3][0] = t->last.x;
    D_skid_D00000.m[3][1] = t->last.y;
    D_skid_D00000.m[3][2] = t->last.z;
    D_80025BFC->unk08(&mtx, &D_skid_D00000);
    D_80025BFC->unk68(&mtx, 3);
    D_80025C20->unk1C(0x1B8, 1, &w, &h, 0);
    D_80025C38->unk14();
    for (p = t->node.next; p != NULL; p = p->next) {
        col = p->color;
        v[0] = p->a.x - o[0];
        v[1] = p->a.y - o[1];
        v[2] = p->a.z - o[2];
        if (p->bright) {
            c[0] = col[0] * 0.2;
            if (c[0] >= 0x100) {
                c[0] = 0xFF;
            }
            c[1] = col[1] * 0.2;
            if (c[1] >= 0x100) {
                c[1] = 0xFF;
            }
            c[2] = col[2] * 0.2;
            if (c[2] >= 0x100) {
                c[2] = 0xFF;
            }
            D_80025C38->unk04(v[0], v[1], v[2], 0x800, p->t << 5, (u8)c[0], (u8)c[1], (u8)c[2], col[3]);
        } else {
            D_80025C38->unk04(v[0], v[1], v[2], 0x400, p->t << 5, col[0], col[1], col[2],
                              col[3]);
        }
        v[0] = p->b.x - o[0];
        v[1] = p->b.y - o[1];
        v[2] = p->b.z - o[2];
        if (p->bright) {
            c[0] = col[0] * 2;
            if (c[0] >= 0x100) {
                c[0] = 0xFF;
            }
            c[1] = col[1] * 2;
            if (c[1] >= 0x100) {
                c[1] = 0xFF;
            }
            c[2] = col[2] * 2;
            if (c[2] >= 0x100) {
                c[2] = 0xFF;
            }
            D_80025C38->unk04(v[0], v[1], v[2], 0x400, p->t << 5, (u8)c[0], (u8)c[1], (u8)c[2], col[3]);
        } else {
            D_80025C38->unk04(v[0], v[1], v[2], 0, p->t << 5, col[0], col[1], col[2], col[3]);
        }
    }
    D_80025C38->unk18();
    D_80025BFC->unk70();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SkidInterface *);
} D_skid_D00040 = { 0x18, 0, func_skid_00000 };

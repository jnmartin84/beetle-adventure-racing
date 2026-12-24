// bubble.o: underwater bubble emitters (bubl)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ f32 r;
    /* 0x04 */ f32 g;
    /* 0x08 */ f32 b;
    /* 0x0C */ Vec3F start;
    /* 0x18 */ Vec3F end;
    /* 0x24 */ f32 minSize;
    /* 0x28 */ f32 maxSize;
    /* 0x2C */ f32 width;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ f32 interval;
    /* 0x38 */ Vec3F side;
    /* 0x44 */ f32 next; // time of the next bubble
} Emitter; // size = 0x48

typedef struct {
    /* 0x00 */ s32 obj;
    /* 0x04 */ s32 active;
    /* 0x08 */ Vec3F pos;
    /* 0x14 */ f32 start;
    /* 0x18 */ f32 life;
    /* 0x1C */ f32 size;
    /* 0x20 */ f32 alpha;
    /* 0x24 */ Emitter *emitter;
} Bubble; // size = 0x28

typedef struct {
    void (*f0)(void);
    void (*init)(s32 nEmitters, Emitter *emitters, s32 nBubbles);
    void (*update)(void);
} BubbleInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x7C];
    /* 0x7C */ f32 unk7C; // current time
} GameState;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void (*unk18)(void);
    void (*unk1C)(s32 obj, s32 kind, void (*callback)(Bubble *), void *arg, s32);
    void (*unk20)(void);
    void (*unk24)(s32 obj, s32, Mtx4F *mtx);
    void (*unk28)(void);
    void (*unk2C)(void);
    void (*unk30)(s32 obj, s32);
    void (*unk34)(void);
    void (*unk38)(s32 obj, s32);
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
    void *unk20[(0x30 - 0x20) / 4];
    void (*scale)(Mtx4F *mtx, f32 x, f32 y, f32 z);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*normal)(Vec3F *dst, Vec3F *src);
    void *unk0C[(0x24 - 0xC) / 4];
    void (*cross)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void *unk28[(0x34 - 0x28) / 4];
    void (*sub)(Vec3F *dst, Vec3F *a, Vec3F *b);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
} GmgrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
    void *unk08[(0x2C - 0x8) / 4];
    s32 (*unk2C)(s32 ch, f32 x, f32 y, f32 z, f32);
} ChanInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*unk14)(s16 **out);
} ScrnInterface;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern ScrnInterface *D_80025C88; // scrn.o
extern GameState D_80025CF0;

Vec3F D_bubl_D00000 = { 0.0f, 0.0f, 1.0f };

static s32 D_bubl_B00000;
static s32 D_bubl_B00004;       // number of bubbles
static Bubble *D_bubl_B00008;   // bubbles
static s32 D_bubl_B0000C;       // number of emitters
static Emitter *D_bubl_B00010;  // emitters

void func_bubl_00068(void);
void func_bubl_00070(s32 nEmitters, Emitter *emitters, s32 nBubbles);
void func_bubl_00820(void);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the 'UVMD' tag load before
// the table addresses are completed, which needs the first acquisition to carry a line no later
// than the func_800019A8 call's (the first #line); the second #line restores the real numbering.
void func_bubl_00000(BubbleInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_bubl_00068;
    iface->init = func_bubl_00070;
    iface->update = func_bubl_00820;
#line 140
    uvFtAcquire('UVMD', 0xD);
#line 147
    uvFtAcquire('UVMD', 0xE);
}

void func_bubl_00068(void) {
}

void func_bubl_00070(s32 nEmitters, Emitter *emitters, s32 nBubbles) {
    Vec3F d;
    s32 i;
    Emitter *e;

    D_bubl_B00004 = nBubbles;
    D_bubl_B00008 = _uvMemAllocAlign8(nBubbles * sizeof(Bubble));
    D_bubl_B0000C = nEmitters;
    D_bubl_B00010 = emitters;
    for (i = 0; i < D_bubl_B0000C; i++) {
        e = &D_bubl_B00010[i];
        e->next = 0.0f;
        D_80025C04->sub(&d, &e->end, &e->start);
        D_80025C04->cross(&e->side, &d, &D_bubl_D00000);
        D_80025C04->normal(&e->side, &e->side);
    }
    for (i = 0; i < D_bubl_B00004; i++) {
        D_bubl_B00008[i].obj = D_80025BEC->unk3C();
        D_bubl_B00008[i].active = 0;
    }
}

void func_bubl_0021C(Bubble *b) {
    D_80025C08->unk3C(b->emitter->r, b->emitter->g, b->emitter->b, b->alpha);
}

void func_bubl_00258(Bubble *b) {
    f32 t;
    Mtx4F mtx;

    if (b->start + b->life < D_80025CF0.unk7C) {
        b->active = 0;
        D_80025BEC->unk38(b->obj, 2);
        return;
    }
    t = (D_80025CF0.unk7C - b->start) / b->life;
    if (t > 0.6f) {
        D_80025BEC->unk14(b->obj, 0xE);
        b->alpha = (1.0f - t) * 2.5f;
    }
    t *= b->size;
    D_80025BFC->setIdentity(&mtx);
    D_80025BFC->scale(&mtx, t, t, t);
    mtx.m[3][0] = b->pos.x;
    mtx.m[3][1] = b->pos.y;
    mtx.m[3][2] = b->pos.z;
    D_80025BEC->unk24(b->obj, 0, &mtx);
}

s32 func_bubl_003AC(Vec3F *p) {
    s16 *players[4];
    s32 n;
    s32 i;
    s32 ch;
    s32 ret;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3F pos;

    n = D_80025C88->unk14(players);
    ret = 0;
    for (i = 0; i < n; i++) {
        ch = *players[i];
        D_80025BDC->unk04(ch, 7, &pos, 0);
        dx = p->x - pos.x;
        dy = p->y - pos.y;
        dz = p->z - pos.z;
        ret = D_80025BDC->unk2C(ch, dx, dy, dz, 0.0f);
        if (ret) {
            break;
        }
    }
    return ret;
}

Bubble *func_bubl_004C8(Emitter *e) {
    s32 i;
    Bubble *b;
    Mtx4F mtx;
    f32 side;
    f32 along;
    Vec3F d;

    for (i = 0; i < D_bubl_B00004; i++) {
        b = &D_bubl_B00008[i];
        if (b->active == 0) {
            break;
        }
    }
    if (i >= D_bubl_B00004) {
        return NULL;
    }
    D_80025BFC->setIdentity(&mtx);
    along = D_80025C2C->randF();
    side = (D_80025C2C->randF() - 0.5f) * e->width;
    D_80025C04->sub(&d, &e->end, &e->start);
    mtx.m[3][0] = e->start.x + along * d.x;
    mtx.m[3][1] = e->start.y + along * d.y;
    mtx.m[3][2] = e->start.z + along * d.z;
    mtx.m[3][0] += side * e->side.x;
    mtx.m[3][1] += side * e->side.y;
    b->pos.x = mtx.m[3][0];
    b->pos.y = mtx.m[3][1];
    b->pos.z = mtx.m[3][2];
    if (!func_bubl_003AC(&b->pos)) {
        return NULL;
    }
    D_80025BEC->unk14(b->obj, 0xD);
    D_80025BEC->unk30(b->obj, 2);
    D_80025BEC->unk38(b->obj, 1);
    D_80025BEC->unk1C(b->obj, 4, func_bubl_0021C, b, 0);
    D_80025BFC->scale(&mtx, 0.001f, 0.001f, 0.001f);
    D_80025BEC->unk24(b->obj, 0, &mtx);
    b->active = 1;
    b->start = D_80025CF0.unk7C;
    b->life = 2.0f * D_80025C2C->randF() + 0.5;
    b->size = D_80025C2C->randF() * (e->maxSize - e->minSize) + e->minSize;
    b->emitter = e;
    b->alpha = 1.0f;
    return b;
}

void func_bubl_007A8(Emitter *e) {
    if (e->next < D_80025CF0.unk7C) {
        if (func_bubl_004C8(e) != NULL) {
            e->next = D_80025C2C->randF() * e->interval + D_80025CF0.unk7C;
        }
    }
}

void func_bubl_00820(void) {
    s32 i;
    Bubble *b;

    for (i = 0; i < D_bubl_B0000C; i++) {
        func_bubl_007A8(&D_bubl_B00010[i]);
    }
    for (i = 0; i < D_bubl_B00004; i++) {
        b = &D_bubl_B00008[i];
        if (b->active) {
            func_bubl_00258(b);
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(BubbleInterface *);
    s32 unk8;
} D_bubl_D0000C = { 0xC, 0, func_bubl_00000, 0 };

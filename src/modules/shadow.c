// shadow.o: drop shadows under objects, one textured quad per light, projected onto the ground
// below the object (shad)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ f32 alpha;
    /* 0x04 */ f32 x; // offset of the quad away from the light
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 r;
    /* 0x10 */ f32 g;
    /* 0x14 */ f32 b;
    /* 0x18 */ f32 sx; // stretch
    /* 0x1C */ f32 sy;
} ShadowLayer; // size = 0x20

typedef struct {
    /* 0x00 */ ShadowLayer layers[4];
    /* 0x80 */ s32 count;
    /* 0x84 */ s32 obj; // display object, -1 when unused
    /* 0x88 */ f32 scaleX;
    /* 0x8C */ f32 scaleY;
    /* 0x90 */ Mtx4F mtx; // on the ground below the object
    /* 0xD0 */ f32 height; // of the object above the ground
    /* 0xD4 */ u8 used;
} Shadow; // size = 0xD8

typedef struct {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 type; // 0: ambient
    /* 0x04 */ Vec3F dir;
    /* 0x10 */ u8 pad10[0xC];
    /* 0x1C */ f32 r;
    /* 0x20 */ f32 g;
    /* 0x24 */ f32 b;
    /* 0x28 */ f32 intensity;
} LightSrc;

typedef struct {
    u8 pad0[8];
    s32 obj;
} ShadowOwner;

typedef struct {
    void (*unload)(void);
    Shadow *(*alloc)(ShadowOwner *owner);
    void (*free)(Shadow *s);
    void (*addLight)(Shadow *s, LightSrc *light);
    void (*update)(Shadow *s, LightSrc *light, s32 surface);
    void (*draw)(Shadow *s, s32 channel);
} ShadowInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0xCC];
    /* 0xCC */ s32 unkCC; // shadows enabled
} GameState;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
} ChanInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x28 / 4];
    void (*unk28)(s32 obj, s32, Mtx4F *mtx);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Mtx *dst, Mtx4F *src);
    void (*unk0C)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x30 - 0x10) / 4];
    void (*scale)(Mtx4F *mtx, f32 x, f32 y, f32 z);
    void *unk34[(0x68 - 0x34) / 4];
    void (*unk68)(Mtx *mtx, s32);
    void *unk6C;
    void (*unk70)(void);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x18 / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void *unk1C[(0x24 - 0x1C) / 4];
    void (*cross)(Vec3F *dst, Vec3F *a, Vec3F *b);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
} GmgrInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32, s32, s32, s32);
    void *unk08;
    void (*unk0C)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*unk20)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0xA0 / 4];
    void (*unkA0)(void *, f32 *height, Vec3F *normal, Vec3F *pos, s32 obj, s32 surface, s32, f32);
} IsctInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(Vec3F *normal, Vec3F *v);
} MiscInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern MiscInterface *D_80025C80;  // misc.o
extern GameState D_80025CF0;

// quad corners and texture coordinates
Vec3F D_shad_D00000[4] = {
    { -1100.0f, 2000.0f, 0.0f },
    { 1100.0f, 2000.0f, 0.0f },
    { 1100.0f, -2000.0f, 0.0f },
    { -1100.0f, -2000.0f, 0.0f },
};

f32 D_shad_D00030[4][2] = {
    { 0.0f, 4096.0f },
    { 2048.0f, 4096.0f },
    { 2048.0f, 0.0f },
    { 0.0f, 0.0f },
};

static s32 D_shad_B00000;
static Shadow *D_shad_B00004;

void func_shad_00100(void);
Shadow *func_shad_00108(ShadowOwner *owner);
void func_shad_00168(Shadow *s);
void func_shad_00180(Shadow *s, ShadowLayer *l, LightSrc *light);
void func_shad_00460(Shadow *s, LightSrc *light);
void func_shad_00498(Shadow *s, LightSrc *light, s32 surface);
void func_shad_00750(Shadow *s, s32 channel);

// The ROM issues the texture tag between the third and fourth table stores: the acquisition
// carries the third store's line (see the uvfmtx_rom.o entry).
void func_shad_00000(ShadowInterface *iface) {
    s32 i;
    Shadow *s;

    uvFtSetCurrent(iface);
    iface->draw = func_shad_00750;
    iface->unload = func_shad_00100;
    iface->alloc = func_shad_00108;
    iface->free = func_shad_00168;
    iface->addLight = func_shad_00460;
    iface->update = func_shad_00498;
#line 185
    uvFtAcquire('UVTX', 0x1B5);
#line 192
    D_shad_B00004 = _uvMemAllocAlign8(8 * sizeof(Shadow));
    for (i = 0; i < 8; i++) {
        s = &D_shad_B00004[i];
        s->obj = -1;
        s->used = FALSE;
        s->count = 0;
    }
}

void func_shad_00100(void) {
}

Shadow *func_shad_00108(ShadowOwner *owner) {
    s32 i;
    Shadow *s;

    for (i = 0; i < 8; i++) {
        s = &D_shad_B00004[i];
        if (!s->used) {
            break;
        }
    }
    if (i == 8) {
        return NULL;
    }
    s->obj = owner->obj;
    s->used = TRUE;
    s->height = 0.0f;
    return s;
}

void func_shad_00168(Shadow *s) {
    if (s != NULL) {
        s->obj = -1;
        s->used = FALSE;
    }
}

#define ABS(x) (((x) > 0) ? (x) : -(x))

void func_shad_00180(Shadow *s, ShadowLayer *l, LightSrc *light) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 scale;
    f32 ax;
    f32 ay;

    if (light == NULL) {
        return;
    }
    if (light->intensity <= 0.0f) {
        return;
    }
    l->alpha = light->intensity;
    scale = l->alpha * (light->r + light->g + light->b);
    if (light->type == 0) {
        l->x = 0.0f;
        l->y = 0.0f;
    } else {
        dx = D_80025C04->dot(&light->dir, (Vec3F *)s->mtx.m[0]);
        dy = D_80025C04->dot(&light->dir, (Vec3F *)s->mtx.m[1]);
        dz = D_80025C04->dot(&light->dir, (Vec3F *)s->mtx.m[2]);
        if (dz > 0.1f) {
            l->x = ((-1000.0f * dx) / dz) * (s->height + 0.5f);
            l->y = ((-2000.0f * dy) / dz) * (s->height + 0.5f);
        } else {
            l->alpha = 0.0f;
            return;
        }
    }
    dz = 1.0f; // the source reuses the variable for the stretch limit
    ax = ABS(l->x / 1000.0f);
    ay = ABS(l->y / 2000.0f);
    if (ax > 1.0f) {
        l->sx = ax;
        l->alpha = l->alpha / (ax * dz);
    } else {
        l->sx = 1.0f;
    }
    if (ay > 1.0f) {
        l->sy = ay;
        l->alpha = l->alpha / (ay * dz);
    } else {
        l->sy = 1.0f;
    }
    if (l->x < -1000.0f) {
        l->x = -1000.0f;
    } else if (l->x > 1000.0f) {
        l->x = 1000.0f;
    }
    if (l->y < -2000.0f) {
        l->y = -2000.0f;
    } else if (l->y > 2000.0f) {
        l->y = 2000.0f;
    }
    scale *= 0.03f;
    l->r = (1.0f - light->r) * scale;
    l->g = (1.0f - light->g) * scale;
    l->b = (1.0f - light->b) * scale;
    s->count++;
}

void func_shad_00460(Shadow *s, LightSrc *light) {
    if (D_80025CF0.unkCC) {
        func_shad_00180(s, &s->layers[s->count], light);
    }
}

void func_shad_00498(Shadow *s, LightSrc *light, s32 surface) {
    s32 hit;
    f32 height;
    Vec3F normal;
    Vec3F side;
    Vec3F fwd;

    if (!D_80025CF0.unkCC) {
        return;
    }
    if (s == NULL) {
        return;
    }
    D_80025BEC->unk28(s->obj, 0, &s->mtx);
    if (surface != -1) {
        s->mtx.m[3][2] += 0.35f;
        D_80025C6C->unkA0(&hit, &height, &normal, (Vec3F *)s->mtx.m[3], s->obj, surface, 0xFF, 100.0f);
        s->height = s->mtx.m[3][2] - height;
        s->mtx.m[3][2] = height;
        if (ABS(s->mtx.m[0][2]) > ABS(s->mtx.m[2][2])) {
            D_80025C04->cross(&side, (Vec3F *)s->mtx.m[2], &normal);
            *(Vec3F *)s->mtx.m[0] = *(Vec3F *)s->mtx.m[2];
        } else {
            D_80025C04->cross(&side, (Vec3F *)s->mtx.m[0], &normal);
        }
        D_80025C04->cross(&fwd, (Vec3F *)s->mtx.m[1], &normal);
        s->scaleX = side.x * side.x + side.y * side.y + side.z * side.z;
        s->scaleY = fwd.x * fwd.x + fwd.y * fwd.y + fwd.z * fwd.z;
        if (s->scaleX < 0.4f) {
            s->scaleX = 0.4f;
        } else if (s->scaleX > 1.0f) {
            s->scaleX = 1.0f;
        }
        if (s->scaleY < 0.4f) {
            s->scaleY = 0.4f;
        } else if (s->scaleY > 1.0f) {
            s->scaleY = 1.0f;
        }
        D_80025C80->unk18(&normal, (Vec3F *)s->mtx.m[0]);
    } else {
        s->scaleX = 1.0f;
        s->scaleY = 1.0f;
        s->height = 0.0f;
    }
    s->count = 0;
    func_shad_00180(s, s->layers, light);
}

void func_shad_00750(Shadow *s, s32 channel) {
    s32 i;
    ShadowLayer *l;
    f32 alpha;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3F cam;
    Mtx4F m;
    Mtx mtx;
    s32 k;

    if (!D_80025CF0.unkCC) {
        return;
    }
    D_80025C44->unk50();
    for (i = 0; i < s->count; i++) {
        l = s->layers + i;
        alpha = 1.0f - s->height / 20.0f;
        if (alpha < 0.0f) {
            alpha = 0.0f;
        } else if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        alpha *= l->alpha;
        if (alpha < 0.05f) {
            continue;
        }
        {
            D_80025BFC->unk0C(&m, &s->mtx);
            // a folded constant expression: 0.00085f is one unit in the last place lower (0.0085f /
            // 10.0f and 0.017f / 20.0f fold to the same value)
            D_80025BFC->scale(&m, 0.017f * 0.05f, 0.017f * 0.05f, 0.017f * 0.05f);
            D_80025BDC->unk04(channel, 7, &cam, 0);
            dx = (m.m[3][0] - cam.x) * 0.15f;
            dy = (m.m[3][1] - cam.y) * 0.15f;
            dz = (m.m[3][2] - cam.z) * 0.15f;
            m.m[3][0] -= dx;
            m.m[3][1] -= dy;
            m.m[3][2] -= dz;
            D_80025C44->unk14(0x1B5);
            D_80025C44->unk0C(0xA00000);
            D_80025C44->unk10(0xBF5E0000);
            D_80025BFC->unk08(&mtx, &m);
            D_80025BFC->unk68(&mtx, 3);
            D_80025C08->unk3C(l->r, l->g, l->b, alpha);
            D_80025C38->unk0C();
            for (k = 0; k < 4; k++) {
                D_80025C38->unk04((D_shad_D00000[k].x + l->x) * s->scaleX * l->sx,
                                  (D_shad_D00000[k].y + l->y) * s->scaleY * l->sy, D_shad_D00000[k].z,
                                  D_shad_D00030[k][0], D_shad_D00030[k][1], 0, 0, 0, 0);
            }
            D_80025C38->unk20();
            D_80025BFC->unk70();
        }
    }
    D_80025C44->unk54();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ShadowInterface *);
} D_shad_D00050 = { 0x18, 0, func_shad_00000 };

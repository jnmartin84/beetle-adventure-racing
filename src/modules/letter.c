// letter.o: collectable letters (lttr), a sibling of powerup.o
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    void (*unload)(void);
    void (*spawn)(s32 type, Vec3F *pos);
    void *(*getType)(s32 type);
} LetterInterface;

typedef struct {
    s32 model;
    s32 texture;
    f32 r;
    f32 g;
    f32 b;
} LetterType; // size = 0x14

typedef struct {
    u8 active;
    s32 obj; // display object, -1 when unused
    u8 type;
    u8 unk9;
    f32 unkC;
    Vec3F pos;
    f32 unk1C;
    f32 unk20;
} Letter; // size = 0x24

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void (*unk18)(void);
    void (*unk1C)(s32 obj, s32 kind, void (*callback)(Letter *), void *arg, s32);
    void (*unk20)(void);
    void (*unk24)(s32 obj, s32, Mtx4F *mtx);
    void (*unk28)(void);
    void (*unk2C)(void);
    void (*unk30)(s32 obj, s32);
    void (*unk34)(void);
    void (*unk38)(s32 obj, s32);
    s32 (*unk3C)(void);
    void (*unk40)(s32 obj);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x1C / 4];
    void (*copy)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
} GmgrInterface;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void uvFtRelease(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void *addr);

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o

static s32 D_lttr_B00000;
static Letter *D_lttr_B00004;
static u8 D_lttr_B00008[0x10];
static s32 D_lttr_B00018;
static s32 D_lttr_B0001C;

LetterType D_lttr_D00000[6] = {
    { 0x101, 0x3E8, 0.75f, 0.0f, 0.0f },
    { 0x102, 0x3E9, 0.0f, 0.75f, 0.0f },
    { 0x102, 0x3E9, 0.0f, 0.0f, 0.75f },
    { 0x104, 0x3FE, 0.75f, 0.75f, 0.0f },
    { 0x103, 0x3FC, 0.75f, 0.0f, 0.75f },
    { 0x102, 0x3E9, 0.0f, 0.75f, 0.75f },
};

void func_lttr_00140(void);
void func_lttr_00230(s32 type, Vec3F *pos);
LetterType *func_lttr_003E8(s32 type);
void func_lttr_00420(Letter *p);

void func_lttr_00000(LetterInterface *iface) {
    s32 i;
    Letter *p;

    func_800019A8(iface);
    iface->unload = func_lttr_00140;
    iface->spawn = func_lttr_00230;
    iface->getType = func_lttr_003E8;
    uvFtAcquire('UVMD', 0x101);
    uvFtAcquire('UVMD', 0x102);
    uvFtAcquire('UVMD', 0x104);
    uvFtAcquire('UVMD', 0x103);
    uvFtAcquire('UVTX', 0x3E8);
    uvFtAcquire('UVTX', 0x3E9);
    uvFtAcquire('UVTX', 0x3FE);
    uvFtAcquire('UVTX', 0x3FC);
    D_lttr_B00004 = _uvMemAllocAlign8(20 * sizeof(Letter));
    for (i = 0; i < 20; i++) {
        p = &D_lttr_B00004[i];
        p->obj = -1;
        p->active = 0;
    }
    D_lttr_B00018 = 0;
}

void func_lttr_00140(void) {
    s32 i;

    for (i = 0; i < 20; i++) {
        if (D_lttr_B00004[i].obj >= 0) {
            D_80025BEC->unk40(D_lttr_B00004[i].obj);
        }
    }
    _uvMemFree(D_lttr_B00004);
    uvFtRelease('UVMD', 0x101);
    uvFtRelease('UVMD', 0x102);
    uvFtRelease('UVMD', 0x104);
    uvFtRelease('UVMD', 0x103);
    uvFtRelease('UVTX', 0x3E8);
    uvFtRelease('UVTX', 0x3E9);
    uvFtRelease('UVTX', 0x3FE);
    uvFtRelease('UVTX', 0x3FC);
}

void func_lttr_00230(s32 type, Vec3F *pos) {
    s32 i;
    Letter *p;
    s32 pad;
    Mtx4F mtx;

    if (type < 0 || type >= 6) {
        return;
    }
    for (i = 0; i < 20; i++) {
        p = &D_lttr_B00004[i];
        if (p->active == 0) {
            break;
        }
    }
    if (i == 20) {
        return;
    }
    p->obj = D_80025BEC->unk3C();
    if (p->obj < 0) {
        return;
    }
    p->active = 1;
    p->type = type;
    p->unk9 = 1;
    p->unkC = 0.0f;
    p->unk1C = 0.0f;
    p->unk20 = 1.0f;
    D_80025C04->copy(&p->pos, pos);
    D_80025BEC->unk14(p->obj, D_lttr_D00000[type].model);
    D_80025BEC->unk1C(p->obj, 4, func_lttr_00420, p, 0);
    D_80025BEC->unk30(p->obj, 2);
    D_80025BEC->unk38(p->obj, 1);
    D_80025BFC->setIdentity(&mtx);
    mtx.m[3][0] = pos->x;
    mtx.m[3][1] = pos->y;
    mtx.m[3][2] = pos->z;
    D_80025BEC->unk24(p->obj, 0, &mtx);
}

LetterType *func_lttr_003E8(s32 type) {
    if (type < 0 || type >= 6) {
        return &D_lttr_D00000[0];
    }
    return &D_lttr_D00000[type];
}

void func_lttr_00420(Letter *p) {
    D_80025C08->unk3C(D_lttr_D00000[p->type].r, D_lttr_D00000[p->type].g, D_lttr_D00000[p->type].b, p->unk20);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(LetterInterface *);
} D_lttr_D00078 = { 0xC, 0, func_lttr_00000 };

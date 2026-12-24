// powerup.o: battle-mode power-up pickups (pwup)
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
} PowerupInterface;

typedef struct {
    s32 model;
    s16 unk4;
    s16 unk6;
    f32 r;
    f32 g;
    f32 b;
} PowerupType; // size = 0x14

typedef struct {
    u8 active;
    s32 obj; // display object, -1 when unused
    s16 type;
    u8 unkA;
    f32 unkC;
    Vec3F pos;
    f32 unk1C;
    f32 unk20;
} Powerup; // size = 0x24

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void (*unk18)(void);
    void (*unk1C)(s32 obj, s32 kind, void (*callback)(Powerup *), void *arg, s32);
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
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o

static s32 D_pwup_B00000;
static Powerup *D_pwup_B00004;
static u8 D_pwup_B00008[0x10];
static s32 D_pwup_B00018;
static s32 D_pwup_B0001C;

PowerupType D_pwup_D00000[13] = {
    { 0x34, 0, 0, 1.0f, 0.0f, 0.0f },
    { 0x34, 0, 1, 0.0f, 1.0f, 0.0f },
    { 0x34, 0, 2, 0.0f, 0.0f, 1.0f },
    { 0x34, 1, 0, 1.0f, 1.0f, 0.0f },
    { 0x34, 1, 1, 0.0f, 1.0f, 1.0f },
    { 0x34, 0, 3, 1.0f, 0.0f, 1.0f },
    { 0x34, 1, 2, 1.0f, 1.0f, 1.0f },
    { 0x34, 1, 3, 1.0f, 1.0f, 1.0f },
    { 0x34, 0, 4, 1.0f, 1.0f, 1.0f },
    { 0x34, 2, 0, 1.0f, 1.0f, 1.0f },
    { 0x34, 2, 1, 1.0f, 1.0f, 1.0f },
    { 0x34, 2, 2, 1.0f, 1.0f, 1.0f },
    { 0x34, 2, 3, 1.0f, 1.0f, 1.0f },
};

void func_pwup_000F0(void);
void func_pwup_00180(s32 type, Vec3F *pos);
PowerupType *func_pwup_00330(s32 type);
void func_pwup_00368(Powerup *p);

void func_pwup_00000(PowerupInterface *iface) {
    s32 i;
    Powerup *p;

    func_800019A8(iface);
    iface->unload = func_pwup_000F0;
    iface->spawn = func_pwup_00180;
    iface->getType = func_pwup_00330;
    D_pwup_B00004 = _uvMemAllocAlign8(30 * sizeof(Powerup));
    D_pwup_B00018 = 0;
    for (i = 0; i < 30; i++) {
        p = &D_pwup_B00004[i];
        p->active = 0;
        p->obj = -1;
    }
    uvFtAcquire('UVMD', 0x34);
}

void func_pwup_000F0(void) {
    s32 i;

    for (i = 0; i < 30; i++) {
        if (D_pwup_B00004[i].obj >= 0) {
            D_80025BEC->unk40(D_pwup_B00004[i].obj);
        }
    }
    _uvMemFree(D_pwup_B00004);
    uvFtRelease('UVMD', 0x34);
}

void func_pwup_00180(s32 type, Vec3F *pos) {
    Mtx4F mtx;
    s32 i;
    Powerup *p;

    if (type < 0 || type >= 13) {
        return;
    }
    for (i = 0; i < 30; i++) {
        p = &D_pwup_B00004[i];
        if (p->active == 0) {
            break;
        }
    }
    if (i == 30) {
        return;
    }
    p->obj = D_80025BEC->unk3C();
    if (p->obj < 0) {
        return;
    }
    D_80025BEC->unk14(p->obj, D_pwup_D00000[type].model);
    D_80025BEC->unk1C(p->obj, 4, func_pwup_00368, p, 0);
    D_80025BEC->unk30(p->obj, 2);
    D_80025BEC->unk38(p->obj, 1);
    D_80025BFC->setIdentity(&mtx);
    mtx.m[3][0] = pos->x;
    mtx.m[3][1] = pos->y;
    mtx.m[3][2] = pos->z;
    D_80025BEC->unk24(p->obj, 0, &mtx);
    p->active = 1;
    p->type = type;
    p->unkA = 1;
    p->unkC = 0.0f;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->unk1C = 0.0f;
    p->unk20 = 1.0f;
}

PowerupType *func_pwup_00330(s32 type) {
    if (type < 0 || type >= 13) {
        return &D_pwup_D00000[0];
    }
    return &D_pwup_D00000[type];
}

void func_pwup_00368(Powerup *p) {
    D_80025C08->unk3C(D_pwup_D00000[p->type].r, D_pwup_D00000[p->type].g, D_pwup_D00000[p->type].b, p->unk20);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(PowerupInterface *);
} D_pwup_D00104 = { 0xC, 0, func_pwup_00000 };

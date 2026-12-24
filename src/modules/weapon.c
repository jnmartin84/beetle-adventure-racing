// weapon.o: battle-mode weapons (wpon)
#include "common.h"

typedef struct {
    void (*unload)(void);
} WeaponInterface;

typedef struct {
    s32 obj; // display object, -1 when unused
    u8 unk4;
    f32 unk8;
    u8 padC[0x14 - 0xC];
    s32 unk14;
    u8 pad18[0x24 - 0x18];
} Weapon; // size = 0x24

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x40 / 4];
    void (*unk40)(s32);
} DobjInterface;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void uvFtRelease(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void *addr);

extern DobjInterface *D_80025BEC; // uvdobj_rom.o

static s32 D_wpon_B00000;
static Weapon *D_wpon_B00004;
static u8 D_wpon_B00008[0x10];
static s32 D_wpon_B00018;
static s32 D_wpon_B0001C;

void func_wpon_000E0(void);

void func_wpon_00000(WeaponInterface *iface) {
    s32 i;
    Weapon *w;

    func_800019A8(iface);
    iface->unload = func_wpon_000E0;
    D_wpon_B00004 = _uvMemAllocAlign8(12 * sizeof(Weapon));
    D_wpon_B00018 = 0;
    for (i = 0; i < 12; i++) {
        w = &D_wpon_B00004[i];
        w->obj = -1;
        w->unk4 = 0;
        w->unk8 = 0.0f;
        w->unk14 = 0;
    }
    uvFtAcquire('UVMD', 4);
}

void func_wpon_000E0(void) {
    s32 i;
    Weapon *w;

    for (i = 0; i < 12; i++) {
        w = &D_wpon_B00004[i];
        if (w->obj >= 0) {
            D_80025BEC->unk40(w->obj);
        }
    }
    _uvMemFree(D_wpon_B00004);
    uvFtRelease('UVMD', 4);
}

struct {
    s32 unk0;
    void (*entry)(WeaponInterface *);
    s32 unk8;
    s32 unkC;
} D_wpon_D00000 = { 0x40000, func_wpon_00000, 0, 0 };

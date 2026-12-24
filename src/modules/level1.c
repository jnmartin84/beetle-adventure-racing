#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Level1Interface;

extern void func_800019A8(void *iface);

static void func_lev1_0003C(void);
static void func_lev1_00044(void);

void func_lev1_00000(Level1Interface *iface) {
    func_800019A8(iface);
    iface->f0 = func_lev1_0003C;
    iface->f1 = func_lev1_00044;
}

static void func_lev1_0003C(void) {
}

static void func_lev1_00044(void) {
}

struct {
    s32 unk0;
    void (*entry)(Level1Interface *);
    s32 unk8;
    s32 unkC;
} D_lev1_D00000 = { 0x80000, func_lev1_00000, 0, 0 };

static u8 D_lev1_B00000[0x10];

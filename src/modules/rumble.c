// rumble.o: controller rumble effects (rumb)
#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*add)(s32 port, f32 level, f32 strength, f32 duration);
    void (*update)(void);
} RumbleInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x80];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ s16 unk84;
    /* 0x0086 */ s16 unk86;
    /* 0x0088 */ u8 pad88[0x10];
    /* 0x0098 */ u8 unk98[4]; // rumble enabled per controller
    /* 0x009C */ s16 unk9C;
    /* 0x009E */ u8 pad9E[0x6];
    /* 0x00A4 */ s32 unkA4; // current game mode
    /* 0x00A8 */ u8 padA8[0x6E9C - 0xA8];
    /* 0x6E9C */ s32 unk6E9C;
} GameState;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0x60 / 4];
    void (*unk60)(s32 port);
    void (*unk64)(s32 port);
    void (*unk68)(s32 port);
} ContInterface;

extern void func_800019A8(void *iface);

extern ContInterface *D_80025BE8; // uvcont_rom.o
extern GameState D_80025CF0;

// motor on/off pattern per level, twelve frames long
u8 D_rumb_D00000[8][12] = {
    { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    { 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0 },
    { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0 },
    { 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0 },
    { 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0 },
    { 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 },
    { 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0 },
    { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 },
};

static u8 D_rumb_B00000[8];
static f32 D_rumb_B00008[4][8]; // strength per port and level
static f32 D_rumb_B00088[4][8]; // remaining time per port and level
static s32 D_rumb_B00108[4];
static u8 D_rumb_B00118[4]; // pattern frame per port

void func_rumb_00048(void);
void func_rumb_00050(s32 port, f32 level, f32 strength, f32 duration);
void func_rumb_00138(void);

void func_rumb_00000(RumbleInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_rumb_00048;
    iface->add = func_rumb_00050;
    iface->update = func_rumb_00138;
}

void func_rumb_00048(void) {
}

void func_rumb_00050(s32 port, f32 level, f32 strength, f32 duration) {
    s32 idx;
    f32 cur;

    level *= 7.0f;
    idx = level;
    if (idx < 0) {
        idx = 0;
    } else if (idx >= 8) {
        idx = 7;
    }
    cur = D_rumb_B00008[port][idx];
    if (cur > 0.0f) {
        if (D_rumb_B00088[port][idx] < duration) {
            D_rumb_B00088[port][idx] = D_rumb_B00088[port][idx];
        } else {
            D_rumb_B00088[port][idx] = duration;
        }
    } else {
        D_rumb_B00088[port][idx] = duration;
    }
    if (strength < cur) {
        D_rumb_B00008[port][idx] = cur;
    } else {
        D_rumb_B00008[port][idx] = strength;
    }
}

void func_rumb_00138(void) {
    s32 i;
    s32 j;
    s32 k;
    s32 off;

    for (i = 0; i < 4; i++) {
        D_rumb_B00108[i]--;
    }
    off = D_80025CF0.unk86 != 0 || D_80025CF0.unk6E9C != 0 || D_80025CF0.unk9C != 0 ||
          (D_80025CF0.unkA4 != 5 && D_80025CF0.unkA4 != 6);
    for (i = 0; i < 4; i++) {
        if (off || D_80025CF0.unk98[i] == 0) {
            for (j = 0; j < 8; j++) {
                D_rumb_B00008[i][j] = 0.0f;
                D_rumb_B00088[i][j] = 0.0f;
            }
            D_80025BE8->unk64(i);
            if (D_rumb_B00108[i] < 0) {
                D_80025BE8->unk68(i);
                D_rumb_B00108[i] = 30;
            }
            continue;
        }
        D_rumb_B00118[i] = (D_rumb_B00118[i] + 1) % 12;
        k = 0;
        for (j = 0; j < 8; j++) {
            D_rumb_B00088[i][j] -= D_80025CF0.unk80;
            if (D_rumb_B00088[i][j] < 0.0f) {
                D_rumb_B00008[i][j] -= D_80025CF0.unk80;
            }
            if (D_rumb_B00008[i][j] > 0.0f && D_rumb_B00088[i][j] < 0.0f) {
                k = j;
            }
        }
        if (D_rumb_D00000[k][D_rumb_B00118[i]]) {
            D_80025BE8->unk60(i);
        } else {
            D_80025BE8->unk64(i);
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(RumbleInterface *);
    s32 unk8;
} D_rumb_D00060 = { 0xC, 0, func_rumb_00000, 0 };

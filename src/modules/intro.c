// intro.o: attract-mode intro: a camera flies each track in turn until a button is pressed (intr)
#include "common.h"
#include "kernel.h"

typedef struct {
    s32 buttons[9];
} ButtonMap; // size = 0x24

typedef struct {
    u8 pad0[0x118];
    s32 unk118;
} CarObj;

typedef struct {
    u8 pad0[0x404];
    s32 unk404;
    s32 unk408;
} CarAnim;

typedef struct {
    u8 pad0[0x140];
    s32 mode;
} Camera;

typedef struct {
    CarObj *obj;
    CarAnim *anim;
    u8 pad8[0xC - 0x8];
    Camera *cam;
} Player;

typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8; // next game state
    /* 0x000C */ u8 padC[0x14 - 0xC];
    /* 0x0014 */ s32 unk14; // track
    /* 0x0018 */ s32 unk18;
    /* 0x001C */ u8 pad1C[0x28 - 0x1C];
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x44 - 0x2C];
    /* 0x0044 */ s32 unk44;
    /* 0x0048 */ u8 pad48[0x80 - 0x48];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x90 - 0x84];
    /* 0x0090 */ s32 unk90;
    /* 0x0094 */ u8 pad94[0x9C - 0x94];
    /* 0x009C */ s16 unk9C;
    /* 0x009E */ u8 pad9E[0xA0 - 0x9E];
    /* 0x00A0 */ s32 unkA0;
    /* 0x00A4 */ u8 padA4[0x7050 - 0xA4];
    /* 0x7050 */ s32 unk7050[2];
} GameState;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} IntroInterface;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00;
    Player *(*create)(s32 port);
    void (*update)(Player *p);
    void (*unk0C)(Player *p);
} PlyrInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(CarObj *obj, s32);
    void *unk0C[(0x14 - 0xC) / 4];
    void (*unk14)(CarObj *obj, f32 speed);
    void *unk18[(0x48 - 0x18) / 4];
    void (*unk48)(s32);
    void (*unk4C)(void);
} MotnInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(CarAnim *anim);
} CaraInterface;

// interface table of uvaudiomgr_rom.o (AMGR)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(f32);
} AmgrInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(void);
} MidiInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x4C / 4];
    void (*unk4C)(s32 model, s32 (*callback)(void *, s32, s32, s32 *));
} ModlInterface;

// interface table of uvsprt_rom.o (SPRT)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void *unk08[(0x10 - 0x8) / 4];
    void (*unk10)(s32 sprite);
    s32 (*unk14)(s32 sprite);
    void *unk18;
    void (*unk1C)(s32 sprite, ...);
} SprtInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32, f32);
    void *unk10[(0x120 - 0x10) / 4];
    void (*unk120)(s32);
    void (*unk124)(s32);
    void (*unk128)(s32, s32, f32);
} UdynInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 parent, s32 win);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32 win, char *title);
} GuiInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18[(0x1C - 0x18) / 4];
    void (*unk1C)(void (*callback)(void));
    void *unk20[(0x28 - 0x20) / 4];
    s32 unk28;
} GguiInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x34 / 4];
    void (*unk34)(s32);
    void (*unk38)(s32);
    void (*unk3C)(s32);
} SndInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32);
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 layout, Camera **cams);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(void);
    void *unk14[(0x20 - 0x14) / 4];
    s32 (*unk20)(s32 port);
    void *unk24[(0x34 - 0x24) / 4];
    void (*unk34)(s32 win);
    void (*unk38)(void *);
    void (*unk3C)(void *);
} RplyInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 win);
} AimdInterface;

extern AmgrInterface *D_80025BD8; // uvaudiomgr_rom.o
extern MidiInterface *D_80025BE4; // uvcmidi_rom.o
extern ModlInterface *D_80025C10; // uvmodel_rom.o
extern SprtInterface *D_80025C14; // uvsprt_rom.o
extern UdynInterface *D_80025C54; // uvdyn_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern SndInterface *D_80025C78;  // snd.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern RplyInterface *D_80025C90; // replay.o
extern AimdInterface *D_80025CAC; // ai.o
extern GameState D_80025CF0;
extern u8 D_80025E80[];
extern ButtonMap D_8002CCB0[2];

static s32 D_intr_B00000;
static PlyrInterface *D_intr_B00004;
static MotnInterface *D_intr_B00008;
static CaraInterface *D_intr_B0000C;
static struct {
    Player *player;
    s32 saved28; // D_80025CF0.unk28 while the intro runs
    s32 sprites[2];
} D_intr_B00010;
static s32 D_intr_B00020[2];
static ButtonMap D_intr_B00028[2];

u8 D_intr_D00000 = 0;

f32 D_intr_D00004[6] = { 8.0f, 12.1f, 12.1f, 12.1f, 12.1f, 16.7f };

s32 D_intr_D0001C[6] = { 0x1B, 0x1E, 0x20, 0x1D, 0x1C, 0x1F };

u8 D_intr_D00034[6] = { 1, 9, 4, 8, 10, 7 };

u8 D_intr_D0003C[6] = { 2, 16, 13, 0, 1, 10 };

u16 D_intr_D00044[6] = { 11, 12, 14, 12, 13, 15 };

s32 D_intr_D00050[6][2] = {
    { 0x46, 0x45 }, { 0x48, 0x47 }, { 0x4A, 0x49 }, { 0x4E, 0x4D }, { 0x50, 0x4F }, { 0x4C, 0x4B },
};

ButtonMap D_intr_D00080 = { { 0x8000, 0x4000, 4, 0x10, 0x2000, 1, 0x20, 8, 2 } };

void func_intr_004F0(void);
void func_intr_005CC(void);
void func_intr_00820(void);
void func_intr_0087C(void);
s32 func_intr_00960(void *obj, s32 arg1, s32 arg2, s32 *arg3);

void func_intr_00000(IntroInterface *iface) {
    Camera *cams[4];
    s32 i;
    s32 x;
    s32 pad[2];

    uvFtSetCurrent(iface);
    iface->unload = func_intr_004F0;
    iface->update = func_intr_005CC;
    iface->draw = func_intr_00820;
    D_intr_B00010.saved28 = D_80025CF0.unk28;
    D_80025CF0.unk28 = 0;
    for (i = 0; i != 2; i++) {
        D_intr_B00028[i] = D_8002CCB0[i];
        D_intr_B00020[i] = D_80025CF0.unk7050[i];
        D_8002CCB0[i] = D_intr_D00080;
        D_80025CF0.unk7050[i] = 0;
    }
    D_intr_B00004 = uvModuleGet('plyr');
    D_intr_B00008 = uvModuleGet('motn');
    D_intr_B0000C = uvModuleGetLoaded('cara');
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk128(D_80025CF0.unk90, 0, 1.0f);
    }
    D_intr_B00010.player = D_intr_B00004->create(0);
    cams[0] = D_intr_B00010.player->cam;
    D_80025C88->setup(6, cams);
    D_intr_B00010.player->cam->mode = 3;
    D_intr_B00010.player->anim->unk408 = D_intr_D00034[D_80025CF0.unk14];
    D_intr_B00010.player->anim->unk404 = D_intr_D0003C[D_80025CF0.unk14];
    D_intr_B00010.player->obj->unk118 = 1;
    D_intr_B00008->unk08(D_intr_B00010.player->obj, 10);
    D_intr_B00008->unk14(D_intr_B00010.player->obj, 53.6448f);
    D_intr_B0000C->unk08(D_intr_B00010.player->anim);
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk120(D_80025CF0.unk90);
    }
    for (i = 0; i < 2; i++) {
        uvFtAcquire('UVBT', D_intr_D00050[D_80025CF0.unk14][i]);
        D_intr_B00010.sprites[i] = D_80025C14->unk04();
        D_80025C14->unk1C(D_intr_B00010.sprites[i], 9, D_intr_D00050[D_80025CF0.unk14][i], 3, 1, 11, 1, 12, 0, 6, 0, 0);
    }
    x = 160 - D_80025C14->unk14(D_intr_B00010.sprites[0]) / 2;
    D_80025C14->unk1C(D_intr_B00010.sprites[0], 2, x, 100, 0);
    D_80025C14->unk1C(D_intr_B00010.sprites[1], 2, x, 100, 0);
    uvFtAcquire('UVMD', 0x116);
    D_80025C10->unk4C(0x116, func_intr_00960);
    D_80025C74->unk1C(func_intr_0087C);
    D_80025C74->unk10(0);
    D_80025C90->unk10();
    if (D_80025CF0.unkA0 == 0) {
        D_80025C90->unk3C(D_80025E80);
        D_80025CF0.unk9C = 1;
    }
    uvClkReset(1);
    D_80025C78->unk3C(D_80025CF0.unk18);
    D_80025BE4->unk2C();
    D_80025C78->unk34(D_intr_D00044[D_80025CF0.unk14]);
    D_80025C78->unk38(0);
}

void func_intr_004F0(void) {
    s32 i;

    D_80025CF0.unk28 = D_intr_B00010.saved28;
    if (D_80025CF0.unk8 != 2) {
        D_80025CF0.unk44 = D_80025C84->unk04(0);
        D_80025CF0.unk14 = 0;
        D_80025CF0.unkA0 = 0;
        D_80025CF0.unk9C = 0;
    }
    for (i = 0; i < 2; i++) {
        D_8002CCB0[i] = D_intr_B00028[i];
        D_80025CF0.unk7050[i] = D_intr_B00020[i];
    }
}

void func_intr_005CC(void) {
    s32 buttons;
    f32 remaining;

    buttons = D_80025C90->unk20(0);
    remaining = D_intr_D00004[D_80025CF0.unk14] - uvClkGetSec(1);
    if (((buttons & 0x1000) || (buttons & 0x8000)) && D_80025CF0.unkA0 == 0) {
        D_80025CF0.unk8 = 14;
    } else if (D_80025CF0.unkA0 != 0 && remaining < -2.0f) {
        D_80025C90->unk38(D_80025E80);
        D_80025CF0.unk14++;
        if (D_80025CF0.unk14 >= 6) {
            D_80025CF0.unk8 = 14;
        } else {
            D_80025CF0.unk8 = 2;
            D_80025CF0.unk44 = D_intr_D0001C[D_80025CF0.unk14];
        }
        return;
    } else if (remaining < 0.0f && D_80025CF0.unkA0 == 0) {
        D_80025CF0.unk14++;
        if (D_80025CF0.unk14 >= 6) {
            D_80025CF0.unk8 = 14;
        } else {
            D_80025CF0.unk8 = 2;
            D_80025CF0.unk44 = D_intr_D0001C[D_80025CF0.unk14];
        }
        return;
    } else if (remaining < 0.7f && D_80025CF0.unkA0 == 0) {
        D_intr_D00000 = 1;
        return;
    }
    D_intr_B00004->update(D_intr_B00010.player);
    D_80025BD8->unk14(0.0f);
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk0C(0, D_80025CF0.unk80);
        D_80025C54->unk124(D_80025CF0.unk90);
    }
    D_intr_B00008->unk4C();
    D_intr_B00004->unk0C(D_intr_B00010.player);
}

void func_intr_00820(void) {
    if (D_intr_D00000) {
        D_80025C14->unk10(D_intr_B00010.sprites[0]);
        D_80025C14->unk10(D_intr_B00010.sprites[1]);
    }
}

void func_intr_0087C(void) {
    s32 parent;
    s32 win;

    parent = D_80025C74->unk28 + 0x10;
    D_80025C74->unk14();
    win = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(win, "intro");
    D_80025C64->unk08(parent, win);
    D_80025C90->unk34(win);
    if (D_80025CAC != NULL) {
        D_80025CAC->unk14(win);
    }
}

s32 func_intr_00960(void *obj, s32 arg1, s32 arg2, s32 *arg3) {
    if (arg3 == NULL) {
        return 1;
    }
    if (((s32 *)obj)[0x34 / 4] == 0x116) {
        D_intr_B00008->unk48(*arg3);
    }
    return 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(IntroInterface *);
} D_intr_D000A4 = { 0xC, 0, func_intr_00000 };

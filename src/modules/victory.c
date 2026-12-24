// victory.o: the circuit victory scene: two cars on a turntable under an orbiting camera, with
// fanfares and a fade-out when the player presses a button (vict)
#include "common.h"
#include "kernel.h"

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

// camera placement and podium animation of one circuit
typedef struct {
    /* 0x00 */ s32 anim;
    /* 0x04 */ f32 animSpeed;
    /* 0x08 */ f32 az;
    /* 0x0C */ f32 el;
    /* 0x10 */ f32 roll;
    /* 0x14 */ f32 rad;
    /* 0x18 */ f32 tgtx;
    /* 0x1C */ f32 tgty;
    /* 0x20 */ f32 tgtz;
} VictoryCam; // size = 0x24

typedef struct {
    /* 0x000 */ u8 pad0[0x220];
    /* 0x220 */ s32 unk220;
} Camera;

typedef struct {
    /* 0x00 */ Camera *cam;
    /* 0x04 */ s32 cars[2];
    /* 0x0C */ s32 turntable;
    /* 0x10 */ s32 podium;
    /* 0x14 */ f32 angle;
    /* 0x18 */ f32 animTime;
} Victory; // size = 0x1C

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} VictoryInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8; // next game mode
    /* 0x000C */ s32 unkC;
    /* 0x0010 */ u8 pad10[0x80 - 0x10];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x138 - 0x84];
    /* 0x0138 */ s16 unk138;
    /* 0x013A */ s16 unk13A;
    /* 0x013C */ u8 pad13C[0x174 - 0x13C];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178[0x180 - 0x178];
    /* 0x0180 */ s32 unk180; // circuit
} GameState;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32 obj, s32, Mtx4F *mtx);
    void *unk28[(0x3C - 0x28) / 4];
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x5C / 4];
    void (*unk5C)(u8 voice);
} EmitInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32, s32, s32);
} UenvInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *mtx);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *mtx, f32 angle, s32 axis);
    void (*translate)(Mtx4F *mtx, f32 x, f32 y, f32 z);
} FmtxInterface;

// interface table of uvjanim_rom.o (JANM)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 obj, s32 anim, f32 t);
} JanmInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
} GeomInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void (*unk14)(s32);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*unk5C)(s32, s32, s32, s32, f32, f32, f32, f32);
} StatInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32, char *);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
} GuiInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*)(void));
    void *unk20[(0x28 - 0x20) / 4];
    u8 *unk28;
} GguiInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(SoundHandle *h, s32 sound, s32 vol, f32, f32);
    u8 (*unk0C)(s32 sound, s32 vol, f32, s32);
    void *unk10[(0x48 - 0x10) / 4];
    f32 (*unk48)(void);
    f32 (*unk4C)(void);
    void *unk50[(0x60 - 0x50) / 4];
    void (*unk60)(SoundHandle *h, s32 sound, s32 vol, f32);
    void *unk64[(0x70 - 0x64) / 4];
    void (*unk70)(SoundHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *h);
} SndInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00;
    Camera *(*unk04)(void);
    void *unk08[(0x28 - 0x08) / 4];
    void (*unk28)(Camera *cam, Mtx4F *mtx);
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    void (*unk104)(s32 win, char *label, s32, f32 min, f32 max, void *value, s32 *out);
} MiscInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*unk04)(s32 count, Camera **cams);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x20 / 4];
    s32 (*unk20)(s32 player);
} RplyInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32, s32 obj, s32);
    void (*unk08)(s32 car);
    void *unk0C[(0x14 - 0x0C) / 4];
    void (*unk14)(s32 car, s32 prop, ...);
} CaraInterface;

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern UenvInterface *D_80025BF8;  // uvenv_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern JanmInterface *D_80025C24;  // uvjanim_rom.o
extern GeomInterface *D_80025C34;  // uvgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern GuiInterface *D_80025C64;   // uvgui_rom.o
extern GguiInterface *D_80025C74;  // gamegui.o
extern SndInterface *D_80025C78;   // snd.o
extern CammInterface *D_80025C7C;  // cam.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScrnInterface *D_80025C88;  // scrn.o
extern RplyInterface *D_80025C90;  // replay.o
extern GameState D_80025CF0;
extern s32 D_8002CFF8; // tournaments open

VictoryCam D_vict_D00000[4] = {
    { 0x1C, 0.81f, 3.11f, 0.0f, 0.0f, 7.28f, -0.15f, 0.0f, 2.03f },
    { 0x1A, 0.68f, 3.16f, 0.22f, 0.0f, 7.59f, -0.15f, 0.0f, 1.86f },
    { 0x1D, 0.28f, 3.16f, 0.0f, 0.0f, 9.05f, 0.0f, 0.44f, 3.02f },
    { 0x1E, 0.14f, 3.11f, 0.0f, 0.0f, 9.76f, 0.0f, 0.44f, 3.02f },
};
s32 D_vict_D00090[3] = { 0x175, 0x1A6, 0x1A5 };
f32 D_vict_D0009C = -0.5f; // turntable speed
s32 D_vict_D000A0 = 0;     // fading out
s32 D_vict_D000A4 = 1;     // fanfare of each circuit not yet played
s32 D_vict_D000A8 = 1;
s32 D_vict_D000AC = 1;
s32 D_vict_D000B0 = 1;

static s32 D_vict_B00000[2];
static Victory D_vict_B00008;
static CaraInterface *D_vict_B00024;
static VictoryCam *D_vict_B00028;
static SoundHandle D_vict_B00030;
static SoundHandle D_vict_B00038;
static u8 D_vict_B00040;
static u8 D_vict_B00041;

void func_vict_00330(void);
void func_vict_003B8(void);
void func_vict_00494(void);
void func_vict_005F8(void);
void func_vict_007C4(void);
void func_vict_0084C(void);
void func_vict_00970(void);
void func_vict_00D28(s32 circuit);

// pad0, pad1 and pad2 are unused named words: the ROM's frame is 0xB0 bytes with the matrix at
// sp+0x54 and the object array at sp+0x98, which needs one word between them.
void func_vict_00000(VictoryInterface *iface) {
    s32 pad0;
    s32 pad1;
    s32 i;
    Camera *cam;
    s32 objs[2];
    s32 pad2;
    Mtx4F m;

    uvFtSetCurrent(iface);
    iface->unload = func_vict_00330;
    iface->update = func_vict_003B8;
    iface->draw = func_vict_00494;
    D_vict_B00024 = uvModuleGet('cara');
    D_80025BFC->identity(&m);
    D_vict_B00028 = &D_vict_D00000[D_80025CF0.unk180];
    cam = D_vict_B00008.cam = D_80025C7C->unk04();
    D_80025C88->unk04(1, &cam);
    for (i = 0; i < 2; i++) {
        objs[i] = D_80025BEC->unk3C();
        D_vict_B00008.cars[i] = D_vict_B00024->unk04(0, objs[i], 0);
        D_vict_B00024->unk14(D_vict_B00008.cars[i], 9, D_80025CF0.unk138, 8, D_80025CF0.unk13A, 0xF, &m, 0);
    }
    uvFtAcquire('UVMD', D_vict_D00090[D_80025CF0.unk174]);
    uvFtAcquire('UVMD', 0x177);
    uvFtAcquire('UVAN', D_vict_B00028->anim);
    D_vict_B00008.podium = D_80025BEC->unk3C();
    D_vict_B00008.turntable = D_80025BEC->unk3C();
    D_vict_B00008.angle = 0.0f;
    D_vict_B00008.animTime = 0.0f;
    D_80025BEC->unk14(D_vict_B00008.turntable, 0x177);
    D_80025BEC->unk24(D_vict_B00008.turntable, 0, &m);
    D_80025BEC->unk14(D_vict_B00008.podium, D_vict_D00090[D_80025CF0.unk174]);
    D_80025BEC->unk24(D_vict_B00008.podium, 0, &m);
    D_80025C24->unk10(D_vict_B00008.podium, D_vict_B00028->anim, 0.0f);
    D_80025C74->unk1C(func_vict_00970);
    D_80025C74->unk10(0);
    D_80025C78->unkCC(&D_vict_B00030);
    D_80025C78->unkCC(&D_vict_B00038);
}

void func_vict_00330(void) {
    D_80025C78->unk70(&D_vict_B00030);
    D_80025C78->unk70(&D_vict_B00038);
    D_80025BF4->unk5C(D_vict_B00040);
    D_80025BF4->unk5C(D_vict_B00041);
}

void func_vict_003B8(void) {
    static s32 D_vict_D000B4 = 0; // frames shown
    s32 buttons;

    if (D_vict_D000B4 >= 2) {
        D_80025BF8->unk08(D_vict_B00008.cam->unk220, 0xD, 0, 0);
    } else {
        D_vict_D000B4++;
    }
    func_vict_0084C();
    func_vict_005F8();
    func_vict_007C4();
    func_vict_00D28(D_80025CF0.unk180);
    if (D_vict_B00008.animTime >= 1.0f) {
        buttons = D_80025C90->unk20(0);
        if ((buttons & 0x1000) || (buttons & 0x8000)) {
            D_vict_D000A0 = 1;
        }
    }
}

void func_vict_00494(void) {
    static f32 D_vict_D000B8 = 0.0f; // fade

    if (D_vict_D000A0 != 0) {
        D_vict_D000B8 += D_80025CF0.unk80 * 0.5f;
        if (D_vict_D000B8 > 1.0f) {
            D_vict_D000B8 = 1.0f;
            if (D_80025CF0.unk180 >= 2) {
                D_80025CF0.unk8 = 4;
                D_80025CF0.unkC = 2;
            } else {
                D_80025CF0.unk8 = 0xE;
            }
        }
        D_80025C44->unk50();
        D_80025C44->unk0C(0x04820FFF);
        D_80025C44->unk10(0x9B7C0000);
        D_80025C34->unk0C(0.0f, 0.0f, 0.0f, D_vict_D000B8);
        D_80025C44->unk14(0xFFF);
        D_80025C44->unk5C(0x16, 0x129, 0x10, 0xDF, 0.0f, 2.0f, 0.0f, 2.0f);
        D_80025C44->unk54();
    }
}

void func_vict_005F8(void) {
    Mtx4F m;

    D_vict_B00008.angle += D_vict_D0009C * D_80025CF0.unk80;
    while (D_vict_B00008.angle > 3.1415927f) {
        D_vict_B00008.angle -= 6.2831855f;
    }
    while (D_vict_B00008.angle < -3.1415927f) {
        D_vict_B00008.angle += 6.2831855f;
    }
    D_80025BFC->identity(&m);
    D_80025BFC->rotate(&m, D_vict_B00008.angle, 'z');
    m.m[3][2] = 1.0f;
    D_80025BEC->unk24(D_vict_B00008.turntable, 0, &m);
    D_vict_B00024->unk14(D_vict_B00008.cars[0], 0xF, &m, 0);
    D_80025BFC->rotate(&m, 3.1415927f, 'y');
    D_vict_B00024->unk14(D_vict_B00008.cars[1], 0xF, &m, 0);
    D_vict_B00024->unk08(D_vict_B00008.cars[0]);
    D_vict_B00024->unk08(D_vict_B00008.cars[1]);
}

void func_vict_007C4(void) {
    D_vict_B00008.animTime += D_vict_B00028->animSpeed * D_80025CF0.unk80;
    if (D_vict_B00008.animTime > 1.0f) {
        D_vict_B00008.animTime = 1.0f;
    }
    D_80025C24->unk10(D_vict_B00008.podium, D_vict_B00028->anim, D_vict_B00008.animTime);
}

void func_vict_0084C(void) {
    Mtx4F m;

    D_80025BFC->identity(&m);
    D_80025BFC->translate(&m, D_vict_B00028->tgtx, D_vict_B00028->tgty, D_vict_B00028->tgtz);
    D_80025BFC->rotate(&m, D_vict_B00028->az, 'z');
    D_80025BFC->rotate(&m, D_vict_B00028->roll, 'y');
    D_80025BFC->rotate(&m, -D_vict_B00028->el, 'x');
    D_80025BFC->translate(&m, 0.0f, -D_vict_B00028->rad, 0.0f);
    D_80025C7C->unk28(D_vict_B00008.cam, &m);
}

// One variable holds the parent window and then each panel: a separate panel variable made the
// frame 8 bytes larger than the ROM's.
void func_vict_00970(void) {
    s32 node;
    s32 window;
    s32 out[2];

    node = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "victory");
    D_80025C64->unk08(node, window);
    node = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(node, "cam");
    D_80025C64->unk84(window, node);
    D_80025C80->unk104(node, "az  ", 0x11, 0.0f, 6.2831855f, &D_vict_B00028->az, out);
    D_80025C80->unk104(node, "el  ", 0x11, 0.0f, 6.2831855f, &D_vict_B00028->el, out);
    D_80025C80->unk104(node, "roll", 0x11, 0.0f, 6.2831855f, &D_vict_B00028->roll, out);
    D_80025C80->unk104(node, "rad ", 0x11, 0.0f, 15.0f, &D_vict_B00028->rad, out);
    D_80025C80->unk104(node, "tgtx", 0x11, -10.0f, 10.0f, &D_vict_B00028->tgtx, out);
    D_80025C80->unk104(node, "tgty", 0x11, -10.0f, 10.0f, &D_vict_B00028->tgty, out);
    D_80025C80->unk104(node, "tgtz", 0x11, -10.0f, 10.0f, &D_vict_B00028->tgtz, out);
    node = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(node, "anim");
    D_80025C64->unk84(window, node);
    D_80025C80->unk104(node, "rotspd", 0x11, -5.0f, 5.0f, &D_vict_D0009C, out);
    D_80025C80->unk104(node, "animspd", 0x11, 0.0f, 3.0f, &D_vict_B00028->animSpeed, out);
}

void func_vict_00D28(s32 circuit) {
    switch (circuit) {
        case 0:
            if (D_vict_D000A4 != 0) {
                D_80025C78->unk60(&D_vict_B00038, 0xF1, 0x7FFF, D_80025C78->unk48() * 0.8f);
                if (D_8002CFF8 == 2) {
                    D_80025C78->unk08(&D_vict_B00030, 0xDD, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                }
                D_vict_D000A4 = 0;
            }
            break;
        case 1:
            if (D_vict_D000A8 != 0) {
                D_80025C78->unk60(&D_vict_B00038, 0xF1, 0x7FFF, D_80025C78->unk48() * 0.8f);
                if (D_8002CFF8 == 3) {
                    D_80025C78->unk08(&D_vict_B00030, 0xDC, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                }
                D_vict_D000A8 = 0;
            }
            break;
        case 2:
            if (D_vict_D000AC != 0) {
                D_80025C78->unk60(&D_vict_B00038, 0xF1, 0x7FFF, D_80025C78->unk48() * 0.8f);
                if (D_8002CFF8 == 4) {
                    D_80025C78->unk08(&D_vict_B00030, 0xDE, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                }
                D_vict_D000AC = 0;
            }
            break;
        case 3:
            if (D_vict_D000B0 != 0) {
                D_80025C78->unk60(&D_vict_B00038, 0xF2, 0x7FFF, D_80025C78->unk48() * 0.8f);
                D_80025C78->unk08(&D_vict_B00030, 0xA1, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_vict_B00040 = D_80025C78->unk0C(0xD0, 0x7FFF, D_80025C78->unk4C(), 0x37B1D0);
                D_vict_B00041 = D_80025C78->unk0C(0xF9, 0x7FFF, D_80025C78->unk4C(), 0x51F090);
                D_vict_D000B0 = 0;
            }
            break;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(VictoryInterface *);
} D_vict_D000BC = { 0xC, 0, func_vict_00000 };

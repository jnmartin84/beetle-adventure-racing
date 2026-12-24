// game.o: the game loop module (game): looks up the engine and game module interfaces, sets the
// engine parameters, loads the current level module and runs one frame of update and draw with
// profiling timers
#include "common.h"

typedef struct {
    /* 0x000 */ s32 debugMode;
    /* 0x004 */ s32 unk4;
    /* 0x008 */ u8 pad8[0x4];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10;
    /* 0x014 */ u8 pad14[0x10];
    /* 0x024 */ s32 unk24;
    /* 0x028 */ u8 pad28[0x1C];
    /* 0x044 */ s32 unk44;
    /* 0x048 */ u8 pad48[0xC];
    /* 0x054 */ s32 unk54;
    /* 0x058 */ u8 pad58[0x24];
    /* 0x07C */ f32 unk7C;
    /* 0x080 */ f32 unk80;
    /* 0x084 */ u8 pad84[0x2];
    /* 0x086 */ s16 unk86;
    /* 0x088 */ s16 unk88;
    /* 0x08A */ u8 pad8A[0x6];
    /* 0x090 */ s32 unk90;
    /* 0x094 */ u8 pad94[0x8];
    /* 0x09C */ s16 unk9C;
    /* 0x09E */ u8 pad9E[0x6];
    /* 0x0A4 */ s32 unkA4;
    /* 0x0A8 */ u8 padA8[0x4];
    /* 0x0AC */ s32 unkAC;
    /* 0x0B0 */ u8 padB0[0xC];
    /* 0x0BC */ s32 unkBC;
    /* 0x0C0 */ u8 padC0[0x4];
    /* 0x0C4 */ s32 unkC4;
    /* 0x0C8 */ u8 padC8[0x4];
    /* 0x0CC */ s32 unkCC;
    /* 0x0D0 */ s32 unkD0;
    /* 0x0D4 */ s32 unkD4;
    /* 0x0D8 */ u8 padD8[0x10];
    /* 0x0E8 */ f32 unkE8;
    /* 0x0EC */ u8 padEC[0xA0];
    /* 0x18C */ s32 unk18C;
    /* 0x190 */ u8 pad190[0x6E10];
    /* 0x6FA0 */ f32 unk6FA0;
} GameState;

// the interface table this module fills (COMM header size 0x14)
typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*load)(s32 level);
    void (*release)(s32 level);
    s32 *transition;
} GameInterface;

// a level module's interface table
typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} LevelInterface;

// interface table of filmroll.o (frol)
typedef struct {
    void (*unload)(void);
    void (*start)(s32 level);
    void (*draw)(void);
} FrolInterface;

typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(void);
} MidiInterface; // uvcmidi_rom.o

typedef struct {
    void *unk00[0x8 / 4];
    void (*unk8)(s32, s32, s32, s32);
} ChanInterface; // uvchannel_rom.o

typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk8)(s32 player);
    void *unkC[(0x18 - 0xC) / 4];
    s32 (*unk18)(s32 player, s32 buttons);
} ContInterface; // uvcont_rom.o

typedef struct {
    void *unk00[0x78 / 4];
    s32 (*unk78)(s32 *ids, s32 *vols);
} EmitInterface; // uvemitter_rom.o

typedef struct {
    void *unk00[0x28 / 4];
    s32 *unk28;
    s32 *unk2C;
} UenvInterface; // uvenv_rom.o

typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    s32 (*unk10)(s16 *str16);
    s32 (*unk14)(s16 *str16);
    s32 (*width)(const char *str);
    s32 (*height)(void);
    s32 (*printStr16)(s32 x, s32 y, s16 *str16, s32 strLen, s32 end);
    void (*printStr)(s32 x, s32 y, char *str);
    void (*genDlist)(void);
} FontInterface; // uvfont_rom.o

typedef struct {
    void *unk00;
    void (*unk4)(void);
    void *unk8[(0x1C - 0x8) / 4];
    void (*unk1C)(s32);
    void (*unk20)(void);
    void *unk24[(0x34 - 0x24) / 4];
    f32 (*unk34)(void);
    void *unk38[(0x8C - 0x38) / 4];
    void (*unk8C)(void);
} GmgrInterface; // uvgfxmgr_rom.o

typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(char *buf, const char *fmt, ...);
} StrgInterface; // uvstring_rom.o

typedef struct {
    void *unk00[0x5C / 4];
    void (*unk5C)(s32);
} TerrInterface; // uvterra_rom.o

typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(f32, f32, f32, f32);
} GeomInterface; // uvgeom_rom.o

typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*unk5C)(s32, s32, s32, s32, f32, f32, f32, f32);
    void *unk60[(0x74 - 0x60) / 4];
    s32 *unk74;
    s32 *unk78;
} StatInterface; // uvgfxstate_rom.o

typedef struct {
    void *unk00;
    void (*unk4)(void);
    void (*unk8)(void);
} TanmInterface; // uvtexanim_rom.o

typedef struct {
    void *unk00;
    void (*unk4)(void);
    void *unk8[(0x118 - 0x8) / 4];
    s32 (*unk118)(void);
} UdynInterface; // uvdyn_rom.o

typedef struct {
    void *unk00;
    void (*unk4)(s32, s32, s32);
    void (*unk8)(s32, s32);
    void (*unkC)(s32);
    void (*unk10)(void);
    void (*unk14)(void);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32, s32);
    void (*unk28)(void);
} UdbgInterface; // uvdbg_rom.o

typedef struct {
    void *unk00[0x20 / 4];
    void (*unk20)(f32 dt);
    void *unk24[(0x4C - 0x24) / 4];
    s32 *unk4C;
} UpfxInterface; // uvpfx_rom.o

typedef struct {
    void *unk00[0x8 / 4];
    void (*unk8)(void);
    void (*unkC)(void);
    void *unk10[(0x28 - 0x10) / 4];
    u8 *unk28;
} GguiInterface; // gamegui.o

typedef struct {
    void *unk00[0x30 / 4];
    void (*unk30)(void);
} SndmInterface; // snd.o

typedef struct {
    void *unk00[0xFC / 4];
    void (*unkFC)(char *name, s32 timer, s32 color);
} MiscInterface; // misc.o

typedef struct {
    void *unk00;
    s32 (*unk4)(s32);
    void *unk8[(0x14 - 0x8) / 4];
    void (*unk14)(s32);
    void *unk18;
    void (*unk1C)(void);
} ScenInterface; // scene.o

typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(void);
    void (*unk10)(void);
} ScrnInterface; // scrn.o

typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(s32);
    void *unk10[(0x18 - 0x10) / 4];
    void (*unk18)(void);
} RplyInterface; // replay.o

typedef struct {
    void *unk00;
    void (*unk4)(void);
    void (*unk8)(void);
    void (*unkC)(void);
    s32 *unk10;
    s32 *unk14;
    s32 *unk18;
    s32 *unk1C;
    s32 *unk20;
    s32 *unk24;
} GenericInterface;

extern void uvFtSetCurrent(void *iface);
extern void uvFtAcquire(u32 tag, s32 idx);
extern void *uvModuleGet(u32 tag);
extern void *uvModuleGetLoaded(u32 tag);
extern void uvModuleRelease(u32 tag);
extern s32 uvTimerAlloc(char *name);
extern void uvTimerStart(s32 id);
extern void uvTimerStop(s32 id);
extern void uvTimerInit(void);
extern void uvTimer_80001104(void);
extern void uvParamSet(s32 id, ...);
extern void uvSc_80004A78(s32 arg0);
extern int sprintf(char *buf, const char *fmt, ...);

extern void *D_80025BD8;             // uvaudiomgr_rom.o
extern ChanInterface *D_80025BDC;    // uvchannel_rom.o
extern void *D_80025BE0;             // uvcback_rom.o
extern MidiInterface *D_80025BE4;    // uvcmidi_rom.o
extern ContInterface *D_80025BE8;    // uvcont_rom.o
extern void *D_80025BEC;             // uvdobj_rom.o
extern void *D_80025BF0;             // uvear_rom.o
extern EmitInterface *D_80025BF4;    // uvemitter_rom.o
extern UenvInterface *D_80025BF8;    // uvenv_rom.o
extern void *D_80025BFC;             // uvfmtx_rom.o
extern FontInterface *D_80025C00;    // uvfont_rom.o
extern void *D_80025C04;             // uvfvec_rom.o
extern GmgrInterface *D_80025C08;    // uvgfxmgr_rom.o
extern void *D_80025C0C;             // uvimtx_rom.o
extern void *D_80025C10;             // uvmodel_rom.o
extern void *D_80025C14;             // uvsprt_rom.o
extern StrgInterface *D_80025C18;    // uvstring_rom.o
extern TerrInterface *D_80025C1C;    // uvterra_rom.o
extern void *D_80025C20;             // uvtexture_rom.o
extern void *D_80025C24;             // uvjanim_rom.o
extern void *D_80025C28;             // uvintersect_rom.o
extern void *D_80025C2C;             // uvmath_rom.o
extern void *D_80025C30;
extern GeomInterface *D_80025C34;    // uvgeom_rom.o
extern void *D_80025C38;             // uvdgeom_rom.o
extern void *D_80025C3C;             // uvtseq_rom.o
extern void *D_80025C40;             // uvfx_rom.o
extern StatInterface *D_80025C44;    // uvgfxstate_rom.o
extern TanmInterface *D_80025C48;    // uvtexanim_rom.o
extern void *D_80025C4C;             // uvsort_rom.o
extern void *D_80025C50;             // uvlight_rom.o
extern UdynInterface *D_80025C54;    // uvdyn_rom.o
extern UdbgInterface *D_80025C58;    // uvdbg_rom.o
extern void *D_80025C5C;             // uvquat_rom.o
extern void *D_80025C60;             // uvquery_rom.o
extern void *D_80025C64;             // uvgui_rom.o
extern void *D_80025C68;             // uvgrph_rom.o
extern void *D_80025C6C;             // uvisect_rom.o
extern UpfxInterface *D_80025C70;    // uvpfx_rom.o
extern GguiInterface *D_80025C74;    // gamegui.o
extern SndmInterface *D_80025C78;    // snd.o
extern void *D_80025C7C;             // cam.o
extern MiscInterface *D_80025C80;    // misc.o
extern ScenInterface *D_80025C84;    // scene.o
extern ScrnInterface *D_80025C88;    // scrn.o
extern void *D_80025C8C;             // light.o
extern RplyInterface *D_80025C90;    // replay.o
extern GenericInterface *D_80025C98;
extern GenericInterface *D_80025CA4; // smack.o
extern GenericInterface *D_80025CA8; // piece.o
extern GenericInterface *D_80025CB4; // rain.o
extern void *D_80025CB8;             // env.o
extern GenericInterface *D_80025CBC; // ripple.o
extern GenericInterface *D_80025CC0; // splash.o
extern void *D_80025CC4;             // caraudio.o
extern void *D_80025CC8;             // envsnd.o
extern GenericInterface *D_80025CCC;
extern GenericInterface *D_80025CD0; // expl.o
extern GenericInterface *D_80025CD4; // voltest.o
extern GenericInterface *D_80025CE8; // rumble.o
extern GameState D_80025CF0;
extern s32 D_8002CFF0;

typedef struct {
    s32 unk0;
    s32 unk4;
} GameParamB; // parameter 11

typedef struct {
    u8 pad0[0x14];
    u16 unk14;
    s32 unk18;
    u8 pad1C[0x8];
} GameParamA; // parameter 1

typedef struct {
    u16 unk0;
    u8 pad2[0x2];
    u16 unk4;
    u8 pad6[0xA];
    u16 unk10;
    u16 unk12;
    u16 unk14;
    u8 pad16[0xA];
} GameParamC; // parameter 2

typedef struct {
    u8 pad0[0x8];
    u16 unk8;
    u16 unkA;
    u16 unkC;
    u8 padE[0x2];
} GameParamD; // parameter 3

typedef struct {
    u16 unk0;
    u16 unk2;
    u16 unk4;
    u8 pad6[0xA];
} GameParamE; // parameter 4

typedef struct {
    s32 unk0;
    s32 unk4;
    u8 unk8;
} GameParamF; // parameter 15

typedef struct {
    s32 unk0;
    u8 pad4[0x4];
    s32 unk8;
    u8 padC[0x4];
} GameParamG; // parameter 10

typedef struct {
    s32 unk0;
    s32 unk4;
} GameParamH; // parameters 12, 18, 20 and 17

static s32 D_game_B00000;
static GameParamB D_game_B00008;
static GameParamA D_game_B00010;
static s32 D_game_B00034;
static s16 D_game_B00038;
static s32 D_game_B0003C;
static GameParamC D_game_B00040;
static GameParamD D_game_B00060;
static GameParamE D_game_B00070;
static GameParamF D_game_B00080;
static s32 D_game_B0008C;
static GameParamG D_game_B00090;
static GameParamH D_game_B000A0;
static s16 D_game_B000A8[4];
static GameParamH D_game_B000B0;
static GameParamH D_game_B000B8;
static LevelInterface *D_game_B000C0;
static FrolInterface *D_game_B000C4;
static s32 D_game_B000C8; // timers
static s32 D_game_B000CC;
static s32 D_game_B000D0;
static s32 D_game_B000D4;
static s32 D_game_B000D8;
static s32 D_game_B000DC;
static s32 D_game_B000E0;
static s32 D_game_B000E4;
static s32 D_game_B000E8;
static s32 D_game_B000EC;
static s32 D_game_B000F0;
static s32 D_game_B000F4;
static s32 D_game_B000F8;

void func_game_001DC(void);
void func_game_001E4(void);
void func_game_00C08(void);
void func_game_00DB0(void);
void func_game_01338(s32 level);
void func_game_01568(void);
void func_game_016F0(void);
void func_game_01CC0(void);
void func_game_01ECC(s32 level);

char D_game_D00000[][4] = {
    "none", "logo", "intr", "demo", "demo", "race", "batl", "vict",
    "ufom", "medt", "tedt", "aied", "txtv", "cbar", "slct", "prof", "",
};
s32 D_game_D00044[] = { 0, 1, 2, 3, 4 };

void func_game_00000(GameInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_game_001DC;
    iface->update = func_game_00DB0;
    iface->load = func_game_01338;
    iface->release = func_game_01ECC;
    iface->transition = &D_game_B00000;
    D_game_B00000 = -1;
    D_game_B000F8 = uvTimerAlloc("==ALL==");
    D_game_B000F0 = uvTimerAlloc("CONT");
    D_game_B000C8 = uvTimerAlloc("UPDATE");
    D_game_B000CC = uvTimerAlloc("DRAW");
    D_game_B000F4 = uvTimerAlloc("DRAW BEGIN");
    D_game_B000D0 = uvTimerAlloc("SYNC");
    D_game_B000D8 = uvTimerAlloc("CAM DRAW");
    D_game_B000D4 = uvTimerAlloc("HUD DRAW");
    D_game_B000DC = uvTimerAlloc("DBG DRAW");
    D_game_B000E8 = uvTimerAlloc("SND UPD");
    D_game_B000E0 = uvTimerAlloc("GAMEGUI UPD");
    D_game_B000E4 = uvTimerAlloc("SCENE UPD");
    D_game_B000EC = uvTimerAlloc("CGAME UPD");
    D_80025CF0.unk86 = 0;
    D_80025CF0.unkE8 = 0.0f;
    if (D_80025CF0.unk9C != 0 || D_80025CF0.unkC != 0) {
        D_80025CF0.unk54 = 0;
    } else {
        D_80025CF0.unk54 = 1;
    }
    uvSc_80004A78(D_game_D00044[D_80025CF0.unkAC]);
    func_game_001E4();
    D_80025C1C->unk5C(0);
}

void func_game_001DC(void) {
}

// Engine parameters (uvParamSet pairs) and the interface lookups. The pointer arguments are cast
// to s32 (the parameter values are s32): with a plain `&D_game_B00008` IDO keeps that address in
// $a1 from the first stores to the call.
void func_game_001E4(void) {
    D_game_B00008.unk4 = 50;
    D_game_B00008.unk0 = 4;
    D_game_B00034 = 20;
    D_game_B00010.unk14 = 50;
    if (D_80025CF0.unk24 == 1 || (D_80025CF0.unkA4 != 5 && D_80025CF0.unkA4 != 6)) {
        D_game_B00038 = 200;
        D_game_B0003C = 1000;
        D_game_B00010.unk18 = 7500;
    } else if (D_80025CF0.unkA4 == 6) {
        D_game_B00038 = 2000;
        D_game_B0003C = 6000;
        D_game_B00010.unk18 = 20000;
    } else if (D_80025CF0.unkA4 == 5 && D_80025CF0.unk44 == 8) {
        D_game_B00038 = 400;
        D_game_B0003C = 1550;
        D_game_B00010.unk18 = 12500;
    } else {
        D_game_B00038 = 300;
        D_game_B0003C = 1250;
        D_game_B00010.unk18 = 9500;
    }
    D_game_B00060.unk8 = 8;
    D_game_B00060.unkA = 360;
    D_game_B00060.unkC = 16;
    D_game_B00070.unk0 = 40;
    if (D_80025CF0.unkA4 == 6) {
        D_game_B00070.unk2 = 16;
    } else {
        D_game_B00070.unk2 = 8;
    }
    D_game_B00070.unk4 = 360;
    if (D_80025CF0.unkA4 == 6) {
        D_game_B00040.unk4 = 4000;
        D_game_B00040.unk0 = 128;
        D_game_B00040.unk10 = 24;
    } else {
        D_game_B00040.unk4 = 1500;
        D_game_B00040.unk0 = 40;
        D_game_B00040.unk10 = 16;
    }
    D_game_B00040.unk14 = D_game_B00070.unk4 + D_game_B00060.unkA;
    D_game_B00040.unk12 = D_game_B00040.unk12;
    D_game_B00080.unk0 = 18;
    D_game_B00080.unk8 = 4;
    D_game_B00080.unk4 = 8;
    D_game_B0008C = 12;
    D_game_B00090.unk8 = 420;
    D_game_B00090.unk0 = 180;
    D_game_B000A0.unk0 = 60;
    D_game_B000A8[0] = D_80025CF0.unk4;
    D_game_B000B0.unk4 = 16;
    D_game_B000B0.unk0 = 32;
    D_game_B000B8.unk4 = D_80025CF0.unkC4;
    uvParamSet(11, (s32)&D_game_B00008, 6, (s32)&D_game_B00034, 1, (s32)&D_game_B00010, 8,
               (s32)&D_game_B00038, 14, (s32)&D_game_B0003C, 2, (s32)&D_game_B00040, 3,
               (s32)&D_game_B00060, 4, (s32)&D_game_B00070, 15, (s32)&D_game_B00080, 11,
               (s32)&D_game_B00008, 9, (s32)&D_game_B0008C, 10, (s32)&D_game_B00090, 12,
               (s32)&D_game_B000A0, 18, (s32)D_game_B000A8, 20, (s32)&D_game_B000B0, 17,
               (s32)&D_game_B000B8, 0);
    D_80025BF0 = NULL;
    D_80025BF4 = NULL;
    D_80025BE4 = NULL;
    D_80025BD8 = NULL;
    D_80025BDC = NULL;
    D_80025C4C = NULL;
    D_80025C1C = NULL;
    D_80025BE8 = NULL;
    D_80025BEC = NULL;
    D_80025BF8 = NULL;
    D_80025BFC = NULL;
    D_80025C00 = NULL;
    D_80025C04 = NULL;
    D_80025C08 = NULL;
    D_80025C0C = NULL;
    D_80025C10 = NULL;
    D_80025C14 = NULL;
    D_80025C18 = NULL;
    D_80025C20 = NULL;
    D_80025C24 = NULL;
    D_80025C28 = NULL;
    D_80025C2C = NULL;
    D_80025C30 = NULL;
    D_80025C38 = NULL;
    D_80025C34 = NULL;
    D_80025C3C = NULL;
    D_80025C40 = NULL;
    D_80025C44 = NULL;
    D_80025C48 = NULL;
    D_80025BE0 = NULL;
    D_80025C50 = NULL;
    D_80025C54 = NULL;
    D_80025C58 = NULL;
    D_80025C5C = NULL;
    D_80025C60 = NULL;
    D_80025C64 = NULL;
    D_80025C68 = NULL;
    D_80025C6C = NULL;
    D_80025C70 = NULL;
    D_80025C78 = NULL;
    D_80025CC4 = NULL;
    D_80025CC8 = NULL;
    D_80025C74 = NULL;
    D_80025C80 = NULL;
    D_80025C7C = NULL;
    D_80025C84 = NULL;
    D_80025C88 = NULL;
    D_80025C8C = NULL;
    D_80025C90 = NULL;
    D_80025CA8 = NULL;
    D_80025CA4 = NULL;
    D_80025CB8 = NULL;
    D_80025CBC = NULL;
    D_80025CC0 = NULL;
    D_80025CD0 = NULL;
    D_80025CE8 = NULL;
    D_80025BF0 = uvModuleGet('AEAR');
    D_80025BF4 = uvModuleGet('EMIT');
    D_80025BE4 = uvModuleGet('MIDI');
    D_80025BD8 = uvModuleGet('AMGR');
    D_80025C58 = uvModuleGet('UDBG');
    D_80025BDC = uvModuleGet('CHAN');
    D_80025C4C = uvModuleGet('SORT');
    D_80025C1C = uvModuleGet('TERR');
    D_80025BE8 = uvModuleGet('CONT');
    D_80025BEC = uvModuleGet('DOBJ');
    D_80025BF8 = uvModuleGet('UENV');
    D_80025BFC = uvModuleGet('FMTX');
    D_80025C00 = uvModuleGet('FONT');
    D_80025C04 = uvModuleGet('FVEC');
    D_80025C08 = uvModuleGet('GMGR');
    D_80025C0C = uvModuleGet('IMTX');
    D_80025C10 = uvModuleGet('MODL');
    D_80025C14 = uvModuleGet('SPRT');
    D_80025C18 = uvModuleGet('STRG');
    D_80025C20 = uvModuleGet('TEXT');
    D_80025C24 = uvModuleGet('JANM');
    D_80025C28 = uvModuleGet('ISCT');
    D_80025C2C = uvModuleGet('MATH');
    D_80025C30 = NULL;
    D_80025C38 = uvModuleGet('DGEO');
    D_80025C34 = uvModuleGet('GEOM');
    D_80025C3C = uvModuleGet('TSEQ');
    D_80025C40 = uvModuleGet('FXFX');
    D_80025C44 = uvModuleGet('STAT');
    D_80025C48 = uvModuleGet('TANM');
    D_80025BE0 = uvModuleGet('CBCK');
    D_80025C50 = uvModuleGet('LGHT');
    D_80025C54 = uvModuleGet('udyn');
    D_80025C5C = uvModuleGet('QUAT');
    D_80025C60 = uvModuleGet('QERY');
    D_80025C64 = NULL;
    D_80025C68 = uvModuleGet('grph');
    D_80025C6C = uvModuleGet('isct');
    D_80025C70 = uvModuleGet('UPFX');
    uvModuleGet('UVTP');
    uvModuleGet('UVTX');
    uvModuleGet('UVMD');
    uvModuleGet('UVTR');
    uvModuleGet('UVCT');
    uvModuleGet('UVAN');
    uvModuleGet('UVDS');
    uvModuleGet('UVBT');
    uvModuleGet('UVFT');
    uvModuleGet('UVRW');
    uvModuleGet('UVEN');
    uvModuleGet('UVTS');
    uvModuleGet('UVPX');
    uvModuleGet('UVTT');
    uvModuleGet('UVVL');
    D_80025C78 = uvModuleGet('sndm');
    D_80025CC4 = uvModuleGet('caud');
    D_80025CC8 = uvModuleGet('esnd');
    D_80025C74 = uvModuleGet('ggui');
    D_80025C80 = uvModuleGet('misc');
    D_80025C7C = uvModuleGet('camm');
    D_80025C84 = uvModuleGet('scen');
    D_80025C88 = uvModuleGet('scrn');
    D_80025C8C = uvModuleGet('lght');
    D_80025C90 = uvModuleGet('rply');
    D_80025CA8 = uvModuleGet('piec');
    D_80025CA4 = uvModuleGet('smak');
    D_80025CB8 = uvModuleGet('envm');
    D_80025CBC = uvModuleGet('ripl');
    D_80025CC0 = uvModuleGet('spla');
    D_80025CD0 = uvModuleGet('expl');
    D_80025CE8 = uvModuleGet('rumb');
    D_80025C54->unk4();
    D_80025CF0.unk90 = D_80025C54->unk118();
}

void func_game_00C08(void) {
    D_80025C80->unkFC("ALL", D_game_B000F8, 190);
    D_80025C80->unkFC("UPDATE", D_game_B000C8, 180);
    D_80025C80->unkFC("DRAW", D_game_B000CC, 80);
    D_80025C80->unkFC("SYNC", D_game_B000D0, 30);
    D_80025C80->unkFC("BGN DRAW  ", D_game_B000F4, 70);
    D_80025C80->unkFC("CAM DRAW  ", D_game_B000D8, 60);
    D_80025C80->unkFC("HUD DRAW  ", D_game_B000D4, 50);
    D_80025C80->unkFC("DBG DRAW  ", D_game_B000DC, 40);
    D_80025C80->unkFC("SCENE  ", D_game_B000E4, 170);
    D_80025C80->unkFC("GAME  ", D_game_B000EC, 160);
    D_80025C80->unkFC("SOUND  ", D_game_B000E8, 100);
    D_80025C80->unkFC("GAMEGUI  ", D_game_B000E0, 90);
}

// One frame: update, then draw, with profiling timers. The started flag is a function-local static:
// as a file-scope static IDO reuses its first load when the player loop is skipped.
void func_game_00DB0(void) {
    static s32 D_game_B000FC;
    s32 i;

    if (D_game_B000FC != 0) {
        for (i = 0; i < D_80025CF0.unk24; i++) {
            if (D_80025BE8->unk8(i) == 0 && D_80025CF0.unk9C == 0 &&
                (D_80025CF0.unk88 == 0 || D_80025CF0.unk88 == 3) &&
                (D_80025CF0.unkA4 == 5 || D_80025CF0.unkA4 == 6) && D_80025CF0.unk86 == 0) {
                D_80025C90->unkC(1);
            }
        }
    }
    if (D_game_B000FC != 0) {
        uvTimerStop(D_game_B000F8);
        uvTimerStop(D_game_B000F0);
    } else {
        D_game_B000FC = 1;
    }
    uvTimerStart(D_game_B000F8);
    uvTimerStart(D_game_B000C8);
    uvTimerStart(D_game_B000E4);
    func_game_01568();
    D_80025C90->unk18();
    if (D_80025CF0.unk86 == 0) {
        D_80025CF0.unk7C += D_80025CF0.unk80;
        if (D_80025CD4 != NULL) {
            D_80025CD4->unk8();
        }
        if (D_80025C84 != NULL) {
            D_80025C84->unk1C();
        }
        if (D_80025CA4 != NULL) {
            D_80025CA4->unk8();
        }
        if (D_80025CA8 != NULL) {
            D_80025CA8->unk4();
        }
        if (D_80025CD0 != NULL) {
            D_80025CD0->unk8();
        }
        if (D_80025C70 != NULL) {
            D_80025C70->unk20(D_80025CF0.unk80);
        }
        if (D_80025CC0 != NULL) {
            D_80025CC0->unk8();
        }
        if (D_80025CBC != NULL) {
            D_80025CBC->unk4();
        }
        if (D_80025CCC != NULL) {
            D_80025CCC->unkC();
        }
    }
    if (D_80025CE8 != NULL) {
        D_80025CE8->unk8();
    }
    uvTimerStop(D_game_B000E4);
    uvTimerStart(D_game_B000EC);
    D_game_B000C0->update();
    uvTimerStop(D_game_B000EC);
    uvTimerStart(D_game_B000E8);
    D_80025C78->unk30();
    uvTimerStop(D_game_B000E8);
    uvTimerStart(D_game_B000E0);
    D_80025C74->unk8();
    uvTimerStop(D_game_B000E0);
    uvTimerStop(D_game_B000C8);
    uvTimerStart(D_game_B000CC);
    if (D_game_B00000 != -1) {
        D_game_B000C4 = uvModuleGet('frol');
        D_game_B000C4->start(D_game_B00000);
    }
    uvTimerStart(D_game_B000F4);
    D_80025C08->unk4();
    uvTimerStop(D_game_B000F4);
    uvTimerStart(D_game_B000D8);
    D_80025C88->unkC();
    uvTimerStop(D_game_B000D8);
    if (D_80025CF0.unkA4 != 4) {
        D_80025C88->unk10();
    }
    uvTimerStart(D_game_B000D4);
    D_game_B000C0->draw();
    uvTimerStop(D_game_B000D4);
    if (D_80025CF0.unkA4 == 4) {
        D_80025C88->unk10();
    }
    if (D_game_B00000 != -1) {
        D_game_B000C4->draw();
        uvModuleRelease('frol');
        D_game_B000C4 = NULL;
        D_game_B00000 = -1;
    }
    uvTimerStart(D_game_B000DC);
    if (D_80025CF0.unk18C != 0) {
        if (D_80025CF0.unkBC != 0) {
            func_game_01CC0();
        }
        if (D_80025CF0.unkBC == 2) {
            func_game_00C08();
        }
    }
    func_game_016F0();
    D_80025C74->unkC();
    uvTimerStop(D_game_B000DC);
    uvTimerStop(D_game_B000CC);
    uvTimerStart(D_game_B000D0);
    D_80025C08->unk20();
    uvTimerStop(D_game_B000D0);
    if (D_80025BE8->unk18(1, 0x200) != 0) {
        uvTimerInit();
    }
    if (D_80025BE8->unk18(0, 0x100) != 0) {
        uvTimer_80001104();
    }
    uvTimerStart(D_game_B000F0);
}

// Loads a level module. The `level == 3` tests compile to compares of &D_game_D00000[level] with
// constant addresses, because only that address stays live after the table read.
void func_game_01338(s32 level) {
    u32 tag;
    s32 n;

    tag = *(u32 *)D_game_D00000[level];
    uvFtAcquire('UVDS', 6);
    if (level == 3 || level == 4) {
        n = (D_8002CFF0 >= 7) ? 6 : D_8002CFF0;
        if (D_80025CF0.unk10 >= n) {
            D_80025CF0.unk10 = 0;
        }
        D_80025CF0.unk44 = D_80025C84->unk4(D_80025CF0.unk10);
        D_80025CF0.unk10++;
    }
    if (level != 14) {
        D_80025C84->unk14(D_80025CF0.unk44);
    } else {
        D_80025C84->unk14(0);
    }
    D_game_B000C0 = uvModuleGet(tag);
    D_80025C48->unk8();
    D_80025C48->unk4();
    if (D_80025CF0.unkD0 != 0) {
        D_80025CF0.unkCC = 0;
        D_80025CF0.unkD4 = 1;
        D_80025BE4->unk2C();
        if (D_80025C70 != NULL) {
            *D_80025C70->unk4C = 1;
        }
        if (D_80025C98 != NULL) {
            *D_80025C98->unk14 = 1;
        }
        if (D_80025CB4 != NULL) {
            *D_80025CB4->unk24 = 1;
        }
        if (D_80025CCC != NULL) {
            *D_80025CCC->unk18 = 1;
        }
        if (D_80025BF8 != NULL) {
            *D_80025BF8->unk28 = 1;
            *D_80025BF8->unk2C = 1;
        }
        *D_80025C44->unk78 = 1;
        *D_80025C44->unk74 = 1;
    }
}

// Frame time, clamped and quantised to milliseconds. IDO keys float constants by their literal
// text: the second test's `0.10f` is a separate constant from the first chain's `0.1f`.
void func_game_01568(void) {
    f32 dt;

    dt = D_80025C08->unk34();
    if (dt < D_80025CF0.unk6FA0) {
        D_80025CF0.unk80 = D_80025CF0.unk6FA0;
    } else if (dt > 0.1f) {
        D_80025CF0.unk80 = 0.1f;
    } else {
        D_80025CF0.unk80 = dt;
    }
    if (D_80025CF0.unk80 > 0.10f && D_80025CF0.unk6FA0 < 0.10f) {
        D_80025CF0.unk80 = 0.10f;
    } else {
        D_80025CF0.unk80 = (f32)((u32)(D_80025CF0.unk80 * 1000.0f) & 0xFF) / 1000.0f;
    }
    if (D_80025CF0.unk80 <= 0.0f) {
        D_80025CF0.unk80 = 0.001f;
    }
}

// Debug displays selected by the game state's debug mode. `cont` is s32: a u8 local recolours the
// case bodies.
void func_game_016F0(void) {
    s32 cont;
    s32 ids[32];
    s32 vols[32];
    s32 y;
    s32 n;
    char buf[128];
    s32 i;

    cont = D_80025C74->unk28[0x94];
    D_80025BDC->unk8(0, 0x10, 0, 0);
    D_80025C08->unk1C(0);
    if (D_80025CF0.debugMode != 0) {
        switch (D_80025CF0.debugMode) {
            case 1:
                D_80025C58->unk4(6, 2, 2);
                break;
            case 2:
                D_80025C58->unk4(0x1F, 2, 2);
                D_80025C58->unk8(0x1FF, 2);
                break;
            case 3:
                D_80025C58->unk4(0x1F, 1, 1);
                break;
            case 4:
                D_80025C58->unk4(0x1F, 2, 2);
                D_80025C58->unk8(0x3FF, 2);
                break;
            case 5:
                D_80025C58->unk4(0x1F, 1, 1);
                D_80025C58->unk4(0x1F, 2, 2);
                D_80025C58->unk8(0x1FF, 2);
                break;
            case 6:
                D_80025C58->unk4(6, 3, 1);
                D_80025C58->unk8(3, 3);
                break;
            case 7:
                if (D_80025BE8->unk18(cont, 0x8000) != 0) {
                    D_80025C58->unk10();
                    D_80025C58->unk14();
                }
                break;
            case 8:
                if (D_80025BE8->unk18(cont, 0x8000) != 0) {
                    D_80025C58->unkC(cont);
                }
                break;
            case 9:
                D_80025C08->unk1C(1);
                break;
            case 10:
                D_80025C58->unk28();
                break;
            case 11:
                D_80025BDC->unk8(0, 0x10, 1, 0);
                break;
            case 12:
                D_80025C58->unk24(0, 2);
                D_80025C58->unk24(0, 3);
                break;
            case 13:
                D_80025C08->unk8C();
                break;
            case 14:
            case 15:
                n = D_80025BF4->unk78(ids, vols);
                if (D_80025CF0.debugMode == 15) {
                    for (i = 0; i < n; i++) {
                    }
                } else {
                    D_80025C44->unk50();
                    D_80025C44->unkC(0x04820FFF);
                    D_80025C44->unk10(0x9B7C0000);
                    D_80025C34->unkC(0.0f, 0.0f, 0.0f, 0.4f);
                    D_80025C44->unk14(0xFFF);
                    D_80025C44->unk5C(30, 150, 197 - n * 9, 215, 0.0f, 2.0f, 0.0f, 2.0f);
                    D_80025C44->unk54();
                    D_80025C00->set(3);
                    D_80025C00->color(0, 255, 0, 255);
                    D_80025C00->scale(1.0, 1.0);
                    sprintf(buf, "PLAYING SFXS %d", n);
                    y = 200;
                    D_80025C00->printStr(40, 200, buf);
                    if (n > 0) {
                        i = 0;
                        do {
                            y -= 9;
                            sprintf(buf, "ID %3d VOL %5d", ids[i], vols[i]);
                            D_80025C00->printStr(40, y, buf);
                            i++;
                        } while (i != n);
                    }
                    D_80025C00->genDlist();
                }
                break;
        }
    }
}

// Frame-rate readout. The history and both indices are function-local statics (direct accesses);
// `.016f` and `max = 0` keep their constants apart from `0.016f` and `0.0f`.
void func_game_01CC0(void) {
    static f32 D_game_B00100[30];
    static s32 D_game_B00178;
    static s32 D_game_D00058 = -1;
    f32 dt;
    f32 max;
    char buf[256];
    char *trend;
    s32 i;

    dt = D_80025C08->unk34();
    if (dt < 0.016f) {
        dt = .016f;
    }
    D_game_B00100[D_game_B00178] = 1.0f / dt;
    max = 0;
    for (i = 0; i < 30; i++) {
        if (D_game_B00100[i] != 0.0f && !(D_game_B00100[i] < max)) {
            max = D_game_B00100[i];
        }
    }
    trend = " ";
    if (D_game_D00058 != -1) {
        if (D_game_B00100[D_game_D00058] < D_game_B00100[D_game_B00178]) {
            trend = "U";
        } else if (D_game_B00100[D_game_B00178] < D_game_B00100[D_game_D00058]) {
            trend = "D";
        }
    }
    D_game_B00178++;
    D_game_D00058++;
    if (D_game_B00178 == 30) {
        D_game_B00178 = 0;
    }
    if (D_game_D00058 == 30) {
        D_game_D00058 = 0;
    }
    D_80025C18->unk10(buf, "%4.1f HZ %s", max, trend);
    D_80025C00->set(3);
    D_80025C00->color(0, 0, 0, 255);
    D_80025C00->scale(1.0, 1.0);
    D_80025C00->printStr(140, 200, buf);
    D_80025C00->genDlist();
}

void func_game_01ECC(s32 level) {
    u32 tag;

    tag = *(u32 *)D_game_D00000[level];
    while (uvModuleGetLoaded(tag) != NULL) {
        uvModuleRelease(tag);
    }
    D_game_B000C0 = NULL;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GameInterface *);
} D_game_D0005C = { 0x14, 0, func_game_00000 };

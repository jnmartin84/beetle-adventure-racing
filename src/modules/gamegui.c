// gamegui.o: the in-game developer GUI (ggui): a menu bar of race, debug, option, display,
// disable and tool menus built on uvgui_rom.o, opened with controller buttons
#include "common.h"
#include "kernel.h"

// uvgui_rom.o's objects, as far as this module uses them
typedef struct GuiItem {
    /* 0x00 */ char name[12];
    /* 0x0C */ s16 inUse;
    /* 0x0E */ u8 pad0E[0x28 - 0xE];
    /* 0x28 */ struct GuiField *field;
} GuiItem;

typedef struct GuiField {
    /* 0x00 */ char name[30];
    /* 0x1E */ s16 inUse;
} GuiField;

typedef struct GuiMenu GuiMenu;
typedef struct GuiBar GuiBar;

typedef struct {
    /* 0x00 */ u8 pad0[0x84];
    /* 0x84 */ u8 contIdx;
    /* 0x86 */ u8 pad86[0x8C - 0x85];
} GuiScreen; // size = 0x8C

// the state exported through slot 0x28
typedef struct {
    /* 0x00 */ u8 active;
    /* 0x04 */ u8 pad4[0xC - 0x1];
    /* 0x0C */ s32 mode; // 1: the full GUI is up, 2: the caller's GUI is up
    /* 0x10 */ GuiScreen screen;
    /* 0x9C */ void (*callback)(void);
    /* 0xA0 */ s32 unkA0;
} GameGui; // size = 0xA4

typedef struct {
    void (*unload)(void);
    void (*open)(void);
    void (*update)(void);
    void (*draw)(void);
    void (*setActive)(s32 active);
    void (*reset)(void);
    void (*setFont)(void);
    void (*setCallback)(void (*callback)(void));
    void (*install)(s32 chan);
    u8 (*isActive)(void);
    GameGui *state;
} GameguiInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00;
    void (*init)(GuiScreen *screen);
    void (*addBar)(GuiScreen *screen, GuiBar *bar);
    void (*draw)(GuiScreen *screen);
    void *unk10[(0x1C - 0x10) / 4];
    void (*setBounds)(GuiScreen *screen, s16 x0, s16 x1, s16 y0, s16 y1);
    s32 (*update)(GuiScreen *screen);
    void (*setProp)(GuiScreen *screen, s16 prop, s32 value);
    void (*setFont)(GuiScreen *screen, s16 file, s16 font);
    void (*setCursor)(GuiScreen *screen, s8 on);
    void *unk30;
    void (*unk34)(s16 arg0);
    void *unk38[(0x5C - 0x38) / 4];
    void (*itemSetCallback)(GuiItem *item, s16 kind, void (*callback)(GuiItem *));
    void *unk60[(0x70 - 0x60) / 4];
    s16 (*newBar)(void);
    GuiBar *(*getBar)(s16 id);
    void (*barSetName)(GuiBar *bar, char *name);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*barAddMenu)(GuiBar *bar, GuiMenu *menu);
    void *unk88[(0x94 - 0x88) / 4];
    s16 (*newMenu)(void);
    GuiMenu *(*getMenu)(s16 id);
    void (*menuSetName)(GuiMenu *menu, char *name);
    void *unkA0[(0xC4 - 0xA0) / 4];
    void (*fieldSetName)(GuiField *field, char *name);
    void *unkC8[(0xD0 - 0xC8) / 4];
    void (*fieldSetCallback)(GuiField *field, void (*callback)());
    void *unkD4[(0xE4 - 0xD4) / 4];
    void (*fieldSetLabels)(GuiField *field, char **labels);
} GuiInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    GuiItem *(*addField)(GuiMenu *menu, char *name, s32 flags, f32 min, f32 max, void *ptr, GuiField **field);
    void *unk108;
    GuiItem *(*addButton)(GuiMenu *menu, char *name, void (*callback)(GuiItem *));
} MiscInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00;
    u8 (*alloc)(void);
    void (*free)(u8 id);
    void (*setSound)(u8 id, u8 sound);
    void *unk10[(0x40 - 0x10) / 4];
    void (*setPitch)(u8 id, f32 pitch);
    void *unk44[(0x50 - 0x44) / 4];
    void (*props)(u8 id, ...);
    void (*play)(u8 id);
    void *unk58[(0x7C - 0x58) / 4];
    s16 (*count)(void);
    void (*stopAll)(void);
} EmitInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x2C / 4];
    void (*stop)(void);
    void *unk30[(0x90 - 0x30) / 4];
    s32 (*count)(void);
} MidiInterface;

// interface table of uvaudiomgr_rom.o (AMGR)
typedef struct {
    void *unk00[0x40 / 4];
    void (*stop)(void);
} AmgrInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0x10 / 4];
    s32 (*buttonCheck)(s32 contIdx, s32 mask);
    void *unk14;
    s32 (*buttonPress)(s32 contIdx, s32 mask);
} ContInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x34 / 4];
    void (*playMidi)(u16 id);
    void (*unk38)(s32 arg0);
    void *unk3C[(0xBC - 0x3C) / 4];
    s32 (*sampleRate)(s32 id);
    void *unkC0;
    char *(*sfxName)(s32 id);
} SndmInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00[0x28 / 4];
    void (*genDlist)(void);
} FontInterface;

// interface table of uvdbg_rom.o (UDBG)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32 arg0);
} UdbgInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x20 / 4];
    void (*addMenu)(GuiBar *bar);
} ScenInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x8 / 4];
    Gfx **(*dlist)(void);
} GmgrInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(s32 flags);
    void (*unk30)(s32 flags);
    void *unk34[(0x78 - 0x34) / 4];
    s32 *noTransp;
} StatInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void *unk00;
    void (*get)(s32 chan, ...);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*add)(s32 chan, void (*callback)(s32), s32 arg2, s32 arg3);
} CbckInterface;

// interface tables whose slots hold pointers to the modules' disable flags
typedef struct {
    void *unk00[0x4C / 4];
    s32 *noParticles;
} UpfxInterface;

typedef struct {
    void *unk00[0x64 / 4];
    s32 *noDobjs;
} DobjInterface;

typedef struct {
    void *unk00[0x28 / 4];
    s32 *noFog;
    s32 *noEnvDraw;
} UenvInterface;

typedef struct {
    void *unk00[0xB0 / 4];
    s32 *noSobjs;
    s32 *noTobjs;
} TerrInterface;

typedef struct {
    void *unk00[0x14 / 4];
    s32 *noSkid;
} SkidInterface;

typedef struct {
    void *unk00[0x24 / 4];
    s32 *noRain;
} RainInterface;

typedef struct {
    void *unk00[0x1C / 4];
    s32 *noBorder;
} ScrnInterface;

typedef struct {
    void *unk00[0x18 / 4];
    s32 *noFlag;
} FlagInterface;

typedef struct {
    void *unk00[0x24 / 4];
    s32 *noHud;
    f32 *speedScale;
} PlyrInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x000 */ s32 unk0; // debug display
    /* 0x004 */ s32 unk4; // maximum textures
    /* 0x008 */ s32 unk8; // next game state
    /* 0x00C */ s32 unkC;
    /* 0x010 */ s32 unk10;
    /* 0x014 */ s32 unk14; // track
    /* 0x018 */ s32 unk18; // music volume
    /* 0x01C */ s32 unk1C; // sfx volume
    /* 0x020 */ s32 unk20;
    /* 0x024 */ s32 unk24; // players
    /* 0x028 */ s32 unk28; // ai
    /* 0x02C */ f32 unk2C; // player lead
    /* 0x030 */ f32 unk30; // debug max speed
    /* 0x034 */ s32 unk34;
    /* 0x038 */ s32 unk38;
    /* 0x03C */ s32 unk3C;
    /* 0x040 */ s32 unk40;
    /* 0x044 */ s32 unk44;
    /* 0x048 */ s32 unk48; // alpha dither mode
    /* 0x04C */ s32 unk4C; // colour dither mode
    /* 0x050 */ s32 unk50;
    /* 0x054 */ s32 unk54;
    /* 0x058 */ s32 unk58; // vi gamma
    /* 0x05C */ s32 unk5C; // vi gamma dither
    /* 0x060 */ s32 unk60; // vi divot
    /* 0x064 */ s32 unk64; // vi dither
    /* 0x068 */ s32 unk68; // antialias
    /* 0x06C */ s32 unk6C;
    /* 0x070 */ s32 unk70;
    /* 0x074 */ s32 unk74;
    /* 0x078 */ s32 unk78;
    /* 0x07C */ u8 pad7C[0x8C - 0x7C];
    /* 0x08C */ s32 unk8C;
    /* 0x090 */ u8 pad90[0x94 - 0x90];
    /* 0x094 */ s32 unk94; // car
    /* 0x098 */ u8 pad98[0x9C - 0x98];
    /* 0x09C */ s16 unk9C; // recording
    /* 0x09E */ u8 pad9E[0xA0 - 0x9E];
    /* 0x0A0 */ s32 unkA0;
    /* 0x0A4 */ s32 unkA4; // current game mode
    /* 0x0A8 */ s32 unkA8;
    /* 0x0AC */ s32 unkAC;
    /* 0x0B0 */ s32 unkB0;
    /* 0x0B4 */ s32 unkB4;
    /* 0x0B8 */ s32 unkB8;
    /* 0x0BC */ s32 unkBC;
    /* 0x0C0 */ s32 unkC0;
    /* 0x0C4 */ s32 unkC4;
    /* 0x0C8 */ s32 unkC8;
    /* 0x0CC */ s32 unkCC;
    /* 0x0D0 */ s32 unkD0;
    /* 0x0D4 */ s32 unkD4;
    /* 0x0D8 */ s32 unkD8;
    /* 0x0DC */ s32 unkDC;
    /* 0x0E0 */ s32 unkE0;
    /* 0x0E4 */ u8 padE4[0x17D - 0xE4];
    /* 0x17D */ u8 unk17D;
    /* 0x17E */ u8 pad17E[0x18C - 0x17E];
    /* 0x18C */ s32 unk18C;
} GameState;

extern AmgrInterface *D_80025BD8;  // uvaudiomgr_rom.o
extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern CbckInterface *D_80025BE0;  // uvcback_rom.o
extern MidiInterface *D_80025BE4;  // uvcmidi_rom.o
extern ContInterface *D_80025BE8;  // uvcont_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern UenvInterface *D_80025BF8;  // uvenv_rom.o
extern FontInterface *D_80025C00;  // uvfont_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern TerrInterface *D_80025C1C;  // uvterra_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern UdbgInterface *D_80025C58;  // uvdbg_rom.o
extern GuiInterface *D_80025C64;   // uvgui_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern SndmInterface *D_80025C78;  // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern ScrnInterface *D_80025C88;  // scrn.o
extern SkidInterface *D_80025C98;
extern RainInterface *D_80025CB4;  // rain.o
extern FlagInterface *D_80025CCC;
extern GameState D_80025CF0;
extern s32 D_80025D7C;
extern s32 D_80025E7C;
extern s32 D_8001F780;
extern f32 D_8002CC90;
extern s32 D_8002CFF0;
extern s32 D_8002CFF4;
extern s32 D_8002CFF8;
extern s32 D_8002CFFC;

extern u32 uvMemFreeTotal(void);
extern s32 uvFtGetRefCount(u32 tag, s32 idx);

typedef struct {
    u8 pad0[0x1A];
    u16 size;
} Texture;

void func_ggui_000A8(void);
void func_ggui_000B0(void);
void func_ggui_00194(GuiBar *bar);
void func_ggui_00370(GuiBar *bar);
void func_ggui_014F8(GuiBar *bar);
void func_ggui_01748(void);
void func_ggui_01A7C(void);
void func_ggui_01AD8(s32 active);
void func_ggui_01AF8(GuiField *field);
void func_ggui_01D34(GuiItem *item);
void func_ggui_01D94(GuiItem *item);
void func_ggui_01DC4(GuiItem *item);
void func_ggui_01DF4(GuiItem *item);
void func_ggui_01E24(GuiItem *item);
void func_ggui_01E50(GuiItem *item);
void func_ggui_01E7C(void);
void func_ggui_01FE0(void);
void func_ggui_02030(void (*callback)(void));
void func_ggui_0203C(GuiItem *item);
void func_ggui_02074(GuiItem *item);
void func_ggui_02088(GuiItem *item);
void func_ggui_0209C(GuiItem *item);
void func_ggui_020BC(GuiItem *item);
void func_ggui_020DC(GuiItem *item);
void func_ggui_02110(GuiItem *item);
void func_ggui_02130(GuiItem *item);
void func_ggui_02144(GuiItem *item);
void func_ggui_02158(GuiItem *item);
void func_ggui_0216C(GuiItem *item);
void func_ggui_02180(GuiItem *item);
void func_ggui_02194(void);
void func_ggui_0219C(GuiItem *item);
void func_ggui_021D4(void);
void func_ggui_021DC(s32 arg0);
void func_ggui_02358(s32 chan);
u8 func_ggui_023B0(void);
void func_ggui_023BC(GuiItem *item);

static u8 D_ggui_B00000[8];
GameGui D_ggui_B00008;
static void *D_ggui_B000AC; // dled.o
static s32 D_ggui_B000B0; // sound to preview
static s32 D_ggui_B000B4; // midi song to play
static GuiItem *D_ggui_B000B8;
static GuiItem *D_ggui_B000BC;
static GuiItem *D_ggui_B000C0;
static GuiItem *D_ggui_B000C4;
static GuiItem *D_ggui_B000C8;
static u8 D_ggui_B000D0[0x10]; // unreferenced

void func_ggui_00000(GameguiInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_ggui_000A8;
    iface->open = func_ggui_000B0;
    iface->update = func_ggui_01748;
    iface->draw = func_ggui_01A7C;
    iface->setActive = func_ggui_01AD8;
    iface->reset = func_ggui_01E7C;
    iface->setFont = func_ggui_01FE0;
    iface->setCallback = func_ggui_02030;
    iface->install = func_ggui_02358;
    iface->isActive = func_ggui_023B0;
    iface->state = &D_ggui_B00008;
}

void func_ggui_000A8(void) {
}

void func_ggui_000B0(void) {
    GuiBar *bar;

    if (D_80025E7C != 0) {
        D_ggui_B00008.mode = 1;
        func_ggui_01E7C();
        bar = D_80025C64->getBar(D_80025C64->newBar());
        D_80025C64->barSetName(bar, "N E E D   F O R   S P E E D");
        D_80025C64->addBar(&D_ggui_B00008.screen, bar);
        func_ggui_00194(bar);
        func_ggui_00370(bar);
        func_ggui_014F8(bar);
        D_80025C84->addMenu(bar);
    }
}

void func_ggui_00194(GuiBar *bar) {
    GuiMenu *menu;
    GuiField *field;

    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "race");
    D_80025C64->barAddMenu(bar, menu);
    D_80025C80->addField(menu, "num players", 0x12, 1.0f, 4.0f, &D_80025CF0.unk24, &field);
    D_80025C80->addField(menu, "ai", 0x12, 0.0f, 7.0f, &D_80025CF0.unk28, &field);
    D_80025C80->addField(menu, "ai record", 0x12, 0.0f, 1.0f, &D_80025CF0.unk3C, &field);
    D_80025C80->addField(menu, "steer assist", 0x12, 0.0f, 1.0f, &D_80025CF0.unk40, &field);
    D_80025C80->addButton(menu, "* play *", func_ggui_01E24);
    D_80025C80->addButton(menu, "* battle *", func_ggui_01E50);
}

static s32 D_ggui_D00000 = 1;
static s32 D_ggui_D00004 = 1;
static s32 D_ggui_D00008 = 0;
static f32 D_ggui_D0000C = 0.0f;
static char *D_ggui_D00010[] = { "DEFAULT", "POINT", "AVERAGE", "BILERP" };
static char *D_ggui_D00020[] = { "DEFAULT", "NONE", "PERSP" };
static char *D_ggui_D0002C[] = { "DEFAULT", "CLAMP", "SHARPEN", "DETAIL" };
static char *D_ggui_D0003C[] = { "DEFAULT", "TRILINEAR", "BILINEAR", "NONE" };
static char *D_ggui_D0004C[] = { "60 Hz", "30 Hz", "20 Hz", "15 Hz", "12 Hz" };
static char *D_ggui_D00060[] = { "NONE", "FONTS", "RECTS", "BOTH" };

void func_ggui_00370(GuiBar *bar) {
    GuiMenu *menu;
    GuiField *field;
    s32 pad;
    PlyrInterface *plyr;

    plyr = uvModuleGetLoaded('plyr');
    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "dbg");
    D_80025C64->barAddMenu(bar, menu);
    D_80025C80->addField(menu, "open cars", 0x12, 1.0f, 12.0f, &D_8002CFF4, &field);
    D_80025C80->addField(menu, "open tracks", 0x12, 1.0f, 7.0f, &D_8002CFF0, &field);
    D_80025C80->addField(menu, "open mtracks", 0x12, 1.0f, 9.0f, &D_8002CFFC, &field);
    D_80025C80->addField(menu, "open tourns", 0x12, 1.0f, 4.0f, &D_8002CFF8, &field);
    D_ggui_B000C0 = D_80025C80->addField(menu, "play sfx", 0x12, 0.0f, D_80025BF4->count() - 1, &D_ggui_B000B0, &field);
    D_80025C64->fieldSetCallback(field, func_ggui_01AF8);
    D_80025C64->itemSetCallback(D_80025C80->addField(menu, "play midi", 0x12, 0.0f, D_80025BE4->count() - 1, &D_ggui_B000B4, &field), 3, func_ggui_01D34);
    D_80025C80->addButton(menu, "txtcount", func_ggui_023BC);
    {
        static char *D_ggui_D00070[] = {
            "NONE",      "PERF BRIEF", "PERF FONT",  "PERF BARS", "PERF TIMES", "PERF BOTH",
            "PERF PRINTF", "MEM DEBUG", "MEM VIEWER", "ZBUFFER", "CHAN TIMES", "CULL DEBUG",
            "FREE MEM",  "ANTIALIAS",  "SFX DEBUG",  "SFX DEBUG2",
        };

        D_80025C80->addField(menu, "debug", 2, 0, 15.0f, &D_80025CF0.unk0, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D00070);
    }
    {
        static char *D_ggui_D000B0[] = { "NONE", "HZ", "ALL" };

        D_80025C80->addField(menu, "frate disp", 0x12, 0.0f, 2.0f, &D_80025CF0.unkBC, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000B0);
    }
    D_80025C80->addField(menu, "defaultmaterial", 0x12, 0.0f, 1.0f, &D_80025CF0.unk34, &field);
    D_80025C80->addField(menu, "abort mode", 0x12, 0.0f, 1.0f, &D_80025CF0.unkB0, &field);
    D_80025C80->addField(menu, "plyr lead", 0x11, 0.0f, 25000.0f, &D_80025CF0.unk2C, &field);
    D_80025C80->addField(menu, "dbg mx speed", 0x11, 0.1f, 300.0f, &D_80025CF0.unk30, &field);
    D_80025C80->addField(menu, "hud", 0x12, 0.0f, 3.0f, &D_80025CF0.unkB8, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D00060);
    {
        static char *D_ggui_D000BC[] = { "NONE", "CUR CAR", "ALL CARS" };

        D_80025C80->addField(menu, "ai dbg", 0x12, 0.0f, 2.0f, &D_80025CF0.unk38, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000BC);
    }
    {
        static char *D_ggui_D000C8[] = { "NONE", "INT", "NON INT" };

        D_80025C80->addField(menu, "profiling", 0x12, 0.0f, 2.0f, &D_8001F780, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000C8);
    }

    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "opts");
    D_80025C64->barAddMenu(bar, menu);
    if (plyr != NULL) {
        D_80025C80->addField(menu, "speed scale", 0x11, 0.0f, 1.0f, plyr->speedScale, &field);
    }
    D_80025C80->addField(menu, "mindt", 0x11, 0.01f, 1.0f, &D_8002CC90, &field);
    D_80025C80->addField(menu, "inf laps", 0x12, 0.0f, 1.0f, &D_80025CF0.unkB4, &field);
    D_80025C80->addField(menu, "max txts", 0x12, 1.0f, 500.0f, &D_80025CF0.unk4, &field);
    D_80025C80->addField(menu, "music", 2, 0, 8.0f, &D_80025CF0.unk18, &field);
    D_80025C80->addField(menu, "sfx", 2, 0, 8.0f, &D_80025CF0.unk1C, &field);
    D_80025C80->addField(menu, "suspension", 0x12, 0.0f, 1.0f, &D_80025CF0.unkC0, &field);
    {
        static char *D_ggui_D000D4[] = { "NONE", "TRANSPARENT", "OPAQUE" };

        D_80025C80->addField(menu, "tile sort", 0x12, 0.0f, 2.0f, &D_80025CF0.unkC4, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000D4);
    }
    D_80025C80->addButton(menu, "replay", func_ggui_0219C);
    {
        static char *D_ggui_D000E0[] = { "RECORDER OFF", "RECORDER ON" };

        D_80025C80->addField(menu, "recordintro", 0x12, 0.0f, 1.0f, &D_80025CF0.unkA0, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000E0);
    }
    {
        static char *D_ggui_D000E8[] = {
            "CAR CLASS C 1", "CAR CLASS C 2", "CAR CLASS C 3", "CAR CLASS B 4",
            "CAR CLASS B 5", "CAR CLASS B 6", "CAR CLASS A 7", "CAR CLASS A 8",
            "CAR CLASS A 9", "CAR BONUS 10",  "CAR BONUS 11",  "BATTLE CAR",
        };

        D_80025C80->addField(menu, "car", 0x12, 0.0f, 11.0f, &D_80025CF0.unk94, &field);
        D_80025C64->fieldSetLabels(field, D_ggui_D000E8);
    }
    D_80025C80->addField(menu, "shadow", 0x12, 0.0f, 1.0f, &D_80025CF0.unkCC, &field);
    D_80025C80->addField(menu, "loscheckoff", 0x12, 0.0f, 1.0f, &D_80025CF0.unkD4, &field);
    D_80025C80->addField(menu, "vel cam", 0x12, 0.0f, 1.0f, &D_80025CF0.unkD8, &field);
    D_80025C80->addField(menu, "drawingoff", 0x12, 0.0f, 1.0f, &D_80025CF0.unkDC, &field);
    D_80025C80->addField(menu, "glare", 0x12, 0.0f, 1.0f, &D_80025CF0.unkA8, &field);
    D_80025C80->addField(menu, "framerate", 0x12, 0.0f, 4.0f, &D_80025CF0.unkAC, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D0004C);

    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "disp");
    D_80025C64->barAddMenu(bar, menu);
    D_80025C80->addField(menu, "masks", 0x12, 0, 1, &D_80025CF0.unk54, &field);
    D_80025C80->addField(menu, "vi gamma", 0x12, 0.0f, 1.0f, &D_80025CF0.unk58, &field);
    D_80025C80->addField(menu, "vi gamdith", 0x12, 0.0f, 1.0f, &D_80025CF0.unk5C, &field);
    D_80025C80->addField(menu, "vi divot", 0x12, 0.0f, 1.0f, &D_80025CF0.unk60, &field);
    D_80025C80->addField(menu, "vi dither", 0x12, 0.0f, 1.0f, &D_80025CF0.unk64, &field);
    D_80025C80->addField(menu, "antialias", 0x12, 0.0f, 1.0f, &D_80025CF0.unk68, &field);
    D_80025C80->addField(menu, "txtfilter", 0x12, 0.0f, 3.0f, &D_80025CF0.unk6C, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D00010);
    D_80025C80->addField(menu, "txtpersp", 0x12, 0.0f, 2.0f, &D_80025CF0.unk70, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D00020);
    D_80025C80->addField(menu, "txtdetail", 0x12, 0.0f, 3.0f, &D_80025CF0.unk74, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D0002C);
    D_80025C80->addField(menu, "mipmap", 0x12, 0.0f, 3.0f, &D_80025CF0.unk78, &field);
    D_80025C64->fieldSetLabels(field, D_ggui_D0003C);
    D_ggui_B000B8 = D_80025C80->addField(menu, "x scale", 2, 0.0f, 2.0f, &D_ggui_D00000, &field);
    D_ggui_B000BC = D_80025C80->addField(menu, "y scale", 2, 0.0f, 2.0f, &D_ggui_D00004, &field);
    D_80025C80->addField(menu, "brightness", 0x11, -1.0f, 1.0f, &D_ggui_D0000C, &field);

    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "dsbl");
    D_80025C64->barAddMenu(bar, menu);
    D_80025C80->addField(menu, "good framerate", 0x12, 0.0f, 1.0f, &D_80025CF0.unkD0, &field);
    D_80025C80->addButton(menu, "no midi", func_ggui_01D94);
    D_80025C80->addButton(menu, "no sfx", func_ggui_01DC4);
    D_80025C80->addButton(menu, "no snd", func_ggui_01DF4);
    if (D_80025C70 != NULL) {
        D_80025C80->addField(menu, "no particles", 0x12, 0.0f, 1.0f, D_80025C70->noParticles, &field);
    }
    if (D_80025BEC != NULL) {
        D_80025C80->addField(menu, "no dobjs", 0x12, 0.0f, 1.0f, D_80025BEC->noDobjs, &field);
    }
    if (D_80025BF8 != NULL) {
        D_80025C80->addField(menu, "no fog", 0x12, 0.0f, 1.0f, D_80025BF8->noFog, &field);
        D_80025C80->addField(menu, "no envdraw", 0x12, 0.0f, 1.0f, D_80025BF8->noEnvDraw, &field);
    }
    if (D_80025C1C != NULL) {
        D_80025C80->addField(menu, "no sobjs", 0x12, 0.0f, 1.0f, D_80025C1C->noSobjs, &field);
        D_80025C80->addField(menu, "no tobjs", 0x12, 0.0f, 1.0f, D_80025C1C->noTobjs, &field);
    }
    if (D_80025C44 != NULL) {
        D_80025C80->addField(menu, "no transp", 0x12, 0.0f, 1.0f, D_80025C44->noTransp, &field);
    }
    if (D_80025C98 != NULL) {
        D_80025C80->addField(menu, "no skid", 0x12, 0.0f, 1.0f, D_80025C98->noSkid, &field);
    }
    if (D_80025CB4 != NULL) {
        D_80025C80->addField(menu, "no rain", 0x12, 0.0f, 1.0f, D_80025CB4->noRain, &field);
    }
    if (D_80025C88 != NULL) {
        D_80025C80->addField(menu, "no brdr", 0x12, 0.0f, 1.0f, D_80025C88->noBorder, &field);
    }
    if (plyr != NULL) {
        D_80025C80->addField(menu, "no hud", 0x12, 0.0f, 1.0f, plyr->noHud, &field);
    }
    if (D_80025CCC != NULL) {
        D_80025C80->addField(menu, "no flag", 0x12, 0.0f, 1.0f, D_80025CCC->noFlag, &field);
    }
}

void func_ggui_014F8(GuiBar *bar) {
    GuiMenu *menu;

    menu = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(menu, "tools");
    D_80025C64->barAddMenu(bar, menu);
    D_ggui_B000C4 = D_80025C80->addButton(menu, "models", func_ggui_0203C);
    D_ggui_B000C8 = D_80025C80->addButton(menu, "cars", func_ggui_0203C);
    D_80025C80->addButton(menu, "ufo", func_ggui_02074);
    D_80025C80->addButton(menu, "intro", func_ggui_020DC);
    D_80025C80->addButton(menu, "demo", func_ggui_0209C);
    D_80025C80->addButton(menu, "credits", func_ggui_020BC);
    D_80025C80->addButton(menu, "victory", func_ggui_02110);
    D_80025C80->addButton(menu, "taskedit", func_ggui_02130);
    D_80025C80->addButton(menu, "aiedit", func_ggui_02088);
    D_80025C80->addButton(menu, "texture view", func_ggui_02144);
    D_80025C80->addButton(menu, "color bars", func_ggui_02158);
    D_80025C80->addButton(menu, "selection", func_ggui_0216C);
    D_80025C80->addButton(menu, "prof car", func_ggui_02180);
}

void func_ggui_01748(void) {
    s32 i;

    if (D_80025E7C == 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (D_80025BE8->buttonCheck(i, 0x20) && D_80025BE8->buttonCheck(i, 0x10)) {
            if (D_80025C64 == NULL) {
                if (uvMemFreeTotal() < 150000) {
                    return;
                }
                D_80025C64 = uvModuleGet('ugui');
                D_ggui_B000AC = uvModuleGet('dled');
                uvFtAcquire('UVFT', 3);
            }
            if (D_80025C64 != NULL) {
                D_80025C64->setProp(&D_ggui_B00008.screen, 0x10, i);
                D_80025D7C = i;
            }
            break;
        }
    }
    if (D_80025BE8->buttonPress(D_ggui_B00008.screen.contIdx, 0x800) && D_ggui_B00008.callback != NULL) {
        switch (D_ggui_B00008.mode) {
            case 0:
                D_ggui_B00008.active = 1;
                break;
            case 1:
                D_ggui_B00008.active = 1;
                break;
            case 2:
                D_ggui_B00008.active = 0;
                break;
        }
        if (D_ggui_B00008.active) {
            if (D_80025C64 == NULL && uvMemFreeTotal() < 150000) {
                D_ggui_B00008.active = 0;
                return;
            }
            func_ggui_01E7C();
            D_ggui_B00008.callback();
            D_ggui_B00008.active = 1;
            D_80025C64->unk34(0);
            D_ggui_B00008.mode = 2;
        } else {
            D_ggui_B00008.mode = 0;
        }
    }
    if (D_80025BE8->buttonPress(D_ggui_B00008.screen.contIdx, 0x400)) {
        switch (D_ggui_B00008.mode) {
            case 0:
                D_ggui_B00008.active = 1;
                break;
            case 1:
                D_ggui_B00008.active = 0;
                break;
            case 2:
                D_ggui_B00008.active = 1;
                break;
        }
        if (D_ggui_B00008.active) {
            if (D_80025C64 == NULL && uvMemFreeTotal() < 150000) {
                D_ggui_B00008.active = 0;
                return;
            }
            func_ggui_01E7C();
            func_ggui_000B0();
            D_80025C64->unk34(0);
            D_ggui_B00008.mode = 1;
            D_ggui_B00008.active = 1;
        } else {
            D_ggui_B00008.mode = 0;
        }
    }
    if (D_ggui_B00008.active) {
        D_80025C64->setCursor(&D_ggui_B00008.screen, 1);
        D_80025C64->update(&D_ggui_B00008.screen);
    }
}

void func_ggui_01A7C(void) {
    if (D_ggui_B00008.active) {
        D_80025C64->draw(&D_ggui_B00008.screen);
    } else {
        D_80025C00->genDlist();
    }
}

void func_ggui_01AD8(s32 active) {
    if (D_80025E7C != 0) {
        D_ggui_B00008.active = active;
    }
}

// previews the selected sound effect
void func_ggui_01AF8(GuiField *field) {
    static s32 D_ggui_D00118 = -1;
    static s32 D_ggui_D0011C = -1;
    f32 pitch;

    if (D_ggui_B000C0->inUse == 3) {
        if (D_ggui_D00118 != -1) {
            D_80025BF4->free(D_ggui_D00118);
        }
        D_ggui_D0011C = -1;
        D_ggui_D00118 = -1;
        return;
    }
    if (D_ggui_D0011C != D_ggui_B000B0) {
        if (D_ggui_D00118 != -1) {
            D_80025BF4->free(D_ggui_D00118);
        }
        D_80025C64->fieldSetName(field, D_80025C78->sfxName(D_ggui_B000B0));
        D_ggui_D00118 = D_80025BF4->alloc();
        if (D_ggui_D00118 != -1) {
            D_ggui_D0011C = D_ggui_B000B0;
            D_80025BF4->setSound(D_ggui_D00118, D_ggui_B000B0);
            D_80025BF4->props(D_ggui_D00118, 5, 0, 0);
            pitch = D_80025C78->sampleRate(D_ggui_B000B0) / 22050.0f;
            if (pitch < 0.0001f) {
                pitch = 0.0001f;
            } else if (pitch > 2.0f) {
                pitch = 2.0f;
            }
            D_80025BF4->setPitch(D_ggui_D00118, pitch);
            D_80025BF4->play(D_ggui_D00118);
        }
    }
}

void func_ggui_01D34(GuiItem *item) {
    GuiField *field = item->field;

    if (field->inUse != 1) {
        D_80025C78->playMidi(D_ggui_B000B4);
        D_80025C78->unk38(0);
    }
}

void func_ggui_01D94(GuiItem *item) {
    D_80025BE4->stop();
}

void func_ggui_01DC4(GuiItem *item) {
    D_80025BF4->stopAll();
}

void func_ggui_01DF4(GuiItem *item) {
    D_80025BD8->stop();
}

void func_ggui_01E24(GuiItem *item) {
    if (D_80025CF0.unk24 >= 2) {
        D_80025CF0.unk28 = 0;
    }
    D_80025CF0.unk8 = 5;
}

void func_ggui_01E50(GuiItem *item) {
    if (D_80025CF0.unk24 < 2) {
        D_80025CF0.unk24 = 2;
    }
    D_80025CF0.unk8 = 6;
}

void func_ggui_01E7C(void) {
    s32 font;

    font = D_80025CF0.unk8C;
    if (D_80025CF0.unk18C != 0) {
        if (D_80025C64 == NULL) {
            D_80025C64 = uvModuleGet('ugui');
            D_ggui_B000AC = uvModuleGet('dled');
            uvFtAcquire('UVFT', 3);
        }
        D_80025C64->init(&D_ggui_B00008.screen);
        D_80025C64->setBounds(&D_ggui_B00008.screen, 0x17, 0x128, 0x11, 0xDE);
        D_80025C64->setProp(&D_ggui_B00008.screen, 1, 0x8000);
        D_80025C64->setProp(&D_ggui_B00008.screen, 2, 0x4000);
        D_80025C64->setProp(&D_ggui_B00008.screen, 0x11, 0);
        D_80025C64->setProp(&D_ggui_B00008.screen, 0x12, 1);
        D_80025C64->setProp(&D_ggui_B00008.screen, 0x10, font);
        func_ggui_01FE0();
        D_ggui_B00008.active = 0;
        D_ggui_B00008.mode = 0;
    }
}

void func_ggui_01FE0(void) {
    D_80025C64->setFont(&D_ggui_B00008.screen, -1, 3);
    D_80025C58->unk18(3);
}

void func_ggui_02030(void (*callback)(void)) {
    D_ggui_B00008.callback = callback;
}

void func_ggui_0203C(GuiItem *item) {
    if (item == D_ggui_B000C8) {
        D_80025CF0.unkE0 = 1;
    } else {
        D_80025CF0.unkE0 = 0;
    }
    D_80025CF0.unk8 = 9;
}

void func_ggui_02074(GuiItem *item) {
    D_80025CF0.unk8 = 8;
}

void func_ggui_02088(GuiItem *item) {
    D_80025CF0.unk8 = 11;
}

void func_ggui_0209C(GuiItem *item) {
    D_80025CF0.unk8 = 3;
    D_80025CF0.unkC = 2;
}

void func_ggui_020BC(GuiItem *item) {
    D_80025CF0.unk8 = 4;
    D_80025CF0.unkC = 2;
}

void func_ggui_020DC(GuiItem *item) {
    D_80025CF0.unk8 = 2;
    D_80025CF0.unk44 = 0x1B;
    D_80025CF0.unk14 = 0;
    D_80025CF0.unkC = 1;
    D_80025CF0.unk17D = 1;
}

void func_ggui_02110(GuiItem *item) {
    D_80025CF0.unk8 = 7;
    D_80025CF0.unk44 = 0x21;
}

void func_ggui_02130(GuiItem *item) {
    D_80025CF0.unk8 = 10;
}

void func_ggui_02144(GuiItem *item) {
    D_80025CF0.unk8 = 12;
}

void func_ggui_02158(GuiItem *item) {
    D_80025CF0.unk8 = 13;
}

void func_ggui_0216C(GuiItem *item) {
    D_80025CF0.unk8 = 14;
}

void func_ggui_02180(GuiItem *item) {
    D_80025CF0.unk8 = 15;
}

void func_ggui_02194(void) {
}

void func_ggui_0219C(GuiItem *item) {
    if (D_80025CF0.unk9C) {
        D_80025CF0.unk9C = 0;
        return;
    }
    D_80025CF0.unk9C = 1;
    D_80025CF0.unk8 = D_80025CF0.unkA4;
}

void func_ggui_021D4(void) {
}

// per-frame display list setup from the "disp" menu's settings
void func_ggui_021DC(s32 arg0) {
    static s32 D_ggui_D00120[] = { G_CD_MAGICSQ, G_CD_BAYER, G_CD_NOISE, G_CD_DISABLE };
    static s32 D_ggui_D00130[] = { G_AD_NOTPATTERN, G_AD_PATTERN, G_AD_NOISE, G_AD_DISABLE };
    static s32 D_ggui_D00140[] = { -1, G_TF_POINT, G_TF_AVERAGE, G_TF_BILERP };
    static s32 D_ggui_D00150[] = { -1, G_TP_NONE, G_TP_PERSP };
    static s32 D_ggui_D0015C[] = { -1, G_TD_CLAMP, G_TD_SHARPEN, G_TD_DETAIL };
    static s32 D_ggui_D0016C[] = { -1, 0xFC26A004, 0xFC887E04, 0xFC887E04 };
    static s32 D_ggui_D0017C[] = { -1, 0x1F1093FF, 0x8810F3FF, 0x8810F3FF };
    static s32 D_ggui_D0018C[] = { -1, 0x10000, 0x10000, 0 };
    Gfx **gfx;
    u32 features;

    gfx = D_80025C08->dlist();
    gDPPipeSync((*gfx)++);
    gDPSetColorDither((*gfx)++, D_ggui_D00120[D_80025CF0.unk4C]);
    gDPSetAlphaDither((*gfx)++, D_ggui_D00130[D_80025CF0.unk48]);
    D_80025C44->unk30(-1);
    if (D_80025CF0.unk68 == 0) {
        D_80025C44->unk2C(0x400000);
    }
    if (D_80025CF0.unk58 != 0) {
        features = OS_VI_GAMMA_ON;
    } else {
        features = OS_VI_GAMMA_OFF;
    }
    if (D_80025CF0.unk5C != 0) {
        features |= OS_VI_GAMMA_DITHER_ON;
    } else {
        features |= OS_VI_GAMMA_DITHER_OFF;
    }
    if (D_80025CF0.unk64 != 0) {
        features |= OS_VI_DITHER_FILTER_ON;
    } else {
        features |= OS_VI_DITHER_FILTER_OFF;
    }
    if (D_80025CF0.unk60 != 0) {
        features |= OS_VI_DIVOT_ON;
    } else {
        features |= OS_VI_DIVOT_OFF;
    }
    osViSetSpecialFeatures(features);
}

void func_ggui_02358(s32 chan) {
    s32 cback;

    D_80025BDC->get(chan, 6, &cback, 0);
    D_80025BE0->add(cback, func_ggui_021DC, 0, 0x21);
}

u8 func_ggui_023B0(void) {
    return D_ggui_B00008.active;
}

// counts the texture memory in use (the total is only read in a debugger)
void func_ggui_023BC(GuiItem *item) {
    s32 total;
    s32 i;
    s32 count;
    u16 size;

    total = 0;
    count = uvFtGetCount('UVTX');
    for (i = 0; i < count; i++) {
        if (uvFtGetRefCount('UVTX', i) > 0) {
            size = ((Texture *)uvFtGetData('UVTX', i))->size;
            total += size;
        }
    }
}

struct {
    u16 size;
    u16 unk2;
    void (*entry)(GameguiInterface *);
    s32 unk8;
    s32 unkC;
} D_ggui_D0019C = { 0x2C, 0, func_ggui_00000, 0, 0 };

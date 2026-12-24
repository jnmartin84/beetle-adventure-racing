// race.o: race logic: countdown, player and AI updates, finish, results and sounds (race)
#include "common.h"
#include "kernel.h"

typedef struct {
    s32 unk0;
    s32 unk4;
} SndHandle; // size = 0x8

typedef struct {
    f32 m[4][4];
} MtxF; // size = 0x40

typedef struct {
    s32 unk0;
    f32 unk4; // distance along the track
} TrackPos;

typedef struct {
    u8 pad0[0x100];
    TrackPos unk100;
    u8 pad108[0x118 - 0x108];
    s32 unk118;
    u8 pad11C[0x6C4 - 0x11C];
    f32 unk6C4;
} CarObj;

typedef struct {
    u8 pad0[0x404];
    s32 unk404;
    s32 unk408;
} CarAnim;

typedef struct {
    u8 pad0[0x4];
    s16 x0; // viewport
    s16 x1;
    s16 y0;
    s16 y1;
    u8 padC[0x140 - 0xC];
    s32 mode;
    u8 pad144[0x1A8 - 0x144];
    MtxF unk1A8;
    s32 unk1E8;
} Camera;

typedef struct {
    /* 0x00 */ CarObj *obj;
    /* 0x04 */ CarAnim *anim;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ Camera *cam;
    /* 0x10 */ s32 unk10; // AI driver
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 pad18[0x1D - 0x18];
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 pad1E[0x50 - 0x1E];
    /* 0x50 */ f64 unk50; // race time
    /* 0x58 */ s32 unk58; // finishing place
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ f32 unk60;
} Player;

typedef struct {
    s16 car;
    s16 color;
    u8 unk4;
    u8 unk5;
} PlayerCfg; // size = 0x6

typedef struct {
    /* 0x0000 */ u8 pad0[0x18];
    /* 0x0018 */ s32 unk18; // music
    /* 0x001C */ u8 pad1C[0x24 - 0x1C];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ u8 pad28[0x3C - 0x28];
    /* 0x003C */ s32 unk3C;
    /* 0x0040 */ u8 pad40[0x44 - 0x40];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x80 - 0x48];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86; // paused
    /* 0x0088 */ s16 unk88; // race state
    /* 0x008A */ u8 pad8A[0x90 - 0x8A];
    /* 0x0090 */ s32 unk90; // dynamics system
    /* 0x0094 */ u8 pad94[0x98 - 0x94];
    /* 0x0098 */ u8 unk98[4];
    /* 0x009C */ s16 unk9C; // replay
    /* 0x009E */ u8 pad9E[0xBC - 0x9E];
    /* 0x00BC */ s32 unkBC;
    /* 0x00C0 */ u8 padC0[0xE4 - 0xC0];
    /* 0x00E4 */ f32 unkE4; // race time
    /* 0x00E8 */ u8 padE8[0xEC - 0xE8];
    /* 0x00EC */ f32 unkEC;
    /* 0x00F0 */ u8 padF0[0xF4 - 0xF0];
    /* 0x00F4 */ MtxF unkF4;
    /* 0x0134 */ f32 unk134;
    /* 0x0138 */ PlayerCfg cfg[4];
    /* 0x0150 */ u8 pad150[0x174 - 0x150];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178[0x180 - 0x178];
    /* 0x0180 */ s32 unk180;
    /* 0x0184 */ u8 pad184[0x188 - 0x184];
    /* 0x0188 */ s32 unk188;
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x6E9C - 0x190];
    /* 0x6E9C */ s32 unk6E9C;
    /* 0x6EA0 */ u8 pad6EA0[0x6EA8 - 0x6EA0];
    /* 0x6EA8 */ u8 unk6EA8[4];
    /* 0x6EAC */ u8 pad6EAC[0x6F64 - 0x6EAC];
    /* 0x6F64 */ s32 unk6F64;
    /* 0x6F68 */ s32 unk6F68;
    /* 0x6F6C */ u8 pad6F6C[0x6F74 - 0x6F6C];
    /* 0x6F74 */ s32 unk6F74; // game mode
} GameState;

typedef struct {
    f32 unk0; // best time
    u8 pad4[0x64 - 0x4];
} TrackRecord; // size = 0x64

typedef struct {
    s32 model;
    s32 unk4;
} RaceModel;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
    Player *(*getPlayer)(s32 i);
    void (*setTriggers)(s32 count, s32 *ids, u8 **flags);
} RaceInterface;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00;
    Player *(*create)(s32 port);
    void (*update)(Player *p);
    void (*unk0C)(Player *p);
    void (*unk10)(s32 win);
    void (*unk14)(void);
    void *unk18[(0x20 - 0x18) / 4];
    void (*unk20)(Player *p);
} PlyrInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(CarObj *obj, s32);
    void *unk0C[(0x48 - 0xC) / 4];
    void (*unk48)(s32);
    void (*unk4C)(void);
} MotnInterface;

// interface table of airec.o (airc)
typedef struct {
    void *unk00;
    void (*unk04)(Player *p);
} AircInterface;

// interface table of pause.o (paus)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(void);
    void (*unk0C)(void);
} PausInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(CarAnim *anim);
} CaraInterface;

// interface table of trig.o (trig)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(f32);
} TrigInterface;

// interface table of menu.o (menu)
typedef struct {
    void *unk00[0x24 / 4];
    void (*unk24)(s32, s32, s32, s32, s32, s32, s32, s32);
    void *unk28[(0x40 - 0x28) / 4];
    void (*unk40)(s32 x, s32 y, s32 font, s32 r, s32 g, s32 b, s32 a, char *str, s32);
} MenuInterface;

// interface table of result.o (resu)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32);
    void (*unk0C)(void);
    void *unk10;
    void (*unk14)(void);
    void *unk18;
    s32 (*unk1C)(f32 time);
    void (*unk20)(s32, s32, s32);
} ResuInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x28 / 4];
    void (*unk28)(f32);
} MidiInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0x18 / 4];
    s32 (*unk18)(s32 port, s32 button);
} ContInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x94 / 4];
    void (*unk94)(u8, f32);
} EmitInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(MtxF *dst, MtxF *src);
    void *unk10[(0x28 - 0x10) / 4];
    void (*unk28)(MtxF *m, f32 angle, s32 axis);
} FmtxInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*width)(char *str);
    s32 (*height)(void);
    void *unk20[(0x28 - 0x20) / 4];
    void (*genDlist)(void);
} FontInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x74 / 4];
    void (*unk74)(void);
} GmgrInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x4C / 4];
    void (*unk4C)(s32 model, s32 (*callback)(void *, s32, s32, void *));
} ModlInterface;

// interface table of uvsprt_rom.o (SPRT)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void (*unk08)(s32 sprite);
    void *unk0C;
    void (*unk10)(s32 sprite);
    s32 (*unk14)(s32 sprite);
    s32 (*unk18)(s32 sprite);
    void (*unk1C)(s32 sprite, ...);
} SprtInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
} StrgInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*rand)(void);
} MathInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(s32 flags);
    void (*unk10)(s32 flags);
    void *unk14[(0x50 - 0x14) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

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
    void *unk00[0x8 / 4];
    void (*play)(SndHandle *h, s32 id, s32 vol, f32, f32);
    void *unk0C[(0x3C - 0xC) / 4];
    void (*unk3C)(s32);
    void *unk40[(0x4C - 0x40) / 4];
    f32 (*unk4C)(void);
    void *unk50[(0x70 - 0x50) / 4];
    void (*stop)(SndHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*init)(SndHandle *h);
    void *unkD0[(0xE4 - 0xD0) / 4];
    void (*unkE4)(s32);
} SndInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0x20 / 4];
    void (*unk20)(Camera *cam, ...);
    void *unk24;
    void (*unk28)(Camera *cam, MtxF *m);
    void (*unk2C)(s32 win);
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xFC / 4];
    void (*unkFC)(char *name, s32 timer, s32 y);
} MiscInterface;

typedef struct {
    u8 pad0[0x12];
    u8 unk12;
} SceneInfo;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unk0C)(s32 track);
    void *unk10[(0x2C - 0x10) / 4];
    SceneInfo *unk2C;
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 layout, Camera **cams);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(void);
    void (*unk14)(void);
    void *unk18;
    s32 (*unk1C)(s32 port, s32 button);
    void *unk20[(0x28 - 0x20) / 4];
    s32 (*unk28)(s32 port, s32 button);
} RplyInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00;
    void (*unk04)(s32, f32, f32);
    void *unk08;
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(s32 win);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(void);
    void (*unk28)(void);
    void (*unk2C)(CarObj *obj);
    s32 (*unk30)(f32, TrackPos *pos, CarAnim *anim);
} AimdInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(Player *p);
    void *unk10[(0x34 - 0x10) / 4];
    void (*unk34)(s32, s32);
    void *unk38;
    s32 (*unk3C)(void);
    void *unk40[(0x4C - 0x40) / 4];
    void (*unk4C)(Player *p, s32 i);
} CaudInterface;

extern MidiInterface *D_80025BE4; // uvcmidi_rom.o
extern ContInterface *D_80025BE8; // uvcont_rom.o
extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern ModlInterface *D_80025C10; // uvmodel_rom.o
extern SprtInterface *D_80025C14; // uvsprt_rom.o
extern StrgInterface *D_80025C18; // uvstring_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern UdynInterface *D_80025C54; // uvdyn_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern SndInterface *D_80025C78;  // snd.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern RplyInterface *D_80025C90; // replay.o
extern AimdInterface *D_80025CAC; // ai.o
extern CaudInterface *D_80025CC4; // caraudio.o
extern GameState D_80025CF0;
extern TrackRecord D_8002CDE8[];

static s32 D_race_B00000;
static s32 D_race_B00004;
static s32 *D_race_B00008;
static u8 **D_race_B0000C;
static struct {
    Player *players[4];
    s32 count;
} D_race_B00010;
static PlyrInterface *D_race_B00024;
static MotnInterface *D_race_B00028;
static AircInterface *D_race_B0002C;
static PausInterface *D_race_B00030;
static CaraInterface *D_race_B00034;
static TrigInterface *D_race_B00038;
static MenuInterface *D_race_B0003C;
static ResuInterface *D_race_B00040;
static s16 D_race_B00044;
static s16 D_race_B00046;
static s32 D_race_B00048;
static SndHandle D_race_B00050;
static SndHandle D_race_B00058;
static SndHandle D_race_B00060;
static SndHandle D_race_B00068;
static SndHandle D_race_B00070;
static SndHandle D_race_B00078;
static SndHandle D_race_B00080;
static SndHandle D_race_B00088;
static SndHandle D_race_B00090;
static SndHandle D_race_B00098;
static SndHandle D_race_B000A0;
static SndHandle D_race_B000A8;
static SndHandle D_race_B000B0;
static SndHandle D_race_B000B8;
static s32 D_race_B000C0;
static s32 D_race_B000C4;
static s32 D_race_B000C8;
static s32 D_race_B000CC;
static s32 D_race_B000D0;

char *D_race_D00000[3][3] = {
    { "Easy", "Medium", "Hard" },
    { "Einfach", "Mittel", "Schwierig" },
    { "Facile", "Moyen", "Difficile" },
};

char *D_race_D00024[3] = { "Get Ready", "Auf die Pl@tze", "A vos marques..." };

char *D_race_D00030[3][4] = {
    { "Novice Circuit", "Advanced Circuit", "Pro Circuit", "Bonus Circuit" },
    { "Anf@nger-Kurs", "Fortgeschr.-Kurs", "Profi-Kurs", "Bonus-Kurs" },
    { "Circuit Espoir", "Circuit Confirm)", "Circuit Pro", "Circuit Bonus" },
};

f32 D_race_D00060 = 10.0f;
s32 D_race_D00064 = 1;
s32 D_race_D00068 = 1;
s32 D_race_D0006C = 1;
s32 D_race_D00070 = 1;
s32 D_race_D00074 = 1;
s32 D_race_D00078 = 1;
s32 D_race_D0007C = 1;
s32 D_race_D00080 = 1;
s32 D_race_D00084 = 1;
s32 D_race_D00088 = 1;

char *D_race_D0008C[3][8] = {
    { "1st Place", "2nd Place", "3rd Place", "4th Place", "5th Place", "6th Place", "7th Place",
      "8th Place" },
    { "1. Platz", "2. Platz", "3. Platz", "4. Platz", "5. Platz", "6. Platz", "7. Platz",
      "8. Platz" },
    { "1(re place", "2e Place", "3e Place", "4e Place", "5e Place", "6e Place", "7e Place",
      "8e Place" },
};

char *D_race_D000EC[3] = { "Best Time", "Bestzeit", "Meilleur Temps" };
char *D_race_D000F8[3] = { "Your Time", "Ihre Zeit", "Votre Temps" };
char *D_race_D00104[3] = { "Track difficulty", "Schwierigkeitsgrad", "Niveau de pilotage" };
char *D_race_D00110[3] = { "Record time", "Rekordzeit", "Temps record" };
char *D_race_D0011C[3] = { "Total bonus points available", "Insges. verf$gbare Bonuspunkte",
                           "Total des points bonus disponibles" };
char *D_race_D00128[3] = { "  Points to earn a Continue", "  Punkte f$r einen Joker",
                           "  Points requis pour Joker" };
char *D_race_D00134[3] = { "  Points to earn a Bonus", "  Punkte f$r einen Bonus",
                           "  Points requis pour Bonus" };
char *D_race_D00140[3] = { "Continues available", "Joker verf$gbar", "Joker disponibles" };

s16 D_race_D0014C[6] = { 0x2B, 0x2F, 0x2D, 0x33, 0x31, 0x35 };
s16 D_race_D00158[6] = { 0x2C, 0x30, 0x2E, 0x34, 0x32, 0x36 };

RaceModel D_race_D00164[5] = { { 0xB, 2 }, { 0x3D, 5 }, { 0x32, 10 }, { 0x116, 0 }, { 0x19F, 0 } };

void func_race_00920(void);
void func_race_00AB4(void);
s32 func_race_00CC0(void);
void func_race_00EB0(void);
void func_race_011BC(void);
void func_race_01B3C(void);
void func_race_01E04(void);
void func_race_024D0(void);
void func_race_026D0(void);
void func_race_02864(void);
void func_race_02AAC(void);
void func_race_02CE0(char *str);
void func_race_02E98(void);
void func_race_030D0(void);
void func_race_03268(void);
void func_race_03350(void);
void func_race_03358(void);
Player *func_race_0348C(s32 i);
void func_race_034C4(void);
void func_race_035C8(Player **players);
void func_race_0367C(s32 model);
void func_race_036C8(s32 count, s32 *ids, u8 **flags);
void func_race_036E4(s32 id);
void func_race_03734(void);
s32 func_race_037DC(void *obj, s32 arg1, s32 arg2, void *arg3);
void func_race_038B0(s32 circuit);
void func_race_03B6C(s32 place);
void func_race_04044(s32 arg0);
void func_race_04194(void);

// IDO's assembler breaks scheduling ties by source line: the "AI" string address load lands after
// the third table store's address load only when it carries that store's line (the first #line);
// the second #line restores the file's real numbering. The two four-iteration flag loops are
// unrolled by IDO into one store and one constant load per flag.
void func_race_00000(RaceInterface *iface) {
    Camera *cams[4];
    s32 i;
    s32 x;
    RaceModel *m;

    uvFtSetCurrent(iface);
    iface->unload = func_race_00920;
    iface->update = func_race_030D0;
    iface->getPlayer = func_race_0348C;
    iface->setTriggers = func_race_036C8;
    iface->draw = func_race_03358;
#line 565
    D_race_B000C0 = uvTimerAlloc((s32)"AI");
#line 571
    D_race_B000D0 = uvTimerAlloc((s32)"AI POST");
    D_race_B000C4 = uvTimerAlloc((s32)"PLAYER");
    D_race_B000C8 = uvTimerAlloc((s32)"DYNSYS");
    D_race_B000CC = uvTimerAlloc((s32)"PLAYER POST");
    if (D_80025CF0.unk9C == 0) {
        D_80025CF0.unk188 = 0;
    }
    D_80025C78->init(&D_race_B00050);
    D_80025C78->init(&D_race_B00058);
    D_80025C78->init(&D_race_B00060);
    D_80025C78->init(&D_race_B00068);
    D_80025C78->init(&D_race_B00070);
    D_80025C78->init(&D_race_B00078);
    D_80025C78->init(&D_race_B00080);
    D_80025C78->init(&D_race_B00088);
    D_80025C78->init(&D_race_B00090);
    D_80025C78->init(&D_race_B00098);
    D_80025C78->init(&D_race_B000A0);
    D_80025C78->init(&D_race_B000A8);
    D_80025C78->init(&D_race_B000B0);
    D_80025C78->init(&D_race_B000B8);
    D_race_B00024 = uvModuleGet('plyr');
    D_race_B00028 = uvModuleGet('motn');
    D_race_B00030 = uvModuleGet('paus');
    D_race_B00034 = uvModuleGet('cara');
    D_race_B0003C = uvModuleGet('menu');
    D_race_B00040 = uvModuleGet('resu');
    D_race_B00038 = uvModuleGet('trig');
    D_race_B00010.count = D_80025CF0.unk24;
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk128(D_80025CF0.unk90, 0, 1.0f);
    }
    for (i = 0; i < D_race_B00010.count; i++) {
        D_race_B00010.players[i] = D_race_B00024->create(i);
        cams[i] = D_race_B00010.players[i]->cam;
        D_race_B00010.players[i]->obj->unk118 = D_80025CF0.cfg[i].unk4;
        D_race_B00028->unk08(D_race_B00010.players[i]->obj, D_80025CF0.cfg[i].car - 1);
    }
    func_race_035C8(D_race_B00010.players);
    D_80025C74->unk1C(func_race_034C4);
    D_80025C74->unk10(0);
    if (D_80025CF0.unk9C != 0) {
        D_80025BF4->unk94(0, 0.0f);
        if (D_80025CF0.unk18 != 0) {
            if (D_80025CF0.unk18 > 6) {
                D_80025BE4->unk28(0.7f);
            } else {
                switch (D_80025CF0.unk18) {
                    case 6:
                        D_80025BE4->unk28(0.625f);
                        break;
                    case 5:
                        D_80025BE4->unk28(0.5f);
                        break;
                    case 4:
                        D_80025BE4->unk28(0.375f);
                        break;
                    case 3:
                        D_80025BE4->unk28(0.25f);
                        break;
                    case 2:
                        D_80025BE4->unk28(0.125f);
                        break;
                }
            }
        }
        D_80025C90->unk10();
        func_race_00AB4();
        D_race_B00048 = 3;
        D_race_D00060 = 5.0f;
    } else {
        D_80025C78->unk3C(D_80025CF0.unk18);
        D_race_B00048 = 1;
        D_race_D00060 = 8.0f;
        D_80025C7C->unk28(D_race_B00010.players[0]->cam, &D_80025CF0.unkF4);
        D_80025BFC->unk28(&D_race_B00010.players[0]->cam->unk1A8, D_80025CF0.unk134, 'z');
        uvFtAcquire('UVBT', D_race_D0014C[D_80025C84->unk0C(D_80025CF0.unk44)]);
        uvFtAcquire('UVBT', D_race_D00158[D_80025C84->unk0C(D_80025CF0.unk44)]);
        D_race_B00046 = D_80025C14->unk04();
        D_race_B00044 = D_80025C14->unk04();
        D_80025C14->unk1C(D_race_B00044, 9, D_race_D0014C[D_80025C84->unk0C(D_80025CF0.unk44)], 0);
        D_80025C14->unk1C(D_race_B00046, 9, D_race_D00158[D_80025C84->unk0C(D_80025CF0.unk44)], 0);
        x = D_80025C14->unk14(D_race_B00044) / 2;
        D_80025C14->unk18(D_race_B00044);
        D_80025C14->unk1C(D_race_B00044, 2, 160 - x, 138, 11, 1, 12, 0, 3, 0, 0);
        x = D_80025C14->unk14(D_race_B00046) / 2;
        D_80025C14->unk18(D_race_B00046);
        D_80025C14->unk1C(D_race_B00046, 2, 160 - x, 138, 11, 1, 12, 0, 3, 0, 0);
    }
    D_80025C88->setup(1, cams);
    for (i = 0; i < D_race_B00010.count; i++) {
        D_race_B00010.players[i]->cam->mode = D_race_B00048;
    }
    D_80025CF0.unk88 = D_race_B00048;
    for (m = D_race_D00164; m < &D_race_D00164[5]; m++) {
        func_race_0367C(m->model);
    }
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk98[i] = 1;
    }
}

void func_race_00920(void) {
    s32 i;

    D_80025C78->stop(&D_race_B00050);
    D_80025C78->stop(&D_race_B00058);
    D_80025C78->stop(&D_race_B00060);
    D_80025C78->stop(&D_race_B00068);
    D_80025C78->stop(&D_race_B00070);
    D_80025C78->stop(&D_race_B00078);
    D_80025C78->stop(&D_race_B00080);
    D_80025C78->stop(&D_race_B00088);
    D_80025C78->stop(&D_race_B00090);
    D_80025C78->stop(&D_race_B00098);
    D_80025C78->stop(&D_race_B000A0);
    D_80025C78->stop(&D_race_B000A8);
    D_80025C78->stop(&D_race_B000B0);
    D_80025C78->stop(&D_race_B000B8);
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk98[i] = 0;
    }
}

void func_race_00AB4(void) {
    s32 i;
    Player *p;

    uvModuleRelease('UVTP');
    uvModuleRelease('UVTX');
    uvModuleRelease('UVMD');
    uvModuleRelease('UVTR');
    uvModuleRelease('UVCT');
    uvModuleRelease('UVAN');
    uvModuleRelease('UVDS');
    uvModuleRelease('UVBT');
    uvModuleRelease('UVFT');
    uvModuleRelease('UVRW');
    uvModuleRelease('UVEN');
    uvModuleRelease('UVTS');
    uvModuleRelease('UVPX');
    uvModuleRelease('UVTT');
    uvModuleRelease('UVVL');
    if (D_80025C84->unk2C->unk12 != 0) {
        D_80025CAC = uvModuleGet('aimd');
    }
    if (D_80025CF0.unk3C != 0) {
        D_race_B0002C = uvModuleGet('airc');
    }
    D_80025CF0.unk6EA8[0] = 0;
    D_80025CF0.unk6EA8[1] = 0;
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk120(D_80025CF0.unk90);
    }
    for (i = 0; i < D_race_B00010.count; i++) {
        p = D_race_B00010.players[i];
        if (D_80025CAC != NULL) {
            p->unk10 = D_80025CAC->unk30(p->obj->unk6C4, &p->obj->unk100, p->anim);
        } else {
            p->unk10 = 0;
        }
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk04(0, 0.0f, 0.0f);
    }
    D_race_D0006C = 1;
}

s32 func_race_00CC0(void) {
    s32 i;

    if (D_80025CF0.unk9C == 0 && D_80025CF0.unk86 == 0 && (D_80025CF0.unk88 == 0 || D_80025CF0.unk88 == 3)) {
        for (i = 0; i < D_race_B00010.count; i++) {
            if (D_race_B00010.players[i]->unk58 == 0 && D_race_B00010.players[i]->unk1D == 0 &&
                D_80025C90->unk1C(i, 0x1000) != 0) {
                D_80025C90->unk0C(D_80025CF0.unk86 == 0);
            }
        }
    }
    if (D_80025CF0.unk86 != 0) {
        if (D_80025CF0.unk9C == 0) {
            D_race_B00030->unk08();
        }
        for (i = 0; i < D_race_B00010.count; i++) {
            D_80025CC4->unk0C(D_race_B00010.players[i]);
            D_race_B00024->unk20(D_race_B00010.players[i]);
        }
        if (D_80025CC4->unk3C() == 8) {
            D_80025C78->unkE4(0x2E);
            D_80025C78->unkE4(0x33);
        }
        return 1;
    }
    return 0;
}

void func_race_00EB0(void) {
    s32 i;

    if (func_race_00CC0() == 0) {
        uvTimerStart(D_race_B000C0);
        if (D_80025CAC != NULL) {
            D_80025CAC->unk0C();
            D_80025CAC->unk2C(D_race_B00010.players[0]->obj);
        }
        uvTimerStop(D_race_B000C0);
        uvTimerStart(D_race_B000C4);
        for (i = 0; i < D_race_B00010.count; i++) {
            D_race_B00024->update(D_race_B00010.players[i]);
            D_race_B00038->unk1C(D_race_B00010.players[i]->obj->unk100.unk4);
            D_80025CC4->unk4C(D_race_B00010.players[i], i);
        }
        uvTimerStop(D_race_B000C4);
        uvTimerStart(D_race_B000C8);
        if (D_80025CF0.unk90 != 0) {
            D_80025C54->unk0C(0, D_80025CF0.unk80);
            D_80025C54->unk124(D_80025CF0.unk90);
        }
        uvTimerStop(D_race_B000C8);
        D_race_B00028->unk4C();
        uvTimerStart(D_race_B000CC);
        for (i = 0; i < D_race_B00010.count; i++) {
            D_race_B00024->unk0C(D_race_B00010.players[i]);
        }
        uvTimerStop(D_race_B000CC);
        for (i = 0; i < D_race_B00010.count; i++) {
            if (D_race_B00010.players[i]->unk58 != 0) {
                D_race_B00010.players[i]->cam->mode = 5;
            }
        }
        uvTimerStart(D_race_B000D0);
        if (D_80025CAC != NULL) {
            D_80025CAC->unk24();
        }
        if (D_race_B0002C != NULL) {
            D_race_B0002C->unk04(D_race_B00010.players[0]);
        }
        uvTimerStop(D_race_B000D0);
        if (D_race_D00060 >= 0.0f) {
            D_race_D00060 -= D_80025CF0.unk80;
        }
        D_80025CF0.unkE4 += D_80025CF0.unk80;
        if (D_80025CF0.unkE4 > 5999.99f) {
            D_80025CF0.unkE4 = 5999.99f;
        }
    }
}

void func_race_011BC(void) {
    static s32 D_race_D00198[4] = { 0 };
    static char *D_race_D001A8[3] = { "You Set A New Record!", "Neuer Rekord!", "Record battu !" };
    s32 i;
    s32 cx;
    s32 cy;
    s32 vw;
    s32 vh;
    s32 y;
    s32 t;
    char *str;
    s32 w;
    s32 f;
    char buf[36];

    for (i = 0; i < D_race_B00010.count; i++) {
        if ((D_race_B00010.players[i]->unk58 != 0 || D_race_B00010.players[i]->unk1D != 0) &&
            D_80025CF0.unk9C == 0 && D_80025CF0.unk6E9C == 0) {
            cx = D_race_B00010.players[i]->cam->x0;
            cy = D_race_B00010.players[i]->cam->y0;
            vh = D_race_B00010.players[i]->cam->y1 - cy + 1;
            vw = D_race_B00010.players[i]->cam->x1 - cx + 1;
            cx += vw / 2;
            cy += vh / 2;
            if (D_race_B00010.players[i]->unk60 < 0.0f) {
                D_race_B00010.players[i]->unk5C = 1;
            }
            D_race_B00010.players[i]->unk60 -= D_80025CF0.unk80;
        }
        if (D_race_B00010.players[i]->unk58 != 0 && D_80025CF0.unk9C == 0 && D_80025CF0.unk6E9C == 0) {
            if (D_80025CF0.unk6F74 != 5) {
                D_80025C00->set(0);
                str = D_race_D0008C[D_80025CF0.unk174][D_race_B00010.players[i]->unk58 - 1];
                w = D_80025C00->width(str);
                D_race_B0003C->unk40(cx - w / 2, cy + D_80025C00->height(), 0, 0xFB, 0xCC, 0x1E, 0xFF, str, 1);
                if (D_race_D00084 != 0) {
                    func_race_03B6C(D_race_B00010.players[i]->unk58);
                    D_race_D00084 = 0;
                }
            } else {
                char fmt1[20] = "%2.2d:%02.2d.%02.2d";
                char fmt2[20] = "%2.2d:%02.2d.%02.2d";

                if (D_80025CF0.unk174 == 2) {
                    fmt1[5] = '\'';
                    fmt2[5] = '\'';
                    fmt1[12] = '"'; fmt2[12] = '"';
                }
                t = D_8002CDE8[D_80025C84->unk0C(D_80025CF0.unk44)].unk0;
                f = (D_8002CDE8[D_80025C84->unk0C(D_80025CF0.unk44)].unk0 - t) * 100.0f;
                D_80025C18->sprintf(buf, fmt1, t / 60, t % 60, f);
                D_80025C00->set(0);
                D_race_B0003C->unk40(160 - D_80025C00->width(D_race_D000EC[D_80025CF0.unk174]) / 2, 160, 0, 0x1E,
                                     0xE3, 0xFF, 0xFF, D_race_D000EC[D_80025CF0.unk174], 1);
                D_80025C00->set(1);
                y = 160 - D_80025C00->height() * 2;
                D_race_B0003C->unk40(160 - D_80025C00->width(buf) / 2, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
                t = D_race_B00010.players[i]->unk50;
                f = (D_race_B00010.players[i]->unk50 - t) * 100.0;
                D_80025C18->sprintf(buf, fmt2, t / 60, t % 60, f);
                D_80025C00->set(0);
                D_race_B0003C->unk40(160 - D_80025C00->width(D_race_D000F8[D_80025CF0.unk174]) / 2, 100, 0, 0x1E,
                                     0xE3, 0xFF, 0xFF, D_race_D000F8[D_80025CF0.unk174], 1);
                D_80025C00->set(1);
                y = 100 - D_80025C00->height() * 2;
                D_race_B0003C->unk40(160 - D_80025C00->width(buf) / 2, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
            }
            if ((D_race_D00198[i] = D_race_B00040->unk1C(D_race_B00010.players[i]->unk50)) != 0 &&
                D_race_B00010.players[i]->unk60 < 3.0f) {
                D_80025C00->set(1);
                if (D_80025CF0.unk6F74 == 5) {
                    cy = y - D_80025C00->height();
                }
                w = D_80025C00->width(D_race_D001A8[D_80025CF0.unk174]);
                D_race_B0003C->unk40(cx - w / 2, cy - D_80025C00->height(), 1, 0xFB, 0xCC, 0x1E, 0xFF,
                                     D_race_D001A8[D_80025CF0.unk174], 1);
                if (D_race_D00080 != 0) {
                    D_80025C78->play(&D_race_B000B8, 0xC5, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                    D_race_D00080 = 0;
                }
            }
        }
    }
    if (D_race_D00060 > 0.0f) {
        if (D_race_D00070 != 0) {
            D_80025C78->play(&D_race_B00088, 0x6D, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            D_race_D00070 = 0;
        }
        if (D_80025CF0.unk86 == 0) {
            char *go[3] = { "GO!", "LOS!", "GO!" };
            char *s;

            s = go[D_80025CF0.unk174];
            func_race_02CE0(s);
        }
    } else {
        D_80025C78->stop(&D_race_B00088);
    }
}

void func_race_01B3C(void) {
    MtxF m;
    s32 i;
    Camera *cams[4];

    D_80025BFC->unkC(&m, &D_race_B00010.players[0]->cam->unk1A8);
    m.m[3][2] += 0.1f;
    m.m[3][1] += 0.1f;
    m.m[3][0] += 0.1f;
    D_80025C7C->unk28(D_race_B00010.players[0]->cam, &m);
    D_80025BFC->unk28(&D_race_B00010.players[0]->cam->unk1A8, -0.2f * 3.1415926f / 180.0f, 'z');
    D_race_D00060 -= D_80025CF0.unk80;
    if ((D_80025C90->unk28(0, 0x8000) != 0 || D_80025C90->unk28(1, 0x1000) != 0) && D_race_D00060 < 6.0f) {
        D_race_D00060 = 0.0f;
    }
    if (D_race_D00060 <= 0.0f) {
        for (i = 0; i < D_race_B00010.count; i++) {
            cams[i] = D_race_B00010.players[i]->cam;
            D_race_B00010.players[i]->cam->mode = 2;
        }
        if (D_80025CF0.unk9C == 0) {
            D_80025C88->setup(D_race_B00010.count, cams);
        }
        D_race_B00048 = 2;
        D_race_D00060 = 5.0f;
        D_80025C08->unk74();
        uvFtRelease('UVBT', D_race_D0014C[D_80025C84->unk0C(D_80025CF0.unk44)]);
        uvFtRelease('UVBT', D_race_D00158[D_80025C84->unk0C(D_80025CF0.unk44)]);
        D_80025C14->unk08(D_race_B00046);
        D_80025C14->unk08(D_race_B00044);
        func_race_00AB4();
    }
}

// A function with any stack-resident local gives every declared local a stack slot, top-down in
// declaration order; the unreferenced pad locals reproduce the ROM's slots for the arrays and for
// rows (spilled to its slot at 0x80). The row loops are guarded do-whiles (the only form IDO turns
// into an end-address test); the counter increment sits between the height call and the y update
// so that its line number orders the pointer increment before the subtraction, as in the ROM.
void func_race_01E04(void) {
    s32 n;
    s32 y;
    s32 i;
    f32 time;
    char lines[6][64];
    s32 t;
    s32 h;
    s32 pad[3];
    u32 rows;
    s32 pad2;
    s32 bonus[4] = { 50, 55, 60, 70 };
    char fmt[20] = "%2.2d:%02.2d.%02.2d";

    if (D_80025CF0.unk174 == 2) {
        fmt[5] = '\'';
        fmt[12] = '"';
    }
    if (D_80025CF0.unk6F74 == 2) {
        n = 6;
        rows = 8;
    } else {
        n = 2;
        rows = 5;
    }
    D_race_B0003C->unk24(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    D_race_B00040->unk20(0x20, 0xB9, 0);
    D_race_B00040->unk20(0x20, 0x16, 1);
    D_80025C14->unk1C(D_race_B00046, 3, 1, 11, 1, 12, 0, 0);
    D_80025C44->unk50();
    D_80025C44->unkC(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025C14->unk10(D_race_B00046);
    D_80025C14->unk10(D_race_B00044);
    D_80025C44->unk54();
    D_80025C18->sprintf(lines[0], "%s", D_race_D00104[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[1], "%s", D_race_D00110[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[2], "%s", D_race_D0011C[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[3], "%s", D_race_D00128[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[4], "%s", D_race_D00134[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[5], "%s", D_race_D00140[D_80025CF0.unk174]);
    D_80025C00->set(1);
    y = (D_80025C00->height() + 2) * rows + 19;
    if (n > 0) {
        i = 0;
        do {
            D_race_B0003C->unk40(38, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, lines[i], 1);
            D_80025C00->genDlist();
            h = D_80025C00->height();
            i++;
            y = y - h - 2;
        } while (i != n);
    }
    D_80025C18->sprintf(lines[0], "%s", D_race_D00000[D_80025CF0.unk174][D_80025C84->unk0C(D_80025CF0.unk44) / 2]);
    time = D_8002CDE8[D_80025C84->unk0C(D_80025CF0.unk44)].unk0;
    t = time;
    D_80025C18->sprintf(lines[1], fmt, t / 60, t % 60, (s32)(time * 100.0f) % 100);
    D_80025C18->sprintf(lines[2], "%s", "100");
    D_80025C18->sprintf(lines[3], "%d", bonus[D_80025CF0.unk180]);
    D_80025C18->sprintf(lines[4], "%s", "100");
    D_80025C18->sprintf(lines[5], "%d", D_80025CF0.unk6F64);
    y = (D_80025C00->height() + 2) * rows + 19;
    if (n > 0) {
        i = 0;
        do {
            D_race_B0003C->unk40(281 - D_80025C00->width(lines[i]), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, lines[i], 1);
            D_80025C00->genDlist();
            h = D_80025C00->height();
            i++;
            y = y - h - 2;
        } while (i != n);
    }
    func_race_038B0(D_80025C84->unk0C(D_80025CF0.unk44));
}

void func_race_024D0(void) {
    s32 pad[2]; // two unreferenced locals: their stack slots set the frame size
    s32 n;
    s32 i;

    D_80025CF0.unkE4 = 0.0f;
    if (D_80025CF0.unk18C != 0 && (D_80025BE8->unk18(0, 0x10) != 0 || D_80025BE8->unk18(0, 0x20) != 0)) {
        D_80025CF0.unkEC = 2000.0f;
    }
    D_race_D00060 -= D_80025CF0.unk80;
    n = D_race_B00010.count;
    for (i = 0; i < D_race_B00010.count; i++) {
        D_race_B00034->unk08(D_race_B00010.players[i]->anim);
        if (D_race_B00010.players[i]->cam->mode != 0) {
            n = 0;
            break;
        }
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk28();
    }
    if (D_80025C90->unk28(0, 0x9000) != 0 || n == D_race_B00010.count || D_80025C90->unk28(1, 0x9000) != 0) {
        for (i = 0; i < D_race_B00010.count; i++) {
            D_race_B00010.players[i]->cam->mode = 3;
        }
        D_race_B00048 = 3;
        D_80025C90->unk10();
        D_race_D00060 = 5.0f;
    }
}

void func_race_026D0(void) {
    s32 h;
    s32 w;

    D_80025C00->scale(1.0, 1.0);
    D_80025C00->set(0);
    w = D_80025C00->width(D_race_D00024[D_80025CF0.unk174]);
    h = D_80025C00->height();
    D_race_B0003C->unk40(160 - w / 2, 120 - h / 2, 0, 0xFB, 0xCC, 0x1E, 0xFF, D_race_D00024[D_80025CF0.unk174], 1);
    if (D_race_D0006C != 0) {
        D_80025C78->play(&D_race_B00080, 0xA9, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
        D_race_D0006C = 0;
    }
    D_80025C00->genDlist();
}

void func_race_02864(void) {
    s32 i;

    if (func_race_00CC0() == 0) {
        D_race_D00060 -= D_80025CF0.unk80;
        uvTimerStart(D_race_B000C4);
        for (i = 0; i < D_race_B00010.count; i++) {
            D_race_B00024->update(D_race_B00010.players[i]);
            D_80025CC4->unk4C(D_race_B00010.players[i], i);
        }
        uvTimerStop(D_race_B000C4);
        uvTimerStart(D_race_B000C8);
        if (D_80025CF0.unk90 != 0) {
            D_80025C54->unk0C(0, D_80025CF0.unk80);
            D_80025C54->unk124(D_80025CF0.unk90);
        }
        uvTimerStop(D_race_B000C8);
        uvTimerStart(D_race_B000CC);
        for (i = 0; i < D_race_B00010.count; i++) {
            D_race_B00024->unk0C(D_race_B00010.players[i]);
        }
        uvTimerStop(D_race_B000CC);
        if (D_80025CAC != NULL) {
            D_80025CAC->unk28();
        }
        if (D_race_D00060 < 1.0f) {
            for (i = 0; i < D_race_B00010.count; i++) {
                D_race_B00010.players[i]->cam->mode = 3;
            }
            D_race_B00048 = 4;
            D_80025CF0.unkE4 = 0.0f;
            D_80025CF0.unk88 = 0;
        }
    }
}

void func_race_02AAC(void) {
    char *str;

    if (D_80025CF0.unk86 == 0) {
        if (D_race_D00060 < 2.0f) {
            str = "1";
            D_80025C78->stop(&D_race_B00098);
            if (D_race_D00074 != 0) {
                D_80025C78->play(&D_race_B00090, 0x6E, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00074 = 0;
            }
        } else if (D_race_D00060 < 3.0f) {
            str = "2";
            D_80025C78->stop(&D_race_B000A0);
            if (D_race_D00078 != 0) {
                D_80025C78->play(&D_race_B00098, 0x70, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00078 = 0;
            }
        } else if (D_race_D00060 < 4.0f) {
            str = "3";
            if (D_race_D0007C != 0) {
                D_80025C78->play(&D_race_B000A0, 0x6F, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D0007C = 0;
            }
        } else {
            str = "";
            D_80025C78->stop(&D_race_B00090);
        }
        func_race_02CE0(str);
    }
}

void func_race_02CE0(char *str) {
    s32 cx;
    s32 cy;
    s32 i;
    s32 w;
    s32 vw;
    s32 vh;

    D_80025C00->set(0);
    D_80025C00->scale(1.0, 1.0);
    for (i = 0; i < D_race_B00010.count; i++) {
        Camera *cam = D_race_B00010.players[i]->cam;

        cx = cam->x0;
        cy = cam->y0;
        vh = cam->y1 - cy + 1;
        vw = cam->x1 - cx + 1;
        cx += vw / 2;
        cy += vh / 2;
        w = D_80025C00->width(str);
        D_race_B0003C->unk40(cx - w / 2, cy - D_80025C00->height() / 2, 0, 0xFB, 0xCC, 0x1E, 0xFF, str, 1);
    }
    D_80025C00->genDlist();
}

void func_race_02E98(void) {
    s32 i;
    s32 finished;
    s32 done;

    done = 0;
    finished = 0;
    for (i = 0; i < D_race_B00010.count; i++) {
        if (D_race_B00010.players[i]->unk58 != 0 || D_race_B00010.players[i]->unk1D != 0) {
            D_80025CF0.unk98[i] = 0;
        } else {
            D_80025CF0.unk98[i] = 1;
        }
        if (D_race_B00010.players[i]->unk5C != 0) {
            done++;
            D_80025CC4->unk34(D_race_B00010.players[i]->unk8, D_race_B00010.players[i]->unk14);
            D_race_B00024->unk20(D_race_B00010.players[i]);
            D_80025C78->unkE4(3);
        }
        if (D_race_B00010.players[i]->unk1D != 0) {
            finished++;
            if (D_80025CF0.unk6F74 == 3) {
                D_80025CF0.unk6EA8[i] = 1;
            }
            if (D_80025CF0.unk6F74 == 2) {
                D_80025CF0.unk6F68 = 1;
            }
        }
    }
    if (finished == D_race_B00010.count && done == D_race_B00010.count && D_80025CF0.unk6E9C == 0 &&
        D_80025CF0.unk9C == 0) {
        D_race_B00040->unk08(8);
    }
    if (done == D_race_B00010.count) {
        D_80025C90->unk14();
        D_race_B00048 = 5;
        if (D_80025CF0.unk6E9C == 0 && D_80025CF0.unk9C == 0) {
            D_race_B00040->unk08(1);
        }
    }
    if (done != 0 && D_80025CF0.unk6F74 == 2) {
        func_race_03734();
    }
}

void func_race_030D0(void) {
    Player *p;
    Camera *cam;
    s32 anim;
    TrackPos *pos;
    f32 best;
    s32 i;

    D_race_B00040->unk0C();
    switch (D_race_B00048) {
        case 1:
            func_race_01B3C();
            break;
        case 2:
            func_race_024D0();
            break;
        case 3:
            D_80025CF0.unk88 = 3;
            func_race_02864();
            break;
        case 4:
            func_race_00EB0();
            func_race_02E98();
            break;
        case 5:
            func_race_04194();
            break;
    }
    if (D_80025CF0.unk9C != 0) {
        cam = D_race_B00010.players[0]->cam;
        pos = &D_race_B00010.players[0]->obj->unk100;
        anim = (s32)D_race_B00010.players[0]->anim;
        best = D_race_B00010.players[0]->obj->unk100.unk4;
        D_80025BF4->unk94(0, 0.0f);
        for (i = 1; i < D_race_B00010.count; i++) {
            p = D_race_B00010.players[i];
            if (best < p->obj->unk100.unk4) {
                anim = (s32)p->anim;
                pos = &p->obj->unk100;
                best = p->obj->unk100.unk4;
            }
        }
        cam->unk1E8 = anim;
        D_80025C7C->unk20(cam, 0x13, pos, 0);
    }
}

void func_race_03268(void) {
    D_80025C80->unkFC("AI    ", D_race_B000C0, 150);
    D_80025C80->unkFC("PLAYER    ", D_race_B000C4, 140);
    D_80025C80->unkFC("DYNSYS    ", D_race_B000C8, 130);
    D_80025C80->unkFC("PLYR POST    ", D_race_B000CC, 120);
    D_80025C80->unkFC("AI POST    ", D_race_B000D0, 110);
    if (D_80025CAC != NULL) {
        D_80025CAC->unk10();
    }
}

void func_race_03350(void) {
}

void func_race_03358(void) {
    if (D_80025CF0.unk9C == 0) {
        D_race_B00024->unk14();
        switch (D_race_B00048) {
            case 1:
                func_race_01E04();
                break;
            case 3:
                func_race_02AAC();
                if (D_80025CF0.unk86 != 0) {
                    D_race_B00030->unk0C();
                }
                break;
            case 2:
                func_race_026D0();
                break;
            case 4:
                func_race_011BC();
                if (D_80025CF0.unk86 != 0) {
                    D_race_B00030->unk0C();
                }
                break;
            case 5:
                func_race_03350();
                break;
        }
    }
    D_race_B00040->unk14();
    if (D_80025CF0.unk18C != 0 && D_80025CF0.unkBC == 2) {
        func_race_03268();
    }
}

Player *func_race_0348C(s32 i) {
    if (i < 0 || i >= D_race_B00010.count) {
        return NULL;
    }
    return D_race_B00010.players[i];
}

void func_race_034C4(void) {
    s32 parent;
    s32 win;

    parent = D_80025C74->unk28 + 0x10;
    D_80025C74->unk14();
    win = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(win, "race");
    D_80025C64->unk08(parent, win);
    D_80025C7C->unk2C(win);
    if (D_80025CAC != NULL) {
        D_80025CAC->unk14(win);
    }
    D_race_B00024->unk10(win);
}

void func_race_035C8(Player **players) {
    s32 i;

    for (i = 0; i < D_80025CF0.unk24; i++) {
        players[i]->anim->unk408 = D_80025CF0.cfg[i].car;
        players[i]->anim->unk404 = D_80025CF0.cfg[i].color;
        D_race_B00034->unk08(players[i]->anim);
    }
}

void func_race_0367C(s32 model) {
    uvFtAcquire('UVMD', model);
    D_80025C10->unk4C(model, func_race_037DC);
}

void func_race_036C8(s32 count, s32 *ids, u8 **flags) {
    D_race_B00004 = count;
    D_race_B00008 = ids;
    D_race_B0000C = flags;
}

u8 D_race_D001C4[8] = { 0 };

void func_race_036E4(s32 id) {
    s32 i;

    for (i = 0; i < D_race_B00004; i++) {
        if (id == D_race_B00008[i]) {
            D_race_D001C4[i] = 1;
        }
    }
}

void func_race_03734(void) {
    static s32 D_race_D001CC = 0;
    s32 i;

    if (D_race_D001CC == 0) {
        D_race_D001CC = 1;
        for (i = 0; i < D_race_B00004; i++) {
            if (D_race_D001C4[i] != 0) {
                if (*D_race_B0000C[i] != 1) {
                    D_80025CF0.unk188++;
                    *D_race_B0000C[i] = 1;
                }
            }
        }
    }
}

s32 func_race_037DC(void *obj, s32 arg1, s32 arg2, void *arg3) {
    s32 i;

    if (arg3 == NULL) {
        return 1;
    }
    for (i = 0; i < 5; i++) {
        if (((s32 *)obj)[0x34 / 4] == D_race_D00164[i].model) {
            break;
        }
    }
    if (i == 5) {
        return 1;
    }
    ((s32 *)arg3)[0x68 / 4] += D_race_D00164[i].unk4;
    if (((s32 *)obj)[0x34 / 4] == 0x116) {
        D_race_B00028->unk48(((s32 *)arg3)[0]);
    }
    if (((s32 *)obj)[0x34 / 4] == 0x19F) {
        func_race_036E4(((s32 *)obj)[0x2C / 4]);
    }
    return 0;
}

void func_race_038B0(s32 circuit) {
    switch (circuit) {
        case 0:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00050, 0x73, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
        case 5:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00058, 0x74, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
        case 1:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00060, 0x75, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
        case 3:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00068, 0x76, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
        case 2:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00070, 0x77, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
        case 4:
            if (D_race_D00064 != 0) {
                D_80025C78->play(&D_race_B00078, 0x78, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_race_D00064 = 0;
            }
            break;
    }
}

void func_race_03B6C(s32 place) {
    switch (place) {
        case 1:
            if (D_race_D00084 != 0) {
                switch ((s32)(D_80025C2C->rand() * 3.0f)) {
                    case 0:
                        D_80025C78->play(&D_race_B000A8, 0xC6, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                    case 1:
                        D_80025C78->play(&D_race_B000A8, 0xD0, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                    case 2:
                        D_80025C78->play(&D_race_B000A8, 0xD1, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                }
                D_race_D00084 = 0;
            }
            break;
        case 2:
            if (D_race_D00084 != 0) {
                switch ((s32)D_80025C2C->rand()) {
                    case 0:
                        D_80025C78->play(&D_race_B000A8, 0xC7, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                    case 1:
                        D_80025C78->play(&D_race_B000A8, 0xD2, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                }
                D_race_D00084 = 0;
            }
            break;
        case 3:
            if (D_race_D00084 != 0) {
                switch ((s32)D_80025C2C->rand()) {
                    case 0:
                        D_80025C78->play(&D_race_B000A8, 0xC8, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                    case 1:
                        D_80025C78->play(&D_race_B000A8, 0xD2, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                }
                D_race_D00084 = 0;
            }
            break;
        case 4:
            if (D_race_D00084 != 0) {
                switch ((s32)D_80025C2C->rand()) {
                    case 0:
                        D_80025C78->play(&D_race_B000A8, 0xC9, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                    case 1:
                        D_80025C78->play(&D_race_B000A8, 0xD2, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                        break;
                }
                D_race_D00084 = 0;
            }
            break;
        case 5:
        case 6:
        case 7:
            if (D_race_D00084 != 0) {
                D_80025C78->play(&D_race_B000A8, 0xD3, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_race_D00084 = 0;
            }
            break;
        case 8:
            if (D_race_D00084 != 0) {
                func_race_04044(D_80025C2C->rand() * 3.0f);
                D_race_D00084 = 0;
            }
            break;
    }
}

void func_race_04044(s32 arg0) {
    switch (arg0) {
        case 0:
            if (D_race_D00088 != 0) {
                D_80025C78->play(&D_race_B000B0, 0xD4, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_race_D00088 = 0;
            }
            break;
        case 1:
            if (D_race_D00088 != 0) {
                D_80025C78->play(&D_race_B000B0, 0xD5, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_race_D00088 = 0;
            }
            break;
        case 2:
            if (D_race_D00088 != 0) {
                D_80025C78->play(&D_race_B000B0, 0xD6, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_race_D00088 = 0;
            }
            break;
    }
}

void func_race_04194(void) {
    D_race_B00024->unk20(D_race_B00010.players[0]);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(RaceInterface *);
} D_race_D001D0 = { 0x14, 0, func_race_00000 };

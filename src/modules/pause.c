// pause.o: pause menu, end-of-race menus, audio and graphics options, save prompts (paus)
#include "common.h"
#include "kernel.h"

typedef struct {
    s32 unk0;
    s32 unk4;
} SndHandle; // size = 0x8

typedef struct {
    s16 unk0; // selectable
    s16 unk2; // state
    s16 unk4; // callback index
    s16 unk6;
    char *text[3];
} MenuItem; // size = 0x14

typedef struct {
    s16 count;
    s16 unk2;
    s16 cursor;
    s16 unk6;
    MenuItem *items;
} MenuList; // size = 0xC

typedef struct {
    s16 x;
    s16 y;
} MenuPos;

typedef struct Menu {
    /* 0x00 */ s16 nLists;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ struct Menu *parent;
    /* 0x08 */ MenuList *lists;
    /* 0x0C */ MenuPos *pos;
    /* 0x10 */ s16 enter; // callback indices
    /* 0x12 */ s16 draw;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 exit;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 spacing;
    /* 0x20 */ s32 unk20;
} Menu; // size = 0x24

typedef struct {
    s32 unk0[4];
    Menu *menu;
} PauseScreen; // size = 0x14

typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8; // next game state
    /* 0x000C */ u8 padC[0x18 - 0xC];
    /* 0x0018 */ s32 unk18; // music volume
    /* 0x001C */ s32 unk1C; // effects volume
    /* 0x0020 */ s32 unk20; // speech volume
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x44 - 0x2C];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x80 - 0x48];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86; // paused
    /* 0x0088 */ u8 pad88[0xA4 - 0x88];
    /* 0x00A4 */ s32 unkA4;
    /* 0x00A8 */ u8 padA8[0x174 - 0xA8];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 unk178;
    /* 0x0179 */ u8 unk179;
    /* 0x017A */ u8 unk17A;
    /* 0x017B */ u8 unk17B;
    /* 0x017C */ u8 unk17C;
    /* 0x017D */ u8 unk17D;
    /* 0x017E */ u8 unk17E;
    /* 0x017F */ u8 unk17F;
    /* 0x0180 */ u8 pad180[0x6EAE - 0x180];
    /* 0x6EAE */ s16 unk6EAE;
    /* 0x6EB0 */ u8 pad6EB0[0x6EC0 - 0x6EB0];
    /* 0x6EC0 */ s16 unk6EC0[8];
    /* 0x6ED0 */ s16 unk6ED0[8];
    /* 0x6EE0 */ u8 pad6EE0[0x6F64 - 0x6EE0];
    /* 0x6F64 */ s32 unk6F64;
    /* 0x6F68 */ u8 pad6F68[0x6F74 - 0x6F68];
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6F90 - 0x6F78];
    /* 0x6F90 */ s32 unk6F90;
    /* 0x6F94 */ u8 pad6F94[0x6F96 - 0x6F94];
    /* 0x6F96 */ s16 unk6F96;
    /* 0x6F98 */ s16 unk6F98; // save state
    /* 0x6F9A */ s16 unk6F9A;
    /* 0x6F9C */ s32 unk6F9C;
    /* 0x6FA0 */ u8 pad6FA0[0x6FB0 - 0x6FA0];
    /* 0x6FB0 */ s32 unk6FB0;
    /* 0x6FB4 */ s32 unk6FB4;
    /* 0x6FB8 */ u16 unk6FB8;
    /* 0x6FBA */ u8 pad6FBA[0x6FBC - 0x6FBA];
    /* 0x6FBC */ s32 unk6FBC;
} GameState;

typedef struct {
    u8 pad0[0x2D0];
    s32 unk2D0;
    s32 unk2D4;
    s32 unk2D8;
    u8 unk2DC;
    u8 unk2DD;
    u8 unk2DE;
    u8 unk2DF;
} SaveData;

typedef struct {
    void (*unload)(void);
    void (*open)(s32 screen);
    void (*update)(void);
    void (*draw)(void);
    void (*unk10)(void);
    void (*unk14)(void);
} PauseInterface;

// interface table of menu.o (menu)
typedef struct {
    void *unk00;
    void (*input)(u8 *latch, s32 port, MenuList *list);
    s32 (*button)(s32 port, MenuList *list);
    s32 (*leftRight)(s32 port, Menu *menu);
    void *unk10;
    void (*draw)(Menu *menu, s32);
    s32 (*firstItem)(MenuList *list);
    void *unk1C[(0x24 - 0x1C) / 4];
    void (*box)(s32, s32, s32, s32, s32, s32, s32, s32);
    void *unk28[(0x34 - 0x28) / 4];
    void (*slider)(s32 *value, s32 max, s32 step, s32 index, Menu *menu);
    void *unk38[(0x40 - 0x38) / 4];
    void (*text)(s32 x, s32 y, s32 font, s32 r, s32 g, s32 b, s32 a, char *str, s32);
} MenuInterface;

// interface table of result.o (resu)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32);
} ResuInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 port);
    void *unk0C[(0x2C - 0xC) / 4];
    s16 (*unk2C)(s32 port);
    void *unk30[(0x3C - 0x30) / 4];
    void (*unk3C)(u16, s32);
    void *unk40;
    s32 (*unk44)(s32 port, s32, s32);
    void *unk48[(0x58 - 0x48) / 4];
    s32 (*unk58)(s32 port, s32 file, s32, s32 size, void *data);
} ContInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*width)(char *str);
    s32 (*height)(void);
    void *unk20;
    void (*print)(s32 x, s32 y, char *str);
    void (*genDlist)(void);
} FontInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x74 / 4];
    void (*unk74)(void);
} GmgrInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
} StrgInterface;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00[0x1C / 4];
    void (*size)(s32 tex, s32, s32 *w, s32 *h, s32);
} TextInterface;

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
    void (*unk14)(s32 tex);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    void (*play)(SndHandle *h, s32 id, s32 vol, f32, f32);
    void *unk0C[(0x3C - 0xC) / 4];
    void (*unk3C)(s32);
    void (*unk40)(s32);
    void (*unk44)(s32);
    void *unk48;
    f32 (*unk4C)(void);
    void *unk50[(0x70 - 0x50) / 4];
    void (*stop)(SndHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*init)(SndHandle *h);
    void *unkD0[(0xD8 - 0xD0) / 4];
    void (*unkD8)(s32);
    void (*unkDC)(void);
    void (*unkE0)(s32);
    void *unkE4[(0xF4 - 0xE4) / 4];
    void (*unkF4)(u8);
} SndInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32);
} ScenInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
} RplyInterface;

extern ContInterface *D_80025BE8; // uvcont_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern StrgInterface *D_80025C18; // uvstring_rom.o
extern TextInterface *D_80025C20; // uvtexture_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern ScenInterface *D_80025C84; // scene.o
extern RplyInterface *D_80025C90; // replay.o
extern GameState D_80025CF0;
// boot-segment state at 0x8002CC50: the pause code reads and writes its fields as members of one
// object (a scalar global of its own would have its address cached in a register)
typedef struct {
    s32 unk0;
    s32 unk4; // continues
    s32 unk8;
    u8 padC[0x30 - 0xC];
    s32 unk30;
    u8 pad34[0x38 - 0x34];
    s16 unk38; // save request
    s16 unk3A;
} SessionState;

extern SessionState D_8002CC50;
extern SaveData D_8002CD98;

static s32 D_paus_B00000;
static MenuInterface *D_paus_B00004;
static ResuInterface *D_paus_B00008;
static PauseScreen *D_paus_B0000C;
static Menu *D_paus_B00010; // current menu
static s32 D_paus_B00014;
static u8 D_paus_B00018[8]; // button latches
static SndHandle D_paus_B00020;
static SndHandle D_paus_B00028;
static SndHandle D_paus_B00030;

void func_paus_00164(void);
void func_paus_001F0(s32 screen);
void func_paus_00258(void);
void func_paus_003B8(void);
void func_paus_00428(u8 *flag);
void func_paus_0048C(void);
void func_paus_00544(void);
void func_paus_00750(void);
void func_paus_0092C(void);
void func_paus_0098C(void);
void func_paus_00C6C(void);
void func_paus_00C74(void);
void func_paus_00CB0(void);
void func_paus_00CE0(void);
void func_paus_00D10(void);
void func_paus_00D40(void);
void func_paus_00DA8(void);
void func_paus_00DB8(void);
void func_paus_00E48(void);
void func_paus_00EEC(void);
void func_paus_0197C(void);
void func_paus_020F0(void);
void func_paus_021BC(void);
void func_paus_02268(void);
void func_paus_022B0(void);
void func_paus_022F8(void);
void func_paus_02340(void);
void func_paus_02380(void);
void func_paus_023A4(void);
void func_paus_023C8(void);
void func_paus_0244C(void);
void func_paus_02470(void);
void func_paus_02548(void);
void func_paus_02550(void);
void func_paus_025B4(void);
void func_paus_02600(void);
void func_paus_02630(void);
void func_paus_0264C(void);
void func_paus_026A8(void);
void func_paus_026C4(s32 value, s32 max, s32 x, s32 y);
void func_paus_02854(u8 *value, s32 min, s32 max);
void func_paus_02904(void);
void func_paus_02914(void);
void func_paus_02D78(void);
void func_paus_03E6C(void);
void func_paus_03EF0(void);
void func_paus_03F60(void);
void func_paus_03FD0(void);
void func_paus_04150(void);
void func_paus_04160(void);
void func_paus_041A0(void);
void func_paus_0423C(void);
void func_paus_04574(void);

MenuItem D_paus_D00000[5] = {
    { 0, 1, 2, 2, { "Continue", "Weiter", "Continuer" } },
    { 0, 1, 6, 2, { "Restart", "Neu Starten", "Recommencer" } },
    { 0, 1, 36, 2, { "New Track", "Neue Strecke", "Nouveau circuit" } },
    { 0, 1, 9, 2, { "Options", "Optionen", "Options" } },
    { 0, 1, 8, 2, { "Quit Game", "Spiel Verlassen", "Quitter" } },
};
MenuPos D_paus_D00064 = { 160, 130 };
MenuList D_paus_D00068 = { 5, 0, 0, 0, D_paus_D00000 };
Menu D_paus_D00074 = { 1, 0, NULL, &D_paus_D00068, &D_paus_D00064, 11, 1, 35, 0, 1, 4, 1 };
PauseScreen D_paus_D00098 = { { 0, 0, 0, 0 }, &D_paus_D00074 };
MenuItem D_paus_D000AC[4] = {
    { 0, 1, 2, 2, { "Continue", "Weiter", "Continuer" } },
    { 0, 1, 6, 2, { "Restart", "Neu Starten", "Recommencer" } },
    { 0, 1, 26, 2, { "New Arena", "Neue Arena", "Autre Lieu" } },
    { 0, 1, 8, 2, { "Quit Game", "Spiel Verlassen", "Quitter" } },
};
MenuPos D_paus_D000FC = { 160, 130 };
MenuList D_paus_D00100 = { 4, 0, 0, 0, D_paus_D000AC };
Menu D_paus_D0010C = { 1, 0, NULL, &D_paus_D00100, &D_paus_D000FC, 11, 1, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D00130 = { { 0, 0, 0, 0 }, &D_paus_D0010C };
MenuItem D_paus_D00144[2] = {
    { 0, 1, 4, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 5, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D0016C = { 160, 100 };
MenuList D_paus_D00170 = { 2, 0, 1, 0, D_paus_D00144 };
Menu D_paus_D0017C = { 1, 0, &D_paus_D00074, &D_paus_D00170, &D_paus_D0016C, 11, 1, 0, 0, 1, 4, 1 };
MenuItem D_paus_D001A0[2] = {
    { 0, 1, 3, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 5, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D001C8 = { 160, 100 };
MenuList D_paus_D001CC = { 2, 0, 1, 0, D_paus_D001A0 };
Menu D_paus_D001D8 = { 1, 0, &D_paus_D00074, &D_paus_D001CC, &D_paus_D001C8, 11, 1, 0, 0, 1, 4, 1 };
MenuItem D_paus_D001FC[2] = {
    { 0, 1, 27, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 5, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D00224 = { 160, 106 };
MenuList D_paus_D00228 = { 2, 0, 1, 0, D_paus_D001FC };
Menu D_paus_D00234 = { 1, 0, &D_paus_D0010C, &D_paus_D00228, &D_paus_D00224, 11, 1, 0, 0, 1, 4, 1 };
MenuItem D_paus_D00258[7] = {
    { 2, 1, 13, 2, { "Speech", "Sprache", "Voix" } },
    { 2, 1, 14, 2, { "Effects", "Effekte", "Effets" } },
    { 2, 1, 15, 2, { "Music", "Musik", "Musique" } },
    { 1, 1, 16, 2, { "Sound", "Sound", "Son" } },
    { 1, 1, 20, 2, { "Display", "Anzeige", "Affichage" } },
    { 1, 1, 19, 2, { "Map", "Karte", "Carte" } },
    { 1, 1, 17, 2, { "Speed", "Geschwindigkeit", "Vitesse" } },
};
MenuPos D_paus_D002E4 = { 120, 132 };
MenuList D_paus_D002E8 = { 7, 1, 0, 0, D_paus_D00258 };
Menu D_paus_D002F4 = { 1, 0, &D_paus_D00074, &D_paus_D002E8, &D_paus_D002E4, 11, 12, 24, 25, 1, 4, 1 };
PauseScreen D_paus_D00318 = { { 0, 0, 0, 0 }, &D_paus_D002F4 };
MenuItem D_paus_D0032C[2] = {
    { 0, 0, 0, 2, { "Type", "G TYPE", "TYPE" } },
    { 0, 1, 5, 2, { "Exit", "G EXIT", "QUITTER" } },
};
MenuPos D_paus_D00354 = { 160, 100 };
MenuList D_paus_D00358 = { 2, 0, 0, 0, D_paus_D0032C };
Menu D_paus_D00364 = { 1, 0, &D_paus_D002F4, &D_paus_D00358, &D_paus_D00354, 11, 22, 0, 0, 1, 4, 1 };
char *D_paus_D00388[3][8] = {
    { "Mono", "Stereo", "On", "Off", "On", "Off", "MPH", "KMH" },
    { "Mono", "Stereo", "Ein", "Aus", "Ein", "Aus", "MPH", "KM/H" },
    { "Mono", "St)r)o", "Avec", "Sans", "Avec", "Sans", "MPH", "KM/H" },
};
char *D_paus_D003E8[3][3] = {
    { "Off", "Zoom", "Full" },
    { "Aus", "Zoom", "Voll" },
    { "Sans", "Zoom", "Totalit)" },
};
char *D_paus_D0040C[3][2] = {
    { "Audio", "Graphics" },
    { "Audio", "Graphik" },
    { "Audio", "Graphismes" },
};
char *D_paus_D00424[3] = { "Are You Sure?", "Sind Sie sicher?", "Confirmer ?" };
char *D_paus_D00430[3] = { "Options", "Optionen", "Options" };
char *D_paus_D0043C[3] = { "Press Start", "Start Dr$cken", "Bouton Start" };
char *D_paus_D00448[3] = { "Continues", "Joker Vers$gbar", "Jokers" };
MenuItem D_paus_D00454[3] = {
    { 0, 1, 6, 2, { "Try Again", "Noch Einmal", "R)essayer" } },
    { 0, 1, 36, 2, { "New Track", "Neue Strecke", "Nouveau circuit" } },
    { 0, 1, 8, 2, { "Quit", "Verlassen", "Quitter" } },
};
MenuPos D_paus_D00490 = { 160, 120 };
MenuList D_paus_D00494 = { 3, 0, 0, 0, D_paus_D00454 };
Menu D_paus_D004A0 = { 1, 0, NULL, &D_paus_D00494, &D_paus_D00490, 11, 1, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D004C4 = { { 0, 0, 0, 0 }, &D_paus_D004A0 };
MenuItem D_paus_D004D8[2] = {
    { 0, 1, 37, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 5, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D00500 = { 160, 100 };
MenuList D_paus_D00504 = { 2, 0, 1, 0, D_paus_D004D8 };
Menu D_paus_D00510 = { 1, 0, &D_paus_D004A0, &D_paus_D00504, &D_paus_D00500, 11, 1, 42, 0, 1, 4, 1 };
MenuItem D_paus_D00534[3] = {
    { 0, 1, 6, 2, { "Play Again", "Noch mal spielen", "On s'la refait ?" } },
    { 0, 1, 26, 2, { "New Arena", "Neue Arena", "Autre Lieu" } },
    { 0, 1, 8, 2, { "Quit", "Verlassen", "Quitter" } },
};
MenuPos D_paus_D00570 = { 160, 100 };
MenuList D_paus_D00574 = { 3, 0, 0, 0, D_paus_D00534 };
Menu D_paus_D00580 = { 1, 0, NULL, &D_paus_D00574, &D_paus_D00570, 11, 1, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D005A4 = { { 0, 0, 0, 0 }, &D_paus_D00580 };
MenuItem D_paus_D005B8[2] = {
    { 0, 1, 7, 2, { "Try Again", "Noch Einmal", "R)essayer" } },
    { 0, 1, 8, 2, { "Retire", "Beenden", "Abandonner" } },
};
MenuPos D_paus_D005E0 = { 160, 85 };
MenuList D_paus_D005E4 = { 2, 0, 0, 0, D_paus_D005B8 };
Menu D_paus_D005F0 = { 1, 0, NULL, &D_paus_D005E4, &D_paus_D005E0, 11, 1, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D00614 = { { 0, 0, 0, 0 }, &D_paus_D005F0 };
MenuItem D_paus_D00628[2] = {
    { 0, 1, 3, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 5, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D00650 = { 160, 120 };
MenuList D_paus_D00654 = { 2, 0, 1, 0, D_paus_D00628 };
Menu D_paus_D00660 = { 1, 0, &D_paus_D005F0, &D_paus_D00654, &D_paus_D00650, 34, 33, 32, 0, 1, 4, 1 };
MenuItem D_paus_D00684[1] = {
    { 0, 1, 23, 2, { "Move on to your next race!", "Weiter zum n@chsten Rennen!", "Passer ` la course suivante !" } },
};
MenuPos D_paus_D00698 = { 160, 110 };
MenuList D_paus_D0069C = { 1, 0, 0, 0, D_paus_D00684 };
Menu D_paus_D006A8 = { 1, 0, NULL, &D_paus_D0069C, &D_paus_D00698, 11, 1, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D006CC = { { 0, 0, 0, 0 }, &D_paus_D006A8 };
MenuItem D_paus_D006E0[2] = {
    { 0, 1, 28, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 38, 2, { "No", "Nein", "Non" } },
};
MenuPos D_paus_D00708 = { 160, 100 };
MenuList D_paus_D0070C = { 2, 0, 0, 0, D_paus_D006E0 };
Menu D_paus_D00718 = { 1, 0, NULL, &D_paus_D0070C, &D_paus_D00708, 30, 29, 31, 0, 1, 4, 1 };
MenuItem D_paus_D0073C[1] = {
    { 0, 1, 39, 2, { "", "", "" } },
};
MenuPos D_paus_D00750 = { 160, 100 };
MenuList D_paus_D00754 = { 1, 0, 0, 0, D_paus_D0073C };
Menu D_paus_D00760 = { 1, 0, NULL, &D_paus_D00754, &D_paus_D00750, 40, 41, 0, 0, 1, 4, 1 };
PauseScreen D_paus_D00784 = { { 0, 0, 0, 0 }, &D_paus_D00718 };
PauseScreen D_paus_D00798 = { { 0, 0, 0, 0 }, &D_paus_D00760 };
PauseScreen *D_paus_D007AC[8] = {
    &D_paus_D00098, &D_paus_D00130, &D_paus_D004C4, &D_paus_D005A4,
    &D_paus_D00614, &D_paus_D006CC, &D_paus_D00784, &D_paus_D00798,
};
char *D_paus_D007CC[3] = { "Pause", "Pause", "Pause" };
char *D_paus_D007D8[3] = { "Battle Over", "Kampf vorbei", "C'est fini!" };
char *D_paus_D007E4[3] = { "Race Over", "Rennen vorbei", "Fin de la course" };
char *D_paus_D007F0[3] = { "You Advanced!", "Sie kommen weiter!", "Qualifi) !" };
char *D_paus_D007FC[3] = { "Disqualified", "Disqualifiziert", "Disqualifi) !" };
char *D_paus_D00808[3] = { "You need to rank 3rd or better", "Sie m$ssen mindestens den dritten ", "Vous devez terminer au moins 3e" };
char *D_paus_D00814[3] = { "in Circuit Standings to advance.", "Tabellenplatz belegen, um weiterzukommen.", "sur ce circuit pour vous qualifier." };
char *D_paus_D00820[3] = { "Save Progress?", "Fortschritt speichern?", "Sauvegarder ?" };
char *D_paus_D0082C[3] = { "Save Game Data?", "Spieldaten speichern?", "Sauvegarder ?" };
char *D_paus_D00838[3] = { "Saving.", "Speichern ...", "Sauvegarde en cours." };
char *D_paus_D00844[3] = { "Please wait one moment.", "Bitte warten Sie.", "Veuillez attendre." };
char *D_paus_D00850[3] = { "Please remove the Rumble Pak and", "Bitte entfernen Sie das Rumble Pak", "Retirez le Rumble Pak et" };
char *D_paus_D0085C[3] = { "insert the Controller Pak.", "und legen Sie das Controller Pak ein.", "ins)rez la cartouche de sauvegarde." };
char *D_paus_D00868[3] = { "A different Controller Pak", "Ein anderes Controller Pak wurde", "Une autre cartouche de sauvegarde" };
char *D_paus_D00874[3] = { "has been inserted. Please", "eingelegt. Bitte legen Sie das", "a )t) ins)r)e. Ins)rez la" };
char *D_paus_D00880[3] = { "insert original Controller Pak.", "urspr$ngliche Controller Pak wieder ein.", "cartouche de sauvegarde originale." };
char *D_paus_D0088C[3] = { "Please insert Controller Pak.", "Bitte legen Sie ein Controller Pak ein.", "Ins)rez la cartouche de sauvegarde." };
char *D_paus_D00898[3] = { "Controller Pak not inserted.", "Kein Controller Pak eingelegt.", "Cartouche de sauvegarde non ins)r)e." };
char *D_paus_D008A4[3] = { "Data write failed.", "Daten schreiben fehlgeschlagen.", "Echec de l')criture des donn)es." };
char *D_paus_D008B0[3] = { "Game data has been saved.", "Spieldaten gespeichert.", "Les donn)es du jeu ont )t) sauvegard)es." };
char *D_paus_D008BC[3] = { "If Rumble Paks are to be used,", "Wenn Sie ein Rumble Pak", "Si vous devez utiliser" };
char *D_paus_D008C8[3] = { "please insert them into the", "verwenden m#chten, stecken Sie", "des Rumble Paks," };
char *D_paus_D008D4[3] = { "Controllers now.", "es bitte in einen Controller ein.", "ins)rez-les maintenant." };
char *D_paus_D008E0[3] = { "Press B to exit", "Zum Beenden B-Knopf dr$cken", "Bouton B : quitter" };
s32 D_paus_D008EC = 0;

s32 D_paus_D008F0 = 0; // racers in the standings
s32 D_paus_D008F4 = 0;
f32 D_paus_D008F8 = 1.5f;
s32 D_paus_D008FC = 1;
s32 D_paus_D00900 = 1;
s32 D_paus_D00904 = 1;

// menu callbacks, indexed by the menu and item callback fields
void (*D_paus_D00908[43])() = {
    func_paus_00C6C, func_paus_00EEC, func_paus_00C74, func_paus_00D40,
    func_paus_00DA8, func_paus_0048C, func_paus_00CB0, func_paus_00CE0,
    func_paus_00D10, func_paus_020F0, func_paus_021BC, func_paus_00544,
    func_paus_0197C, func_paus_02268, func_paus_022B0, func_paus_022F8,
    func_paus_02340, func_paus_02380, func_paus_023A4, func_paus_023C8,
    func_paus_0244C, func_paus_02470, func_paus_02548, func_paus_00DB8,
    func_paus_02550, func_paus_025B4, func_paus_0264C, func_paus_026A8,
    func_paus_02904, func_paus_02D78, func_paus_02914, func_paus_03E6C,
    func_paus_0092C, func_paus_0098C, func_paus_00750, func_paus_00E48,
    func_paus_02600, func_paus_02630, func_paus_04150, func_paus_04160,
    func_paus_041A0, func_paus_0423C, func_paus_04574,
};

// The ROM schedules the 'resu' lookup's constant load with the uvFtSetCurrent call only when the
// lookup carries that call's line number (the first #line); the second #line restores the file's
// real numbering.
void func_paus_00000(PauseInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk14 = func_paus_03FD0;
    iface->unload = func_paus_00164;
    iface->open = func_paus_001F0;
    iface->update = func_paus_00258;
    iface->draw = func_paus_003B8;
    iface->unk10 = func_paus_03EF0;
#line 535
    D_paus_B00008 = uvModuleGet('resu');
#line 545
    D_paus_B00004 = uvModuleGet('menu');
    D_paus_D008F0 = ((D_80025CF0.unk28 < 8 - D_80025CF0.unk24) ? D_80025CF0.unk28 : 8 - D_80025CF0.unk24) +
                    D_80025CF0.unk24;
    if (D_80025CF0.unkA4 == 6) {
        func_paus_001F0(1);
    } else {
        uvFtAcquire('UVTX', 0x11);
        uvFtAcquire('UVTX', 0x12);
        func_paus_001F0(0);
    }
    D_80025C78->init(&D_paus_B00020);
    D_80025C78->init(&D_paus_B00028);
    D_80025C78->init(&D_paus_B00030);
}

void func_paus_00164(void) {
    if (D_paus_B00004 != NULL) {
        uvModuleRelease('menu');
        D_paus_B00004 = NULL;
    }
    D_80025C78->stop(&D_paus_B00020);
    D_80025C78->stop(&D_paus_B00028);
    D_80025C78->stop(&D_paus_B00030);
}

void func_paus_001F0(s32 screen) {
    PauseScreen *s;

    s = D_paus_D007AC[screen];
    D_paus_B0000C = s;
    D_paus_B00010 = s->menu;
    func_paus_00E48();
    func_paus_0092C();
    D_paus_B00018[0] = 1;
    D_paus_B00018[1] = 1;
    D_paus_B00018[2] = 1;
    D_paus_B00018[3] = 1;
    D_paus_B00018[4] = 1;
    D_paus_B00018[5] = 1;
}

void func_paus_00258(void) {
    s32 i;

    D_paus_D00908[D_paus_B00010->enter]();
    D_paus_D00074.lists->items[0].unk2 = 1;
    D_paus_D0010C.lists->items[0].unk2 = 1;
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_80025BE8->unk08(i) == 0) {
            if (D_80025CF0.unkA4 == 5) {
                D_paus_D00074.lists->items[0].unk2 = 0;
                if (D_paus_D00074.lists->cursor == 0) {
                    D_paus_D00074.lists->cursor = D_paus_B00004->firstItem(D_paus_D00074.lists);
                }
                break;
            }
            if (D_80025CF0.unkA4 == 6) {
                D_paus_D0010C.lists->items[0].unk2 = 0;
                if (D_paus_D0010C.lists->cursor == 0) {
                    D_paus_D0010C.lists->cursor = 1;
                }
                break;
            }
        }
    }
}

void func_paus_003B8(void) {
    D_paus_D00908[D_paus_B00010->draw]();
    D_paus_B00004->draw(D_paus_B00010, 1);
    D_80025C00->genDlist();
}

void func_paus_00428(u8 *flag) {
    static s16 D_paus_D009B4[4] = { 0 };
    s32 r;

    r = D_paus_B00004->leftRight(0, D_paus_B00010);
    if (D_paus_D009B4[0] == 0 && r != 0) {
        *flag = !*flag;
    }
    D_paus_D009B4[0] = r;
}

void func_paus_0048C(void) {
    if (D_paus_B00010->parent != NULL) {
        D_paus_D00908[D_paus_B00010->exit]();
        D_80025C08->unk74();
        D_paus_B00010 = D_paus_B00010->parent;
        D_paus_D00908[D_paus_B00010->unk14]();
        D_paus_B00010->lists->cursor = D_paus_B00004->firstItem(D_paus_B00010->lists);
    }
}

void func_paus_00544(void) {
    u32 r; // unsigned: a signed index lets the -1 test be rewritten as r * 20 == -20
    MenuItem *item;

    if (D_paus_B00010 == &D_paus_D002F4) {
        D_80025C78->unkE0(0xAB);
    }
    D_paus_B00004->input(D_paus_B00018, 0, D_paus_B00010->lists);
    r = D_paus_B00010->lists->cursor;
    item = &D_paus_B00010->lists->items[r];
    if (item->unk0 && r != -1) {
        D_paus_D00908[item->unk4](item, D_paus_B00010->lists);
    }
    r = D_paus_B00004->button(0, D_paus_B00010->lists);
    if (r == 7) {
        if (D_paus_B00018[1] == 0) {
            D_paus_B00018[1] = 1;
            D_paus_D00908[5]();
        }
    } else {
        D_paus_B00018[1] = 0;
    }
    if (r == 8) {
        if (D_paus_B00018[0] == 0) {
            D_paus_B00018[0] = 1;
            D_paus_D00908[D_paus_B00010->lists->items[D_paus_B00010->lists->cursor].unk4]();
        }
    } else {
        D_paus_B00018[0] = 0;
    }
}

void func_paus_006E4(void) {
    D_80025C78->unk44(D_80025CF0.unk20);
    D_80025C78->unk40(D_80025CF0.unk1C);
    D_80025C78->unk3C(D_80025CF0.unk18);
}

void func_paus_00750(void) {
    s32 r;

    if (D_paus_D008F4 != 0) {
        D_paus_D008F8 -= D_80025CF0.unk80;
    } else {
        D_paus_B00004->input(D_paus_B00018, 0, D_paus_B00010->lists);
        r = D_paus_B00004->button(0, D_paus_B00010->lists);
        if (r == 7) {
            if (D_paus_B00018[1] == 0) {
                D_paus_B00018[1] = 1;
                D_paus_D00908[5]();
            }
        } else {
            D_paus_B00018[1] = 0;
        }
        if (r == 8) {
            if (D_paus_B00018[0] == 0) {
                D_paus_B00018[0] = 1;
                if (D_paus_B00010->lists->cursor == 0) {
                    D_paus_D008F4 = 1;
                    if (D_8002CC50.unk4 > 0) {
                        D_8002CC50.unk4--;
                    }
                } else {
                    D_paus_D00908[D_paus_B00010->lists->items[1].unk4]();
                }
            }
        } else {
            D_paus_B00018[0] = 0;
        }
    }
    if (D_paus_D008F4 != 0 && D_paus_D008F8 < 0.0f) {
        D_8002CC50.unk8 = 0;
        D_paus_D00908[D_paus_B00010->lists->items[0].unk4]();
    }
}

void func_paus_0092C(void) {
    func_paus_006E4();
    D_80025C78->unkDC();
    D_80025C78->unkE0(0xDB);
    D_paus_D008F4 = 0;
    D_paus_D008F8 = 0.5f;
}

void func_paus_0098C(void) {
    s32 x0;
    s32 y;
    s32 x1;
    char buf[64];
    char *labels[3] = { "Use a Continue?", "Joker einsetzen?", "Utiliser un Joker ?" };

    D_80025C00->set(1);
    y = D_paus_B00010->pos->y - D_80025C00->height() * 4;
    D_80025C18->sprintf(buf, "%s %d", D_paus_D00448[D_80025CF0.unk174], D_80025CF0.unk6F64);
    x0 = 160 - D_80025C00->width(buf) / 2;
    x1 = D_80025C00->width(buf) / 2 + 160;
    D_paus_B00004->text(x0, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, D_paus_D00448[D_80025CF0.unk174], 1);
    D_80025C18->sprintf(buf, "%d", D_80025CF0.unk6F64);
    D_paus_B00004->text(x1 - D_80025C00->width(buf), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
    D_80025C00->set(1);
    y = D_80025C00->height() * 2 + D_paus_B00010->pos->y;
    D_80025C00->set(0);
    D_paus_B00004->text(160 - D_80025C00->width(labels[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        labels[D_80025CF0.unk174], 1);
}

void func_paus_00C6C(void) {
}

void func_paus_00C74(void) {
    D_80025C90->unk0C(D_80025CF0.unk86 == 0);
}

void func_paus_00CB0(void) {
    Menu *prev = D_paus_B00010;

    D_paus_B00010 = &D_paus_D001D8;
    D_paus_B00010->parent = prev;
    D_paus_B00010->lists->cursor = 1;
}

void func_paus_00CE0(void) {
    Menu *prev = D_paus_B00010;

    D_paus_B00010 = &D_paus_D00660;
    D_paus_B00010->parent = prev;
    D_paus_B00010->lists->cursor = 1;
}

void func_paus_00D10(void) {
    Menu *prev = D_paus_B00010;

    D_paus_B00010 = &D_paus_D0017C;
    D_paus_B00010->parent = prev;
    D_paus_B00010->lists->cursor = 1;
}

void func_paus_00D40(void) {
    if (uvModuleGetLoaded('race') != NULL) {
        D_80025CF0.unk8 = 5;
        D_paus_D008FC = 1;
        D_paus_D00900 = 1;
    } else if (uvModuleGetLoaded('batl') != NULL) {
        D_80025CF0.unk8 = 6;
    }
}

void func_paus_00DA8(void) {
    D_80025CF0.unk8 = 14;
}

void func_paus_00DB8(void) {
    s32 i;

    D_80025CF0.unk6EAE++;
    D_80025CF0.unk44 = D_80025C84->unk04(D_80025CF0.unk6EAE);
    D_80025CF0.unk8 = 5;
    for (i = 0; i < D_paus_D008F0; i++) {
        D_80025CF0.unk6EC0[i] += D_80025CF0.unk6ED0[i];
    }
}

void func_paus_00E48(void) {
    if (D_80025CF0.unk6F74 == 2) {
        D_paus_D00074.lists->items[2].unk2 = 2;
        D_paus_D00074.lists->items[1].unk4 = 7;
        if (D_80025CF0.unk6F64 <= 0) {
            D_paus_D00074.lists->items[1].unk2 = 0;
        } else {
            D_paus_D00074.lists->items[1].unk2 = 1;
        }
    } else {
        D_paus_D00074.lists->items[2].unk2 = 1;
        D_paus_D00074.lists->items[1].unk2 = 1;
        D_paus_D00074.lists->items[1].unk4 = 6;
    }
}

void func_paus_00EEC(void) {
    static f32 D_paus_D009C8 = 0.2f;
    s32 x;
    s32 y;

    if (D_paus_B00010 != &D_paus_D006A8) {
        D_paus_B00004->box(0x16, 0xE1, 0x12A, 0x10, 0, 0, 0, 0x80);
    }
    D_80025C00->set(1);
    y = D_80025C00->height() * 2 + D_paus_B00010->pos->y;
    D_80025C00->set(0);
    D_80025C78->unkDC();
    D_80025C78->unkE0(0xDB);
    if (D_paus_B00010 == &D_paus_D00074 || D_paus_B00010 == &D_paus_D0010C) {
        D_80025C78->unkE0(0xE);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D007CC[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D007CC[D_80025CF0.unk174], 1);
        return;
    }
    if (D_paus_B00010 == &D_paus_D001D8 || D_paus_B00010 == &D_paus_D0017C || D_paus_B00010 == &D_paus_D00234 ||
        D_paus_B00010 == &D_paus_D00510) {
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D00424[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D00424[D_80025CF0.unk174], 1);
        D_80025C78->unkD8(0xAB);
        D_80025C78->unkD8(0xE);
        return;
    }
    if (D_paus_B00010 == &D_paus_D00580) {
        D_80025C78->unkE0(0xE);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D007D8[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D007D8[D_80025CF0.unk174], 1);
        return;
    }
    if (D_paus_B00010 == &D_paus_D004A0) {
        D_80025C78->unkE0(0xE);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D007E4[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D007E4[D_80025CF0.unk174], 1);
        return;
    }
    if (D_paus_B00010 == &D_paus_D006A8) {
        D_80025C78->unkE0(0xC);
        D_80025C78->unkE0(0xE);
        D_80025C00->set(0);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D007F0[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D007F0[D_80025CF0.unk174], 1);
        if (D_paus_D009C8 < -0.2) {
            D_paus_D009C8 = 0.2f;
        } else {
            D_paus_D009C8 -= D_80025CF0.unk80;
        }
        if (D_paus_D009C8 > 0.0f) {
            D_80025C00->set(1);
            x = 160 - D_80025C00->width(D_paus_D0043C[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, D_paus_B00010->pos->y - D_80025C00->height() * 2, 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D0043C[D_80025CF0.unk174], 1);
        }
        func_paus_03EF0();
        return;
    }
    if (D_paus_B00010 == &D_paus_D005F0) {
        D_80025C78->unkE0(0xE);
        D_80025C00->set(1);
        y = D_80025C00->height() * 5 + D_paus_B00010->pos->y + 20;
        D_80025C00->set(0);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D007FC[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D007FC[D_80025CF0.unk174], 1);
        if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
        y = y - D_80025C00->height() * 2 - 8;
        x = 160 - D_80025C00->width(D_paus_D00808[D_80025CF0.unk174]) / 2;
        D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                            D_paus_D00808[D_80025CF0.unk174], 1);
        y = y - D_80025C00->height() - 4;
        x = 160 - D_80025C00->width(D_paus_D00814[D_80025CF0.unk174]) / 2;
        D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                            D_paus_D00814[D_80025CF0.unk174], 1);
        if (D_8002CC50.unk30 == 1 || D_8002CC50.unk30 == 2) {
            func_paus_03F60();
            return;
        }
        if (D_8002CC50.unk30 >= 3) {
            func_paus_03FD0();
        }
    } else if (D_paus_B00010 == &D_paus_D00718) {
        D_80025C78->unkE0(0xE);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D00820[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF,
                            0xFF, D_paus_D00820[D_80025CF0.unk174], 1);
    }
}

void func_paus_0197C(void) {
    s32 i;
    s32 k;
    u8 flags[4];
    s16 x;
    s16 y;
    s16 spacing;
    s32 vols[3];
    u32 rows[2] = { 0, 4 };

    vols[0] = D_80025CF0.unk20;
    vols[1] = D_80025CF0.unk1C;
    vols[2] = D_80025CF0.unk18;
    flags[0] = D_80025CF0.unk178;
    flags[1] = D_80025CF0.unk17C;
    flags[2] = D_80025CF0.unk17B;
    flags[3] = D_80025CF0.unk179;
    D_80025C00->set(1);
    y = D_80025C00->height() * 2 + D_paus_B00010->pos->y;
    D_80025C00->set(0);
    D_paus_B00004->text(160 - D_80025C00->width(D_paus_D00430[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        D_paus_D00430[D_80025CF0.unk174], 1);
    D_paus_B00004->box(0x16, 0xE1, 0x12A, 0x10, 0, 0, 0, 0x80);
    D_80025C00->set(1);
    D_80025C00->scale(1.0, 1.0);
    spacing = D_80025C00->height() + 4;
    x = D_80025C00->width("Geschwindigkeit ") + D_paus_D002F4.pos->x;
    y = D_paus_D002F4.pos->y;
    D_80025C44->unk50();
    D_80025C44->unkC(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    for (i = 0; i < 3; i++) {
        func_paus_026C4(vols[i], 8, x, y - 1);
        y -= spacing;
    }
    D_80025C44->unk54();
    y = D_paus_D002F4.pos->y - spacing * 3;
    if (flags[1] == 0) {
        flags[2] = 0;
        D_paus_D002F4.lists->items[5].unk2 = 0;
    } else {
        flags[2] = D_80025CF0.unk17B;
        D_paus_D002F4.lists->items[5].unk2 = 1;
    }
    for (i = 0; i < 4; i++) {
        k = i + 3;
        if (k == D_paus_D002F4.lists->cursor) {
            D_80025C00->color(0xFB, 0xCC, 0x1E, 0xFF);
        }
        if (i == 2) {
            D_80025C00->color(0, 0, 0, 0xAF);
            D_80025C00->print(x + 2, y - 2, D_paus_D003E8[D_80025CF0.unk174][flags[i]]);
            if (k == D_paus_D002F4.lists->cursor) {
                D_80025C00->color(0xFB, 0xCC, 0x1E, 0xFF);
            } else {
                D_80025C00->color(0xD2, 0xD2, 0xD2, 0xFF);
            }
            D_80025C00->print(x, y, D_paus_D003E8[D_80025CF0.unk174][flags[i]]);
            y -= spacing;
        } else {
            if (flags[i] != 0) {
                D_80025C00->color(0, 0, 0, 0xAF);
                D_80025C00->print(x + 2, y - 2, D_paus_D00388[D_80025CF0.unk174][i * 2]);
                if (k == D_paus_D002F4.lists->cursor) {
                    D_80025C00->color(0xFB, 0xCC, 0x1E, 0xFF);
                } else {
                    D_80025C00->color(0xD2, 0xD2, 0xD2, 0xFF);
                }
                D_80025C00->print(x, y, D_paus_D00388[D_80025CF0.unk174][i * 2]);
            } else {
                D_80025C00->color(0, 0, 0, 0xAF);
                D_80025C00->print(x + 2, y - 2, D_paus_D00388[D_80025CF0.unk174][i * 2 + 1]);
                if (k == D_paus_D002F4.lists->cursor) {
                    D_80025C00->color(0xFB, 0xCC, 0x1E, 0xFF);
                } else {
                    D_80025C00->color(0xD2, 0xD2, 0xD2, 0xFF);
                }
                D_80025C00->print(x, y, D_paus_D00388[D_80025CF0.unk174][i * 2 + 1]);
            }
            y -= spacing;
        }
    }
    for (i = 0; i < 2; i++) {
        x = D_paus_D002F4.pos->x - D_80025C00->width(D_paus_D0040C[D_80025CF0.unk174][i]) - 10;
        y = D_paus_D002F4.pos->y - D_80025C00->height() * rows[i] - rows[i] * 4;
        D_80025C00->color(0, 0, 0, 0xAF);
        D_80025C00->print(x + 2, y - 2, D_paus_D0040C[D_80025CF0.unk174][i]);
        D_80025C00->color(0xFF, 0x7F, 0x1E, 0xFF);
        D_80025C00->print(x, y, D_paus_D0040C[D_80025CF0.unk174][i]);
    }
}

void func_paus_020F0(void) {
    s32 i;

    D_80025C78->unkE0(0xAB);
    D_paus_B00010 = &D_paus_D002F4;
    for (i = 0; i < D_paus_B00010->nLists; i++) {
        D_paus_B00010->lists[i].cursor = D_paus_B00004->firstItem(&D_paus_B00010->lists[i]);
    }
    func_paus_02550();
}

void func_paus_021BC(void) {
    s32 i;

    D_paus_B00010 = &D_paus_D00364;
    for (i = 0; i < D_paus_B00010->nLists; i++) {
        D_paus_B00010->lists[i].cursor = D_paus_B00004->firstItem(&D_paus_B00010->lists[i]);
    }
}

void func_paus_02268(void) {
    D_paus_B00004->slider(&D_80025CF0.unk20, 8, 1, 0, D_paus_B00010);
}

void func_paus_022B0(void) {
    D_paus_B00004->slider(&D_80025CF0.unk1C, 8, 1, 1, D_paus_B00010);
}

void func_paus_022F8(void) {
    D_paus_B00004->slider(&D_80025CF0.unk18, 8, 1, 2, D_paus_B00010);
}

void func_paus_02340(void) {
    func_paus_00428(&D_80025CF0.unk178);
    D_80025C78->unkF4(D_80025CF0.unk178);
}

void func_paus_02380(void) {
    func_paus_00428(&D_80025CF0.unk179);
}

void func_paus_023A4(void) {
    func_paus_00428(&D_80025CF0.unk17A);
}

void func_paus_023C8(void) {
    s32 prev;

    prev = D_80025CF0.unk17B;
    func_paus_02854(&D_80025CF0.unk17B, 0, 2);
    if (D_80025CF0.unk24 == 2 && D_80025CF0.unk17B == 1) {
        if (prev == 0) {
            D_80025CF0.unk17B = 2;
        } else if (prev == 2) {
            D_80025CF0.unk17B = 0;
        }
    }
}

void func_paus_0244C(void) {
    func_paus_00428(&D_80025CF0.unk17C);
}

void func_paus_02470(void) {
    s32 r;

    r = D_paus_B00004->leftRight(0, D_paus_B00010);
    if (r == 1) {
        if (D_paus_B00018[4] == 0) {
            D_paus_B00018[4] = 1;
            if (--D_80025CF0.unk174 < 0) {
                D_80025CF0.unk174 = 2;
            }
        }
    } else {
        D_paus_B00018[4] = 0;
    }
    if (r == 2) {
        if (D_paus_B00018[5] == 0) {
            D_paus_B00018[5] = 1;
            if (++D_80025CF0.unk174 >= 3) {
                D_80025CF0.unk174 = 0;
            }
        }
    } else {
        D_paus_B00018[5] = 0;
    }
}

void func_paus_02548(void) {
}

void func_paus_02550(void) {
    func_paus_006E4();
    D_80025C78->unkDC();
    if (D_80025CF0.unk24 == 2 && D_80025CF0.unk17B == 1) {
        D_80025CF0.unk17B = 2;
    }
}

void func_paus_025B4(void) {
    D_8002CD98.unk2D0 = D_80025CF0.unk18;
    D_8002CD98.unk2D4 = D_80025CF0.unk1C;
    D_8002CD98.unk2D8 = D_80025CF0.unk20;
    D_8002CD98.unk2DC = D_80025CF0.unk178;
    D_8002CD98.unk2DD = D_80025CF0.unk179;
    D_8002CD98.unk2DE = D_80025CF0.unk17B;
    D_8002CD98.unk2DF = D_80025CF0.unk17C;
}

void func_paus_02600(void) {
    Menu *prev = D_paus_B00010;

    D_paus_B00010 = &D_paus_D00510;
    D_paus_B00010->parent = prev;
    D_paus_B00010->lists->cursor = 1;
}

void func_paus_02630(void) {
    D_80025CF0.unk17F = D_80025CF0.unk44;
    D_80025CF0.unk8 = 14;
}

void func_paus_0264C(void) {
    Menu *prev;

    D_80025C78->unkE0(0xE);
    prev = D_paus_B00010;
    D_paus_B00010 = &D_paus_D00234;
    D_paus_B00010->parent = prev;
    D_paus_B00010->lists->cursor = 1;
}

void func_paus_026A8(void) {
    D_80025CF0.unk17E = D_80025CF0.unk44;
    D_80025CF0.unk8 = 14;
}

void func_paus_026C4(s32 value, s32 max, s32 x, s32 y) {
    s32 w;
    s32 h;
    f32 frac;

    D_80025C44->unk14(0x11);
    D_80025C20->size(0x11, 1, &w, &h, 0);
    D_80025C44->rect(x, w + x - 1, y, h + y - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->unk14(0x12);
    D_80025C20->size(0x12, 1, &w, &h, 0);
    frac = (f32)value / (f32)max;
    D_80025C44->rect(x, x + ((s32)(w * frac) - 1.0f), y + 2, y + h + 1, 0.0f, frac, 0.0f, 1);
}

void func_paus_02854(u8 *value, s32 min, s32 max) {
    static s32 D_paus_D009D4[4] = { 0 };
    s32 r;

    r = D_paus_B00004->leftRight(0, D_paus_B00010);
    if (D_paus_D009D4[0] == 0) {
        if (r == 1) {
            if (*value == min) {
                *value = max;
            } else {
                *value = *value - 1;
            }
        } else if (r == 2) {
            if (*value >= max) {
                *value = min;
            } else {
                *value = *value + 1;
            }
        }
    }
    D_paus_D009D4[0] = r;
}

void func_paus_02904(void) {
    D_8002CC50.unk38 = 1;
}

void func_paus_02914(void) {
    s32 file;
    s32 pad; // unreferenced: its stack slot sets the frame layout
    s32 r;
    s32 prev;

    prev = D_80025CF0.unk6F9A;
    D_80025CF0.unk6F9A = D_80025BE8->unk2C(0);
    switch (D_80025CF0.unk6F98) {
        case 8:
            if (D_80025CF0.unk6F74 == 2) {
                if (D_80025CF0.unk6F96 != 0) {
                    if (D_80025CF0.unk6F90 < 3) {
                        D_80025CF0.unk6F98 = 0;
                        func_paus_001F0(7);
                        return;
                    }
                    D_80025CF0.unk6F98 = 0;
                    D_80025CF0.unk6F96 = 0;
                    D_paus_B00008->unk08(9);
                    return;
                }
                D_80025CF0.unk6F98 = 0;
                D_80025CF0.unk6F96 = 0;
                D_paus_B00008->unk08(11);
                return;
            }
            if (D_80025CF0.unk6F96 != 0) {
                D_80025CF0.unk6F98 = 0;
                func_paus_001F0(7);
            }
            break;
        case 0:
            if (D_paus_B00010->unk20 == 0) {
                D_paus_B00010->unk20 = 1;
                D_paus_B00010->lists->cursor = 0;
            }
            break;
        case 1:
            break;
        case 2:
            switch (D_80025CF0.unk6F9A) {
                case 2:
                    D_80025CF0.unk6F98 = 7;
                    break;
                case 8:
                case 9:
                case 17:
                    D_80025CF0.unk6F98 = 4;
                    break;
                case 1:
                case 3:
                    if (prev != D_80025CF0.unk6F9A) {
                        D_80025CF0.unk6F98 = 1;
                        return;
                    }
                    D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
                    file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
                    if (file >= 0 && file == D_80025CF0.unk6F9C) {
                        switch (D_80025BE8->unk58(0, file, 0, 0x400, &D_8002CD98)) {
                            case 0:
                                D_80025CF0.unk6F98 = 3;
                                break;
                            case 1:
                                D_80025CF0.unk6F98 = 5;
                                break;
                            case 2:
                            case 8:
                            case 9:
                            case 17:
                                D_80025CF0.unk6F98 = 4;
                                break;
                            default:
                                D_80025CF0.unk6F98 = 6;
                                break;
                        }
                    } else {
                        D_80025CF0.unk6F98 = 4;
                    }
                    break;
                case 0:
                default:
                    D_80025CF0.unk6F98 = 5;
                    break;
            }
            break;
    }
    if (D_paus_B00010->unk20 != 0) {
        D_paus_B00004->input(D_paus_B00018, 0, D_paus_B00010->lists);
        r = D_paus_B00004->button(0, D_paus_B00010->lists);
        if (r == 7) {
            if (D_paus_B00018[1] == 0) {
                D_paus_B00018[1] = 1;
                D_paus_D00908[5]();
            }
        } else {
            D_paus_B00018[1] = 0;
        }
        if (r == 8) {
            if (D_paus_B00018[0] == 0) {
                D_paus_B00018[0] = 1;
                D_paus_D00908[D_paus_B00010->lists->items[D_paus_B00010->lists->cursor].unk4]();
            }
        } else {
            D_paus_B00018[0] = 0;
        }
    } else if (D_80025CF0.unk6F98 == 6 || D_80025CF0.unk6F98 == 5 || D_80025CF0.unk6F98 == 4 ||
               D_80025CF0.unk6F98 == 7) {
        if (D_paus_B00004->button(0, D_paus_B00010->lists) == 7) {
            if (D_paus_B00018[1] == 0) {
                D_paus_B00018[1] = 1;
                func_paus_03E6C();
            }
        } else {
            D_paus_B00018[1] = 0;
        }
    }
}

// The language-dependent font choice is one physical line in the original (a macro): its two
// branches' address loads are then ordered as the ROM has them.
void func_paus_02D78(void) {
    static f32 D_paus_D009E4 = 2.0f;
    s32 x;
    s32 y;
    char buf[32];

    D_paus_B00004->box(0x16, 0xE1, 0x12A, 0x10, 0, 0, 0, 0x80);
    if (D_80025CF0.unk6F98 == 6 || D_80025CF0.unk6F98 == 5 || D_80025CF0.unk6F98 == 4 || D_80025CF0.unk6F98 == 7) {
        D_80025C00->set(1);
        D_paus_B00004->text(160 - D_80025C00->width(D_paus_D008E0[D_80025CF0.unk174]) / 2, 66, 1, 0xFB, 0xCC, 0x1E,
                            0xFF, D_paus_D008E0[D_80025CF0.unk174], 1);
    }
    switch (D_80025CF0.unk6F98) {
        case 0:
            D_80025C78->unkE0(0xE);
            if (D_80025CF0.unk174 != 0) D_80025C00->set(1); else D_80025C00->set(0);
            y = D_80025C00->height() * 2 + D_paus_B00010->pos->y;
            if (D_80025CF0.unk6F96 != 0) {
                D_80025C18->sprintf(buf, "%s", D_paus_D0082C[D_80025CF0.unk174]);
            } else {
                D_80025C18->sprintf(buf, "%s", D_paus_D00820[D_80025CF0.unk174]);
            }
            x = 160 - D_80025C00->width(buf) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 1 : 0, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
            D_80025CF0.unk6F98 = 0;
            return;
        case 1:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            if (D_paus_D009E4 > 0) {
                D_paus_D009E4 -= D_80025CF0.unk80;
            }
            if (D_paus_D009E4 > 0.0f) {
                if (D_80025CF0.unk174 != 0) D_80025C00->set(1); else D_80025C00->set(0);
                y = D_80025C00->height() * 2 + D_paus_B00010->pos->y;
                x = 160 - D_80025C00->width(D_paus_D00838[D_80025CF0.unk174]) / 2;
                D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 1 : 0, 0x1E, 0xE3, 0xFF, 0xFF,
                                    D_paus_D00838[D_80025CF0.unk174], 1);
                y = D_paus_B00010->pos->y;
                if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
                x = 160 - D_80025C00->width(D_paus_D00844[D_80025CF0.unk174]) / 2;
                D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                    D_paus_D00844[D_80025CF0.unk174], 1);
            } else {
                D_paus_D009E4 = 2.0f;
                D_80025CF0.unk6F98 = 2;
            }
            break;
        case 7:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            y = D_paus_B00010->pos->y + 30;
            if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
            x = 160 - D_80025C00->width(D_paus_D00850[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D00850[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - D_paus_B00010->spacing;
            x = 160 - D_80025C00->width(D_paus_D0085C[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D0085C[D_80025CF0.unk174], 1);
            D_80025CF0.unk6F98 = 2;
            break;
        case 4:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            y = D_paus_B00010->pos->y + 30;
            if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
            x = 160 - D_80025C00->width(D_paus_D00868[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D00868[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - D_paus_B00010->spacing;
            x = 160 - D_80025C00->width(D_paus_D00874[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D00874[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - D_paus_B00010->spacing;
            x = 160 - D_80025C00->width(D_paus_D00880[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D00880[D_80025CF0.unk174], 1);
            D_80025CF0.unk6F98 = 2;
            break;
        case 5:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            y = D_paus_B00010->pos->y + 30;
            if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
            x = 160 - D_80025C00->width(D_paus_D00898[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D00898[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - D_paus_B00010->spacing;
            x = 160 - D_80025C00->width(D_paus_D0088C[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D0088C[D_80025CF0.unk174], 1);
            D_80025CF0.unk6F98 = 2;
            break;
        case 6:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            y = D_paus_B00010->pos->y + 30;
            if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
            x = 160 - D_80025C00->width(D_paus_D008A4[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D008A4[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - D_paus_B00010->spacing;
            x = 160 - D_80025C00->width(D_paus_D0088C[D_80025CF0.unk174]) / 2;
            D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_paus_D0088C[D_80025CF0.unk174], 1);
            D_80025CF0.unk6F98 = 2;
            break;
        case 3:
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xDB);
            if (D_paus_D009E4 > 0) {
                D_paus_D009E4 -= D_80025CF0.unk80;
            }
            if (D_paus_D009E4 > 0.0f) {
                y = D_paus_B00010->pos->y + 30;
                if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
                x = 160 - D_80025C00->width(D_paus_D008B0[D_80025CF0.unk174]) / 2;
                D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                    D_paus_D008B0[D_80025CF0.unk174], 1);
            } else {
                D_80025CF0.unk6F98 = 8;
            }
            break;
    }
    D_paus_B00010->unk20 = 0;
}

void func_paus_03E6C(void) {
    func_paus_006E4();
    D_80025C78->unkDC();
    D_80025C78->unkE0(0xDB);
    D_8002CC50.unk38 = 0;
    D_8002CC50.unk3A = D_80025BE8->unk2C(0);
    D_paus_B00010->unk20 = 1;
}

void func_paus_03EF0(void) {
    if (D_paus_D008FC != 0) {
        D_80025C78->play(&D_paus_B00020, 0xD7, 0x7FFF, D_80025C78->unk4C(), 0.5f);
        D_paus_D008FC = 0;
    }
}

void func_paus_03F60(void) {
    if (D_paus_D00904 != 0) {
        D_80025C78->play(&D_paus_B00030, 0xF6, 0x7FFF, D_80025C78->unk4C(), 0.5f);
        D_paus_D00904 = 0;
    }
}

void func_paus_03FD0(void) {
    switch ((s32)(D_80025C2C->rand() * 3.0f)) {
        case 0:
            if (D_paus_D00900 != 0) {
                D_80025C78->play(&D_paus_B00028, 0xD8, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_paus_D00900 = 0;
            }
            break;
        case 1:
            if (D_paus_D00900 != 0) {
                D_80025C78->play(&D_paus_B00028, 0xD9, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_paus_D00900 = 0;
            }
            break;
        case 2:
            if (D_paus_D00900 != 0) {
                D_80025C78->play(&D_paus_B00028, 0xDA, 0x7FFF, D_80025C78->unk4C(), 0.5f);
                D_paus_D00900 = 0;
            }
            break;
    }
}

void func_paus_04150(void) {
    D_8002CC50.unk38 = 8;
}

void func_paus_04160(void) {
    D_80025CF0.unk6F98 = 0;
    D_80025CF0.unk6F96 = 0;
    D_paus_B00008->unk08(8);
}

void func_paus_041A0(void) {
    if (D_paus_B00004->button(0, D_paus_B00010->lists) == 8) {
        if (D_paus_B00018[0] == 0) {
            D_paus_B00018[0] = 1;
            D_paus_D00908[D_paus_B00010->lists->items[0].unk4]();
        }
    } else {
        D_paus_B00018[0] = 0;
    }
}

void func_paus_0423C(void) {
    static f32 D_paus_D009E8 = 0.2f;
    char lines[4][64];
    s32 i;
    s32 x;
    s32 y;

    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xC);
    D_80025C18->sprintf(lines[0], "%s", D_paus_D008BC[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[1], "%s", D_paus_D008C8[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[2], "%s", D_paus_D008D4[D_80025CF0.unk174]);
    if (D_80025CF0.unk174 != 0) {
        D_80025C00->set(11);
    } else {
        D_80025C00->set(1);
    }
    y = D_80025C00->height() * 2 + 120;
    for (i = 0; i < 3; i++) {
        x = 160 - D_80025C00->width(lines[i]) / 2;
        D_paus_B00004->text(x, y, (D_80025CF0.unk174 != 0) ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF, lines[i], 1);
        y = y - D_80025C00->height() - D_paus_B00010->spacing;
    }
    y = y - D_80025C00->height() - D_paus_B00010->spacing;
    if (D_paus_D009E8 < -0.2) {
        D_paus_D009E8 = 0.2f;
    } else {
        D_paus_D009E8 -= D_80025CF0.unk80;
    }
    if (D_paus_D009E8 > 0.0f) {
        D_80025C00->set(1);
        x = 160 - D_80025C00->width(D_paus_D0043C[D_80025CF0.unk174]) / 2;
        D_paus_B00004->text(x, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, D_paus_D0043C[D_80025CF0.unk174], 1);
    }
}

void func_paus_04574(void) {
    func_paus_006E4();
    D_80025C78->unkDC();
    D_80025C78->unkE0(0xDB);
    D_80025C78->unkE0(0xE);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(PauseInterface *);
} D_paus_D009EC = { 0x18, 0, func_paus_00000 };


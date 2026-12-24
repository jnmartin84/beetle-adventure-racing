// results.o: end-of-race result screens: standings, record times, name entry, circuit points
// and awards (resu)
#include "common.h"
#include "kernel.h"

typedef struct {
    s32 unk0;
    s32 unk4;
} SndHandle; // size = 0x8

// one AI or player result as filled by ai.o
typedef struct {
    f32 time;
    f32 lap;
    s16 player;
    char *name;
} RaceResult; // size = 0x10

typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8; // next game state
    /* 0x000C */ u8 padC[0x10 - 0xC];
    /* 0x0010 */ s32 unk10;
    /* 0x0014 */ u8 pad14[0x20 - 0x14];
    /* 0x0020 */ s32 unk20; // speech volume
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x44 - 0x2C];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x7C - 0x48];
    /* 0x007C */ f32 unk7C; // clock
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x9C - 0x84];
    /* 0x009C */ s16 unk9C; // replay
    /* 0x009E */ u8 pad9E[0xB8 - 0x9E];
    /* 0x00B8 */ s32 unkB8;
    /* 0x00BC */ u8 padBC[0xE4 - 0xBC];
    /* 0x00E4 */ f32 unkE4; // race time
    /* 0x00E8 */ u8 padE8[0xEC - 0xE8];
    /* 0x00EC */ f32 unkEC;
    /* 0x00F0 */ char *unkF0; // track name
    /* 0x00F4 */ u8 padF4[0x150 - 0xF4];
    /* 0x0150 */ char unk150[16]; // player name
    /* 0x0160 */ u8 pad160[0x174 - 0x160];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178[0x180 - 0x178];
    /* 0x0180 */ s32 unk180; // circuit
    /* 0x0184 */ s32 unk184; // races in the circuit
    /* 0x0188 */ s32 unk188;
    /* 0x018C */ u8 pad18C[0x6E9C - 0x18C];
    /* 0x6E9C */ s32 unk6E9C; // results screen
    /* 0x6EA0 */ s32 unk6EA0[2]; // record rank of each human player
    /* 0x6EA8 */ u8 unk6EA8[4];
    /* 0x6EAC */ u8 pad6EAC[0x6EAE - 0x6EAC];
    /* 0x6EAE */ s16 unk6EAE; // race in the circuit
    /* 0x6EB0 */ u8 pad6EB0[0x6EC0 - 0x6EB0];
    /* 0x6EC0 */ s16 unk6EC0[8]; // circuit points
    /* 0x6ED0 */ s16 unk6ED0[8]; // race points
    /* 0x6EE0 */ f32 unk6EE0[8]; // best lap
    /* 0x6F00 */ f32 unk6F00[8]; // race time
    /* 0x6F20 */ char *unk6F20[8]; // racer names
    /* 0x6F40 */ u8 pad6F40[0x6F60 - 0x6F40];
    /* 0x6F60 */ s32 unk6F60; // the human player's racer
    /* 0x6F64 */ s32 unk6F64; // continues
    /* 0x6F68 */ s32 unk6F68;
    /* 0x6F6C */ s32 unk6F6C; // bonus points
    /* 0x6F70 */ s32 unk6F70;
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6F88 - 0x6F78];
    /* 0x6F88 */ f32 unk6F88; // screen timer
    /* 0x6F8C */ f32 unk6F8C; // screen timeout
    /* 0x6F90 */ s32 unk6F90; // circuit standing
    /* 0x6F94 */ s16 unk6F94;
    /* 0x6F96 */ s16 unk6F96;
} GameState;

typedef struct {
    char names[5][16];
    f32 times[5];
} TrackRecord; // size = 0x64

typedef struct {
    /* 0x000 */ TrackRecord tracks[6];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ s32 unk260;
    /* 0x264 */ s32 unk264;
    /* 0x268 */ u8 pad268[0x26B - 0x268];
    /* 0x26B */ u8 unk26B[6];
    /* 0x271 */ u8 unk271[18];
} SaveData;

typedef struct {
    void (*unload)(void);
    s32 (*points)(s32 place);
    void (*open)(s32 screen);
    void (*update)(void);
    void (*unk10)(void);
    void (*draw)(void);
    s32 (*addRecord)(f32 time);
    s32 (*rank)(f32 time);
    void (*banner)(s32 x, s32 y, s32 flip);
    s16 (*unk24)(s32 place);
    s32 (*unk28)(s32, s32);
} ResuInterface;

// interface table of menu.o (menu)
typedef struct {
    void *unk00[0x24 / 4];
    void (*box)(s32, s32, s32, s32, s32, s32, s32, s32);
    void *unk28[(0x3C - 0x28) / 4];
    void (*unk3C)(s32);
    void (*text)(s32 x, s32 y, s32 font, s32 r, s32 g, s32 b, s32 a, char *str, s32);
} MenuInterface;

// interface table of pause.o (paus)
typedef struct {
    void *unk00;
    void (*open)(s32 screen);
    void (*update)(void);
    void (*draw)(void);
    void *unk10;
    void (*unk14)(void);
} PausInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x5C / 4];
    void (*unk5C)(u8);
} EmitInterface;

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

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
} StrgInterface;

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
    void (*unkC)(s32 id, s32 vol, f32, s32);
    void *unk10[(0x20 - 0x10) / 4];
    void (*unk20)(s32);
    void (*unk24)(s32);
    void (*unk28)(s32);
    void *unk2C[(0x44 - 0x2C) / 4];
    void (*unk44)(s32);
    f32 (*unk48)(void);
    f32 (*unk4C)(void);
    void *unk50[(0x60 - 0x50) / 4];
    void (*unk60)(SndHandle *h, s32 id, s32 vol, f32);
    void *unk64[(0x70 - 0x64) / 4];
    void (*stop)(SndHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*init)(SndHandle *h);
    void *unkD0[(0xDC - 0xD0) / 4];
    void (*unkDC)(void);
    void (*unkE0)(s32);
    void (*unkE4)(s32);
} SndInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unk0C)(s32 track);
} ScenInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s32 port, s32 button);
    void *unk20[(0x28 - 0x20) / 4];
    s32 (*unk28)(s32 port, s32 button);
    f32 (*unk2C)(s32 port, s32 axis);
} RplyInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00[0x44 / 4];
    // func_aimd_0617C (ai.c): `s32 func_aimd_0617C(AiRank *out)`, one argument (the two-argument
    // prototype made every call copy a stale constant into $a1)
    s32 (*unk44)(RaceResult *results);
} AimdInterface;

extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern StrgInterface *D_80025C18; // uvstring_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern ScenInterface *D_80025C84; // scene.o
extern RplyInterface *D_80025C90; // replay.o
extern AimdInterface *D_80025CAC; // ai.o
extern GameState D_80025CF0;
extern SaveData D_8002CD98;
extern s32 D_8002CFFC;  // D_8002CD98.unk264, read and written directly in the record screen
extern u8 D_8002D003[]; // D_8002CD98.unk26B

static s32 D_resu_B00000;
static s32 D_resu_B00004;
static s32 D_resu_B00008[8]; // racers by race time
static s32 D_resu_B00028[10]; // racers by circuit points
static RaceResult D_resu_B00050[8];
static s32 D_resu_B000D0;
static s32 D_resu_B000D4; // racers
static s32 D_resu_B000D8; // name entry cursor
static s32 D_resu_B000DC; // name entry length
static f32 D_resu_B000E0[10];
static MenuInterface *D_resu_B00108;
static PausInterface *D_resu_B0010C;
static SndHandle D_resu_B00110;
static SndHandle D_resu_B00118;
static SndHandle D_resu_B00120;
static SndHandle D_resu_B00128;
static SndHandle D_resu_B00130;
static SndHandle D_resu_B00138;
static u8 D_resu_B00140;
static u8 D_resu_B00141;

void func_resu_001B8(void);
s32 func_resu_002A8(s32 place);
void func_resu_002BC(s32 screen);
void func_resu_00AC8(void);
void func_resu_01390(void);
void func_resu_013BC(void);
void func_resu_01AF8(void);
void func_resu_01B00(void);
void func_resu_02B9C(void);
void func_resu_03284(void);
void func_resu_04474(void);
void func_resu_04D20(void);
void func_resu_05608(void);
void func_resu_05DE8(void);
void func_resu_05E18(void);
void func_resu_05ED8(void);
s32 func_resu_05F94(f32 time);
s32 func_resu_060F0(f32 time);
void func_resu_06184(void);
void func_resu_0620C(void);
void func_resu_06338(s32 x, s32 y, s32 flip);
void func_resu_064C4(s32 a, s32 b, s32 c, s32 d);
s16 func_resu_06528(s32 place);
s32 func_resu_06550(s32 a, s32 b);
void func_resu_0659C(s16 id, s32 *flag);
void func_resu_066E8(void);
void func_resu_06710(void);
void func_resu_06738(void);
void func_resu_067CC(void);
void func_resu_067F4(void);

char *D_resu_D00000[3][3] = {
    { "Easy", "Medium", "Hard" },
    { "Einfach", "Mittel", "Schwierig" },
    { "Facile", "Moyen", "Difficile" },
};
char *D_resu_D00024[3] = { "Get Ready", "Auf die Pl@tze", "A vos marques..." };
char *D_resu_D00030[3][4] = {
    { "Novice Circuit", "Advanced Circuit", "Pro Circuit", "Bonus Circuit" },
    { "Anf@nger-Kurs", "Fortgeschr.-Kurs", "Profi-Kurs", "Bonus-Kurs" },
    { "Circuit Espoir", "Circuit Confirm)", "Circuit Pro", "Circuit Bonus" },
};
s32 D_resu_D00060 = 185; // top banner y
s32 D_resu_D00064 = 22;  // bottom banner y
u8 D_resu_D00068 = 0;
s32 D_resu_D0006C = 0; // bonus points shown
s32 D_resu_D00070 = 0;
s32 D_resu_D00074 = 0;
s32 D_resu_D00078 = 0;
s32 D_resu_D0007C = -1; // player entering a name
char *D_resu_D00080[3] = { "Total Points", "Gesamtpunkte", "Total points" };
char *D_resu_D0008C[3] = { "Circuit Standings", "Runden-Statistik", "Classement circuit" };
char *D_resu_D00098[3] = { "Place", "Platz", "Place" };
char *D_resu_D000A4[3][3] = {
    { "Driver", "Fahrer", "Pilote" },
    { "Race", "Rennen", "Course" },
    { "Season", "Saison", "Saison" },
};
char *D_resu_D000C8[3] = { "Player Results", "Spieler-Ergebnisse", "R)sultats pilotes" };
char *D_resu_D000D4[3] = { "Race Time", "Rennzeit", "Temps course" };
char *D_resu_D000E0[3] = { "Record Time", "Rekordzeit", "Temps record" };
char *D_resu_D000EC[3] = { "Bonus Points", "Bonuspunkte", "Points bonus" };
char *D_resu_D000F8[3] = { "Continues", "Joker", "Continuer" };
char *D_resu_D00104[3] = { "New Record", "Neuer Rekord", "Nouveau Record" };
char *D_resu_D00110[3] = { "Points", "Punkte", "Points" };
char *D_resu_D0011C[3][3] = {
    { "Delete", "Space", "Enter" },
    { "L#schen", "Leerzeichen", "Enter" },
    { "Supprimer", "Espace", "Entr)e" },
};
char *D_resu_D00140[3] = { "Disqualified!", "Disqualifiziert!", "Disqualifi) !" };
char *D_resu_D0014C[3] = { "YOU WIN!", "SIE GEWINNEN!", "VOUS AVEZ GAGNE!" };
char *D_resu_D00158[3] = { "Nice try...you need 1st overall", "Guter Versuch... Sie m$ssen $berall",
                           "Pas mal...Vous devez terminer premier" };
char *D_resu_D00164[3] = { "to advance to the next circuit.", "den 1. Platz belegen, um weiterzukommen.",
                           "pour passer au circuit suivant." };
char *D_resu_D00170[3] = { "Multiplayer Track Awarded!", "Mehrspieler-Strecke ge#ffnet!",
                           "Circuit multijoueur accord) !" };
char *D_resu_D0017C[3][8] = {
    { "1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th" },
    { "1.", "2.", "3.", "4.", "5.", "6.", "7.", "8." },
    { "1(re", "2e", "3e", "4e", "5e", "6e", "7e", "8e" },
};
char *D_resu_D001DC[3] = { "Enter Your Name", "Namen Eingeben", "Tapez Votre Pseudo" };
char *D_resu_D001E8[3] = { "Game Over", "Game Over", "Fin De Partie" };
char *D_resu_D001F4[3] = { "You need to rank 3rd or better", "Sie m$ssen mindestens den dritten ",
                           "Vous devez terminer au moins 3e" };
char *D_resu_D00200[3] = { "in Circuit Standings to advance.", "Tabellenplatz belegen, um weiterzukommen.",
                           "sur ce circuit pour vous qualifier." };
char *D_resu_D0020C[3][2] = {
    { "PLAYER 1", "PLAYER 2" },
    { "SPIELER 1", "SPIELER 2" },
    { "PILOTE 1", "PILOTE 2" },
};
char *D_resu_D00224[3] = { "You set a new track record!", "Neuer Streckenrekord!", "Vous avez battu le record !" };
char *D_resu_D00230[3] = { "Cheat Menu activated", "Cheat-Men$ aktiviert", "Menu aide au pilotage activ)" };
char *D_resu_D0023C[3] = { "New Cheat Awarded", "Neuer Cheat gewonnen", "Nouveau d)lire !" };
s32 D_resu_D00248[4] = { 50, 55, 60, 70 }; // bonus points needed per circuit
s32 D_resu_D00258[4][6] = {
    { 2, 6, 13, 0, 0, 0 },
    { 4, 10, 18, 26, 35, 0 },
    { 7, 14, 22, 32, 42, 50 },
    { 10, 20, 30, 40, 50, 60 },
};
s16 D_resu_D002B8[8] = { 10, 8, 6, 5, 4, 3, 2, 1 }; // race points per place
char D_resu_D002C8[44] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890.:?!DSE";
s32 D_resu_D002F4 = 1;
s32 D_resu_D002F8 = 1;
s32 D_resu_D002FC = 1;
s32 D_resu_D00300 = 1;
s32 D_resu_D00304 = 1;
s32 D_resu_D00308 = 1;
s32 D_resu_D0030C = 1;
s32 D_resu_D00310 = 1;

void func_resu_00000(ResuInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_resu_001B8;
    iface->unk28 = func_resu_06550;
    iface->points = func_resu_002A8;
    iface->open = func_resu_002BC;
    iface->update = func_resu_00AC8;
    iface->unk10 = func_resu_01390;
    iface->draw = func_resu_013BC;
    iface->addRecord = func_resu_05F94;
    iface->rank = func_resu_060F0;
    iface->banner = func_resu_06338;
    iface->unk24 = func_resu_06528;
#line 359
    D_resu_B00108 = uvModuleGet('menu');
#line 371
    D_resu_B0010C = uvModuleGet('paus');
    uvFtAcquire('UVTX', 0x16);
    D_resu_B000D4 = ((D_80025CF0.unk28 < 8 - D_80025CF0.unk24) ? D_80025CF0.unk28 : 8 - D_80025CF0.unk24) +
                    D_80025CF0.unk24;
    D_80025C78->init(&D_resu_B00110);
    D_80025C78->init(&D_resu_B00118);
    D_80025C78->init(&D_resu_B00120);
    D_80025C78->init(&D_resu_B00128);
    D_80025C78->init(&D_resu_B00130);
    D_80025C78->init(&D_resu_B00138);
}

void func_resu_001B8(void) {
    D_80025C78->stop(&D_resu_B00110);
    D_80025C78->stop(&D_resu_B00118);
    D_80025C78->stop(&D_resu_B00120);
    D_80025C78->stop(&D_resu_B00128);
    D_80025C78->stop(&D_resu_B00130);
    D_80025C78->stop(&D_resu_B00138);
    D_80025BF4->unk5C(D_resu_B00140);
    D_80025BF4->unk5C(D_resu_B00141);
}

s32 func_resu_002A8(s32 place) {
    return D_resu_D00248[place];
}

// The screen test reads the state field just stored (`D_80025CF0.unk6E9C == 8`, not `screen`):
// the optimiser forwards the stored value, but the code generator still spends one scratch
// register on it, which puts every later scratch register where the ROM has it.
void func_resu_002BC(s32 screen) {
    s32 i;

    D_80025CF0.unk6E9C = screen;
    D_80025CF0.unk6F88 = 0.0f;
    D_80025CF0.unk6F8C = 0.0f;
    if (D_80025CF0.unk6F96 != 0 && D_80025CF0.unk6F94 != 0 && D_80025CF0.unk6E9C == 8 && D_80025CF0.unk6F74 != 2) {
        D_80025CF0.unk6E9C = 12;
    }
    switch (D_80025CF0.unk6E9C) {
        case 1:
            D_resu_D0007C = 0;
            D_80025CF0.unkB8 = 0;
            D_80025CF0.unk6F96 = 0;
            if (D_80025CF0.unk9C == 0) {
                D_80025CAC->unk44(D_resu_B00050);
                func_resu_0620C();
                func_resu_06184();
                func_resu_05ED8();
            }
            if (D_80025CF0.unk6F74 != 3) {
                D_80025CF0.unk6EA0[0] = func_resu_05F94(D_80025CF0.unk6F00[D_80025CF0.unk6F60]);
                D_80025CF0.unk6EA0[1] = 10;
                if (D_80025CF0.unk6F74 != 2 && D_80025CF0.unk6EA0[0] < 5) {
                    D_8002CD98.tracks[D_80025C84->unk0C(D_80025CF0.unk44)].names[D_80025CF0.unk6EA0[0]][0] = 0;
                }
            } else {
                if (D_80025CF0.unk6F00[0] <= D_80025CF0.unk6F00[1]) {
                    D_80025CF0.unk6EA0[0] = func_resu_05F94(D_80025CF0.unk6F00[0]);
                    D_80025CF0.unk6EA0[1] = func_resu_05F94(D_80025CF0.unk6F00[1]);
                } else {
                    D_80025CF0.unk6EA0[1] = func_resu_05F94(D_80025CF0.unk6F00[1]);
                    D_80025CF0.unk6EA0[0] = func_resu_05F94(D_80025CF0.unk6F00[0]);
                }
                for (i = 0; i < 2; i++) {
                    if (D_80025CF0.unk6EA0[i] < 5) {
                        D_8002CD98.tracks[D_80025C84->unk0C(D_80025CF0.unk44)].names[D_80025CF0.unk6EA0[i]][0] = 0;
                    }
                }
                if (D_80025CF0.unk6EA0[0] < 5) {
                    D_resu_D0007C = 0;
                } else if (D_80025CF0.unk6EA0[1] < 5) {
                    D_resu_D0007C = 1;
                } else {
                    D_resu_D0007C = 10;
                }
            }
            break;
        case 2:
            D_resu_B000D8 = 0;
            D_resu_B000DC = 0;
            break;
        case 3:
            D_80025CF0.unk6F96 = 1;
            D_80025CF0.unk6F8C = 60.0f;
            break;
        case 4:
            if (D_80025CF0.unk9C == 0) {
                D_80025CAC->unk44(D_resu_B00050);
                func_resu_0620C();
                func_resu_06184();
                func_resu_05ED8();
            }
            if (D_80025CF0.unk6F74 == 2) {
                D_80025CF0.unk6F88 = 0.0f;
                D_80025CF0.unk6F8C = 60.0f;
                D_resu_D0006C = 0;
                D_resu_D00070 = 0;
                D_resu_D00074 = 0;
                D_resu_D00078 = 0;
                D_80025CF0.unk6E9C = 4;
                func_resu_01390();
            } else if (D_80025CF0.unk6F74 == 1) {
                D_80025CF0.unk6F8C = 0.0f;
            }
            break;
        case 5:
            if (D_80025CF0.unk9C == 0) {
                D_80025CAC->unk44(D_resu_B00050);
                func_resu_0620C();
                func_resu_06184();
            }
            func_resu_05ED8();
            if (D_80025CF0.unk6F74 == 2 || D_80025CF0.unk6F74 == 1) {
                for (i = 0; i < D_resu_B000D4; i++) {
                    D_80025CF0.unk6ED0[D_resu_B00008[i]] = D_resu_D002B8[i];
                }
                func_resu_05E18();
            }
            D_80025CF0.unk6F8C = 60.0f;
            break;
        case 6:
            if (D_80025CF0.unk6F74 == 2) {
                D_resu_B00004 = 0;
                D_80025CF0.unk6F8C = 60.0f;
            } else if (D_80025CF0.unk6F74 == 1) {
            } else if (D_80025CF0.unk6F74 == 3) {
            }
            break;
        case 8:
            if (D_80025CF0.unk6F74 != 2) {
                D_resu_B0010C->open(2);
            } else if (D_80025CF0.unk6F74 == 2) {
                if (D_80025CF0.unk6F96 != 0 && D_80025CF0.unk6F94 != 0 &&
                    D_80025CF0.unk6EAE < D_80025CF0.unk184 - 1) {
                    D_resu_B0010C->open(6);
                    D_80025CF0.unk6E9C = 12;
                } else if (D_80025CF0.unk6F68 == 0) {
                    if (D_80025CF0.unk6EAE == D_80025CF0.unk184 - 1 && D_80025CF0.unk6F90 < 3) {
                        if (D_80025CF0.unk6F90 == 0) {
                            switch (D_80025CF0.unk180) {
                                case 0:
                                    func_resu_064C4(3, 6, 2, D_8002CD98.unk264);
                                    break;
                                case 1:
                                    func_resu_064C4(4, 9, 3, D_8002CD98.unk264);
                                    break;
                                case 2:
                                    func_resu_064C4(5, 10, 4, D_8002CD98.unk264);
                                    break;
                                case 3:
                                    func_resu_064C4(6, 11, 4, D_8002CD98.unk264);
                                    break;
                            }
                            D_resu_D00068 = 1;
                        } else {
                            switch (D_80025CF0.unk180) {
                                case 0:
                                    if (D_8002CD98.unk258 < 3) {
                                        D_8002CD98.unk258 = 3;
                                    }
                                    break;
                                case 1:
                                    if (D_8002CD98.unk258 < 4) {
                                        D_8002CD98.unk258 = 4;
                                    }
                                    break;
                                case 2:
                                    if (D_8002CD98.unk258 < 5) {
                                        D_8002CD98.unk258 = 5;
                                    }
                                    break;
                                case 3:
                                    if (D_8002CD98.unk258 < 6) {
                                        D_8002CD98.unk258 = 6;
                                    }
                                    break;
                            }
                        }
                        D_80025CF0.unk6F96 = 0;
                        D_80025CF0.unk6E9C = 10;
                        D_80025CF0.unk6F8C = 420.0f;
                    } else if (D_80025CF0.unk6EAE < D_80025CF0.unk184 - 1 && D_80025CF0.unk6F90 < 3) {
                        D_80025CF0.unk6F70 = D_80025CF0.unk6EC0[D_80025CF0.unk6F60] +
                                             D_80025CF0.unk6ED0[D_80025CF0.unk6F60];
                        D_resu_B0010C->open(5);
                    } else if (D_80025CF0.unk6F64 > 0 && D_80025CF0.unk6F90 >= 3) {
                        D_resu_B0010C->open(4);
                    } else {
                        D_80025CF0.unk6E9C = 9;
                        D_80025CF0.unk6F8C = 120.0f;
                    }
                } else if (D_80025CF0.unk6F68 != 0) {
                    D_80025CF0.unk6F68 = 0;
                    if (D_80025CF0.unk6F64 > 0) {
                        D_resu_B0010C->open(4);
                    } else {
                        D_80025CF0.unk6E9C = 9;
                        D_80025CF0.unk6F8C = 120.0f;
                    }
                }
            }
            break;
        case 9:
            if (D_80025CF0.unk6F64 > 0 && D_80025CF0.unk6F74 == 2) {
                D_80025CF0.unk6E9C = 8;
                D_resu_B0010C->open(4);
            } else {
                D_80025CF0.unk6F8C = 120.0f;
            }
            break;
        case 12:
            D_resu_B0010C->open(6);
            break;
        case 10:
            D_80025CF0.unk6F8C = 420.0f;
            break;
        case 0:
            break;
    }
}

void func_resu_00AC8(void) {
    s32 next = 0;

    D_80025CF0.unk6F88 += D_80025CF0.unk80;
    switch (D_80025CF0.unk6E9C) {
        case 1:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            if (D_80025CF0.unk6EA0[0] >= 5 && D_80025CF0.unk6EA0[1] >= 5) {
                if (D_80025CF0.unk6F74 == 2) {
                    next = 4;
                } else if (D_80025CF0.unk6F74 != 5) {
                    next = 5;
                } else {
                    next = 8;
                }
            } else if (D_80025CF0.unk6F74 == 2) {
                if (D_80025CF0.unk6F68 == 0) {
                    D_80025CF0.unk6F96 = 1;
                    next = 3;
                } else {
                    next = 8;
                }
            } else {
                D_80025CF0.unk6F96 = 1;
                next = 2;
            }
            break;
        case 2:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            if (D_80025CF0.unk6F74 == 3 && D_80025CF0.unk6EA0[1] < 5 && D_resu_D0007C < 2) {
                next = 2;
            } else {
                next = 3;
            }
            break;
        case 3:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            D_80025C78->unkE4(0x99);
            D_80025C78->unkE4(0xE9);
            D_80025C78->unkE4(0xE6);
            D_80025C78->unkE4(0xE7);
            D_80025C78->unkE4(0xE8);
            if (D_80025CF0.unk6F74 == 2) {
                next = 4;
            } else if (D_80025CF0.unk6F74 == 1 || D_80025CF0.unk6F74 == 3) {
                next = 5;
            } else if (D_80025CF0.unk6F74 == 5) {
                next = 8;
            }
            break;
        case 4:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            next = 5;
            break;
        case 5:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            if (D_80025CF0.unk6F74 == 1 || D_80025CF0.unk6F74 == 3) {
                if (D_80025CF0.unk6F96 != 0 && D_80025CF0.unk6F94 != 0) {
                    next = 12;
                } else {
                    next = 8;
                }
            } else if (D_80025CF0.unk6F74 == 2) {
                next = 6;
            }
            break;
        case 6:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            if (D_80025C90->unk1C(0, 0x800) != 0 && D_resu_B00004 != 0) {
                D_resu_B00004--;
            }
            if (D_80025C90->unk1C(0, 0x400) != 0 && D_resu_B00004 < 0) {
                D_resu_B00004++;
            }
            next = 8;
            break;
        case 8:
            D_resu_B0010C->update();
            if (D_80025CF0.unk8 != -1) {
                func_resu_002BC(0);
                if (D_80025CF0.unk9C != 0) {
                    D_80025CF0.unk9C = 2;
                }
            }
            break;
        case 10:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            if (D_80025CF0.unk6F94 != 0) {
                next = 12;
            } else {
                next = 11;
            }
            break;
        case 9:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            next = 11;
            break;
        case 12:
            D_resu_B0010C->update();
            if (D_80025CF0.unk8 != -1) {
                func_resu_002BC(0);
                if (D_80025CF0.unk9C != 0) {
                    D_80025CF0.unk9C = 2;
                }
            }
            break;
        case 11:
            D_80025C78->unkDC();
            D_80025C78->unkE0(0xE);
            D_80025C78->unkE0(0xDB);
            D_80025C78->unkE0(0xC);
            D_80025C78->unkE0(0xAB);
            if (D_resu_D00068 != 0) {
                D_80025CF0.unk8 = 7;
                D_80025CF0.unk10 = D_80025C84->unk0C(D_80025CF0.unk44);
                D_80025CF0.unk44 = 0x21;
            } else {
                D_80025CF0.unk8 = 0xE;
            }
            D_80025CF0.unk6E9C = 0;
            if (D_80025CF0.unk9C != 0) {
                D_80025CF0.unk9C = 2;
            }
            func_resu_002BC(0);
            break;
        case 0:
            break;
    }
    if (D_80025CF0.unk6E9C != 0 && D_80025CF0.unk6E9C != 8 && D_80025CF0.unk6E9C != 12) {
        if (((D_80025C90->unk1C(0, 0x8000) != 0 || D_80025C90->unk1C(0, 0x1000) != 0) &&
             D_80025CF0.unk6E9C != 2 && D_80025CF0.unk6E9C != 4) ||
            D_80025CF0.unk6F8C < D_80025CF0.unk6F88) {
            if (next != 0) {
                func_resu_002BC(next);
            }
        }
    }
}

void func_resu_01390(void) {
    if (D_80025CF0.unk9C == 0) {
        D_80025CF0.unk9C = 1;
        D_80025CF0.unk8 = 5;
    }
}

void func_resu_013BC(void) {
    s32 x;
    s32 y;

    switch (D_80025CF0.unk6E9C) {
        case 3:
            func_resu_02B9C();
            break;
        case 2:
            func_resu_01B00();
            break;
        case 4:
            func_resu_03284();
            break;
        case 5:
            if (D_80025CF0.unk6F74 != 2) {
                func_resu_04474();
            } else {
                func_resu_04D20();
            }
            break;
        case 6:
            func_resu_05608();
            break;
        case 7:
            func_resu_05DE8();
            break;
        case 8:
            D_resu_B0010C->draw();
            break;
        case 9:
            D_80025C00->set(0);
            x = 160 - D_80025C00->width(D_resu_D001E8[D_80025CF0.unk174]) / 2;
            D_resu_B00108->text(x, 140 - D_80025C00->height() / 2, 0, 0xFF, 0x7F, 0x1E, 0xFF,
                                D_resu_D001E8[D_80025CF0.unk174], 1);
            if (D_80025CF0.unk174 != 0) {
                D_80025C00->set(11);
            } else {
                D_80025C00->set(1);
            }
            y = 120 - D_80025C00->height() / 2;
            x = 160 - D_80025C00->width(D_resu_D001F4[D_80025CF0.unk174]) / 2;
            D_resu_B00108->text(x, y, D_80025CF0.unk174 != 0 ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_resu_D001F4[D_80025CF0.unk174], 1);
            y = y - D_80025C00->height() - 4;
            x = 160 - D_80025C00->width(D_resu_D00200[D_80025CF0.unk174]) / 2;
            D_resu_B00108->text(x, y, D_80025CF0.unk174 != 0 ? 11 : 1, 0x1E, 0xE3, 0xFF, 0xFF,
                                D_resu_D00200[D_80025CF0.unk174], 1);
            D_80025C00->genDlist();
            if (D_resu_D002F4 != 0) {
                D_80025C78->play(&D_resu_B00110, 0xA8, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
                D_resu_D002F4 = 0;
            }
            break;
        case 10:
            if (D_80025CF0.unk6F90 == 0) {
                D_80025C00->set(0);
                D_resu_B00108->text(160 - D_80025C00->width(D_resu_D0014C[D_80025CF0.unk174]) / 2, 120 - D_80025C00->height() / 2, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                                    D_resu_D0014C[D_80025CF0.unk174], 1);
                func_resu_06738();
            } else {
                if (D_80025CF0.unk174 != 0) D_80025C00->set(11); else D_80025C00->set(1);
                D_resu_B00108->text(160 - D_80025C00->width(D_resu_D00158[D_80025CF0.unk174]) / 2, D_80025C00->height() + 120, D_80025CF0.unk174 != 0 ? 11 : 1,
                                    0x1E, 0xE3, 0xFF, 0xFF, D_resu_D00158[D_80025CF0.unk174], 1);
                D_resu_B00108->text(160 - D_80025C00->width(D_resu_D00164[D_80025CF0.unk174]) / 2, 120 - D_80025C00->height(), D_80025CF0.unk174 != 0 ? 11 : 1,
                                    0x1E, 0xE3, 0xFF, 0xFF, D_resu_D00164[D_80025CF0.unk174], 1);
                D_resu_B0010C->unk14();
            }
            D_80025C00->genDlist();
            break;
        case 12:
            D_resu_B0010C->draw();
            break;
        case 0:
            break;
    }
}

void func_resu_01AF8(void) {
}

void func_resu_01B00(void) {
    static f32 D_resu_D00314 = 0.0f;
    static f32 D_resu_D00318 = 0.0f;
    static f32 D_resu_D0031C = 0.0f;
    static f32 D_resu_D00320 = 0.0f;
    s32 u0;
    s32 u1;
    s32 row;
    s32 col;
    s32 x;
    s32 track;
    char buf[32];
    s32 y;
    char line[64];
    f32 t;
    s32 k;

    D_80025C78->unk28(D_resu_D0007C + 1);
    D_80025C78->unk24(1 - D_resu_D0007C);
    D_80025C78->unk20(D_resu_D0007C);
    track = D_80025C84->unk0C(D_80025CF0.unk44);
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(1);
    for (row = 0, k = 0, u1 = 168; row < 5; row++, k += 8) {
        col = k;
        for (x = 54; x < 294; x += 30) {
            D_80025C18->sprintf(buf, "%c", D_resu_D002C8[col]);
            if (col == D_resu_B000D8) {
                D_resu_B00108->text(x - D_80025C00->width(buf) / 2, u1, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
            } else {
                D_resu_B00108->text(x - D_80025C00->width(buf) / 2, u1, 1, 0xFF, 0xFF, 0xFF, 0xFF, buf, 1);
            }
            col++;
        }
        D_80025C00->genDlist();
        u1 -= 22;
    }
    y = u1;
    u1 = 0; // dead store: keeps the copy above
    for (row = 40; row < 43; row++) {
        u0 = (row - 40) * 64 + 96;
        switch (row) {
            case 40:
                D_80025C18->sprintf(buf, "%s", D_resu_D0011C[D_80025CF0.unk174][0]);
                break;
            case 41:
                if (D_80025CF0.unk174 != 0) {
                    u0 += 4;
                }
                D_80025C18->sprintf(buf, "%s", D_resu_D0011C[D_80025CF0.unk174][1]);
                break;
            case 42:
                D_80025C18->sprintf(buf, "%s", D_resu_D0011C[D_80025CF0.unk174][2]);
                break;
        }
        if (row == D_resu_B000D8) {
            D_resu_B00108->text(u0 - D_80025C00->width(buf) / 2, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
        } else {
            D_resu_B00108->text(u0 - D_80025C00->width(buf) / 2, y, 1, 0xFF, 0xFF, 0xFF, 0xFF, buf, 1);
        }
    }
    if (D_80025CF0.unk6F74 != 3) {
        D_80025C00->set(0);
        u0 = 160 - D_80025C00->width(D_resu_D001DC[D_80025CF0.unk174]) / 2;
        y = D_resu_D00060 - D_80025C00->height() / 2;
        D_resu_B00108->text(u0, y + 16, 0, 0x1E, 0xE3, 0xFF, 0xFF, D_resu_D001DC[D_80025CF0.unk174], 1);
    } else {
        D_80025C00->set(1);
        D_80025C18->sprintf(line, "%s  %s", D_resu_D0020C[D_80025CF0.unk174][D_resu_D0007C],
                            D_resu_D001DC[D_80025CF0.unk174]);
        u0 = 160 - D_80025C00->width(line) / 2;
        y = D_resu_D00060 - D_80025C00->height() / 2;
        D_resu_B00108->text(u0, y + 16, 1, 0x1E, 0xE3, 0xFF, 0xFF, line, 1);
    }
    D_80025C00->set(0);
    u0 = 160 - D_80025C00->width(D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]]) / 2;
    y = D_resu_D00064 - D_80025C00->height() / 2;
    D_resu_B00108->text(u0, y + 16, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]], 1);
    if (D_80025C90->unk1C(D_resu_D0007C, 0x1000) != 0) {
        D_80025CF0.unk6F8C = 0.0f;
        return;
    }
    D_80025CF0.unk6F8C = 10.0f;
    D_80025CF0.unk6F88 = 0.0;
    if (D_80025C90->unk1C(D_resu_D0007C, 0x8000) != 0 || D_80025C90->unk1C(D_resu_D0007C, 0x2000) != 0) {
        if (D_resu_B000D8 == 42) {
            D_80025CF0.unk6F8C = 0.0f;
            if (D_80025CF0.unk6F74 == 3 && D_resu_D0007C <= 0 && D_80025CF0.unk6EA0[1] < 5) {
                D_resu_D0007C = 1;
            } else {
                D_resu_D0007C = 10;
            }
            return;
        }
        if (D_resu_B000D8 == 41) {
            if (D_resu_B000DC < 8) {
                D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC++] = ' ';
                D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC] = 0;
            }
        } else if (D_resu_B000D8 == 40) {
            D_resu_B000DC--;
            if (D_resu_B000DC < 0) {
                D_resu_B000DC = 0;
            }
            D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC] = 0;
        } else if (D_resu_B000DC < 8) {
            D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC++] =
                D_resu_D002C8[D_resu_B000D8];
            D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC] = 0;
        }
        if (D_resu_B000DC == 8) {
            D_resu_B000D8 = 42;
        }
    }
    if (D_80025C90->unk1C(D_resu_D0007C, 0x4000) != 0) {
        D_resu_B000DC--;
        if (D_resu_B000DC < 0) {
            D_resu_B000DC = 0;
        }
        D_8002CD98.tracks[track].names[D_80025CF0.unk6EA0[D_resu_D0007C]][D_resu_B000DC] = 0;
    }
    if (D_80025C90->unk2C(D_resu_D0007C, 0) < -0.9f || D_80025C90->unk28(D_resu_D0007C, 2) != 0 ||
        D_80025C90->unk28(D_resu_D0007C, 0x200) != 0) {
        if (D_resu_D00314 == 0.0f || D_resu_D00314 > 0.2f) {
            if (D_resu_B000D8 == 40) {
                D_resu_B000D8 = 42;
            } else if (!(D_resu_B000D8 % 8)) {
                D_resu_B000D8 += 7;
            } else {
                D_resu_B000D8--;
            }
            if (D_resu_B000D8 < 0) {
                D_resu_B000D8 += 8;
            }
        }
        if (D_resu_D00314 > 0.2f) {
            D_resu_D00314 = 0.0f;
        }
        D_resu_D00314 += D_80025CF0.unk80;
    } else {
        D_resu_D00314 = 0.0f;
    }
    if (D_80025C90->unk2C(D_resu_D0007C, 0) > 0.9f || D_80025C90->unk28(D_resu_D0007C, 1) != 0 ||
        D_80025C90->unk28(D_resu_D0007C, 0x100) != 0) {
        if (D_resu_D00318 == 0.0f || D_resu_D00318 > 0.2f) {
            if (D_resu_B000D8 == 42) {
                D_resu_B000D8 = 40;
            } else if (D_resu_B000D8 % 8 == 7) {
                D_resu_B000D8 -= 7;
            } else {
                D_resu_B000D8++;
            }
            if (D_resu_B000D8 >= 43) {
                D_resu_B000D8 = 40;
            }
        }
        if (D_resu_D00318 > 0.2f) {
            D_resu_D00318 = 0.0f;
        }
        D_resu_D00318 += D_80025CF0.unk80;
    } else {
        D_resu_D00318 = 0.0f;
    }
    if (D_80025C90->unk2C(D_resu_D0007C, 1) > 0.9f || D_80025C90->unk28(D_resu_D0007C, 8) != 0 ||
        D_80025C90->unk28(D_resu_D0007C, 0x800) != 0) {
        if (D_resu_D0031C == 0.0f || D_resu_D0031C > 0.2f) {
            if (D_resu_B000D8 == 0 || D_resu_B000D8 == 1 || D_resu_B000D8 == 2) {
                D_resu_B000D8 = 40;
            } else if (D_resu_B000D8 == 3 || D_resu_B000D8 == 4) {
                D_resu_B000D8 = 41;
            } else if (D_resu_B000D8 == 5 || D_resu_B000D8 == 6 || D_resu_B000D8 == 7) {
                D_resu_B000D8 = 42;
            } else if (D_resu_B000D8 == 40) {
                D_resu_B000D8 = 33;
            } else if (D_resu_B000D8 == 41) {
                D_resu_B000D8 = 35;
            } else if (D_resu_B000D8 == 42) {
                D_resu_B000D8 = 38;
            } else {
                D_resu_B000D8 -= 8;
            }
            if (D_resu_B000D8 < 0) {
                D_resu_B000D8 = 42;
            }
        }
        if (D_resu_D0031C > 0.2f) {
            D_resu_D0031C = 0.0f;
        }
        D_resu_D0031C += D_80025CF0.unk80;
    } else {
        D_resu_D0031C = 0.0f;
    }
    if (D_80025C90->unk2C(D_resu_D0007C, 1) < -0.9f || D_80025C90->unk28(D_resu_D0007C, 4) != 0 ||
        D_80025C90->unk28(D_resu_D0007C, 0x400) != 0) {
        if (D_resu_D00320 == 0.0f || D_resu_D00320 > 0.2f) {
            if (D_resu_B000D8 == 32 || D_resu_B000D8 == 33 || D_resu_B000D8 == 34) {
                D_resu_B000D8 = 40;
            } else if (D_resu_B000D8 == 35 || D_resu_B000D8 == 36) {
                D_resu_B000D8 = 41;
            } else if (D_resu_B000D8 == 37 || D_resu_B000D8 == 38 || D_resu_B000D8 == 39) {
                D_resu_B000D8 = 42;
            } else if (D_resu_B000D8 == 40) {
                D_resu_B000D8 = 1;
            } else if (D_resu_B000D8 == 41) {
                D_resu_B000D8 = 3;
            } else if (D_resu_B000D8 == 42) {
                D_resu_B000D8 = 6;
            } else {
                D_resu_B000D8 += 8;
            }
            if (D_resu_B000D8 >= 43) {
                D_resu_B000D8 = 0;
            }
        }
        if (D_resu_D00320 > 0.2f) {
            D_resu_D00320 = 0.0f;
        }
        D_resu_D00320 += D_80025CF0.unk80;
    } else {
        D_resu_D00320 = 0.0f;
    }
}

void func_resu_02B9C(void) {
    static f32 D_resu_D00324 = 0.25f;
    char time[64];
    char line[64];
    s32 u0;
    s32 x0;
    s32 u1;
    s32 x1;
    s32 track;
    s32 i;
    s32 y;
    s32 secs;
    f32 t;
    char fmt[20] = "%2.2d:%02.2d.%02.2d";

    if (D_80025CF0.unk174 == 2) {
        fmt[5] = '\'';
        fmt[12] = '"';
    }
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(0);
    track = D_80025C84->unk0C(D_80025CF0.unk44);
    x0 = 160 - D_80025C00->width(D_resu_D00104[D_80025CF0.unk174]) / 2;
    x1 = D_80025C00->width(D_resu_D00104[D_80025CF0.unk174]) / 2 + 176;
    y = D_resu_D00060 - D_80025C00->height() / 2;
    D_resu_B00108->text(x0, y + 16, 0, 0x1E, 0xE3, 0xFF, 0xFF, D_resu_D00104[D_80025CF0.unk174], 1);
    D_80025C00->set(1);
    x0 -= 16;
    y = D_80025C00->height() * 2.5 + 120.0;
    for (i = 0; i < 5; i++) {
        t = D_8002CD98.tracks[track].times[i];
        if (D_80025CF0.unk174 != 2) {
            D_80025C18->sprintf(line, "%1d. %s", i + 1, D_8002CD98.tracks[track].names[i]);
        } else {
            D_80025C18->sprintf(line, "%1d %s", i + 1, D_8002CD98.tracks[track].names[i]);
        }
        secs = t;
        D_80025C18->sprintf(time, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
        if ((i == D_80025CF0.unk6EA0[0] || (i == D_80025CF0.unk6EA0[1] && D_80025CF0.unk6F74 == 3)) &&
            D_resu_D00324 > 0.0f) {
            D_resu_B00108->text(x0, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, line, 1);
            D_resu_B00108->text(x1 - D_80025C00->width(time), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, time, 1);
        } else {
            D_resu_B00108->text(x0, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, line, 1);
            D_resu_B00108->text(x1 - D_80025C00->width(time), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, time, 1);
        }
        y = y - D_80025C00->height() * 1.5;
    }
    D_resu_D00324 -= D_80025CF0.unk80;
    if (D_resu_D00324 < -0.25) {
        D_resu_D00324 = 0.25f;
    }
    D_80025C00->genDlist();
    D_80025C00->set(1);
    x0 = 160 - D_80025C00->width(D_resu_D00224[D_80025CF0.unk174]) / 2;
    y = D_resu_D00064 - D_80025C00->height() / 2;
    D_resu_B00108->text(x0, y + 16, 1, 0x1E, 0xE3, 0xFF, 0xFF, D_resu_D00224[D_80025CF0.unk174], 1);
}

// Three spellings decided this function: the race time converts the
// hundredths into the integer `w` from a second read of the time (not through a float local),
// the flashing record timer is updated on the static itself, and the last line's height is the
// once-assigned `ty`, which is forward-substituted into the call but keeps its earlier line.
void func_resu_03284(void) {
    static f32 D_resu_D00328 = 0.0f;
    static f32 D_resu_D0032C = 1.0f;
    static f32 D_resu_D00330 = 0.1f;
    static f32 D_resu_D00334 = 0.5f;
    static s32 D_resu_D00338 = 0;
    char buf[80];
    char time[40];
    char timeFmt[20] = "%2.2d:%02.2d.%02.2d";
    char recFmt[20] = "%2.2d:%02.2d.%02.2d";
    s32 secs;
    s32 ty;
    s32 count;
    s32 i;
    s32 w;
    s32 y;
    s32 x;
    s32 lineH;
    s32 titleH;
    char msg[40];

    if (D_80025CF0.unk174 == 2) {
        recFmt[5] = '\''; timeFmt[5] = '\'';
        recFmt[12] = '"'; timeFmt[12] = '"';
    }
    if (D_80025CF0.unk6F6C == 0) {
        D_resu_D00078 = 1;
    }
    if (D_resu_D00070 == 0) {
        D_resu_D00070 = D_80025CF0.unk6F64 + 1;
    }
    if (D_resu_D00074 == 0) {
        if (D_8002CFFC < 8) {
            D_resu_D00074 = D_8002CFFC + 1;
        } else {
            D_resu_D00074 = D_8002CFFC;
        }
    }
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    D_resu_D0032C -= D_80025CF0.unk80;
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(0);
    titleH = D_80025C00->height() * 1.3;
    y = D_resu_D00060 - D_80025C00->height() / 2 + 16;
    D_resu_B00108->text(160 - D_80025C00->width(D_resu_D000C8[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        D_resu_D000C8[D_80025CF0.unk174], 1);
    D_80025C00->set(1);
    lineH = D_80025C00->height() * 1.5;
    y = D_resu_D00060 - titleH;
    D_resu_B00108->text(40, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, D_80025CF0.unkF0, 1);
    D_resu_B00108->text(280 - D_80025C00->width(D_resu_D00030[D_80025CF0.unk174][D_80025CF0.unk180]), y, 1, 0xD2,
                        0xD2, 0xD2, 0xFF, D_resu_D00030[D_80025CF0.unk174][D_80025CF0.unk180], 1);
    y -= titleH;
    secs = D_80025CF0.unk6F00[D_80025CF0.unk6F60];
    w = (D_80025CF0.unk6F00[D_80025CF0.unk6F60] - secs) * 100.0f;
    D_80025C18->sprintf(time, timeFmt, secs / 60, secs % 60, w);
    D_resu_B00108->text(60, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, D_resu_D000D4[D_80025CF0.unk174], 1);
    D_resu_B00108->text(260 - D_80025C00->width(time), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, time, 1);
    if (D_80025CF0.unk6F00[D_80025CF0.unk6F60] == D_8002CD98.tracks[D_80025C84->unk0C(D_80025CF0.unk44)].times[0]) {
        D_resu_D00328 -= D_80025CF0.unk80;
        if (D_resu_D00328 < -0.25) {
            D_resu_D00328 = 0.25f;
        }
        if (D_resu_D00328 > 0.0f) {
            D_resu_B00108->text(60, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, D_resu_D000D4[D_80025CF0.unk174], 1);
            D_resu_B00108->text(260 - D_80025C00->width(time), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, time, 1);
        }
    }
    y -= lineH;
    secs = D_8002CD98.tracks[D_80025C84->unk0C(D_80025CF0.unk44)].times[0];
    w = (D_8002CD98.tracks[D_80025C84->unk0C(D_80025CF0.unk44)].times[0] - secs) * 100.0f;
    D_80025C18->sprintf(time, recFmt, secs / 60, secs % 60, w);
    D_resu_B00108->text(60, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, D_resu_D000E0[D_80025CF0.unk174], 1);
    D_resu_B00108->text(260 - D_80025C00->width(time), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, time, 1);
    y -= lineH;
    D_resu_D00330 -= D_80025CF0.unk80;
    if ((D_80025C90->unk1C(0, 0x8000) != 0 || D_80025C90->unk1C(0, 0x1000) != 0) && D_80025CF0.unk6F88 > 0.5f) {
        if (D_resu_D00078 == 0) {
            D_resu_D0006C = D_80025CF0.unk6F6C;
            if (D_resu_D0006C >= D_resu_D00248[D_80025CF0.unk180]) {
                func_resu_066E8();
                D_80025CF0.unk6F64 = D_resu_D00070;
            }
            if (D_resu_D0006C >= 100 && D_8002D003[D_80025CF0.unk6EAE] == 0) {
                func_resu_06710();
                D_8002D003[D_80025CF0.unk6EAE] = 1;
                D_8002CFFC = D_resu_D00074;
                D_80025CF0.unk6F96 = 1;
                D_resu_D00338 = 1;
            }
            D_resu_D00078 = 1;
        } else {
            D_80025CF0.unk6F8C = 0.0f;
        }
    }
    if (D_resu_D0006C < D_80025CF0.unk6F6C && D_resu_D00330 < 0.0f) {
        D_resu_D00330 = 0.05f;
        D_resu_D0006C++;
        if (D_resu_D0006C >= D_resu_D00248[D_80025CF0.unk180]) {
            func_resu_066E8();
            D_80025CF0.unk6F64 = D_resu_D00070;
            D_resu_D00330 = 0.025f;
        }
        if (D_resu_D0006C >= 100 && D_8002D003[D_80025CF0.unk6EAE] == 0) {
            func_resu_06710();
            D_8002D003[D_80025CF0.unk6EAE] = 1;
            D_8002CFFC = D_resu_D00074;
            D_80025CF0.unk6F96 = 1;
            D_resu_D00338 = 1;
        }
        if (D_resu_D00304 != 0) {
            D_resu_D00304 = 0;
            D_80025C78->stop(&D_resu_B00128);
            D_80025C78->init(&D_resu_B00128);
            D_80025C78->unk60(&D_resu_B00128, 0xF8, 0x7FFF, D_80025C78->unk48() * 0.8f);
        }
    } else if (D_resu_D0006C >= D_80025CF0.unk6F6C && D_resu_D0006C > 0) {
        D_80025C78->unkE4(0xC);
        if (D_resu_D00300 != 0) {
            D_80025C78->stop(&D_resu_B00128);
            D_resu_D00300 = 0;
            D_80025C78->play(&D_resu_B00130, 0xF7, 0x7FFF, 0.8f, D_80025C78->unk48());
        }
        D_resu_D00078 = 1;
    }
    D_80025C18->sprintf(buf, "%d", D_resu_D0006C);
    D_resu_B00108->text(60, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, D_resu_D000EC[D_80025CF0.unk174], 1);
    if (D_resu_D0006C < D_resu_D00248[D_80025CF0.unk180]) {
        D_resu_B00108->text(260 - D_80025C00->width(buf), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
    } else {
        D_resu_B00108->text(260 - D_80025C00->width(buf), y, 1, 0xFF, 0x7F, 0x1E, 0xFF, buf, 1);
    }
    y -= lineH;
    D_80025C18->sprintf(buf, "%d", D_80025CF0.unk6F64);
    D_resu_B00108->text(60, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, D_resu_D000F8[D_80025CF0.unk174], 1);
    D_resu_B00108->text(260 - D_80025C00->width(buf), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
    if (D_resu_D0006C == 100 && D_resu_D00338 != 0) {
        y -= lineH;
        D_resu_B00108->text(160 - D_80025C00->width(D_resu_D00170[D_80025CF0.unk174]) / 2, y, 1, 0xFF, 0x7F, 0x1E,
                            0xFF, D_resu_D00170[D_80025CF0.unk174], 1);
    }
    if (D_80025CF0.unk188 != 0) {
        count = 0;
        if (D_resu_D0006C == D_80025CF0.unk6F6C) {
            for (i = 0; i < 18; i++) {
                if (D_8002CD98.unk271[i] != 0) {
                    count++;
                }
            }
            if (count == D_80025CF0.unk188) {
                func_resu_067CC();
                D_80025C18->sprintf(msg, "%s", D_resu_D00230[D_80025CF0.unk174]);
            } else {
                func_resu_067F4();
                D_80025C18->sprintf(msg, "%s", D_resu_D0023C[D_80025CF0.unk174]);
            }
            if (D_resu_D00334 > 0.0f) {
                D_80025C00->set(1);
                w = D_80025C00->width(msg);
                y -= lineH;
                D_resu_B00108->text(160 - w / 2, y, 1, 0xFF, 0x7F, 0x1E, 0xFF, msg, 1);
            }
            D_resu_D00334 -= D_80025CF0.unk80;
            if (D_resu_D00334 < -0.5f) {
                D_resu_D00334 = 0.5f;
            }
        }
    }
    D_80025C00->set(0);
    D_80025C18->sprintf(buf, "%s %s", D_resu_D0017C[D_80025CF0.unk174][D_80025CF0.unk6F90],
                        D_resu_D00098[D_80025CF0.unk174]);
    x = 160 - D_80025C00->width(buf) / 2;
    ty = D_resu_D00064 - D_80025C00->height() / 2 + 16;
    D_resu_B00108->text(x, ty, 0, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
}

void func_resu_04474(void) {
    char buf[256];
    s32 y;
    s32 n;
    s32 p;
    f32 t;
    s32 secs;
    s32 i;
    s32 u0;
    s32 u1;
    s32 u2;
    s32 u3;
    char *title[3] = { "Race Results", "Rennergebnisse", "Classement course" };
    char fmt[20] = "%2.2d:%02.2d.%02.2d";

    if (D_80025CF0.unk174 == 2) {
        fmt[5] = '\'';
        fmt[12] = '"';
    }
    n = 0;
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(0);
    D_80025C00->height();
    D_80025C00->set(1);
    y = 120.0 + D_80025C00->height() * 1.1 * 4.0 - D_80025C00->height();
    for (i = 0; i < D_resu_B000D4; i++) {
        p = D_resu_B00008[i];
        if (p == D_80025CF0.unk6F60 || D_80025CF0.unk6F20[p] != NULL) {
            n++;
            t = D_80025CF0.unk6F00[p];
            if (p == D_80025CF0.unk6F60 && D_80025CF0.unk6F74 != 3) {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d. %s", n, D_80025CF0.unk150);
                } else {
                    D_80025C18->sprintf(buf, "%1d %s", n, D_80025CF0.unk150);
                }
                D_resu_B00108->text(40, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
                secs = t;
                D_80025C18->sprintf(buf, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
                D_resu_B00108->text(280 - D_80025C00->width(buf), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
            } else {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d. %s", n, D_80025CF0.unk6F20[p]);
                } else {
                    D_80025C18->sprintf(buf, "%1d %s", n, D_80025CF0.unk6F20[p]);
                }
                D_resu_B00108->text(40, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                if (D_80025CF0.unk6F74 != 3) {
                    secs = t;
                    D_80025C18->sprintf(buf, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
                    D_resu_B00108->text(280 - D_80025C00->width(buf), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                } else if (D_80025CF0.unk6EA8[p] == 0) {
                    secs = t;
                    D_80025C18->sprintf(buf, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
                    D_resu_B00108->text(280 - D_80025C00->width(buf), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                } else {
                    D_80025C18->sprintf(buf, "%s", D_resu_D00140[D_80025CF0.unk174]);
                    D_resu_B00108->text(280 - D_80025C00->width(buf), y, 1, 0xFF, 0x7F, 0x1E, 0xFF, buf, 1);
                }
            }
        }
        y = y - D_80025C00->height() * 1.1;
        D_80025C00->genDlist();
    }
    D_80025C00->set(0);
    y = D_resu_D00060 - D_80025C00->height() / 2 + 16;
    D_resu_B00108->text(160 - D_80025C00->width(title[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        title[D_80025CF0.unk174], 1);
    D_80025C18->sprintf(buf, "%s", D_80025CF0.unkF0);
    y = D_resu_D00064 - D_80025C00->height() / 2 + 16;
    D_resu_B00108->text(160 - D_80025C00->width(buf) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
}

void func_resu_04D20(void) {
    char buf[256];
    s32 y;
    s32 n;
    s32 p;
    f32 t;
    s32 secs;
    s32 i;
    s32 u0;
    s32 u1;
    s32 u2;
    s32 u3;
    char *title[3] = { "Race Results", "Rennergebnisse", "Classement course" };
    char fmt[20] = "%2.2d:%02.2d.%02.2d";

    if (D_80025CF0.unk174 == 2) {
        fmt[5] = '\'';
        fmt[12] = '"';
    }
    n = 0;
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    D_resu_D00064 = D_resu_D00060 - 36;
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(0);
    y = D_resu_D00060 - D_80025C00->height() / 2 + 16;
    D_resu_B00108->text(160 - D_80025C00->width(title[D_80025CF0.unk174]) / 2, y, 0, 0x1E, 0xE3, 0xFF, 0xFF,
                        title[D_80025CF0.unk174], 1);
    D_80025C00->set(1);
    y = D_resu_D00064 - D_80025C00->height() / 2 + 16;
    D_80025C18->sprintf(buf, "%s  %s", D_resu_D00098[D_80025CF0.unk174], D_resu_D000A4[0][D_80025CF0.unk174]);
    D_resu_B00108->text(36, y, 1, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
    D_80025C18->sprintf(buf, "%s", D_resu_D000D4[D_80025CF0.unk174]);
    D_resu_B00108->text(194 - D_80025C00->width(buf) / 2, y, 1, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
    D_80025C18->sprintf(buf, "%s", D_resu_D00110[D_80025CF0.unk174]);
    D_resu_B00108->text(280 - D_80025C00->width(buf), y, 1, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
    D_80025C00->set(1);
    y = D_resu_D00064 - 2.0 * D_80025C00->height();
    for (i = 0; i < D_resu_B000D4; i++) {
        p = D_resu_B00008[i];
        if (p == D_80025CF0.unk6F60 || D_80025CF0.unk6F20[p] != NULL) {
            n++;
            t = D_80025CF0.unk6F00[p];
            if (p == D_80025CF0.unk6F60 && D_80025CF0.unk6F74 != 3) {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d. %s", n, D_80025CF0.unk150);
                } else {
                    D_80025C18->sprintf(buf, "%1d %s", n, D_80025CF0.unk150);
                }
                D_resu_B00108->text(34, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
                secs = t;
                D_80025C18->sprintf(buf, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
                D_resu_B00108->text(160, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
                D_80025C18->sprintf(buf, "%2d", D_80025CF0.unk6ED0[p]);
                D_resu_B00108->text(270 - D_80025C00->width(buf), y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
            } else {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d. %s", n, D_80025CF0.unk6F20[p]);
                } else {
                    D_80025C18->sprintf(buf, "%1d %s", n, D_80025CF0.unk6F20[p]);
                }
                D_resu_B00108->text(34, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                secs = t;
                D_80025C18->sprintf(buf, fmt, secs / 60, secs % 60, (s32)(t * 100.0f) % 100);
                D_resu_B00108->text(160, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                D_80025C18->sprintf(buf, "%2d", D_80025CF0.unk6ED0[p]);
                D_resu_B00108->text(270 - D_80025C00->width(buf), y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
            }
        }
        y = y - D_80025C00->height() * 1.1;
        D_80025C00->genDlist();
    }
}

void func_resu_05608(void) {
    char buf[64];
    s32 y;
    s32 i;
    volatile s32 x;
    s32 p;
    s32 j;
    s32 place[8];

    for (i = 0; i < D_resu_B000D4; i++) {
        place[D_resu_B00008[i]] = i;
    }
    i = 0;
    D_resu_D00064 = D_resu_D00060 - 36;
    D_resu_B00108->box(0x20, 0xDA, 0x121, 0x16, 0, 0, 0, 0x64);
    func_resu_06338(0x20, D_resu_D00060, 0);
    func_resu_06338(0x20, D_resu_D00064, 1);
    D_80025C00->set(0);
    x = 160 - D_80025C00->width(D_resu_D0008C[D_80025CF0.unk174]) / 2;
    y = D_resu_D00060 - D_80025C00->height() / 2;
    D_resu_B00108->text(x, y + 16, 0, 0x1E, 0xE3, 0xFF, 0xFF, D_resu_D0008C[D_80025CF0.unk174], 1);
    y = D_resu_D00064 - D_80025C00->height() / 2 + 16;
    D_80025C18->sprintf(buf, "%s  %s", D_resu_D00098[D_80025CF0.unk174], D_resu_D000A4[0][D_80025CF0.unk174]);
    D_resu_B00108->text(34, y, 1, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
    D_80025C18->sprintf(buf, "%s", D_resu_D00080[D_80025CF0.unk174]);
    D_resu_B00108->text(240 - D_80025C00->width(buf) / 2, y, 1, 0x1E, 0xE3, 0xFF, 0xFF, buf, 1);
    x = 46;
    y = D_resu_D00064 - D_80025C00->height() * 2;
    for (j = 0; i < D_resu_B000D4; i++, j++) {
        p = D_resu_B00028[j];
        if (p != D_80025CF0.unk6F60) {
            if (i < 3) {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d.  %s", i + 1, D_80025CF0.unk6F20[p]);
                } else {
                    D_80025C18->sprintf(buf, "%1d  %s", i + 1, D_80025CF0.unk6F20[p]);
                }
                D_resu_B00108->text(x, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
                D_80025C18->sprintf(buf, "%2d", D_80025CF0.unk6EC0[p] + D_80025CF0.unk6ED0[p]);
                D_resu_B00108->text(240 - D_80025C00->width(buf) / 2, y, 1, 0xD2, 0xD2, 0xD2, 0xFF, buf, 1);
            } else {
                if (D_80025CF0.unk174 != 2) {
                    D_80025C18->sprintf(buf, "%1d.  %s", i + 1, D_80025CF0.unk6F20[p]);
                } else {
                    D_80025C18->sprintf(buf, "%1d  %s", i + 1, D_80025CF0.unk6F20[p]);
                }
                D_resu_B00108->text(x, y, 1, 0x78, 0x78, 0xBE, 0xE1, buf, 1);
                D_80025C18->sprintf(buf, "%2d", D_80025CF0.unk6EC0[p] + D_80025CF0.unk6ED0[p]);
                D_resu_B00108->text(240 - D_80025C00->width(buf) / 2, y, 1, 0x78, 0x78, 0xBE, 0xE1, buf, 1);
            }
        } else {
            if (D_80025CF0.unk174 != 2) {
                D_80025C18->sprintf(buf, "%1d.  %s", i + 1, D_80025CF0.unk6F20[p]);
            } else {
                D_80025C18->sprintf(buf, "%1d  %s", i + 1, D_80025CF0.unk6F20[p]);
            }
            D_resu_B00108->text(x, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
            D_80025C18->sprintf(buf, "%2d", D_80025CF0.unk6EC0[p] + D_80025CF0.unk6ED0[p]);
            D_resu_B00108->text(240 - D_80025C00->width(buf) / 2, y, 1, 0xFB, 0xCC, 0x1E, 0xFF, buf, 1);
        }
        y = y - D_80025C00->height() * 1.2;
        D_80025C00->genDlist();
    }
}

void func_resu_05DE8(void) {
    D_resu_B00108->unk3C(100);
}

void func_resu_05E18(void) {
    s32 i;
    s32 j;
    s32 n;
    s32 pts;

    for (i = 0; i < D_resu_B000D4; i++) {
        n = 0;
        pts = D_80025CF0.unk6EC0[i] + D_80025CF0.unk6ED0[i];
        for (j = 0; j < D_resu_B000D4; j++) {
            if (pts < D_80025CF0.unk6EC0[j] + D_80025CF0.unk6ED0[j]) {
                n++;
            } else if (pts == D_80025CF0.unk6EC0[j] + D_80025CF0.unk6ED0[j] && j < i) {
                n++;
            }
        }
        if (i == D_80025CF0.unk6F60) {
            D_80025CF0.unk6F90 = n;
        }
        D_resu_B00028[n] = i;
    }
}

void func_resu_05ED8(void) {
    s32 i;
    s32 j;
    s32 n;
    f32 t;

    for (i = 0; i < D_resu_B000D4; i++) {
        n = 0;
        t = D_80025CF0.unk6F00[i];
        for (j = 0; j < D_resu_B000D4; j++) {
            if (D_80025CF0.unk6F00[j] < t) {
                n++;
            } else if (t == D_80025CF0.unk6F00[j] && j < i) {
                n++;
            }
        }
        D_resu_B00008[n] = i;
        if (i == D_80025CF0.unk6F60) {
            D_80025CF0.unk6F90 = n;
        }
    }
}

s32 func_resu_05F94(f32 time) {
    s32 i;
    s32 j;
    s32 rank = 5;
    s32 track;

    track = D_80025C84->unk0C(D_80025CF0.unk44);
    for (i = 4; i >= 0; i--) {
        if (time < D_8002CD98.tracks[track].times[i]) {
            rank = i;
        }
    }
    for (i = 3; i >= rank; i--) {
        D_8002CD98.tracks[track].times[i + 1] = D_8002CD98.tracks[track].times[i];
        for (j = 0; j < 16; j++) {
            D_8002CD98.tracks[track].names[i + 1][j] = D_8002CD98.tracks[track].names[i][j];
        }
    }
    if (rank < 5) {
        D_8002CD98.tracks[track].times[rank] = time;
        for (j = 0; j < 16; j++) {
            D_8002CD98.tracks[track].names[rank][j] = D_80025CF0.unk150[j];
        }
    }
    return rank;
}

s32 func_resu_060F0(f32 time) {
    s32 i;
    s32 rank = 0;
    s32 track;

    track = D_80025C84->unk0C(D_80025CF0.unk44);
    for (i = 4; i >= 0; i--) {
        if (time < D_8002CD98.tracks[track].times[i]) {
            rank = i + 1;
        }
    }
    return rank;
}

void func_resu_06184(void) {
    s32 i;
    f32 ratio;

    for (i = 0; i < D_resu_B000D4; i++) {
        if (D_80025CF0.unk6EE0[i] < D_80025CF0.unkEC && D_80025CF0.unkEC > 0.0f) {
            ratio = D_80025CF0.unk6EE0[i] / D_80025CF0.unkEC;
            if (ratio > 0.0f) {
                D_80025CF0.unk6F00[i] /= ratio;
            }
        }
    }
}

void func_resu_0620C(void) {
    s32 i;
    s16 p;

    for (i = 0; i < D_resu_B000D4; i++) {
        p = D_resu_B00050[i].player;
        if (D_80025CF0.unk6F74 != 3) {
            if (p >= D_resu_B000D4) {
                p = 0;
            }
            D_80025CF0.unk6F20[p] = D_resu_B00050[i].name;
            if (D_resu_B00050[i].name == NULL) {
                D_80025CF0.unk6F20[p] = D_80025CF0.unk150;
                D_80025CF0.unk6F60 = p;
            }
        } else {
            D_80025CF0.unk6F20[p] = D_resu_D0020C[D_80025CF0.unk174][p];
        }
        D_80025CF0.unk6EE0[p] = D_resu_B00050[i].lap;
        if (D_80025CF0.unk6EE0[p] <= 0.0f) {
            D_80025CF0.unk6EE0[p] = D_80025CF0.unkEC;
        }
        D_80025CF0.unk6F00[p] = D_resu_B00050[i].time;
        if (D_80025CF0.unk6F74 == 3 && i < 2 && D_80025CF0.unk6EA8[p] != 0) {
            D_80025CF0.unk6F00[p] = 100000.0f;
        } else if (D_80025CF0.unk6F00[p] <= 0.0f) {
            D_80025CF0.unk6F00[p] = D_80025CF0.unkE4;
        }
    }
}

void func_resu_06338(s32 x, s32 y, s32 flip) {
    s32 u0 = 0;
    s32 u1 = 1;
    s32 v0 = 0;
    s32 v1 = 1;
    s32 i;

    if (flip) {
        u0 = 1;
        u1 = 0;
    }
    D_80025C44->unk50();
    D_80025C44->unkC(0x04800000);
    D_80025C44->unk10(0x1A600000);
    D_80025C44->unk14(0x16);
    for (i = 0; i != 256; i += 32) {
        D_80025C44->rect(x + i, x + i + 31, y, y + 31, u0, u1, v0, v1);
        u0 = !u0;
        u1 = !u1;
        v0 = !v0;
        v1 = !v1;
    }
    D_80025C44->unk54();
}

void func_resu_064C4(s32 a, s32 b, s32 c, s32 d) {
    if (D_8002CD98.unk258 < a) {
        D_8002CD98.unk258 = a;
    }
    if (D_8002CD98.unk25C < b) {
        D_80025CF0.unk6EA8[2] = 0;
        D_8002CD98.unk25C = b;
    }
    if (D_8002CD98.unk260 < c) {
        D_8002CD98.unk260 = c;
    }
    if (D_8002CD98.unk264 < d) {
        D_8002CD98.unk264 = d;
    }
}

s16 func_resu_06528(s32 place) {
    if (place < 0 || place >= 8) {
        place = 7;
    }
    return D_resu_D002B8[place];
}

s32 func_resu_06550(s32 a, s32 b) {
    if (a < 0 || a >= 4) {
        a = 3;
    }
    if (b < 0 || b >= 6) {
        b = 5;
    }
    return D_resu_D00258[a][b];
}

void func_resu_0659C(s16 id, s32 *flag) {
    SndHandle h;
    f32 delay;

    D_80025C78->init(&h);
    if (D_80025CF0.unk20 != 0) {
        D_80025C78->unk44(D_80025CF0.unk20);
        delay = 2.0f - (D_80025CF0.unk7C - D_resu_B000E0[0]);
        if (*flag != 0) {
            if (delay < 0.0f) {
                delay = 0.0f;
                D_80025C78->play(&h, id, 0x7FFF, D_80025C78->unk4C(), 0.5f);
            } else {
                D_80025C78->unkC(id, 0x7FFF, D_80025C78->unk4C(), delay * 1000000.0f);
            }
            D_resu_B000E0[0] = D_80025CF0.unk7C + delay;
            *flag = 0;
        }
    }
}

void func_resu_066E8(void) {
    func_resu_0659C(0xEB, &D_resu_D002F8);
}

void func_resu_06710(void) {
    func_resu_0659C(0xEC, &D_resu_D002FC);
}

void func_resu_06738(void) {
    if (D_80025CF0.unk20 != 0) {
        D_80025C78->unk44(D_80025CF0.unk20);
        if (D_resu_D00308 != 0) {
            D_80025C78->play(&D_resu_B00138, 0xCF, 0x7FFF, D_80025C78->unk4C(), 0.5f);
            D_resu_D00308 = 0;
        }
    }
}

void func_resu_067CC(void) {
    func_resu_0659C(0xF4, &D_resu_D0030C);
}

void func_resu_067F4(void) {
    func_resu_0659C(0xF5, &D_resu_D00310);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ResuInterface *);
} D_resu_D00354 = { 0x2C, 0, func_resu_00000 };


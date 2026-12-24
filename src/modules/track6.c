// track6.o: track 6 script (tk06), Metro Madness
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    u8 unk4;
    u8 pad5[3];
} SoundHandle;

// ambient sound emitter, the envsnd.o record
typedef struct {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 voice;
    /* 0x04 */ f32 volume;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 radius;
    /* 0x20 */ s32 radius2;
    /* 0x24 */ s32 playing;
} EnvSound; // size = 0x28

// a square zone that moves a position along the track (tdata.o func_tdta_01C58)
typedef struct Shortcut {
    /* 0x00 */ f32 x, y;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 minDist;
    /* 0x10 */ f32 maxDist;
    /* 0x14 */ f32 target;
    /* 0x18 */ struct Shortcut *next;
} Shortcut; // size = 0x1C

// a box and distance window that moves a position along the track (tdata.o func_tdta_027B8)
typedef struct {
    /* 0x00 */ Vec3F min;
    /* 0x0C */ Vec3F max;
    /* 0x18 */ f32 minDist;
    /* 0x1C */ f32 maxDist;
    /* 0x20 */ f32 target;
} WarpBox; // size = 0x24

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track6Interface;

typedef struct {
    u8 pad0[0x13];
    u8 unk13;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
} SceneData;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24;
    /* 0x0028 */ u8 pad28[0xA4 - 0x28];
    /* 0x00A4 */ s32 unkA4; // current game mode
    /* 0x00A8 */ u8 padA8[0xEC - 0xA8];
    /* 0x00EC */ f32 unkEC;
    /* 0x00F0 */ char *unkF0; // track name
    /* 0x00F4 */ Mtx4F unkF4;
    /* 0x0134 */ f32 unk134;
    /* 0x0138 */ u8 pad138[0x6F74 - 0x138];
    /* 0x6F74 */ s32 unk6F74;
} GameState;

// interface table of tdata.o (tdta)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32);
    void *unk08[(0x24 - 0x8) / 4];
    void (*unk24)(void);
    void *unk28[(0x60 - 0x28) / 4];
    void (*addShortcut)(Shortcut *s);
    void (*addWarp)(f32 min, f32 max);
    void *unk68[(0x70 - 0x68) / 4];
    void (*setWarpBoxes)(s32 count, WarpBox *boxes);
} TdataInterface;

// interface table of triganim.o (trig)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(s32, s32, Mtx4F *, f32, s32, void *, SoundHandle *);
    void (*unk08)(void);
    void (*props)(s32, ...);
    void (*unk10)(s32, ...);
    void *unk14;
    void (*unk18)(Mtx4F *, Mtx4F *, f32, s32, s32);
} TrigInterface;

// interface table of voltest.o (volt)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(s32 id);
} VoltInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneData *unk2C;
} ScenInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(void *mtx);
} FmtxInterface;

// interface table of light.o (lght)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32, f32, f32, f32, f32, f32, f32, f32, f32, f32);
} LghtInterface;

// interface table of env.o (envm)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(s32, s32);
} EnvInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x6C / 4];
    void (*unk6C)(SoundHandle *, s32, s32, s32);
    void *unk70[(0xCC - 0x70) / 4];
    void (*unkCC)(SoundHandle *);
} SndInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x50 / 4];
    void (*props)(s32, ...);
} EmitInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x44 / 4];
    void (*addZone)(s32 volume, s32 arg1, s32 arg2, u8 sound, f32 level);
} CaudInterface;

// interface table of envsnd.o (esnd)
typedef struct {
    void (*unk00)(void);
    void (*init)(s32 count, EnvSound *list);
} EsndInterface;

// interface table of replay.o (rply)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(f32, f32, f32, f32, f32, f32, f32, f32);
    void (*unk08)(f32, f32, f32, f32);
} RplyInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32 obj, s32, Mtx4F *mtx);
    void *unk28[(0x3C - 0x28) / 4];
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of race.o (race)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, s32 *, u32 *);
} RaceInterface;

extern void uvFtSetCurrent(void *iface);
extern void *uvModuleGet(u32 tag);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *uvModuleGetLoaded(u32 tag);

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern ScenInterface *D_80025C84;  // scene.o
extern LghtInterface *D_80025C8C;  // light.o
extern RplyInterface *D_80025C90;  // replay.o
extern TdataInterface *D_80025CB0; // tdata.o
extern EnvInterface *D_80025CB8;   // env.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

EnvSound D_tk06_D00000[26] = {
    { 0x43, 0xFF, 0.8f, 0.5f, { 763.8f, -91.9f, 25.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x48, 0xFF, 0.8f, 0.5f, { 761.8f, -206.6f, 19.4f }, 25.0f, 50.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 747.8f, -303.1f, 25.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4A, 0xFF, 1.0f, 0.5f, { 771.6f, -188.8f, 19.4f }, 5.0f, 25.0f, 0, 0 },
    { 0x48, 0xFF, 0.8f, 0.5f, { 770.7f, -231.0f, 19.7f }, 5.0f, 25.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 766.8f, -255.6f, 20.2f }, 5.0f, 25.0f, 0, 0 },
    { 0x4B, 0xFF, 1.0f, 0.5f, { 763.0f, -280.7f, 20.6f }, 5.0f, 25.0f, 0, 0 },
    { 0x48, 0xFF, 0.8f, 0.5f, { 749.3f, -360.8f, 27.6f }, 5.0f, 25.0f, 0, 0 },
    { 0x4A, 0xFF, 1.0f, 0.5f, { 734.4f, -380.9f, 28.0f }, 5.0f, 25.0f, 0, 0 },
    { 0x4B, 0xFF, 1.0f, 0.5f, { 784.9f, -221.0f, 19.5f }, 5.0f, 25.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 781.0f, -247.9f, 20.0f }, 5.0f, 25.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 757.5f, -188.8f, 19.4f }, 5.0f, 25.0f, 0, 0 },
    { 0x4A, 0xFF, 1.0f, 0.5f, { 751.4f, -230.6f, 19.7f }, 5.0f, 25.0f, 0, 0 },
    { 0x48, 0xFF, 0.8f, 0.5f, { 747.6f, -256.3f, 20.2f }, 5.0f, 25.0f, 0, 0 },
    { 0x4B, 0xFF, 1.0f, 0.5f, { 743.8f, -280.1f, 20.6f }, 5.0f, 25.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 725.7f, -351.9f, 27.2f }, 5.0f, 25.0f, 0, 0 },
    { 0x49, 0xFF, 0.8f, 0.5f, { 707.5f, -393.9f, 28.4f }, 5.0f, 25.0f, 0, 0 },
    { 0x4B, 0xFF, 1.0f, 0.5f, { 739.2f, -221.8f, 19.6f }, 5.0f, 25.0f, 0, 0 },
    { 0x48, 0xFF, 0.8f, 0.5f, { 737.4f, -242.8f, 19.9f }, 5.0f, 25.0f, 0, 0 },
    { 0x4A, 0xFF, 1.0f, 0.5f, { 730.0f, -277.7f, 20.6f }, 5.0f, 25.0f, 0, 0 },
    { 0x59, 0xFF, 1.0f, 1.0f, { 407.4f, 152.4f, 16.8f }, 5.0f, 25.0f, 0, 0 },
    { 0xC4, 0xFF, 0.9f, 1.0f, { 460.0f, 152.5f, 14.5f }, 15.0f, 35.0f, 0, 0 },
    { 0x31, 0xFF, 0.9f, 0.5f, { 419.4f, -657.7f, 25.5f }, 20.0f, 40.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 408.7f, -629.9f, 23.0f }, 20.0f, 40.0f, 0, 0 },
    { 0x31, 0xFF, 0.9f, 0.5f, { 376.8f, -583.3f, 22.2f }, 20.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.9f, 0.5f, { 357.2f, -574.7f, 23.9f }, 20.0f, 30.0f, 0, 0 },
};

static s32 D_tk06_B00000;
static TrigInterface *D_tk06_B00004;
static SoundHandle D_tk06_B00008;
static SoundHandle D_tk06_B00010;

void func_tk06_00000(Track6Interface *iface);
void func_tk06_00ED0(void);
void func_tk06_00ED8(void);

void func_tk06_00000(Track6Interface *iface) {
    s32 vol0;
    s32 vol1;
    s32 vol2;
    s32 vol3;
    s32 vol4;
    s32 vol5;
    Mtx4F mtx;
    s32 i;
    f32 radius;
    Mtx4F mtx2;
    s32 obj;
    s32 j;
    s32 n;
    s32 unused[4]; // the ROM's frame holds four more words below the named locals
    static f32 D_tk06_D00410[4] = { -155.094f, 687.622f, 50.051f, 10.0f };
    static Mtx4F D_tk06_D00420 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 116.158f, -800.038f, 15.263f, 1.0f } },
    };
    static Mtx4F D_tk06_D00460 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 100.044f, -835.834f, 15.249f, 1.0f } },
    };
    static Shortcut D_tk06_D004A0[22] = {
        { -757.5f, 454.5f, 50.0f, 800.0f, 1800.0f, 2100.0f, NULL },
        { -617.5f, 192.5f, 20.0f, 800.0f, 1800.0f, 2000.0f, NULL },
        { -645.9f, 458.7f, 40.0f, 1318.0f, 1518.0f, 2000.0f, NULL },
        { -371.0f, 658.0f, 100.0f, 1000.0f, 1600.0f, 2680.0f, NULL },
        { 298.0f, -591.0f, 60.0f, 5529.0f, 5729.0f, 5963.0f, NULL },
        { 145.0f, -700.0f, 80.0f, 7334.0f, 7534.0f, 7793.0f, NULL },
        { -154.6f, -718.2f, 30.0f, 7414.0f, 7474.0f, 7793.0f, NULL },
        { -757.5f, 454.5f, 50.0f, 800.0f, 1800.0f, 2100.0f, NULL },
        { -617.5f, 192.5f, 20.0f, 800.0f, 1800.0f, 2000.0f, NULL },
        { -645.9f, 458.7f, 40.0f, 1318.0f, 1518.0f, 2000.0f, NULL },
        { -371.0f, 658.0f, 100.0f, 1000.0f, 1600.0f, 2680.0f, NULL },
        { 298.0f, -591.0f, 60.0f, 5529.0f, 5729.0f, 5963.0f, NULL },
        { 145.0f, -700.0f, 80.0f, 7334.0f, 7534.0f, 7793.0f, NULL },
        { -154.6f, -718.2f, 30.0f, 7414.0f, 7474.0f, 7793.0f, NULL },
        { -757.5f, 454.5f, 50.0f, 800.0f, 1800.0f, 2100.0f, NULL },
        { -617.5f, 192.5f, 20.0f, 800.0f, 1800.0f, 2000.0f, NULL },
        { -645.9f, 458.7f, 40.0f, 1318.0f, 1518.0f, 2000.0f, NULL },
        { -371.0f, 658.0f, 100.0f, 1000.0f, 1600.0f, 2680.0f, NULL },
        { 298.0f, -591.0f, 60.0f, 5529.0f, 5729.0f, 5963.0f, NULL },
        { 145.0f, -700.0f, 80.0f, 7334.0f, 7534.0f, 7793.0f, NULL },
        { -154.6f, -718.2f, 30.0f, 7414.0f, 7474.0f, 7793.0f, NULL },
        { -280.0f, -18.0f, 30.0f, 600.0f, 900.0f, 1843.0f, NULL },
    };
    static WarpBox D_tk06_D00708[7] = {
        { { -401.0f, 440.0f, 0.0f }, { -270.0f, 530.0f, 200.0f }, 2600.0f, 3000.0f, 2600.0f },
        { { 755.0f, -194.0f, 0.0f }, { 775.0f, -100.0f, 200.0f }, 4200.0f, 4600.0f, 4200.0f },
        { { -401.0f, 440.0f, 0.0f }, { -270.0f, 530.0f, 200.0f }, 2600.0f, 3000.0f, 2600.0f },
        { { 755.0f, -194.0f, 0.0f }, { 775.0f, -100.0f, 200.0f }, 4200.0f, 4600.0f, 4200.0f },
        { { -401.0f, 440.0f, 0.0f }, { -270.0f, 530.0f, 200.0f }, 2600.0f, 3000.0f, 2600.0f },
        { { 755.0f, -194.0f, 0.0f }, { 775.0f, -100.0f, 200.0f }, 4200.0f, 4600.0f, 4200.0f },
        { { 120.0f, -450.0f, 0.0f }, { 137.0f, -393.0f, 200.0f }, 24448.0f, 24550.0f, 24448.0f },
    };

    uvFtSetCurrent(iface);
    iface->f0 = func_tk06_00ED0;
    iface->f1 = func_tk06_00ED8;
    D_80025CB0 = uvModuleGet('tdta');
    D_tk06_B00004 = uvModuleGet('trig');
    D_80025CD4 = uvModuleGet('volt');
    D_80025CF0.unkF0 = "Metro Madness";
    D_80025CB0->unk04(1);
    D_80025C84->unk2C->unk13 = 3;
    D_80025C84->unk2C->unk14 = 9244.0f;
    D_80025C84->unk2C->unk18 = 17549.0f;
    D_80025C84->unk2C->unk1C = 24537.0f;
    D_80025CF0.unkEC = 24537;
    D_80025BFC->setIdentity(&D_80025CF0.unkF4);
    D_80025CF0.unkF4.m[3][0] = 752.91f;
    D_80025CF0.unkF4.m[3][1] = -61.32f;
    D_80025CF0.unkF4.m[3][2] = 19.38f;
    D_80025CF0.unk134 = -3.06f;
    vol0 = D_80025CD4->create(0x1E);
    vol1 = D_80025CD4->create(0x20);
    vol2 = D_80025CD4->create(0x1F);
    vol3 = D_80025CD4->create(0x1D);
    vol4 = D_80025CD4->create(0x1C);
    vol5 = D_80025CD4->create(0x21);
    D_80025C8C->unk14(vol0, 0.39f, 0.39f, 0.36f, 0.41f, 0.41f, 0.29f, 1.0f, 1.0f, 1.0f);
    D_80025C8C->unk14(vol1, 0.34f, 0.34f, 0.34f, 0.64f, 0.64f, 0.74f, 1.0f, 1.0f, 1.0f);
    D_80025C8C->unk14(vol2, 0.25f, 0.25f, 0.4f, 0.2f, 0.2f, 1.0f, 1.0f, 1.0f, 0.5f);
    D_80025C8C->unk14(vol3, 0.37f, 0.38f, 0.26f, 0.9f, 0.7f, 0.41f, 1.0f, 1.0f, 1.0f);
    D_80025CB8->unk1C(vol5, 2);
    if (D_80025CF0.unkA4 != 10) {
        D_80025CB0->unk24();
    }
    D_80025CC4->addZone(vol4, 0, 1, 0x1C, 0.0f);
    D_80025CC8->init(26, D_tk06_D00000);
    D_80025BFC->setIdentity(&mtx);
    mtx.m[3][0] = 745.4f;
    mtx.m[3][1] = 32.6f;
    mtx.m[3][2] = 20.0f;
    D_80025C78->unkCC(&D_tk06_B00010);
    D_80025C78->unk6C(&D_tk06_B00010, 0x1C, 7000, 8);
    radius = 465.0f;
    obj = D_tk06_B00004->create(0x165, 0x18, &mtx, 0.1f, 0, &radius, &D_tk06_B00010);
    D_tk06_B00004->props(obj, 1, 1, -1, 4, 1, 0);
    if (D_80025CF0.unk24 == 1) {
        D_80025BFC->setIdentity(&mtx2);
        D_80025C78->unkCC(&D_tk06_B00008);
        D_80025C78->unk6C(&D_tk06_B00008, 0x3F, 7000, 8);
        D_80025BF4->props(D_tk06_B00008.unk4, 1, 4.0f, 2, 250.0f, 0);
        obj = D_tk06_B00004->create(0x16D, 0x19, &mtx2, 0.03f, 1, D_tk06_D00410, &D_tk06_B00008);
        D_tk06_B00004->props(obj, 1, 2, 2, 2, 1, 4, 1, 6, 1, 0);
        D_tk06_B00004->unk10(obj, 1, 2, 3, -1);
    }
    D_tk06_B00004->unk18(&D_tk06_D00420, &D_tk06_D00420, 18630.0f, 0x16E, 0);
    D_tk06_B00004->unk18(&D_tk06_D00460, &D_tk06_D00460, 18630.0f, 0x176, 1);
    // n is assigned twice (7, then 2), so it is not forward-substituted: the unroller sees a
    // variable trip count and unrolls the inner loops by two with a remainder test, as in the ROM
    n = 7;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < n; j++) {
            D_tk06_D004A0[i * n + j].minDist += i * 8305;
            D_tk06_D004A0[i * n + j].maxDist += i * 8305;
            D_tk06_D004A0[i * n + j].target += i * 8305;
        }
    }
    for (i = 0; i != 22; i++) {
        D_80025CB0->addShortcut(&D_tk06_D004A0[i]);
    }
    n = 2;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < n; j++) {
            D_tk06_D00708[i * n + j].minDist += i * 8305;
            D_tk06_D00708[i * n + j].maxDist += i * 8305;
            D_tk06_D00708[i * n + j].target += i * 8305;
        }
    }
    D_80025CB0->setWarpBoxes(7, D_tk06_D00708);
    D_80025C90->unk04(-1264.98f, -427.63f, 53.12f, 312.09f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(-800.0f, -295.31f, 22.54f, 243.12f);
    D_80025C90->unk08(-558.22f, 105.34f, 20.35f, 177.6f);
    D_80025C90->unk08(-658.53f, 459.65f, 9.7f, 59.81f);
    D_80025C90->unk04(-744.37f, 673.46f, 32.93f, 110.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(87.15f, 671.0f, 34.7f, 152.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(297.31f, 470.81f, 47.33f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(-292.73f, 685.83f, 19.52f, 92.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(70.9f, 383.56f, 52.53f, 174.92f);
    D_80025C90->unk04(409.27f, 246.86f, 31.4f, 123.93f, 0.0f, 1.0f, 0.0f, 1.57f);
    D_80025C90->unk08(669.05f, 200.0f, 20.93f, 107.25f);
    D_80025C90->unk08(723.87f, -371.95f, 37.4f, 60.0f);
    D_80025C90->unk04(726.8f, -616.17f, 17.0f, 127.77f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(317.46f, -694.5f, 37.14f, 160.0f, -0.645f, 0.645f, -0.41f, 0.785f);
    D_80025C90->unk08(110.11f, -686.11f, 12.23f, 112.57f);
    D_80025C90->unk08(-352.48f, -750.93f, 31.84f, 81.8f);
    D_80025C90->unk04(-183.33f, -851.12f, 27.14f, 51.57f, -0.0623f, -0.9739f, -0.218f, 1.57f);
    D_80025C90->unk04(256.38f, -949.77f, 24.57f, 130.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(-283.05f, -408.84f, 44.84f, 80.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
}

void func_tk06_00ED0(void) {
}

void func_tk06_00ED8(void) {
    static u32 D_tk06_D00804[3] = { 0x8002D018, 0x8002D011, 0x8002D00F };
    static Mtx4F D_tk06_D00810[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 709.93f, 82.85f, 26.4f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -293.36f, 827.82f, 43.8f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 24.31f, -925.24f, 21.83f, 1.0f } } },
    };
    static s32 D_tk06_B00018;
    static s32 D_tk06_B00020[3];
    s32 i;
    RaceInterface *race;

    D_tk06_B00004->unk08();
    if (D_tk06_B00018 == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk06_B00018 = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk06_B00020[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk06_B00020[i], 0x19F);
            D_80025BEC->unk24(D_tk06_B00020[i], 0, &D_tk06_D00810[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk06_B00020, D_tk06_D00804);
        }
    }
}

struct {
    s32 unk0;
    void (*entry)(Track6Interface *);
} D_tk06_D008D0 = { 0x80000, func_tk06_00000 };

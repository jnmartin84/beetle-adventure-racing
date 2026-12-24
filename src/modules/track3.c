// track3.o: track 3 script (tk03)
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

// an environment (fog and light) zone, the env.o record
typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ u8 id;
    /* 0x10 */ f32 range;
    /* 0x14 */ f32 unk14[12];
    /* 0x44 */ u8 directional;
    /* 0x48 */ Vec3F dir;
    /* 0x54 */ f32 angle;
    /* 0x58 */ f32 unk58;
} EnvZone; // size = 0x5C

// the environment a switch sphere selects (env.o)
typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ f32 unk4[7];
} EnvOut; // size = 0x20

// a switch sphere (env.o)
typedef struct {
    /* 0x00 */ Vec3F center;
    /* 0x0C */ Vec3F normal;
    /* 0x18 */ f32 radius;
    /* 0x1C */ s32 oneSided;
} Sphere; // size = 0x20

// a square zone that moves a position along the track (tdata.o func_tdta_01C58)
typedef struct Shortcut {
    /* 0x00 */ f32 x, y;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 minDist;
    /* 0x10 */ f32 maxDist;
    /* 0x14 */ f32 target;
    /* 0x18 */ struct Shortcut *next;
} Shortcut; // size = 0x1C

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track3Interface;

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
    /* 0x0024 */ s32 unk24; // player count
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
} TdataInterface;

// interface table of triganim.o (trig)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(s32, s32, Mtx4F *, f32, s32, void *, SoundHandle *);
    void (*unk08)(void);
    void (*props)(s32, ...);
    void *unk10[(0x18 - 0x10) / 4];
    void (*unk18)(Mtx4F *, Mtx4F *, f32, s32, s32);
} TrigInterface;

// interface table of voltest.o (volt)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(s32 id);
    void (*unk08)(void);
    s32 (*unk0C)(s32 vol, s32, s32 player);
} VoltInterface;

// interface table of rain.o (rain)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(f32, f32, f32, f32, f32);
    void (*unk20)(s32 vol, f32, f32, f32, f32);
} RainInterface;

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
    void (*unload)(void);
    void (*addVolFloat)(s32 vol, f32 value);
    void *getVolFloat;
    void (*addSwitch)(Sphere *sphere, EnvOut *inside, EnvOut *outside, u8 id);
    void *getSwitch;
    void (*addZone)(EnvZone *zone);
    void *getEnv;
    void (*addVolByte)(s32 vol, u8 value);
} EnvInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x6C / 4];
    void (*unk6C)(SoundHandle *, s32, s32, s32);
    void *unk70[(0xCC - 0x70) / 4];
    void (*unkCC)(SoundHandle *);
} SndInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void *unk00[0x08 / 4];
    s32 (*unk08)(s32 id);
    void *unk0C[(0x14 - 0x0C) / 4];
    void (*props)(s32 fx, ...);
    void *unk18[(0x28 - 0x18) / 4];
    void (*unk28)(s32 fx);
} UpfxInterface;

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
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern ScenInterface *D_80025C84;  // scene.o
extern LghtInterface *D_80025C8C;  // light.o
extern RplyInterface *D_80025C90;  // replay.o
extern TdataInterface *D_80025CB0; // tdata.o
extern RainInterface *D_80025CB4;  // rain.o
extern EnvInterface *D_80025CB8;   // env.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

EnvSound D_tk03_D00000[4] = {
    { 0x1B, 0xFF, 0.8f, 0.5f, { 1379.3f, 112.6f, 150.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4C, 0xFF, 0.9f, 0.5f, { 92.28f, 389.92f, 270.0f }, 20.0f, 40.0f, 0, 0 },
    { 0x4C, 0xFF, 0.9f, 0.5f, { 92.53f, 455.05f, 270.0f }, 20.0f, 40.0f, 0, 0 },
    { 0x15, 0xFF, 1.0f, 0.5f, { -748.5f, 867.1f, 186.9f }, 20.0f, 40.0f, 0, 0 },
};

static s32 D_tk03_B00000;
static TrigInterface *D_tk03_B00004;
static SoundHandle D_tk03_B00008[5];
static SoundHandle D_tk03_B00030;
static SoundHandle D_tk03_B00038;
static SoundHandle D_tk03_B00040;
static SoundHandle D_tk03_B00048;
static SoundHandle D_tk03_B00050;
static SoundHandle D_tk03_B00058;
static SoundHandle D_tk03_B00060;
static s32 D_tk03_B00068;

void func_tk03_00000(Track3Interface *iface);
void func_tk03_0132C(void);
void func_tk03_01334(void);
void func_tk03_01524(void);

void func_tk03_00000(Track3Interface *iface) {
    s32 i;
    s32 j;
    s32 n;
    s32 vol0;
    s32 vol1;
    s32 vol2;
    s32 vol3;
    s32 vol4;
    s32 vol5;
    s32 vol6;
    s32 vol7;
    s32 vol8; // unused: the ROM's frame has this word between the volumes and the matrix
    Mtx4F mtx;
    s32 obj;
    s32 k;
    f32 radius;
    Mtx4F mtx2;
    s32 obj2;
    f32 radius2;
    Mtx4F mtx3;
    s32 obj3;
    f32 radius3;
    static EnvZone D_tk03_D000A0[4] = {
        { { -347.15f, -407.29f, 200.0f }, 0, 220.0f, { 0.9999f, 0.0f, 0.75f, 0.8f, 500.0f, 500.0f, 0.73f, 0.78f, 0.85f, 0.73f, 0.78f, 0.85f }, 0, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f },
        { { -597.474f, 918.55f, 200.0f }, 0, 100.0f, { 0.9999f, 0.0f, 0.75f, 0.8f, 700.0f, 700.0f, 0.73f, 0.78f, 0.85f, 0.73f, 0.78f, 0.85f }, 0, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f },
        { { -912.604f, 78.939f, 152.0f }, 2, 100.0f, { 0.9999f, 0.0f, 0.75f, 0.8f, 300.0f, 250.0f, 0.73f, 0.78f, 0.85f, 0.73f, 0.78f, 0.85f }, 0, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f },
        { { -1169.17f, -396.5f, 270.0f }, 2, 100.0f, { 0.9999f, 0.7f, 0.75f, 0.8f, 300.0f, 250.0f, 0.73f, 0.78f, 0.85f, 0.73f, 0.78f, 0.85f }, 0, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f },
    };
    static EnvOut D_tk03_D00210 = { 2, { 0.73f, 0.78f, 0.85f, 0.8f, 0.0f, 300.0f, 0.45f } };
    static EnvOut D_tk03_D00230 = { 2, { 0.73f, 0.78f, 0.85f, 0.75f, 0.9999f, 300.0f, 0.5f } };
    static EnvOut D_tk03_D00250 = { 2, { 0.73f, 0.78f, 0.85f, 0.75f, 0.7f, 300.0f, 0.15f } };
    static Sphere D_tk03_D00270 = { { 116.932f, -647.916f, 205.098f }, { -0.835f, 0.547f, -0.033f }, 21.0f, 1 };
    static Sphere D_tk03_D00290 = { { 639.974f, -639.695f, 225.007f }, { -0.884f, -0.466f, -0.005f }, 50.0f, 1 };
    static Sphere D_tk03_D002B0 = { { 304.185f, -527.448f, 184.763f }, { 0.905f, 0.422f, 0.02f }, 29.62f, 1 };
    static Sphere D_tk03_D002D0 = { { 686.505f, -365.919f, 180.833f }, { -0.508f, -0.86f, 0.02f }, 17.88f, 1 };
    static Shortcut D_tk03_D002F0[6] = {
        { -849.0f, 165.0f, 35.0f, 4368.0f, 4468.0f, 5383.0f, NULL },
        { -810.0f, 508.0f, 50.0f, 3600.0f, 4000.0f, 4092.0f, NULL },
        { -849.0f, 165.0f, 35.0f, 4368.0f, 4468.0f, 5383.0f, NULL },
        { -810.0f, 508.0f, 50.0f, 3600.0f, 4000.0f, 4092.0f, NULL },
        { -849.0f, 165.0f, 35.0f, 4368.0f, 4468.0f, 5383.0f, NULL },
        { -810.0f, 508.0f, 50.0f, 3600.0f, 4000.0f, 4092.0f, NULL },
    };
    static Mtx4F D_tk03_D00398 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -921.265f, -91.98f, 318.034f, 1.0f } },
    };
    static Mtx4F D_tk03_D003D8 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -905.858f, -94.586f, 316.796f, 1.0f } },
    };

    uvFtSetCurrent(iface);
    iface->f0 = func_tk03_0132C;
    iface->f1 = func_tk03_01524;
    D_80025CB0 = uvModuleGet('tdta');
    D_tk03_B00004 = uvModuleGet('trig');
    D_80025CB4 = uvModuleGet('rain');
    D_80025CD4 = uvModuleGet('volt');
    vol0 = D_80025CD4->create(0x16);
    vol1 = D_80025CD4->create(0x18);
    vol2 = D_80025CD4->create(0x19);
    vol3 = D_80025CD4->create(0x1A);
    D_tk03_B00068 = D_80025CD4->create(0x1B);
    vol4 = D_80025CD4->create(0x15);
    vol5 = D_80025CD4->create(0x17);
    vol6 = D_80025CD4->create(0x12);
    vol7 = D_80025CD4->create(0x14);
    n = 2;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < n; j++) {
            D_tk03_D002F0[i * n + j].minDist += i * 6925;
            D_tk03_D002F0[i * n + j].maxDist += i * 6925;
            D_tk03_D002F0[i * n + j].target += i * 6925;
        }
    }
    D_80025C84->unk2C->unk13 = 3;
    D_80025C84->unk2C->unk14 = 8335.0f;
    D_80025C84->unk2C->unk18 = 15260.0f;
    D_80025C84->unk2C->unk1C = 20141.0f;
    D_80025CF0.unkEC = 20131.0f;
    D_80025BFC->setIdentity(&D_80025CF0.unkF4);
    D_80025CF0.unkF4.m[3][0] = 432.24f;
    D_80025CF0.unkF4.m[3][1] = 469.81f;
    D_80025CF0.unkF4.m[3][2] = 298.42f;
    D_80025CF0.unk134 = 2.12f;
    D_80025CB0->unk04(0);
    for (i = 0; i < 6; i++) {
        D_80025CB0->addShortcut(&D_tk03_D002F0[i]);
    }
    if (D_80025CF0.unkA4 != 10) {
        D_80025CB0->unk24();
    }
    D_tk03_B00004->unk18(&D_tk03_D00398, &D_tk03_D00398, 18630.0f, 0x133, 0);
    D_tk03_B00004->unk18(&D_tk03_D003D8, &D_tk03_D003D8, 18630.0f, 0x1A2, 1);
    D_80025C8C->unk14(D_tk03_B00068, 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.5f);
    D_80025C8C->unk14(vol2, 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.5f);
    D_80025C8C->unk14(vol0, 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.5f);
    D_80025C8C->unk14(vol1, 0.25f, 0.25f, 0.25f, 0.47f, 0.47f, 0.6f, 1.0f, 1.0f, 0.5f);
    D_80025CB8->addVolByte(vol5, 2);
    D_80025CB4->unk20(D_tk03_B00068, 1.0f, 0.0f, 1.0f, 1.0f);
    D_80025CB4->unk20(vol2, 1.0f, 0.0f, 1.0f, 1.0f);
    D_80025CB4->unk20(vol3, 1.0f, 0.0f, 1.0f, 0.0f);
    for (i = 0; i < 4; i++) {
        D_80025CB8->addZone(&D_tk03_D000A0[i]);
    }
    D_80025CB8->addSwitch(&D_tk03_D00270, &D_tk03_D00230, &D_tk03_D00250, 1);
    D_80025CB8->addSwitch(&D_tk03_D00290, &D_tk03_D00250, &D_tk03_D00230, 1);
    D_80025CB8->addSwitch(&D_tk03_D002B0, &D_tk03_D00210, &D_tk03_D00230, 1);
    D_80025CB8->addSwitch(&D_tk03_D002D0, &D_tk03_D00210, &D_tk03_D00230, 1);
    for (i = 0; i < 3; i++) {
        D_80025CB4->unk1C(i * 6925 + 1493.0f, 1.0f, 0, 1.0f, 1);
    }
    D_80025CC4->addZone(vol4, 0, 1, 0x1C, 0.0f);
    D_80025CC4->addZone(D_tk03_B00068, 1, 0, 0x14, 1.0f);
    D_80025CC4->addZone(vol6, 1, 0, 0x17, 1.0f);
    D_80025CC4->addZone(vol7, 1, 0, 0x16, 1.0f);
    D_80025CC8->init(4, D_tk03_D00000);
    D_80025BFC->setIdentity(&mtx);
    for (k = 0; k < 5; k++) {
        D_80025C78->unkCC(&D_tk03_B00008[k]);
        D_80025C78->unk6C(&D_tk03_B00008[k], 0x18, 7000, 8);
        D_80025BF4->props(D_tk03_B00008[k].unk4, 1, 6.0f, 2, 60.0f, 0);
        radius = 0.0f;
        obj = D_tk03_B00004->create(0x12C, 0x16, &mtx, 0.01f, 0, &radius, &D_tk03_B00008[k]);
        D_tk03_B00004->props(obj, 1, 1, -1, 2, 1, 3, k * 0.2f, 4, 1, 0);
    }
    D_80025C78->unkCC(&D_tk03_B00030);
    D_80025C78->unkCC(&D_tk03_B00048);
    D_80025C78->unkCC(&D_tk03_B00050);
    D_80025C78->unkCC(&D_tk03_B00058);
    D_80025BFC->setIdentity(&mtx2);
    D_80025C78->unk6C(&D_tk03_B00030, 0x13, 7000, 8);
    D_80025BF4->props(D_tk03_B00030.unk4, 1, 50.0f, 2, 200.0f, 0);
    radius2 = 36.0f;
    obj2 = D_tk03_B00004->create(0x121, 0x14, &mtx2, 0.028f, 0, &radius2, &D_tk03_B00030);
    D_tk03_B00004->props(obj2, 1, 0, 2, 1, 5, 1, 4, 1, 0);
    radius2 = 36.0f;
    obj2 = D_tk03_B00004->create(0x11E, 0x10, &mtx2, 0.028f, 0, &radius2, NULL);
    D_tk03_B00004->props(obj2, 1, 0, 2, 1, 5, 1, 4, 1, 0);
    radius2 = 36.0f;
    obj2 = D_tk03_B00004->create(0x11E, 0x11, &mtx2, 0.028f, 0, &radius2, NULL);
    D_tk03_B00004->props(obj2, 1, 0, 2, 1, 5, 1, 4, 1, 0);
    D_80025C78->unk6C(&D_tk03_B00048, 0x12, 7000, 8);
    D_80025BF4->props(D_tk03_B00048.unk4, 1, 4.0f, 2, 200.0f, 0);
    radius2 = 2780.0f;
    obj2 = D_tk03_B00004->create(0x11E, 0x12, &mtx2, 0.5f, 0, &radius2, &D_tk03_B00048);
    D_tk03_B00004->props(obj2, 1, 1, -1, 2, 1, 0);
    D_80025C78->unk6C(&D_tk03_B00050, 0x12, 7000, 8);
    D_80025BF4->props(D_tk03_B00050.unk4, 1, 4.0f, 2, 200.0f, 0);
    radius2 = 2780.0f;
    obj2 = D_tk03_B00004->create(0x11E, 0x13, &mtx2, 0.5f, 0, &radius2, &D_tk03_B00050);
    D_tk03_B00004->props(obj2, 1, 1, -1, 2, 1, 0);
    D_80025C78->unk6C(&D_tk03_B00058, 0x13, 7000, 8);
    D_80025BF4->props(D_tk03_B00058.unk4, 1, 50.0f, 2, 200.0f, 0);
    radius2 = 2780.0f;
    obj2 = D_tk03_B00004->create(0x121, 0x15, &mtx2, 0.5f, 0, &radius2, &D_tk03_B00058);
    D_tk03_B00004->props(obj2, 1, 1, -1, 2, 1, 0);
    D_80025C78->unkCC(&D_tk03_B00060);
    D_80025BFC->setIdentity(&mtx3);
    mtx3.m[3][0] = -787.699f;
    mtx3.m[3][1] = 880.809f;
    mtx3.m[3][2] = 193.48f;
    D_80025C78->unk6C(&D_tk03_B00060, 0x15, 7000, 8);
    D_80025BF4->props(D_tk03_B00060.unk4, 1, 0.0f, 2, 100.0f, 0);
    radius3 = 3075.0f;
    obj3 = D_tk03_B00004->create(0x134, 0x17, &mtx3, 0.5f, 0, &radius3, &D_tk03_B00060);
    D_tk03_B00004->props(obj3, 1, 2, -1, 4, 1, 0);
    uvFtAcquire('UVPX', 8);
    D_80025C90->unk04(1484.92f, 370.36f, 159.5f, 239.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(143.15f, 459.21f, 272.13f, 132.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(64.18f, 637.86f, 264.9f, 100.0f, 0.0f, 0.0f, -1.0f, 1.4f);
    D_80025C90->unk04(-309.64f, 752.18f, 296.55f, 163.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(-605.41f, 795.61f, 214.73f, 205.44f, 0.0f, 0.0f, -1.0f, 1.5f);
    D_80025C90->unk04(-795.48f, 202.24f, 315.15f, 40.0f, 0.0f, 0.0f, -1.0f, 1.57f);
    D_80025C90->unk04(-848.74f, 178.4f, 303.54f, 100.0f, 0.0f, 0.0f, -1.0f, 1.57f);
    D_80025C90->unk04(-772.23f, -226.74f, 329.86f, 160.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(-422.17f, -371.4f, 278.14f, 176.2f);
    D_80025C90->unk04(-223.69f, -461.58f, 260.32f, 84.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(164.57f, -461.7f, 241.44f, 237.8f, -0.207f, 0.959f, -0.1934f, 1.57f);
    D_80025C90->unk04(716.92f, -298.63f, 186.76f, 50.0f, 0.0f, 0.0f, -1.0f, 1.57f);
    D_80025C90->unk08(863.8f, 167.63f, 259.61f, 195.0f);
    D_80025C90->unk04(-1292.39f, -310.44f, 428.0f, 148.2f, 0.0f, 0.0f, 1.0f, 3.1415927f);
}

void func_tk03_0132C(void) {
}

void func_tk03_01334(void) {
    static s32 D_tk03_D00418 = 0;
    s32 i;
    s32 fx;

    if (D_tk03_D00418 == 0) {
        for (i = 0; i < D_80025CF0.unk24; i++) {
            if (D_80025CD4->unk0C(D_tk03_B00068, 0, i) != 0) {
                D_tk03_D00418 = 1;
                break;
            }
        }
        if (D_tk03_D00418 != 0) {
            fx = D_80025C70->unk08(8);
            D_80025C70->props(fx, 0x1010, -749.18f, 830.64f, 203.99f, 0x1015, -1, 0x1026, 1, 0);
            D_80025C70->unk28(fx);
            fx = D_80025C70->unk08(8);
            D_80025C70->props(fx, 0x1010, -730.0f, 863.9f, 216.1f, 0x1015, 1, 0x1026, 1, 0);
            D_80025C70->unk28(fx);
        }
    }
}

void func_tk03_01524(void) {
    static u32 D_tk03_D0041C[3] = { 0x8002D00B, 0x8002D016, 0x8002D019 };
    static Mtx4F D_tk03_D00428[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 385.33f, 308.91f, 246.99f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 823.41f, -326.73f, 180.97f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 566.97f, -626.37f, 210.18f, 1.0f } } },
    };
    static s32 D_tk03_B0006C;
    static s32 D_tk03_B00070[3];
    s32 i;
    RaceInterface *race;

    D_tk03_B00004->unk08();
    func_tk03_01334();
    if (D_tk03_B0006C == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk03_B0006C = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk03_B00070[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk03_B00070[i], 0x19F);
            D_80025BEC->unk24(D_tk03_B00070[i], 0, &D_tk03_D00428[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk03_B00070, D_tk03_D0041C);
        }
    }
}

struct {
    s32 unk0;
    void (*entry)(Track3Interface *);
} D_tk03_D004E8 = { 0x80000, func_tk03_00000 };

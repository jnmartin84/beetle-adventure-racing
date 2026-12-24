// track2.o: track 2 script (tk02)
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

// env.o object
typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ u8 type;
    /* 0x0D */ u8 unkD;
    /* 0x10 */ f32 unk10[19];
} EnvObject; // size = 0x5C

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
} Track2Interface;

typedef struct {
    u8 pad0[0x13];
    u8 unk13;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
} SceneData;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0xA4];
    /* 0x00A4 */ s32 unkA4; // current game mode
    /* 0x00A8 */ u8 padA8[0xEC - 0xA8];
    /* 0x00EC */ f32 unkEC;
    /* 0x00F0 */ u8 padF0[4];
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
    void *unk00[0x14 / 4];
    void (*unk14)(EnvObject *);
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
    void (*unk00)(void);
    void (*unk04)(void);
    s32 (*unk08)(s32);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*props)(s32 fx, ...);
} UpfxInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x50 / 4];
    void (*props)(s32, ...);
} EmitInterface;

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

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x44 / 4];
    void (*unk44)(f32, f32, f32, f32);
} GmgrInterface;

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

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *uvModuleGetLoaded(u32 tag);

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern ScenInterface *D_80025C84;  // scene.o
extern LghtInterface *D_80025C8C;  // light.o
extern RplyInterface *D_80025C90;  // replay.o
extern TdataInterface *D_80025CB0; // tdata.o
extern EnvInterface *D_80025CB8;   // env.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

EnvSound D_tk02_D00000[17] = {
    { 0x98, 0xFF, 0.8f, 0.5f, { 738.8f, -34.8f, 63.6f }, 40.0f, 80.0f, 0, 0 },
    { 0x98, 0xFF, 0.8f, 0.5f, { 122.0f, 486.7f, 97.0f }, 40.0f, 80.0f, 0, 0 },
    { 0x92, 0xFF, 0.8f, 0.5f, { 626.8f, -273.1f, 75.2f }, 20.0f, 40.0f, 0, 0 },
    { 0x92, 0xFF, 0.8f, 0.5f, { 764.9f, 299.8f, 94.8f }, 20.0f, 40.0f, 0, 0 },
    { 0x92, 0xFF, 0.8f, 0.5f, { -126.3f, 279.8f, 100.3f }, 20.0f, 40.0f, 0, 0 },
    { 0x90, 0xFF, 0.8f, 0.5f, { 294.4f, -38.8f, 88.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x90, 0xFF, 0.8f, 0.5f, { 282.8f, -22.7f, 90.0f }, 20.0f, 40.0f, 0, 0 },
    { 0x90, 0xFF, 0.8f, 0.5f, { 231.7f, -67.2f, 88.8f }, 20.0f, 40.0f, 0, 0 },
    { 0x91, 0xFF, 0.8f, 1.0f, { 463.5f, -46.5f, 82.7f }, 50.0f, 100.0f, 0, 0 },
    { 0x91, 0xFF, 0.8f, 1.0f, { 117.5f, -91.4f, 66.2f }, 40.0f, 75.0f, 0, 0 },
    { 0x93, 0xFF, 1.0f, 0.5f, { 115.2f, 299.8f, 123.0f }, 50.0f, 100.0f, 0, 0 },
    { 0x95, 0xFF, 0.8f, 1.0f, { 139.1f, 226.2f, 99.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x95, 0xFF, 0.8f, 1.0f, { 133.6f, 303.3f, 88.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x95, 0xFF, 0.8f, 1.0f, { 158.2f, 326.5f, 89.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x94, 0xFF, 0.9f, 0.5f, { 171.7f, 331.9f, 90.4f }, 25.0f, 50.0f, 0, 0 },
    { 0x96, 0xFF, 0.6f, 1.0f, { 411.2f, 374.6f, 104.1f }, 40.0f, 80.0f, 0, 0 },
    { 0x9E, 0xFF, 1.0f, 1.0f, { -735.0f, 92.5f, 82.6f }, 200.0f, 400.0f, 0, 0 },
};

EnvObject D_tk02_D002A8 = {
    { 1052.41f, 306.06f, 360.14f }, 2, 0,
    { 120.0f, 0.0f, 0.91f, 0.74f, 0.74f, 300.0f, 300.0f, 0.09f, 0.09f, 0.14f, 0.09f, 0.09f, 0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f },
};

EnvObject D_tk02_D00304 = {
    { 838.19f, -64.7f, 225.0f }, 2, 0,
    { 120.0f, 0.0f, 0.91f, 0.74f, 0.74f, 300.0f, 300.0f, 0.09f, 0.09f, 0.14f, 0.09f, 0.09f, 0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f },
};

EnvObject D_tk02_D00360 = {
    { 609.63f, -366.57f, 236.0f }, 2, 0,
    { 120.0f, 0.0f, 0.91f, 0.74f, 0.74f, 300.0f, 300.0f, 0.09f, 0.09f, 0.14f, 0.09f, 0.09f, 0.14f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f },
};

EnvObject D_tk02_D003BC = {
    { 356.88f, -0.74f, 269.0f }, 2, 0,
    { 90.0f, 0.0f, 0.76f, 0.96f, 0.96f, 300.0f, 300.0f, 0.08f, 0.0f, 0.23f, 0.08f, 0.0f, 0.23f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f },
};

f32 D_tk02_D00418[4] = { 55.4f, 240.8f, 121.7f, 18.5f };

f32 D_tk02_D00428[4] = { 500.77f, 387.0f, 121.82f, 11.0f };

Shortcut D_tk02_D00438[2] = {
    { 511.4f, -66.7f, 50.0f, 5600.0f, 6300.0f, 6400.0f, NULL },
    { 511.4f, -66.7f, 50.0f, 5600.0f, 6300.0f, 6400.0f, NULL },
};

Mtx4F D_tk02_D00470 = {
    { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -704.304f, 139.317f, 71.016f, 1.0f } },
};

Mtx4F D_tk02_D004B0 = {
    { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -690.244f, 123.719f, 70.073f, 1.0f } },
};

u32 D_tk02_D004F0[3] = { 0x8002D014, 0x8002D00C, 0x8002D013 };

Mtx4F D_tk02_D004FC[3] = {
    { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -386.02f, -456.01f, 103.3f, 1.0f } } },
    { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 115.93f, 302.04f, 128.7f, 1.0f } } },
    { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -339.51f, 364.26f, 90.94f, 1.0f } } },
};

static s32 D_tk02_B00000;
static TrigInterface *D_tk02_B00004;
static SoundHandle D_tk02_B00008;
static SoundHandle D_tk02_B00010;


void func_tk02_00000(Track2Interface *iface);
void func_tk02_00B28(void);
void func_tk02_00B68(void);
void func_tk02_00B70(void);

// The shortcut loops: the second loop's `D_tk02_D00438 + i` (not `&D_tk02_D00438[i]`) keeps the
// first loop's pointer induction variable separate from the second's, so it takes a caller-saved
// register as in the ROM; the third trigger's result is named (trig3), which removes the two frame
// words a nested call `props(create(...))` claims.
void func_tk02_00000(Track2Interface *iface) {
    s32 vol0;
    s32 vol1;
    s32 vol2;
    s32 i;
    Mtx4F mtx1;
    s32 fx1;
    s32 trig1;
    Mtx4F mtx2;
    s32 fx2;
    s32 trig2;
    Mtx4F mtx3;
    s32 trig3;
    f32 radius;

    func_800019A8(iface);
    iface->f0 = func_tk02_00B68;
    iface->f1 = func_tk02_00B70;
    D_80025CB0 = func_80003520('tdta');
    D_tk02_B00004 = func_80003520('trig');
    D_80025CD4 = func_80003520('volt');
    uvFtAcquire('UVPX', 5);
    uvFtAcquire('UVPX', 2);
    D_80025CB0->unk04(4);
    vol0 = D_80025CD4->create(0x23);
    vol1 = D_80025CD4->create(0x24);
    vol2 = D_80025CD4->create(0x25);
    D_80025C84->unk2C->unk13 = 3;
    D_80025C84->unk2C->unk14 = 5747.0f;
    D_80025C84->unk2C->unk18 = 11000.0f;
    D_80025C84->unk2C->unk1C = 14310.0f;
    D_80025CF0.unkEC = 14310.0f;
    D_80025BFC->setIdentity(&D_80025CF0.unkF4);
    D_80025CF0.unkF4.m[3][0] = -208.29f;
    D_80025CF0.unkF4.m[3][1] = -416.0f;
    D_80025CF0.unkF4.m[3][2] = 94.38f;
    D_80025CF0.unk134 = 1.65f;
    if (D_80025CF0.unkA4 != 10) {
        D_80025CB0->unk24();
    }
    for (i = 0; i < 2; i++) {
        D_tk02_D00438[i].minDist += i * 5245;
        D_tk02_D00438[i].maxDist += i * 5245;
        D_tk02_D00438[i].target += i * 5245;
    }
    for (i = 0; i < 2; i++) {
        D_80025CB0->addShortcut(D_tk02_D00438 + i);
    }
    D_80025C8C->unk14(vol0, 0.25f, 0.25f, 0.4f, 0.2f, 0.2f, 1.0f, 0.0f, 0.0f, 0.1f);
    D_80025C8C->unk14(vol1, 0.8f, 0.25f, 0.25f, 1.0f, 0.2f, 0.02f, 0.0f, 0.0f, 0.1f);
    D_80025C8C->unk14(vol2, 0.25f, 0.25f, 0.25f, 0.5f, 0.47f, 0.2f, 0.0f, 0.0f, 1.0f);
    D_80025CB8->unk14(&D_tk02_D002A8);
    D_80025CB8->unk14(&D_tk02_D00304);
    D_80025CB8->unk14(&D_tk02_D00360);
    D_80025CB8->unk14(&D_tk02_D003BC);
    D_80025C78->unkCC(&D_tk02_B00008);
    D_80025C78->unk6C(&D_tk02_B00008, 0xBE, 7000, 8);
    D_80025BFC->setIdentity(&mtx1);
    mtx1.m[3][0] = 72.6f;
    mtx1.m[3][1] = 257.7f;
    mtx1.m[3][2] = 122.5f;
    fx1 = D_80025C70->unk08(5);
    D_80025C70->props(fx1, 0x1010, 142.28f, 329.91f, 124.03f, 0);
    trig1 = D_tk02_B00004->create(0xF2, 0xF, &mtx1, 0.5f, 1, D_tk02_D00418, &D_tk02_B00008);
    D_tk02_B00004->props(trig1, 1, 0, 4, 1, 7, fx1, 0.0f, 0);
    D_80025C78->unkCC(&D_tk02_B00010);
    D_80025C78->unk6C(&D_tk02_B00010, 0xC3, 7000, 0x18);
    D_80025BF4->props(D_tk02_B00010.unk4, 1, 0.0f, 2, 250.0f, 0);
    fx2 = D_80025C70->unk08(2);
    D_80025C70->props(fx2, 0x1010, 585.1f, 430.08f, 117.95f, 0x1028, func_tk02_00B28, 0, 0);
    D_80025BFC->setIdentity(&mtx2);
    trig2 = D_tk02_B00004->create(0xEF, 0xE, &mtx2, 0.3f, 1, D_tk02_D00428, &D_tk02_B00010);
    D_tk02_B00004->props(trig2, 1, 0, 2, 1, 4, 1, 6, 1, 7, fx2, 0.3232f, 0);
    radius = 350.0f;
    D_80025BFC->setIdentity(&mtx3);
    trig3 = D_tk02_B00004->create(0xF0, 0xD, &mtx3, 0.3f, 0, &radius, NULL);
    D_tk02_B00004->props(trig3, 1, 1, -1, 2, 1, 4, 1, 0);
    D_80025CC8->init(17, D_tk02_D00000);
    D_tk02_B00004->unk18(&D_tk02_D00470, &D_tk02_D00470, 13800.0f, 0x17B, 0);
    D_tk02_B00004->unk18(&D_tk02_D004B0, &D_tk02_D004B0, 13800.0f, 0x17C, 1);
    D_80025C90->unk04(855.75f, -19.62f, 92.54f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(717.86f, -94.28f, 82.46f, 100.0f);
    D_80025C90->unk08(107.87f, -284.11f, 78.36f, 120.0f);
    D_80025C90->unk04(-133.67f, -430.74f, 79.65f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(-350.1f, -410.45f, 184.8f, 60.0f);
    D_80025C90->unk08(-429.55f, -426.34f, 184.8f, 60.0f);
    D_80025C90->unk08(-424.66f, -398.63f, 184.8f, 60.0f);
    D_80025C90->unk08(-384.72f, -409.62f, 184.8f, 60.0f);
    D_80025C90->unk08(-310.53f, -409.77f, 184.8f, 60.0f);
    D_80025C90->unk08(-763.6f, -8.54f, 93.81f, 105.0f);
    D_80025C90->unk04(-393.71f, 394.03f, 75.43f, 125.67f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(572.9f, 383.12f, 105.7f, 184.0f);
    D_80025C90->unk04(550.44f, -4.8f, 98.0f, 107.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(-58.95f, 633.0f, 85.8f, 160.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
}

void func_tk02_00B28(void) {
    D_80025C08->unk44(1.0f, 1.0f, 0.8f, 1.0f);
}

void func_tk02_00B68(void) {
}

void func_tk02_00B70(void) {
    static s32 D_tk02_B00018;
    static s32 D_tk02_B00020[3];
    s32 i;
    RaceInterface *race;

    D_tk02_B00004->unk08();
    if (D_tk02_B00018 == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk02_B00018 = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk02_B00020[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk02_B00020[i], 0x19F);
            D_80025BEC->unk24(D_tk02_B00020[i], 0, &D_tk02_D004FC[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk02_B00020, D_tk02_D004F0);
        }
    }
}

struct {
    s32 unk0;
    void (*entry)(Track2Interface *);
    s32 unk8;
    s32 unkC;
} D_tk02_D005BC = { 0x80000, func_tk02_00000, 0, 0 };

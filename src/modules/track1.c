// track1.o: track 1 script (tk01)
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

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track1Interface;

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
    void *unk28[(0x64 - 0x28) / 4];
    void (*unk64)(f32, f32);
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
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *mtx, f32 angle, s32 axis);
} FmtxInterface;

// interface table of light.o (lght)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32, f32, f32, f32, f32, f32, f32, f32, f32, f32);
} LghtInterface;

// interface table of env.o (envm)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, f32);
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
    void *unk28[(0x38 - 0x28) / 4];
    void (*unk38)(s32 obj, s32);
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x4C / 4];
    void (*unk4C)(s32 model, s32 (*cb)(void *, s32, s32, s32 *));
} ModlInterface;

// interface table of flag.o (flag)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(Vec3F pos, f32, f32, s32, s32, f32, f32, f32, s32, s32, s32);
} FlagInterface;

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
extern ModlInterface *D_80025C10;  // uvmodel_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern ScenInterface *D_80025C84;  // scene.o
extern LghtInterface *D_80025C8C;  // light.o
extern RplyInterface *D_80025C90;  // replay.o
extern TdataInterface *D_80025CB0; // tdata.o
extern EnvInterface *D_80025CB8;   // env.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern FlagInterface *D_80025CCC;  // flag.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

EnvSound D_tk01_D00000[8] = {
    { 0x1B, 0xFF, 0.4f, 0.5f, { -310.0f, -608.4f, 58.2f }, 25.0f, 50.0f, 0, 0 },
    { 0x00, 0xFF, 0.75f, 0.5f, { -80.0f, -222.0f, 65.0f }, 100.0f, 300.0f, 0, 0 },
    { 0x00, 0xFF, 0.8f, 0.5f, { -141.0f, 579.0f, 232.0f }, 50.0f, 200.0f, 0, 0 },
    { 0x01, 0xFF, 0.8f, 0.5f, { -109.0f, 377.0f, 208.0f }, 50.0f, 200.0f, 0, 0 },
    { 0x64, 0xFF, 0.9f, 1.0f, { 266.9f, -397.6f, 12.4f }, 25.0f, 40.0f, 0, 0 },
    { 0x64, 0xFF, 0.9f, 0.89f, { 273.3f, -418.1f, 12.4f }, 25.0f, 40.0f, 0, 0 },
    { 0x64, 0xFF, 0.9f, 0.95f, { 332.8f, -401.6f, 12.4f }, 25.0f, 40.0f, 0, 0 },
    { 0x64, 0xFF, 0.9f, 0.99f, { 326.4f, -380.8f, 12.4f }, 25.0f, 40.0f, 0, 0 },
};

static s32 D_tk01_B00000;
static TrigInterface *D_tk01_B00004;
static SoundHandle D_tk01_B00008;
static SoundHandle D_tk01_B00010;
static s32 D_tk01_B00018;

void func_tk01_00000(Track1Interface *iface);
void func_tk01_00BD8(void);
void func_tk01_00BE0(void);
s32 func_tk01_00D18(void *obj, s32 arg1, s32 arg2, s32 *arg3);

// The track script. The locals after the table stores live in an inner block: the ids aggregate is
// copied after the stores, and `i` (outer block) takes the frame's top word. IDO's assembler
// breaks scheduling ties by source line: the ids copy interleaves with the table stores as in the
// ROM only when it carries the last store's line (the first #line); the second #line restores the
// real numbering.
void func_tk01_00000(Track1Interface *iface) {
    s32 i;
    static Mtx4F D_tk01_D0015C = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -1171.1466f, 50.07536f, 73.39786f, 1.0f } },
    };
    static Mtx4F D_tk01_D0019C = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -1137.7678f, 19.54727f, 69.62128f, 1.0f } },
    };
    static Mtx4F D_tk01_D001DC = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -408.6f, 489.6f, 182.0f, 1.0f } },
    };

    uvFtSetCurrent(iface);
    iface->f0 = func_tk01_00BD8;
    iface->f1 = func_tk01_00BE0;
    {
        s32 vols[4];
#line 226
        s32 ids[4] = { 1, 2, 0, 3 };
#line 232
        Mtx4F mtx;
        s32 obj;
        f32 radius;

        D_80025CB0 = uvModuleGet('tdta');
        D_tk01_B00004 = uvModuleGet('trig');
        D_80025CD4 = uvModuleGet('volt');
        for (i = 0; i < 4; i++) {
            vols[i] = D_80025CD4->create(ids[i]);
        }
        D_80025C84->unk2C->unk13 = 3;
        D_80025C84->unk2C->unk14 = 7590.0f;
        D_80025C84->unk2C->unk18 = 14240.0f;
        D_80025C84->unk2C->unk1C = 20350.0f;
        D_80025CF0.unkEC = 20350.0f;
        D_80025BFC->setIdentity(&D_80025CF0.unkF4);
        D_80025CF0.unkF4.m[3][0] = -69.67f;
        D_80025CF0.unkF4.m[3][1] = -343.82f;
        D_80025CF0.unkF4.m[3][2] = 28.64f;
        D_80025CF0.unk134 = 0.74f;
        D_80025CB0->unk04(3);
        D_80025CB0->unk64(0.0f, 10.0f);
        for (i = 0; i < 3; i++) {
            D_80025CB0->unk64(i * 6634 + 1925.0f, i * 6634 + 1995.0f);
        }
        if (D_80025CF0.unkA4 != 10) {
            D_80025CB0->unk24();
        }
        D_tk01_B00004->unk18(&D_tk01_D0015C, &D_tk01_D0015C, 18630.0f, 0x9C, 0);
        D_tk01_B00004->unk18(&D_tk01_D0019C, &D_tk01_D0019C, 18630.0f, 0x9D, 1);
        D_80025CB8->unk04(vols[0], 450.0f);
        D_80025CB8->unk04(vols[1], 500.0f);
        D_80025C8C->unk14(vols[2], 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[3], 0.25f, 0.25f, 0.25f, 0.47f, 0.47f, 0.6f, 0.0f, 0.0f, 1.0f);
        D_80025CC8->init(8, D_tk01_D00000);
        D_tk01_B00018 = D_80025BEC->unk3C();
        uvFtAcquire('UVMD', 0x87);
        D_80025BEC->unk14(D_tk01_B00018, 0x87);
        D_80025BEC->unk24(D_tk01_B00018, 0, &D_tk01_D001DC);
        uvFtAcquire('UVMD', 0x8A);
        D_80025C10->unk4C(0x8A, func_tk01_00D18);
        radius = 0.0f;
        D_80025BFC->setIdentity(&mtx);
        D_80025BFC->rotate(&mtx, -1.64061f, 'z');
        mtx.m[3][0] = 383.8548f;
        mtx.m[3][1] = -300.52805f;
        mtx.m[3][2] = 12.07308f;
        D_80025C78->unkCC(&D_tk01_B00008);
        D_80025C78->unk6C(&D_tk01_B00008, 0x24, 7000, 8);
        D_80025BF4->props(D_tk01_B00008.unk4, 1, 0.0f, 2, 80.0f, 0);
        radius = 1643.0f;
        obj = D_tk01_B00004->create(0x76, 2, &mtx, 0.057f, 0, &radius, &D_tk01_B00008);
        D_tk01_B00004->props(obj, 1, 2, -1, 4, 1, 0);
        D_80025BFC->setIdentity(&mtx);
        mtx.m[3][0] = -305.78f;
        mtx.m[3][1] = -634.97f;
        mtx.m[3][2] = 65.35f;
        D_80025C78->unkCC(&D_tk01_B00010);
        D_80025C78->unk6C(&D_tk01_B00010, 0x8F, 7000, 8);
        D_80025BF4->props(D_tk01_B00010.unk4, 1, 0.0f, 2, 80.0f, 0);
        radius = 722.0f;
        obj = D_tk01_B00004->create(0xA9, 3, &mtx, 0.057f, 0, &radius, &D_tk01_B00010);
        D_tk01_B00004->props(obj, 1, 1, -1, 4, 1, 0);
        D_80025BFC->setIdentity(&mtx);
        radius = 10.0f;
        obj = D_tk01_B00004->create(0x6E, 0, &mtx, 0.125f, 0, &radius, NULL);
        D_tk01_B00004->props(obj, 1, 0, 2, 1, 4, 1, 0);
        radius = 10.0f;
        obj = D_tk01_B00004->create(0x6F, 1, &mtx, 0.125f, 0, &radius, NULL);
        D_tk01_B00004->props(obj, 1, 0, 2, 1, 4, 1, 0);
        {
            Vec3F pos = { -302.41f, -613.76f, 74.33f };

            D_80025CCC = uvModuleGet('flag');
            D_80025CCC->unk04(pos, 5.0f, 3.5f, 5, 4, 1.0f, 1.0f, 1.0f, 1, 1, 0x206);
        }
        D_80025C90->unk04(-481.04f, -1205.83f, 30.8f, 107.4f, -0.4015f, 0.9152f, -0.0349f, 1.57f);
        D_80025C90->unk04(-339.13f, -594.26f, 62.15f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
        D_80025C90->unk04(-8.71f, -189.14f, 63.26f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
        D_80025C90->unk04(279.0f, -345.29f, 30.25f, 60.75f, -0.2855f, 0.941f, -0.1815f, 0.886f);
        D_80025C90->unk04(723.15f, 2.3f, 94.56f, 130.0f, 0.9818f, 0.0067f, -0.1899f, 1.57f);
        D_80025C90->unk04(867.75f, 586.83f, 164.0f, 137.0f, -0.9264f, 0.3171f, -0.2028f, 1.57f);
        D_80025C90->unk04(303.5f, 757.2f, 235.77f, 128.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
        D_80025C90->unk04(-125.65f, 522.81f, 287.0f, 71.0f, -0.2052f, 0.8524f, -0.481f, 1.57f);
        D_80025C90->unk04(-282.05f, 421.0f, 197.6f, 157.0f, -0.3824f, -0.9199f, -0.0871f, 1.57f);
        D_80025C90->unk08(-756.0f, 367.67f, 157.04f, 119.0f);
        D_80025C90->unk04(-1433.41f, 598.0f, 115.54f, 78.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    }
}

void func_tk01_00BD8(void) {
}

void func_tk01_00BE0(void) {
    static u32 D_tk01_D0021C[3] = { 0x8002D015, 0x8002D00E, 0x8002D010 };
    static Mtx4F D_tk01_D00228[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 347.64f, -324.31f, 12.0f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 825.92f, 821.73f, 176.13f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 292.92f, 725.31f, 211.69f, 1.0f } } },
    };
    static s32 D_tk01_B0001C;
    static s32 D_tk01_B00020[3];
    s32 i;
    RaceInterface *race;

    D_tk01_B00004->unk08();
    if (D_tk01_B0001C == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk01_B0001C = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk01_B00020[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk01_B00020[i], 0x19F);
            D_80025BEC->unk24(D_tk01_B00020[i], 0, &D_tk01_D00228[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk01_B00020, D_tk01_D0021C);
        }
    }
}

s32 func_tk01_00D18(void *obj, s32 arg1, s32 arg2, s32 *arg3) {
    D_80025BEC->unk38(D_tk01_B00018, 2);
    return 0;
}

struct {
    s32 unk0;
    void (*entry)(Track1Interface *);
} D_tk01_D002E8 = { 0x80000, func_tk01_00000 };

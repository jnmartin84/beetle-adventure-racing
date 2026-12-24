// track5.o: track 5 script (tk05)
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

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track5Interface;

// a triggered animation (triganim.o), fields used here
typedef struct {
    /* 0x00 */ s32 dobj;
} TrigObject;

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
    void *addShortcut;
    void (*addWarp)(f32 min, f32 max);
} TdataInterface;

// interface table of triganim.o (trig)
typedef struct {
    void (*unk00)(void);
    TrigObject *(*create)(s32, s32, Mtx4F *, f32, s32, void *, SoundHandle *);
    void (*unk08)(void);
    void (*props)(TrigObject *, ...);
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
    void *addZone;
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
    void *unk28;
    void (*unk2C)(s32 obj, s32 flags);
    void *unk30;
    s32 (*unk34)(s32 obj);
    void *unk38;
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
extern EnvInterface *D_80025CB8;   // env.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

EnvSound D_tk05_D00000[94] = {
    { 0x5A, 0xFF, 1.0f, 0.5f, { -979.1f, -90.0f, 25.3f }, 100.0f, 190.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -858.2f, 160.3f, 40.0f }, 10.0f, 20.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -863.1f, 128.8f, 36.5f }, 10.0f, 20.0f, 0, 0 },
    { 0x5A, 0xFF, 1.0f, 0.5f, { -709.5f, 254.6f, 56.8f }, 100.0f, 200.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -702.5f, 348.9f, 45.9f }, 10.0f, 20.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -712.2f, 336.4f, 46.7f }, 10.0f, 20.0f, 0, 0 },
    { 0x5A, 0xFF, 1.0f, 0.5f, { -440.0f, 599.3f, 88.2f }, 100.0f, 200.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -577.4f, 490.5f, 72.7f }, 10.0f, 20.0f, 0, 0 },
    { 0x85, 0xFF, 0.8f, 1.0f, { -570.5f, 486.8f, 75.1f }, 10.0f, 20.0f, 0, 0 },
    { 0x55, 0xFF, 0.8f, 2.0f, { -743.5f, -139.0f, 36.2f }, 100.0f, 200.0f, 0, 0 },
    { 0x5C, 0xFF, 0.8f, 0.5f, { -368.2f, 57.5f, 45.8f }, 30.0f, 60.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { -264.4f, 374.6f, 100.1f }, 100.0f, 200.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { -380.326f, 76.015f, 39.833f }, 100.0f, 300.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1210.6f, 139.9f, 13.1f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1144.4f, 49.2f, 24.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1156.7f, 84.5f, 19.8f }, 25.0f, 50.0f, 0, 0 },
    { 0x50, 0xFF, 0.9f, 0.5f, { 1236.0f, -144.8f, 30.2f }, 50.0f, 100.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1258.8f, -148.2f, 33.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1265.2f, -227.0f, 34.1f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1242.5f, -322.1f, 35.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1287.3f, -198.3f, 33.1f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1072.2f, -337.2f, 11.8f }, 25.0f, 50.0f, 0, 0 },
    { 0x89, 0xFF, 0.8f, 0.5f, { 1056.2f, -392.3f, 14.1f }, 55.0f, 75.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1003.0f, -370.8f, 18.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1007.0f, -446.9f, 17.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 974.6f, -457.8f, 21.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 921.2f, -457.9f, 21.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 886.4f, -470.6f, 25.5f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 867.8f, -503.9f, 25.6f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 875.4f, -540.6f, 20.6f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 940.4f, -598.5f, 10.5f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 961.1f, -615.3f, 9.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x89, 0xFF, 0.9f, 0.5f, { 938.5f, -570.2f, 15.4f }, 60.0f, 75.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 952.1f, -526.3f, 25.6f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 966.8f, -499.7f, 24.6f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 985.5f, -498.5f, 22.4f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 984.3f, -471.7f, 21.1f }, 25.0f, 50.0f, 0, 0 },
    { 0x50, 0xFF, 0.9f, 0.5f, { 1293.3f, 74.5f, 55.0f }, 50.0f, 100.0f, 0, 0 },
    { 0x50, 0xFF, 0.9f, 0.5f, { 1285.3f, -119.5f, 34.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x50, 0xFF, 0.9f, 0.5f, { 1038.5f, -401.7f, 15.3f }, 50.0f, 100.0f, 0, 0 },
    { 0x50, 0xFF, 0.9f, 0.5f, { 982.9f, -496.9f, 22.6f }, 50.0f, 100.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1308.5f, 55.7f, 54.2f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1316.6f, -3.2f, 47.7f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 999.1f, -677.1f, 19.8f }, 25.0f, 50.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1074.6f, -628.4f, 26.8f }, 50.0f, 100.0f, 0, 0 },
    { 0x4F, 0xFF, 0.8f, 0.5f, { 1188.3f, -557.7f, 12.1f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1208.2f, -583.8f, 13.0f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1067.2f, -704.9f, 15.0f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1096.7f, -670.7f, 26.8f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1059.3f, -654.3f, 22.6f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1117.8f, -608.4f, 22.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1150.1f, -622.7f, 24.8f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1187.5f, -582.4f, 19.7f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1232.7f, -585.7f, 23.7f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1226.1f, -589.7f, 21.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1206.3f, -572.7f, 19.1f }, 25.0f, 50.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1198.2f, -547.8f, 15.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1218.7f, -560.2f, 13.8f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1259.7f, -552.3f, 13.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1278.6f, -565.3f, 13.2f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1313.4f, -560.6f, 18.6f }, 50.0f, 100.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 1368.9f, -604.9f, 23.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x00, 0xFF, 0.8f, 0.5f, { -234.3f, -664.3f, 29.5f }, 50.0f, 100.0f, 0, 0 },
    { 0x01, 0xFF, 0.8f, 0.5f, { -289.6f, -669.7f, 12.0f }, 25.0f, 50.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { 511.9f, 657.2f, 6.2f }, 50.0f, 100.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { 408.2f, -742.8f, 7.8f }, 50.0f, 100.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { -101.2f, -739.3f, 14.8f }, 100.0f, 200.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { -707.7f, -571.6f, 32.6f }, 100.0f, 200.0f, 0, 0 },
    { 0x5F, 0xFF, 0.8f, 0.5f, { -990.6f, -264.4f, 23.4f }, 100.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.35f, { -1242.6f, 18.4f, 1.2f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.3f, { -1443.8f, -25.2f, 0.7f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.31f, { -1518.9f, -336.8f, 0.4f }, 250.0f, 300.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.37f, { -1359.8f, -534.3f, 0.7f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 320.4f, 900.6f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.35f, { 583.3f, 765.7f, 0.4f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.37f, { 480.5f, 846.1f, 0.4f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 603.1f, 604.4f, 0.4f }, 250.0f, 300.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.35f, { 815.8f, 614.3f, 0.4f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.25f, { 946.7f, 643.7f, 0.4f }, 150.0f, 200.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 1493.9f, -557.1f, 2.3f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 1501.6f, -651.3f, 1.7f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 1430.5f, -727.2f, 2.3f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 1200.0f, -827.2f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 771.8f, -718.3f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 778.9f, -898.0f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 673.8f, -912.1f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 544.2f, -783.5f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { 415.1f, -844.5f, 0.7f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.5f, { 192.4f, -855.7f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { -28.5f, -807.4f, 0.9f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { -269.2f, -795.2f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.4f, 0.5f, { -567.3f, -865.6f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.5f, { -718.3f, -820.6f, 0.4f }, 50.0f, 100.0f, 0, 0 },
    { 0x67, 0xFF, 0.6f, 0.5f, { -839.7f, -790.7f, 0.4f }, 50.0f, 100.0f, 0, 0 },
};

static s32 D_tk05_B00000;
static TrigInterface *D_tk05_B00004;
static SoundHandle D_tk05_B00008;
static SoundHandle D_tk05_B00010;
static SoundHandle D_tk05_B00018;
static SoundHandle D_tk05_B00020;
static SoundHandle D_tk05_B00028;
static SoundHandle D_tk05_B00030;
static SoundHandle D_tk05_B00038;
static SoundHandle D_tk05_B00040;
static SoundHandle D_tk05_B00048;

void func_tk05_00000(Track5Interface *iface);
void func_tk05_01884(void);
void func_tk05_0188C(void);

void func_tk05_00000(Track5Interface *iface) {
    s32 i;
    s32 fx2;
    s32 vol0;
    s32 vol1;
    s32 vol2;
    s32 vol3;
    s32 vol4;
    Mtx4F mtx;
    TrigObject *obj;
    f32 radius;
    Mtx4F mtx2;
    TrigObject *obj2;
    f32 radius2;
    s32 fx;
    s32 flags; // the first flag update goes through a local, the second is a nested call (frame temporaries' order)
    static EnvOut D_tk05_D00EB0 = { 2, { 0.65f, 0.65f, 0.65f, 0.27f, 0.0f, 300.0f, 0.45f } };
    static EnvOut D_tk05_D00ED0 = { 2, { 0.65f, 0.65f, 0.65f, 0.27f, 0.8f, 300.0f, 0.45f } };
    static Sphere D_tk05_D00EF0 = { { 893.84f, -743.37f, 12.39f }, { 0.99f, 0.03f, 0.16f }, 30.0f, 1 };
    static f32 D_tk05_D00F10[4] = { -675.207f, -763.235f, 12.457f, 8.0f };
    static f32 D_tk05_D00F20[4] = { -709.187f, -752.706f, 13.249f, 8.0f };
    static f32 D_tk05_D00F30[4] = { -657.866f, -768.154f, 9.415f, 8.0f };
    static Mtx4F D_tk05_D00F40 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 877.3f, -687.059f, 6.75f, 1.0f } },
    };
    static Mtx4F D_tk05_D00F80 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 869.31665f, -672.482f, 6.72685f, 1.0f } },
    };

    uvFtSetCurrent(iface);
    iface->f0 = func_tk05_01884;
    iface->f1 = func_tk05_0188C;
    D_80025CB0 = uvModuleGet('tdta');
    D_tk05_B00004 = uvModuleGet('trig');
    D_80025CD4 = uvModuleGet('volt');
    D_80025CB0->unk04(5);
    vol0 = D_80025CD4->create(0xE);
    vol1 = D_80025CD4->create(0x10);
    vol2 = D_80025CD4->create(0x11);
    vol3 = D_80025CD4->create(0xF);
    vol4 = D_80025CD4->create(0x22);
    D_80025C84->unk2C->unk13 = 3;
    D_80025C84->unk2C->unk14 = 9166.0f;
    D_80025C84->unk2C->unk18 = 17449.0f;
    D_80025C84->unk2C->unk1C = 23745.0f;
    D_80025CF0.unkEC = 23745.2f;
    D_80025BFC->setIdentity(&D_80025CF0.unkF4);
    D_80025CF0.unkF4.m[3][0] = 82.38f;
    D_80025CF0.unkF4.m[3][1] = -787.08f;
    D_80025CF0.unkF4.m[3][2] = 21.38f;
    D_80025CF0.unk134 = 0.29f;
    uvFtAcquire('UVPX', 0);
    D_80025C8C->unk14(vol0, 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    D_80025C8C->unk14(vol1, 0.25f, 0.25f, 0.25f, 0.47f, 0.47f, 0.6f, -2.0f, -2.0f, 1.0f);
    D_80025C8C->unk14(vol2, 0.25f, 0.25f, 0.25f, 0.5f, 0.47f, 0.2f, 1.0f, 1.0f, 1.0f);
    D_80025CB8->addVolByte(vol3, 2);
    D_80025CB8->addVolFloat(vol4, 500.0f);
    for (i = 0; i < D_80025C84->unk2C->unk13; i++) {
        D_80025CB0->addWarp(i * 8283 + 7880.0f, i * 8283 + 7935.0f);
        D_80025CB0->addWarp(i * 8283 + 4995.0f, i * 8283 + 5025.0f);
    }
    D_80025CB0->addWarp(23300.0f, 23400.0f);
    D_80025CB0->addWarp(23530.0f, 23580.0f);
    if (D_80025CF0.unkA4 != 10) {
        D_80025CB0->unk24();
    }
    D_80025CC8->init(94, D_tk05_D00000);
    D_80025CB8->addSwitch(&D_tk05_D00EF0, &D_tk05_D00ED0, &D_tk05_D00EB0, 0);
    D_80025BFC->setIdentity(&mtx);
    D_80025C78->unkCC(&D_tk05_B00008);
    D_80025C78->unkCC(&D_tk05_B00010);
    D_80025C78->unkCC(&D_tk05_B00018);
    D_80025C78->unk6C(&D_tk05_B00008, 0x4E, 7000, 0x38);
    D_80025BF4->props(D_tk05_B00008.unk4, 1, 150.0f, 2, 250.0f, 0);
    D_80025C78->unk6C(&D_tk05_B00010, 0x4E, 7000, 0x38);
    D_80025BF4->props(D_tk05_B00010.unk4, 1, 150.0f, 2, 250.0f, 0);
    D_80025C78->unk6C(&D_tk05_B00018, 0x4E, 7000, 0x38);
    D_80025BF4->props(D_tk05_B00018.unk4, 1, 150.0f, 2, 250.0f, 0);
    radius = 1365.0f;
    obj = D_tk05_B00004->create(0xDF, 0xA, &mtx, 0.2f, 0, &radius, &D_tk05_B00008);
    D_tk05_B00004->props(obj, 1, 0, 2, 1, 5, 1, 0);
    radius = 18200.0f;
    obj = D_tk05_B00004->create(0xDF, 0xB, &mtx, 0.2f, 0, &radius, &D_tk05_B00010);
    D_tk05_B00004->props(obj, 1, 0, 2, 1, 5, 1, 0);
    radius = 10130.0f;
    obj = D_tk05_B00004->create(0xDF, 0xC, &mtx, 0.2f, 0, &radius, &D_tk05_B00018);
    D_tk05_B00004->props(obj, 1, 0, 2, 1, 5, 1, 0);
    D_80025BFC->setIdentity(&mtx2);
    D_80025C78->unkCC(&D_tk05_B00020);
    D_80025C78->unkCC(&D_tk05_B00028);
    D_80025C78->unkCC(&D_tk05_B00030);
    D_80025C78->unkCC(&D_tk05_B00038);
    D_80025C78->unkCC(&D_tk05_B00040);
    D_80025C78->unkCC(&D_tk05_B00048);
    D_80025C78->unk6C(&D_tk05_B00020, 0x51, 7000, 8);
    D_80025BF4->props(D_tk05_B00020.unk4, 1, 0.0f, 2, 250.0f, 0);
    radius2 = 2670.0f;
    obj2 = D_tk05_B00004->create(0xDE, 8, &mtx2, 0.065f, 0, &radius2, &D_tk05_B00020);
    D_tk05_B00004->props(obj2, 1, 0, 2, 1, 0);
    flags = D_80025BEC->unk34(obj2->dobj);
    D_80025BEC->unk2C(obj2->dobj, flags & ~1);
    D_80025C78->unk6C(&D_tk05_B00028, 0x51, 7000, 8);
    D_80025BF4->props(D_tk05_B00028.unk4, 1, 0.0f, 2, 250.0f, 0);
    radius2 = 11980.0f;
    obj2 = D_tk05_B00004->create(0xDE, 9, &mtx2, 0.05f, 0, &radius2, &D_tk05_B00028);
    D_tk05_B00004->props(obj2, 1, 0, 2, 1, 0);
    D_80025BEC->unk2C(obj2->dobj, D_80025BEC->unk34(obj2->dobj) & ~1);
    D_80025C78->unk6C(&D_tk05_B00030, 0x5B, 7000, 0x18);
    D_80025BF4->props(D_tk05_B00030.unk4, 1, 0.0f, 2, 250.0f, 0);
    D_80025BFC->setIdentity(&mtx2);
    mtx2.m[3][0] = -689.63f;
    mtx2.m[3][1] = -742.17f;
    mtx2.m[3][2] = 17.88f;
    obj2 = D_tk05_B00004->create(0xCA, 7, &mtx2, 0.057f, 1, D_tk05_D00F10, &D_tk05_B00030);
    fx = D_80025C70->unk08(0);
    D_80025C70->props(fx, 0x1010, -689.63f, -742.17f, 17.88f, 0);
    D_tk05_B00004->props(obj2, 1, 1, 2, 4, 1, 6, 1, 7, fx, 0.0f, 0);
    D_80025C78->unk6C(&D_tk05_B00038, 0x5B, 7000, 0x18);
    D_80025BF4->props(D_tk05_B00038.unk4, 1, 0.0f, 2, 250.0f, 0);
    D_80025BFC->setIdentity(&mtx2);
    mtx2.m[3][0] = -729.05f;
    mtx2.m[3][1] = -730.12f;
    mtx2.m[3][2] = 17.96f;
    obj2 = D_tk05_B00004->create(0xCA, 7, &mtx2, 0.057f, 1, D_tk05_D00F20, &D_tk05_B00038);
    fx = D_80025C70->unk08(0);
    D_80025C70->props(fx, 0x1010, -729.05f, -730.12f, 17.96f, 0);
    D_tk05_B00004->props(obj2, 1, 1, 2, 4, 1, 6, 1, 7, fx, 0.0f, 0);
    D_80025C78->unk6C(&D_tk05_B00040, 0x5B, 7000, 0x18);
    D_80025BF4->props(D_tk05_B00040.unk4, 1, 0.0f, 2, 250.0f, 0);
    mtx2.m[3][0] = -735.94f;
    mtx2.m[3][1] = -728.01f;
    mtx2.m[3][2] = 30.17f;
    obj2 = D_tk05_B00004->create(0xCA, 7, &mtx2, 0.057f, 1, D_tk05_D00F30, &D_tk05_B00040);
    fx = D_80025C70->unk08(0);
    D_80025C70->props(fx, 0x1010, -735.94f, -728.01f, 30.17f, 0);
    D_tk05_B00004->props(obj2, 1, 1, 2, 4, 1, 6, 1, 7, fx, 0.0f, 0);
    D_80025C78->unk6C(&D_tk05_B00048, 0x5B, 7000, 0x18);
    D_80025BF4->props(D_tk05_B00048.unk4, 1, 0.0f, 2, 250.0f, 0);
    D_80025BFC->setIdentity(&mtx2);
    mtx2.m[3][0] = -679.74f;
    mtx2.m[3][1] = -745.19f;
    mtx2.m[3][2] = 30.18f;
    radius2 = 775.0f;
    obj2 = D_tk05_B00004->create(0xCA, 7, &mtx2, 0.057f, 0, &radius2, &D_tk05_B00048);
    fx = D_80025C70->unk08(0);
    D_80025C70->props(fx, 0x1010, -679.74f, -745.19f, 30.18f, 0);
    D_tk05_B00004->props(obj2, 1, 1, -1, 4, 1, 3, 0.75f, 7, fx, 0.0f, 0);
    uvFtAcquire('UVPX', 0xF);
    fx2 = D_80025C70->unk08(0xF);
    D_80025C70->props(fx2, 0x1010, -366.59f, 41.47f, 47.364f, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    fx2 = D_80025C70->unk08(0xF);
    D_80025C70->props(fx2, 0x1010, -401.81f, 61.37f, 47.364f, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    fx2 = D_80025C70->unk08(0xF);
    D_80025C70->props(fx2, 0x1010, -381.92f, 95.79f, 47.364f, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    uvFtAcquire('UVPX', 7);
    fx2 = D_80025C70->unk08(7);
    D_80025C70->props(fx2, 0x1010, 1061.0f, -658.6f, 25.6f, 0x1003, 3.0f, 3.0f, 5.0f, 0x1015, 1, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    fx2 = D_80025C70->unk08(7);
    D_80025C70->props(fx2, 0x1010, 1183.1f, -583.04f, 20.53f, 0x1003, 3.0f, 3.0f, 5.0f, 0x1015, 1, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    fx2 = D_80025C70->unk08(7);
    D_80025C70->props(fx2, 0x1010, 1316.1f, -548.82f, 14.87f, 0x1003, 3.0f, 3.0f, 5.0f, 0x1015, 1, 0x1026, 1, 0);
    D_80025C70->unk28(fx2);
    D_tk05_B00004->unk18(&D_tk05_D00F40, &D_tk05_D00F40, 22000.0f, 0xDB, 0);
    D_tk05_B00004->unk18(&D_tk05_D00F80, &D_tk05_D00F80, 22000.0f, 0xDC, 1);
    D_80025C90->unk04(-1454.16f, -319.0f, 41.91f, 207.42f, 0.9359f, 0.3524f, 0.0f, 1.57f);
    D_80025C90->unk08(-468.75f, 585.12f, 86.76f, 184.13f);
    D_80025C90->unk04(-309.22f, 24.01f, 52.54f, 113.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(256.43f, 903.95f, 25.15f, 100.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(523.5f, 496.16f, 40.76f, 123.33f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(1100.4f, 233.85f, 25.52f, 186.85f);
    D_80025C90->unk08(1276.75f, -192.12f, 42.71f, 83.8f);
    D_80025C90->unk04(900.8f, -524.8f, 41.96f, 122.4f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk04(74.46f, -630.32f, 13.78f, 124.0f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    D_80025C90->unk08(-360.73f, -689.56f, 26.5f, 145.51f);
}

void func_tk05_01884(void) {
}

void func_tk05_0188C(void) {
    static u32 D_tk05_D00FC0[3] = { 0x8002D00A, 0x8002D017, 0x8002D00D };
    static Mtx4F D_tk05_D00FCC[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -361.02f, 59.09f, 44.92f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -118.42f, 829.23f, 44.48f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 1383.88f, -569.62f, 9.54f, 1.0f } } },
    };
    static s32 D_tk05_B00050;
    static s32 D_tk05_B00058[3];
    s32 i;
    RaceInterface *race;

    D_tk05_B00004->unk08();
    if (D_tk05_B00050 == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk05_B00050 = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk05_B00058[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk05_B00058[i], 0x19F);
            D_80025BEC->unk24(D_tk05_B00058[i], 0, &D_tk05_D00FCC[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk05_B00058, D_tk05_D00FC0);
        }
    }
}

struct {
    s32 unk0;
    void (*entry)(Track5Interface *);
} D_tk05_D0108C = { 0x80000, func_tk05_00000 };

// track4.o: track 4 script (tk04)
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

// the lift: a platform that lowers when all four wheels of every car rest on it
typedef struct {
    /* 0x00 */ s32 dobj;
    /* 0x04 */ s16 state;
    /* 0x08 */ f32 timer;
    /* 0x0C */ f32 time[4];   // per player: time spent on the lift
    /* 0x1C */ u8 wheels[4];  // per player: wheels on the lift
    /* 0x20 */ s32 dyn;       // uvdyn_rom.o body
    /* 0x24 */ u16 moving;
} Lift; // size = 0x28

// the animated gate (two joint-animated models)
typedef struct {
    /* 0x00 */ s32 dobj0;
    /* 0x04 */ s16 state;
    /* 0x08 */ s32 dobj1;
    /* 0x0C */ f32 anim0;
    /* 0x10 */ f32 anim1;
    /* 0x14 */ f32 speed;
    /* 0x18 */ u16 unk18;
} Gate; // size = 0x1C

// a volume that sets a surface type
typedef struct {
    /* 0x00 */ s32 surface;
    /* 0x04 */ s32 vol;
} SurfaceZone; // size = 0x8

// a car wheel, fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0xE0];
    /* 0x0E0 */ s32 surface;
    /* 0x0E4 */ u8 padE4[4];
    /* 0x0E8 */ f32 x;
    /* 0x0EC */ f32 y;
    /* 0x0F0 */ u8 padF0[0x130 - 0xF0];
} Wheel; // size = 0x130

// a car, fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x128];
    /* 0x0128 */ Wheel wheels[4];
    /* 0x05E8 */ u8 pad5E8[0x70C - 0x5E8];
    /* 0x070C */ u16 unk70C;
    /* 0x070E */ u8 pad70E[0x910 - 0x70E];
    /* 0x0910 */ s32 unk910;
    /* 0x0914 */ u8 pad914[0x1258 - 0x914];
    /* 0x1258 */ f32 unk1258;
} Car;

typedef struct {
    u8 pad0[0xC];
    s32 unkC;
} PlayerInfo;

// a player (plyr.o), fields used here
typedef struct {
    /* 0x00 */ Car *car;
    /* 0x04 */ PlayerInfo *info;
    /* 0x08 */ u8 pad8[0x1C - 0x8];
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 pad1D[0x64 - 0x1D];
    /* 0x64 */ s32 surface;
} Player;

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track4Interface;

typedef struct {
    u8 pad0[0x8];
    s8 unk8;
    u8 pad9[0x13 - 0x9];
    u8 unk13;
    f32 unk14;
    f32 unk18;
    f32 unk1C;
} SceneData;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24; // player count
    /* 0x0028 */ u8 pad28[0x80 - 0x28];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x90 - 0x84];
    /* 0x0090 */ s32 unk90;
    /* 0x0094 */ u8 pad94[0xA4 - 0x94];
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

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*unk14)(void *out);
} ScrnInterface;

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
    void *unk08[(0x1C - 0x08) / 4];
    void (*addVolByte)(s32 vol, u8 value);
} EnvInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x48 / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x6C - 0x4C) / 4];
    void (*unk6C)(SoundHandle *, s32, s32, s32);
    void (*unk70)(SoundHandle *);
    void (*unk74)(SoundHandle *);
    void (*unk78)(SoundHandle *, s32);
    void *unk7C;
    void (*unk80)(SoundHandle *, Mtx4F *);
    void (*unk84)(SoundHandle *, f32);
    void (*unk88)(SoundHandle *, f32);
    void *unk8C[(0xCC - 0x8C) / 4];
    void (*unkCC)(SoundHandle *);
} SndInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x50 / 4];
    void (*props)(s32, ...);
} EmitInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void *unk00[0x08 / 4];
    s32 (*unk08)(s32 id);
    void *unk0C;
    void (*unk10)(s32 fx, Mtx4F *mtx);
    void (*props)(s32 fx, ...);
    void *unk18[(0x28 - 0x18) / 4];
    void (*unk28)(s32 fx);
} UpfxInterface;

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
    void (*unk28)(s32 obj, s32, Mtx4F *mtx);
    void *unk2C[(0x3C - 0x2C) / 4];
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x4C / 4];
    void (*unk4C)(s32 model, s32 (*cb)(Vec3F *, f32, Vec3F *, s32));
} ModlInterface;

// interface table of uvjanim_rom.o (JANM)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 obj, s32 anim, f32 t);
} JanmInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x08 / 4];
    void (*unk08)(s32 cam, s32 surface);
    s32 (*unk0C)(s32 cam);
} TerrInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x0C / 4];
    void (*unk0C)(s32, s32, f32);
} IsctInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0x13C / 4];
    s32 (*unk13C)(void);
    void *unk140;
    void (*unk144)(s32 body);
    void (*unk148)(s32 body, s32, f32);
    void *unk14C[(0x15C - 0x14C) / 4];
    void (*unk15C)(s32 body, s32, Mtx4F *mtx);
    void *unk160[(0x168 - 0x160) / 4];
    void (*unk168)(s32 body, s32);
    void *unk16C;
    void (*unk170)(s32 body, s32 obj, s32);
} UdynInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xEC / 4];
    void (*unkEC)(Mtx4F *mtx, s32 obj, s32, s32);
} MiscInterface;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00[0x18 / 4];
    Player *(*unk18)(s32 i);
} PlyrInterface;

// interface table of race.o (race)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, s32 *, u32 *);
} RaceInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x44 / 4];
    void (*unk44)(f32, f32, f32, f32);
} GmgrInterface;

extern void uvFtSetCurrent(void *iface);
extern void *uvModuleGet(u32 tag);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *uvModuleGetLoaded(u32 tag);

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern ModlInterface *D_80025C10;  // uvmodel_rom.o
extern TerrInterface *D_80025C1C;  // uvterra_rom.o
extern JanmInterface *D_80025C24;  // uvjanim_rom.o
extern UdynInterface *D_80025C54;  // uvdyn_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern ScrnInterface *D_80025C88;  // scrn.o
extern LghtInterface *D_80025C8C;  // light.o
extern RplyInterface *D_80025C90;  // replay.o
extern TdataInterface *D_80025CB0; // tdata.o
extern EnvInterface *D_80025CB8;   // env.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;


static s32 D_tk04_D00000 = 1;
static s32 D_tk04_D00004 = 1;
static s32 D_tk04_D00008 = 0;
static s32 D_tk04_D0000C = 0;

EnvSound D_tk04_D00010[38] = {
    { 0x30, 0xFF, 0.8f, 0.5f, { -356.28f, 617.76f, 1.0f }, 50.0f, 250.0f, 0, 0 },
    { 0x30, 0xFF, 0.8f, 0.5f, { -425.47f, 614.84f, 1.0f }, 50.0f, 250.0f, 0, 0 },
    { 0x4F, 0xFF, 1.0f, 1.0f, { -636.2f, 360.61f, 71.92f }, 40.0f, 120.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -285.22f, 462.61f, 28.912f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -318.08f, 442.64f, 29.128f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -314.66f, 407.98f, 28.41f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -347.36f, 375.95f, 28.553f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -322.04f, 342.49f, 24.863f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -433.86f, 353.41f, 50.781f }, 20.0f, 50.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1242.268f, 770.153f, 52.708f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1262.923f, 798.164f, 54.175f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1256.194f, 837.715f, 55.509f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1352.12f, 615.0f, 44.58f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1326.38f, 606.4f, 45.0f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1312.57f, 631.24f, 44.68f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1290.9f, 658.5f, 44.86f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1302.14f, 668.93f, 44.86f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1329.9f, 645.76f, 43.61f }, 4.0f, 15.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 363.445f, 511.626f, 96.164f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 337.462f, 511.565f, 95.19f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 336.398f, 536.867f, 95.137f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 359.943f, 536.027f, 96.175f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 430.854f, 535.767f, 98.292f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 431.11f, 508.104f, 98.228f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 480.699f, 517.355f, 101.067f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 515.8208f, 666.263f, 99.104f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 521.474f, 712.868f, 97.099f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { 509.931f, 763.991f, 95.294f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -954.758f, 736.094f, 43.244f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -949.573f, 758.182f, 43.272f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -914.044f, 722.443f, 59.44f }, 4.0f, 10.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -910.17f, 745.662f, 59.411f }, 4.0f, 10.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -859.115f, 727.984f, 72.624f }, 4.0f, 10.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -862.198f, 704.363f, 72.794f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -979.866f, 720.4791f, 41.498f }, 4.0f, 10.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1024.636f, 693.652f, 50.552f }, 4.0f, 30.0f, 0, 0 },
    { 0x31, 0xFF, 0.8f, 0.5f, { -1048.304f, 734.964f, 50.552f }, 4.0f, 30.0f, 0, 0 },
    { 0x65, 0xFF, 0.8f, 0.5f, { -402.9f, 67.9f, 80.2f }, 5.0f, 10.0f, 0, 0 },
};

Mtx4F D_tk04_D00600 = {
    { { 0.0f, 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -712.4f, 361.9f, 44.81f, 1.0f } },
};

f32 D_tk04_D00640[4] = { -1320.0f, 640.25f, 36.0f, 11.1f };

Shortcut D_tk04_D00650[24] = {
    { -445.0f, 514.0f, 55.0f, 2660.0f, 2860.0f, 3657.0f, NULL },
    { -454.0f, 511.0f, 50.0f, 3718.0f, 3798.0f, 4140.0f, NULL },
    { -964.0f, 716.0f, 70.0f, 5866.0f, 5946.0f, 6283.0f, NULL },
    { 480.0f, 566.0f, 100.0f, 7530.0f, 7730.0f, 7860.0f, NULL },
    { -467.0f, 509.0f, 50.0f, 3573.0f, 3773.0f, 4067.0f, NULL },
    { -1094.0f, 799.0f, 100.0f, 5410.0f, 5610.0f, 5821.0f, NULL },
    { -1143.0f, 475.0f, 60.0f, 4510.0f, 5200.0f, 5791.0f, NULL },
    { -817.0f, 695.0f, 100.0f, 4510.0f, 6010.0f, 6344.0f, NULL },
    { -445.0f, 514.0f, 55.0f, 2660.0f, 2860.0f, 3657.0f, NULL },
    { -454.0f, 511.0f, 50.0f, 3718.0f, 3798.0f, 4140.0f, NULL },
    { -964.0f, 716.0f, 70.0f, 5866.0f, 5946.0f, 6283.0f, NULL },
    { 480.0f, 566.0f, 100.0f, 7530.0f, 7730.0f, 7860.0f, NULL },
    { -467.0f, 509.0f, 50.0f, 3573.0f, 3773.0f, 4067.0f, NULL },
    { -1094.0f, 799.0f, 100.0f, 5410.0f, 5610.0f, 5821.0f, NULL },
    { -1143.0f, 475.0f, 60.0f, 4510.0f, 5200.0f, 5791.0f, NULL },
    { -817.0f, 695.0f, 100.0f, 4510.0f, 6010.0f, 6344.0f, NULL },
    { -445.0f, 514.0f, 55.0f, 2660.0f, 2860.0f, 3657.0f, NULL },
    { -454.0f, 511.0f, 50.0f, 3718.0f, 3798.0f, 4140.0f, NULL },
    { -964.0f, 716.0f, 70.0f, 5866.0f, 5946.0f, 6283.0f, NULL },
    { 480.0f, 566.0f, 100.0f, 7530.0f, 7730.0f, 7860.0f, NULL },
    { -467.0f, 509.0f, 50.0f, 3573.0f, 3773.0f, 4067.0f, NULL },
    { -1094.0f, 799.0f, 100.0f, 5410.0f, 5610.0f, 5821.0f, NULL },
    { -1143.0f, 475.0f, 60.0f, 4510.0f, 5200.0f, 5791.0f, NULL },
    { -817.0f, 695.0f, 100.0f, 4510.0f, 6010.0f, 6344.0f, NULL },
};

static s32 D_tk04_B00000;
static Lift D_tk04_B00008;
static Gate D_tk04_B00030;
static SurfaceZone D_tk04_B00050[1];
static TrigInterface *D_tk04_B00058;
static SoundHandle D_tk04_B00060;
static SoundHandle D_tk04_B00068;
static SoundHandle D_tk04_B00070;
static SoundHandle D_tk04_B00078;
static s32 D_tk04_B00080;

void func_tk04_00000(Track4Interface *iface);
void func_tk04_0237C(s32 dim);
void func_tk04_023E4(void);
void func_tk04_024A8(void);
void func_tk04_02600(void);
u8 func_tk04_029D0(Player *p);
void func_tk04_02B04(void);
void func_tk04_030C0(void);
void func_tk04_032F4(void);
s32 func_tk04_034F0(Vec3F *dst, f32 speed, Vec3F *src, s32 arg3);
void func_tk04_0355C(void);
void func_tk04_036B0(void);

// The track script. As in track1, the locals after the table stores live in an inner block (the
// ids aggregate is copied after the stores). k, a, b and obj are never used: the ROM's frame holds
// one word above the volumes, three between the ids and the matrix and one below the matrix.
void func_tk04_00000(Track4Interface *iface) {
    s32 i;
    s32 j;
    s32 n;
    s32 k;
    static s32 D_tk04_B00088[3];
    static WarpBox D_tk04_D00918[6] = {
        { { -500.0f, 366.0f, 60.0f }, { -286.0f, 558.0f, 400.0f }, 2713.0f, 4113.0f, 3583.0f },
        { { -1240.0f, 400.0f, 10.0f }, { -1020.0f, 740.0f, 39.0f }, 5800.0f, 6200.0f, 5200.0f },
        { { -500.0f, 366.0f, 60.0f }, { -286.0f, 558.0f, 400.0f }, 2713.0f, 4113.0f, 3583.0f },
        { { -1240.0f, 400.0f, 10.0f }, { -1020.0f, 740.0f, 39.0f }, 5800.0f, 6200.0f, 5200.0f },
        { { -500.0f, 366.0f, 60.0f }, { -286.0f, 558.0f, 400.0f }, 2713.0f, 4113.0f, 3583.0f },
        { { -1240.0f, 400.0f, 10.0f }, { -1020.0f, 740.0f, 39.0f }, 5800.0f, 6200.0f, 5200.0f },
    };
    static Mtx4F D_tk04_D009F0 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 396.132f, 501.064f, 96.837f, 1.0f } },
    };
    static Mtx4F D_tk04_D00A30 = {
        { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 374.358f, 523.23f, 95.888f, 1.0f } },
    };
    static u32 D_tk04_D00A70[3] = { 0x8002D009, 0x8002D01A, 0x8002D012 };
    static Mtx4F D_tk04_D00A7C[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 682.44f, -993.72f, 102.55f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -286.36f, 350.41f, 87.2f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -1156.97f, 841.98f, 73.14f, 1.0f } } },
    };

    uvFtSetCurrent(iface);
    iface->f0 = func_tk04_023E4;
    iface->f1 = func_tk04_024A8;
    {
        s32 vols[10];
        s32 ids[10] = { 12, 13, 8, 9, 10, 11, 5, 6, 4, 38 };
        s32 fx;
        s32 a;
        s32 b;
        Mtx4F mtx;
        s32 obj;
        RaceInterface *race;

        D_80025CB0 = uvModuleGet('tdta');
        D_tk04_B00058 = uvModuleGet('trig');
        D_80025CD4 = uvModuleGet('volt');
        uvFtAcquire('UVTR', 0x15);
        for (i = 0; i < 10; i++) {
            vols[i] = D_80025CD4->create(ids[i]);
        }
        D_tk04_B00080 = D_80025CD4->create(7);
        D_tk04_B00050[0].surface = 0x15;
        D_tk04_B00050[0].vol = vols[2];
        n = 8;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < n; j++) {
                D_tk04_D00650[i * n + j].minDist += i * 8023;
                D_tk04_D00650[i * n + j].maxDist += i * 8023;
                D_tk04_D00650[i * n + j].target += i * 8023;
            }
        }
        D_80025CB8->addVolByte(vols[9], 2);
        for (i = 0; i != 24; i++) {
            D_80025CB0->addShortcut(&D_tk04_D00650[i]);
        }
        D_80025CB0->unk04(2);
        D_80025C84->unk2C->unk13 = 3;
        D_80025C84->unk2C->unk14 = 9531.0f;
        D_80025C84->unk2C->unk18 = 17565.0f;
        D_80025C84->unk2C->unk1C = 25080.0f;
        D_80025CF0.unkEC = 25080;
        D_80025BFC->setIdentity(&D_80025CF0.unkF4);
        D_80025CF0.unkF4.m[3][0] = -370.21f;
        D_80025CF0.unkF4.m[3][1] = 605.39f;
        D_80025CF0.unkF4.m[3][2] = 34.56f;
        D_80025CF0.unk134 = -0.68f;
        n = 2;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < n; j++) {
                D_tk04_D00918[i * n + j].minDist += i * 8023;
                D_tk04_D00918[i * n + j].maxDist += i * 8023;
                D_tk04_D00918[i * n + j].target += i * 8023;
            }
        }
        D_80025CB0->setWarpBoxes(6, D_tk04_D00918);
        D_80025CB0->addWarp(1313.0f, 1440.0f);
        if (D_80025CF0.unkA4 != 10) {
            D_80025CB0->unk24();
        }
        D_80025CB8->addVolFloat(vols[2], 500.0f);
        D_80025CB8->addVolFloat(vols[6], 400.0f);
        D_80025CB8->addVolFloat(vols[7], 545.0f);
        D_80025C8C->unk14(vols[0], 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[1], 0.25f, 0.30f, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[2], 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[3], 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[4], 0.25f, 0.25f, 0.25f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D_80025C8C->unk14(vols[5], 0.76f, 0.62f, 0.52f, 0.85f, 0.7f, 0.59f, 0.0f, 0.5f, 1.0f);
        D_tk04_B00058->unk18(&D_tk04_D009F0, &D_tk04_D009F0, 22100.0f, 0xBD, 0);
        D_tk04_B00058->unk18(&D_tk04_D00A30, &D_tk04_D00A30, 22100.0f, 0x1A1, 1);
        D_80025CC4->addZone(vols[8], 0, 1, 0x1C, 0.0f);
        D_80025CC8->init(38, D_tk04_D00010);
        D_80025BFC->setIdentity(&mtx);
        mtx.m[3][0] = -1252.093f;
        mtx.m[3][1] = 706.4f;
        mtx.m[3][2] = 47.071f;
        D_80025C78->unkCC(&D_tk04_B00060);
        D_80025C78->unk6C(&D_tk04_B00060, 0x33, 0x7FFF, 0x30);
        D_80025C78->unk78(&D_tk04_B00060, 0);
        D_80025BF4->props(D_tk04_B00060.unk4, 1, 0.0f, 2, 50.0f, 0);
        D_tk04_B00058->props(D_tk04_B00058->create(0xB2, 4, &mtx, 0.3f, 1, D_tk04_D00640, &D_tk04_B00060), 1, 0, 4, 1, 0);
        uvFtAcquire('UVPX', 4);
        uvFtAcquire('UVPX', 0xF);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -285.22f, 462.61f, 28.912f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -318.08, 442.64f, 27.928f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -314.66f, 407.98f, 27.31f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -347.36f, 375.95f, 25.553f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -322.04f, 342.49f, 23.953f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -433.86f, 353.41f, 50.781f, 0x1003, 5.0f, 5.0f, 10.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1242.268f, 770.153f, 52.708f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1262.923f, 798.164f, 54.175f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1256.194f, 837.715f, 55.509f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1352.12f, 615.0f, 44.58f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1326.38f, 606.4f, 45.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1312.57f, 631.24f, 44.68f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1290.9f, 658.5f, 44.86f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1302.14f, 668.93f, 44.86f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1329.9f, 645.76f, 43.61f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 363.445f, 511.626f, 96.164f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 337.462f, 511.565f, 95.19f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 336.398f, 536.867f, 95.137f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 359.943f, 536.027f, 96.175f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 430.854f, 535.767f, 98.292f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 431.11f, 508.104f, 98.228f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 480.699f, 517.355f, 101.067f, 0x1028, func_tk04_0237C, 0, 0x1003, 3.0f, 3.0f, 8.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 515.8208f, 666.263f, 99.104f, 0x1003, 3.0f, 3.0f, 6.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 521.474f, 712.868f, 97.099f, 0x1003, 3.0f, 3.0f, 6.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, 509.931f, 763.991f, 95.294f, 0x1003, 3.0f, 3.0f, 6.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -954.758f, 736.094f, 43.244f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -949.573f, 758.182f, 43.272f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -914.044f, 722.443f, 59.44f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -910.17f, 745.662f, 59.411f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -859.115f, 727.984f, 72.624f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -862.198f, 704.363f, 72.794f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -979.866f, 720.4791f, 41.498f, 0x1003, 1.0f, 1.0f, 1.5f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1024.636f, 693.652f, 50.552f, 0x1003, 3.0f, 3.0f, 6.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        fx = D_80025C70->unk08(0xF);
        D_80025C70->props(fx, 0x1010, -1048.304f, 734.964f, 50.552f, 0x1003, 3.0f, 3.0f, 6.0f, 0x1028, func_tk04_0237C, 0, 0x1026, 1, 0);
        D_80025C70->unk28(fx);
        func_tk04_02600();
        func_tk04_032F4();
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            uvFtAcquire('UVMD', 0x19F);
            for (i = 0; i < 3; i++) {
                D_tk04_B00088[i] = D_80025BEC->unk3C();
                D_80025BEC->unk14(D_tk04_B00088[i], 0x19F);
                D_80025BEC->unk24(D_tk04_B00088[i], 0, &D_tk04_D00A7C[i]);
            }
            race->unk10(3, D_tk04_B00088, D_tk04_D00A70);
        }
        D_80025C90->unk04(551.78f, -1067.39f, 91.12f, 220.67f, 0.997f, 0.0773f, 0.0f, 1.57f);
        D_80025C90->unk08(571.95f, -230.67f, 131.77f, 105.57f);
        D_80025C90->unk08(-402.66f, 22.35f, 65.85f, 120.0f);
        D_80025C90->unk08(-415.34f, 213.13f, 96.33f, 56.66f);
        D_80025C90->unk08(-389.56f, 364.53f, 105.1f, 176.05f);
        D_80025C90->unk08(-419.17f, 592.27f, 326.11f, 300.0f);
        D_80025C90->unk08(-838.25f, 362.2f, 41.38f, 163.3f);
        D_80025C90->unk08(-1050.16f, 363.23f, 36.62f, 69.74f);
        D_80025C90->unk04(-1193.38f, 481.24f, 38.06f, 147.82f, 0.0f, 0.0f, -1.0f, 1.57f);
        D_80025C90->unk04(-1025.0f, 533.64f, 26.0f, 78.62f, 0.0f, 0.0f, -1.0f, 3.1415927f);
        D_80025C90->unk08(-1087.5f, 616.03f, 18.33f, 36.83f);
        D_80025C90->unk08(-1133.57f, 697.61f, 30.89f, 93.65f);
        D_80025C90->unk08(-945.56f, 727.12f, 71.46f, 137.03f);
        D_80025C90->unk08(-1295.67f, 802.19f, 59.54f, 189.34f);
        D_80025C90->unk04(-836.2f, 710.15f, 65.91f, 180.0f, 0.9873f, -0.1465f, 0.0618f, 1.57f);
        D_80025C90->unk04(103.47f, 827.57f, 70.76f, 183.66f, 0.0f, 0.0f, -1.0f, 1.57f);
        D_80025C90->unk08(425.54f, 835.51f, 93.04f, 104.67f);
        D_80025C90->unk04(443.84f, 88.05f, 106.51f, 145.51f, 0.0f, 0.0f, 1.0f, 3.1415927f);
    }
}

void func_tk04_0237C(s32 dim) {
    f32 a;

    if (dim != 0) {
        a = 0.3f;
    } else {
        a = 1.0f;
    }
    D_80025C08->unk44(1.0f, 1.0f, 0.8f, a);
}

void func_tk04_023E4(void) {
    if (D_tk04_B00060.unk4 != 0xFF) {
        D_80025C78->unk70(&D_tk04_B00060);
    }
    if (D_tk04_B00070.unk4 != 0xFF) {
        D_80025C78->unk70(&D_tk04_B00070);
    }
    if (D_tk04_B00068.unk4 != 0xFF) {
        D_80025C78->unk70(&D_tk04_B00068);
    }
    if (D_tk04_B00078.unk4 != 0xFF) {
        D_80025C78->unk70(&D_tk04_B00078);
    }
}

void func_tk04_024A8(void) {
    static u32 D_tk04_D00B3C[3] = { 0x8002D009, 0x8002D01A, 0x8002D012 };
    static Mtx4F D_tk04_D00B48[3] = {
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { 682.44f, -993.72f, 102.55f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -286.36f, 350.41f, 87.2f, 1.0f } } },
        { { { 1.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f, 0.0f }, { -1156.97f, 841.98f, 73.14f, 1.0f } } },
    };
    static s32 D_tk04_B00094;
    static s32 D_tk04_B00098[3];
    s32 i;
    RaceInterface *race;

    D_tk04_B00058->unk08();
    func_tk04_02B04();
    func_tk04_030C0();
    func_tk04_0355C();
    func_tk04_036B0();
    if (D_tk04_B00094 == 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 == 2) {
        D_tk04_B00094 = 1;
        uvFtAcquire('UVMD', 0x19F);
        for (i = 0; i < 3; i++) {
            D_tk04_B00098[i] = D_80025BEC->unk3C();
            D_80025BEC->unk14(D_tk04_B00098[i], 0x19F);
            D_80025BEC->unk24(D_tk04_B00098[i], 0, &D_tk04_D00B48[i]);
        }
        race = uvModuleGetLoaded('race');
        if (race != NULL) {
            race->unk10(3, D_tk04_B00098, D_tk04_D00B3C);
        }
    }
}

void func_tk04_02600(void) {
    Mtx4F mtx;

    D_80025C78->unkCC(&D_tk04_B00068);
    D_80025C78->unkCC(&D_tk04_B00070);
    D_80025C78->unkCC(&D_tk04_B00078);
    D_80025C78->unk6C(&D_tk04_B00068, 0x2E, 7000, 0x10);
    D_80025BF4->props(D_tk04_B00068.unk4, 1, 0.0f, 2, 50.0f, 0);
    D_80025C78->unk88(&D_tk04_B00068, 0.5f);
    D_80025C78->unk84(&D_tk04_B00068, D_80025C78->unk48());
    D_80025C78->unk6C(&D_tk04_B00070, 0x2F, 7000, 0x10);
    D_80025BF4->props(D_tk04_B00070.unk4, 1, 0.0f, 2, 50.0f, 0);
    D_80025C78->unk88(&D_tk04_B00070, 0.5f);
    D_80025C78->unk84(&D_tk04_B00070, D_80025C78->unk48());
    D_80025C78->unk6C(&D_tk04_B00078, 0x3A, 7000, 0x10);
    D_80025BF4->props(D_tk04_B00078.unk4, 1, 0.0f, 2, 50.0f, 0);
    D_80025C78->unk88(&D_tk04_B00078, 1.0f);
    D_80025C78->unk84(&D_tk04_B00078, D_80025C78->unk48() * 0.9f);
    D_tk04_B00008.dobj = D_80025BEC->unk3C();
    if (D_tk04_B00008.dobj < 0) {
        D_tk04_B00008.dobj = -1;
        return;
    }
    uvFtAcquire('UVMD', 0xB3);
    D_80025BFC->setIdentity(&mtx);
    mtx.m[3][0] = -1069.297f;
    mtx.m[3][1] = 361.123f;
    mtx.m[3][2] = 71.59f;
    D_80025BEC->unk14(D_tk04_B00008.dobj, 0xB3);
    D_80025BEC->unk24(D_tk04_B00008.dobj, 0, &mtx);
    D_80025C78->unk80(&D_tk04_B00068, &mtx);
    D_tk04_B00008.moving = 0;
    D_tk04_B00008.dyn = D_80025C54->unk13C();
    D_80025C54->unk170(D_tk04_B00008.dyn, D_tk04_B00008.dobj, 0);
    // the integer literals give these two their own float constants, as in the ROM
    D_80025C54->unk148(D_tk04_B00008.dyn, 9, 1);
    D_tk04_B00008.state = 0;
    D_tk04_B00008.timer = 0;
    D_tk04_B00008.time[0] = D_tk04_B00008.time[1] = D_tk04_B00008.time[2] = D_tk04_B00008.time[3] = 0.0f;
    D_tk04_B00008.wheels[0] = D_tk04_B00008.wheels[1] = D_tk04_B00008.wheels[2] = D_tk04_B00008.wheels[3] = 0;
}

// `count += 1` (not `count++`) and the named surface local keep the body large enough that IDO
// unrolls the loop by two instead of fully, with one pointer per unrolled copy as in the ROM.
u8 func_tk04_029D0(Player *p) {
    u8 count;
    s32 i;
    f32 dx;
    f32 dy;
    Wheel *w;
    s32 s;

    count = 0;
    for (i = 0; i < 4; i++) {
        w = &p->car->wheels[i];
        s = w->surface & 0xFFFFFF;
        if (s == D_tk04_B00008.dobj) {
            if (D_tk04_B00008.state == 0) {
                dx = w->x - -1069.297f;
                dy = w->y - 361.123f;
                if (dx * dx + dy * dy < 77.44f) {
                    count += 1;
                }
            } else {
                count += 1;
            }
        }
    }
    return count;
}

void func_tk04_02B04(void) {
    PlyrInterface *plyr;
    Player *p;
    f32 drop;
    s32 i;
    s32 allClear;
    s32 wasFull;
    Mtx4F mtx;

    plyr = uvModuleGetLoaded('plyr');
    if (D_tk04_B00008.dobj < 0 || plyr == NULL) {
        return;
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        p = plyr->unk18(i);
        if (p == NULL) {
            return;
        }
        wasFull = (D_tk04_B00008.wheels[i] == 4) ? 1 : 0;
        D_tk04_B00008.wheels[i] = func_tk04_029D0(p);
        if (D_tk04_B00008.wheels[i] == 4) {
            if (D_tk04_B00008.state >= 2) {
                p->unk1C = 1;
            }
            if (!wasFull) {
                p->car->unk1258 += 4.0f;
            }
        } else if (wasFull) {
            p->car->unk1258 -= 4.0f;
        }
    }
    if (D_tk04_B00008.state == 0) {
        for (i = 0; i < D_80025CF0.unk24; i++) {
            p = plyr->unk18(i);
            if (D_tk04_B00008.wheels[i] == 4 && p->car->unk70C == 0) {
                D_tk04_B00008.time[i] += D_80025CF0.unk80;
            } else {
                D_tk04_B00008.time[i] = 0.0f;
                continue;
            }
            if (D_tk04_B00008.time[i] > 0.8f) {
                D_tk04_B00008.state = 3;
                D_tk04_D00004 = 1;
                D_tk04_B00008.timer = 0.0f;
                break;
            }
        }
    } else if (D_tk04_B00008.state == 1) {
        if (D_tk04_D00004 != 0) {
            D_tk04_D00004 = 0;
            D_80025C78->unk74(&D_tk04_B00078);
        }
        allClear = 1;
        for (i = 0; i < D_80025CF0.unk24; i++) {
            plyr->unk18(i);
            if (D_tk04_B00008.wheels[i] != 0) {
                allClear = 0;
            }
        }
        if (allClear) {
            D_tk04_B00008.state = 2;
            D_tk04_B00008.timer = 0.0f;
        }
    } else if (D_tk04_B00008.state == 3) {
        if (D_tk04_B00008.timer > 3.5f) {
            drop = 37.579f;
            D_tk04_B00008.state = 1;
            D_tk04_B00008.timer = 0.0f;
        } else {
            drop = 37.579f * D_tk04_B00008.timer / 3.5f;
            D_tk04_B00008.timer += D_80025CF0.unk80;
        }
        D_80025BEC->unk28(D_tk04_B00008.dobj, 0, &mtx);
        mtx.m[3][2] = 71.59f - drop;
        D_80025BEC->unk24(D_tk04_B00008.dobj, 0, &mtx);
        if (D_tk04_D0000C == 0) {
            D_tk04_D0000C = 1;
        }
    } else if (D_tk04_B00008.state == 2) {
        if (D_tk04_B00008.timer > 3.0f) {
            drop = 37.579f;
            D_tk04_B00008.state = 0;
            D_tk04_B00008.timer = 0.0f;
            D_tk04_B00008.time[0] = D_tk04_B00008.time[1] = D_tk04_B00008.time[2] = D_tk04_B00008.time[3] = 0.0f;
        } else {
            drop = 37.579f * D_tk04_B00008.timer / 3.0f;
            D_tk04_B00008.timer += D_80025CF0.unk80;
        }
        D_80025BEC->unk28(D_tk04_B00008.dobj, 0, &mtx);
        mtx.m[3][2] = 34.011f + drop;
        D_80025BEC->unk24(D_tk04_B00008.dobj, 0, &mtx);
        if (D_tk04_D00008 == 0) {
            D_tk04_D00008 = 1;
        }
    }
    if (D_tk04_B00008.state >= 2) {
        if (D_tk04_B00008.moving == 0) {
            D_80025C54->unk168(D_tk04_B00008.dyn, D_80025CF0.unk90);
        }
        if (D_tk04_B00008.moving == 0) {
            D_80025C54->unk144(D_tk04_B00008.dyn);
            D_tk04_B00008.moving = 1;
            if (D_tk04_D00008 != 0 || D_tk04_D00000 != 0) {
                D_tk04_D00008 = 0;
                D_tk04_D00000 = 0;
                D_80025C78->unk74(&D_tk04_B00068);
            }
            if (D_tk04_D0000C != 0) {
                D_tk04_D0000C = 0;
                D_80025C78->unk74(&D_tk04_B00070);
            }
        }
    } else if (D_tk04_B00008.moving != 0) {
        D_tk04_B00008.moving = 0;
    }
    D_80025BEC->unk28(D_tk04_B00008.dobj, 0, &mtx);
    D_80025C54->unk15C(D_tk04_B00008.dyn, 3, &mtx);
}

void func_tk04_030C0(void) {
    PlyrInterface *plyr;
    s32 i;
    s32 n;
    s32 j;
    s32 surface;
    s32 id;
    Player *p;
    s32 k;
    s32 cams[4]; // scrn.o getCams output

    plyr = uvModuleGetLoaded('plyr');
    n = D_80025C88->unk14(cams);
    for (i = 0; i < n; i++) {
        surface = D_80025C84->unk2C->unk8;
        for (j = 0; j < 1; j++) {
            if (D_80025CD4->unk0C(D_tk04_B00050[j].vol, 0, i) != 0) {
                surface = D_tk04_B00050[j].surface;
                break;
            }
        }
        if (D_80025C1C->unk0C(i) != surface) {
            D_80025C1C->unk08(i, surface);
        }
    }
    if (plyr != NULL) {
        for (i = 0; i < D_80025CF0.unk24; i++) {
            p = plyr->unk18(i);
            if (p == NULL) { // the `continue` form decides which addresses keep saved registers
                continue;
            }
            id = p->info->unkC;
            surface = D_80025C84->unk2C->unk8;
            for (k = 0; k < 1; k++) {
                if (D_80025CD4->unk0C(D_tk04_B00050[k].vol, 2, id) != 0) {
                    surface = D_tk04_B00050[k].surface;
                    break;
                }
            }
            if (surface != p->surface) {
                p->surface = surface;
                D_80025C6C->unk0C(p->car->unk910, 5, surface);
            }
        }
    }
}

void func_tk04_032F4(void) {
    Mtx4F mtx;

    uvFtAcquire('UVAN', 5);
    uvFtAcquire('UVAN', 6);
    uvFtAcquire('UVMD', 0xAE);
    D_tk04_B00030.state = -1;
    D_tk04_B00030.anim0 = 0.0f;
    D_tk04_B00030.anim1 = 0.0f;
    D_tk04_B00030.speed = 0.0f;
    D_tk04_B00030.dobj1 = D_80025BEC->unk3C();
    if (D_tk04_B00030.dobj1 >= 0) {
        D_80025BFC->setIdentity(&mtx);
        mtx.m[3][0] = -592.1573f;
        mtx.m[3][1] = 361.93597f;
        mtx.m[3][2] = 42.24068f;
        D_80025BEC->unk14(D_tk04_B00030.dobj1, 0xAE);
        D_80025BEC->unk24(D_tk04_B00030.dobj1, 0, &mtx);
        D_80025C24->unk10(D_tk04_B00030.dobj1, 5, 0);
        D_tk04_B00030.unk18 = 0;
        D_80025BFC->setIdentity(&mtx);
        mtx.m[3][0] = -422.27087f;
        mtx.m[3][1] = 515.24f;
        mtx.m[3][2] = 104.53982f;
        D_tk04_B00030.dobj0 = D_80025BEC->unk3C();
        uvFtAcquire('UVMD', 0xC5);
        D_80025BEC->unk14(D_tk04_B00030.dobj0, 0xC5);
        D_80025BEC->unk24(D_tk04_B00030.dobj0, 0, &mtx);
        D_80025C10->unk4C(0xC5, func_tk04_034F0);
        D_80025C24->unk10(D_tk04_B00030.dobj0, 6, 0);
    }
}

s32 func_tk04_034F0(Vec3F *dst, f32 speed, Vec3F *src, s32 arg3) {
    if (D_tk04_B00030.state != -1) {
        return 1;
    }
    *dst = *src;
    if (speed > 0.0f) {
        D_tk04_B00030.speed = speed;
    } else {
        D_tk04_B00030.speed = -speed;
    }
    D_tk04_B00030.state = 1;
    return 1;
}

void func_tk04_0355C(void) {
    Mtx4F mtx;
    u8 done1;
    u8 done0;

    done1 = 0;
    done0 = 0;
    if (D_tk04_B00030.state == 1) {
        D_tk04_B00030.anim0 += D_tk04_B00030.speed * 0.1f * D_80025CF0.unk80;
        D_tk04_B00030.anim1 += 0.2f * D_80025CF0.unk80;
        if (D_tk04_B00030.anim0 > 1.0f) {
            done0 = 1;
            D_tk04_B00030.anim0 = 1.0f;
        }
        if (D_tk04_B00030.anim1 > 1.0f) {
            done1 = 1;
            D_tk04_B00030.anim1 = 1.0f;
        }
        D_80025C24->unk10(D_tk04_B00030.dobj0, 6, D_tk04_B00030.anim0);
        D_80025C24->unk10(D_tk04_B00030.dobj1, 5, D_tk04_B00030.anim1);
        if (D_tk04_B00030.unk18 == 0) {
            D_tk04_B00030.unk18 = 1;
        }
        D_80025C80->unkEC(&mtx, D_tk04_B00030.dobj1, 2, 1);
        if (done1 && done0) {
            D_tk04_B00030.state = 0;
            D_tk04_B00030.unk18 = 0;
        }
    }
}

void func_tk04_036B0(void) {
    static f32 D_tk04_D00C08 = 0.0f;
    s32 i;
    s32 fx;
    s32 hit;

    hit = 0;
    D_tk04_D00C08 -= D_80025CF0.unk80;
    if (!(D_tk04_D00C08 > 0.0f)) {
        for (i = 0; i < D_80025CF0.unk24; i++) {
            if (D_80025CD4->unk0C(D_tk04_B00080, 0, i) != 0) {
                hit = 1;
                D_tk04_D00C08 = 30.3f;
                break;
            }
        }
        if (hit) {
            for (i = 0; i != 2; i++) {
                fx = D_80025C70->unk08(4);
                if (i == 1) {
                    D_tk04_D00600.m[2][2] = -1.0f;
                    D_tk04_D00600.m[3][2] -= 7.0f;
                    D_80025C70->props(fx, 0x1027, 1, 0);
                }
                D_80025C70->props(fx, 0x1022, 1000.0f, 0x1028, func_tk04_0237C, i, 0);
                D_80025C70->unk10(fx, &D_tk04_D00600);
                D_80025C70->unk28(fx);
                if (i == 1) {
                    D_tk04_D00600.m[2][2] = 1.0f;
                    D_tk04_D00600.m[3][2] += 7.0f;
                }
            }
        }
    }
}

struct {
    s32 unk0;
    void (*entry)(Track4Interface *);
} D_tk04_D00C0C = { 0x80000, func_tk04_00000 };

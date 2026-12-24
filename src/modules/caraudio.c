// caraudio.o: car sounds (caud): engine, gear whine, skids, impacts, ambient zones and one-shot
// effects for up to four cars
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    u8 voice;
    u8 pad5[3];
} SoundHandle;

// a piecewise-linear curve of the graph module (tag grph)
typedef struct {
    f32 x;
    f32 y;
} GraphPoint;

typedef struct {
    s32 count;
    GraphPoint pts[20];
} Graph;

typedef struct {
    /* 0x00 */ s16 sound0;
    /* 0x02 */ s16 sound1;
    /* 0x04 */ f32 pitch0Min;
    /* 0x08 */ f32 pitch0Max;
    /* 0x0C */ f32 pitch1Min;
    /* 0x10 */ f32 pitch1Max;
} EngineDef;

// a car's engine sound state (func_caud_0034C)
typedef struct {
    /* 0x00 */ s16 voice0;
    /* 0x02 */ s16 voice1;
    /* 0x04 */ s16 voice2;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 state;
    /* 0x0C */ EngineDef *def;
    /* 0x10 */ Mtx4F mtx;
} CarSound; // size = 0x50

typedef struct {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ f32 load;
} WheelContact;

typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ f32 rpm;
} Engine;

// the car physics object, fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0xC];
    /* 0x00C */ s32 player;
    /* 0x010 */ u8 pad10[0x2A0 - 0x10];
    /* 0x2A0 */ void *wheels[4];
    /* 0x2B0 */ u8 pad2B0[0x2D0 - 0x2B0];
    /* 0x2D0 */ WheelContact *contacts[4];
    /* 0x2E0 */ u8 pad2E0[0x358 - 0x2E0];
    /* 0x358 */ Mtx4F mtx;
    /* 0x398 */ u8 pad398[0x3A4 - 0x398];
    /* 0x3A4 */ Engine *engine;
    /* 0x3A8 */ f32 unk3A8;
    /* 0x3AC */ u8 pad3AC[0x3B8 - 0x3AC];
    /* 0x3B8 */ f32 unk3B8;
    /* 0x3BC */ u8 pad3BC[0x410 - 0x3BC];
    /* 0x410 */ s32 unk410;
} CarPhys;

// the car object, fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x5E8];
    /* 0x5E8 */ Mtx4F mtx;
    /* 0x628 */ u8 pad628[0x6C4 - 0x628];
    /* 0x6C4 */ f32 unk6C4;
    /* 0x6C8 */ u8 pad6C8[0x988 - 0x6C8];
    /* 0x988 */ f32 speed;
} CarObj;

typedef struct {
    /* 0x000 */ s16 id;
    /* 0x002 */ u8 pad2[0x1A8 - 0x2];
    /* 0x1A8 */ Mtx4F mtx;
    /* 0x1E8 */ u8 pad1E8[0x1EC - 0x1E8];
    /* 0x1EC */ s32 unk1EC;
} CarInfo;

// what the car code hands this module for one car
typedef struct {
    /* 0x00 */ CarObj *obj;
    /* 0x04 */ CarPhys *phys;
    /* 0x08 */ CarSound *snd;
    /* 0x0C */ CarInfo *info;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 idx;
} CarAudio;

typedef struct {
    CarSound *snd;
    s32 id;
} CarSlot;

// a sound zone (func_caud_03170)
typedef struct SoundZone {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ void *volume;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 sound;
    /* 0x14 */ f32 level;
    /* 0x18 */ struct SoundZone *next;
} SoundZone; // size = 0x1C

typedef struct {
    u8 count;
    s16 *sounds;
} SoundList;

typedef struct {
    u8 sound;
    f32 volume;
    f32 pitch;
} GearSound;

typedef struct {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ s16 type;
} Surface;

typedef struct {
    void (*unload)(void);
    CarSound *(*create)(EngineDef *def, s32 idx);
    void (*restart)(CarAudio *ca);
    void (*update)(CarAudio *ca);
    void (*startSkid)(s32 idx);
    void (*stopSkid)(s32 idx);
    void (*hit)(s32 surface, s32 arg1, s32 arg2);
    s32 (*scrape)(s16 kind, f32 speed);
    u8 (*play3D)(SoundHandle *h, s16 sound, Mtx4F *m, f32 pitch);
    void (*move)(SoundHandle *h, Mtx4F *m, f32 pitch);
    void (*stop)(SoundHandle *h);
    f32 (*doppler)(CarObj *obj, Mtx4F *m, Vec3F *vel, f32 dist);
    void (*stopVoice)(u8 voice, s32 idx);
    void (*mute)(CarSound *snd, s32 idx);
    void (*unmute)(s32 idx);
    s32 (*level)(void);
    void (*unk40)(CarAudio *ca);
    void (*addZone)(void *volume, s32 arg1, s32 arg2, u8 sound, f32 level);
    void (*oneShot)(u8 sound);
    void (*attach)(CarAudio *ca, s32 idx);
    u8 *state;
} CaudInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*play)(SoundHandle *h, s16 sound, s32 prio, f32 volume, f32 pitch);
    void *unk0C[(0x48 - 0xC) / 4];
    f32 (*volume)(void);
    f32 (*unk4C)(void);
    void *unk50;
    void (*stopVoice)(u8 voice);
    void (*unk58)(void);
    void *unk5C;
    s32 (*play2D)(SoundHandle *h, s16 sound, s32 prio, f32 volume);
    s32 (*play3D)(SoundHandle *h, s16 sound, s32 prio, f32 volume, f32 minDist, f32 maxDist, Vec3F *pos);
    void *unk68;
    u8 (*playLoop)(SoundHandle *h, s32 sound, s32 prio, s32 flags);
    void (*stop)(SoundHandle *h);
    void (*start)(SoundHandle *h);
    void (*unk78)(SoundHandle *h, s32 arg1);
    void *unk7C;
    void (*setMatrix)(SoundHandle *h, Mtx4F *m);
    void (*setVolume)(SoundHandle *h, f32 volume);
    void (*setPitch)(SoundHandle *h, f32 pitch);
    void *unk8C;
    void (*setSound)(SoundHandle *h, s16 sound);
    s32 (*getSound)(SoundHandle *h);
    void *unk98[(0xBC - 0x98) / 4];
    s32 (*sampleRate)(s32 sound);
    void *unkC0[(0xCC - 0xC0) / 4];
    void (*init)(SoundHandle *h);
    void (*unkD0)(s32 arg0);
} SndmInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x30 / 4];
    void (*setVolume)(u8 id, f32 volume);
    void *unk34[(0x48 - 0x34) / 4];
    void (*unk48)(u8 id, f32 arg1);
    void *unk4C;
    void (*props)(u8 id, ...);
} EmitInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *m);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    void *unk0C;
    f32 (*lengthSq)(Vec3F *v);
    void *unk14;
    f32 (*dot)(Vec3F *a, Vec3F *b);
} FvecInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*rand)(void);
} MathInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*eval)(Graph *g, f32 x);
} GrphInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*infos)(CarInfo **list);
} ScrnInterface;

// interface table of voltest.o (volt)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*test)(void *v, s32 kind, s32 idx);
} VoltInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x2C / 4];
    Surface *(*surface)(void *wheel);
} CaraInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00[0x54 / 4];
    s32 (*state)(CarObj *obj);
} MotnInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // players
    /* 0x28 */ u8 pad28[0x44 - 0x28];
    /* 0x44 */ s32 unk44; // level
    /* 0x48 */ u8 pad48[0x80 - 0x48];
    /* 0x80 */ f32 unk80; // frame time
    /* 0x84 */ u8 pad84[0x86 - 0x84];
    /* 0x86 */ s16 unk86;
    /* 0x88 */ u8 pad88[0x9C - 0x88];
    /* 0x9C */ s16 unk9C;
} GameState;

extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern GrphInterface *D_80025C68; // uvgrph_rom.o
extern SndmInterface *D_80025C78; // snd.o
extern ScrnInterface *D_80025C88; // scrn.o
extern VoltInterface *D_80025CD4; // voltest.o
extern GameState D_80025CF0;

void func_caud_00314(void);
CarSound *func_caud_0034C(EngineDef *def, s32 idx);
void func_caud_003B0(CarSound *cs, s32 idx);
void func_caud_00550(CarAudio *ca);
void func_caud_00708(CarAudio *ca);
void func_caud_00758(CarAudio *ca);
void func_caud_0090C(CarAudio *ca);
void func_caud_00DB4(CarAudio *ca);
void func_caud_010A4(CarAudio *ca);
void func_caud_015B8(s32 idx);
void func_caud_01698(s32 idx);
void func_caud_0171C(s32 surface, s32 arg1, s32 arg2);
s32 func_caud_01A08(s16 kind, f32 speed);
u8 func_caud_01F24(SoundHandle *h, s16 sound, Mtx4F *m, f32 pitch);
void func_caud_01FF4(SoundHandle *h, Mtx4F *m, f32 pitch);
void func_caud_02044(SoundHandle *h);
f32 func_caud_02070(CarObj *obj, Mtx4F *m, Vec3F *vel, f32 dist);
void func_caud_0218C(u8 voice, s32 idx);
s32 func_caud_022BC(CarPhys *phys);
s32 func_caud_027A8(s32 surface);
s32 func_caud_02994(CarAudio *ca);
f32 func_caud_029F8(CarAudio *ca);
void func_caud_02B20(s32 idx);
void func_caud_02C08(void);
void func_caud_02C10(CarAudio *ca);
void func_caud_02CA4(CarSound *cs, s32 idx);
void func_caud_02DE4(s32 idx);
s32 func_caud_02DF4(void);
void func_caud_02E00(CarAudio *ca);
void func_caud_03044(CarAudio *ca);
void func_caud_03170(void *volume, s32 arg1, s32 arg2, u8 sound, f32 level);
void func_caud_031E0(CarAudio *ca, f32 arg1);
void func_caud_0336C(CarAudio *ca);
void func_caud_0397C(u8 sound);
void func_caud_03A2C(CarAudio *ca, s32 idx);

static s32 D_caud_B00000;
static u8 D_caud_B00004;
static SoundZone *D_caud_B00008;
static CarSlot D_caud_B00010[4];
static CaraInterface *D_caud_B00030;
static f32 D_caud_B00034;
static SoundHandle D_caud_B00038[4];
static SoundHandle D_caud_B00058[4];
static SoundHandle D_caud_B00078;
static SoundHandle D_caud_B00080[4];
static SoundHandle D_caud_B000A0;
static SoundHandle D_caud_B000A8[4];
static SoundHandle D_caud_B000C8;
static SoundHandle D_caud_B000D0;
static SoundHandle D_caud_B000D8;
static SoundHandle D_caud_B000E0;
static SoundHandle D_caud_B000E8;
static SoundHandle D_caud_B000F0;
static SoundHandle D_caud_B000F8[7][2];
static MotnInterface *D_caud_B00168;

static s16 D_caud_D00000[] = { -1 };
static s16 D_caud_D00004[] = { 10 };
static s16 D_caud_D00008[] = { 0x47 };
static s16 D_caud_D0000C[] = { 0x1C };
static s16 D_caud_D00010[] = { 0x1C };
static s16 D_caud_D00014[] = { 6 };
static s16 D_caud_D00018[] = { 6 };
static s16 D_caud_D0001C[] = { 0x45 };
static s16 D_caud_D00020[] = { 0x46 };
static s16 D_caud_D00024[] = { -1 };
static s16 D_caud_D00028[] = { 10 };
static s16 D_caud_D0002C[] = { 0x2B };
static s16 D_caud_D00030[] = { 0x2B };
static s16 D_caud_D00034[] = { 0x2B };
static s16 D_caud_D00038[] = { 0x26 };
static s16 D_caud_D0003C[] = { 9 };
static s16 D_caud_D00040[] = { 0x45 };
static s16 D_caud_D00044[] = { 0x47 };
static SoundList D_caud_D00048[] = {
    { 1, D_caud_D00024 }, { 1, D_caud_D00028 }, { 1, D_caud_D0002C }, { 1, D_caud_D00030 }, { 1, D_caud_D00034 },
    { 1, D_caud_D00038 }, { 1, D_caud_D0003C }, { 1, D_caud_D00040 }, { 1, D_caud_D00044 },
};
static SoundList D_caud_D00090[] = {
    { 1, D_caud_D00000 }, { 1, D_caud_D00004 }, { 1, D_caud_D00008 }, { 1, D_caud_D0000C }, { 1, D_caud_D00010 },
    { 1, D_caud_D00014 }, { 1, D_caud_D00018 }, { 1, D_caud_D0001C }, { 1, D_caud_D00020 },
};
static s16 D_caud_D000D8[] = { 0x1C, 2, 0x6C, 7, 8, 0x54, 0x54, 2, 2, 2, 2, 2, 0x37, 0 };
static GearSound D_caud_D000F4[] = {
    { 0x1C, 0.0f, 1.0f }, { 0x22, 0.5f, 0.5f }, { 0x20, 0.4f, 1.0f }, { 0x1F, 0.6f, 1.0f }, { 0x88, 0.0f, 1.0f },
    { 0x23, 0.7f, 1.0f }, { 0x23, 0.7f, 1.0f }, { 0x1C, 0.0f, 1.0f }, { 0x3C, 1.5f, 1.0f }, { 0x3B, 1.5f, 1.0f },
    { 0x1C, 0.0f, 1.0f }, { 0x58, 0.6f, 0.5f }, { 0x53, 0.7f, 1.0f },
};
static f32 D_caud_D00190[] = { 1.0f, 0.9f, 0.8f, 1.0f, 0.9f, 0.8f, 1.0f, 0.8f, 0.8f, 0.8f, 0.7f, 0.8f, 0.7f, 0.5f };
static f32 D_caud_D001C8[] = { 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 0.9f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
static Graph D_caud_D00200 = {
    6, { { 0.0f, 0.0f }, { 1250.0f, 0.425f }, { 2500.0f, 0.638f }, { 3750.0f, 0.78f }, { 5000.0f, 0.882f }, { 7500.0f, 1.0f } }
};
static s16 D_caud_D002A4 = 0;
static u8 D_caud_D002A8[4] = { 0, 0, 0, 0 };
static u8 D_caud_D002AC[4] = { 0, 0, 0, 0 };
static u8 D_caud_D002B0[4] = { 0, 0, 0, 0 };
static u8 D_caud_D002B4[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
static u8 D_caud_D002B8[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
static s16 D_caud_D002BC = 0;
static f32 D_caud_D002C0 = 0.0f;
static s32 D_caud_D002C4[4] = { 0, 0, 0, 0 };
static s32 D_caud_D002D4 = 0;

void func_caud_00000(CaudInterface *iface) {
    s32 i;
    s32 j;

    uvFtSetCurrent(iface);
    iface->create = func_caud_0034C;
    iface->restart = func_caud_00550;
    iface->update = func_caud_00758;
    iface->startSkid = func_caud_015B8;
    iface->stopSkid = func_caud_01698;
    iface->hit = func_caud_0171C;
    iface->scrape = func_caud_01A08;
    iface->play3D = func_caud_01F24;
    iface->move = func_caud_01FF4;
    iface->unload = func_caud_00314;
    iface->stop = func_caud_02044;
    iface->doppler = func_caud_02070;
    iface->stopVoice = func_caud_0218C;
    iface->mute = func_caud_02CA4;
    iface->unmute = func_caud_02DE4;
    iface->level = func_caud_02DF4;
    iface->unk40 = func_caud_02E00;
    iface->addZone = func_caud_03170;
    iface->oneShot = func_caud_0397C;
    iface->attach = func_caud_03A2C;
    iface->state = &D_caud_B00004;
// IDO's assembler breaks scheduling ties by source line: the 'cara' tag load issues before the
// second group of table addresses only when the lookup carries a line no later than the store of
// slot 0x28 (the first #line uses the uvFtSetCurrent call's); the second #line restores the numbering.
#line 397
    D_caud_B00030 = uvModuleGet('cara');
#line 425
    D_caud_B00168 = uvModuleGet('motn');
    for (i = 0; i < 4; i++) {
        D_80025C78->init(&D_caud_B000A8[i]);
        D_80025C78->init(&D_caud_B00080[i]);
    }
    for (i = 0; i < 7; i++) {
        for (j = 0; j < 2; j++) {
            D_80025C78->init(&D_caud_B000F8[i][j]);
        }
    }
    if (func_caud_02DF4() == 7) {
        D_80025C78->init(&D_caud_B000E0);
        D_80025C78->init(&D_caud_B000E8);
        D_80025C78->unk78(&D_caud_B000E8, 0);
        D_80025C78->init(&D_caud_B000F0);
        D_80025C78->unk78(&D_caud_B000F0, 0);
    }
    D_80025C78->unkD0(1);
    for (i = 0; i < 4; i++) {
        D_caud_B00010[i].snd = NULL;
        D_caud_B00010[i].id = -1;
    }
    D_80025C78->init(&D_caud_B00078);
}

void func_caud_00314(void) {
    D_80025C78->unk58();
    uvModuleRelease('motn');
}

CarSound *func_caud_0034C(EngineDef *def, s32 idx) {
    CarSound *cs;

    cs = _uvMemAllocAlign8(sizeof(CarSound));
    D_80025BFC->identity(&cs->mtx);
    cs->def = def; cs->unk6 = 0x1C;
    func_caud_003B0(cs, idx);
    return cs;
}

void func_caud_003B0(CarSound *cs, s32 idx) {
    if (D_80025CF0.unk24 == 1) {
        D_80025C78->init(&D_caud_B00038[idx]);
        cs->voice0 = D_80025C78->play2D(&D_caud_B00038[idx], cs->def->sound0, 0x7FFF, 1.0f);
        if (cs->voice0 != 0xFF) {
            D_80025C78->setVolume(&D_caud_B00038[idx], 0.0001f);
        }
    } else {
        cs->voice0 = 0xFF;
    }
    D_80025C78->init(&D_caud_B00058[idx]);
    cs->voice1 = D_80025C78->play2D(&D_caud_B00058[idx], cs->def->sound1, 0x7FFF, 1.0f);
    if (cs->voice1 != 0xFF) {
        D_80025C78->setVolume(&D_caud_B00058[idx], 0.0001f);
    }
    cs->voice2 = D_80025C78->playLoop(&D_caud_B00078, 0x1C, 0x19, 0);
    if (cs->voice2 != 0xFF) {
        D_80025C78->setVolume(&D_caud_B00078, 0.0001f);
    }
}

void func_caud_00550(CarAudio *ca) {
    CarSound *cs = ca->snd;

    if (D_80025CF0.unk24 == 1) {
        D_80025C78->stop(&D_caud_B00038[ca->idx]);
        D_80025C78->init(&D_caud_B00038[ca->idx]);
        cs->voice0 = D_80025C78->play2D(&D_caud_B00038[ca->idx], cs->def->sound0, 0x7FFF, 1.0f);
        if (cs->voice0 == 0xFF) {
        } else {
            D_80025C78->setVolume(&D_caud_B00038[ca->idx], 0.0f);
        }
    } else {
        cs->voice0 = 0xFF;
    }
    D_80025C78->stop(&D_caud_B00058[ca->idx]);
    D_80025C78->init(&D_caud_B00058[ca->idx]);
    cs->voice1 = D_80025C78->play2D(&D_caud_B00058[ca->idx], cs->def->sound1, 0x7FFF, 1.0f);
    if (cs->voice1 != 0xFF) {
        D_80025C78->setVolume(&D_caud_B00058[ca->idx], 0.0f);
    }
}

void func_caud_00708(CarAudio *ca) {
    D_caud_B00034 = D_caud_D00190[ca->info->unk1EC];
    func_caud_02B20(ca->idx);
    func_caud_02C10(ca);
}

void func_caud_00758(CarAudio *ca) {
    s32 i;
    CarInfo *infos[4];
    s32 n;
    u16 state;

    n = D_80025C88->infos(infos);
    for (i = 0; i < n; i++) {
        if (D_caud_B00010[i].id == infos[i]->id) {
            D_80025BFC->copy(&D_caud_B00010[i].snd->mtx, &infos[i]->mtx);
        }
    }
    if (D_80025CF0.unk86 == 0 && D_caud_B00004) {
        func_caud_00708(ca);
        D_caud_B00004 = 0;
    }
    state = D_caud_B00168->state(ca->obj);
    if (state == 5 || state == 7 || state == 6) {
        func_caud_02CA4(ca->snd, ca->idx);
    } else {
        func_caud_02DE4(ca->idx);
    }
    if (D_80025CF0.unk86 == 0) {
        if (!D_caud_D002B0[ca->info->id]) {
            D_caud_D002A4 = func_caud_022BC(ca->phys);
            func_caud_0090C(ca);
            func_caud_00DB4(ca);
            func_caud_010A4(ca);
            func_caud_0336C(ca);
        }
    } else {
        func_caud_02CA4(ca->snd, ca->idx);
    }
}

// the engine rumble loop, its gear sound and the one-off sound at a spot of level 7
void func_caud_0090C(CarAudio *ca) {
    s16 state;
    f32 f;
    f32 vol;
    s32 pad;
    f32 x;
    f32 y;
    f32 z;
    Mtx4F m2;
    Mtx4F m1;
    f32 speed;
    s16 surface;

    state = D_caud_D002A4;
    speed = ca->obj->speed;
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    D_80025BFC->copy(&m2, &ca->obj->mtx);
    x = m2.m[3][0];
    y = m2.m[3][1];
    z = m2.m[3][2];
    if (func_caud_02DF4() == 7 && x < -717.57f && x > -777.57f && y < 408.15f && y > 348.15f && z < 285.5f &&
        z > 280.0f) {
        func_caud_03044(ca);
    } else {
        D_80025C78->stop(&D_caud_B000E0);
    }
    if (speed == 0.0f || (D_80025CF0.unk86 != 0 && D_80025CF0.unk9C == 0)) {
        D_80025C78->setVolume(&D_caud_B00078, 0.0f);
        return;
    }
    surface = func_caud_022BC(ca->phys);
    if ((surface == 8 || surface == 9) && func_caud_02DF4() != 8 && func_caud_02DF4() != 6) {
        func_caud_02E00(ca);
        return;
    }
    if (state != ca->snd->state) {
        ca->snd->state = state;
        D_80025C78->setSound(&D_caud_B00078, D_caud_D000F4[state].sound);
        if ((state == 8 || state == 9) && func_caud_02DF4() != 8 && func_caud_02DF4() != 6) {
            state = 0;
            D_80025C78->setSound(&D_caud_B00078, D_caud_D000F4[state].sound);
        }
        D_80025C78->setPitch(&D_caud_B00078, D_caud_D000F4[state].pitch);
    }
    f = 2.0f * (speed * 0.0125f);
    if (f < 0.5f) {
        f = 0.5f;
    } else if (f > 1.0f) {
        f = 1.0f;
    }
    if (speed >= 0.5f) {
        vol = D_caud_D000F4[state].volume * f * D_caud_B00034;
        if (vol < 0.5f) {
            vol = 0.5f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        D_80025C78->setVolume(&D_caud_B00078, D_80025C78->volume() * (vol * 0.8f));
    } else {
        D_80025C78->setVolume(&D_caud_B00078, 0.0f);
    }
    D_80025BFC->copy(&m1, &ca->obj->mtx);
    D_80025C78->setMatrix(&D_caud_B00078, &m1);
    D_80025C78->start(&D_caud_B00078);
}

// the two engine loops: pitch from the engine speed, volume from the rpm graph
void func_caud_00DB4(CarAudio *ca) {
    f32 rpm;
    EngineDef *def;
    f32 pitch;
    f32 vol;
    f32 scale;

    rpm = ca->phys->engine->rpm;
    def = ca->snd->def;
    if (D_80025CF0.unk86 != 0) {
        func_caud_02CA4(ca->snd, ca->idx);
        return;
    }
    if (D_80025CF0.unk24 == 1) {
        pitch = (rpm / 8000.0f) * (def->pitch0Max - def->pitch0Min) + def->pitch0Min;
        if (pitch < def->pitch0Min) {
            pitch = def->pitch0Min;
        } else if (pitch > def->pitch0Max) {
            pitch = def->pitch0Max;
        }
        D_80025C78->setPitch(&D_caud_B00038[ca->idx], pitch);
        vol = D_80025C68->eval(&D_caud_D00200, 8000.0f - rpm) * D_caud_B00034;
        scale = D_caud_D001C8[ca->phys->unk410];
        D_80025C78->setVolume(&D_caud_B00038[ca->idx], vol * scale);
        if (vol <= 0.1) {
            D_80025C78->start(&D_caud_B00038[ca->idx]);
        }
    }
    pitch = (rpm / 8000.0f) * (def->pitch1Max - def->pitch1Min) + def->pitch1Min;
    if (pitch < def->pitch1Min) {
        pitch = def->pitch1Min;
    } else if (pitch > def->pitch1Max) {
        pitch = def->pitch1Max;
    }
    D_80025C78->setPitch(&D_caud_B00058[ca->idx], pitch);
    vol = D_80025C68->eval(&D_caud_D00200, rpm) * D_caud_B00034;
    scale = D_caud_D001C8[ca->phys->unk410];
    D_80025C78->setVolume(&D_caud_B00058[ca->idx], vol * scale);
    if (vol <= 0.1) {
        D_80025C78->start(&D_caud_B00058[ca->idx]);
    }
}

// the tyre squeal loop
void func_caud_010A4(CarAudio *ca) {
    u8 sound;
    f32 vol;

    D_caud_D002C0 = 1.6f;
    if (!D_caud_D002A8[ca->idx]) {
        D_80025C78->setVolume(&D_caud_B000A8[ca->idx], 0.0f);
        func_caud_0218C(D_caud_B000A8[ca->idx].voice, ca->idx);
        D_caud_D002C4[ca->idx] = 0;
        if (func_caud_02994(ca)) {
            sound = D_caud_D000D8[D_caud_D002A4];
            if (ca->phys->unk3A8 > 0.0f) {
                if (D_caud_D002C4[ca->idx] == 0) {
                    vol = func_caud_029F8(ca) * (D_caud_D002C0 * D_caud_B00034);
                    if (vol < 0.5f) {
                        vol = 0.5f;
                    } else if (vol > 1.0f) {
                        vol = 1.0f;
                    }
                    D_caud_D002B4[ca->idx] = D_80025C78->play2D(&D_caud_B000A8[ca->idx], sound, 1000,
                                                                D_80025C78->volume() * (vol * 0.9f));
                    if (D_caud_D002B4[ca->idx] == 0xFF) {
                        return;
                    }
                }
            } else if (D_caud_D002B4[ca->idx] != 0xFF) {
                D_80025C78->setVolume(&D_caud_B000A8[ca->idx], 0.0f);
                func_caud_0218C(D_caud_B000A8[ca->idx].voice, ca->idx);
                D_caud_D002C4[ca->idx] = 0;
            }
            D_caud_D002BC = sound;
            D_caud_D002A8[ca->idx] = TRUE;
        }
    } else {
        if (!func_caud_02994(ca)) {
            D_80025C78->setVolume(&D_caud_B000A8[ca->idx], 0.0f);
            func_caud_0218C(D_caud_B000A8[ca->idx].voice, ca->idx);
            D_caud_D002C4[ca->idx] = 0;
            return;
        }
        if (D_caud_D002BC != D_caud_D000D8[D_caud_D002A4]) {
            D_caud_D002BC = D_caud_D000D8[D_caud_D002A4];
            D_80025C78->setSound(&D_caud_B000A8[ca->idx], D_caud_D002BC);
            vol = func_caud_029F8(ca) * (D_caud_D002C0 * D_caud_B00034);
            if (vol < 0.5f) {
                vol = 0.5f;
            } else if (vol > 1.0f) {
                vol = 1.0f;
            }
            D_80025C78->setVolume(&D_caud_B000A8[ca->idx], D_80025C78->volume() * (vol * 0.9f));
            D_80025C78->start(&D_caud_B000A8[ca->idx]);
            return;
        }
        if (D_caud_D002C4[ca->idx] == 0) {
            vol = func_caud_029F8(ca) * (D_caud_D002C0 * D_caud_B00034);
            if (vol < 0.5f) {
                vol = 0.5f;
            } else if (vol > 1.0f) {
                vol = 1.0f;
            }
            D_80025C78->setVolume(&D_caud_B000A8[ca->idx], D_80025C78->volume() * (vol * 0.9f));
        }
    }
}

void func_caud_015B8(s32 idx) {
    f32 vol;

    if (!D_caud_D002AC[idx]) {
        vol = 0.7f * D_caud_B00034;
        D_caud_D002B8[idx] = D_80025C78->play(&D_caud_B00080[idx], 0x21, 0x5DC, D_80025C78->volume() * (vol * 0.8f), 1.0f);
        if (D_caud_D002B8[idx] != 0xFF) {
            D_caud_D002AC[idx] = TRUE;
        }
    }
}

void func_caud_01698(s32 idx) {
    if (D_caud_D002AC[idx] && D_caud_D002B8[idx] != 0xFF) {
        D_80025C78->setVolume(&D_caud_B00080[idx], 0.0f);
        func_caud_0218C(D_caud_B00080[idx].voice, idx);
    }
}

// a collision sound for the surface the car hit, plus the extra sounds some surfaces trigger
void func_caud_0171C(s32 surface, s32 arg1, s32 arg2) {
    f32 pitch;
    f32 vol;
    s16 sound;
    u8 voice;

    D_80025C78->init(&D_caud_B000A0);
    sound = func_caud_027A8(surface);
    if (sound != 0xFF) {
        voice = D_80025C78->playLoop(&D_caud_B000A0, sound, 0x6590, 0x30);
        if (voice != 0xFF) {
            D_80025BF4->props(voice, 2, 20.0f, 1, 0.0f, 0);
            vol = 1.0f;
            if (vol < 0.45f) {
                vol = 0.45f;
            }
            D_80025C78->setVolume(&D_caud_B000A0, D_80025C78->volume() * (vol * D_caud_B00034));
            pitch = D_80025C78->sampleRate(D_80025C78->getSound(&D_caud_B000A0)) / 22050.0f;
            if (pitch < 0.0001f) {
                pitch = 0.0001f;
            } else if (pitch > 2.0f) {
                pitch = 2.0f;
            }
            D_80025C78->setPitch(&D_caud_B000A0, pitch);
            D_80025C78->start(&D_caud_B000A0);
            if (func_caud_02DF4() == 5 && sound == 0x29) {
                func_caud_0397C(0xF);
            }
            if (func_caud_02DF4() == 10 && sound == 0x57) {
                func_caud_0397C(0x57);
            }
            if (func_caud_02DF4() == 9 && sound == 0x27) {
                func_caud_0397C(0x34);
                func_caud_0397C(0x39);
                func_caud_0397C(0x87);
            }
            if (sound == 0x7D || sound == 0x7E || sound == 0x7F) {
                func_caud_0397C(0x4D);
            }
            if (sound == 0x7F) {
                func_caud_0397C(0xED);
            }
            if (sound == 0xB5) {
                func_caud_0397C(0x4D);
            }
        }
    }
}

// a scrape sound picked at random from the list for this kind: soft below speed 10
s32 func_caud_01A08(s16 kind, f32 speed) {
    f32 vol;
    f32 pitch;
    s16 n;
    u8 sound;

    D_80025C78->init(&D_caud_B000D0);
    D_80025C78->unk78(&D_caud_B000D0, 0);
    D_80025C78->init(&D_caud_B000D8);
    D_80025C78->unk78(&D_caud_B000D8, 0);
    if (speed < 10.0f) {
        vol = speed * 0.75f;
        if (vol < 0.6f) {
            vol = 0.6f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        n = D_80025C2C->rand() * D_caud_D00090[kind].count;
        if (n == D_caud_D00090[kind].count) {
            n--;
        }
        if (D_caud_D00090[kind].sounds[n] != -1) {
            pitch = D_80025C78->sampleRate(D_caud_D00090[kind].sounds[n]) / 22050.0f;
            if (pitch < 0.0001f) {
                pitch = 0.0001f;
            } else if (pitch > 2.0f) {
                pitch = 2.0f;
            }
            D_80025C78->setPitch(&D_caud_B000D0, pitch);
            D_80025C78->stop(&D_caud_B000D0);
            D_80025C78->init(&D_caud_B000D0);
            if (D_80025C78->play(&D_caud_B000D0, D_caud_D00090[kind].sounds[n], 2500,
                                 D_80025C78->volume() * (vol * D_caud_B00034 * 0.8f), pitch) == 0xFF) {
                return FALSE;
            }
        }
    } else {
        vol = speed * 0.75f;
        if (vol < 0.6f) {
            vol = 0.6f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        n = D_80025C2C->rand() * D_caud_D00048[kind].count;
        if (n == D_caud_D00048[kind].count) {
            n--;
        }
        if (D_caud_D00048[kind].sounds[n] != -1) {
            pitch = D_80025C78->sampleRate(D_caud_D00048[kind].sounds[n]) / 22050.0f;
            if (pitch < 0.0001f) {
                pitch = 0.0001f;
            } else if (pitch > 2.0f) {
                pitch = 2.0f;
            }
            D_80025C78->setPitch(&D_caud_B000D8, pitch);
            if (speed < 20.0f) {
                sound = 0x9D;
            } else {
                sound = D_caud_D00048[kind].sounds[n];
            }
            D_80025C78->stop(&D_caud_B000D8);
            D_80025C78->init(&D_caud_B000D8);
            if (D_80025C78->play(&D_caud_B000D8, sound, 4000, D_80025C78->volume() * (vol * D_caud_B00034 * 0.8f),
                                 pitch) == 0xFF) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

u8 func_caud_01F24(SoundHandle *h, s16 sound, Mtx4F *m, f32 pitch) {
    s32 pad;
    Vec3F pos;

    pos.x = m->m[3][0];
    pos.y = m->m[3][1];
    pos.z = m->m[3][2];
    if (D_80025C78->play3D(h, sound, 5000, D_80025C78->volume() * 0.8f, 2.0f, 50.0f, &pos) == 0xFF) {
        return 0xFF;
    }
    D_80025C78->setPitch(h, pitch);
    return h->voice;
}

void func_caud_01FF4(SoundHandle *h, Mtx4F *m, f32 pitch) {
    D_80025C78->setMatrix(h, m);
    D_80025C78->setPitch(h, pitch);
}

void func_caud_02044(SoundHandle *h) {
    D_80025C78->stop(h);
}

// doppler factor for a listener at m moving with vel
f32 func_caud_02070(CarObj *obj, Mtx4F *m, Vec3F *vel, f32 dist) {
    Vec3F d;
    f32 v;

    d.x = m->m[3][0] - ((Vec3F *)&obj->pad0[0x618])->x;
    d.y = m->m[3][1] - ((Vec3F *)&obj->pad0[0x618])->y;
    d.z = m->m[3][2] - ((Vec3F *)&obj->pad0[0x618])->z;
    if (D_80025C04->lengthSq(&d) < dist * dist) {
        return 1.0f;
    }
    D_80025C04->normal(&d, &d);
    v = 0.0f;
    v += D_80025C04->dot(&d, vel);
    v -= D_80025C04->dot(&d, (Vec3F *)&obj->pad0[0x9D8]);
    return (333.0f - v) / (333.0f + v);
}

void func_caud_0218C(u8 voice, s32 idx) {
    if (D_caud_D002AC[idx] && voice == D_caud_D002B8[idx]) {
        D_80025C78->stop(&D_caud_B00080[idx]);
        D_80025C78->init(&D_caud_B00080[idx]);
        D_caud_D002AC[idx] = FALSE;
        D_caud_D002B8[idx] = 0xFF;
    } else if (D_caud_D002A8[idx] && voice == D_caud_D002B4[idx]) {
        D_80025C78->stop(&D_caud_B000A8[idx]);
        D_80025C78->init(&D_caud_B000A8[idx]);
        D_caud_D002A8[idx] = FALSE;
        D_caud_D002B4[idx] = 0xFF;
    }
}

// the engine sound state from the surfaces under the four wheels
s32 func_caud_022BC(CarPhys *phys) {
    Surface *s0;
    Surface *s1;
    Surface *s2;
    Surface *s3;

    s0 = D_caud_B00030->surface(phys->wheels[0]);
    s1 = D_caud_B00030->surface(phys->wheels[1]);
    s2 = D_caud_B00030->surface(phys->wheels[2]);
    s3 = D_caud_B00030->surface(phys->wheels[3]);
    if (s0->type == 4) {
        return 4;
    }
    if (s1->type == 4) {
        return 4;
    }
    if (s2->type == 4) {
        return 4;
    }
    if (s3->type == 4) {
        return 4;
    }
    if (s0->type == 5) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s0->type == 5) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s1->type == 5) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s2->type == 5) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s3->type == 5) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s0->type == 6) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s1->type == 6) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s2->type == 6) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s3->type == 6) {
        if (func_caud_02DF4() == 7) {
            return 5;
        }
        return 2;
    }
    if (s0->type == 12) {
        return 12;
    }
    if (s1->type == 12) {
        return 12;
    }
    if (s2->type == 12) {
        return 12;
    }
    if (s3->type == 12) {
        return 12;
    }
    if (s0->type == 3) {
        return 3;
    }
    if (s1->type == 3) {
        return 3;
    }
    if (s2->type == 3) {
        return 3;
    }
    if (s3->type == 3) {
        return 3;
    }
    if (s0->type == 2) {
        return 2;
    }
    if (s1->type == 2) {
        return 2;
    }
    if (s2->type == 2) {
        return 2;
    }
    if (s3->type == 2) {
        return 2;
    }
    if (s0->type == 8) {
        return 8;
    }
    if (s1->type == 8) {
        return 8;
    }
    if (s2->type == 8) {
        return 8;
    }
    if (s3->type == 8) {
        return 8;
    }
    if (s0->type == 9) {
        return 9;
    }
    if (s1->type == 9) {
        return 9;
    }
    if (s2->type == 9) {
        return 9;
    }
    if (s3->type == 9) {
        return 9;
    }
    if (s0->type == 7) {
        return 7;
    }
    if (s1->type == 7) {
        return 7;
    }
    if (s2->type == 7) {
        return 7;
    }
    if (s3->type == 7) {
        return 7;
    }
    if (s0->type == 10) {
        return 10;
    }
    if (s1->type == 10) {
        return 10;
    }
    if (s2->type == 10) {
        return 10;
    }
    if (s3->type == 10) {
        return 10;
    }
    if (s0->type == 11) {
        return 11;
    }
    if (s1->type == 11) {
        return 11;
    }
    if (s2->type == 11) {
        return 11;
    }
    if (s3->type == 11) {
        return 11;
    }
    if (s0->type == 1) {
        return 1;
    }
    if (s1->type == 1) {
        return 1;
    }
    if (s2->type == 1) {
        return 1;
    }
    if (s3->type == 1) {
        return 1;
    }
    return 0;
}

// the collision sound of a surface, 0xFF for none
s32 func_caud_027A8(s32 surface) {
    switch (surface) {
        case 0x70:
        case 0x7E:
        case 0x85:
        case 0x86:
        case 0xBE:
        case 0xD4:
        case 0xF2:
        case 0x15A:
            return 0x28;
        case 0x3B:
        case 0xC0:
        case 0xFD:
            return 0x2A;
        case 0x9:
        case 0x13B:
            return 0x2C;
        case 0x8E:
        case 0xF8:
            return 0x29;
        case 0x88:
        case 0x8A:
            return 0x27;
        case 0x125:
            return 9;
        case 0x7C:
        case 0xD5:
        case 0x135:
        case 0x173:
        case 0x174:
            return 6;
        case 0x12A:
            return 0x35;
        case 0x127:
            return 0x19;
        case 0xC2:
        case 0xC3:
        case 0x131:
        case 0x172:
            return 0x1A;
        case 0x98:
        case 0xE6:
        case 0xE7:
        case 0xEA:
        case 0xF4:
        case 0x15E:
        case 0x19D:
            return 0x1E;
        case 0x30:
        case 0x163:
            return 0x10;
        case 0x122:
        case 0x123:
            return 0x38;
        case 0x12F:
            return 0x36;
        case 0xC5:
            return 0x32;
        case 0x10:
        case 0xB4:
        case 0xB6:
            return 0x34;
        case 0x80:
        case 0xBB:
        case 0xF6:
            return 0x39;
        case 0x83:
        case 0x84:
        case 0xAA:
        case 0xE0:
            return 0x42;
        case 0xD9:
        case 0xE3:
        case 0x16F:
            return 0x40;
        case 0x167:
        case 0x168:
            return 0x41;
        case 0x11:
            return 0x57;
        case 0x10C:
            return 0x6A;
        case 0x106:
            return 0x86;
        case 0x108:
            return 0x87;
        case 0xB:
            return 0x7D;
        case 0x3D:
            return 0x7E;
        case 0x32:
            return 0x7F;
        case 0x19F:
            return 0xB5;
        case 0x77:
        case 0x10E:
        case 0x110:
        case 0x112:
        case 0x114:
        case 0x116:
        case 0x118:
        case 0x139:
            return 0x4D;
        case 0xCC:
        case 0xCD:
        case 0xCF:
            return 0x27;
        case 0xD2:
        case 0xD3:
            return 0x9A;
        case 0x31:
        default:
            return 0xFF;
    }
}

s32 func_caud_02994(CarAudio *ca) {
    WheelContact **c = ca->phys->contacts;

    if (c[0] != NULL) {
        return TRUE;
    }
    if (c[1] != NULL) {
        return TRUE;
    }
    if (c[2] != NULL) {
        return TRUE;
    }
    if (c[3] != NULL) {
        return TRUE;
    }
    return FALSE;
}

// the tyre squeal volume: the heaviest wheel load scaled by the sideways slip
f32 func_caud_029F8(CarAudio *ca) {
    WheelContact **c;
    f32 slip;
    f32 f;
    f32 load;
    s32 i;

    load = 0;
    c = ca->phys->contacts;
    slip = (ca->phys->unk3B8 > 0.0f) ? ca->phys->unk3B8 : -ca->phys->unk3B8;
    f = slip / 5.0f;
    if (f < 0.1) {
        f = 0.1f;
    } else if (f > 1.0f) {
        f = 1.0f;
    }
    for (i = 0; i < 4; i++) {
        if (c[i] != NULL && c[i]->load > load) {
            load = c[i]->load;
        }
    }
    load *= f;
    return load;
}

void func_caud_02B20(s32 idx) {
    f32 vol;

    D_caud_D002C0 = 1.6f;
    if (D_caud_D002A8[idx]) {
        vol = D_caud_D002C0 * D_caud_B00034;
        if (vol < 0.5f) {
            vol = 0.5f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        D_80025BF4->setVolume(D_caud_D002B4[idx], D_80025C78->volume() * (vol * 0.8f));
    }
}

void func_caud_02C08(void) {
}

void func_caud_02C10(CarAudio *ca) {
    f32 vol;

    vol = D_80025C78->volume() * (D_caud_B00034 * 0.8f);
    D_80025BF4->setVolume(ca->snd->voice0, vol);
    D_80025BF4->setVolume(ca->snd->voice1, vol);
}

void func_caud_02CA4(CarSound *cs, s32 idx) {
    D_80025C78->setVolume(&D_caud_B00078, 0.0001f);
    D_80025C78->setVolume(&D_caud_B00058[idx], 0.0001f);
    if (D_80025CF0.unk24 == 1) {
        D_80025C78->setVolume(&D_caud_B00038[idx], 0.0001f);
        D_80025C78->setPitch(&D_caud_B00038[idx], cs->def->pitch0Min);
    }
    if (D_caud_D002A8[idx]) {
        D_80025C78->stopVoice(D_caud_D002B4[idx]);
    }
    if (D_caud_D002AC[idx]) {
        D_80025C78->stopVoice(D_caud_D002B8[idx]);
    }
    D_caud_D002B0[idx] = TRUE;
}

void func_caud_02DE4(s32 idx) {
    D_caud_D002B0[idx] = FALSE;
}

s32 func_caud_02DF4(void) {
    return D_80025CF0.unk44;
}

// gravel crunches, one every four units of distance driven on gravel
void func_caud_02E00(CarAudio *ca) {
    static f32 D_caud_D002D8 = 0.0f;
    f32 vol;
    f32 speed;

    D_caud_D002D8 += ca->obj->unk6C4 * D_80025CF0.unk80;
    while (D_caud_D002D8 > 4.0f) {
        D_80025C78->init(&D_caud_B000C8);
        if (D_80025C78->playLoop(&D_caud_B000C8, 0x11, 3000, 0x30) == 0xFF) {
            D_caud_D002D8 -= 4.0f;
            return;
        }
        D_80025C78->unk78(&D_caud_B000C8, 0);
        D_80025C78->setMatrix(&D_caud_B000C8, &ca->obj->mtx);
        speed = ca->obj->unk6C4;
        vol = 2.0f * (speed * 0.75f) * D_caud_B00034;
        if (vol < 0.4f) {
            vol = 0.4f;
        } else if (vol > 0.8f) {
            vol = 0.8f;
        }
        D_80025C78->setVolume(&D_caud_B000C8, D_80025C78->volume() * vol);
        D_80025C78->setPitch(&D_caud_B000C8, D_80025C2C->rand() + 0.5f);
        D_80025C78->start(&D_caud_B000C8);
        D_caud_D002D8 -= 4.0f;
    }
}

// the one-off sound at the spot of level 7 (func_caud_0090C)
void func_caud_03044(CarAudio *ca) {
    s32 pad;
    Mtx4F m;

    D_80025BFC->identity(&m);
    m.m[3][0] = -747.57f;
    m.m[3][1] = 378.15f;
    m.m[3][2] = 284.0f;
    if (D_80025C78->playLoop(&D_caud_B000E0, 0x1D, 3000, 0) != 0xFF) {
        D_80025C78->unk78(&D_caud_B000E0, 0);
        D_80025C78->setMatrix(&D_caud_B000E0, &m);
        D_80025C78->setVolume(&D_caud_B000E0, D_80025C78->volume() * 0.8f);
        D_80025C78->setPitch(&D_caud_B000E0, 0.5f);
        D_80025C78->start(&D_caud_B000E0);
    }
}

void func_caud_03170(void *volume, s32 arg1, s32 arg2, u8 sound, f32 level) {
    SoundZone *z;

    z = _uvMemAllocAlign8(sizeof(SoundZone));
    z->unk0 = 0;
    z->volume = volume;
    z->unk8 = arg1;
    z->unkC = arg2;
    z->sound = sound;
    z->level = level;
    z->next = D_caud_B00008;
    D_caud_B00008 = z;
}

void func_caud_031E0(CarAudio *ca, f32 arg1) {
    if (D_80025CF0.unk24 == 1) {
        if (D_caud_B00038[ca->idx].voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B00038[ca->idx].voice, arg1);
        }
        if (D_caud_B00058[ca->idx].voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B00058[ca->idx].voice, arg1);
        }
        if (D_caud_B00078.voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B00078.voice, arg1);
        }
        if (D_caud_B000D0.voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B000D0.voice, arg1);
        }
        if (D_caud_B000D8.voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B000D8.voice, arg1);
        }
        if (D_caud_B00080[ca->idx].voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B00080[ca->idx].voice, arg1);
        }
        if (D_caud_B000A0.voice != 0xFF) {
            D_80025BF4->unk48(D_caud_B000A0.voice, arg1);
        }
    }
}

// the ambient zone loops: a zone whose volume holds the player plays its sound at the car
void func_caud_0336C(CarAudio *ca) {
    static u8 D_caud_B00170[4][2];
    static u8 D_caud_B00178;
    s32 pad;
    u8 voices[4][2];
    Mtx4F mtx[4];
    SoundZone *z;
    s32 i;
    s32 k;
    s32 prio;
    s32 player;
    s32 pad2;
    f32 pitch;
    Mtx4F m;

    player = ca->phys->player;
    i = 0;
    if (ca->idx == 2 || ca->idx == 3) {
        return;
    }
    if (player == 0) {
        D_caud_B00178 = 0;
    }
    for (k = 0; k < 4; k++) {
        voices[k][0] = voices[k][1] = 0xFF;
        D_80025BFC->identity(&mtx[k]);
        D_80025BFC->copy(&mtx[k], &ca->phys->mtx);
    }
    for (z = D_caud_B00008; z != NULL; z = z->next, i++) {
        if (z->unk0 == 0) {
            if (D_80025CD4->test(z->volume, 2, ca->phys->player)) {
                if (z->unk8 != 0 && z->sound != 0x1C && !D_caud_B00170[i][ca->idx]) {
                    prio = 0x18;
                    if (z->sound != 0x14) {
                        D_80025C78->init(&D_caud_B000F8[i][ca->idx]);
                        prio = 0x38;
                    }
                    voices[i][ca->idx] = D_80025C78->playLoop(&D_caud_B000F8[i][ca->idx], z->sound, 25000, prio);
                    if (voices[i][ca->idx] == 0xFF) {
                        return;
                    }
                    if (z->sound == 0x14) {
                        D_80025C78->unk78(&D_caud_B000F8[i][ca->idx], 0);
                        D_80025BFC->identity(&m);
                        m.m[3][0] = -678.8f;
                        m.m[3][1] = 849.1f;
                        m.m[3][2] = 190.3f;
                        D_80025C78->setMatrix(&D_caud_B000F8[i][ca->idx], &m);
                        D_80025BF4->props(D_caud_B000F8[i][ca->idx].voice, 1, 50.0f, 2, 270.0f, 0);
                    } else {
                        D_80025C78->setMatrix(&D_caud_B000F8[i][ca->idx], &mtx[i]);
                        D_80025BF4->props(D_caud_B000F8[i][ca->idx].voice, 1, 150.0f, 2, 300.0f, 0);
                    }
                    D_80025C78->setVolume(&D_caud_B000F8[i][ca->idx], z->level);
                    if (z->sound == 0x14) {
                        D_80025C78->setPitch(&D_caud_B000F8[i][ca->idx], 1.0f);
                    } else {
                        pitch = D_80025C78->sampleRate(D_80025C78->getSound(&D_caud_B000F8[i][ca->idx])) / 22050.0f;
                        if (pitch < 0.0001f) {
                            pitch = 0.0001f;
                        } else if (pitch > 2.0f) {
                            pitch = 2.0f;
                        }
                        D_80025C78->setPitch(&D_caud_B000F8[i][ca->idx], pitch);
                    }
                    D_80025C78->start(&D_caud_B000F8[i][ca->idx]);
                    if (z->sound != 0x14) {
                        D_caud_B00170[i][ca->idx] = TRUE;
                    }
                }
                if (z->unkC != 0 && D_80025CF0.unk24 < 2) {
                    if (D_caud_D002D4 == 0) {
                        D_80025C78->unkD0(1);
                        D_caud_D002D4 = 1;
                    }
                    if (func_caud_02DF4() == 7) {
                        func_caud_031E0(ca, 0.3f);
                    }
                    if (func_caud_02DF4() == 8 || func_caud_02DF4() == 10) {
                        func_caud_031E0(ca, 0.2f);
                    }
                }
            } else {
                if (z->unk8 != 0 && z->sound != 0x1C) {
                    if (z->sound == 0x14) {
                        D_caud_B00178++;
                        if (D_80025CF0.unk24 == D_caud_B00178) {
                            D_80025C78->stop(&D_caud_B000F8[i][ca->idx]);
                        }
                    }
                    if (z->sound != 0x14) {
                        D_caud_B00170[i][ca->idx] = FALSE;
                    }
                }
                if (z->unkC != 0 && D_80025CF0.unk24 < 2) {
                    D_caud_D002D4 = 0;
                    func_caud_031E0(ca, 0.0f);
                }
            }
        }
    }
}

void func_caud_0397C(u8 sound) {
    static SoundHandle D_caud_B00180;
    f32 pitch;

    pitch = D_80025C78->sampleRate(sound) / 22050.0f;
    D_80025C78->init(&D_caud_B00180);
    D_80025C78->play(&D_caud_B00180, sound, 0x7FFF, D_80025C78->unk4C(), pitch);
}

void func_caud_03A2C(CarAudio *ca, s32 idx) {
    if (idx < 4) {
        D_caud_B00010[idx].snd = ca->snd; D_caud_B00010[idx].id = idx;
        D_80025BFC->copy(&D_caud_B00010[idx].snd->mtx, &ca->info->mtx);
    }
}

struct {
    u16 size;
    u16 unk2;
    void (*entry)(CaudInterface *);
    s32 unk8;
    s32 unkC;
} D_caud_D002DC = { 0x54, 0, func_caud_00000, 0, 0 };

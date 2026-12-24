// uvemitter_rom.o: engine sound emitters (EMIT). Emitters are positioned sound sources mixed
// onto a small pool of sound-player voices by priority; the playlist logic follows Pilotwings 64's
// src/kernel/audio_emitter.c (uvEmitterFlush, uvEmitter_80201D08, _uvaUpdatePlayList,
// _uvaPlaylistRemove, _uvaPlay, _uvaStartVoice, _uvaUpdateVoice, _uvaStopVoice;
// Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md). Beetle sizes the pools at run time, takes
// listener positions from the AEAR module and adds a doppler factor and sound groups.
//
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef union {
    float m[4][4];
} Mtx4F;

typedef struct {
    union {
        struct { f32 x, y, z; };
        f32 f[3];
    };
} Vec3F;

typedef struct {
    Vec3F p0;           // 0x00: line source start
    Vec3F p1;           // 0x0C: line source end
    Vec3F dir;          // 0x18: unit vector p0 -> p1
    Vec3F pos;          // 0x24
    f32 vol;            // 0x30
    s32 priority;       // 0x34
    u8 sound;           // 0x38
    f64 lastTime;       // 0x40
    Vec3F prevPos;      // 0x48
    f32 doppler;        // 0x54
    s32 playAt;         // 0x58
    f32 near;           // 0x5C
    f32 far;            // 0x60
    s32 attr;           // 0x64
    f32 pitch;          // 0x68
    f32 pan;            // 0x6C
    f32 mix;            // 0x70
    f32 playPitch;      // 0x74
    s32 playState;      // 0x78
    s32 playVolume;     // 0x7C
    u8 playVoice;       // 0x80
    u8 playPan;         // 0x81
    u8 playMix;         // 0x82
    u8 playTimeout;     // 0x83
    s32 state;          // 0x84
    u8 inUse;           // 0x88
} Emitter; // size 0x90

// audio configuration block returned by func_80003B64(4)
typedef struct {
    u16 numEmitters;
    u16 numVoices;
    u16 maxEvents;
    s32 heapSize;
    void *heap;
} EmitterConfig;

// MATH module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
} MathInterface;

// FVEC module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*set)(Vec3F *, f32, f32, f32);
    s32 (*normal)(Vec3F *, Vec3F *);
    f32 (*length)(Vec3F *);
    void *unk10;
    void *unk14;
    f32 (*dot)(Vec3F *, Vec3F *);
    void (*copy)(Vec3F *, Vec3F *);
    f32 (*scalarProj)(Vec3F *, Vec3F *);
    void *unk24;
    void *unk28;
    void *unk2C;
    void *unk30;
    void (*sub)(Vec3F *, Vec3F *, Vec3F *);
    void (*scale)(Vec3F *, Vec3F *, f32);
} FvecInterface;

// FMTX module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04[6];
    void (*identity)(Mtx4F *);
} FmtxInterface;

// AMGR module interface, as far as this module uses it
typedef struct {
    void *unk00[6];
    void (*getSfxVolume)(f32 *);
    void *unk1C[3];
    void (*getMode)(s32 *);
    void *unk2C;
    void (*getMix)(f32 *);
} AmgrInterface;

// AEAR module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04;
    void (*unk08)(u16, Vec3F *);
    void *unk0C;
    void (*unk10)(u16, Vec3F *);
    void *unk14;
    void *unk18;
    void (*unk1C)(u16, Vec3F *);
    void *unk20;
    s32 (*unk24)(s32, Emitter *); // returns the listener ids; the low half selects the listener
} AearInterface;

// interface table this module fills (COMM header size 0x98)
typedef struct {
    void (*unk00)(void);
    u8 (*unk04)(void);
    void (*unk08)(u8);
    void (*unk0C)(u8, u8);
    u8 (*unk10)(u8);
    void (*unk14)(u8, Vec3F *);
    void (*unk18)(u8, Mtx4F *);
    void (*unk1C)(u8, Vec3F *);
    void (*unk20)(u8, Mtx4F *);
    void (*unk24)(u8, Vec3F);
    void (*unk28)(u8, Vec3F *);
    void (*unk2C)(u8, Vec3F, Vec3F);
    void (*unk30)(u8, f32);
    f32 (*unk34)(u8);
    void (*unk38)(u8, f32);
    f32 (*unk3C)(u8);
    void (*unk40)(u8, f32);
    f32 (*unk44)(u8);
    void (*unk48)(u8, f32);
    void (*unk4C)(u8, s32);
    void (*unk50)(u8, ...);
    void (*unk54)(u8);
    void (*unk58)(u8, s32);
    void (*unk5C)(u8);
    void (*unk60)(u8);
    void (*unk64)(s16);
    void (*unk68)(void);
    void (*unk6C)(s32);
    s32 (*unk70)(u8);
    s32 (*unk74)(u8);
    s32 (*unk78)(s32 *, s32 *);
    s16 (*unk7C)(void);
    void (*unk80)(void);
    void (*unk84)(void);
    void (*unk88)(u8 *);
    void (*unk8C)(u8, u8);
    u8 (*unk90)(u8);
    void (*unk94)(u8, f32);
} EmitInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern EmitterConfig *func_80003B64(s32 id);
extern void *_uvMemAllocAlign8(s32 size);
extern void uvMemSet(void *dst, u8 value, u32 size);
extern void *func_80002F6C(s32 size, s32 align);
extern void func_800031A8(void *ptr);
extern void func_80001310(s32 clockId);    // uvClkReset
extern f64 func_80001230(s32 clockId);     // uvClkGetSec
extern s32 func_800016A4(s32 tag, s32 arg1);
extern s32 func_800023E0(s32 arg0);
extern s32 func_800025C8(s32 arg0, s32 *arg1, void **arg2, s32 tag, s32 arg4);
extern void func_80002484(s32 arg0);
extern void func_800026B0(void *dst, void *src, s32 size);

static ALSndPlayer D_EMIT_B00000;
static u8 *D_EMIT_B00054;           // playlist
static u8 *D_EMIT_B00058;           // playlist of the previous frame
static u8 *D_EMIT_B0005C;           // voice -> emitter
static s32 D_EMIT_B00060;           // playlist length
static s32 D_EMIT_B00064;           // playlist length of the previous frame
static u8 D_EMIT_B00068[256];       // sound -> group
static f32 D_EMIT_B00168[3];        // group volumes
static Emitter *D_EMIT_B00174;
static ALHeap D_EMIT_B00178;
static ALSndpConfig D_EMIT_B00188;
static ALBank *D_EMIT_B00194;
static ALBankFile *D_EMIT_B00198;
static ALInstrument *D_EMIT_B0019C;
static ALSndId *D_EMIT_B001A0;
static s32 D_EMIT_B001A4;
static f32 D_EMIT_B001A8;
static f32 D_EMIT_B001AC;
static u16 D_EMIT_B001B0;           // number of emitters
static u16 D_EMIT_B001B2;           // number of voices
static u16 D_EMIT_B001B4;           // sound-player events
static s32 D_EMIT_B001B8;           // heap size
static void *D_EMIT_B001BC;         // heap
static MathInterface *D_EMIT_B001C0;
static FvecInterface *D_EMIT_B001C4;
static FmtxInterface *D_EMIT_B001C8;
static AmgrInterface *D_EMIT_B001CC;
static AearInterface *D_EMIT_B001D0;
static EmitterConfig *D_EMIT_B001D4;
static u16 D_EMIT_B001D8;
static f64 D_EMIT_B001E0;
static s32 D_EMIT_B001E8[255];      // position not yet set since the last update
static s32 D_EMIT_B005E4;
static u8 *D_EMIT_B005E8;           // sounds excluded from play, 0xFF-terminated

ALSndPlayer *D_EMIT_D00000 = &D_EMIT_B00000;

void func_EMIT_00000(EmitInterface *iface);
void func_EMIT_00578(void);
void func_EMIT_00630(Emitter *e);
u8 func_EMIT_006FC(void);
void func_EMIT_0075C(u8 id);
void func_EMIT_007B4(u8 id, u8 sound);
u8 func_EMIT_00834(u8 id);
void func_EMIT_0087C(u8 id, Vec3F *pos);
void func_EMIT_008CC(u8 id, Mtx4F *m);
void func_EMIT_00920(u8 id, Vec3F *pos);
void func_EMIT_00970(u8 id, Mtx4F *m);
void func_EMIT_00A0C(u8 id, Vec3F pos);
void func_EMIT_00A7C(u8 id, Vec3F *pos);
void func_EMIT_00ACC(u8 id, Vec3F p0, Vec3F p1);
void func_EMIT_00BE8(u8 id, f32 vol);
f32 func_EMIT_00C5C(u8 id);
void func_EMIT_00CA8(u8 id, f32 pan);
f32 func_EMIT_00D20(u8 id);
void func_EMIT_00D48(u8 id, f32 pitch);
f32 func_EMIT_00DC4(u8 id);
void func_EMIT_00DEC(u8 id, f32 mix);
void func_EMIT_00E60(u8 id, s32 priority);
void func_EMIT_00EBC(u8 id, ...);
void func_EMIT_01010(u8 id);
void func_EMIT_01070(u8 id, s32 playAt);
void func_EMIT_010CC(u8 id);
void func_EMIT_0113C(u8 release);
void func_EMIT_0120C(s16 ear);
void func_EMIT_0156C(u8 id, s16 ear);
s32 func_EMIT_01A34(Emitter *e);
void func_EMIT_01B0C(u8 id);
void func_EMIT_01D38(u8 id);
void func_EMIT_01DCC(void);
void func_EMIT_02028(Emitter *e);
void func_EMIT_021D8(Emitter *e);
void func_EMIT_022CC(Emitter *e);
void func_EMIT_023B0(s32 bank);
f32 func_EMIT_02528(Vec3F pos, Emitter *e, Vec3F *out);
s32 func_EMIT_026EC(u8 id);
s32 func_EMIT_0272C(u8 id);
s32 func_EMIT_02754(s32 *sounds, s32 *volumes);
s16 func_EMIT_027E4(void);
f32 func_EMIT_027F4(Vec3F rel, Vec3F vel, Vec3F srcVel, f32 speed);
void func_EMIT_0290C(void);
void func_EMIT_02990(void);
void func_EMIT_02998(u8 *list);
void func_EMIT_029A4(u8 sound, u8 group);
u8 func_EMIT_029C0(u8 sound);
void func_EMIT_029D8(u8 group, f32 vol);

void func_EMIT_00000(EmitInterface *iface) {
    s32 i;

    func_800019A8(iface);
    iface->unk04 = func_EMIT_006FC;
    iface->unk08 = func_EMIT_0075C;
    iface->unk0C = func_EMIT_007B4;
    iface->unk10 = func_EMIT_00834;
    iface->unk14 = func_EMIT_0087C;
    iface->unk18 = func_EMIT_008CC;
    iface->unk1C = func_EMIT_00920;
    iface->unk20 = func_EMIT_00970;
    iface->unk24 = func_EMIT_00A0C;
    iface->unk00 = func_EMIT_00578;
    iface->unk28 = func_EMIT_00A7C;
    iface->unk50 = func_EMIT_00EBC;
    iface->unk2C = func_EMIT_00ACC;
    iface->unk78 = func_EMIT_02754;
    iface->unk54 = func_EMIT_01010;
    iface->unk30 = func_EMIT_00BE8;
    iface->unk7C = func_EMIT_027E4;
    iface->unk58 = func_EMIT_01070;
    iface->unk34 = func_EMIT_00C5C;
    iface->unk80 = func_EMIT_0290C;
    iface->unk5C = func_EMIT_010CC;
    iface->unk38 = func_EMIT_00CA8;
    iface->unk84 = func_EMIT_02990;
    iface->unk60 = func_EMIT_0113C;
    iface->unk3C = func_EMIT_00D20;
    iface->unk88 = func_EMIT_02998;
    iface->unk64 = func_EMIT_0120C;
    iface->unk40 = func_EMIT_00D48;
    iface->unk8C = func_EMIT_029A4;
    iface->unk68 = func_EMIT_01DCC;
    iface->unk44 = func_EMIT_00DC4;
    iface->unk90 = func_EMIT_029C0;
    iface->unk6C = func_EMIT_023B0;
    iface->unk48 = func_EMIT_00DEC;
    iface->unk94 = func_EMIT_029D8;
    iface->unk70 = func_EMIT_026EC;
    iface->unk4C = func_EMIT_00E60;
    iface->unk74 = func_EMIT_0272C;
    D_EMIT_B001D4 = func_80003B64(4);
    if (D_EMIT_B001D4 == NULL) {
        D_EMIT_B001B0 = 10;
        D_EMIT_B001B2 = 0x100;
        D_EMIT_B001B8 = 0;
        D_EMIT_B001BC = NULL;
    } else {
        if (D_EMIT_B001D4->numEmitters != 0) {
            D_EMIT_B001B0 = D_EMIT_B001D4->numEmitters;
        } else {
            D_EMIT_B001B0 = 10;
        }
        if (D_EMIT_B001D4->numVoices != 0) {
            D_EMIT_B001B2 = D_EMIT_B001D4->numVoices;
        } else {
            D_EMIT_B001B2 = 16;
        }
        if (D_EMIT_B001D4->maxEvents != 0) {
            D_EMIT_B001B4 = D_EMIT_B001D4->maxEvents;
        } else {
            D_EMIT_B001B4 = 0x100;
        }
        D_EMIT_B001B8 = D_EMIT_B001D4->heapSize;
        D_EMIT_B001BC = D_EMIT_B001D4->heap;
    }
    if (D_EMIT_B001B8 == 0) {
        if (D_EMIT_B001B8 == 0) {
            D_EMIT_B001B8 = D_EMIT_B001B4 * 28 + D_EMIT_B001B2 * 48 + 100;
        }
        D_EMIT_B001D8 |= 1;
        D_EMIT_B001BC = _uvMemAllocAlign8(D_EMIT_B001B8);
    }
    D_EMIT_B001C0 = func_80003520('MATH');
    D_EMIT_B001C4 = func_80003520('FVEC');
    D_EMIT_B001C8 = func_80003520('FMTX');
    D_EMIT_B001CC = func_80003520('AMGR');
    D_EMIT_B001D0 = func_80003520('AEAR');
    D_EMIT_B00054 = func_80002F6C(D_EMIT_B001B2 * 3, 16);
    uvMemSet(D_EMIT_B00054, 0, D_EMIT_B001B2 * 3);
    D_EMIT_B0005C = &D_EMIT_B00054[D_EMIT_B001B2];
    D_EMIT_B00058 = &D_EMIT_B00054[D_EMIT_B001B2 * 2];
    D_EMIT_B00174 = func_80002F6C(D_EMIT_B001B0 * sizeof(Emitter), 16);
    uvMemSet(D_EMIT_B00174, 0, D_EMIT_B001B0 * sizeof(Emitter));
    for (i = 0; i < D_EMIT_B001B0; i++) {
        func_EMIT_00630(&D_EMIT_B00174[i]);
        D_EMIT_B001E8[i] = 1;
    }
    for (i = 0; i < D_EMIT_B001B2; i++) {
        D_EMIT_B00054[i] = 0xFF;
        D_EMIT_B0005C[i] = 0xFF;
    }
    D_EMIT_B00060 = 0;
    uvMemSet(D_EMIT_B001BC, 0, D_EMIT_B001B8);
    alHeapInit(&D_EMIT_B00178, D_EMIT_B001BC, D_EMIT_B001B8);
    D_EMIT_B00188.maxSounds = D_EMIT_B001B2;
    D_EMIT_B00188.maxEvents = D_EMIT_B001B4;
    D_EMIT_B00188.heap = &D_EMIT_B00178;
    alSndpNew(D_EMIT_D00000, &D_EMIT_B00188);
    func_80001310(0x6A);
    D_EMIT_B001E0 = func_80001230(0x6A);
}

void func_EMIT_00578(void) {
    func_EMIT_0290C();
    alSndpDelete(D_EMIT_D00000);
    func_800031A8(D_EMIT_B001A0);
    func_800031A8(D_EMIT_B00198);
    func_800031A8(D_EMIT_B00174);
    func_800031A8(D_EMIT_B00054);
    if (D_EMIT_B001D8 & 1) {
        func_800031A8(D_EMIT_B001BC);
    }
    func_80003760('MATH');
    func_80003760('FVEC');
    func_80003760('FMTX');
    func_80003760('AMGR');
    func_80003760('AEAR');
}

// Pilotwings 64 uvEmitterInit
void func_EMIT_00630(Emitter *e) {
    e->playVoice = D_EMIT_B001B2 + 1;
    e->playState = 0;
    e->playVolume = 0x7FFF;
    e->playPan = 0x40;
    e->playMix = 0;
    e->playTimeout = 0;
    e->playPitch = 1.0f;
    e->inUse = 0;
    e->sound = 0xFF;
    e->priority = 0;
    e->attr = 0;
    e->state = 0;
    e->playAt = 0;
    e->p0.x = 0.0f;
    e->p0.y = 0.0f;
    e->p0.z = 0.0f;
    e->p1.x = 0.0f;
    e->p1.y = 0.0f;
    e->p1.z = 0.0f;
    e->dir.x = 0.0f;
    e->dir.y = 0.0f;
    e->dir.z = 0.0f;
    e->pos.x = 0.0f;
    e->pos.y = 0.0f;
    e->pos.z = 0.0f;
    e->prevPos.x = 0.0f;
    e->prevPos.y = 0.0f;
    e->prevPos.z = 0.0f;
    e->pan = 0.0f;
    e->mix = 0.0f;
    e->near = 0.0f;
    e->vol = 1.0f;
    e->pitch = 1.0f;
    e->doppler = 1.0f;
    e->far = 1000.0f;
    e->lastTime = -1.0;
}

u8 func_EMIT_006FC(void) {
    u8 i;

    for (i = 0; i < D_EMIT_B001B0; i++) {
        if (D_EMIT_B00174[i].inUse == 0) {
            D_EMIT_B00174[i].inUse = 1;
            return i;
        }
    }
    return 0xFF;
}

void func_EMIT_0075C(u8 id) {
    Emitter *e;

    if (id < D_EMIT_B001B0) {
        e = &D_EMIT_B00174[id];
        func_EMIT_022CC(e);
        func_EMIT_00630(e);
    }
}

void func_EMIT_007B4(u8 id, u8 sound) {
    Emitter *e;

    if (id < D_EMIT_B001B0) {
        if (sound == 0xFF) {
            func_EMIT_0075C(id);
        }
        e = &D_EMIT_B00174[id];
        func_EMIT_022CC(e);
        e->sound = sound;
    }
}

u8 func_EMIT_00834(u8 id) {
    if (id >= D_EMIT_B001B0) {
        return 0xFF;
    }
    return D_EMIT_B00174[id].sound;
}

void func_EMIT_0087C(u8 id, Vec3F *pos) {
    if (id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].p0 = *pos;
    }
}

void func_EMIT_008CC(u8 id, Mtx4F *m) {
    Vec3F pos;

    if (id < D_EMIT_B001B0) {
        pos.x = m->m[3][0];
        pos.y = m->m[3][1];
        pos.z = m->m[3][2];
        func_EMIT_0087C(id, &pos);
    }
}

void func_EMIT_00920(u8 id, Vec3F *pos) {
    if (id < D_EMIT_B001B0) {
        *pos = D_EMIT_B00174[id].p0;
    }
}

void func_EMIT_00970(u8 id, Mtx4F *m) {
    if (id < D_EMIT_B001B0) {
        D_EMIT_B001C8->identity(m);
        // the ROM writes 0xC0, 0xD0 and 0xE0 bytes into the matrix, past its end: the
        // translation indices [12], [13], [14] applied to rows of four floats
        m[3].m[0][0] = D_EMIT_B00174[id].p0.x;
        m[3].m[1][0] = D_EMIT_B00174[id].p0.y;
        m[3].m[2][0] = D_EMIT_B00174[id].p0.z;
    }
}

void func_EMIT_00A0C(u8 id, Vec3F pos) {
    if (id < D_EMIT_B001B0) {
        D_EMIT_B001E8[id] = 0;
        D_EMIT_B00174[id].pos = pos;
    }
}

void func_EMIT_00A7C(u8 id, Vec3F *pos) {
    if (id < D_EMIT_B001B0) {
        *pos = D_EMIT_B00174[id].pos;
    }
}

// Pilotwings 64 uvEmitter_80201494
void func_EMIT_00ACC(u8 id, Vec3F p0, Vec3F p1) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 len;
    Emitter *e = &D_EMIT_B00174[id];

    if (id < D_EMIT_B001B0) {
        D_EMIT_B001C4->copy(&e->p0, &p0);
        D_EMIT_B001C4->copy(&e->p1, &p1);
        dx = e->p1.x - e->p0.x;
        dy = e->p1.y - e->p0.y;
        dz = e->p1.z - e->p0.z;
        len = D_EMIT_B001C0->sqrtF(dx * dx + dy * dy + dz * dz);
        if (len != 0.0f) {
            e->dir.x = dx / len;
            e->dir.y = dy / len;
            e->dir.z = dz / len;
        }
    }
}

void func_EMIT_00BE8(u8 id, f32 vol) {
    if (vol < 0.0f) {
        vol = 0.0f;
    }
    if (vol > 1.0f) {
        vol = 1.0f;
    }
    if (id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].vol = vol;
    }
}

f32 func_EMIT_00C5C(u8 id) {
    if (id >= D_EMIT_B001B0) {
        return 0.0f;
    }
    return D_EMIT_B00174[id].vol;
}

void func_EMIT_00CA8(u8 id, f32 pan) {
    if (pan < -1.0f) {
        pan = -1.0f;
    }
    if (pan > 1.0f) {
        pan = 1.0f;
    }
    if (id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].pan = pan;
    }
}

f32 func_EMIT_00D20(u8 id) {
    return D_EMIT_B00174[id].pan;
}

void func_EMIT_00D48(u8 id, f32 pitch) {
    if (id < D_EMIT_B001B0) {
        if (pitch <= 0.0f) {
            pitch = 0.0001f;
        }
        if (pitch > 2.0f) {
            pitch = 2.0f;
        }
        D_EMIT_B00174[id].pitch = pitch;
    }
}

f32 func_EMIT_00DC4(u8 id) {
    return D_EMIT_B00174[id].pitch;
}

void func_EMIT_00DEC(u8 id, f32 mix) {
    if (mix < 0.0f) {
        mix = 0.0f;
    }
    if (mix > 1.0f) {
        mix = 1.0f;
    }
    if (id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].mix = mix;
    }
}

void func_EMIT_00E60(u8 id, s32 priority) {
    if (priority < 0) {
        priority = 0;
    }
    if (priority > 0x7FFF) {
        priority = 0x7FFF;
    }
    if (id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].priority = priority;
    }
}

// Pilotwings 64 uvEmitterProps. The dead block `{ va_list g; g = args; }` makes the optimiser
// number `args` before `e` (this leaf is coloured in that order: args v0, e v1) while `e`'s
// address is still computed first, as in the ROM.
void func_EMIT_00EBC(u8 id, ...) {
    f32 argValue;
    Emitter *e;
    s32 propertyType;
    va_list args;

    if (id >= D_EMIT_B001B0 || id == 0xFF) {
        return;
    }
    { va_list g; g = args; }
    e = &D_EMIT_B00174[id];
    va_start(args, id);

    while (TRUE) {
        propertyType = va_arg(args, s32);
        switch (propertyType) {
            case 0:
                return;
            case 1:
                argValue = va_arg(args, f64);
                e->near = argValue * argValue;
                break;
            case 2:
                argValue = va_arg(args, f64);
                e->far = argValue * argValue;
                break;
            case 5:
                e->attr = va_arg(args, s32);
                break;
            default:
                return;
        }
    }
}

// Pilotwings 64 uvEmitterTrigger
void func_EMIT_01010(u8 id) {
    if (D_EMIT_B005E4 == 0 && id < D_EMIT_B001B0) {
        if (D_EMIT_B00174[id].sound != 0xFF) {
            D_EMIT_B00174[id].state = 0x10;
        }
    }
}

void func_EMIT_01070(u8 id, s32 playAt) {
    if (D_EMIT_B005E4 == 0 && id < D_EMIT_B001B0) {
        D_EMIT_B00174[id].state = 0x20;
        D_EMIT_B00174[id].playAt = playAt;
    }
}

// Pilotwings 64 uvEmitterRelease
void func_EMIT_010CC(u8 id) {
    Emitter *e;

    if (id < D_EMIT_B001B0) {
        e = &D_EMIT_B00174[id];
        func_EMIT_022CC(e);
        e->state = 0;
        if (e->attr & 0x20) {
            func_EMIT_00630(e);
        }
    }
}

// Pilotwings 64 uvEmitterStatus, without the report (the count is still kept)
void func_EMIT_0113C(u8 release) {
    u8 i;
    u8 emitterCount;

    for (i = 0, emitterCount = 0; i < D_EMIT_B001B0; i++) {
        if (D_EMIT_B00174[i].sound != 0xFF) {
            if (release) {
                D_EMIT_B00174[i].attr |= 0x20;
                func_EMIT_010CC(i);
            }
            emitterCount++;
        }
    }
}

// Pilotwings 64 uvEmitterFlush
void func_EMIT_0120C(s16 ear) {
    Emitter *e;
    s32 i;
    f32 dt;
    Vec3F pos;
    Vec3F vel;
    s32 earId = ear; // an s32 copy: the ROM reads ear from its home (lh) and narrows it again at the call

    D_EMIT_B001C4->set(&pos, 0.0f, 0.0f, 0.0f);
    D_EMIT_B001C4->set(&vel, 0.0f, 0.0f, 0.0f);
    D_EMIT_B001CC->getMode(&D_EMIT_B001A4);
    D_EMIT_B001CC->getSfxVolume(&D_EMIT_B001A8);
    D_EMIT_B001CC->getMix(&D_EMIT_B001AC);
    alHeapCheck(&D_EMIT_B00178);
    for (i = 0; i < D_EMIT_B001B0; i++) {
        e = &D_EMIT_B00174[i];
        D_EMIT_B001E0 = func_80001230(0x6A);
        if (D_EMIT_B001E0 != e->lastTime) {
            if (e->inUse == 1 && (e->playState == 1 || e->playState == 2 || e->playState == 8 || e->state == 0x10 || e->state == 0x20)) {
                if (e->playState == 2) {
                    e->playTimeout++;
                }
                if (e->playState == 8 || e->state == 0x10) {
                    D_EMIT_B001C4->copy(&pos, &e->p0);
                    if (D_EMIT_B001E8[i] != 0) {
                        dt = D_EMIT_B001E0 - e->lastTime;
                        D_EMIT_B001C4->sub(&vel, &pos, &e->prevPos);
                        D_EMIT_B001C4->scale(&vel, &vel, 1.0f / dt);
                    } else {
                        D_EMIT_B001C4->copy(&vel, &e->pos);
                    }
                    D_EMIT_B001C4->copy(&e->prevPos, &pos);
                    D_EMIT_B001C4->copy(&e->pos, &vel);
                }
                func_EMIT_0156C(i, earId);
                if (e->playVolume == 0 || (e->playState == 2 && e->playTimeout >= 5)) {
                    if (e->attr & 0x10) {
                        func_EMIT_010CC(i);
                    } else {
                        func_EMIT_010CC(i);
                        func_EMIT_01010(i);
                    }
                } else if (func_EMIT_01A34(e) == 0) {
                    func_EMIT_01B0C(i);
                }
            }
            e->lastTime = D_EMIT_B001E0;
        }
    }
}

// Pilotwings 64 uvEmitter_80201D08
void func_EMIT_0156C(u8 id, s16 ear) {
    s32 pan;
    f32 vol;
    f32 dist;
    f32 proj;
    Vec3F earPos;
    Vec3F earRight;
    Vec3F earVel;
    Vec3F rel;
    f32 doppler;
    s32 ids;
    Emitter *e;
    s32 attr;

    doppler = 1.0f;
    e = &D_EMIT_B00174[id];
    attr = e->attr;
    if (attr & 8) {
        if (ear == 0) {
            *(s32 *)NULL = 0;
        }
        ids = D_EMIT_B001D0->unk24(ear, e);
        D_EMIT_B001D0->unk08(ids, &earPos);
        D_EMIT_B001D0->unk10(ids, &earRight);
        D_EMIT_B001D0->unk1C(ids, &earVel);
        if (attr & 2) {
            dist = func_EMIT_02528(earPos, e, &rel);
        } else if (attr & 1) {
        } else {
            rel.x = earPos.x - e->p0.x;
            rel.y = earPos.y - e->p0.y;
            rel.z = earPos.z - e->p0.z;
            dist = rel.x * rel.x + rel.y * rel.y + rel.z * rel.z;
            doppler = e->doppler;
            if ((attr & 0x40) && dist > 0.0f) {
                doppler *= func_EMIT_027F4(rel, earVel, e->pos, 330.0f);
            }
        }
        if (e->far < dist) {
            e->playPan = 0x40;
            e->playVolume = 0;
            e->playPitch = e->pitch;
            return;
        }
        if (dist <= e->near) {
            vol = D_EMIT_B00174[id].vol;
        } else {
            vol = (e->vol * (e->far - dist)) / (e->far - e->near);
        }
        if (D_EMIT_B001A4 != 1 && dist != 0.0f) {
            proj = D_EMIT_B001C4->scalarProj(&rel, &earRight);
            if (dist < e->near) {
                proj *= dist / e->near;
            }
            pan = (1.0f - proj) * 64.0f;
            if (pan == 0x80) {
                pan = 0x7F;
            }
        } else {
            pan = 0x40;
        }
    } else {
        vol = e->vol;
        if (D_EMIT_B001A4 != 1) {
            pan = (e->pan + 1.0f) * 64.0f;
            if (pan == 0x80) {
                pan = 0x7F;
            }
        } else {
            pan = 0x40;
        }
    }
    if (attr & 4) {
        e->playMix = (s32)(D_EMIT_B001AC * 127.0f);
    } else {
        e->playMix = (s32)(e->mix * 127.0f);
    }
    e->playPitch = e->pitch * doppler;
    e->playPan = pan;
    e->playVolume = D_EMIT_B00168[D_EMIT_B00068[e->sound]] * vol * D_EMIT_B001A8 * 32766.0f;
    if (D_EMIT_B005E8 != NULL) {
        s32 i;

        for (i = 0; D_EMIT_B005E8[i] != 0xFF; i++) {
            if (e->sound == D_EMIT_B005E8[i]) {
                break;
            }
        }
        if (D_EMIT_B005E8[i] != 0xFF) {
            e->playVolume = 3;
        }
    }
}

s32 func_EMIT_01A34(Emitter *e) {
    if (e->playState == 8) {
        alSndpSetSound(D_EMIT_D00000, e->playVoice);
        if (D_EMIT_D00000->target == -1) {
            *(s32 *)NULL = 0;
        }
        if (alSndpGetState(D_EMIT_D00000) == 0) {
            if (e->attr & 0x10) {
                e->playVoice = D_EMIT_B001B2 + 1;
                e->playState = 0;
                if (e->attr & 0x20) {
                    func_EMIT_00630(e);
                }
                return 1;
            }
            e->playVoice = D_EMIT_B001B2 + 1;
            e->playState = 0;
            e->playTimeout = 0;
            e->state = 0x10;
            return 0;
        }
    }
    return 0;
}

// Pilotwings 64 _uvaUpdatePlayList
void func_EMIT_01B0C(u8 id) {
    s32 i;
    s32 j;
    s32 priority;
    s32 newPriority;
    Emitter *other;
    s32 inserted;
    Emitter *e = &D_EMIT_B00174[id];

    if (D_EMIT_B00060 > D_EMIT_B001B2) {
        *(s32 *)NULL = 0;
    }
    priority = e->playVolume + e->priority;
    if (e->playVolume == 0) {
        priority = 0;
    }
    for (i = 0, inserted = FALSE; i < D_EMIT_B00060 && !inserted; i++) {
        other = &D_EMIT_B00174[D_EMIT_B00054[i]];
        newPriority = other->playVolume + other->priority;
        if (newPriority < priority) {
            inserted = TRUE;
            if (D_EMIT_B00060 == D_EMIT_B001B2) {
                func_EMIT_01D38(D_EMIT_B00054[D_EMIT_B00060 - 1]);
                D_EMIT_B00060--;
            }
            for (j = D_EMIT_B00060; j > i; j--) {
                D_EMIT_B00054[j] = D_EMIT_B00054[j - 1];
            }
            D_EMIT_B00054[i] = id;
            D_EMIT_B00060++;
            if (e->playVoice != D_EMIT_B001B2 + 1) {
                D_EMIT_B0005C[e->playVoice] = id;
            }
        }
    }
    if (!inserted) {
        if (i == D_EMIT_B001B2) {
            func_EMIT_01D38(id);
            return;
        }
        D_EMIT_B00054[i] = id;
        D_EMIT_B00060++;
        if (D_EMIT_B00174[id].playVoice != D_EMIT_B001B2 + 1) {
            D_EMIT_B0005C[D_EMIT_B00174[id].playVoice] = id;
        }
    }
}

// Pilotwings 64 _uvaPlaylistRemove
void func_EMIT_01D38(u8 id) {
    Emitter *e = &D_EMIT_B00174[id];

    if (e->playVoice != D_EMIT_B001B2 + 1) {
        D_EMIT_B0005C[e->playVoice] = 0xFF;
    }
    if (e->attr & 0x10) {
        func_EMIT_010CC(id);
        return;
    }
    func_EMIT_022CC(e);
    func_EMIT_01010(id);
}

// Pilotwings 64 _uvaPlay
void func_EMIT_01DCC(void) {
    s32 i;
    s32 j;
    u8 id;
    Emitter *e;

    for (i = 0; i < D_EMIT_B00060; i++) {
        id = D_EMIT_B00054[i];
        e = &D_EMIT_B00174[id];
        switch (e->playState) {
            case 0:
                j = 0;
                while (D_EMIT_B0005C[j] != 0xFF && j < D_EMIT_B001B2 - 1) {
                    j++;
                }
                D_EMIT_B0005C[j] = id;
                e->playVoice = j;
                func_EMIT_02028(e);
                break;
            case 1:
                func_EMIT_02028(e);
                break;
            case 2:
                alSndpSetSound(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
                if (D_EMIT_D00000->target == -1) {
                    *(s32 *)NULL = 0;
                }
                if (alSndpGetState(D_EMIT_D00000) == 1) {
                    e->playState = 8;
                    e->playTimeout = 0;
                }
                break;
            case 8:
                func_EMIT_021D8(e);
                break;
        }
    }
    D_EMIT_B00064 = D_EMIT_B00060;
    for (i = 0; i < D_EMIT_B001B2; i++) {
        D_EMIT_B00058[i] = D_EMIT_B00054[i];
        D_EMIT_B00054[i] = 0xFF;
        D_EMIT_B0005C[i] = 0xFF;
    }
    D_EMIT_B00060 = 0;
}

// Pilotwings 64 _uvaStartVoice
void func_EMIT_02028(Emitter *e) {
    ALInstrument *instrument;
    ALSound *sound;

    alSndpSetSound(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
    if (D_EMIT_D00000->target == -1) {
        *(s32 *)NULL = 0;
    }
    if (alSndpGetState(D_EMIT_D00000) != 0) {
        e->playState = 1;
        alSndpStop(D_EMIT_D00000);
        return;
    }
    alSndpDeallocate(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
    if (e->sound >= D_EMIT_B00194->instCount) {
        *(s32 *)NULL = 0;
    }
    instrument = D_EMIT_B00194->instArray[e->sound];
    sound = instrument->soundArray[0];
    if (sound == NULL) {
        *(s32 *)NULL = 0;
    }
    D_EMIT_B001A0[e->playVoice] = alSndpAllocate(D_EMIT_D00000, sound);
    alSndpSetSound(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
    if (D_EMIT_D00000->target == -1) {
        *(s32 *)NULL = 0;
    }
    if (D_EMIT_B001A0[e->playVoice] >= 0) {
        func_EMIT_021D8(e);
        if (e->state == 0x20) {
            alSndpPlayAt(D_EMIT_D00000, e->playAt);
        } else {
            alSndpPlay(D_EMIT_D00000);
        }
        e->playState = 2;
        e->state = 0;
    }
}

// Pilotwings 64 _uvaUpdateVoice
void func_EMIT_021D8(Emitter *e) {
    if (e->playVoice >= D_EMIT_B001B2) {
        *(s32 *)NULL = 0;
    }
    if (D_EMIT_B001A0[e->playVoice] < 0) {
        *(s32 *)NULL = 0;
    }
    if (e->playPan >= 0x80) {
        *(s32 *)NULL = 0;
    }
    alSndpSetSound(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
    if (D_EMIT_D00000->target == -1) {
        *(s32 *)NULL = 0;
    }
    alSndpSetVol(D_EMIT_D00000, e->playVolume);
    alSndpSetPitch(D_EMIT_D00000, e->playPitch);
    alSndpSetFXMix(D_EMIT_D00000, e->playMix);
    alSndpSetPan(D_EMIT_D00000, e->playPan);
}

// Pilotwings 64 _uvaStopVoice
void func_EMIT_022CC(Emitter *e) {
    if (e->playState != 0) {
        if (e->playVoice < D_EMIT_B001B2) {
            alSndpSetSound(D_EMIT_D00000, D_EMIT_B001A0[e->playVoice]);
            if (D_EMIT_D00000->target == -1) {
                *(s32 *)NULL = 0;
            }
            if (alSndpGetState(D_EMIT_D00000) == 1) {
                alSndpSetVol(D_EMIT_D00000, 0);
            }
            alSndpStop(D_EMIT_D00000);
        }
        e->playVoice = D_EMIT_B001B2 + 1;
        e->playState = 0;
        e->playTimeout = 0;
    }
}

// Pilotwings 64 uvaManager_80204518
void func_EMIT_023B0(s32 bank) {
    void *ctl;
    void *tbl;
    s32 ctlSize;
    ALSound *sound;
    s32 i;
    s32 file;

    file = func_800023E0(func_800016A4('UVSX', bank));
    func_800025C8(file, &ctlSize, &ctl, '.CTL', 0);
    func_800025C8(file, NULL, &tbl, '.TBL', 0);
    func_80002484(file);
    D_EMIT_B00198 = func_80002F6C(ctlSize + 1000, 16);
    func_800026B0(D_EMIT_B00198, ctl, ctlSize);
    alBnkfNew(D_EMIT_B00198, tbl);
    D_EMIT_B00194 = D_EMIT_B00198->bankArray[0];
    D_EMIT_B0019C = D_EMIT_B00194->instArray[0];
    D_EMIT_B001A0 = func_80002F6C(D_EMIT_D00000->maxSounds * sizeof(ALSndId), 16);
    sound = D_EMIT_B0019C->soundArray[0];
    for (i = 0; i < D_EMIT_D00000->maxSounds; i++) {
        D_EMIT_B001A0[i] = alSndpAllocate(D_EMIT_D00000, sound);
    }
}

// the squared distance from pos to the line source (Pilotwings 64 uvEmitter_80201D08, attr & 2)
f32 func_EMIT_02528(Vec3F pos, Emitter *e, Vec3F *out) {
    f32 t;
    Vec3F c;
    f32 dist;

    out->x = e->p0.x - pos.x;
    out->y = e->p0.y - pos.y;
    out->z = e->p0.z - pos.z;
    if (D_EMIT_B001C4->dot(out, &e->dir) >= 0.0f) {
        dist = out->z * out->z + (out->x * out->x + out->y * out->y);
    } else {
        out->x = e->p1.x - pos.x;
        out->y = e->p1.y - pos.y;
        out->z = e->p1.z - pos.z;
        t = D_EMIT_B001C4->dot(out, &e->dir);
        if (t < 0.0f) {
            dist = out->z * out->z + (out->x * out->x + out->y * out->y);
        } else {
            c.x = e->p1.x - t * e->dir.x;
            c.y = e->p1.y - t * e->dir.y;
            c.z = e->p1.z - t * e->dir.z;
            out->x = c.x - pos.x;
            out->y = c.y - pos.y;
            out->z = c.z - pos.z;
            dist = out->z * out->z + (out->x * out->x + out->y * out->y);
        }
    }
    return dist;
}

s32 func_EMIT_026EC(u8 id) {
    if (D_EMIT_B00174[id].inUse == 0) {
        return 0;
    }
    return 1;
}

s32 func_EMIT_0272C(u8 id) {
    return D_EMIT_B00174[id].state;
}

s32 func_EMIT_02754(s32 *sounds, s32 *volumes) {
    s32 i;
    Emitter *e;

    for (i = 0; i < D_EMIT_B00064; i++) {
        e = &D_EMIT_B00174[D_EMIT_B00058[i]];
        if (sounds != NULL) {
            sounds[i] = e->sound;
        }
        if (volumes != NULL) {
            volumes[i] = e->playVolume;
        }
    }
    return D_EMIT_B00064;
}

s16 func_EMIT_027E4(void) {
    return D_EMIT_B00194->instCount;
}

// doppler factor: ratio of the approach speeds of listener and source
f32 func_EMIT_027F4(Vec3F rel, Vec3F vel, Vec3F srcVel, f32 speed) {
    Vec3F dir;
    Vec3F b;
    Vec3F a;
    f32 lb;
    f32 la;
    f32 ret;

    D_EMIT_B001C4->copy(&dir, &rel);
    D_EMIT_B001C4->normal(&dir, &dir);
    D_EMIT_B001C4->scale(&dir, &dir, speed);
    D_EMIT_B001C4->sub(&a, &dir, &vel);
    la = D_EMIT_B001C4->length(&a);
    D_EMIT_B001C4->sub(&b, &dir, &srcVel);
    lb = D_EMIT_B001C4->length(&b);
    ret = (lb == 0.0f) ? 1.0f : la / lb;
    return ret;
}

void func_EMIT_0290C(void) {
    s32 i;

    for (i = 0; i < D_EMIT_B001B0; i++) {
        func_EMIT_022CC(&D_EMIT_B00174[i]);
    }
    D_EMIT_B005E4 = 1;
}

void func_EMIT_02990(void) {
}

void func_EMIT_02998(u8 *list) {
    D_EMIT_B005E8 = list;
}

void func_EMIT_029A4(u8 sound, u8 group) {
    D_EMIT_B00068[sound] = group;
}

u8 func_EMIT_029C0(u8 sound) {
    return D_EMIT_B00068[sound];
}

void func_EMIT_029D8(u8 group, f32 vol) {
    D_EMIT_B00168[group] = vol;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(EmitInterface *);
    s32 unk8;
} D_EMIT_D00004 = { 0x98, 0, func_EMIT_00000, 0 };

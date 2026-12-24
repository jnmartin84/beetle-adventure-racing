// uvdbg_rom.o: engine debug module (UDBG): frame timing bars, per-stage timestamps, memory and
// graphics counters drawn with the font module, and a frame buffer viewer.
// Several functions are adapted from Pilotwings 64's src/kernel/debug.c (Pilotwings64Decomp,
// MIT; see docs/THIRD_PARTY.md); the Pilotwings 64 name of each is given in a comment above it.
// The debug prints of the original are compiled out, which leaves empty loops and branches.
#include "common.h"
#include "macros.h"

#define SCHED_RING_SIZE 5

// one scheduler timing record (Pilotwings 64 Unk802B92A0_Unk0)
typedef struct {
    f64 time;
    s32 id;
    s32 pad;
} SchedEvent; // size = 0x10

typedef struct {
    SchedEvent events[30];
} SchedEventRing; // size = 0x1E0

typedef union {
    float m[4][4];
} Mtx4F;

// interface table of the font module (tag FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    s32 (*unk10)(s16* str16);
    s32 (*unk14)(s16* str16);
    s32 (*width)(const char* str);
    s32 (*height)(void);
    s32 (*printStr16)(s32 x, s32 y, s16* str16, s32 strLen, s32 end);
    void (*printStr)(s32 x, s32 y, char* str);
} FontInterface;

// interface table of the string module (tag STRG)
typedef struct {
    u8 pad0[0x10];
    s32 (*sprintf)(char* dst, const char* fmt, ...);
} StringInterface;

// interface table of the audio manager module (tag AMGR)
typedef struct {
    void (*unk00)(void);
    s32 (*heapSize)(void);
} AudioManagerInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0xC];
    void (*setFlags)(s32 flags);
    void (*clearFlags)(s32 flags);
    u8 pad14[0x50 - 0x14];
    void (*push)(void);
    void (*pop)(void);
    u8 pad58[0x60 - 0x58];
    s32 (*getCnt)(s32 which);
} GfxStateInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    u8 pad8[0x20 - 0x8];
    void (*unk20)(void);
    u8 pad24[0x3C - 0x24];
    void (*setColor)(f32 r, f32 g, f32 b, f32 a);
    u8 pad40[0x58 - 0x40];
    void (*setViewport)(s32 x0, s32 x1, s32 y0, s32 y1);
    u8 pad5C[0x84 - 0x5C];
    s32 (*screenHeight)(void);
    s32 (*screenWidth)(void);
} GfxManagerInterface;

// interface table of the geometry module (tag GEOM)
typedef struct {
    u8 pad0[0x10];
    void (*rect)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of the controller module (tag CONT)
typedef struct {
    void (*unk00)(void);
    s32 (*update)(void);
    void (*unk08)(void);
    f32 (*getStick)(s32 contIdx, s32 axis);
    s32 (*buttonPress)(s32 contIdx, s32 button);
    void (*unk14)(void);
    s32 (*buttonHeld)(s32 contIdx, s32 button);
} ControllerInterface;

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x1C];
    void (*setIdentity)(Mtx4F* dst);
    u8 pad20[0x58 - 0x20];
    void (*setOrtho)(Mtx4F* dst, f32 left, f32 right, f32 top, f32 bottom);
    u8 pad5C[0x74 - 0x5C];
    void (*projPushF)(Mtx4F* src);
    void (*unk78)(void);
    void (*viewLoad)(Mtx4F* src);
} MatrixInterface;

// interface table of the channel module (tag CHAN)
typedef struct {
    void (*unk00)(void);
    void (*open)(s32 arg0, s32 id, s32* list, s32 arg3);
} ChannelInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*add)(s32 list, void (*func)(s32), s32, s32 id);
} CallbackInterface;

// interface table this module fills (COMM header size 0x2C)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(u8 arg0, u8 arg1, u8 arg2);
    void (*unk08)(s32 arg0, s32 arg1);
    void (*unk0C)(s32 contIdx);
    void (*unk10)(void);
    void (*unk14)(void);
    void (*unk18)(s32 fontId);
    void (*unk1C)(void);
    void (*unk20)(s32 arg0);
    void (*unk24)(u8 arg0, u8 arg1);
    void (*unk28)(void);
} DebugInterface;

extern void func_800019A8(void* iface);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern f64 func_80001230(s32 clock);
extern void func_80001310(s32 clock);
extern s32 func_80003294(void);
extern s32 func_80001654(s32 tag);
extern s32 func_800017A4(s32 tag, s32 index);
extern void func_80002088(s32* tags, s32* sizes, s32* count, s32 max);
extern void func_8000218C(s32* tags, s32* sizes, s32* count, s32 max);
extern void func_8000226C(s32* arg0, s32* arg1, s32* arg2, u32 addr);
extern void osViSwapBuffer(void* frameBufPtr);
extern int sprintf(char* s, const char* fmt, ...);

extern s32 D_8002F270;                   // Pilotwings 64 gSchedRingIdx
extern s32 D_8002EDA0[SCHED_RING_SIZE];  // Pilotwings 64 D_802B9C00
extern s32 D_8002EDB8[SCHED_RING_SIZE];  // Pilotwings 64 D_802B9C18
extern f64 D_8002EDD0[SCHED_RING_SIZE];  // Pilotwings 64 D_802B9C30
extern SchedEventRing D_8002DAE0[SCHED_RING_SIZE]; // Pilotwings 64 D_802B8940
extern SchedEventRing D_8002E440[SCHED_RING_SIZE]; // Pilotwings 64 D_802B92A0
extern s32 D_80000318;                   // osMemSize
extern u8 D_80000450[];
extern u8 D_80033770[];
extern s32* D_8002DA70;
extern u8 D_00001050[]; // ROM start of the boot segment
extern u8 D_000237D0[]; // ROM end of the boot segment (the file table follows)
extern s32 D_8002D9A8;
extern s32 D_8002D9AC;
extern s32 D_8002D9B0;

s32 D_UDBG_D00000 = 0; // font id

// timestamps taken by the scheduler callbacks registered in func_UDBG_02A14
static f32 D_UDBG_B00000;
static f32 D_UDBG_B00004;
static f32 D_UDBG_B00008;
static f32 D_UDBG_B0000C;
static f32 D_UDBG_B00010;
static f32 D_UDBG_B00014;
static f32 D_UDBG_B00018;
static f32 D_UDBG_B0001C;
static f32 D_UDBG_B00020;
static f32 D_UDBG_B00024;
static f32 D_UDBG_B00028;
static f32 D_UDBG_B0002C;
static f32 D_UDBG_B00030;
static f32 D_UDBG_B00034;
static f32 D_UDBG_B00038;
static f32 D_UDBG_B0003C;
static f32 D_UDBG_B00040;
static f32 D_UDBG_B00044;
static s32 D_UDBG_B00048[8];
static FontInterface* D_UDBG_B00068;
static StringInterface* D_UDBG_B0006C;
static AudioManagerInterface* D_UDBG_B00070;
static GfxStateInterface* D_UDBG_B00074;
static GfxManagerInterface* D_UDBG_B00078;
static GeomInterface* D_UDBG_B0007C;
static ControllerInterface* D_UDBG_B00080;
static MatrixInterface* D_UDBG_B00084;
static ChannelInterface* D_UDBG_B00088;
static CallbackInterface* D_UDBG_B0008C;

void func_UDBG_00000(s32 arg0);
void func_UDBG_0002C(s32 arg0);
void func_UDBG_00058(s32 arg0);
void func_UDBG_00084(s32 arg0);
void func_UDBG_000B0(s32 arg0);
void func_UDBG_000DC(s32 arg0);
void func_UDBG_00108(s32 arg0);
void func_UDBG_00134(s32 arg0);
void func_UDBG_00160(s32 arg0);
void func_UDBG_0018C(s32 arg0);
void func_UDBG_001B8(s32 arg0);
void func_UDBG_001E4(s32 arg0);
void func_UDBG_00210(s32 arg0);
void func_UDBG_0023C(s32 arg0);
void func_UDBG_00268(s32 arg0);
void func_UDBG_00294(s32 arg0);
void func_UDBG_002C0(s32 arg0);
void func_UDBG_002EC(s32 arg0);
void func_UDBG_00490(void);
f64 func_UDBG_00520(void);
f64 func_UDBG_005B8(void);
f64 func_UDBG_0075C(void);
f64 func_UDBG_008E4(void);
f64 func_UDBG_00A2C(void);
void func_UDBG_00B74(f32 arg0, f32 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5);
void func_UDBG_00D74(s32 arg0);
void func_UDBG_00E74(u8 arg0, u8 arg1);
void func_UDBG_011BC(u8 arg0);
void func_UDBG_011C4(u8 arg0, u8 arg1);
void func_UDBG_011D0(char* name, s32 which, s32* y, s32 perFrame);
void func_UDBG_01318(s32 arg0);
void func_UDBG_014DC();
void func_UDBG_014E4(void);
void func_UDBG_017A0(void);
void func_UDBG_017A8(s32 arg0, s32 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5);
void func_UDBG_01AFC(void);
void func_UDBG_01B90(u8 arg0);
void func_UDBG_01D20(u8 arg0, u8 arg1, u8 arg2);
void uvDbgCnt(s32 arg0, s32 arg1);
void func_UDBG_01DE8(s32 contIdx);
void func_UDBG_02128(void);
void func_UDBG_02490(void);
void func_UDBG_02590(s32 arg0);
void func_UDBG_025B8(char* name, f32 ms, s32* y);
void func_UDBG_0262C(void);
void func_UDBG_029D4(s32 fontId);
void func_UDBG_029E0(void);
void func_UDBG_02A14(s32 arg0);
void func_UDBG_02CB8(u8 arg0, u8 arg1);
void func_UDBG_02D00(void);

void func_UDBG_00000(s32 arg0) {
    D_UDBG_B00000 = func_80001230(0);
}

void func_UDBG_0002C(s32 arg0) {
    D_UDBG_B00004 = func_80001230(0);
}

void func_UDBG_00058(s32 arg0) {
    D_UDBG_B00008 = func_80001230(0);
}

void func_UDBG_00084(s32 arg0) {
    D_UDBG_B0000C = func_80001230(0);
}

void func_UDBG_000B0(s32 arg0) {
    D_UDBG_B00010 = func_80001230(0);
}

void func_UDBG_000DC(s32 arg0) {
    D_UDBG_B00014 = func_80001230(0);
}

void func_UDBG_00108(s32 arg0) {
    D_UDBG_B00018 = func_80001230(0);
}

void func_UDBG_00134(s32 arg0) {
    D_UDBG_B0001C = func_80001230(0);
}

void func_UDBG_00160(s32 arg0) {
    D_UDBG_B00020 = func_80001230(0);
}

void func_UDBG_0018C(s32 arg0) {
    D_UDBG_B00024 = func_80001230(0);
}

void func_UDBG_001B8(s32 arg0) {
    D_UDBG_B00028 = func_80001230(0);
}

void func_UDBG_001E4(s32 arg0) {
    D_UDBG_B0002C = func_80001230(0);
}

void func_UDBG_00210(s32 arg0) {
    D_UDBG_B00030 = func_80001230(0);
}

void func_UDBG_0023C(s32 arg0) {
    D_UDBG_B00034 = func_80001230(0);
}

void func_UDBG_00268(s32 arg0) {
    D_UDBG_B00038 = func_80001230(0);
}

void func_UDBG_00294(s32 arg0) {
    D_UDBG_B0003C = func_80001230(0);
}

void func_UDBG_002C0(s32 arg0) {
    D_UDBG_B00040 = func_80001230(0);
}

void func_UDBG_002EC(s32 arg0) {
    D_UDBG_B00044 = func_80001230(0);
}

// IDO's assembler breaks instruction-scheduling ties by source line number. The ROM issues the
// FONT tag load before the addresses of the table store group, so the lookup must carry the line
// number of the lone first table store (iface->unk00): the first #line gives it that number, the
// second restores the file's real numbering (see uvfont_rom.c and uvcolor_rom.c).
void func_UDBG_00318(DebugInterface* iface) {
    func_800019A8(iface);
    iface->unk00 = func_UDBG_00490;
    iface->unk28 = func_UDBG_02D00;
    iface->unk04 = func_UDBG_01D20;
    iface->unk08 = uvDbgCnt;
    iface->unk0C = func_UDBG_01DE8;
    iface->unk10 = func_UDBG_02128;
    iface->unk14 = func_UDBG_02490;
    iface->unk18 = func_UDBG_029D4;
    iface->unk1C = func_UDBG_029E0;
    iface->unk20 = func_UDBG_02A14;
    iface->unk24 = func_UDBG_02CB8;
#line 327
    D_UDBG_B00068 = func_80003520('FONT');
#line 341
    D_UDBG_B0006C = func_80003520('STRG');
    D_UDBG_B00070 = func_80003520('AMGR');
    D_UDBG_B00074 = func_80003520('STAT');
    D_UDBG_B00078 = func_80003520('GMGR');
    D_UDBG_B0007C = func_80003520('GEOM');
    D_UDBG_B00080 = func_80003520('CONT');
    D_UDBG_B00084 = func_80003520('FMTX');
    D_UDBG_B00088 = func_80003520('CHAN');
    D_UDBG_B0008C = func_80003520('CBCK');
    func_80001310(0);
}

void func_UDBG_00490(void) {
    func_80003760('FONT');
    func_80003760('STRG');
    func_80003760('AMGR');
    func_80003760('STAT');
    func_80003760('GMGR');
    func_80003760('DGEO');
    func_80003760('CONT');
    func_80003760('FMTX');
    func_80003760('CHAN');
    func_80003760('CBCK');
}

// Pilotwings 64 uvDbg_80231C10
f64 func_UDBG_00520(void) {
    s32 sp4;
    s32 sp0;

    sp4 = (D_8002F270 + 1) % SCHED_RING_SIZE;
    sp0 = (sp4 + 1) % SCHED_RING_SIZE;
    return D_8002EDD0[sp0] - D_8002EDD0[sp4];
}

f64 func_UDBG_005B8(void) {
    SchedEvent* e; // unused: sizes the frame
    s32 j;
    s32 i;
    s32 started;
    s32 flags;
    f64 start;
    s32 idx;

    idx = D_8002F270;
    i = (idx + 1) % SCHED_RING_SIZE;
    started = 0;
    flags = 0;
    while (i != idx) {
        for (j = 0; j < D_8002EDB8[i]; j++) {
            if (started == 0) {
                if ((D_8002E440 + i)->events[j].id == 0x2A) {
                    started = 1;
                    start = (D_8002E440 + i)->events[j].time;
                }
            } else {
                if (started != 0) {
                    if ((D_8002E440 + i)->events[j].id == 0x2B) {
                        flags |= 1;
                    }
                    if ((D_8002E440 + i)->events[j].id == 0x30) {
                        flags |= 2;
                    }
                }
                if (flags == 3) {
                    return (D_8002E440 + i)->events[j].time - start;
                }
            }
        }
        i = (i + 1) % SCHED_RING_SIZE;
    }
    return 0.0;
}

f64 func_UDBG_0075C(void) {
    SchedEvent* e; // unused: sizes the frame
    s32 j;
    s32 i;
    s32 started;
    s32 flags;
    f64 start;
    s32 idx;

    idx = D_8002F270;
    i = (idx + 1) % SCHED_RING_SIZE;
    started = 0;
    flags = 0;
    while (i != idx) {
        for (j = 0; j < D_8002EDB8[i]; j++) {
            if (started == 0) {
                if ((D_8002E440 + i)->events[j].id == 0x29) {
                    started = 1;
                    start = (D_8002E440 + i)->events[j].time;
                }
            } else {
                if ((started != 0) && ((D_8002E440 + i)->events[j].id == 0x2C)) {
                    flags |= 1;
                }
                if (flags == 1) {
                    return (D_8002E440 + i)->events[j].time - start;
                }
            }
        }
        i = (i + 1) % SCHED_RING_SIZE;
    }
    return 0.0;
}

f64 func_UDBG_008E4(void) {
    s32 j;
    s32 i;
    s32 started;
    f64 start;
    s32 idx;

    idx = D_8002F270;
    i = (idx + 1) % SCHED_RING_SIZE;
    start = 0.0;
    started = 0;
    while (i != idx) {
        for (j = 0; j < D_8002EDA0[i]; j++) {
            if (started == 0) {
                if ((D_8002DAE0 + i)->events[j].id == 0x29) {
                    started = 1;
                    start = (D_8002DAE0 + i)->events[j].time;
                }
            } else if ((started != 0) && ((D_8002DAE0 + i)->events[j].id == 0x2C)) {
                return (D_8002DAE0 + i)->events[j].time - start;
            }
        }
        i = (i + 1) % SCHED_RING_SIZE;
    }
    return 0;
}

f64 func_UDBG_00A2C(void) {
    s32 j;
    s32 i;
    s32 started;
    f64 start;
    s32 idx;

    idx = D_8002F270;
    i = (idx + 1) % SCHED_RING_SIZE;
    start = 0.0;
    started = 0;
    while (i != idx) {
        for (j = 0; j < D_8002EDA0[i]; j++) {
            if (started == 0) {
                if ((D_8002DAE0 + i)->events[j].id == 0x2A) {
                    started = 1;
                    start = (D_8002DAE0 + i)->events[j].time;
                }
            } else if ((started != 0) && ((D_8002DAE0 + i)->events[j].id == 0x2B)) {
                return (D_8002DAE0 + i)->events[j].time - start;
            }
        }
        i = (i + 1) % SCHED_RING_SIZE;
    }
    return 0;
}

// Pilotwings 64 uvDbg_80231F04
void func_UDBG_00B74(f32 arg0, f32 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5) {
    s16 sp36;
    s16 sp34;
    s16 sp32;

    sp36 = arg2 + 2;
    sp34 = (s16)((arg0 * 1000.0f * 2) + 26.0f);
    sp32 = (s16)((arg1 * 1000.0f * 2) + 26.0f);
    if (arg0 < 0.0f) {
        return;
    }
    if (sp32 < sp34) {
        return;
    }
    if (sp34 > D_UDBG_B00078->screenWidth()) {
        return;
    }
    if (sp32 >= D_UDBG_B00078->screenWidth()) {
        sp32 = D_UDBG_B00078->screenWidth() - 1;
    }
    if (sp34 == sp32) {
        sp32 = sp34 + 1;
    }
    D_UDBG_B00078->setColor(arg3 / 255.0f, arg4 / 255.0f, arg5 / 255.0f, 1.0f);
    D_UDBG_B0007C->rect(sp34, arg2, sp32, sp36);
}

const char D_UDBG_R00000[] = "start: %f  (%d)   finish: %f (%d)\n";

void func_UDBG_00D74(s32 arg0) {
    s32 mem;
    char buf[0x54];

    D_UDBG_B00068->set(D_UDBG_D00000);
    D_UDBG_B00068->color(0xFF, 0, 0, 0xFF);
    D_UDBG_B00074->push();
    D_UDBG_B00074->setFlags(0xFFF);
    D_UDBG_B00074->clearFlags(0x80F00000);
    mem = func_80003294();
    D_UDBG_B0006C->sprintf(buf, "MEM  %d", mem);
    D_UDBG_B00068->printStr(40, 200, buf);
    D_UDBG_B00074->pop();
}

// Pilotwings 64 uvDbg_8023217C. The multiplier's home sits between the coordinates and a
// 0x50-byte buffer (the frame has no other room for it); `val` receives each product as in
// Pilotwings 64.
static const char D_UDBG_R0002C[] = "RET  %d";
static const char D_UDBG_R00034[] = "GFX  %d";
static const char D_UDBG_R0003C[] = "CPU  %d";
static const char D_UDBG_R00044[] = "AUD  %d";
static const char D_UDBG_R0004C[] = "ACPU %d";
void func_UDBG_00E74(u8 arg0, u8 arg1) {
    s32 val;
    s16 xPos;
    s16 yPos;
    f64 multiplier;
    char buf[0x50];

    yPos = 70;
    if (arg1 == 1) {
        multiplier = 1000.0;
    } else {
        multiplier = 1000000.0;
    }
    D_UDBG_B00068->set(D_UDBG_D00000);
    D_UDBG_B00068->color(0xFF, 0xFF, 0x00, 0xFF);
    D_UDBG_B00074->push();
    D_UDBG_B00074->setFlags(0xFFF);
    D_UDBG_B00074->clearFlags(0x80F00000);
    if (arg0 & 0x01) {
        val = func_UDBG_00520() * multiplier;
        D_UDBG_B0006C->sprintf(buf, D_UDBG_R0002C, val);
        D_UDBG_B00068->printStr(25, 70, buf);
        yPos = D_UDBG_B00068->height() + 73;
    }
    if (arg0 & 0x02) {
        val = func_UDBG_005B8() * multiplier;
        D_UDBG_B0006C->sprintf(buf, D_UDBG_R00034, val);
        D_UDBG_B00068->printStr(25, yPos, buf);
        yPos += D_UDBG_B00068->height() + 3;
    }
    if (arg0 & 0x04) {
        val = func_UDBG_00A2C() * multiplier;
        D_UDBG_B0006C->sprintf(buf, D_UDBG_R0003C, val);
        D_UDBG_B00068->printStr(25, yPos, buf);
        yPos += D_UDBG_B00068->height() + 3;
    }
    // `xPos = 95;` would be propagated into both calls; the ROM keeps xPos in its frame slot
    xPos = xPos * 0 + 95;
    yPos = 70;
    if (arg0 & 0x08) {
        val = func_UDBG_0075C() * multiplier;
        D_UDBG_B0006C->sprintf(buf, D_UDBG_R00044, val);
        D_UDBG_B00068->printStr(xPos, 70, buf);
        yPos = D_UDBG_B00068->height() + 73;
    }
    if (arg0 & 0x10) {
        val = func_UDBG_008E4() * multiplier;
        D_UDBG_B0006C->sprintf(buf, D_UDBG_R0004C, val);
        D_UDBG_B00068->printStr(xPos, yPos, buf);
        yPos += D_UDBG_B00068->height() + 3;
    }
    D_UDBG_B00074->pop();
}

// the printing counterpart of func_UDBG_00D74, compiled out
void func_UDBG_011BC(u8 arg0) {
}

// Pilotwings 64 uvDbg_802323A8 (the printing version, compiled out here)
void func_UDBG_011C4(u8 arg0, u8 arg1) {
}

void func_UDBG_011D0(char* name, s32 which, s32* y, s32 perFrame) {
    char buf[0x50];
    f64 gfxTime;
    s32 pad;
    s32 count;
    s32 x;

    gfxTime = func_UDBG_005B8();
    count = D_UDBG_B00074->getCnt(which);
    D_UDBG_B0006C->sprintf(buf, "%4.4s %+6.0d", name, count);
    D_UDBG_B00068->printStr(25, *y, buf);
    if ((gfxTime != 0.0) && (perFrame != 0)) {
        // The ROM keeps x as a variable spilled across the call; a plain constant assignment is
        // propagated into the use. A self-referencing definition that folds to the constant is
        // not propagated (the same lever as in func_UDBG_014E4).
        x = x * 0 + 125;
        D_UDBG_B0006C->sprintf(buf, "%+6.0d", (s32)(count / gfxTime));
        D_UDBG_B00068->printStr(x, *y, buf);
    }
    *y += D_UDBG_B00068->height() + 3;
}

// Pilotwings 64 uvDbg_80232554
void func_UDBG_01318(s32 arg0) {
    s32 y;

    y = 110;
    D_UDBG_B00068->color(0xFF, 0xFF, 0, 0xFF);
    D_UDBG_B00074->push();
    D_UDBG_B00074->setFlags(0xFFF);
    D_UDBG_B00074->clearFlags(0x80F00000);
    if (arg0 & 0x001) {
        func_UDBG_011D0("VXFM", 0, &y, arg0 & 0x200);
    }
    if (arg0 & 0x002) {
        func_UDBG_011D0("TRI ", 1, &y, arg0 & 0x200);
    }
    if (arg0 & 0x004) {
        func_UDBG_011D0("MLD ", 2, &y, arg0 & 0x200);
    }
    if (arg0 & 0x008) {
        func_UDBG_011D0("MMU ", 3, &y, arg0 & 0x200);
    }
    if (arg0 & 0x010) {
        func_UDBG_011D0("TXL ", 4, &y, arg0 & 0x200);
    }
    if (arg0 & 0x020) {
        func_UDBG_011D0("GFX ", 5, &y, arg0 & 0x200);
    }
    if (arg0 & 0x040) {
        func_UDBG_011D0("VCL ", 6, &y, arg0 & 0x200);
    }
    if (arg0 & 0x080) {
        func_UDBG_011D0("VTX ", 7, &y, arg0 & 0x200);
    }
    if (arg0 & 0x100) {
        func_UDBG_011D0("SYNC", 8, &y, arg0 & 0x200);
    }
    D_UDBG_B00074->pop();
}

// Pilotwings 64 uvDbg_80232738 (the printing version, compiled out here)
void func_UDBG_014DC() {
}

// unused strings after "SYNC"
static const char sDebugFrameTimeMsg[] = "frame time %f\n";
static const char sDebugStartedMsg[] = "started at %f\n";
static const char sDebugFinishedMsg[] = "finished at %f\n";
static const char sDebugNewlineMsg[] = "\n\n";

// Pilotwings 64 uvDbg_8023286C
// The ROM keeps x in $s0 across the calls and materialises each new value as a constant: only a
// self-referencing definition that folds to a constant does that (`x = 58` is propagated into the
// rect call, `x += 32` folds only the first step). The natural spelling is open.
void func_UDBG_014E4(void) {
    s32 x;

    D_UDBG_B00074->push();
    D_UDBG_B00074->setFlags(0xFFF);
    D_UDBG_B00074->clearFlags(0x80F00000);
    x = 26;
    D_UDBG_B00078->setColor(0.0f, 0.0f, 0.0f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 58, 63);
    x = x * 0 + 58;
    D_UDBG_B00078->setColor(0.2f, 0.2f, 0.2f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 92, 63);
    x = x * 0 + 92;
    D_UDBG_B00078->setColor(0.0f, 0.0f, 0.0f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 126, 63);
    x = x * 0 + 126;
    D_UDBG_B00078->setColor(0.2f, 0.2f, 0.2f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 158, 63);
    x = x * 0 + 158;
    D_UDBG_B00078->setColor(0.0f, 0.0f, 0.0f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 192, 63);
    x = x * 0 + 192;
    D_UDBG_B00078->setColor(0.2f, 0.2f, 0.2f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 226, 63);
    x = x * 0 + 226;
    D_UDBG_B00078->setColor(0.0f, 0.0f, 0.0f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 258, 63);
    x = x * 0 + 258;
    D_UDBG_B00078->setColor(0.2f, 0.2f, 0.2f, 1.0f);
    D_UDBG_B0007C->rect(x, 45, 292, 63);
    D_UDBG_B00074->pop();
}

// Pilotwings 64 uvDbg_80232EBC
void func_UDBG_017A0(void) {
}

// Pilotwings 64 uvDbg_80232ECC
void func_UDBG_017A8(s32 arg0, s32 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5) {
    s32 idx;
    SchedEvent* sp4C;
    s32 sp48;
    s32 sp44;
    s32 sp40;
    s32* sp38;
    s32 sp3C;
    s32 sp34;
    s32 sp30;
    f64 sp28;
    f64 sp20;
    s32 first;

    idx = D_8002F270;
    first = (idx + 1) % SCHED_RING_SIZE;
    sp44 = first;
    sp28 = D_8002EDD0[sp44];
    if (arg0 == 0) {
        sp38 = D_8002EDA0;
    } else {
        sp38 = D_8002EDB8;
    }

    if (arg1 == 0x29) {
        sp34 = 0x29;
        sp30 = 0x2C;
    } else {
        sp34 = 0x2A;
        sp30 = 0x2B;
    }

    sp48 = -1;
    sp3C = 0;
    for (;;) {
        sp48 += 1;
        if (sp48 > sp38[sp44]) {
            sp3C += 1;
            sp48 = 0;
            sp44 = (sp44 + 1) % SCHED_RING_SIZE;
        }
        if (sp3C >= 5) {
            break;
        }
        if (arg0 == 0) {
            sp4C = &D_8002DAE0[sp44].events[sp48];
        } else {
            sp4C = &D_8002E440[sp44].events[sp48];
        }
        if (sp4C->id == sp34) {
            break;
        }
        if (sp4C->id == sp30) {
            func_UDBG_00B74(0.0f, (f32)(sp4C->time - sp28), arg2, arg3, arg4, arg5);
            break;
        }
    }

    sp48 = -1;
    sp3C = 0;
    sp40 = -1;
    sp44 = first;

    for (;;) {
        sp48 += 1;
        if (sp48 > sp38[sp44]) {
            sp3C += 1;
            sp48 = 0;
            sp44 = (sp44 + 1) % SCHED_RING_SIZE;
        }
        if (sp3C >= 4) {
            break;
        }
        if (arg0 == 0) {
            sp4C = &D_8002DAE0[sp44].events[sp48];
        } else {
            sp4C = &D_8002E440[sp44].events[sp48];
        }
        if (sp40 != sp34) {
            if (sp4C->id == sp34) {
                sp40 = sp34;
                sp20 = sp4C->time;
            }
        } else if (sp4C->id != sp30) {
        } else {
            func_UDBG_00B74((f32)(sp20 - sp28), (f32)(sp4C->time - sp28), arg2, arg3, arg4, arg5);
            sp40 = -1;
        }
    }
}

// Pilotwings 64 uvDbg_80233310
void func_UDBG_01AFC(void) {
    func_UDBG_017A8(0, 0x2A, 0x3C, 0x00, 0x00, 0xFF);
    func_UDBG_017A8(0, 0x29, 0x37, 0xFF, 0x00, 0xFF);
    func_UDBG_017A8(1, 0x2A, 0x32, 0x00, 0xFF, 0x00);
    func_UDBG_017A8(1, 0x29, 0x2D, 0xFF, 0x00, 0x00);
}

// Pilotwings 64 uvDbg_802333AC
void func_UDBG_01B90(u8 arg0) {
    Mtx4F sp68;
    Mtx4F sp28;

    D_UDBG_B00084->setOrtho(&sp28, 0.0f, D_UDBG_B00078->screenWidth(), 0.0f, D_UDBG_B00078->screenHeight());
    D_UDBG_B00084->projPushF(&sp28);
    D_UDBG_B00084->setIdentity(&sp68);
    D_UDBG_B00084->viewLoad(&sp68);
    D_UDBG_B00078->setViewport(0, D_UDBG_B00078->screenWidth() - 1, 0, D_UDBG_B00078->screenHeight() - 1);
    func_UDBG_014E4();
    D_UDBG_B00074->push();
    D_UDBG_B00074->setFlags(0xFFF);
    D_UDBG_B00074->clearFlags(0xF00000);
    func_UDBG_017A0();
    func_UDBG_01AFC();
    D_UDBG_B00074->pop();
}

// Pilotwings 64 uvDbg_8023345C
void func_UDBG_01D20(u8 arg0, u8 arg1, u8 arg2) {
    if (arg1 == 1) {
        func_UDBG_01B90(arg0);
    } else if (arg1 == 2) {
        func_UDBG_00E74(arg0, arg2);
    } else {
        func_UDBG_011C4(arg0, arg2);
    }
}

// Pilotwings 64 uvDbgCnt
void uvDbgCnt(s32 arg0, s32 arg1) {
    if (arg0 == 0) {
        return;
    } else {
        if (arg1 == 1) {
        } else if (arg1 == 2) {
            func_UDBG_01318(arg0);
        } else if (arg1 == 3) {
            func_UDBG_014DC();
        }
    }
}

// Pilotwings 64 uvDbg_80233590
void func_UDBG_01DE8(s32 contIdx) {
    u32 addr;
    f32 sx;
    f32 sy;
    f32 x;
    f32 y;
    s32 sp78;
    s32 sp74;
    s32 sp70;
    s32 i;

    x = 0;
    y = 0;
    D_UDBG_B00078->unk20();
    while (D_UDBG_B00080->update() != 0) {
        sx = D_UDBG_B00080->getStick(contIdx, 0);
        sy = D_UDBG_B00080->getStick(contIdx, 1);
        x += sx * FABS(sx) * 0.05f;
        y += sy * FABS(sy) * 0.2f;
        if (x > 2.0f * D_UDBG_B00078->screenWidth() * 0.0625f) {
            x = 0, y += 1.0f;
        }
        if (x < 0) {
            x = 2.0f * D_UDBG_B00078->screenWidth() * 0.0625f, y -= 1.0f;
        }
        if (y < 0.0f) {
            y = 0;
        }
        if (y > 4194304.0f / (2.0f * D_UDBG_B00078->screenWidth())) {
            y = 4194304.0f / (2.0f * D_UDBG_B00078->screenWidth());
        }
        addr = ((D_UDBG_B00078->screenWidth() * (s32)y * 2) + ((s32)x * 16) + 0x8000003F) & ~0x3F;
        osViSwapBuffer((void*)(addr - 0x13240));
        if (D_UDBG_B00080->buttonHeld(contIdx, Z_TRIG) != 0) {
            break;
        }
        if (D_UDBG_B00080->buttonHeld(contIdx, START_BUTTON) != 0) {
            break;
        }
        if (D_UDBG_B00080->buttonPress(contIdx, A_BUTTON) != 0) {
            func_8000226C(&sp78, &sp70, &sp74, addr);
            for (i = 0; i < 2; i++) {
            }
        }
    }
    D_UDBG_B00078->unk04();
}

void func_UDBG_02128(void) {
    s32 i;
    char* names[7] = {
        "static code", "frame buffers", "audio heap", "modules", "data", "unknown", "free",
    };
    s32 sizes[7];
    s32 tags[50];
    s32 blockSizes[50];
    s32 size;
    s32 count;
    s32 n;

    sizes[0] = D_80033770 - D_80000450;
    sizes[1] = D_UDBG_B00078->screenWidth() * D_UDBG_B00078->screenHeight() * 6;
    sizes[2] = D_UDBG_B00070->heapSize();
    sizes[5] = 0;
    sizes[3] = 0;
    sizes[4] = 0;
    sizes[6] = func_80003294();
    func_8000218C(tags, blockSizes, &count, 50);
    for (i = 0; i < count; i++) {
        if (tags[i] == 'UVMO') {
            sizes[3] += blockSizes[i];
        } else {
            sizes[4] += blockSizes[i];
        }
    }
    sizes[3] = sizes[3] - sizes[2] - sizes[1];
    sizes[5] = D_80000318 - sizes[0] - sizes[1] - sizes[2] - sizes[3] - sizes[4] - sizes[6];
    for (i = 0; i < 7; i++) {
    }
    for (i = 0; i < count; i++) {
        if (tags[i] == 'UVMO') {
        }
    }
    n = func_80001654('UVMO');
    for (i = 0; i < n; i++) {
        size = func_800017A4('UVMO', i);
        if (D_8002DA70[i] == 'AMGR') {
            size -= sizes[2];
        }
        if (D_8002DA70[i] == 'GMGR') {
            size -= sizes[1];
        }
        if (size) {
        }
    }
}

void func_UDBG_02490(void) {
    s32 i;
    char* names[6] = {
        "unknown", "static code", "filemap", "filesys", "free 8", "free 16",
    };
    s32 sizes[6];
    s32 tags[50];
    s32 blockSizes[50];
    s32 count;

    sizes[0] = (s32)D_00001050;
    sizes[1] = D_000237D0 - D_00001050;
    sizes[2] = D_8002D9AC;
    sizes[3] = D_8002D9A8;
    sizes[4] = 0x800000 - D_8002D9B0;
    sizes[5] = 0x1000000 - D_8002D9B0;
    for (i = 0; i < 6; i++) {
    }
    func_80002088(tags, blockSizes, &count, 50);
    for (i = 0; i < count; i++) {
    }
}

void func_UDBG_02590(s32 arg0) {
    if (D_UDBG_B00048[arg0] != 0) {
        D_UDBG_B00048[arg0] = 0;
    }
}

void func_UDBG_025B8(char* name, f32 ms, s32* y) {
    char buf[0x100];

    sprintf(buf, "%12.12s : %5.2f", name, ms);
    D_UDBG_B00068->printStr(30, *y, buf);
    *y -= 10;
}

void func_UDBG_0262C(void) {
    s32 y;

    y = 200;
    D_UDBG_B00068->set(D_UDBG_D00000);
    D_UDBG_B00068->color(0xFF, 0xFF, 0, 0xFF);
    func_UDBG_025B8("PRE", (D_UDBG_B00004 - D_UDBG_B00000) * 1000.0f, &y);
    func_UDBG_025B8("ENV", (D_UDBG_B00008 - D_UDBG_B00004) * 1000.0f, &y);
    func_UDBG_025B8("TERRA", (D_UDBG_B0000C - D_UDBG_B00008) * 1000.0f, &y);
    func_UDBG_025B8("TILEFAR", (D_UDBG_B00010 - D_UDBG_B0000C) * 1000.0f, &y);
    func_UDBG_025B8("DOBJ", (D_UDBG_B00014 - D_UDBG_B00010) * 1000.0f, &y);
    func_UDBG_025B8("FX", (D_UDBG_B00018 - D_UDBG_B00014) * 1000.0f, &y);
    func_UDBG_025B8("DOBJ1", (D_UDBG_B0001C - D_UDBG_B00018) * 1000.0f, &y);
    func_UDBG_025B8("FOG", (D_UDBG_B00020 - D_UDBG_B0001C) * 1000.0f, &y);
    func_UDBG_025B8("SORT1", (D_UDBG_B00024 - D_UDBG_B00020) * 1000.0f, &y);
    func_UDBG_025B8("FOGOVER", (D_UDBG_B00028 - D_UDBG_B00024) * 1000.0f, &y);
    func_UDBG_025B8("PFX", (D_UDBG_B0002C - D_UDBG_B00028) * 1000.0f, &y);
    func_UDBG_025B8("TILENEAR", (D_UDBG_B00030 - D_UDBG_B0002C) * 1000.0f, &y);
    func_UDBG_025B8("DOBJ2", (D_UDBG_B00034 - D_UDBG_B00030) * 1000.0f, &y);
    func_UDBG_025B8("SORT2", (D_UDBG_B00038 - D_UDBG_B00034) * 1000.0f, &y);
    func_UDBG_025B8("SHADOW", (D_UDBG_B0003C - D_UDBG_B00038) * 1000.0f, &y);
    func_UDBG_025B8("DOBJCLOSE", (D_UDBG_B00040 - D_UDBG_B0003C) * 1000.0f, &y);
    func_UDBG_025B8("POST", (D_UDBG_B00044 - D_UDBG_B00040) * 1000.0f, &y);
}

void func_UDBG_029D4(s32 fontId) {
    D_UDBG_D00000 = fontId;
}

void func_UDBG_029E0(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        D_UDBG_B00048[i] = 1;
    }
}

void func_UDBG_02A14(s32 arg0) {
    s32 list;

    D_UDBG_B00088->open(arg0, 6, &list, 0);
    D_UDBG_B0008C->add(list, func_UDBG_00000, 0, 0x01);
    D_UDBG_B0008C->add(list, func_UDBG_0002C, 0, 0x13);
    D_UDBG_B0008C->add(list, func_UDBG_00058, 0, 0x15);
    D_UDBG_B0008C->add(list, func_UDBG_00084, 0, 0x29);
    D_UDBG_B0008C->add(list, func_UDBG_000B0, 0, 0x2E);
    D_UDBG_B0008C->add(list, func_UDBG_000DC, 0, 0x3D);
    D_UDBG_B0008C->add(list, func_UDBG_00108, 0, 0x42);
    D_UDBG_B0008C->add(list, func_UDBG_00134, 0, 0x51);
    D_UDBG_B0008C->add(list, func_UDBG_00160, 0, 0x53);
    D_UDBG_B0008C->add(list, func_UDBG_0018C, 0, 0x56);
    D_UDBG_B0008C->add(list, func_UDBG_001B8, 0, 0x58);
    D_UDBG_B0008C->add(list, func_UDBG_001E4, 0, 0x5B);
    D_UDBG_B0008C->add(list, func_UDBG_00210, 0, 0x65);
    D_UDBG_B0008C->add(list, func_UDBG_0023C, 0, 0x6F);
    D_UDBG_B0008C->add(list, func_UDBG_00268, 0, 0x74);
    D_UDBG_B0008C->add(list, func_UDBG_00294, 0, 0x83);
    D_UDBG_B0008C->add(list, func_UDBG_002C0, 0, 0x97);
    D_UDBG_B0008C->add(list, func_UDBG_002EC, 0, 0xFE);
    D_UDBG_B0008C->add(list, func_UDBG_02590, 0, 0xFF);
}

void func_UDBG_02CB8(u8 arg0, u8 arg1) {
    if (arg1 == 2) {
        func_UDBG_00D74(arg0);
    } else {
        func_UDBG_011BC(arg0);
    }
}

void func_UDBG_02D00(void) {
    func_UDBG_0262C();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(DebugInterface*);
} D_UDBG_D00038 = { 0x2C, 0, func_UDBG_00318 };

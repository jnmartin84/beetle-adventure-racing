// filmroll.o: full-screen transitions between the two frame buffers: a film roll, a flickering
// roll and dissolving circles (frol)
#include "common.h"
#include "kernel.h"

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

typedef struct {
    u32 front;
    u32 back;
} FrameBuffers;

typedef struct {
    s32 active;
    s32 x;
    s32 y;
    s32 r;
} Blob; // size = 0x10

typedef struct {
    void (*unload)(void);
    void (*begin)(s32 mode);
    void (*roll)(void);
    void (*flickerRoll)(void);
    void (*dissolve)(void);
} FilmrollInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00;
    void (*unk04)(void);
    void *unk08[(0x20 - 0x8) / 4];
    void (*unk20)(void);
    void *unk24[(0x6C - 0x24) / 4];
    u32 (*unk6C)(void);
    u32 (*unk70)(void);
    void (*unk74)(void);
    void (*unk78)(s32);
} GmgrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x30 / 4];
    void (*unk30)(void);
    void *unk34[(0x48 - 0x34) / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x60 - 0x4C) / 4];
    void (*unk60)(SoundHandle *handle, s32 id, s32, f32 volume);
    void *unk64[(0x70 - 0x64) / 4];
    void (*unk70)(SoundHandle *handle);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *handle);
} SndInterface;

extern void uvSc_80004B2C(s32);

extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern SndInterface *D_80025C78;  // snd.o

static s32 D_frol_B00000;
static FrameBuffers D_frol_B00008;
static SoundHandle D_frol_B00010;
static Blob D_frol_B00018[10];
static s32 D_frol_B000B8;
static SoundHandle D_frol_B000C0;

void func_frol_00060(void);
void func_frol_00068(s32 mode);
void func_frol_00170(void);
void func_frol_0035C(void);
void func_frol_00588(Blob *b);
void func_frol_0062C(void);
void func_frol_00634(Blob *b);
void func_frol_00720(void);

void func_frol_00000(FilmrollInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_frol_00060;
    iface->begin = func_frol_00068;
    iface->roll = func_frol_00170;
    iface->flickerRoll = func_frol_0035C;
    iface->dissolve = func_frol_00720;
}

void func_frol_00060(void) {
}

void func_frol_00068(s32 mode) {
    u32 tmp;

    D_80025C08->unk74();
    D_frol_B00008.front = D_80025C08->unk70();
    D_frol_B00008.back = D_80025C08->unk6C();
    D_80025C08->unk78(0);
    if (mode != 2 && ((mode == 1) ^ (D_frol_B00008.front < D_frol_B00008.back))) {
        D_80025C78->unk30();
        D_80025C08->unk04();
        D_80025C08->unk20();
        D_80025C08->unk74();
        tmp = D_frol_B00008.front;
        D_frol_B00008.front = D_frol_B00008.back;
        D_frol_B00008.back = tmp;
    }
    uvSc_80004B2C(1);
}

void func_frol_00170(void) {
    u32 buf;
    s32 dir;
    s32 flip;

    buf = D_frol_B00008.front;
    flip = 0;
    D_80025C08->unk20();
    D_80025C08->unk74();
    dir = (buf < D_frol_B00008.back) ? 1 : -1;
    while ((dir == -1 && D_frol_B00008.back < buf) || (dir == 1 && buf < D_frol_B00008.back)) {
        D_80025C78->unk30();
        D_80025C08->unk04();
        D_80025C08->unk20();
        osViSwapBuffer((void *)buf);
        D_80025C08->unk74();
        buf += dir * 0xF00;
        flip = 1 - flip;
    }
    D_80025C78->unk30();
    D_80025C08->unk04();
    D_80025C08->unk20();
    osViSwapBuffer((void *)D_frol_B00008.back);
    D_80025C08->unk74();
    D_80025C08->unk78(1);
    uvSc_80004B2C(0);
    D_80025C78->unk30();
    D_80025C08->unk04();
}

void func_frol_0035C(void) {
    u32 buf;
    s32 dir;
    s32 flip;

    buf = D_frol_B00008.front;
    flip = 0;
    D_80025C08->unk20();
    D_80025C08->unk74();
    dir = (buf < D_frol_B00008.back) ? 1 : -1;
    D_80025C78->unkCC(&D_frol_B00010);
    D_80025C78->unk60(&D_frol_B00010, 0x59, 8000, D_80025C78->unk48() * 0.8f);
    while ((dir == -1 && D_frol_B00008.back < buf) || (dir == 1 && buf < D_frol_B00008.back)) {
        D_80025C78->unk30();
        D_80025C08->unk04();
        D_80025C08->unk20();
        osViSwapBuffer((void *)buf);
        D_80025C08->unk74();
        buf += dir * 0x1180;
        if (flip != 0) {
            osViBlack(FALSE);
        } else {
            osViBlack(TRUE);
        }
        flip = 1 - flip;
    }
    osViBlack(FALSE);
    D_80025C78->unk70(&D_frol_B00010);
    D_80025C08->unk78(flip);
    D_80025C08->unk04();
}

void func_frol_00588(Blob *b) {
    D_frol_B000B8++;
    b->active = TRUE;
    b->x = D_80025C2C->randF() * 319.0f;
    b->y = D_80025C2C->randF() * 239.0f;
    b->r = 0;
}

void func_frol_0062C(void) {
}

void func_frol_00634(Blob *b) {
    s16 *src;
    s16 *dst;
    s32 dx;
    s32 dy;
    s32 x;
    s32 y;

    src = (s16 *)D_frol_B00008.front;
    dst = (s16 *)D_frol_B00008.back;
    for (dx = -b->r; dx <= b->r; dx++) {
        for (dy = -b->r; dy <= b->r; dy++) {
            x = b->x + dx;
            y = b->y + dy;
            if (x >= 2 && x < 318 && y >= 2 && y < 238 && b->r * b->r >= dx * dx + dy * dy) {
                dst[x * 320 + y] = src[x * 320 + y];
            }
        }
    }
}

void func_frol_00720(void) {
    s32 i;
    s32 frame;

    uvSc_80004B2C(1);
    D_80025C08->unk20();
    D_80025C08->unk74();
    D_80025C78->unkCC(&D_frol_B000C0);
    D_80025C78->unk60(&D_frol_B000C0, 0x4F, 8000, D_80025C78->unk48() * 0.8f);
    D_frol_B00008.front = D_80025C08->unk70();
    D_frol_B00008.back = D_80025C08->unk6C();
    D_frol_B000B8 = 0;
    for (i = 0; i < 10; i++) {
        D_frol_B00018[i].active = FALSE;
    }
    for (i = 0; i < 10; i++) {
        func_frol_00588(D_frol_B00018 + i);
    }
    for (frame = 0; frame < 180; frame++) {
        for (i = 0; i < 10; i++) {
            if (D_frol_B00018[i].active) {
                D_frol_B00018[i].r++;
                func_frol_00634(&D_frol_B00018[i]);
                if (D_frol_B00018[i].r > 10) {
                    D_frol_B00018[i].active = FALSE;
                    D_frol_B000B8--;
                }
            } else if (D_frol_B000B8 < 10) {
                func_frol_00588(D_frol_B00018 + i);
            }
        }
        D_80025C78->unk30();
        D_80025C08->unk04();
        D_80025C08->unk20();
        D_80025C08->unk74();
    }
    D_80025C78->unk70(&D_frol_B000C0);
    D_80025C08->unk78(0);
    uvSc_80004B2C(0);
    D_80025C08->unk04();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FilmrollInterface *);
} D_frol_D00000 = { 0x14, 0, func_frol_00000 };

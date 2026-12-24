// ripple.o: water ripples, up to 48 expanding and fading textured quads (ripl)
#include "common.h"
#include "kernel.h"

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ Mtx4F mtx;
    /* 0x40 */ f32 radius;
    /* 0x44 */ f32 alpha;
    /* 0x48 */ f32 scale;
    /* 0x4C */ s32 active;
} Ripple; // size = 0x50

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*spawn)(Mtx4F *mtx, f32 scale);
    void (*init)(s32 channel);
    s32 (*count)(void);
    void (*reset)(void);
} RippleInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Mtx *dst, Mtx4F *src);
    void (*unk0C)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x30 - 0x10) / 4];
    void (*scale)(Mtx4F *mtx, f32 x, f32 y, f32 z);
    void *unk34[(0x68 - 0x34) / 4];
    void (*unk68)(Mtx *mtx, s32);
    void *unk6C;
    void (*unk70)(void);
} FmtxInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*unk0C)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*unk20)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern CbckInterface *D_80025BE0;  // uvcback_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o

static s32 D_ripl_B00000[2];
static Ripple D_ripl_B00008[48];
static s32 D_ripl_B00F08;

void func_ripl_001E8(s32 arg0);
void func_ripl_002D8(void);
void func_ripl_004C4(Mtx4F *mtx, f32 scale);
void func_ripl_005A0(s32 channel);
s32 func_ripl_006AC(void);
void func_ripl_006B8(void);
void func_ripl_006E0(void);

void func_ripl_00000(Ripple *r) {
    s32 a;
    s32 s;
    Mtx mtx;

    a = r->alpha * 255.0f;
    s = r->scale * r->radius * 100.0f;
    D_80025BFC->unk08(&mtx, &r->mtx);
    D_80025BFC->unk68(&mtx, 1);
    D_80025C38->unk0C();
    D_80025C38->unk04(-s, -s, 0, -0x400, -0x400, 0xFF, 0xFF, 0xFF, a);
    D_80025C38->unk04(s, -s, 0, 0x400, -0x400, 0xFF, 0xFF, 0xFF, a);
    D_80025C38->unk04(s, s, 0, 0x400, 0x400, 0xFF, 0xFF, 0xFF, a);
    D_80025C38->unk04(-s, s, 0, -0x400, 0x400, 0xFF, 0xFF, 0xFF, a);
    D_80025C38->unk20();
    D_80025BFC->unk70();
}

void func_ripl_001E8(s32 arg0) {
    Ripple *r;
    s32 i;

    for (i = 0; i < 48; i++) {
        if (D_ripl_B00008[i].active) {
            break;
        }
    }
    if (i != 48) {
        D_80025C44->unk50();
        D_80025C44->unk14(0x7D);
        D_80025C44->unk0C(0x04E00000);
        for (; i < 48; i++) {
            if (D_ripl_B00008[i].active) {
                func_ripl_00000(&D_ripl_B00008[i]);
            }
        }
        D_80025C44->unk54();
    }
}

void func_ripl_002D8(void) {
    Ripple *r;
    s32 i;

    for (i = 0; i < 48; i++) {
        r = &D_ripl_B00008[i];
        if (r->active) {
            r->alpha -= 0.02f;
            r->radius += 0.01f;
            if (r->alpha < 0.0 || r->radius > 1.0) {
                r->active = 0;
                D_ripl_B00F08--;
            }
        }
    }
}

void func_ripl_004C4(Mtx4F *mtx, f32 scale) {
    Ripple *r;
    s32 i;

    for (i = 0; i < 48; i++) {
        if (!D_ripl_B00008[i].active) {
            break;
        }
    }
    if (i == 48) {
        return;
    }
    r = &D_ripl_B00008[i];
    D_80025BFC->unk0C(&r->mtx, mtx);
    D_80025BFC->scale(&r->mtx, 0.01f, 0.01f, 0.01f);
    r->scale = scale;
    r->radius = 0.0f;
    r->alpha = 1.0f;
    r->active = 1;
    D_ripl_B00F08++;
}

void func_ripl_005A0(s32 channel) {
    s32 cb;

    D_80025BDC->unk04(channel, 6, &cb, 0);
    if (cb != 0) {
        D_80025BE0->unk10(cb, func_ripl_001E8, 0, 0xD2);
    }
}

void func_ripl_00604(RippleInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->reset = func_ripl_006E0;
    iface->unload = func_ripl_006B8;
    iface->update = func_ripl_002D8;
    iface->spawn = func_ripl_004C4;
    iface->init = func_ripl_005A0;
    iface->count = func_ripl_006AC;
#line 184
    uvFtAcquire('UVTX', 0x7D);
#line 191
    i = 0;
    while (i < 48) {
        D_ripl_B00008[i].active = 0;
        i++;
    }
    D_ripl_B00F08 = 0;
}

s32 func_ripl_006AC(void) {
    return D_ripl_B00F08;
}

void func_ripl_006B8(void) {
    uvFtRelease('UVTX', 0x7D);
}

void func_ripl_006E0(void) {
    s32 i;

    i = 0;
    while (i < 48) {
        D_ripl_B00008[i].active = 0;
        i++;
    }
    D_ripl_B00F08 = 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(RippleInterface *);
} D_ripl_D00000 = { 0x18, 0, func_ripl_00604 };

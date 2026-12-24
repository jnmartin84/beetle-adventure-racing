// splash.o: water splashes, up to 5 rings of 10 particle drops each, leaving ripples (spla)
#include "common.h"
#include "kernel.h"

typedef union {
    f32 m[4][4];
} Mtx4F;

// the drop pattern of a splash: spread per axis and lifetime in seconds
typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 life;
} SplashDrop; // size = 0x10

typedef struct {
    /* 0x00 */ Mtx4F mtx;
    /* 0x40 */ f32 scale;
    /* 0x44 */ s32 drops[10]; // effect handles, 0xFF when none
    /* 0x70 */ f64 start;
    /* 0x78 */ f64 lastRipple;
    /* 0x80 */ s32 ripples; // leaves ripples behind
    /* 0x84 */ s32 active;
} Splash; // size = 0x88

typedef struct {
    void (*unload)(void);
    Splash *(*spawn)(Mtx4F *mtx, f32 scale, s32 ripples);
    void (*update)(void);
    void (*clear)(void);
} SplashInterface;

// interface table of ripple.o (ripl)
typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*spawn)(Mtx4F *mtx, f32 scale);
} RippleInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *mtx);
} FmtxInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
    f32 (*cosF)(f32);
    f32 (*sinF)(f32);
    void *unk10[(0x34 - 0x10) / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvfx_rom.o (FXFX)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 fx, Mtx4F *mtx);
    void (*unk10)(s32 fx, s32 prop, ...);
    void (*unk14)(s32 fx, s32);
    s32 (*unk18)(s32);
} FxInterface;

extern FmtxInterface *D_80025BFC;   // uvfmtx_rom.o
extern MathInterface *D_80025C2C;   // uvmath_rom.o
extern FxInterface *D_80025C40;     // uvfx_rom.o
extern RippleInterface *D_80025CBC; // ripple.o
extern f32 D_80025D6C;              // time in seconds

static s32 D_spla_B00000[2];
static SplashDrop D_spla_B00008[10];
static Splash D_spla_B000A8[5];

void func_spla_0020C(void);
void func_spla_0063C(SplashInterface *iface);
void func_spla_00828(void);

Splash *func_spla_00000(Mtx4F *mtx, f32 scale, s32 ripples) {
    Splash *s;
    s32 i;

    for (i = 0; i < 5; i++) {
        if (!D_spla_B000A8[i].active) {
            break;
        }
    }
    if (i == 5) {
        return NULL;
    }
    s = &D_spla_B000A8[i];
    D_80025BFC->unk0C(&s->mtx, mtx);
    s->scale = scale;
    for (i = 0; i < 10; i++) {
        s->drops[i] = D_80025C40->unk18(7);
        if (s->drops[i] != 0xFF) {
            D_80025C40->unk14(s->drops[i], 7);
            D_80025C40->unk10(s->drops[i], 1, D_spla_B00008[i].life, 3, scale * 0.6f, scale * 0.6f, scale, 0);
            if (i % 2) {
                D_80025C40->unk10(s->drops[i], 8, 0x7A, 0);
            } else {
                D_80025C40->unk10(s->drops[i], 8, 0x79, 0);
            }
        }
    }
    s->start = D_80025D6C;
    s->lastRipple = s->start;
    s->active = 1;
    s->ripples = ripples;
    return s;
}

// update: Pilotwings 64 splashUpdate (app/splash.c), with its `timeElapsed` and `timeDelta`
// variables, the parameter table indexed by the drop index and the `tmpRand` carrier
void func_spla_0020C(void) {
    f64 now;
    Mtx4F mtx;
    Splash *s;
    f32 t;
    f32 angle;
    f32 h;
    f64 elapsed;
    f64 delta;
    f32 r;
    s32 i;
    s32 j;

    now = D_80025D6C;
    for (i = 0; i < 5; i++) {
        s = &D_spla_B000A8[i];
        if (!s->active) {
            continue;
        }

        for (j = 0; j < 10; j++) {
            elapsed = (now - s->start);
            if (D_spla_B00008[j].life < elapsed) {
                continue;
            }
            if (s->drops[j] == 0xFF) {
                continue;
            }

            t = (f32)(elapsed / D_spla_B00008[j].life);
            h = (t <= 0.0) ? 0.0f : D_80025C2C->sqrtF(t);
            D_80025C40->unk10(s->drops[j], 7, 1.0 - t * t, 0);
            D_80025BFC->identity(&mtx);
            angle = ((f32)j / 10.0f) * 3.1415927f * 2;
            mtx.m[3][0] = (D_80025C2C->cosF(angle) * D_spla_B00008[j].x * t * s->scale) + s->mtx.m[3][0];
            mtx.m[3][1] = (D_80025C2C->sinF(angle) * D_spla_B00008[j].y * t * s->scale) + s->mtx.m[3][1];
            mtx.m[3][2] = (D_80025C2C->cosF(h * 3.1415927f) * D_spla_B00008[j].z * s->scale) + s->mtx.m[3][2];
            D_80025C40->unk0C(s->drops[j], &mtx);
        }

        if (now - s->start < 2.0) {
            delta = now - s->lastRipple;
            if (delta > 0.4 && s->ripples) {
                D_80025BFC->identity(&mtx);
                r = D_80025C2C->randF() - 0.5f;
                mtx.m[3][0] = s->mtx.m[3][0] + (r * s->scale);
                r = D_80025C2C->randF() - 0.5f;
                mtx.m[3][1] = s->mtx.m[3][1] + (r * s->scale);
                mtx.m[3][2] = s->mtx.m[3][2] + 1.0f;
                r = ((D_80025C2C->randF() * 0.7f) + 0.3f) * s->scale;
                D_80025CBC->spawn(&mtx, r);
                s->lastRipple = now;
            }
        } else {
            s->active = 0;
        }
    }
}

void func_spla_005F8(void) {
    uvModuleRelease('ripl');
    uvFtRelease('UVTX', 0x79);
    uvFtRelease('UVTX', 0x7A);
}

void func_spla_0063C(SplashInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_spla_005F8;
    iface->spawn = func_spla_00000;
    iface->update = func_spla_0020C;
    iface->clear = func_spla_00828;
    // the lookup carries the third table store's line (iface->update) (assembler tie-break by source line)
#line 189
    D_80025CBC = uvModuleGet('ripl');
#line 195
    uvFtAcquire('UVTX', 0x79);
    uvFtAcquire('UVTX', 0x7A);
    for (i = 0; i < 5; i++) D_spla_B000A8[i].active = 0;
    D_spla_B00008[0].x = 0.6f;
    D_spla_B00008[0].y = 0.6f;
    D_spla_B00008[0].z = 0.6f;
    D_spla_B00008[0].life = 1.3f;
    D_spla_B00008[1].x = 0.4f;
    D_spla_B00008[1].y = 0.4f;
    D_spla_B00008[1].z = 0.4f;
    D_spla_B00008[1].life = 1.1f;
    D_spla_B00008[2].x = 0.4f;
    D_spla_B00008[2].y = 0.4f;
    D_spla_B00008[2].z = 0.8f;
    D_spla_B00008[2].life = 1.9f;
    D_spla_B00008[3].x = 0.55f;
    D_spla_B00008[3].y = 0.550f;
    D_spla_B00008[3].z = 0.5f;
    D_spla_B00008[3].life = 1.4f;
    D_spla_B00008[4].x = 0.1f;
    D_spla_B00008[4].y = 0.1f;
    D_spla_B00008[4].z = 0.1f;
    D_spla_B00008[4].life = 1.0f;
    D_spla_B00008[5].x = 0.5f;
    D_spla_B00008[5].y = 0.5f;
    D_spla_B00008[5].z = 1.0f;
    D_spla_B00008[5].life = 2.0f;
    D_spla_B00008[6].x = 0.4f;
    D_spla_B00008[6].y = 0.4f;
    D_spla_B00008[6].z = 0.4f;
    D_spla_B00008[6].life = 1.2f;
    D_spla_B00008[7].x = 0.5f;
    D_spla_B00008[7].y = 0.5f;
    D_spla_B00008[7].z = 0.6f;
    D_spla_B00008[7].life = 1.8f;
    D_spla_B00008[8].x = 0.5f;
    D_spla_B00008[8].y = 0.5f;
    D_spla_B00008[8].z = 0.5f;
    D_spla_B00008[8].life = 1.1f;
    D_spla_B00008[9].x = 0.2f;
    D_spla_B00008[9].y = 0.2f;
    D_spla_B00008[9].z = 0.2f;
    D_spla_B00008[9].life = 1.6f;
}

void func_spla_00828(void) {
    Splash *s;
    s32 j;
    s32 i;

    for (j = 0; j < 5; j++) {
        s = &D_spla_B000A8[j];
        if (s->active) {
            s->active = 0;
            for (i = 0; i < 10; i++) {
                if (s->drops[i] == 0xFF) {
                    continue;
                }
                D_80025C40->unk10(s->drops[i], 0xB, 0, 0);
            }
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SplashInterface *);
} D_spla_D00000 = { 0x10, 0, func_spla_0063C };

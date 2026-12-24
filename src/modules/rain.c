// rain.o: screen-space rain and snow drops drawn over a camera channel, with zones along the
// track (volumes, spheres, distance thresholds) that change the mix and the density (rain)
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
    s32 unk4;
} SoundHandle;

// one drop, a textured screen rectangle
typedef struct {
    /* 0x00 */ f32 x0;
    /* 0x04 */ f32 x1;
    /* 0x08 */ f32 y0;
    /* 0x0C */ f32 y1;
    /* 0x10 */ f32 u;
    /* 0x14 */ f32 v;
    /* 0x18 */ s16 flip;
    /* 0x1A */ s16 kind; // 0: rain streak, 1: snow flake
    /* 0x1C */ f32 scale;
    /* 0x20 */ f32 vx;
    /* 0x24 */ f32 vy;
    /* 0x28 */ f32 vz;
    /* 0x2C */ f32 depth;
} RainDrop; // size = 0x30

typedef struct {
    /* 0x0000 */ RainDrop drops[100];
    /* 0x12C0 */ s32 count;
    /* 0x12C4 */ f32 density;
    /* 0x12C8 */ f32 mix;
    /* 0x12CC */ f32 densityTarget;
    /* 0x12D0 */ f32 mixTarget;
    /* 0x12D4 */ u8 active;
    /* 0x12D8 */ s32 chan;
    /* 0x12DC */ f32 x0;
    /* 0x12E0 */ f32 x1;
    /* 0x12E4 */ f32 y0;
    /* 0x12E8 */ f32 y1;
    /* 0x12EC */ f32 cx;
    /* 0x12F0 */ f32 cy;
    /* 0x12F4 */ f32 w;
    /* 0x12F8 */ f32 h;
    /* 0x12FC */ f32 heading;
    /* 0x1300 */ Vec3F pos;
    /* 0x130C */ f32 param;
} Rain; // size = 0x1310

// a zone that sets the mix and density on either side of it
typedef struct RainZone {
    /* 0x00 */ s32 type; // 0: volume, 1: sphere, 2: distance threshold
    /* 0x04 */ s32 id;
    /* 0x08 */ f32 mixIn;
    /* 0x0C */ f32 mixOut;
    /* 0x10 */ f32 densityIn;
    /* 0x14 */ f32 densityOut;
    /* 0x18 */ struct RainZone *next;
} RainZone; // size = 0x1C

typedef struct {
    void (*unload)(void);
    Rain *(*create)(s32 chan, f32 mix, f32 density);
    void (*setActive)(Rain *rain, s32 on);
    void (*update)(Rain *rain, f32 param);
    void (*draw)(s32 chan);
    void (*set)(Rain *rain, f32 mix, f32 density);
    void (*addSphere)(s32 sphere, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn);
    void (*addThreshold)(f32 dist, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn);
    void (*addVolume)(s32 vol, f32 mixIn, f32 densityIn, f32 mixOut, f32 densityOut);
    s32 *noRain;
} RainInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x80];
    /* 0x80 */ f32 unk80; // frame time
    /* 0x84 */ u8 pad84[0x86 - 0x84];
    /* 0x86 */ s16 unk86;
} GameState;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, ...);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*length)(Vec3F *v);
    void *unk10[(0x18 - 0x10) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *vd, Vec3F *va);
    void *unk20[(0x34 - 0x20) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x84 - 0x40) / 4];
    s32 (*unk84)(void);
} GmgrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x8 / 4];
    f32 (*sinF)(f32 x);
    void *unk0C[(0x34 - 0xC) / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void (*unk14)(s32);
    void *unk18[(0x5C - 0x18) / 4];
    void (*unk5C)(s32, s32, s32, s32, f32, f32, f32, f32);
} StatInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x70 / 4];
    void (*unk70)(SoundHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *h);
} SndInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*unk0C)(f32 target, f32 cur, f32 rate);
    void *unk10[(0x68 - 0x10) / 4];
    f32 (*unk68)(f32 y, f32 x);
    void *unk6C[(0x100 - 0x6C) / 4];
    f32 (*unk100)(s32 sphere, Vec3F *a, Vec3F *b);
} MiscInterface;

// interface table of voltest.o (volt)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unk0C)(s32 vol, s32, s32 chan);
} VoltInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern CbckInterface *D_80025BE0;  // uvcback_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern MathInterface *D_80025C2C;  // uvmath_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern GameState D_80025CF0;

// tangents of the 32 streak directions the texture holds
f32 D_rain_D00000[32] = {
    0.025341f, 0.076153f, 0.127359f, 0.179231f, 0.232055f, 0.286136f, 0.341811f, 0.399449f,
    0.459471f, 0.522357f, 0.588666f, 0.659055f, 0.734313f, 0.815393f, 0.903467f, 1.0f,
    1.106847f, 1.226403f, 1.361817f, 1.517323f, 1.698757f, 1.914398f, 2.176414f, 2.503448f,
    2.925597f, 3.494839f, 4.309331f, 5.579392f, 7.851808f, 13.131447f, 39.461853f, 1e9f,
};

static s32 D_rain_B00000; // unused
static s32 D_rain_B00004; // no rain (debug switch)
static SoundHandle D_rain_B00008;
static RainZone *D_rain_B00010;
static Rain *D_rain_B00018[6];

void func_rain_0010C(void);
Rain *func_rain_00140(s32 chan, f32 mix, f32 density);
void func_rain_00388(Rain *rain, s32 on);
void func_rain_00390(f32 *best, f32 ratio, f32 *out, f32 value);
void func_rain_003D4(Rain *rain, f32 *mix, f32 *density, f32 prev, f32 cur, Vec3F *pos, Vec3F *prevPos);
void func_rain_00678(Rain *rain, f32 param);
void func_rain_008FC(Rain *rain, f32 speed, f32 turn, f32 lean);
void func_rain_00B2C(Rain *rain, RainDrop *drop);
void func_rain_00D48(Rain *rain, RainDrop *drop, f32 dx, f32 lean, f32 dy, f32 spread, f32 fall);
s32 func_rain_00F98(Rain *rain, RainDrop *drop);
void func_rain_01068(s32 chan);
void func_rain_01200(Rain *rain, RainDrop *drop);
void func_rain_01304(Rain *rain, f32 mix, f32 density);
void func_rain_01404(s32 sphere, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn);
void func_rain_01478(f32 dist, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn);
void func_rain_0157C(s32 vol, f32 mixIn, f32 densityIn, f32 mixOut, f32 densityOut);

void func_rain_00000(Rain *rain) {
    rain->active = 0;
    rain->count = 0;
    rain->density = 0.0f;
    rain->densityTarget = 0.0f;
    rain->mix = 0.0f;
    rain->mixTarget = 0.0f;
    uvFtAcquire('UVTX', 0x40);
    uvFtAcquire('UVTX', 0x45);
}

void func_rain_00054(RainInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_rain_0010C;
    iface->create = func_rain_00140;
    iface->setActive = func_rain_00388;
    iface->update = func_rain_00678;
    iface->draw = func_rain_01068;
    iface->set = func_rain_01304;
    iface->addSphere = func_rain_01404;
    iface->addThreshold = func_rain_01478;
    iface->addVolume = func_rain_0157C;
    iface->noRain = &D_rain_B00004;
    D_80025C78->unkCC(&D_rain_B00008);
}

void func_rain_0010C(void) {
    D_80025C78->unk70(&D_rain_B00008);
}

Rain *func_rain_00140(s32 chan, f32 mix, f32 density) {
    s32 cb;
    Vec3F dir;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    Rain *rain;
    s32 i;

    rain = _uvMemAllocAlign8(sizeof(Rain));
    func_rain_00000(rain);
    rain->chan = chan;
    D_80025BDC->unk04(chan, 6, &cb, 0);
    D_80025BE0->unk10(cb, func_rain_01068, 0, 200);
    D_rain_B00018[chan] = rain;
    D_80025BDC->unk04(chan, 7, &rain->pos, 8, &dir, 5, &x0, &x1, &y0, &y1, 0);
    rain->param = 0.0f;
    rain->heading = D_80025C80->unk68(dir.y, dir.x);
    rain->x0 = x0;
    rain->x1 = x1;
    rain->y0 = y0;
    rain->y1 = y1;
    rain->w = rain->x1 - rain->x0;
    rain->h = rain->y1 - rain->y0;
    rain->cx = rain->w * 0.5f + rain->x0;
    rain->cy = rain->h * 0.5f + rain->y0;
    if (density < 0.0f) {
        density = 0.0f;
    } else if (density > 1.0f) {
        density = 1.0f;
    }
    rain->count = density * 100.0f;
    for (i = 0; i < rain->count; i++) {
        func_rain_00B2C(rain, &rain->drops[i]);
    }
    rain->mix = mix;
    rain->density = density;
    return rain;
}

void func_rain_00388(Rain *rain, s32 on) {
    rain->active = on;
}

void func_rain_00390(f32 *best, f32 ratio, f32 *out, f32 value) {
    if (*best < ratio && value >= 0.0f) {
        *out = value;
        *best = ratio;
    }
}

void func_rain_003D4(Rain *rain, f32 *mix, f32 *density, f32 prev, f32 cur, Vec3F *pos, Vec3F *prevPos) {
    RainZone *zone;
    f32 bestMix;
    f32 bestDensity;
    f32 ratio;
    f32 neg;
    f32 dist;
    f32 d;
    f32 d0;
    s32 signPrev;
    s32 signCur;
    s32 vol;
    s32 inside;

    zone = D_rain_B00010;
    bestMix = 0.0f;
    bestDensity = 0.0f;
    while (zone != NULL) {
        if (zone->type == 2) {
            dist = (u32)zone->id * 0.01f;
            d = cur - dist;
            signPrev = (dist <= prev) ? 1 : -1;
            signCur = (d >= 0) ? 1 : -1;
            if (signCur != signPrev) {
                d0 = prev - dist;
                ratio = ((d >= 0) ? 1 : -1) * (-d0 / (d - d0));
            } else {
                ratio = 0.0f;
            }
        } else if (zone->type == 0) {
            vol = zone->id;
            inside = D_80025CD4->unk0C(vol, 1, rain->chan);
            if (D_80025CD4->unk0C(vol, 0, rain->chan) != 0) {
                ratio = 1.0f;
            } else if (inside != 0) {
                ratio = -1.0f;
            } else {
                ratio = 0.0f;
            }
        } else {
            ratio = D_80025C80->unk100(zone->id, prevPos, pos);
        }
        if (ratio > 0.0f) {
            func_rain_00390(&bestMix, ratio, mix, zone->mixIn);
            func_rain_00390(&bestDensity, ratio, density, zone->densityIn);
        } else if (ratio < 0.0f) {
            neg = -ratio;
            func_rain_00390(&bestMix, neg, mix, zone->mixOut);
            func_rain_00390(&bestDensity, neg, density, zone->densityOut);
        }
        zone = zone->next;
    }
}

void func_rain_00678(Rain *rain, f32 param) {
    f32 heading;
    f32 turn;
    f32 speed;
    Vec3F pos;
    Vec3F dir;
    Vec3F delta;
    Mtx4F m;
    f32 dot;

    if (D_rain_B00004 == 0 && rain->active) {
        D_80025BDC->unk04(rain->chan, 3, &m, 0);
        D_80025C04->copy(&pos, (Vec3F *)m.m[3]);
        D_80025C04->copy(&dir, (Vec3F *)m.m[1]);
        D_80025C04->sub(&delta, &pos, &rain->pos);
        dot = D_80025C04->dot(&dir, &delta);
        speed = D_80025C04->length(&delta) * 60.0f;
        if (dot < 0.0f) {
            speed = 0.0f;
        }
        heading = D_80025C80->unk68(dir.y, dir.x);
        turn = heading - rain->heading;
        if (turn > 3.1415927f) {
            turn = 6.2831855f - turn;
        } else if (turn < -3.1415927f) {
            turn = 6.2831855f + turn;
        }
        func_rain_003D4(rain, &rain->mixTarget, &rain->densityTarget, rain->param, param, &rain->pos, &pos);
        rain->mix = D_80025C80->unk0C(rain->mixTarget, rain->mix, 1.0f);
        rain->density = D_80025C80->unk0C(rain->densityTarget, rain->density, 1.0f);
        func_rain_01304(rain, rain->mix, rain->density);
        func_rain_008FC(rain, speed, 30.0f * turn, D_80025C2C->sinF(heading));
        D_80025C04->copy(&rain->pos, &pos);
        rain->param = param;
        rain->heading = heading;
    }
}

void func_rain_008FC(Rain *rain, f32 speed, f32 turn, f32 lean) {
    f32 dx;
    f32 dy;
    f32 fwd;
    f32 dl;
    f32 fall;
    s32 i;
    RainDrop *drop;

    dx = (f32)D_80025C08->unk84() * turn * D_80025CF0.unk80;
    dy = (f32)D_80025C08->unk84() * 7.5f * D_80025CF0.unk80;
    fwd = speed * D_80025CF0.unk80;
    dl = (f32)D_80025C08->unk84() * lean * D_80025CF0.unk80;
    if (rain->active) {
        if (speed > 0.0f) {
            fall = fwd * 0.05f;
        } else {
            fall = fwd;
        }
        fwd = fwd * 30.0f;
        for (i = 0; i < rain->count; i++) {
            drop = &rain->drops[i];
            if (func_rain_00F98(rain, drop)) {
                func_rain_00B2C(rain, drop);
            } else if (drop->kind == 0) {
                func_rain_00D48(rain, drop, dx, dl, dy, fwd, fall);
            } else {
                func_rain_00D48(rain, drop, dx, (drop->vx * D_80025CF0.unk80 + dl) * 1.5f,
                                (drop->vy * D_80025CF0.unk80 + dy) * 0.3f, fwd,
                                drop->vz * D_80025CF0.unk80 + fall);
            }
        }
    }
}

void func_rain_00B2C(Rain *rain, RainDrop *drop) {
    s32 w;

    if (rain->mix < D_80025C2C->randF()) {
        drop->kind = 0;
    } else {
        drop->kind = 1;
    }
    drop->flip = 0;
    drop->x0 = D_80025C2C->randF() * rain->w + rain->x0;
    drop->y0 = D_80025C2C->randF() * (0.5f * rain->h) + rain->cy;
    drop->x1 = drop->x0 + 2.0f;
    drop->y1 = drop->y0 + 2.0f;
    drop->depth = D_80025C2C->randF() * 9.0f + 1.0f;
    if (drop->kind == 1) {
        w = D_80025C08->unk84();
        drop->vx = (D_80025C2C->randF() - 0.5f) * ((f32)w * 2.5f);
        w = D_80025C08->unk84();
        drop->vy = (D_80025C2C->randF() - 0.5f) * (7.5f * (f32)w * 1.3f);
        drop->vz = (D_80025C2C->randF() - 0.5f) * 7.5f;
    } else {
        drop->vz = 0.0f;
        drop->vy = 0.0f;
        drop->vx = 0.0f;
    }
}

void func_rain_00D48(Rain *rain, RainDrop *drop, f32 dx, f32 lean, f32 dy, f32 spread, f32 fall) {
    s16 i;
    f32 nx;
    f32 ny;
    f32 mx;
    f32 my;
    f32 a;
    f32 slope;

    i = 0;
    nx = (drop->x0 - rain->cx) / rain->w;
    ny = (drop->y0 - rain->cy) / rain->h;
    drop->depth -= fall;
    if (drop->depth > 1.0f) {
        drop->scale = 1.0f / drop->depth;
    } else {
        drop->scale = 1.0f;
    }
    mx = drop->scale * lean + dx + drop->scale * nx * spread;
    my = drop->scale * dy - drop->scale * ny * spread;
    // The two zero tests, the two 16.0f factors and the multiplier against the addend of the
    // texture coordinates are separate constants in the ROM, so each pair is spelled differently.
    if (mx > 0) {
        a = mx;
    } else {
        a = -mx;
    }
    if (a < 0.00001f) {
        drop->u = 0.8828125f;
        drop->v = 0.765625f;
    } else {
        slope = my / mx;
        a = slope;
        if (slope < 0.0f) {
            a = -slope;
            drop->flip = 1;
        } else {
            drop->flip = 0;
        }
        for (i = 0; i < 32; i++) {
            if (a < D_rain_D00000[i]) {
                drop->u = (f32)(i % 8) * 16.0f / 128.0f + 0.0078125f;
                drop->v = (f32)(i / 8) * 16.0f / 64.0f + 0.015625f;
                break;
            }
        }
    }
    drop->x0 += mx;
    drop->y0 -= my;
    if (drop->kind == 0) {
        drop->x1 = drop->x0 + 32.0f * drop->scale;
        drop->y1 = drop->y0 + 32.0f * drop->scale;
    } else {
        drop->x1 = drop->x0 + 16.f * drop->scale;
        drop->y1 = drop->y0 + 16.f * drop->scale;
    }
}

s32 func_rain_00F98(Rain *rain, RainDrop *drop) {
    if (drop->y1 < rain->y0) {
        return 1;
    }
    if (rain->y1 < drop->y0) {
        return 1;
    }
    if (drop->x1 < rain->x0) {
        return 1;
    }
    if (rain->x1 < drop->x0) {
        return 1;
    }
    if (drop->depth < 1.0f) {
        return 1;
    }
    if (drop->depth > 10.0f) {
        return 1;
    }
    return 0;
}

void func_rain_01068(s32 chan) {
    Rain *rain;
    s32 i;

    if (D_80025CF0.unk86 == 0 && D_rain_B00004 == 0) {
        rain = D_rain_B00018[chan];
        if (rain->active) {
            D_80025C44->unk0C(0x04C00000);
            D_80025C44->unk10(0x1B360000);
            D_80025C08->unk3C(0.85f, 0.85f, 0.85f, 0.25f);
            D_80025C44->unk14(0x40);
            for (i = 0; i < rain->count; i++) {
                if (rain->drops[i].kind == 0) {
                    func_rain_01200(rain, &rain->drops[i]);
                }
            }
            D_80025C08->unk3C(0.73f, 0.78f, 0.85f, 0.7f);
            D_80025C44->unk14(0x45);
            for (i = 0; i < rain->count; i++) {
                if (rain->drops[i].kind == 1) {
                    func_rain_01200(rain, &rain->drops[i]);
                }
            }
        }
    }
}

void func_rain_01200(Rain *rain, RainDrop *drop) {
    f32 u0;
    f32 u1;
    f32 v0;
    f32 v1;

    if (drop->kind == 0) {
        if (drop->flip) {
            u1 = drop->u;
            u0 = u1 + 0.125;
        } else {
            u0 = drop->u;
            u1 = u0 + 0.125;
        }
        v0 = drop->v;
        v1 = drop->v + 0.25;
    } else {
        u0 = 0.0f;
        u1 = 0.5f;
        v0 = 0.0f;
        v1 = 0.5f;
    }
    D_80025C44->unk5C(drop->x0, drop->x1, drop->y0, drop->y1, u0, u1, v0, v1);
}

void func_rain_01304(Rain *rain, f32 mix, f32 density) {
    s32 n;
    s32 i;

    if (density < 0.0f) {
        density = 0.0f;
    } else if (density > 1.0f) {
        density = 1.0f;
    }
    n = density * 100.0f;
    if (rain->count < n) {
        for (i = rain->count; i < n; i++) {
            func_rain_00B2C(rain, &rain->drops[i]);
        }
    }
    rain->count = n;
    rain->mix = mix;
    rain->density = density;
}

void func_rain_01404(s32 sphere, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn) {
    RainZone *zone;

    zone = _uvMemAllocAlign8(sizeof(RainZone));
    zone->type = 1;
    zone->id = sphere;
    zone->mixIn = mixIn;
    zone->mixOut = mixOut;
    zone->densityIn = densityIn;
    zone->densityOut = densityOut;
    zone->next = D_rain_B00010;
    D_rain_B00010 = zone;
}

void func_rain_01478(f32 dist, f32 mixOut, f32 densityOut, f32 mixIn, f32 densityIn) {
    RainZone *zone;

    zone = _uvMemAllocAlign8(sizeof(RainZone));
    zone->type = 2;
    zone->id = (u32)(dist * 100.0f);
    zone->mixIn = mixIn;
    zone->mixOut = mixOut;
    zone->densityIn = densityIn;
    zone->densityOut = densityOut;
    zone->next = D_rain_B00010;
    D_rain_B00010 = zone;
}

void func_rain_0157C(s32 vol, f32 mixIn, f32 densityIn, f32 mixOut, f32 densityOut) {
    RainZone *zone;

    zone = _uvMemAllocAlign8(sizeof(RainZone));
    zone->type = 0;
    zone->id = vol;
    zone->mixIn = mixIn;
    zone->mixOut = mixOut;
    zone->densityIn = densityIn;
    zone->densityOut = densityOut;
    zone->next = D_rain_B00010;
    D_rain_B00010 = zone;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(RainInterface *);
} D_rain_D00080 = { 0x28, 0, func_rain_00054 };

// glare.o: lens flare from the sun: projects the sun to the screen, samples the depth buffer
// around it for occlusion and draws a row of flare sprites through the screen centre (glar)
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s16 x, y;
} Vec2S;

typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 size;
    /* 0x0C */ f32 dist; // along the line through the screen centre
    /* 0x10 */ s16 tex; // -1: untextured
    /* 0x12 */ s16 wide; // texture coordinates doubled
    /* 0x14 */ f32 r;
    /* 0x18 */ f32 g;
    /* 0x1C */ f32 b;
    /* 0x20 */ f32 a;
    /* 0x24 */ f32 range;
} Flare; // size = 0x28

typedef struct {
    /* 0x00 */ Vec3F pos; // of the sun
    /* 0x0C */ f32 radius; // on screen
    /* 0x10 */ f32 scale;
    /* 0x14 */ f32 visible; // unoccluded fraction
    /* 0x18 */ f32 sx; // screen position
    /* 0x1C */ f32 sy;
    /* 0x20 */ s16 onScreen;
    /* 0x24 */ Flare flares[6];
} Glare;

typedef struct {
    void (*unload)(void);
    void (*init)(s32 channel);
    void (*set)(u16 tag, ...);
    void (*update)(s32 channel);
} GlareInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // players
    /* 0x28 */ u8 pad28[0xA4 - 0x28];
    /* 0xA4 */ s32 unkA4; // game mode
    /* 0xA8 */ s32 unkA8; // glare enabled
} GameState;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, ...);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
    void (*mul)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
    void *unk24;
    void (*rotate)(Mtx4F *mtx, f32 angle, s32 axis);
    void *unk2C[(0x48 - 0x2C) / 4];
    void (*transform)(Mtx4F *mtx, Vec3F *dst, Vec3F *src);
} FmtxInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x10 / 4];
    s32 (*unk10)(s32);
    void *unk14[(0x68 - 0x14) / 4];
    u16 *(*unk68)(void);
    void *unk6C[(0x74 - 0x6C) / 4];
    void (*unk74)(void);
    void *unk78[(0x84 - 0x78) / 4];
    s32 (*unk84)(void);
    u32 (*unk88)(void);
} GmgrInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
} GeomInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*unk5C)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*unk04)(f32);
} MathInterface;

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern GameState D_80025CF0;

Glare D_glar_D00000 = {
    { -4721.0f, -1116.0f, 505.5f },
    350.0f,
    1.0f,
    1.0f,
    -1.0f,
    -1.0f,
    1,
    {
        { 0.0f, 0.0f, 9.0f, 1.2f, 0x24, 1, 1.0f, 0.8f, 1.0f, 0.2f, 150.0f },
        { 0.0f, 0.0f, 12.0f, 0.8f, 0x24, 1, 1.0f, 1.0f, 0.8f, 0.3f, 150.0f },
        { 0.0f, 0.0f, 15.0f, 0.4f, 0x23, 1, 1.0f, 1.0f, 1.0f, 0.4f, 150.0f },
        { 0.0f, 0.0f, 60.0f, 0.4f, 0x23, 1, 1.0f, 1.0f, 1.0f, 0.3f, 40.0f },
        { 0.0f, 0.0f, 30.0f, 0.0f, 0x25, 1, 1.0f, 1.0f, 1.0f, 1.0f, 9999.0f },
        { 0.0f, 0.0f, 320.0f, 0.02f, 0x26, 1, 1.0f, 1.0f, 1.0f, 1.0f, 30.0f },
    },
};

static s32 D_glar_B00000;
static s32 D_glar_B00004;
static s32 D_glar_B00008;

void func_glar_000C8(void);
void func_glar_000D0(s32 channel);
void func_glar_00170(u16 tag, ...);
void func_glar_00518(s32 channel);
void func_glar_006B0(s32 arg0);
void func_glar_009EC(Flare *f, f32 x, f32 y, f32 size);
void func_glar_00BA4(void);

void func_glar_00000(GlareInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_glar_000C8;
    iface->init = func_glar_000D0;
    iface->set = func_glar_00170;
    iface->update = func_glar_00518;
#line 162
    uvFtAcquire('UVTX', 0x23);
#line 169
    uvFtAcquire('UVTX', 0x24);
    uvFtAcquire('UVTX', 0x25);
    uvFtAcquire('UVTX', 0x26);
    D_glar_D00000.onScreen = TRUE;
    D_glar_D00000.sx = -100.0f;
    D_glar_D00000.sy = -100.0f;
    D_glar_B00004 = 0x4800000;
    D_glar_B00008 = 0x1B760000;
}

void func_glar_000C8(void) {
}

void func_glar_000D0(s32 channel) {
    s32 ch;

    D_80025BE0->unk10(D_80025C08->unk10(2), (void (*)(s32))func_glar_00BA4, 0, 200);
    D_80025BDC->unk04(channel, 6, &ch, 0);
    D_80025BE0->unk10(ch, func_glar_006B0, 0, 200);
}

void func_glar_00170(u16 tag, ...) {
    va_list ap;
    Flare *f;
    s16 idx;

    f = NULL;
    va_start(ap, tag);
    while (TRUE) {
        switch (tag) {
            case 0:
                return;
            case 1:
                D_glar_D00000.scale = va_arg(ap, f64);
                break;
            case 2:
                D_glar_D00000.radius = va_arg(ap, f64);
                break;
            case 4:
                idx = va_arg(ap, s32);
                f = &D_glar_D00000.flares[idx];
                break;
            case 3:
                D_glar_D00000.pos.x = va_arg(ap, f64);
                D_glar_D00000.pos.y = va_arg(ap, f64);
                D_glar_D00000.pos.z = va_arg(ap, f64);
                break;
            case 5:
                f->size = va_arg(ap, f64);
                break;
            case 6:
                f->r = va_arg(ap, f64);
                f->g = va_arg(ap, f64);
                f->b = va_arg(ap, f64);
                f->a = va_arg(ap, f64);
                break;
            case 7:
                f->dist = va_arg(ap, f32);
                break;
            case 8:
                f->tex = va_arg(ap, s32);
                break;
        }
        tag = va_arg(ap, s32);
    }
}

void func_glar_00518(s32 channel) {
    Vec3F v;
    Mtx4F proj;
    Mtx4F view;
    Mtx4F m;

    if (D_80025CF0.unkA8) {
        D_80025BDC->unk04(channel, 1, &view, 2, &proj, 0);
        D_80025BFC->setIdentity(&m);
        D_80025BFC->rotate(&view, -1.570797f, 'x');
        D_80025BFC->mul(&m, &view, &proj);
        v.x = D_glar_D00000.pos.x;
        v.y = D_glar_D00000.pos.y;
        v.z = D_glar_D00000.pos.z;
        D_80025BFC->transform(&m, &v, &v);
        if (v.z < 0.1f) {
            D_glar_D00000.onScreen = FALSE;
            return;
        }
        D_glar_D00000.onScreen = TRUE;
        D_glar_D00000.sx = v.x / v.z;
        D_glar_D00000.sy = v.y / v.z;
        D_glar_D00000.sx = (D_glar_D00000.sx + 1.0f) * 276.0f * 0.5f + 22.0f + 0.5f;
        D_glar_D00000.sy = (D_glar_D00000.sy + 1.0f) * 208.0f * 0.5f + 16.0f + 0.5f;
    }
}

// The two loop-invariant offsets are named locals (cx, cy) declared last; the frame then has no
// optimiser temporaries. Their assignments and the loop header share one physical line, which
// gives the ROM's preheader schedule (the cx store last); `(cx + 0.0f)` puts the invariant first
// in the products; the range test is a `continue` (one d2 reload per use); the clamp is on one
// line (the 0.2f address load is scheduled before f's address).
void func_glar_006B0(s32 arg0) {
    f32 sx; f32 sy; f32 dx; f32 dy; f32 r2; f32 d2; Flare *f; f32 intensity;
    f32 ox; f32 oy; f32 fr2; f32 a; f32 size; s32 i; f32 cx; f32 cy;

    if (D_80025CF0.unk24 == 1 && D_80025CF0.unkA4 == 5 && D_80025CF0.unkA8 && D_glar_D00000.onScreen &&
        D_glar_D00000.visible != 0.0) {
        sx = D_glar_D00000.sx;
        sy = D_glar_D00000.sy;
        dx = sx - 138;
        dy = sy - 104;
        d2 = (dx * dx + dy * dy) * D_glar_D00000.visible;
        r2 = D_glar_D00000.radius * D_glar_D00000.radius;
        if (r2 < d2) {
            D_glar_D00000.onScreen = FALSE;
            return;
        }
        intensity = D_80025C2C->unk04(1.0f - d2 / r2);
        if (intensity > 0.4) {
            intensity = 0.4f;
        }
        intensity *= D_80025C2C->unk04(D_glar_D00000.visible);
        D_80025C44->unk50();
        D_80025C44->unk0C(D_glar_B00004);
        D_80025C44->unk10(D_glar_B00008);
        cx = 138.0f - sx; cy = 104.0f - sy; for (i = 0; i < 6; i++) {
            f = &D_glar_D00000.flares[i];
            ox = (cx + 0.0f) * f->dist * D_glar_D00000.scale * D_glar_D00000.visible;
            oy = (cy + 0.0f) * f->dist * D_glar_D00000.scale * D_glar_D00000.visible;
            fr2 = f->range * f->range;
            if (fr2 < d2) {
                continue;
            }
            a = 1.0f - d2 / fr2;
            if (a < 0.2) a = 0.2f;
            f->a = intensity * a;
            size = f->size * (2.0f - a * D_glar_D00000.visible) * D_glar_D00000.scale;
            func_glar_009EC(f, sx + ox, sy + oy, size);
            func_glar_009EC(f, sx - ox, sy - oy, size * 0.5f);
        }
        D_80025C44->unk54();
    }
}

// The corners are inline expressions (named corner locals would take four frame homes) and the
// four range tests are one `||` condition (separate `if`s reload y for y - size).
void func_glar_009EC(Flare *f, f32 x, f32 y, f32 size) {
    f32 scale;

    if (f->wide) {
        scale = 2.0f;
    } else {
        scale = 1.0f;
    }
    if (x + size < 22.0f || x - size > 297.0f || y + size < 16.0f || y - size > 223.0f) {
        return;
    }
    if (f->tex != -1) {
        D_80025C44->unk14(f->tex);
    } else {
        D_80025C44->unk0C(0xFFF);
    }
    D_80025C34->unk0C(f->r, f->g, f->b, f->a);
    D_80025C44->unk5C((s32)(x - size), (s32)(x + size), (s32)(y - size), (s32)(y + size), 0.0f, scale, 0.0f, scale);
}

void func_glar_00BA4(void) {
    s16 count = 0;
    s16 i;
    s16 x;
    s16 y;
    s16 cx;
    s16 cy;
    u16 *zbuf;
    Vec2S *p;
    Vec2S pts[25] = {
        { -4, 4 },  { -2, 5 },  { 0, 6 },   { 2, 5 },   { 4, 4 },   { -5, 2 },  { -2, 2 },
        { 0, 2 },   { 2, 2 },   { 5, 2 },   { -6, 0 },  { -2, 0 },  { 0, 0 },   { 2, 0 },
        { 6, 0 },   { -5, -2 }, { -2, -2 }, { 0, -2 },  { 2, -2 },  { 5, -2 },  { -4, -4 },
        { -2, -5 }, { 0, 6 },   { 2, -5 },  { 4, -4 }, // (0, 6) twice: as in the ROM
    };

    if (D_80025CF0.unkA8 && D_glar_D00000.onScreen) {
        D_80025C08->unk74();
        zbuf = D_80025C08->unk68();
        cx = D_glar_D00000.sx;
        cy = D_glar_D00000.sy;
        for (i = 0; i < 25; i++) {
            p = &pts[i];
            x = p->x + cx;
            y = D_80025C08->unk84() + pts[i].y - cy;
            if (x < 23 || x >= 297 || y < 17 || y >= 223) {
                continue;
            }
            if (zbuf[(s32)(D_80025C08->unk88() * y + x)] >= 0xFFDD) {
                count++;
            }
        }
        D_glar_D00000.visible = count / 25.0f;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GlareInterface *);
} D_glar_D0017C = { 0x10, 0, func_glar_00000 };

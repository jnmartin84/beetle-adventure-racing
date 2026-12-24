// spray.o: water spray behind the cars, up to 8 ribbons of 6 segments each (spry)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    s32 x, y, z;
} Vec3I;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ Vec3F dir; // half width of the ribbon
    /* 0x18 */ s16 t; // texture coordinate along the ribbon
    /* 0x1C */ f32 len;
} SpraySeg; // size = 0x20

typedef struct {
    /* 0x00 */ SpraySeg segs[6]; // ring
    /* 0xC0 */ u32 count; // segments added
    /* 0xC4 */ u32 first; // oldest segment still drawn
    /* 0xC8 */ f32 total; // length of the drawn segments
    /* 0xCC */ f32 fadeStart;
    /* 0xD0 */ u8 flip;
    /* 0xD1 */ u8 active;
    /* 0xD2 */ u8 type; // 1 and 2: a second ribbon on one side
} Spray; // size = 0xD4

typedef struct {
    void (*unload)(void);
    void (*init)(s32 channel);
    Spray *(*alloc)(s32 type);
    void (*release)(Spray *s, u8 fade);
    s32 (*add)(Spray *s, Vec3F *pos, Vec3F *dir);
} SprayInterface;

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
    void (*unk08)(Mtx4F *dst, Mtx4F *src); // dst: the fixed-point Mtx, word aligned here
    void *unk0C[(0x68 - 0x0C) / 4];
    void (*unk68)(Mtx4F *mtx, s32);
    void *unk6C;
    void (*unk70)(void);
} FmtxInterface;

// interface table of uvtex_rom.o (D_80025C20)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(s32 texture, s32, s32 *width, s32 *height, s32);
} TexInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08[(0x14 - 0x08) / 4];
    void (*unk14)(void);
    void (*unk18)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x3C - 0x18) / 4];
    void (*unk3C)(void);
    void *unk40;
    void (*unk44)(f32, f32);
    void (*unk48)(f32 *, f32 *);
    void *unk4C;
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(SoundHandle *handle, s32, s32, f32 volume, f32);
    void *unk0C[(0x48 - 0x0C) / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x70 - 0x4C) / 4];
    void (*unk70)(SoundHandle *handle);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *handle);
} SndInterface;

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern TexInterface *D_80025C20;
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern DgeoInterface *D_80025C38; // uvdgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern f32 D_80025D6C;            // time in seconds

// ribbon placement: scale by 1/15 back to world units
Mtx4F D_spry_D00000 = { {
    { 0.06666667f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.06666667f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.06666667f, 0.0f },
    { 0.0f, 0.0f, 0.0f, 1.0f },
} };

s32 D_spry_D00040 = TRUE; // start the spray sound with the next ribbon

static s32 D_spry_B00000[2];
static Spray D_spry_B00008[8];
static SoundHandle D_spry_B006A8;

void func_spry_000A8(void);
void func_spry_000E0(s32 channel);
Spray *func_spry_00138(s32 type);
void func_spry_00240(Spray *s, u8 fade);
s32 func_spry_002A8(Spray *s, Vec3F *pos, Vec3F *dir);
void func_spry_0055C(s32 channel);
void func_spry_0064C(Spray *s);

void func_spry_00000(SprayInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_spry_000A8;
    iface->init = func_spry_000E0;
    iface->alloc = func_spry_00138;
    iface->release = func_spry_00240;
    iface->add = func_spry_002A8;
#line 156
    uvFtAcquire('UVTX', 0x7C);
#line 163
    uvFtAcquire('UVTX', 0x7B);
    for (i = 0; i < 8; i++) {
        D_spry_B00008[i].active = FALSE;
    }
}

void func_spry_000A8(void) {
    uvFtRelease('UVTX', 0x7C);
    uvFtRelease('UVTX', 0x7B);
}

void func_spry_000E0(s32 channel) {
    s32 cb;

    D_80025BDC->unk04(channel, 6, &cb, 0);
    D_80025BE0->unk10(cb, func_spry_0055C, 0, 0xC8);
}

Spray *func_spry_00138(s32 type) {
    Spray *s;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (!D_spry_B00008[i].active) {
            break;
        }
    }
    if (i == 8) {
        return NULL;
    }
    s = &D_spry_B00008[i];
    s->active = TRUE;
    s->flip = 0;
    s->count = 0;
    s->first = 0;
    s->type = type;
    s->total = 0.0f;
    s->fadeStart = 0.0f;
    if (D_spry_D00040) {
        D_80025C78->unkCC(&D_spry_B006A8);
        D_80025C78->unk08(&D_spry_B006A8, 0x44, 0x7FFF, D_80025C78->unk48() * 0.8f, 0.5f);
        D_spry_D00040 = FALSE;
    }
    return s;
}

void func_spry_00240(Spray *s, u8 fade) {
    if (fade && s->count >= 2) {
        s->fadeStart = D_80025D6C;
    } else {
        s->active = FALSE;
    }
    D_80025C78->unk70(&D_spry_B006A8);
    D_spry_D00040 = TRUE;
}

s32 func_spry_002A8(Spray *s, Vec3F *pos, Vec3F *dir) {
    s32 w;
    s32 h;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 step;
    SpraySeg *seg;
    SpraySeg *prev;
    f32 unused0; // two unused locals: the ROM frame is 0x58
    f32 unused1;

    if (s == NULL) {
        return 0;
    }
    seg = &s->segs[s->count % 6];
    seg->pos.x = pos->x;
    seg->pos.y = pos->y;
    seg->pos.z = pos->z;
    seg->dir.x = dir->x;
    seg->dir.y = dir->y;
    seg->dir.z = dir->z;
    if (s->count == 0) {
        seg->t = 0;
        seg->len = 0.0f;
        s->count++;
        return 1;
    }
    prev = &s->segs[(s->count - 1) % 6];
    dx = pos->x - prev->pos.x;
    dy = pos->y - prev->pos.y;
    dz = pos->z - prev->pos.z;
    seg->len = D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz);
    if (seg->len < 0.1f) {
        return 0;
    }
    D_80025C20->unk1C(0x7C, 1, &w, &h, 0);
    step = seg->len / 2.5f * h;
    if (!s->flip) {
        if (prev->t + step > 1023.0f) {
            s->flip = 1;
            step = -step;
        }
    } else {
        if (prev->t - step < -1023.0f) {
            s->flip = 0;
        } else {
            step = -step;
        }
    }
    seg->t = prev->t + step;
    s->count++;
    s->total += seg->len;
    if (s->count >= 7) {
        s->first++;
        s->total -= s->segs[s->first % 6].len;
        s->segs[s->first % 6].len = 0.0f;
    }
    return 1;
}

void func_spry_0055C(s32 channel) {
    Spray *s;
    s32 i;
    f32 fogNear;
    f32 fogFar;

    D_80025C44->unk48(&fogNear, &fogFar);
    D_80025C44->unk50();
    D_80025C44->unk3C();
    D_80025C44->unk44(0.0f, 0.0f);
    for (i = 0; i < 8; i++) {
        s = &D_spry_B00008[i];
        if (s->active && s->count >= 2) {
            func_spry_0064C(s);
        }
    }
    D_80025C44->unk54();
    D_80025C44->unk44(fogNear, fogFar);
}

// Draws one ribbon: vertices are in units of 1/15 relative to the newest segment (the placement
// matrix scales back). Every named local takes a frame word, so the declaration list is the
// ROM's frame map. The doubling factors are integer literals (`dx * 2`): a
// float literal `2.0f` becomes an add, the integer one keeps the multiply by f30. The quotient
// is the named local `q` (the ROM keeps it in f0 and multiplies it as a register operand).
void func_spry_0064C(Spray *s) {
    SpraySeg *seg;
    s32 i;
    s32 o[3];
    s32 w;
    s32 h;
    s32 k;
    s32 t;
    s32 u;
    f32 scale;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3I a[6];
    Vec3I b[6];
    Vec3I c[6];
    u8 alpha[6];
    u8 aa;
    f32 rate;
    f32 fade;
    f32 len;
    f32 q;
    Mtx4F mtx;

    rate = 1.0f;
    seg = &s->segs[s->count % 6];
    fade = rate;
    o[0] = seg->pos.x * 15.0f;
    o[1] = seg->pos.y * 15.0f;
    o[2] = seg->pos.z * 15.0f;
    D_spry_D00000.m[3][0] = seg->pos.x;
    D_spry_D00000.m[3][1] = seg->pos.y;
    len = 0.0f;
    D_spry_D00000.m[3][2] = seg->pos.z;
    D_80025BFC->unk08(&mtx, &D_spry_D00000);
    D_80025BFC->unk68(&mtx, 3);
    if (s->fadeStart != 0) {
        fade = 1.0f - (D_80025D6C - s->fadeStart) * rate;
    }
    if (fade <= 0.0f) {
        s->active = FALSE;
        return;
    }
    D_80025C44->unk14(0x7C);
    D_80025C44->unk0C(0x04A00000);
    D_80025C44->unk10(0x180000);
    D_80025C20->unk1C(0x7C, 1, &w, &h, 0);
    D_80025C38->unk14();
    for (i = s->first; i < s->count; i++) {
        k = i % 6;
        seg = &s->segs[k];
        len += seg->len;
        if (s->total == 0.0f) {
            alpha[k] = 0xFF;
        } else {
            alpha[k] = len / s->total * 64.0f * fade;
        }
        t = seg->t << 5;
        q = (s->total - len) / 12.0f;
        scale = 1.8f * q + 0.2f + (1.0 - fade);
        dx = seg->dir.x * scale;
        dy = seg->dir.y * scale;
        dz = seg->dir.z * scale;
        if (s->type == 1) {
            u = 0;
        } else {
            u = w << 5;
        }
        a[k].x = (seg->pos.x + dx) * 15.0f - o[0];
        a[k].y = (seg->pos.y + dy) * 15.0f - o[1];
        a[k].z = (seg->pos.z + dz) * 15.0f - o[2];
        D_80025C38->unk04(a[k].x, a[k].y, a[k].z, u, t, 0xFF, 0xFF, 0xFF, alpha[k]);
        if (s->type == 1) {
            u = w << 5;
        } else {
            u = 0;
        }
        b[k].x = (seg->pos.x - dx) * 15.0f - o[0];
        b[k].y = (seg->pos.y - dy) * 15.0f - o[1];
        b[k].z = (seg->pos.z - dz) * 15.0f - o[2];
        D_80025C38->unk04(b[k].x, b[k].y, b[k].z, u, t, 0xFF, 0xFF, 0xFF, alpha[k]);
        if (s->type == 1) {
            c[k].x = (seg->pos.x - dx * 2) * 15.0f - o[0];
            c[k].y = (seg->pos.y - dy * 2) * 15.0f - o[1];
            c[k].z = (seg->pos.z - dz * 2 + scale) * 15.0f - o[2];
        }
        if (s->type == 2) {
            c[k].x = (seg->pos.x + dx * 2) * 15.0f - o[0];
            c[k].y = (seg->pos.y + dy * 2) * 15.0f - o[1];
            c[k].z = (seg->pos.z + dz * 2 + scale) * 15.0f - o[2];
        }
    }
    D_80025C38->unk18();
    if (s->type != 0) {
        D_80025C44->unk14(0x7B);
        D_80025C44->unk0C(0x04A00000);
        D_80025C44->unk10(0x180000);
        D_80025C38->unk14();
        for (i = s->first; i < s->count; i++) {
            k = i % 6;
            t = s->segs[k].t << 5;
            aa = alpha[k] * fade * 2;
            if (s->type == 1) {
                D_80025C38->unk04(b[k].x, b[k].y, b[k].z, 0, t, 0xFF, 0xFF, 0xFF, aa);
                D_80025C38->unk04(c[k].x, c[k].y, c[k].z, w << 5, t, 0xFF, 0xFF, 0xFF, 0);
            } else {
                D_80025C38->unk04(c[k].x, c[k].y, c[k].z, w << 5, t, 0xFF, 0xFF, 0xFF, 0);
                D_80025C38->unk04(a[k].x, a[k].y, a[k].z, 0, t, 0xFF, 0xFF, 0xFF, aa);
            }
        }
        D_80025C38->unk18();
    }
    D_80025BFC->unk70();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SprayInterface *);
} D_spry_D00044 = { 0x14, 0, func_spry_00000 };

// env.o: environment zones: fog and light settings blended from the zones a car passes through,
// per-volume values, and ground-plane switch zones (envm)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct VolFloat {
    void *vol;
    f32 value;
    struct VolFloat *next;
} VolFloat; // size = 0xC

typedef struct VolByte {
    void *vol;
    u8 value;
    struct VolByte *next;
} VolByte; // size = 0xC

typedef struct {
    /* 0x00 */ Vec3F center;
    /* 0x0C */ Vec3F normal;
    /* 0x18 */ f32 radius;
    /* 0x1C */ s32 oneSided;
} Sphere;

typedef struct SphereSwitch {
    Sphere *sphere;
    s32 inside;
    s32 outside;
    u8 id;
    struct SphereSwitch *next;
} SphereSwitch; // size = 0x14

typedef struct {
    /* 0x00 */ f32 x, y, z;
    /* 0x0C */ u8 id;
    /* 0x10 */ f32 range;
    /* 0x14 */ f32 unk14, unk18;
    /* 0x1C */ f32 unk1C, unk20;
    /* 0x24 */ f32 unk24, unk28;
    /* 0x2C */ f32 unk2C, unk30, unk34;
    /* 0x38 */ f32 unk38, unk3C, unk40;
    /* 0x44 */ u8 directional;
    /* 0x48 */ Vec3F dir;
    /* 0x54 */ f32 angle;
    /* 0x58 */ f32 unk58;
} EnvZone;

typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ f32 unk4, unk8, unkC;
    /* 0x10 */ f32 unk10, unk14, unk18;
    /* 0x1C */ f32 unk1C;
} EnvOut;

typedef struct {
    void (*unload)(void);
    void (*addVolFloat)(void *vol, f32 value);
    s32 (*getVolFloat)(s32 idx, f32 *out);
    void (*addSwitch)(Sphere *sphere, s32 inside, s32 outside, u8 id);
    s32 (*getSwitch)(Vec3F *pos, s32 arg1, u8 *out);
    void (*addZone)(EnvZone *zone);
    s32 (*getEnv)(Vec3F *pos, Vec3F *vel, EnvOut *out);
    void (*addVolByte)(void *vol, u8 value);
    u8 (*getVolByte)(s32 idx);
} EnvInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x10 / 4];
    f32 (*lengthSq)(Vec3F *v);
    void *unk14;
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void *unk1C[(0x28 - 0x1C) / 4];
    void (*add)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void *unk2C[(0x34 - 0x2C) / 4];
    void (*sub)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*scale)(Vec3F *dst, Vec3F *v, f32 s);
} FvecInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*unk34)(f32);
    void *unk38[(0xF8 - 0x38) / 4];
    s32 (*unkF8)(f32 x0, f32 y0, f32 x1, f32 y1, f32 cx, f32 cy, f32 r, f32 *t);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x24 / 4];
    void (*unk24)(s32, s32);
} ScenInterface;

// interface table of voltest.o (volt)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*test)(void *v, s32 kind, s32 idx);
} VoltInterface;

extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern VoltInterface *D_80025CD4; // voltest.o

static s32 D_envm_B00000;
static EnvZone *D_envm_B00008[10];
static s32 D_envm_B00030;
static SphereSwitch *D_envm_B00034;
static VolFloat *D_envm_B00038;
static VolByte *D_envm_B0003C;

void func_envm_000AC(void);
void func_envm_000B4(void *vol, f32 value);
s32 func_envm_00100(s32 idx, f32 *out);
void func_envm_00190(Sphere *sphere, s32 inside, s32 outside, u8 id);
s32 func_envm_001F4(Vec3F *pos, s32 arg1, u8 *out);
void func_envm_0033C(EnvZone *zone);
s32 func_envm_00380(Vec3F *pos, Vec3F *vel, EnvOut *out);
void func_envm_00758(void *vol, u8 value);
u8 func_envm_007A4(s32 idx);

void func_envm_00000(EnvInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_envm_000AC;
    iface->addVolFloat = func_envm_000B4;
    iface->getVolFloat = func_envm_00100;
    iface->addSwitch = func_envm_00190;
    iface->getSwitch = func_envm_001F4;
    iface->addZone = func_envm_0033C;
    iface->getEnv = func_envm_00380;
    iface->addVolByte = func_envm_00758;
    iface->getVolByte = func_envm_007A4;
    D_envm_B00030 = 0;
    D_envm_B00034 = NULL;
    D_envm_B00038 = NULL;
    D_envm_B0003C = NULL;
}

void func_envm_000AC(void) {
}

void func_envm_000B4(void *vol, f32 value) {
    VolFloat *e;

    e = _uvMemAllocAlign8(sizeof(VolFloat));
    e->next = D_envm_B00038;
    D_envm_B00038 = e;
    e->vol = vol;
    e->value = value;
}

s32 func_envm_00100(s32 idx, f32 *out) {
    VolFloat *e;

    for (e = D_envm_B00038; e != NULL; e = e->next) {
        if (D_80025CD4->test(e->vol, 0, idx) != 0) {
            *out = e->value;
            return 1;
        }
    }
    return 0;
}

void func_envm_00190(Sphere *sphere, s32 inside, s32 outside, u8 id) {
    SphereSwitch *e;

    e = _uvMemAllocAlign8(sizeof(SphereSwitch));
    e->sphere = sphere;
    e->inside = inside;
    e->outside = outside;
    e->id = id;
    e->next = D_envm_B00034;
    D_envm_B00034 = e;
}

s32 func_envm_001F4(Vec3F *pos, s32 arg1, u8 *out) {
    SphereSwitch *e;
    Sphere *s;
    Vec3F d;

    for (e = D_envm_B00034; e != NULL; e = e->next) {
        s = e->sphere;
        D_80025C04->sub(&d, &s->center, pos);
        if (s->radius * s->radius < D_80025C04->lengthSq(&d)) {
            continue;
        }
        if (D_80025C04->dot(&s->normal, &d) > 0.0f && s->oneSided != 0) {
            D_80025C84->unk24(arg1, e->outside);
        } else {
            D_80025C84->unk24(arg1, e->inside);
        }
        *out = e->id;
        return 1;
    }
    return 0;
}

void func_envm_0033C(EnvZone *zone) {
    if (D_envm_B00030 < 10 && zone != NULL) {
        D_envm_B00008[D_envm_B00030] = zone;
        D_envm_B00030++;
    }
}

void func_envm_00378(void) {
}

s32 func_envm_00380(Vec3F *pos, Vec3F *vel, EnvOut *out) {
    s32 i;
    Vec3F d;
    s32 n;
    EnvZone *z;
    f32 total;
    f32 w[2];
    f32 w0;
    f32 t;
    f32 w1;
    f32 a[2];
    f32 b[2];
    f32 c[2];
    f32 e[2];
    f32 f[2];
    f32 g[2];
    f32 h[2];
    f32 pad[2];

    total = 0.0f;
    n = 0;
    for (i = 0; i < D_envm_B00030; i++) {
        z = D_envm_B00008[i];
        D_80025C04->scale(&d, vel, z->range);
        D_80025C04->add(&d, pos, &d);
        if (z->directional != 0 && z->angle < D_80025C80->unk34(D_80025C04->dot(&z->dir, vel))) {
            continue;
        }
        if (D_80025C80->unkF8(pos->x, pos->y, d.x, d.y, z->x, z->y, z->z, &t) == 0) {
            continue;
        }
        a[n] = (z->unk28 - z->unk24) * t + z->unk24;
        b[n] = (z->unk18 - z->unk14) * t + z->unk14;
        c[n] = (z->unk20 - z->unk1C) * t + z->unk1C;
        e[n] = z->unk2C + (z->unk38 - z->unk2C) * t;
        f[n] = z->unk30 + (z->unk3C - z->unk30) * t;
        g[n] = z->unk34 + (z->unk40 - z->unk34) * t;
        h[n] = z->unk58;
        w[n] = t;
        total += t;
        n++;
        out->id = z->id;
        if (n == 2) {
            break;
        }
    }
    if (n == 2) {
        w0 = w[0] / total;
        w1 = w[1] / total;
        out->unk18 = a[0] * w0 + a[1] * w1;
        out->unk14 = b[0] * w0 + b[1] * w1;
        out->unk10 = c[0] * w0 + c[1] * w1;
        out->unk4 = e[0] * w0 + e[1] * w1;
        out->unk8 = f[0] * w0 + f[1] * w1;
        out->unkC = g[0] * w0 + g[1] * w1;
        out->unk1C = h[0] * w0 + h[1] * w1;
        return 1;
    }
    if (n != 0) {
        out->unk18 = a[0];
        out->unk14 = b[0];
        out->unk10 = c[0];
        out->unk4 = e[0];
        out->unk8 = f[0];
        out->unkC = g[0];
        out->unk1C = h[0];
        return 1;
    }
    return 0;
}

void func_envm_00758(void *vol, u8 value) {
    VolByte *e;

    e = _uvMemAllocAlign8(sizeof(VolByte));
    e->next = D_envm_B0003C;
    D_envm_B0003C = e;
    e->vol = vol;
    e->value = value;
}

u8 func_envm_007A4(s32 idx) {
    VolByte *e;

    for (e = D_envm_B0003C; e != NULL; e = e->next) {
        if (D_80025CD4->test(e->vol, 2, idx) != 0) {
            return e->value;
        }
    }
    return 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(EnvInterface *);
} D_envm_D00000 = { 0x24, 0, func_envm_00000 };

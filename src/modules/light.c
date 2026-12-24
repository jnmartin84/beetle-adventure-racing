// light.o: scene lights: point lights near the camera, light volumes, the environment's sun and
// ambient light, pushed to the engine's light table (lght)
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    /* 0x00 */ s16 id; // engine light, 0xFFFF when none
    /* 0x02 */ s16 type; // 0: ambient
    /* 0x04 */ Vec3F dir;
    /* 0x10 */ Vec3F ambient;
    /* 0x1C */ f32 r;
    /* 0x20 */ f32 g;
    /* 0x24 */ f32 b;
    /* 0x28 */ f32 intensity;
} LightSrc; // size = 0x2C

typedef struct PointLight {
    /* 0x00 */ f32 r;
    /* 0x04 */ f32 g;
    /* 0x08 */ f32 b;
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ Vec3F dir;
    /* 0x24 */ f32 radiusSq;
    /* 0x28 */ u8 fixedDir; // direction given, not towards the viewer
    /* 0x2C */ struct PointLight *next;
} PointLight; // size = 0x30

typedef struct LightVolume {
    /* 0x00 */ s32 volume;
    /* 0x04 */ Vec3F ambient;
    /* 0x10 */ Vec3F color;
    /* 0x1C */ Vec3F dir;
    /* 0x28 */ struct LightVolume *next;
} LightVolume; // size = 0x2C

typedef struct {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ LightSrc sun;
    /* 0x54 */ LightSrc lights[3];
} SceneLights;

typedef struct {
    void (*unload)(void);
    void (*init)(LightSrc *l, s32 type);
    void (*set)(LightSrc *l, s32 ch, ...);
    void (*addPoint)(f32 x, f32 y, f32 z, f32 radius, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz, u8 fixedDir);
    void (*updatePoints)(Vec3F *pos, s32 ch);
    void (*addVolume)(s32 volume, f32 ar, f32 ag, f32 ab, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz);
    void (*updateVolumes)(s32 obj, s32 env, s32 ch);
    void (*updateEnv)(s32 env, s32 ch);
} LightInterface;

// interface table of uvlight_rom.o (LGHT)
typedef struct {
    void *unk00[0x8 / 4];
    s16 (*unk08)(void);
    void (*unk0C)(s32 ch, f32 r, f32 g, f32 b);
    void (*unk10)(s32 id, s32 ch, f32 r, f32 g, f32 b);
    void (*unk14)(s32 id, s32 ch, Vec3F *dir);
} LghtInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 env, ...);
} UenvInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneLights *unk2C;
} ScenInterface;

// interface table of voltest.o (volt)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unkC)(s32 volume, s32, s32 obj);
} VoltInterface;

extern UenvInterface *D_80025BF8; // uvenv_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern LghtInterface *D_80025C50; // uvlight_rom.o
extern ScenInterface *D_80025C84; // scene.o
extern VoltInterface *D_80025CD4; // voltest.o

static s32 D_lght_B00000;
static PointLight *D_lght_B00004;
static LightVolume *D_lght_B00008;

void func_lght_00090(void);
void func_lght_00098(LightSrc *l, s32 type);
void func_lght_00120(LightSrc *l, s32 ch, ...);
void func_lght_0050C(f32 x, f32 y, f32 z, f32 radius, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz, u8 fixedDir);
void func_lght_005AC(Vec3F *pos, s32 ch);
void func_lght_008BC(s32 volume, f32 ar, f32 ag, f32 ab, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz);
void func_lght_00950(s32 obj, s32 env, s32 ch);
void func_lght_00BA8(s32 env, s32 ch);

void func_lght_00000(LightInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_lght_00090;
    iface->init = func_lght_00098;
    iface->set = func_lght_00120;
    iface->addPoint = func_lght_0050C;
    iface->updatePoints = func_lght_005AC;
    iface->addVolume = func_lght_008BC;
    iface->updateVolumes = func_lght_00950;
    iface->updateEnv = func_lght_00BA8;
    D_lght_B00004 = NULL;
    D_lght_B00008 = NULL;
}

void func_lght_00090(void) {
}

void func_lght_00098(LightSrc *l, s32 type) {
    l->id = D_80025C50->unk08();
    if (l->id != 0xFFFF) {
        l->type = type;
        l->dir.x = 0.0f;
        l->dir.y = 0.0f;
        l->dir.z = -1.0f;
        l->ambient.x = 0.0f;
        l->ambient.y = 0.0f;
        l->b = 0.0f;
        l->ambient.z = 0.0f;
        l->r = 0.0f;
        l->g = 0.0f;
        l->intensity = 0.0f;
    }
}

void func_lght_00120(LightSrc *l, s32 ch, ...) {
    va_list ap;
    s16 tag;

    if (l == NULL || ch < 0) {
        return;
    }
    va_start(ap, ch);
    while (TRUE) {
        tag = va_arg(ap, s32);
        switch (tag) {
            case 0:
                return;
            case 1:
                l->dir.x = va_arg(ap, f64);
                l->dir.y = va_arg(ap, f64);
                l->dir.z = va_arg(ap, f64);
                D_80025C50->unk14(l->id, ch, &l->dir);
                break;
            case 2:
                l->r = va_arg(ap, f64);
                l->g = va_arg(ap, f64);
                l->b = va_arg(ap, f64);
                D_80025C50->unk10(l->id, ch, l->r, l->g, l->b);
                break;
            case 3:
                l->intensity = va_arg(ap, f64);
                break;
            case 4:
                if (l->type == 0) {
                    l->ambient.x = va_arg(ap, f64);
                    l->ambient.y = va_arg(ap, f64);
                    l->ambient.z = va_arg(ap, f64);
                    D_80025C50->unk0C(ch, l->ambient.x, l->ambient.y, l->ambient.z);
                }
                break;
            default:
                return;
        }
    }
}

void func_lght_0050C(f32 x, f32 y, f32 z, f32 radius, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz, u8 fixedDir) {
    PointLight *p;

    p = _uvMemAllocAlign8(sizeof(PointLight));
    p->pos.x = x;
    p->pos.y = y;
    p->pos.z = z;
    p->dir.x = dx;
    p->dir.y = dy;
    p->dir.z = dz;
    p->radiusSq = radius * radius;
    p->r = r;
    p->g = g;
    p->b = b;
    p->fixedDir = fixedDir;
    p->next = D_lght_B00004;
    D_lght_B00004 = p;
}

void func_lght_005AC(Vec3F *pos, s32 ch) {
    PointLight *p;
    s32 n;
    s32 i;
    s32 k;
    PointLight *near[3];
    f32 d;
    f32 max;
    f32 dist[3];
    f32 t;
    f32 r;
    f32 g;
    f32 b;

    n = 0;
    for (p = D_lght_B00004; p != NULL; p = p->next) {
        d = (p->pos.x - pos->x) * (p->pos.x - pos->x) + (p->pos.y - pos->y) * (p->pos.y - pos->y) +
            (p->pos.z - pos->z) * (p->pos.z - pos->z);
        if (p->radiusSq < d) {
            continue;
        }
        if (n < 3) {
            near[n] = p;
            dist[n] = d;
            n++;
        } else {
            max = dist[0];
            k = 0;
            for (i = 1; i < 3; i++) {
                if (max < dist[i]) {
                    max = dist[i];
                    k = i;
                }
            }
            if (d < dist[k]) {
                near[k] = p;
                dist[k] = d;
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (i < n) {
            p = near[i];
            if (!p->fixedDir) {
                p->dir.x = p->pos.x - pos->x;
                p->dir.y = p->pos.y - pos->y;
                p->dir.z = p->pos.z - pos->z;
                D_80025C04->normal(&p->dir, &p->dir);
            }
            t = 1.0f - dist[i] / p->radiusSq;
            r = p->r * t;
            g = p->g * t;
            b = p->b * t;
            func_lght_00120(&D_80025C84->unk2C->lights[i], ch, 1, p->dir.x, p->dir.y, p->dir.z, 2, r, g, b, 3, t,
                            0);
        } else {
            func_lght_00120(&D_80025C84->unk2C->lights[i], ch, 1, 0.0f, 0.0f, -1.0f, 2, 0.0f, 0.0f, 0.0f, 3,
                            0.0f, 0);
        }
    }
}

void func_lght_008BC(s32 volume, f32 ar, f32 ag, f32 ab, f32 r, f32 g, f32 b, f32 dx, f32 dy, f32 dz) {
    LightVolume *v;

    v = _uvMemAllocAlign8(sizeof(LightVolume));
    v->volume = volume;
    v->ambient.x = ar;
    v->ambient.y = ag;
    v->ambient.z = ab;
    v->color.x = r;
    v->color.y = g;
    v->color.z = b;
    v->dir.x = dx;
    v->dir.y = dy;
    v->dir.z = dz;
    v->next = D_lght_B00008;
    D_lght_B00008 = v;
}

void func_lght_00950(s32 obj, s32 env, s32 ch) {
    LightVolume *v;
    s32 inside;
    f32 ax;
    f32 ay;
    f32 az;
    f32 cx;
    f32 cy;
    f32 cz;
    Vec3F dir;

    for (v = D_lght_B00008; v != NULL; v = v->next) {
        inside = D_80025CD4->unkC(v->volume, 2, obj);
        if (inside) {
            func_lght_00120(&D_80025C84->unk2C->sun, ch, 1, v->dir.x, v->dir.y, v->dir.z, 2, v->color.x,
                            v->color.y, v->color.z, 3, 1.0f, 4, v->ambient.x, v->ambient.y, v->ambient.z, 0);
            return;
        }
    }
    D_80025BF8->unk0C(env, 6, &dir.x, &dir.y, &dir.z, 8, &ax, &ay, &az, 9, &cx, &cy, &cz, 0);
    func_lght_00120(&D_80025C84->unk2C->sun, ch, 1, dir.x, dir.y, dir.z, 2, cx, cy, cz, 3, 1.0f, 4, ax, ay, az,
                    0);
}

void func_lght_00BA8(s32 env, s32 ch) {
    f32 ax;
    f32 ay;
    f32 az;
    f32 cx;
    f32 cy;
    f32 cz;
    Vec3F dir;
    s32 i;

    D_80025BF8->unk0C(env, 6, &dir.x, &dir.y, &dir.z, 8, &ax, &ay, &az, 9, &cx, &cy, &cz, 0);
    func_lght_00120(&D_80025C84->unk2C->sun, ch, 1, dir.x, dir.y, dir.z, 2, cx, cy, cz, 3, 1.0f, 4, ax, ay, az,
                    0);
    for (i = 0; i < 3; i++) {
        func_lght_00120(&D_80025C84->unk2C->lights[i], ch, 1, 0.0f, 0.0f, -1.0f, 2, 0.0f, 0.0f, 0.0f, 3, 0.0f, 0);
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(LightInterface *);
} D_lght_D00000 = { 0x20, 0, func_lght_00000 };

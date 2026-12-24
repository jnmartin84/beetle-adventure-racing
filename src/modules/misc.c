// misc.o: shared game helpers (misc): easing towards a target value scaled by the frame time,
// spherical and matrix conversions, angle wrapping, 2D and 3D vector helpers, quaternions,
// colour conversion, line and circle tests, profiling bars and debug sliders, the development
// host file interface and a random number generator
#include "common.h"

#define FABS(x) (0.0f < (x) ? (x) : -(x))
#define SQ(x) ((x) * (x))

typedef struct {
    f32 x, y;
} Vec2F;

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    f32 x, y, z, w;
} Vec4F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ Vec3F center;
    /* 0x0C */ Vec3F normal;
    /* 0x18 */ f32 radius;
    /* 0x1C */ s32 oneSided;
} Sphere;

// the interface table this module fills (COMM header size 0x124)
typedef struct {
    void *unk[0x124 / 4];
} MiscInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
    f32 (*unk10)(f32);
    f32 (*length2D)(f32, f32);
    f32 (*length3D)(f32, f32, f32);
    f32 (*unk1C)(f32);
    f32 (*unk20)(f32);
    f32 (*atan2F)(f32, f32);
} MathInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void (*unk00)(void);
    void (*set)(Vec3F *v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    f32 (*length)(Vec3F *v);
    f32 (*lengthSq)(Vec3F *v);
    f32 (*unk14)(Vec3F *a, Vec3F *b);
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *vd, Vec3F *va);
    f32 (*scalarProj)(Vec3F *a, Vec3F *b);
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk28[(0x34 - 0x28) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
} FvecInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *m);
    void (*unk20)(Mtx4F *d, Mtx4F *a, Mtx4F *b);
    void *unk24;
    void (*rotateAxis)(Mtx4F *m, f32 angle, s32 axis);
    void *unk2C[(0x60 - 0x2C) / 4];
    void (*fromQuat)(Mtx4F *m, f32 x, f32 y, f32 z, f32 w);
} FmtxInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x18 / 4];
    s32 (*unk18)(s32 obj);
    void *unk1C[(0x28 - 0x1C) / 4];
    void (*unk28)(s32 obj, s32 part, Mtx4F *m);
} DobjInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32 model, s32 what, ...);
    void *unk1C[(0x34 - 0x1C) / 4];
    void (*unk34)(void);
    Mtx4F *(*unk38)(void);
    void (*unk3C)(Mtx4F *m);
    void (*unk40)(void);
} ModlInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 terr, s32 poly, f32 x, f32 y, f32 *h, Vec3F *n);
    void *unk18[(0x28 - 0x18) / 4];
    s32 (*unk28)(s32 terr, f32 x, f32 y, s32 **list);
} TerrInterface;

// interface table of uvquat_rom.o (QUAT)
typedef struct {
    void *unk00;
    void (*fromMtx)(Vec4F *q, Mtx4F *m);
    void *unk08[(0x1C - 0x8) / 4];
    void (*slerp)(Vec4F *q, Vec4F *a, Vec4F *b, f32 t);
} QuatInterface;

extern void uvFtSetCurrent(void *iface);
extern f64 uvClkGetSec(s32 clkId);
extern void *uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern void *uvFtGetData(u32 tag, s32 idx);
extern void uvTimerGet(s32 id, ...);
extern int sprintf(char *buf, const char *fmt, ...);

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    s32 (*unk10)(s16 *str16);
    s32 (*unk14)(s16 *str16);
    s32 (*width)(const char *str);
    s32 (*height)(void);
    s32 (*printStr16)(s32 x, s32 y, s16 *str16, s32 strLen, s32 end);
    void (*printStr)(s32 x, s32 y, char *str);
    void (*genDlist)(void);
} FontInterface;

typedef struct {
    u8 pad0[0x20];
    s16 flags;
} UguiSlider;

typedef struct {
    s32 count;
    s32 value;
} UguiListEntry;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x40 / 4];
    s32 (*unk40)(void);
    s32 (*unk44)(s16);
    void (*unk48)(s32 win, char *name);
    void *unk4C[(0x5C - 0x4C) / 4];
    void (*unk5C)(s32 win, s32, s32);
    void (*unk60)(s32 win, UguiSlider *slider);
    void *unk64;
    void (*unk68)(s32 win, void *w);
    void *unk6C[(0xA8 - 0x6C) / 4];
    void (*unkA8)(s32 parent, s32 win);
    void *unkAC[(0xB8 - 0xAC) / 4];
    s32 (*unkB8)(void);
    void *unkBC;
    UguiSlider *(*unkC0)(s16);
    void (*unkC4)(UguiSlider *slider, char *name);
    void *unkC8[(0xD4 - 0xC8) / 4];
    void (*unkD4)(UguiSlider *slider, f32 min, f32 max, f32 v, void *value);
    void (*unkD8)(UguiSlider *slider, s16 flags);
    void *unkDC[(0xEC - 0xDC) / 4];
    s32 (*unkEC)(void);
    void *unkF0;
    void *(*unkF4)(s16);
    void *unkF8;
    void (*unkFC)(void *w, s32, s32);
    void (*unk100)(void *w, UguiListEntry *list, s32 first, s32 last, f32 v, f32 *value);
    void *unk104[(0x114 - 0x104) / 4];
    void (*unk114)(void *w, s32, s32, s32);
} UguiInterface;

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern ModlInterface *D_80025C10; // uvmodel_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern UguiInterface *D_80025C64; // uvgui_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern QuatInterface *D_80025C5C; // uvquat_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern f32 D_80025D70;            // game state frame time (D_80025CF0.unk80)

static u8 D_misc_B00000[8];

u32 D_misc_D00000 = 1; // random seed

void func_misc_00390(void);
void func_misc_00398(f32 secs);
f32 func_misc_00400(f32 target, f32 cur, f32 rate);
f32 func_misc_004B8(f32 target, f32 cur, f32 rate);
void func_misc_005A0(Vec3F *target, Vec3F *cur, f32 rate);
void func_misc_006A0(Mtx4F *target, Mtx4F *cur, f32 rate);
void func_misc_0070C(Vec3F *dir, Mtx4F *m);
void func_misc_00844(Vec3F v, f32 *rho, f32 *theta, f32 *phi);
void func_misc_00884(f32 rho, f32 theta, f32 phi, Vec3F *out);
void func_misc_008B4(f32 x, f32 y, f32 z, f32 *rho, f32 *theta, f32 *phi);
void func_misc_009B0(f32 rho, f32 theta, f32 phi, f32 *x, f32 *y, f32 *z);
f32 func_misc_00A7C(f32 a);
f32 func_misc_00AD0(f32 t);
f32 func_misc_00BF0(f32 x);
void func_misc_00CA8(Mtx4F *m, f32 a, f32 b, f32 c);
void func_misc_00E38(Mtx4F *m, f32 *tx, f32 *ty, f32 *tz, f32 *rz, f32 *rx, f32 *ry);
void func_misc_00FB8(f32 tx, f32 ty, f32 tz, f32 rz, f32 rx, f32 ry, Mtx4F *m);
void func_misc_01078(void);
void func_misc_01080(f32 h, f32 s, f32 v, f32 *r, f32 *g, f32 *b);
s32 func_misc_012A4(s32 cur, s32 prev, s32 mask);
void func_misc_012E4(Mtx4F *out, Mtx4F *a, Mtx4F *b, f32 t);
f32 func_misc_0142C(f32 x, f32 max, f32 min);
f32 func_misc_0146C(f32 deg);
f32 func_misc_01528(f32 deg);
f32 func_misc_015A0(f32 rad);
f32 func_misc_01614(f32 rad);
f32 func_misc_016CC(f32 y, f32 x);
f32 func_misc_017A8(Vec2F *v);
f32 func_misc_017C4(Vec2F *v);
void func_misc_017FC(Vec2F *vd, Vec2F *va);
void func_misc_0187C(Vec2F *vd, Vec2F *va, f32 s, Vec2F *vb);
f32 func_misc_018AC(Vec2F *a, Vec2F *b);
void func_misc_018D0(Vec2F *vd, Vec2F *va, Vec2F *vb);
void func_misc_018F4(Vec2F *vd, Vec2F *va, Vec2F *vb);
void func_misc_01918(Vec2F *vd, f32 s, Vec2F *va);
void func_misc_01938(Vec2F *v, Mtx4F *m);
void func_misc_0197C(Vec2F *vd, Vec2F *va);
void func_misc_01990(Vec2F *out, Vec2F *v, Vec2F *n, f32 k);
s32 func_misc_019FC(f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3, f32 *t, Vec3F *n);
void func_misc_01E14(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_misc_01E48(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_misc_01E7C(Vec3F *vd, f32 s, Vec3F *va);
void func_misc_01EA8(Vec3F *v, Mtx4F *m);
void func_misc_01F2C(Vec3F *vd, Vec3F *vs);
void func_misc_01F48(Vec4F *vd, Vec4F *va, f32 s, Vec4F *vb);
void func_misc_01FA0(f32 a, f32 b, f32 c, Vec4F *q);
void func_misc_0213C(Mtx4F *m, f32 a, f32 b, f32 c);
void func_misc_0234C(Vec4F *q, Mtx4F *m);
void func_misc_02528(Vec4F *out, Vec4F *q, f32 wx, f32 wy, f32 wz, f32 dt);
void func_misc_02698(Mtx4F *m, f32 *rz, f32 *rx, f32 *ry);
f32 func_misc_02730(f32 px, f32 py, f32 ax, f32 ay, f32 bx, s32 iby, f32 *len, f32 *t, f32 *dist);
void func_misc_02874(s32 terr, f32 x, f32 y, f32 z, f32 *hi, f32 *lo);
void func_misc_029DC(s32 idx, char *name, f32 value);
void func_misc_02A5C(Mtx4F *m, f32 x, f32 y, f32 z, f32 a, f32 b, f32 c);
void func_misc_02BFC(Vec3F *v, Vec3F *n, f32 k);
f32 func_misc_02D48(f32 x);
void func_misc_02E94(Vec3F *vd, Vec3F *va, Vec3F *vb, f32 t);
f32 func_misc_02EFC(f32 target, f32 cur, f32 rate, f32 maxStep);
void func_misc_03000(Vec3F *target, Vec3F *cur, f32 rate, f32 maxStep);
s32 func_misc_03110(Mtx4F *out, s32 obj, s32 first, s32 max);
void func_misc_03300(void);
void func_misc_03324(void);
s32 func_misc_03348(f32 x0, f32 y0, f32 x1, f32 y1, f32 cx, f32 cy, f32 r, f32 *out);
void func_misc_03650(char *name, s32 timer, s32 y);
f32 func_misc_03748(Sphere *s, Vec3F *a, Vec3F *b);
s32 func_misc_038D8(s32 parent, char *name, s16 flags, f32 min, f32 max, void *value, UguiSlider **out);
s32 func_misc_03A5C(s32 parent, char *name, s32 arg2, s32 arg3, UguiListEntry *list, f32 *value, void **out);
s32 func_misc_03BEC(s32 parent, char *name, s32 arg2);
f32 func_misc_03CA4(Vec3F *a, Vec3F *b);
f32 func_misc_03CD8(f32 x);
s32 func_misc_03D8C(u8 *buf, u8 color, s16 x0, s16 y0, s16 x1, s16 y1, s16 w, s16 h);
void func_misc_041A8(u32 seed);
f32 func_misc_041B4(void);

void func_misc_00000(MiscInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk[0x04 / 4] = (void *)func_misc_00398;
    iface->unk[0x08 / 4] = (void *)func_misc_00400;
    iface->unk[0x0C / 4] = (void *)func_misc_004B8;
    iface->unk[0x10 / 4] = (void *)func_misc_005A0;
    iface->unk[0x14 / 4] = (void *)func_misc_006A0;
    iface->unk[0x18 / 4] = (void *)func_misc_0070C;
    iface->unk[0x1C / 4] = (void *)func_misc_00844;
    iface->unk[0x20 / 4] = (void *)func_misc_00884;
    iface->unk[0x24 / 4] = (void *)func_misc_008B4;
    iface->unk[0xA0 / 4] = (void *)func_misc_01E48;
    iface->unk[0xA4 / 4] = (void *)func_misc_01E7C;
    iface->unk[0xA8 / 4] = (void *)func_misc_01EA8;
    iface->unk[0xAC / 4] = (void *)func_misc_01F2C;
    iface->unk[0xB0 / 4] = (void *)func_misc_01F48;
    iface->unk[0xB4 / 4] = (void *)func_misc_01FA0;
    iface->unk[0xB8 / 4] = (void *)func_misc_0213C;
    iface->unk[0xBC / 4] = (void *)func_misc_0234C;
    iface->unk[0xC0 / 4] = (void *)func_misc_02528;
    iface->unk[0xC4 / 4] = (void *)func_misc_02698;
    iface->unk[0x28 / 4] = (void *)func_misc_009B0;
    iface->unk[0x2C / 4] = (void *)func_misc_00A7C;
    iface->unk[0x30 / 4] = (void *)func_misc_00AD0;
    iface->unk[0x34 / 4] = (void *)func_misc_00BF0;
    iface->unk[0xC8 / 4] = (void *)func_misc_02730;
    iface->unk[0x38 / 4] = (void *)func_misc_00CA8;
    iface->unk[0xCC / 4] = (void *)func_misc_02874;
    iface->unk[0x3C / 4] = (void *)func_misc_00E38;
    iface->unk[0xD0 / 4] = (void *)func_misc_029DC;
    iface->unk[0x40 / 4] = (void *)func_misc_00FB8;
    iface->unk[0xD4 / 4] = (void *)func_misc_02A5C;
    iface->unk[0x44 / 4] = (void *)func_misc_01078;
    iface->unk[0xD8 / 4] = (void *)func_misc_02BFC;
    iface->unk[0x48 / 4] = (void *)func_misc_01080;
    iface->unk[0xDC / 4] = (void *)func_misc_02D48;
    iface->unk[0x4C / 4] = (void *)func_misc_012A4;
    iface->unk[0xE0 / 4] = (void *)func_misc_02E94;
    iface->unk[0xE4 / 4] = (void *)func_misc_02EFC;
    iface->unk[0xE8 / 4] = (void *)func_misc_03000;
    iface->unk[0xEC / 4] = (void *)func_misc_03110;
    iface->unk[0x00 / 4] = (void *)func_misc_00390;
    iface->unk[0x50 / 4] = (void *)func_misc_012E4;
    iface->unk[0x54 / 4] = (void *)func_misc_0142C;
    iface->unk[0x58 / 4] = (void *)func_misc_0146C;
    iface->unk[0x5C / 4] = (void *)func_misc_01528;
    iface->unk[0x60 / 4] = (void *)func_misc_015A0;
    iface->unk[0xF0 / 4] = (void *)func_misc_03300;
    iface->unk[0x64 / 4] = (void *)func_misc_01614;
    iface->unk[0xF4 / 4] = (void *)func_misc_03324;
    iface->unk[0x68 / 4] = (void *)func_misc_016CC;
    iface->unk[0xF8 / 4] = (void *)func_misc_03348;
    iface->unk[0x6C / 4] = (void *)func_misc_017A8;
    iface->unk[0xFC / 4] = (void *)func_misc_03650;
    iface->unk[0x70 / 4] = (void *)func_misc_017C4;
    iface->unk[0x100 / 4] = (void *)func_misc_03748;
    iface->unk[0x74 / 4] = (void *)func_misc_017FC;
    iface->unk[0x104 / 4] = (void *)func_misc_038D8;
    iface->unk[0x108 / 4] = (void *)func_misc_03A5C;
    iface->unk[0x10C / 4] = (void *)func_misc_03BEC;
    iface->unk[0x110 / 4] = (void *)func_misc_03CA4;
    iface->unk[0x114 / 4] = (void *)func_misc_03CD8;
    iface->unk[0x78 / 4] = (void *)func_misc_0187C;
    iface->unk[0x7C / 4] = (void *)func_misc_018AC;
    iface->unk[0x80 / 4] = (void *)func_misc_018D0;
    iface->unk[0x84 / 4] = (void *)func_misc_018F4;
    iface->unk[0x118 / 4] = (void *)func_misc_03D8C;
    iface->unk[0x88 / 4] = (void *)func_misc_01918;
    iface->unk[0x11C / 4] = (void *)func_misc_041A8;
    iface->unk[0x8C / 4] = (void *)func_misc_01938;
    iface->unk[0x120 / 4] = (void *)func_misc_041B4;
    iface->unk[0x90 / 4] = (void *)func_misc_0197C;
    iface->unk[0x94 / 4] = (void *)func_misc_01990;
    iface->unk[0x98 / 4] = (void *)func_misc_019FC;
    iface->unk[0x9C / 4] = (void *)func_misc_01E14;
}
void func_misc_00390(void) {
}
void func_misc_00398(f32 secs) {
    f64 end;

    end = uvClkGetSec(0) + secs;
    while (uvClkGetSec(0) < end) {
    }
}
f32 func_misc_00400(f32 target, f32 cur, f32 rate) {
    f32 diff;
    f32 step;

    diff = target - cur;
    if (FABS(diff) < 0.00001f) {
        return target;
    }
    step = rate * diff * D_80025D70;
    if (FABS(diff) < FABS(step)) {
        cur = target;
    } else {
        cur += step;
    }
    return cur;
}
f32 func_misc_004B8(f32 target, f32 cur, f32 rate) {
    f32 diff;
    f32 step;

    diff = target - cur;
    if (FABS(target - cur) < 0.00001f) {
        return target;
    }
    if (diff > 0.00f) {
        step = rate * D_80025D70;
    } else {
        step = -rate * D_80025D70;
    }
    if (FABS(diff) < FABS(step)) {
        cur = target;
    } else {
        cur += step;
    }
    return cur;
}
void func_misc_005A0(Vec3F *target, Vec3F *cur, f32 rate) {
    f32 len;
    f32 newLen;
    f32 scale;

    len = D_80025C04->length(cur);
    if (len != 0.0f) {
        cur->x = func_misc_00400(target->x, cur->x, rate);
        cur->y = func_misc_00400(target->y, cur->y, rate);
        cur->z = func_misc_00400(target->z, cur->z, rate);
        newLen = D_80025C04->length(cur);
        if (newLen != 0.0f) {
            scale = len / newLen;
            cur->x *= scale;
            cur->y *= scale;
            cur->z *= scale;
        }
    }
}
void func_misc_006A0(Mtx4F *target, Mtx4F *cur, f32 rate) {
    cur->m[3][0] = func_misc_00400(target->m[3][0], cur->m[3][0], rate);
    cur->m[3][1] = func_misc_00400(target->m[3][1], cur->m[3][1], rate);
    cur->m[3][2] = func_misc_00400(target->m[3][2], cur->m[3][2], rate);
}
void func_misc_0070C(Vec3F *dir, Mtx4F *m) {
    Vec3F z;
    Vec3F x;
    Vec3F y;

    D_80025C04->normal(dir, dir);
    D_80025C04->copy(&z, dir);
    x.x = m->m[0][0];
    x.y = m->m[0][1];
    x.z = m->m[0][2];
    D_80025C04->cross(&y, &z, &x);
    D_80025C04->normal(&y, &y);
    D_80025C04->cross(&x, &y, &z);
    D_80025C04->normal(&x, &x);
    m->m[0][0] = x.x;
    m->m[0][1] = x.y;
    m->m[0][2] = x.z;
    m->m[1][0] = y.x;
    m->m[1][1] = y.y;
    m->m[1][2] = y.z;
    m->m[2][0] = z.x;
    m->m[2][1] = z.y;
    m->m[2][2] = z.z;
    m->m[0][3] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[2][3] = 0.0f;
}
void func_misc_00844(Vec3F v, f32 *rho, f32 *theta, f32 *phi) {
    func_misc_008B4(v.x, v.y, v.z, rho, theta, phi);
}
void func_misc_00884(f32 rho, f32 theta, f32 phi, Vec3F *out) {
    func_misc_009B0(rho, theta, phi, &out->x, &out->y, &out->z);
}
void func_misc_008B4(f32 x, f32 y, f32 z, f32 *rho, f32 *theta, f32 *phi) {
    f32 x2, y2, z2;
    f32 xy;

    x2 = SQ(x);
    y2 = SQ(y);
    z2 = SQ(z);
    xy = D_80025C2C->sqrtF(x2 + y2);
    *rho = D_80025C2C->sqrtF(x2 + y2 + z2);
    if (*rho == 0.0f) {
        *theta = 0.0f;
        *phi = 0.0f;
        return;
    }
    *theta = D_80025C2C->atan2F(y / *rho, x / *rho);
    *phi = D_80025C2C->atan2F(z / *rho, xy / *rho);
}
void func_misc_009B0(f32 rho, f32 theta, f32 phi, f32 *x, f32 *y, f32 *z) {
    f32 cosPhi;

    cosPhi = D_80025C2C->cosF(phi);
    *x = D_80025C2C->cosF(theta) * (rho * cosPhi);
    *y = D_80025C2C->sinF(theta) * (rho * cosPhi);
    *z = D_80025C2C->sinF(phi) * rho;
}
f32 func_misc_00A7C(f32 a) {
    f32 c;
    f32 s;

    s = D_80025C2C->sinF(a);
    return s / D_80025C2C->cosF(a);
}

// arctangent: Pilotwings 64 uvAtan2F (kernel math.c) after the sine and cosine are formed from t,
// with its reuse of `tmp` for the quotient (the second `* tmp` reads the variable, the first
// `(s / c)` the common subexpression) and its dead `tmp = 0;`
f32 func_misc_00AD0(f32 t) {
    s32 flag;
    f32 ret;
    f32 s;
    f32 c;
    f32 tmp;
    f32 absdiff;

    if (t == 0.0f) {
        return 0.0f;
    }
    c = D_80025C2C->sqrtF(1.0f / (t * t + 1.0f));
    s = (0.0f < t) ? t * c : -t * c;
    flag = 0;
    if (c < s) {
        tmp = c;
        c = s;
        s = tmp;
        flag = 1;
    }
    tmp = (s / c);
    absdiff = FABS(s - c);
    ret = (0.7853982f * (s / c)) + (0.309f * absdiff * tmp);

    tmp = 0;
    if (flag) {
        ret = 1.5707963f - ret;
    }
    if (t >= 0.0f) {
        return ret;
    } else {
        return -ret;
    }
}

f32 func_misc_00BF0(f32 x) {
    if (x == 0.0f) {
        return 1.5707963f;
    }
    if (x < -1.0f) {
        x = -1.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    return D_80025C2C->atan2F(D_80025C2C->sqrtF(1.f - x * x), x);
}
void func_misc_00CA8(Mtx4F *m, f32 a, f32 b, f32 c) {
    f32 sinC;
    f32 cosC;
    f32 sinB;
    f32 cosB;
    f32 sinA;
    f32 cosA;

    sinC = D_80025C2C->sinF(c);
    cosC = D_80025C2C->cosF(c);
    sinB = D_80025C2C->sinF(b);
    cosB = D_80025C2C->cosF(b);
    sinA = D_80025C2C->sinF(a);
    cosA = D_80025C2C->cosF(a);
    m->m[0][0] = cosC * cosA - sinC * (sinB * sinA);
    m->m[0][1] = cosC * sinA + sinC * (sinB * cosA);
    m->m[0][2] = -sinC * cosB;
    m->m[0][3] = 0.0f;
    m->m[1][0] = -cosB * sinA;
    m->m[1][1] = cosB * cosA;
    m->m[1][2] = sinB;
    m->m[1][3] = 0.0f;
    m->m[2][0] = sinC * cosA + cosC * (sinB * sinA);
    m->m[2][1] = sinC * sinA - cosC * (sinB * cosA);
    m->m[2][2] = cosC * cosB;
    m->m[2][3] = 0.0f;
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = 0.0f;
    m->m[3][3] = 1.0f;
}
void func_misc_00E38(Mtx4F *m, f32 *tx, f32 *ty, f32 *tz, f32 *rz, f32 *rx, f32 *ry) {
    f32 b;
    f32 a;
    f32 s;
    f32 len;

    s = m->m[1][2];
    len = D_80025C2C->sqrtF(SQ(m->m[1][0]) + SQ(m->m[1][1]));
    if (FABS(len) < 0.001f) {
        if (s < 0.00f) {
            *rx = -1.5707963f;
        } else {
            *rx = 1.5707963f;
        }
        *rz = 0.00f;
        *ry = 0.00f;
    } else {
        *rx = D_80025C2C->atan2F(s, len);
        b = m->m[1][1] / len;
        a = -m->m[1][0] / len;
        *rz = D_80025C2C->atan2F(a, b);
        b = m->m[2][2] / len;
        a = -m->m[0][2] / len;
        *ry = D_80025C2C->atan2F(a, b);
    }
    *tx = m->m[3][0];
    *ty = m->m[3][1];
    *tz = m->m[3][2];
}
void func_misc_00FB8(f32 tx, f32 ty, f32 tz, f32 rz, f32 rx, f32 ry, Mtx4F *m) {
    D_80025BFC->identity(m);
    D_80025BFC->rotateAxis(m, rz, 'z');
    D_80025BFC->rotateAxis(m, rx, 'x');
    D_80025BFC->rotateAxis(m, ry, 'y');
    m->m[3][0] = tx;
    m->m[3][1] = ty;
    m->m[3][2] = tz;
}
void func_misc_01078(void) {
    *(s32 *)NULL = 0;
}
void func_misc_01080(f32 h, f32 s, f32 v, f32 *r, f32 *g, f32 *b) {
    s32 i;
    f32 f;

    if (s <= 0.0001f) {
        *r = v;
        *g = v;
        *b = v;
        return;
    }
    if (h < 0.0f) {
        h += 1.0f;
    }
    if (h == 1.0f) {
        h = 0;
    }

    h *= 6.0f;
    i = (s32)h;
    f = h - i;

    switch (i) {
        case 0:
            *r = v;
            *g = (1.0f - (s * (1.0f - f))) * v;
            *b = (1.0f - s) * v;
            break;
        case 1:
            *r = (1.0f - (s * f)) * v;
            *g = v;
            *b = (1.0f - s) * v;
            break;
        case 2:
            *r = (1.0f - s) * v;
            *g = v;
            *b = (1.0f - (s * (1.0f - f))) * v;
            break;
        case 3:
            *r = (1.0f - s) * v;
            *g = (1.0f - (s * f)) * v;
            *b = v;
            break;
        case 4:
            *r = (1.0f - (s * (1.0f - f))) * v;
            *g = (1.0f - s) * v;
            *b = v;
            break;
        case 5:
            *r = v;
            *g = (1.0f - s) * v;
            *b = (1.0f - (s * f)) * v;
            break;
        default:
            break;
    }
}
s32 func_misc_012A4(s32 cur, s32 prev, s32 mask) {
    if ((prev & mask) && !(cur & mask)) {
        return 1;
    }
    if (!(prev & mask) && (cur & mask)) {
        return -1;
    }
    return 0;
}
void func_misc_012E4(Mtx4F *out, Mtx4F *a, Mtx4F *b, f32 t) {
    f32 u;
    f32 x;
    f32 y;
    f32 z;
    Vec4F q;
    Vec4F qa;
    Vec4F qb;

    u = 1.0 - t;
    x = u * a->m[3][0] + b->m[3][0] * t;
    y = u * a->m[3][1] + b->m[3][1] * t;
    z = u * a->m[3][2] + b->m[3][2] * t;
    D_80025C5C->fromMtx(&qa, a);
    D_80025C5C->fromMtx(&qb, b);
    D_80025C5C->slerp(&q, &qa, &qb, t);
    D_80025BFC->fromQuat(out, q.x, q.y, q.z, q.w);
    out->m[0][3] = 0.0f;
    out->m[1][3] = 0.0f;
    out->m[2][3] = 0.0f;
    out->m[3][0] = x;
    out->m[3][1] = y;
    out->m[3][2] = z;
    out->m[3][3] = 1.0f;
}
f32 func_misc_0142C(f32 x, f32 max, f32 min) {
    if (max < x) {
        return max;
    }
    if (x < min) {
        return min;
    }
    return x;
}
f32 func_misc_0146C(f32 deg) {
    f32 a = deg;

    while (a > 180.0f) {
        a -= 360.0f;
    }
    while (a < -180.0f) {
        a += 360.0f;
    }
    if (a > 90.0f) {
        return 180.0f - a;
    }
    if (a < -90.0f) {
        return -180.0f - a;
    }
    return a;
}
f32 func_misc_01528(f32 deg) {
    f32 a = deg;

    while (a > 180.0f) {
        a -= 360.0f;
    }
    while (a < -180.0f) {
        a += 360.0f;
    }
    return a;
}
f32 func_misc_015A0(f32 rad) {
    f32 a = rad;

    while (a > 3.1415927f) {
        a -= 6.2831855f;
    }
    while (a < -3.1415927f) {
        a += 6.2831855f;
    }
    return a;
}
f32 func_misc_01614(f32 rad) {
    f32 a = rad;

    while (a > 3.1415927f) {
        a -= 6.2831855f;
    }
    while (a < -3.1415927f) {
        a += 6.2831855f;
    }
    if (a > 1.5707964f) {
        return 3.1415927f - a;
    }
    if (a < -1.5707964f) {
        return -3.1415927f - a;
    }
    return a;
}
f32 func_misc_016CC(f32 y, f32 x) {
    f32 inv;

    if (FABS(x) < 0.000001f && FABS(y) < 0.000001f) {
        return 0;
    }
    inv = 1.0f / D_80025C2C->sqrtF(x * x + y * y);
    return D_80025C2C->atan2F(y * inv, x * inv);
}
f32 func_misc_017A8(Vec2F *v) {
    return v->y * v->y + v->x * v->x;
}
f32 func_misc_017C4(Vec2F *v) {
    return D_80025C2C->sqrtF(func_misc_017A8(v));
}
void func_misc_017FC(Vec2F *vd, Vec2F *va) {
    f32 len;
    f32 inv;

    len = func_misc_017C4(va);
    if (len < 1e-9f) {
        vd->x = 0.0f;
        vd->y = 0.0f;
        return;
    }
    inv = 1.0f / len;
    vd->x = va->x * inv;
    vd->y = va->y * inv;
}
void func_misc_0187C(Vec2F *vd, Vec2F *va, f32 s, Vec2F *vb) {
    vd->x = vb->x * s + va->x;
    vd->y = vb->y * s + va->y;
}
f32 func_misc_018AC(Vec2F *a, Vec2F *b) {
    return b->y * a->y + a->x * b->x;
}
void func_misc_018D0(Vec2F *vd, Vec2F *va, Vec2F *vb) {
    vd->x = vb->x + va->x;
    vd->y = vb->y + va->y;
}
void func_misc_018F4(Vec2F *vd, Vec2F *va, Vec2F *vb) {
    vd->x = va->x - vb->x;
    vd->y = va->y - vb->y;
}
void func_misc_01918(Vec2F *vd, f32 s, Vec2F *va) {
    vd->x = va->x * s;
    vd->y = va->y * s;
}
void func_misc_01938(Vec2F *v, Mtx4F *m) {
    f32 y;
    f32 x;

    x = v->x;
    y = v->y;
    v->x = x * m->m[0][0] + y * m->m[1][0];
    v->y = x * m->m[0][1] + y * m->m[1][1];
}
void func_misc_0197C(Vec2F *vd, Vec2F *va) {
    vd->x = va->x;
    vd->y = va->y;
}
void func_misc_01990(Vec2F *out, Vec2F *v, Vec2F *n, f32 k) {
    Vec2F t;

    func_misc_01918(&t, func_misc_018AC(v, n) * (1.0f + k), v);
    func_misc_018F4(out, n, &t);
}
// Segment (x0,y0)-(x1,y1) against segment (x2,y2)-(x3,y3): bounding-box rejection, the crossing
// point from the two slope-intercept lines (2140143616.0f marks a vertical line), the second segment's
// normal facing the first one's start, and the clamped parameter along the first segment.
// The twenty locals reproduce the ROM's frame (pad0/pad1 are two unused words); the dead block
// numbers `y1 - y0` before `x1 - x0` (their spill slots follow that order); the crossing point
// is computed before the zero test of its denominator, the clamp after the if/else.
s32 func_misc_019FC(f32 x0, f32 y0, f32 x1, f32 y1, f32 x2, f32 y2, f32 x3, f32 y3, f32 *t, Vec3F *n) {
    f32 minx;
    f32 miny;
    f32 maxx;
    f32 maxy;
    f32 m1;
    f32 m2;
    f32 dy2;
    f32 dx2;
    f32 pad0;
    f32 pad1;
    f32 b1;
    f32 b2;
    f32 len;
    f32 d;
    f32 u;
    f32 px;
    f32 py;
    f32 num;
    f32 r;

    minx = maxx = x0;
    miny = maxy = y0;
    if (x1 < x0) {
        minx = x1;
    } else {
        maxx = x1;
    }
    if (y1 < y0) {
        miny = y1;
    } else {
        maxy = y1;
    }
    if ((y2 < miny && y3 < miny) || (maxy < y2 && maxy < y3) || (x2 < minx && x3 < minx) ||
        (maxx < x2 && maxx < x3)) {
        return 0;
    }
    {
        f32 g;
        g = y1 - y0;
    }
    if (x1 - x0 == 0.0) {
        m1 = 2140143616.0f;
    } else {
        m1 = (y1 - y0) / (x1 - x0);
        b1 = y1 - m1 * x1;
    }
    dy2 = y3 - y2;
    dx2 = x3 - x2;
    if (dx2 == 0.0) {
        m2 = 2140143616.0f;
    } else {
        m2 = dy2 / dx2;
        b2 = y3 - m2 * x3;
    }
    if (m1 == 2140143616.0f) {
        px = x0;
        py = m2 * px + b2;
    } else if (m2 == 2140143616.0f) {
        px = x2;
        py = m1 * px + b1;
    } else {
        px = (b1 - b2) / (m2 - m1);
        py = m1 * px + b1;
    }
    if (py < miny || maxy < py || px < minx || maxx < px) {
        return 0;
    }
    len = D_80025C2C->sqrtF(dy2 * dy2 + dx2 * dx2);
    if ((y0 - y2) * dx2 < (x0 - x2) * dy2) {
        n->x = dy2 / len;
        n->y = -dx2 / len;
        n->z = 0.0f;
    } else {
        n->x = -dy2 / len;
        n->y = dx2 / len;
        n->z = 0.0f;
    }
    num = (px - x0) * n->x + (py - y0) * n->y;
    d = (x1 - x0) * n->x + (y1 - y0) * n->y;
    if (d != 0.0) {
        u = num / d;
        r = u;
    } else {
        return 0;
    }
    if (u < 0.0f) {
        r = 0.0f;
    } else if (u > 1.0f) {
        r = 1.0f;
    }
    *t = r;
    return 1;
}
void func_misc_01E14(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = vb->x + va->x;
    vd->y = vb->y + va->y;
    vd->z = vb->z + va->z;
}
void func_misc_01E48(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x - vb->x;
    vd->y = va->y - vb->y;
    vd->z = va->z - vb->z;
}
void func_misc_01E7C(Vec3F *vd, f32 s, Vec3F *va) {
    vd->x = va->x * s;
    vd->y = va->y * s;
    vd->z = va->z * s;
}
void func_misc_01EA8(Vec3F *v, Mtx4F *m) {
    f32 x;
    f32 y;
    f32 z;

    x = v->x;
    y = v->y;
    z = v->z;
    v->x = x * m->m[0][0] + y * m->m[1][0] + z * m->m[2][0];
    v->y = x * m->m[0][1] + y * m->m[1][1] + z * m->m[2][1];
    v->z = x * m->m[0][2] + y * m->m[1][2] + z * m->m[2][2];
}
void func_misc_01F2C(Vec3F *vd, Vec3F *vs) {
    vd->x = vs->x;
    vd->y = vs->y;
    vd->z = vs->z;
}
void func_misc_01F48(Vec4F *vd, Vec4F *va, f32 s, Vec4F *vb) {
    vd->x = vb->x * s + va->x;
    vd->y = vb->y * s + va->y;
    vd->z = vb->z * s + va->z;
    vd->w = vb->w * s + va->w;
}
void func_misc_01FA0(f32 a, f32 b, f32 c, Vec4F *q) {
    f32 sa;
    f32 cb;
    f32 ca;
    f32 cc;
    f32 sb;
    f32 sc;
    f32 cbcc;
    f32 sbsc;
    f32 cbsc;
    f32 sbcc;
    s32 pad;

    sa = D_80025C2C->sinF((a + 1.5707963f) * 0.5f);
    ca = D_80025C2C->cosF((a + 1.5707963f) * 0.5f);
    sb = D_80025C2C->sinF(-b * 0.5f);
    cb = D_80025C2C->cosF(-b * 0.5f);
    sc = D_80025C2C->sinF((c - 3.1415927f) * 0.5f);
    cc = D_80025C2C->cosF((c - 3.1415927f) * 0.5f);
    sbsc = sb * sc;
    sbcc = sb * cc;
    cbcc = cb * cc;
    cbsc = cb * sc;
    q->x = ca * cbcc + sa * sbsc;
    q->y = ca * cbsc - sa * sbcc;
    q->z = ca * sbcc + sa * cbsc;
    q->w = -ca * sbsc + sa * cbcc;
}
void func_misc_0213C(Mtx4F *m, f32 a, f32 b, f32 c) {
    f32 sa;
    f32 ca;
    f32 cb;
    f32 sb;
    f32 cc;
    f32 sc;
    f32 t1;
    f32 t2;

    if (a == 0.0f) {
        ca = 1.0f;
        sa = 0.0f;
    } else {
        sa = D_80025C2C->sinF(a);
        ca = D_80025C2C->cosF(a);
    }
    if (b == 0.0f) {
        cb = 1.0f;
        sb = 0.0f;
    } else {
        sb = D_80025C2C->sinF(b);
        cb = D_80025C2C->cosF(b);
    }
    if (c == 0.0f) {
        cc = 1.0f;
        sc = 0.0f;
        t1 = 0.0f;
        t2 = sb;
    } else {
        sc = D_80025C2C->sinF(c);
        cc = D_80025C2C->cosF(c);
        t1 = sc * sb;
        t2 = cc * sb;
    }
    m->m[0][0] = cc * ca - t1 * sa;
    m->m[1][0] = -cb * sa;
    m->m[2][0] = sc * ca + t2 * sa;
    m->m[3][0] = 0.0f;
    m->m[0][1] = cc * sa + t1 * ca;
    m->m[1][1] = cb * ca;
    m->m[2][1] = sc * sa - t2 * ca;
    m->m[3][1] = 0.0f;
    m->m[0][2] = -sc * cb;
    m->m[1][2] = sb;
    m->m[2][2] = cc * cb;
    m->m[3][2] = 0.0f;
    m->m[0][3] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[2][3] = 0.0f;
    m->m[3][3] = 1.0f;
}
void func_misc_0234C(Vec4F *q, Mtx4F *m) {
    static s32 D_misc_D00004 = 0;
    static Mtx4F D_misc_B00008;
    f32 xx;
    f32 yy;
    f32 zz;
    f32 ww;
    f32 xw;
    f32 xy;
    f32 yz;
    f32 yw;
    f32 xz;
    f32 zw;

    if (D_misc_D00004 == 0) {
        D_misc_D00004 = 1;
        func_misc_0213C(&D_misc_B00008, -1.5707964f, 0.0f, 3.1415927f);
    }
    xx = q->x * q->x;
    yy = q->y * q->y;
    zz = q->z * q->z;
    ww = q->w * q->w;
    xy = q->y * q->x;
    xz = q->z * q->x;
    xw = q->w * q->x;
    yz = q->z * q->y;
    yw = q->w * q->y;
    zw = q->w * q->z;
    m->m[0][0] = xx + yy - zz - ww;
    m->m[0][1] = 2.0f * (yz + xw);
    m->m[0][2] = 2.0f * (yw - xz);
    m->m[0][3] = 0.0f;
    m->m[1][0] = 2.0f * (yz - xw);
    m->m[1][1] = xx - yy + zz - ww;
    m->m[1][2] = 2.0f * (zw + xy);
    m->m[1][3] = 0.0f;
    m->m[2][0] = 2.0f * (xz + yw);
    m->m[2][1] = 2.0f * (zw - xy);
    m->m[2][2] = xx - yy - zz + ww;
    m->m[2][3] = 0.0f;
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = 0.0f;
    m->m[3][3] = 1.0f;
    D_80025BFC->unk20(m, m, &D_misc_B00008);
}
void func_misc_02528(Vec4F *out, Vec4F *q, f32 wx, f32 wy, f32 wz, f32 dt) {
    f32 k;

    k = (1.0f - (q->w * q->w + (q->x * q->x + q->y * q->y + q->z * q->z))) * (0.99f / dt);
    out->x = q->x * k + -0.5f * (q->y * wz + q->z * wy + q->w * wx);
    out->y = q->y * k + 0.5f * (q->x * wz - q->w * wy + q->z * wx);
    out->z = q->z * k + 0.5f * (q->w * wz + q->x * wy - q->y * wx);
    out->w = q->w * k + 0.5f * (-q->z * wz + q->y * wy + q->x * wx);
}
void func_misc_02698(Mtx4F *m, f32 *rz, f32 *rx, f32 *ry) {
    *rz = func_misc_016CC(-m->m[1][0], m->m[1][1]);
    *rx = func_misc_016CC(m->m[1][2], D_80025C2C->sqrtF(SQ(m->m[1][0]) + SQ(m->m[1][1])));
    *ry = func_misc_016CC(-m->m[0][2], m->m[2][2]);
}
// The dead block `{ f32 g; g = by; }` makes the optimiser number `by` before `dx` at no code
// cost (its colour, f18, follows that order), and the folding term `*(s32 *)len * 0` (a pointer
// load in the right-hand side) stops the optimiser forwarding the conversion into the uses, so
// `by` stays a variable spilled to its own home; `dx` is still computed first, as in the ROM.
f32 func_misc_02730(f32 px, f32 py, f32 ax, f32 ay, f32 bx, s32 iby, f32 *len, f32 *t, f32 *dist) {
    f32 u;
    f32 lenSq;
    f32 dx;
    f32 by;
    f32 dy;

    { f32 g; g = by; }
    dx = bx - ax; by = iby + *(s32 *)len * 0; dy = by - ay;
    *len = D_80025C2C->length2D(dx, dy);
    lenSq = *len * *len;
    if (lenSq > 0.000001f) {
        u = ((ay - py) * (ay - by) - (ax - px) * dx) / lenSq;
        *t = ((ay - py) * dx - (ax - px) * dy) / lenSq;
        if (*t * *len > 0.0f) {
            *dist = *t * *len;
        } else {
            *dist = -(*t * *len);
        }
    } else {
        u = 1.0f;
        *t = 1.0f;
        *dist = 1.0f;
    }
    return u;
}
void func_misc_02874(s32 terr, f32 x, f32 y, f32 z, f32 *hi, f32 *lo) {
    s32 count;
    s32 i;
    s32 *list;
    Vec3F n;
    f32 h;

    *hi = -1000000.0f;
    *lo = 1000000.0f;
    count = D_80025C1C->unk28(terr, x, y, &list);
    if (count != 0) {
        i = 0;
        if (count > 0) {
            do {
                D_80025C1C->unk14(terr, list[i], x, y, &h, &n);
                if (h <= z) {
                    if (*hi < h) {
                        *hi = h;
                    } else if (h < *lo) {
                        *lo = h;
                    }
                }
                i++;
            } while (i != count);
        }
    }
}
void func_misc_029DC(s32 idx, char *name, f32 value) {
    f32 *p;
    void **tex;

    tex = uvFtGetData('UVTX', idx);
    if (tex != NULL) {
        if (name[1] == '1') {
            p = tex[1];
        } else {
            p = tex[2];
        }
        if (p != NULL) {
            if (name[0] == 'u') {
                p[2] = value;
            } else {
                p[3] = value;
            }
        }
    }
}
void func_misc_02A5C(Mtx4F *m, f32 x, f32 y, f32 z, f32 a, f32 b, f32 c) {
    f32 sinC;
    f32 cosC;
    f32 sinB;
    f32 cosB;
    f32 sinA;
    f32 cosA;

    sinC = D_80025C2C->sinF(c);
    cosC = D_80025C2C->cosF(c);
    sinB = D_80025C2C->sinF(b);
    cosB = D_80025C2C->cosF(b);
    sinA = D_80025C2C->sinF(a);
    cosA = D_80025C2C->cosF(a);
    m->m[0][0] = cosC * cosA - sinC * (sinB * sinA);
    m->m[0][1] = cosC * sinA + sinC * (sinB * cosA);
    m->m[0][2] = -sinC * cosB;
    m->m[0][3] = 0.0f;
    m->m[1][0] = -cosB * sinA;
    m->m[1][1] = cosB * cosA;
    m->m[1][2] = sinB;
    m->m[1][3] = 0.0f;
    m->m[2][0] = sinC * cosA + cosC * (sinB * sinA);
    m->m[2][1] = sinC * sinA - cosC * (sinB * cosA);
    m->m[2][2] = cosC * cosB;
    m->m[2][3] = 0.0f;
    m->m[3][0] = x;
    m->m[3][1] = y;
    m->m[3][2] = z;
    m->m[3][3] = 1.0f;
}
void func_misc_02BFC(Vec3F *v, Vec3F *n, f32 k) {
    f32 d;
    f32 s;
    f32 len;
    f32 pad;
    f32 u[3];

    len = D_80025C04->length(v);
    if (len < 0.001f) {
        return;
    }
    D_80025C04->normal((Vec3F *)u, v);
    d = D_80025C04->dot((Vec3F *)u, n);
    if (d > 0.0f) {
        d = -d;
    }
    s = -2.0f * d;
    v->x = s * n->x + u[0];
    v->y = s * n->y + u[1];
    v->z = s * n->z + u[2];
    D_80025C04->normal(v, v);
    k *= len;
    v->x *= k;
    v->y *= k;
    v->z *= k;
}
f32 func_misc_02D48(f32 x) {
    u16 i;
    s32 n;
    f32 f;
    f32 term;
    f32 sum;

    if (x > 0.0f || x < -5.0f) {
        return 1.0f;
    }
    n = x;
    f = x - n;
    term = f;
    sum = 1.0f + f;
    if (!(f < 1e-5 && f > -1e-5)) {
        for (i = 2; i < 9; i++) {
            term *= f / i;
            sum += term;
        }
    }
    switch (n) {
        case 0:
            break;
        case -1:
            sum *= 0.367879f;
            break;
        case -2:
            sum *= 0.135335f;
            break;
        case -3:
            sum *= 0.049787f;
            break;
        case -4:
            sum *= 0.018316f;
            break;
    }
    return sum;
}
void func_misc_02E94(Vec3F *vd, Vec3F *va, Vec3F *vb, f32 t) {
    f32 u;

    u = 1.0f - t;
    vd->x = va->x * u + t * vb->x;
    vd->y = va->y * u + t * vb->y;
    vd->z = va->z * u + t * vb->z;
}

// func_misc_00400 with a step limit; the step is computed into `lim` itself (`lim *= ...`):
// a separate `step` variable leaves the zero of the absolute values uncoloured
f32 func_misc_02EFC(f32 target, f32 cur, f32 rate, f32 maxStep) {
    f32 diff;
    f32 lim;

    diff = target - cur;
    if (FABS(diff) < 0.00001f) {
        return target;
    }
    lim = FABS(diff);
    if (maxStep > 0.00f && maxStep < lim) {
        lim = maxStep;
    }
    lim *= rate * diff * D_80025D70;
    if (FABS(diff) < FABS(lim)) {
        cur = target;
    } else {
        cur += lim;
    }
    return cur;
}

void func_misc_03000(Vec3F *target, Vec3F *cur, f32 rate, f32 maxStep) {
    f32 len;
    f32 newLen;
    f32 scale;

    len = D_80025C04->length(cur);
    if (len != 0.0f) {
        cur->x = func_misc_02EFC(target->x, cur->x, rate, maxStep);
        cur->y = func_misc_02EFC(target->y, cur->y, rate, maxStep);
        cur->z = func_misc_02EFC(target->z, cur->z, rate, maxStep);
        newLen = D_80025C04->length(cur);
        if (newLen != 0.0f) {
            scale = len / newLen;
            cur->x *= scale;
            cur->y *= scale;
            cur->z *= scale;
        }
    }
}

// copies the world matrices of parts first.. of object obj into out (at most max), walking
// the model's part hierarchy with the model matrix stack; returns the number copied
s32 func_misc_03110(Mtx4F *out, s32 obj, s32 first, s32 max) {
    s32 i;
    s32 n;
    s32 prev;
    s32 model;
    s32 pops;
    s32 depth;
    s32 nparts;
    s32 j;
    Mtx4F m;

    model = D_80025BEC->unk18(obj);
    D_80025C10->unk18(model, 4, &nparts, 0);
    D_80025C10->unk34();
    prev = -1;
    n = 0;
    for (i = 0; i < nparts; i++) {
        D_80025C10->unk18(model, 7, i, &depth, 0);
        if (prev >= depth) {
            pops = prev - depth + 1;
        } else {
            pops = 0;
        }
        prev = depth;
        for (j = 0; j < pops; j++) {
            D_80025C10->unk40();
        }
        D_80025BEC->unk28(obj, i, &m);
        D_80025C10->unk3C(&m);
        if (i >= first) {
            if (n >= max) {
                return n;
            }
            // byte-pointer spelling: the destination is computed (into $s0) before the nested
            // call, which plain &out[n] or out + n does not do
            D_80025BFC->copy((Mtx4F *)((u8 *)out + n * sizeof(Mtx4F)), D_80025C10->unk38());
            n++;
        }
    }
    return n;
}
void func_misc_03300(void) {
    uvModuleGet('filr');
}
void func_misc_03324(void) {
    uvModuleRelease('filr');
}
// Segment p0-p1 against the circle (cx, cy, r): the part of the segment inside the circle, as
// a fraction of its length. The 2D form of Pilotwings 64's sphere test (func_80214C64).
// Spellings that decide the match (round 17):
// - `sq = dx;` first: a dead read that numbers dx before the (x0 - cx) expression; at equal
//   priority dx is then coloured first ($f18) and (x0 - cx) is split to its head piece ($f0);
// - `dx = 0.0f;` after b: a dead redefinition of an operand of b, so the reads of b in the
//   same block are not forwarded to b's expression and b itself is coloured ($f16, spilled to
//   its home across the call);
// - the discriminant and the test spell out the squared distance to the centre: with `c` there
//   the discriminant is copied into the call and its store disappears;
// - the flags are cleared after the roots, as in Pilotwings 64: this gives the ROM's stores
//   before the call and its `or v0/v1, zero, zero` around the jalr.
s32 func_misc_03348(f32 x0, f32 y0, f32 x1, f32 y1, f32 cx, f32 cy, f32 r, f32 *out) {
    u8 in0;
    u8 in1;
    f32 dx;
    f32 dy;
    f32 a;
    f32 c;
    f32 b;
    f32 sq;
    f32 disc;
    f32 t0;
    f32 t1;

    sq = dx;
    in0 = 0;
    in1 = 0;
    c = SQ(x0 - cx) + SQ(y0 - cy);
    if (D_80025C2C->sqrtF(c) < r) {
        in0 = 1;
    }
    if (D_80025C2C->sqrtF(SQ(x1 - cx) + SQ(y1 - cy)) < r) {
        in1 = 1;
    }
    if (in0 && in1) {
        *out = 1.0f;
        return 1;
    }
    dx = x1 - x0;
    dy = y1 - y0;
    a = SQ(dx) + SQ(dy);
    if (a == 0.0f) {
        *out = 0.0f;
        return 0;
    }
    b = 2.0f * ((x0 - cx) * dx + dy * (y0 - cy));
    dx = 0.0f;
    disc = SQ(b) - 4.0f * a * (SQ(x0 - cx) + SQ(y0 - cy) - SQ(r));
    if (SQ(b) < 4.0f * a * (SQ(x0 - cx) + SQ(y0 - cy) - SQ(r))) {
        *out = 0.0f;
        return 0;
    }
    sq = D_80025C2C->sqrtF(disc);
    t0 = (-b - sq) / (2.0f * a);
    t1 = (-b + sq) / (2.0f * a);
    in0 = 0;
    in1 = 0;
    if (t0 >= 0.0f && t0 <= 1.0f) {
        in0 = 1;
    }
    if (t1 >= 0.0f && t1 <= 1.0f) {
        in1 = 1;
    }
    if (in0 && in1) {
        if (t1 < t0) {
            *out = t0 - t1;
        } else {
            *out = t1 - t0;
        }
        return 1;
    }
    if (in0) {
        *out = 1.0f - t0;
        return 1;
    }
    if (in1) {
        *out = t1;
        return 1;
    }
    *out = 0.0f;
    return 0;
}
void func_misc_03650(char *name, s32 timer, s32 y) {
    f64 t;
    char buf[132];

    uvTimerGet(timer, 3, &t, 0);
    sprintf(buf, "%13.13s %5.2f", name, (f32)(t * 1000.0));
    D_80025C00->set(3);
    D_80025C00->color(255, 0, 0, 255);
    D_80025C00->scale(1.0, 1.0);
    D_80025C00->printStr(160, y, buf);
    D_80025C00->genDlist();
}
f32 func_misc_03748(Sphere *s, Vec3F *a, Vec3F *b) {
    Vec3F da;
    Vec3F db;
    f32 dotB;
    f32 dotA;
    s32 signA;
    s32 signB;

    D_80025C04->sub(&da, &s->center, a);
    if (SQ(s->radius) < D_80025C04->lengthSq(&da)) {
        return 0.0f;
    }
    D_80025C04->sub(&db, &s->center, b);
    dotA = D_80025C04->dot(&s->normal, &da);
    dotB = D_80025C04->dot(&s->normal, &db);
    signA = (dotA >= 0.00f) ? 1 : -1;
    signB = (dotB >= 0.00f) ? 1 : -1;
    if (signB == signA) {
        return 0;
    }
    if (dotA < 0.0f && s->oneSided == 0) {
        return 0.0f;
    }
    signB = (dotA >= 0.00f) ? 1 : -1;
    return signB * (dotB / (dotA - dotB));
}
s32 func_misc_038D8(s32 parent, char *name, s16 flags, f32 min, f32 max, void *value, UguiSlider **out) {
    s32 win;
    UguiSlider *slider;
    f32 v;

    win = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(win, name);
    D_80025C64->unkA8(parent, win);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, flags);
    if (value != NULL) {
        if (slider->flags & 2) {
            v = *(s32 *)value;
        } else {
            v = *(f32 *)value;
        }
    } else {
        v = 0.0f;
    }
    D_80025C64->unkD4(slider, min, max, v, value);
    D_80025C64->unkC4(slider, name);
    D_80025C64->unk60(win, slider);
    if (out != NULL) {
        *out = slider;
    }
    return win;
}
s32 func_misc_03A5C(s32 parent, char *name, s32 arg2, s32 arg3, UguiListEntry *list, f32 *value, void **out) {
    s32 win;
    void *w;
    f32 v;

    if (value != NULL) {
        v = *value;
    } else {
        v = 0.0f;
    }
    win = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(win, name);
    D_80025C64->unkA8(parent, win);
    w = D_80025C64->unkF4(D_80025C64->unkEC());
    D_80025C64->unk68(win, w);
    D_80025C64->unkFC(w, arg3, arg2);
    D_80025C64->unk114(w, 1, 0, 0);
    D_80025C64->unk100(w, list, list[0].value, list[list[0].count - 1].value, v, value);
    if (out != NULL) {
        *out = w;
    }
    return win;
}
s32 func_misc_03BEC(s32 parent, char *name, s32 arg2) {
    s32 win;

    win = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(win, name);
    D_80025C64->unkA8(parent, win);
    D_80025C64->unk5C(win, 3, arg2);
    return win;
}
f32 func_misc_03CA4(Vec3F *a, Vec3F *b) {
    return func_misc_00BF0(D_80025C04->dot(a, b));
}
f32 func_misc_03CD8(f32 x) {
    if (x == 0.0f) {
        return 0.0f;
    }
    if (x < -1.0f) {
        x = -1.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    return D_80025C2C->atan2F(x, D_80025C2C->sqrtF(1.f - x * x));
}
// sets one pixel of a packed bitmap (two 4-bit pixels per byte, `pitch` bytes per row): the
// byte index first, then the nibble chosen by the parity of x
#define PLOT4(buf, x, y, color)                                     \
    {                                                               \
        idx = (y) * pitch + ((x) >> 1);                             \
        if ((x) & 1) {                                              \
            (buf)[idx] = ((buf)[idx] & 0xF0) | ((color) & 0xF);     \
        } else {                                                    \
            (buf)[idx] = ((buf)[idx] & 0xF) | ((color) & 0xF0);     \
        }                                                           \
    }

// Bresenham line from (x0, y0) to (x1, y1), both ends clamped to the w x h bitmap; returns 0 when
// the line lies wholly outside it. pitch is computed first, the two step signs are set together
// before the y0 clamp, and the minor-axis error step is cast to s16 (all three decide
// registers).
s32 func_misc_03D8C(u8 *buf, u8 color, s16 x0, s16 y0, s16 x1, s16 y1, s16 w, s16 h) {
    s16 maxX;
    s16 maxY;
    s16 dx;
    s16 dy;
    s16 adx;
    s16 ady;
    s32 sx;
    s32 sy;
    s16 err;
    s16 inc;
    s16 pitch;
    s16 idx;

    pitch = w >> 1;
    maxX = w - 1;
    maxY = h - 1;
    if ((x0 < 0 && x1 < 0) || (x0 > maxX && x1 > maxX)) {
        return 0;
    }
    if ((y0 < 0 && y1 < 0) || (y0 > maxY && y1 > maxY)) {
        return 0;
    }
    if (x0 < 0) {
        x0 = 0;
    } else if (x0 > maxX) {
        x0 = maxX;
    }
    sy = 1;
    sx = 1;
    if (y0 < 0) {
        y0 = 0;
    } else if (y0 > maxY) {
        y0 = maxY;
    }
    if (x1 < 0) {
        x1 = 0;
    } else if (x1 > maxX) {
        x1 = maxX;
    }
    if (y1 < 0) {
        y1 = 0;
    } else if (y1 > maxY) {
        y1 = maxY;
    }
    dx = x1 - x0;
    dy = y1 - y0;
    adx = dx;
    ady = dy;
    if (dx < 0) {
        sx = -1;
        adx = -dx;
    }
    if (dy < 0) {
        sy = -1;
        ady = -dy;
    }
    PLOT4(buf, x0, y0, color);
    if (adx < ady) {
        err = adx * 2 - ady;
        inc = (adx - ady) * 2;
        while (ady--) {
            y0 += sy;
            if (err > 0) {
                x0 += sx;
                err += inc;
            } else {
                err += (s16)(adx * 2);
            }
            PLOT4(buf, x0, y0, color);
        }
    } else {
        err = ady * 2 - adx;
        inc = (ady - adx) * 2;
        while (adx--) {
            x0 += sx;
            if (err > 0) {
                y0 += sy;
                err += inc;
            } else {
                err += (s16)(ady * 2);
            }
            PLOT4(buf, x0, y0, color);
        }
    }
    return 1;
}

void func_misc_041A8(u32 seed) {
    D_misc_D00000 = seed;
}
f32 func_misc_041B4(void) {
    u32 val;

    D_misc_D00000 = (D_misc_D00000 * 1103515245) + 12345;
    val = (D_misc_D00000 >> 16) & 0x7FFF;
    return (f32)val / 0x7FFF;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(MiscInterface *);
} D_misc_D00008 = { 0x124, 0, func_misc_00000 };

// uvfvec_rom.o: engine float vector module (FVEC)
// uvVec3Dot, uvVec3Copy, uvVec3ScalarProj, uvVec3Cross, uvVec3Add, uvVec3Mul, uvVec3Normal and
// uvVec2Dot are unchanged from Pilotwings 64's src/kernel/vector.c (Pilotwings64Decomp, MIT;
// see docs/THIRD_PARTY.md), except that the square root goes through the MATH interface.
#include "common.h"
#include "macros.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

// MATH module interface (uvmath_rom.o), as far as this module uses it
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

extern void func_800019A8(void *iface);
extern MathInterface *func_80003520(s32 tag);
extern void func_80003760(s32 tag);

static MathInterface *D_FVEC_B00000;

#define uvSqrtF(x) (D_FVEC_B00000->sqrtF(x))

void func_FVEC_001C0(void);
void func_FVEC_001E4(Vec3F *v, f32 x, f32 y, f32 z);
s32 uvVec3Normal(Vec3F *vd, Vec3F *va);
f32 func_FVEC_002B4(Vec3F *v);
f32 func_FVEC_002EC(Vec3F *v);
f32 func_FVEC_00314(Vec3F *a, Vec3F *b);
f32 uvVec3Dot(Vec3F *v0, Vec3F *v1);
void uvVec3Copy(Vec3F *vdst, Vec3F *vsrc);
f32 uvVec3ScalarProj(Vec3F *v0, Vec3F *v1);
void uvVec3Cross(Vec3F *vd, Vec3F *va, Vec3F *vb);
void uvVec3Add(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_FVEC_00480(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_FVEC_004B4(Vec3F *vd, Vec3F *va, f32 s, Vec3F *vb);
void func_FVEC_004F8(Vec3F *vd, Vec3F *va, Vec3F *vb);
void uvVec3Mul(Vec3F *vd, Vec3F *va, f32 sb);
void func_FVEC_00558(f32 *yaw, f32 *pitch, Vec3F *v);
void func_FVEC_005D4(Vec3F *v, f32 yaw, f32 pitch);
s32 func_FVEC_0082C(Vec3F *v);
void func_FVEC_00890(Vec3F *vd, Vec3F *va);
void func_FVEC_008B8(Vec3F *v, f32 x, f32 y);
s32 func_FVEC_008CC(Vec3F *vd, Vec3F *va);
f32 func_FVEC_0094C(Vec3F *v);
f32 func_FVEC_00984(Vec3F *v);
f32 uvVec2Dot(Vec3F *v0, Vec3F *v1);
void func_FVEC_009C4(Vec3F *vdst, Vec3F *vsrc);
f32 func_FVEC_009D8(Vec3F *v0, Vec3F *v1);
void func_FVEC_00A20(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_FVEC_00A44(Vec3F *vd, Vec3F *va, f32 s, Vec3F *vb);
void func_FVEC_00A74(Vec3F *vd, Vec3F *va, Vec3F *vb);
void func_FVEC_00A98(Vec3F *vd, Vec3F *va, f32 sb);
s32 func_FVEC_00AB8(Vec3F *v);
void func_FVEC_00B04(Vec3F *vd, Vec3F *va);
void func_FVEC_00B20(Vec3F *vd, Vec3F *va, Vec3F *vb, f32 k);

// interface table the loader allocates in front of the module (COMM header size 0x90)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(Vec3F *, f32, f32, f32);
    s32 (*vec3Normal)(Vec3F *, Vec3F *);
    f32 (*unk0C)(Vec3F *);
    f32 (*unk10)(Vec3F *);
    f32 (*unk14)(Vec3F *, Vec3F *);
    f32 (*vec3Dot)(Vec3F *, Vec3F *);
    void (*vec3Copy)(Vec3F *, Vec3F *);
    f32 (*vec3ScalarProj)(Vec3F *, Vec3F *);
    void (*vec3Cross)(Vec3F *, Vec3F *, Vec3F *);
    void (*vec3Add)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk2C)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk30)(Vec3F *, Vec3F *, f32, Vec3F *);
    void (*unk34)(Vec3F *, Vec3F *, Vec3F *);
    void (*vec3Mul)(Vec3F *, Vec3F *, f32);
    void (*unk3C)(f32 *, f32 *, Vec3F *);
    void (*unk40)(Vec3F *, f32, f32);
    s32 (*unk44)(Vec3F *);
    void (*unk48)(Vec3F *, Vec3F *);
    void (*unk4C)(Vec3F *, f32, f32);
    s32 (*unk50)(Vec3F *, Vec3F *);
    f32 (*unk54)(Vec3F *);
    f32 (*unk58)(Vec3F *);
    f32 (*vec2Dot)(Vec3F *, Vec3F *);
    void (*unk60)(Vec3F *, Vec3F *);
    f32 (*unk64)(Vec3F *, Vec3F *);
    void (*unk68)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk6C)(Vec3F *, Vec3F *, f32, Vec3F *);
    void (*unk70)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk74)(Vec3F *, Vec3F *, f32);
    s32 (*unk78)(Vec3F *);
    void (*unk7C)(Vec3F *, Vec3F *);
    void (*unk80)(Vec3F *, Vec3F *, Vec3F *, f32);
} FvecInterface;

void func_FVEC_00000(FvecInterface *iface) {
    func_800019A8(iface);
    iface->unk04 = func_FVEC_001E4;
    iface->vec3Normal = uvVec3Normal;
    iface->unk0C = func_FVEC_002B4;
    iface->unk10 = func_FVEC_002EC;
    iface->unk14 = func_FVEC_00314;
    iface->vec3Dot = uvVec3Dot;
    iface->vec3Copy = uvVec3Copy;
    iface->vec3ScalarProj = uvVec3ScalarProj;
    iface->vec3Cross = uvVec3Cross;
    iface->unk00 = func_FVEC_001C0;
    iface->vec3Add = uvVec3Add;
    iface->unk50 = func_FVEC_008CC;
    iface->unk2C = func_FVEC_00480;
    iface->unk78 = func_FVEC_00AB8;
    iface->unk54 = func_FVEC_0094C;
    iface->unk30 = func_FVEC_004B4;
    iface->unk7C = func_FVEC_00B04;
    iface->unk58 = func_FVEC_00984;
    iface->unk34 = func_FVEC_004F8;
    iface->unk80 = func_FVEC_00B20;
    iface->vec2Dot = uvVec2Dot;
    iface->vec3Mul = uvVec3Mul;
    iface->unk60 = func_FVEC_009C4;
    iface->unk3C = func_FVEC_00558;
    iface->unk64 = func_FVEC_009D8;
    iface->unk40 = func_FVEC_005D4;
    iface->unk68 = func_FVEC_00A20;
    iface->unk44 = func_FVEC_0082C;
    iface->unk6C = func_FVEC_00A44;
    iface->unk48 = func_FVEC_00890;
    iface->unk70 = func_FVEC_00A74;
    iface->unk4C = func_FVEC_008B8;
    iface->unk74 = func_FVEC_00A98;
    // IDO's instruction scheduler breaks priority ties by source line number (MEASURED with
    // probes); the ROM places the tag's lui ahead of the last store group's addiu instructions,
    // so the import carries an earlier line than those stores (INFERRED: a generated wrapper
    // with line directives).
#line 106
    D_FVEC_B00000 = func_80003520('MATH');
#line 147
}

void func_FVEC_001C0(void) {
    func_80003760('MATH');
}

void func_FVEC_001E4(Vec3F *v, f32 x, f32 y, f32 z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

s32 uvVec3Normal(Vec3F *vd, Vec3F *va) {
    f32 ax = va->x, ay = va->y, az = va->z;
    f32 len, len_inv;

    len = uvSqrtF(SQ(ax) + SQ(ay) + SQ(az));
    if (len == 0.0f) {
        return 0;
    }
    len_inv = 1.0f / len;
    vd->x = ax * len_inv;
    vd->y = ay * len_inv;
    vd->z = az * len_inv;
    return 1;
}

f32 func_FVEC_002B4(Vec3F *v) {
    return uvSqrtF(func_FVEC_002EC(v));
}

f32 func_FVEC_002EC(Vec3F *v) {
    return SQ(v->x) + SQ(v->y) + SQ(v->z);
}

f32 func_FVEC_00314(Vec3F *a, Vec3F *b) {
    Vec3F d;

    func_FVEC_004F8(&d, a, b);
    return uvSqrtF(func_FVEC_002EC(&d));
}

f32 uvVec3Dot(Vec3F *v0, Vec3F *v1) {
    return (v0->x * v1->x) + (v0->y * v1->y) + (v0->z * v1->z);
}

void uvVec3Copy(Vec3F *vdst, Vec3F *vsrc) {
    vdst->x = vsrc->x;
    vdst->y = vsrc->y;
    vdst->z = vsrc->z;
}

f32 uvVec3ScalarProj(Vec3F *v0, Vec3F *v1) {
    f32 len;
    f32 dot;

    dot = uvVec3Dot(v0, v1);
    len = func_FVEC_002B4(v0);
    return dot / (func_FVEC_002B4(v1) * len);
}

void uvVec3Cross(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    f32 ax = va->x, ay = va->y, az = va->z;
    f32 bx = vb->x, by = vb->y, bz = vb->z;

    vd->x = ((ay * bz) - (az * by));
    vd->y = -((ax * bz) - (az * bx));
    vd->z = ((ax * by) - (ay * bx));
}

void uvVec3Add(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x + vb->x;
    vd->y = va->y + vb->y;
    vd->z = va->z + vb->z;
}

void func_FVEC_00480(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x * vb->x;
    vd->y = va->y * vb->y;
    vd->z = va->z * vb->z;
}

void func_FVEC_004B4(Vec3F *vd, Vec3F *va, f32 s, Vec3F *vb) {
    vd->x = va->x + (s * vb->x);
    vd->y = va->y + (s * vb->y);
    vd->z = va->z + (s * vb->z);
}

void func_FVEC_004F8(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x - vb->x;
    vd->y = va->y - vb->y;
    vd->z = va->z - vb->z;
}

void uvVec3Mul(Vec3F *vd, Vec3F *va, f32 sb) {
    vd->x = va->x * sb;
    vd->y = va->y * sb;
    vd->z = va->z * sb;
}

void func_FVEC_00558(f32 *yaw, f32 *pitch, Vec3F *v) {
    uvVec3Normal(v, v);
    *yaw = D_FVEC_B00000->atan2F(-v->x, v->y);
    *pitch = D_FVEC_B00000->unk1C(v->z);
}

void func_FVEC_005D4(Vec3F *v, f32 yaw, f32 pitch) {
    f32 x;
    f32 y;
    f32 z;
    f32 cosPitch;
    f32 absPitch;

    absPitch = FABS(pitch);
    if (absPitch < UV_PI_2) {
        cosPitch = D_FVEC_B00000->cosF(pitch);
        x = -D_FVEC_B00000->sinF(yaw) * cosPitch;
        y = D_FVEC_B00000->cosF(yaw) * cosPitch;
        z = D_FVEC_B00000->sinF(pitch);
    } else if (absPitch > UV_PI_2) {
        while (pitch > UV_PI) {
            pitch -= 2.0f * UV_PI;
        }
        while (pitch < -UV_PI) {
            pitch += 2.0f * UV_PI;
        }
        if (pitch > UV_PI_2) {
            pitch = UV_PI_2 - pitch;
        }
        if (pitch < -UV_PI_2) {
            pitch = -UV_PI_2 - pitch;
        }
        cosPitch = D_FVEC_B00000->cosF(pitch);
        x = D_FVEC_B00000->sinF(yaw) * cosPitch;
        y = -D_FVEC_B00000->cosF(yaw) * cosPitch;
        z = D_FVEC_B00000->sinF(pitch);
    } else {
        // integer zeros: a 0.0f here would share the register holding the 0.0f of the absolute
        // value above (MEASURED); the ROM rematerializes it
        x = y = 0;
        if (pitch > 0) {
            z = 1.0f;
        } else {
            z = -1.0f;
        }
    }
    func_FVEC_001E4(v, x, y, z);
}

s32 func_FVEC_0082C(Vec3F *v) {
    if (v->x == 0.0 && v->y == 0.0 && v->z == 0.0) {
        return 1;
    }
    return 0;
}

void func_FVEC_00890(Vec3F *vd, Vec3F *va) {
    vd->x = -va->x;
    vd->y = -va->y;
    vd->z = -va->z;
}

void func_FVEC_008B8(Vec3F *v, f32 x, f32 y) {
    v->x = x;
    v->y = y;
}

s32 func_FVEC_008CC(Vec3F *vd, Vec3F *va) {
    f32 ax = va->x, ay = va->y;
    f32 len;

    len = uvSqrtF(SQ(ax) + SQ(ay));
    if (len == 0.0f) {
        return 0;
    }
    vd->x = ax / len;
    vd->y = ay / len;
    return 1;
}

f32 func_FVEC_0094C(Vec3F *v) {
    return uvSqrtF(func_FVEC_00984(v));
}

f32 func_FVEC_00984(Vec3F *v) {
    return SQ(v->x) + SQ(v->y);
}

f32 uvVec2Dot(Vec3F *v0, Vec3F *v1) {
    return (v0->x * v1->x) + (v0->y * v1->y);
}

void func_FVEC_009C4(Vec3F *vdst, Vec3F *vsrc) {
    vdst->x = vsrc->x;
    vdst->y = vsrc->y;
}

f32 func_FVEC_009D8(Vec3F *v0, Vec3F *v1) {
    f32 len;
    f32 dot;

    dot = uvVec2Dot(v0, v1);
    len = func_FVEC_0094C(v0);
    return dot / (func_FVEC_0094C(v1) * len);
}

void func_FVEC_00A20(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x + vb->x;
    vd->y = va->y + vb->y;
}

void func_FVEC_00A44(Vec3F *vd, Vec3F *va, f32 s, Vec3F *vb) {
    vd->x = va->x + (s * vb->x);
    vd->y = va->y + (s * vb->y);
}

void func_FVEC_00A74(Vec3F *vd, Vec3F *va, Vec3F *vb) {
    vd->x = va->x - vb->x;
    vd->y = va->y - vb->y;
}

void func_FVEC_00A98(Vec3F *vd, Vec3F *va, f32 sb) {
    vd->x = va->x * sb;
    vd->y = va->y * sb;
}

s32 func_FVEC_00AB8(Vec3F *v) {
    if (v->x == 0.0 && v->y == 0.0) {
        return 1;
    }
    return 0;
}

void func_FVEC_00B04(Vec3F *vd, Vec3F *va) {
    vd->x = -va->x;
    vd->y = -va->y;
}

// The two-component functions take Vec3F pointers, like Pilotwings 64's uvVec2Dot: this temporary
// occupies 12 bytes of the frame (MEASURED from its stack offset).
void func_FVEC_00B20(Vec3F *vd, Vec3F *va, Vec3F *vb, f32 k) {
    Vec3F t;

    func_FVEC_00A98(&t, va, uvVec2Dot(va, vb) * (1.0f + k));
    func_FVEC_00A74(vd, vb, &t);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_FVEC_D00000 = { 0x84, 0, func_FVEC_00000, 0 };

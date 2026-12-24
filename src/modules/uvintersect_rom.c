// uvintersect_rom.o: engine intersection tests (ISCT)
// func_ISCT_010F0, func_ISCT_0191C, func_ISCT_01A2C and func_ISCT_01CB0 are unchanged from
// Pilotwings 64's src/kernel/code_8170.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md);
// func_ISCT_00144, func_ISCT_00460, func_ISCT_00700 and func_ISCT_00804 are adapted from it
// (the Pilotwings 64 name is noted at each). Pilotwings 64 calls uvSqrtF and the vector
// functions directly; this module calls them through the MATH and FVEC interface tables.
//
#include "common.h"
#include "macros.h"

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} Vec3F;

typedef struct {
    f32 m[4][4];
} Mtx4F;

// MATH interface (uvmath_rom.o), only the slots used here
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
} MathInterface;

// FVEC interface (uvfvec_rom.o), only the slots used here
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    s32 (*normal)(Vec3F *, Vec3F *);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(void);
    f32 (*dot)(Vec3F *, Vec3F *);
    void (*copy)(Vec3F *, Vec3F *);
    void (*unk20)(void);
    void (*cross)(Vec3F *, Vec3F *, Vec3F *);
} FvecInterface;

// interface table the loader allocates in front of the module
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)();
    s32 (*unk08)();
    s32 (*unk0C)();
    s32 (*unk10)();
    void (*unk14)();
    s32 (*unk18)();
    s32 (*unk1C)();
    s32 (*unk20)();
    s32 (*unk24)();
    s32 (*unk28)();
    s32 (*unk2C)();
    s32 (*unk30)();
    void (*unk34)();
    void (*unk38)();
    void (*unk3C)();
    s32 (*unk40)();
} IsctInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);

static MathInterface *D_ISCT_B00000;
static FvecInterface *D_ISCT_B00004;

void func_ISCT_00114(void);
s32 func_ISCT_00144(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                   f32 *arg10);
s32 func_ISCT_00460(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6);
u8 func_ISCT_004C4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
s32 func_ISCT_00530(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                    f32 arg10);
void func_ISCT_00700(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                     Vec3F *arg10);
s32 func_ISCT_00804(Vtx *arg0, s32 vtxId0, s32 vtxId1, s32 vtxId2, Vec3F *arg4, f32 arg5);
s32 func_ISCT_0093C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, Vec3F *arg14, f32 *arg15);
s32 func_ISCT_00E60(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8);
s32 func_ISCT_00FA8(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8);
s32 func_ISCT_010F0(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                    f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14);
s32 func_ISCT_01318(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14, f32 arg15, f32 arg16,
                    f32 *arg17, Vec3F *arg18);
s32 func_ISCT_0191C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_ISCT_01A2C(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_ISCT_01CB0(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 *arg4, f32 *arg5, f32 arg6, f32 arg7, f32 arg8,
                     f32 arg9);
void func_ISCT_020A0(Mtx4F *arg0, s16 arg1, Vec3F *arg2);
s32 func_ISCT_021A0(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14, f32 *arg15, Vec3F *arg16);

// IDO's assembler breaks scheduling ties by source line: the 'MATH'
// lookup must carry the first table store's line; the second #line restores real numbering.
void func_ISCT_00000(IsctInterface *iface) {
    func_800019A8(iface);
    iface->unk00 = func_ISCT_00114;
    iface->unk28 = func_ISCT_010F0;
    iface->unk04 = func_ISCT_00144;
    iface->unk2C = func_ISCT_01318;
    iface->unk08 = func_ISCT_00460;
    iface->unk30 = func_ISCT_0191C;
    iface->unk0C = func_ISCT_004C4;
    iface->unk34 = func_ISCT_01A2C;
    iface->unk10 = func_ISCT_00530;
    iface->unk38 = func_ISCT_01CB0;
    iface->unk14 = func_ISCT_00700;
    iface->unk3C = func_ISCT_020A0;
    iface->unk18 = func_ISCT_00804;
    iface->unk40 = func_ISCT_021A0;
    iface->unk1C = func_ISCT_0093C;
    iface->unk20 = func_ISCT_00E60;
    iface->unk24 = func_ISCT_00FA8;
#line 100
    D_ISCT_B00000 = func_80003520('MATH');
#line 120
    D_ISCT_B00004 = func_80003520('FVEC');
}

void func_ISCT_00114(void) {
    func_80003760('MATH');
    func_80003760('FVEC');
}

// Pilotwings 64 func_80214C64, with an s32 result
s32 func_ISCT_00144(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                    f32 *arg10) {
    f32 a;
    f32 b;
    f32 c;
    f32 root1;
    f32 root2;
    f32 discriminant;
    s32 temp_v0;
    s32 var_v1;
    s32 pad[2];
    s32 sp44;
    s32 pad2[2];

    a = SQ(arg3 - arg0) + SQ(arg4 - arg1) + SQ(arg5 - arg2);

    if (a == 0.0f) {
        temp_v0 = func_ISCT_00460(arg0, arg1, arg2, arg6, arg7, arg8, arg9);
        if (temp_v0 != 0) {
            *arg10 = 0.0f;
        }
        return temp_v0;
    }
    b = 2.0f * (((arg3 - arg0) * (arg0 - arg6)) + ((arg4 - arg1) * (arg1 - arg7)) + ((arg5 - arg2) * (arg2 - arg8)));

    c = (SQ(arg0 - arg6) + SQ(arg1 - arg7) + SQ(arg2 - arg8)) - SQ(arg9);

    sp44 = 0;
    if (D_ISCT_B00000->sqrtF(SQ(arg0 - arg6) + SQ(arg1 - arg7) + SQ(arg2 - arg8)) < arg9) {
        sp44 = 1;
    }

    if ((D_ISCT_B00000->sqrtF(SQ(arg3 - arg6) + SQ(arg4 - arg7) + SQ(arg5 - arg8)) < arg9) && (sp44 != 0)) {
        *arg10 = 0.0f;
        return 1;
    }

    if (SQ(b) < (4.0f * a * c)) {
        return 0;
    }
    discriminant = D_ISCT_B00000->sqrtF(SQ(b) - (4.0f * a * c));

    root1 = (-b - discriminant) / (2.0f * a);
    root2 = (-b + discriminant) / (2.0f * a);

    sp44 = 0;
    var_v1 = 0;
    if ((root1 >= 0.0f) && (root1 <= 1.0f)) {
        sp44 = 1;
    }
    if ((root2 >= 0.0f) && (root2 <= 1.0f)) {
        var_v1 = 1;
    }
    if ((sp44 != 0) && (var_v1 != 0)) {
        if (root1 < root2) {
            *arg10 = root1;
        } else {
            *arg10 = root2;
        }
        return 1;
    }
    if (sp44 != 0) {
        *arg10 = root1;
        return 1;
    }

    if (var_v1 != 0) {
        *arg10 = root2;
        return 1;
    }

    return 0;
}

// Pilotwings 64 func_80213364, with an s32 result
s32 func_ISCT_00460(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6) {
    if ((SQ(arg0 - arg3) + SQ(arg1 - arg4) + SQ(arg2 - arg5)) <= SQ(arg6)) {
        return 1;
    }
    return 0;
}

u8 func_ISCT_004C4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    f32 dx = arg0 - arg4;
    f32 dy = arg1 - arg5;
    f32 dz = arg2 - arg6;

    if ((SQ(dx) + SQ(dy) + SQ(dz)) <= SQ(arg7 + arg3)) {
        return 1;
    }
    return 0;
}

s32 func_ISCT_00530(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                    f32 arg10) {
    f32 radSq;
    f32 distSq;
    f32 dot;
    Vec3F sp40;
    Vec3F sp34;
    Vec3F sp28;

    radSq = SQ(arg3 + arg10);
    sp40.x = arg4 - arg0;
    sp40.y = arg5 - arg1;
    sp40.z = arg6 - arg2;
    distSq = SQ(sp40.x) + SQ(sp40.y) + SQ(sp40.z);
    if (distSq <= radSq) {
        return 1;
    }
    sp28.x = arg7 - arg4;
    sp28.y = arg8 - arg5;
    sp28.z = arg9 - arg6;
    dot = D_ISCT_B00004->dot(&sp40, &sp28);
    distSq *= 1.0f - SQ(dot);
    if (radSq < distSq) {
        return 0;
    }
    sp34.x = arg7 - arg0;
    sp34.y = arg8 - arg1;
    sp34.z = arg9 - arg2;
    if (SQ(sp34.x) + SQ(sp34.y) + SQ(sp34.z) <= radSq) {
        return 1;
    }
    if (0.0f < dot) {
        return 0;
    }
    if (D_ISCT_B00004->dot(&sp34, &sp28) < 0.0f) {
        return 0;
    }
    return 1;
}

// Pilotwings 64 func_80215BC4
void func_ISCT_00700(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                     Vec3F *arg10) {
    f32 sp24;
    f32 sp20;
    f32 sp1C;
    f32 temp_fv0;

    sp24 = (((arg3 - arg0) * arg6) + arg0) - arg7;
    sp20 = (((arg4 - arg1) * arg6) + arg1) - arg8;
    sp1C = (((arg5 - arg2) * arg6) + arg2) - arg9;

    temp_fv0 = D_ISCT_B00000->sqrtF(SQ(sp24) + SQ(sp20) + SQ(sp1C));
    if (temp_fv0 != 0.0f) {
        sp24 = sp24 / temp_fv0;
        sp20 = sp20 / temp_fv0;
        sp1C = sp1C / temp_fv0;
    } else {
        sp24 = 0.0f;
        sp20 = 0.0f;
        sp1C = 1.0f;
    }
    arg10->x = sp24;
    arg10->y = sp20;
    arg10->z = sp1C;
}

// Pilotwings 64 _uvSurfGetNorm, without the debug prints, and with a scale on z
s32 func_ISCT_00804(Vtx *arg0, s32 vtxId0, s32 vtxId1, s32 vtxId2, Vec3F *arg4, f32 arg5) {
    Vec3F sp3C;
    Vec3F sp30;
    f32 temp_fa0;
    f32 temp_fv0;
    f32 temp_fv1;

    temp_fv0 = arg0[vtxId0].v.ob[0];
    temp_fv1 = arg0[vtxId0].v.ob[1];
    temp_fa0 = arg0[vtxId0].v.ob[2];
    sp3C.x = arg0[vtxId1].v.ob[0] - temp_fv0;
    sp3C.y = arg0[vtxId1].v.ob[1] - temp_fv1;
    sp3C.z = arg0[vtxId1].v.ob[2] - temp_fa0;
    sp30.x = arg0[vtxId2].v.ob[0] - temp_fv0;
    sp30.y = arg0[vtxId2].v.ob[1] - temp_fv1;
    sp30.z = arg0[vtxId2].v.ob[2] - temp_fa0;
    sp3C.z *= arg5;
    sp30.z *= arg5;
    D_ISCT_B00004->cross(arg4, &sp3C, &sp30);
    if (D_ISCT_B00004->normal(arg4, arg4) == 0) {
        return 0;
    }
    return 1;
}

s32 func_ISCT_0093C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, Vec3F *arg14, f32 *arg15) {
    Vec3F norm;
    Vec3F sp80;
    Vec3F sp74;
    Vec3F sp68;
    Vec3F sp5C;
    Vec3F sp50;
    Vec3F sp44;
    f32 sp40;
    f32 d;
    f32 t;
    s32 ret;
    f32 minT;

    sp74.x = arg8 - arg5;
    sp74.y = arg9 - arg6;
    sp74.z = arg10 - arg7;
    sp74.z *= arg4;
    sp80.x = arg11 - arg5;
    sp80.y = arg12 - arg6;
    sp80.z = arg13 - arg7;
    sp80.z *= arg4;
    D_ISCT_B00004->cross(&norm, &sp74, &sp80);
    if (D_ISCT_B00004->normal(&norm, &norm) == 0) {
        return 0;
    }
    sp68.x = arg0 - arg5;
    sp68.y = arg1 - arg6;
    sp68.z = arg2 - arg7;
    sp68.z *= arg4;
    d = D_ISCT_B00004->dot(&sp68, &norm);
    if (arg3 < FABS(d)) {
        return 0;
    }
    sp40 = D_ISCT_B00000->sqrtF(SQ(arg3) - SQ(d));
    minT = 1e10f;

    D_ISCT_B00004->cross(&sp5C, &norm, &sp74);
    D_ISCT_B00004->normal(&sp5C, &sp5C);
    t = D_ISCT_B00004->dot(&sp68, &sp5C);
    if (t < 0.0f) {
        minT = t;
        D_ISCT_B00004->copy(&sp44, &sp5C);
    }
    if (t < -sp40) {
        return 0;
    }

    sp50.x = arg11 - arg8;
    sp50.y = arg12 - arg9;
    sp50.z = arg13 - arg10;
    sp68.x = arg0 - arg8;
    sp68.y = arg1 - arg9;
    sp68.z = arg2 - arg10;
    sp68.z *= arg4;
    sp50.z *= arg4;
    D_ISCT_B00004->cross(&sp5C, &norm, &sp50);
    D_ISCT_B00004->normal(&sp5C, &sp5C);
    t = D_ISCT_B00004->dot(&sp68, &sp5C);
    if (t < minT && t < 0.0f) {
        minT = t;
        D_ISCT_B00004->copy(&sp44, &sp5C);
    }
    if (t < -sp40) {
        return 0;
    }

    sp50.x = arg5 - arg11;
    sp50.y = arg6 - arg12;
    sp50.z = arg7 - arg13;
    sp68.x = arg0 - arg11;
    sp68.y = arg1 - arg12;
    sp68.z = arg2 - arg13;
    sp68.z *= arg4;
    sp50.z *= arg4;
    D_ISCT_B00004->cross(&sp5C, &norm, &sp50);
    D_ISCT_B00004->normal(&sp5C, &sp5C);
    t = D_ISCT_B00004->dot(&sp68, &sp5C);
    if (t < minT && t < 0.0f) {
        minT = t;
        D_ISCT_B00004->copy(&sp44, &sp5C);
    }
    if (t < -sp40) {
        return 0;
    }

    if (minT < 0.0f) {
        *arg15 = D_ISCT_B00000->sqrtF(SQ(d) + SQ(minT));
        ret = 2;
    } else {
        *arg15 = d;
        ret = 1;
    }
    arg14->x = norm.x;
    arg14->y = norm.y;
    arg14->z = norm.z;
    return ret;
}

s32 func_ISCT_00E60(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8) {
    f32 temp_f0;

    if (arg8 != 1.0f) {
        temp_f0 = 1.0f / arg8;
        arg2 *= temp_f0;
        arg3 *= temp_f0;
        arg4 *= temp_f0;
        arg5 *= temp_f0;
        arg6 *= temp_f0;
        arg7 *= temp_f0;
    }
    if (((arg1 - arg3) * (arg4 - arg2)) < ((arg0 - arg2) * (arg5 - arg3))) {
        return 0;
    }
    if (((arg1 - arg5) * (arg6 - arg4)) < ((arg0 - arg4) * (arg7 - arg5))) {
        return 0;
    }
    if (((arg1 - arg7) * (arg2 - arg6)) < ((arg0 - arg6) * (arg3 - arg7))) {
        return 0;
    }
    return 1;
}

s32 func_ISCT_00FA8(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8) {
    f32 temp_f0;

    if (arg8 != 1.0f) {
        temp_f0 = 1.0f / arg8;
        arg2 *= temp_f0;
        arg3 *= temp_f0;
        arg4 *= temp_f0;
        arg5 *= temp_f0;
        arg6 *= temp_f0;
        arg7 *= temp_f0;
    }
    if (((arg0 - arg2) * (arg5 - arg3)) < ((arg1 - arg3) * (arg4 - arg2))) {
        return 0;
    }
    if (((arg0 - arg4) * (arg7 - arg5)) < ((arg1 - arg5) * (arg6 - arg4))) {
        return 0;
    }
    if (((arg0 - arg6) * (arg3 - arg7)) < ((arg1 - arg7) * (arg2 - arg6))) {
        return 0;
    }
    return 1;
}

// Pilotwings 64 func_80212788
s32 func_ISCT_010F0(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9,
                    f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14) {
    s32 pad;
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_ft4;
    f32 temp_ft5;
    f32 temp_fv0;
    f32 temp_fv1;

    temp_fv0 = arg0 - arg6;
    temp_fv1 = arg1 - arg7;
    temp_fa0 = arg2 - arg8;
    temp_fa1 = arg9 - arg6;
    temp_ft4 = arg10 - arg7;
    temp_ft5 = arg11 - arg8;
    if ((((((temp_fv1 * temp_ft5) - (temp_fa0 * temp_ft4)) * arg3) -
          (((temp_fv0 * temp_ft5) - (temp_fa0 * temp_fa1)) * arg4)) +
         (((temp_fv0 * temp_ft4) - (temp_fv1 * temp_fa1)) * arg5)) > 0.0f) {
        return 0;
    }

    temp_fv0 = arg0 - arg9;
    temp_fv1 = arg1 - arg10;
    temp_fa0 = arg2 - arg11;
    temp_fa1 = arg12 - arg9;
    temp_ft4 = arg13 - arg10;
    temp_ft5 = arg14 - arg11;
    if ((((((temp_fv1 * temp_ft5) - (temp_fa0 * temp_ft4)) * arg3) -
          (((temp_fv0 * temp_ft5) - (temp_fa0 * temp_fa1)) * arg4)) +
         (((temp_fv0 * temp_ft4) - (temp_fv1 * temp_fa1)) * arg5)) > 0.0f) {
        return 0;
    }

    temp_fv0 = arg0 - arg12;
    temp_fv1 = arg1 - arg13;
    temp_fa0 = arg2 - arg14;
    temp_fa1 = arg6 - arg12;
    temp_ft4 = arg7 - arg13;
    temp_ft5 = arg8 - arg14;
    if ((((((temp_fv1 * temp_ft5) - (temp_fa0 * temp_ft4)) * arg3) -
          (((temp_fv0 * temp_ft5) - (temp_fa0 * temp_fa1)) * arg4)) +
         (((temp_fv0 * temp_ft4) - (temp_fv1 * temp_fa1)) * arg5)) > 0.0f) {
        return 0;
    }

    return 1;
}

// Pilotwings 64 func_802129B0, with the triangle passed as floats, separate xy and z scales,
// and the normal returned. The dead store `g = temp_fa0;` before the dot products makes the
// optimiser number temp_fa0 ahead of the normal's z load: both ranges have priority 2.0, ties go
// to the lower number, so temp_fa0 is coloured first (f0) and z takes f2, as in the ROM
// `g` takes one of the frame's two spare words.
s32 func_ISCT_01318(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14, f32 arg15, f32 arg16,
                    f32 *arg17, Vec3F *arg18) {
    f32 temp_fv0;
    f32 temp_fv1;
    f32 spE0;
    f32 spDC;
    f32 var_fa0;
    f32 var_fa1;
    f32 var_ft4;
    Vec3F sp98;
    Vec3F sp8C;
    s32 pad[1];
    f32 g;
    f32 var_ft5;
    f32 var_fv0;
    f32 var_fv1;
    f32 temp_fa0;

    if ((arg15 != 1.0f) || (arg16 != 1.0f)) {
        temp_fv0 = 1.0f / arg15;
        arg6 *= temp_fv0;
        arg7 *= temp_fv0;
        temp_fv1 = 1.0f / arg16;
        arg8 *= temp_fv1;
        arg9 *= temp_fv0;
        arg10 *= temp_fv0;
        arg11 *= temp_fv1;
        arg12 *= temp_fv0;
        arg13 *= temp_fv0;
        arg14 *= temp_fv1;
    }
    var_ft5 = arg0;
    var_fa1 = arg1;
    var_fv1 = arg2;
    var_ft4 = arg0;
    var_fa0 = arg1;
    var_fv0 = arg2;
    if (arg3 < var_ft4) {
        var_ft4 = arg3;
    } else {
        var_ft5 = arg3;
    }
    if (arg4 < arg1) {
        var_fa0 = arg4;
    } else {
        var_fa1 = arg4;
    }
    if (arg5 < arg2) {
        var_fv0 = arg5;
    } else {
        var_fv1 = arg5;
    }
    if (((arg8 < var_fv0) && (arg11 < var_fv0) && (arg14 < var_fv0)) ||
        ((var_fv1 < arg8) && (var_fv1 < arg11) && (var_fv1 < arg14)) ||
        ((arg7 < var_fa0) && (arg10 < var_fa0) && (arg13 < var_fa0)) ||
        ((var_fa1 < arg7) && (var_fa1 < arg10) && (var_fa1 < arg13)) ||
        ((arg6 < var_ft4) && (arg9 < var_ft4) && (arg12 < var_ft4)) ||
        ((var_ft5 < arg6) && (var_ft5 < arg9) && (var_ft5 < arg12))) {
        return 0;
    }
    sp98.x = arg9 - arg6;
    sp8C.x = arg12 - arg6;
    sp98.y = arg10 - arg7;
    sp8C.y = arg13 - arg7;
    sp98.z = arg11 - arg8;
    sp8C.z = arg14 - arg8;
    D_ISCT_B00004->cross(arg18, &sp98, &sp8C);
    D_ISCT_B00004->normal(arg18, arg18);

    g = temp_fa0;
    spDC = ((arg6 - arg0) * arg18->x) + ((arg7 - arg1) * arg18->y) + ((arg8 - arg2) * arg18->z);

    spE0 = ((arg3 - arg0) * arg18->x) + ((arg4 - arg1) * arg18->y) + ((arg5 - arg2) * arg18->z);

    if (spE0 != 0.0f) {
        temp_fa0 = spDC / spE0;
    } else {
        return 0;
    }

    if ((temp_fa0 < 0.0f) || (temp_fa0 > 1.0f)) {
        return 0;
    }
    if (FABS(arg18->z) < 0.1f) {
        if (func_ISCT_010F0(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1,
                            ((arg5 - arg2) * temp_fa0) + arg2, arg18->x, arg18->y, arg18->z, arg6, arg7, arg8, arg9,
                            arg10, arg11, arg12, arg13, arg14) != 0) {
            *arg17 = temp_fa0;
            return 1;
        }
        *arg17 = 0.0f;
        return 0;
    }
    if (arg18->z > 0.0f) {
        if (func_ISCT_00E60(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1, arg6, arg7, arg9,
                            arg10, arg12, arg13, 1.0f) != 0) {
            *arg17 = temp_fa0;
            return 1;
        }
        *arg17 = 0.0f;
        return 0;
    }
    if (func_ISCT_00FA8(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1, arg6, arg7, arg9, arg10,
                        arg12, arg13, 1.0f) != 0) {
        *arg17 = temp_fa0;
        return 1;
    }
    *arg17 = 0.0f;
    return 0;
}

// Pilotwings 64 func_802140BC
s32 func_ISCT_0191C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    if (arg0 < arg2) {
        if (arg2 < arg4) {
            return 0;
        }
        if (arg5 < arg0) {
            return 0;
        }
    } else {
        if (arg0 < arg4) {
            return 0;
        }
        if (arg5 < arg2) {
            return 0;
        }
    }
    if (arg1 < arg3) {
        if (arg3 < arg6) {
            return 0;
        }
        if (arg7 < arg1) {
            return 0;
        }
    } else {
        if (arg1 < arg6) {
            return 0;
        }
        if (arg7 < arg3) {
            return 0;
        }
    }
    return 1;
}

// Pilotwings 64 func_802141CC
void func_ISCT_01A2C(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    f32 temp_ft5;
    f32 sp10;
    f32 var_fa0;
    f32 var_fa1;
    f32 var_fv0;
    f32 var_fv1;

    var_fv0 = *arg0;
    var_fv1 = *arg1;
    var_fa0 = *arg2;
    var_fa1 = *arg3;
    if (var_fa0 == var_fv0) {
        if (var_fv0 < arg4) {
            var_fa0 = arg4;
            var_fv0 = arg4;
        } else if (arg5 < var_fv0) {
            var_fa0 = arg5;
            var_fv0 = arg5;
        }
        if (var_fv1 < arg6) {
            var_fv1 = arg6;
        } else if (arg7 < var_fv1) {
            var_fv1 = arg7;
        }
        if (var_fa1 < arg6) {
            var_fa1 = arg6;
        } else if (arg7 < var_fa1) {
            var_fa1 = arg7;
        }
        *arg0 = var_fv0;
        *arg1 = var_fv1;
        *arg2 = var_fa0;
        *arg3 = var_fa1;
    } else {
        temp_ft5 = (var_fa1 - var_fv1) / (var_fa0 - var_fv0);
        sp10 = var_fa1 - (temp_ft5 * var_fa0);
        if (var_fv0 < arg4) {
            var_fv1 = (temp_ft5 * arg4) + sp10;
            var_fv0 = arg4;
        } else if (arg5 < var_fv0) {
            var_fv1 = (temp_ft5 * arg5) + sp10;
            var_fv0 = arg5;
        }
        if (var_fv1 < arg6) {
            var_fv1 = arg6;
            if (temp_ft5 != 0.0f) {
                var_fv0 = (arg6 - sp10) / temp_ft5;
            }
        } else if (arg7 < var_fv1) {
            var_fv1 = arg7;
            if (temp_ft5 != 0.0f) {
                var_fv0 = (arg7 - sp10) / temp_ft5;
            }
        }
        if (var_fa0 < arg4) {
            var_fa0 = arg4;
            var_fa1 = (temp_ft5 * arg4) + sp10;
        } else if (arg5 < var_fa0) {
            var_fa0 = arg5;
            var_fa1 = (temp_ft5 * arg5) + sp10;
        }
        if (var_fa1 < arg6) {
            var_fa1 = arg6;
            if (temp_ft5 != 0.0f) {
                var_fa0 = (arg6 - sp10) / temp_ft5;
            }
        } else if (arg7 < var_fa1) {
            var_fa1 = arg7;
            if (temp_ft5 != 0.0f) {
                var_fa0 = (arg7 - sp10) / temp_ft5;
            }
        }
        *arg0 = var_fv0;
        *arg1 = var_fv1;
        *arg2 = var_fa0;
        *arg3 = var_fa1;
    }
}

// Pilotwings 64 func_80214450
void func_ISCT_01CB0(f32 *arg0, f32 *arg1, f32 *arg2, f32 *arg3, f32 *arg4, f32 *arg5, f32 arg6, f32 arg7, f32 arg8,
                     f32 arg9) {
    f32 temp_ft4;
    f32 temp_fv0;
    f32 var_fs0;
    f32 var_fs3;
    f32 var_fs2;
    f32 var_fs1;
    f32 sp4C;
    f32 sp48;
    f32 sp44;
    f32 sp40;
    f32 sp3C;

    // clang-format off
    var_fs0 = *arg0; \
    var_fs2 = *arg1; \
    sp4C = *arg2;    \
    var_fs3 = *arg3; \
    var_fs1 = *arg4; \
    sp48 = *arg5;
    // clang-format on

    sp44 = var_fs3 - var_fs0;
    sp40 = var_fs1 - var_fs2;
    sp3C = sp48 - sp4C;

    if (var_fs3 == var_fs0) {
        if (var_fs0 < arg6) {
            var_fs3 = arg6;
            var_fs0 = arg6;
        } else if (arg7 < var_fs0) {
            var_fs3 = arg7;
            var_fs0 = arg7;
        }
        if (var_fs2 < arg8) {
            var_fs2 = arg8;
        } else if (arg9 < var_fs2) {
            var_fs2 = arg9;
        }
        if (var_fs1 < arg8) {
            var_fs1 = arg8;
        } else if (arg9 < var_fs1) {
            var_fs1 = arg9;
        }
        *arg0 = var_fs0;
        *arg1 = var_fs2;
        *arg3 = var_fs3;
        *arg4 = var_fs1;
    } else {
        temp_fv0 = (var_fs1 - var_fs2) / (var_fs3 - var_fs0);
        temp_ft4 = var_fs1 - (temp_fv0 * var_fs3);
        if (var_fs0 < arg6) {
            var_fs2 = (temp_fv0 * arg6) + temp_ft4;
            var_fs0 = arg6;
        } else if (arg7 < var_fs0) {
            var_fs2 = (temp_fv0 * arg7) + temp_ft4;
            var_fs0 = arg7;
        }
        if (var_fs2 < arg8) {
            var_fs2 = arg8;
            if (temp_fv0 != 0.0f) {
                var_fs0 = (arg8 - temp_ft4) / temp_fv0;
            }
        } else if (arg9 < var_fs2) {
            var_fs2 = arg9;
            if (temp_fv0 != 0.0f) {
                var_fs0 = (arg9 - temp_ft4) / temp_fv0;
            }
        }
        if (var_fs3 < arg6) {
            var_fs1 = (temp_fv0 * arg6) + temp_ft4;
            var_fs3 = arg6;
        } else if (arg7 < var_fs3) {
            var_fs1 = (temp_fv0 * arg7) + temp_ft4;
            var_fs3 = arg7;
        }
        if (var_fs1 < arg8) {
            var_fs1 = arg8;
            if (temp_fv0 != 0.0f) {
                var_fs3 = (arg8 - temp_ft4) / temp_fv0;
            }
        } else if (arg9 < var_fs1) {
            var_fs1 = arg9;
            if (temp_fv0 != 0.0f) {
                var_fs3 = (arg9 - temp_ft4) / temp_fv0;
            }
        }

        if ((var_fs0 != *arg0) && (sp44 != 0.0f)) {
            sp4C += sp3C * ((var_fs0 - *arg0) / sp44);
        } else if ((var_fs2 != *arg1) && (sp40 != 0.0f)) {
            sp4C += sp3C * ((var_fs2 - *arg1) / sp40);
        }
        if ((var_fs3 != *arg3) && (sp44 != 0.0f)) {
            sp48 += sp3C * ((var_fs3 - *arg3) / sp44);
        } else if ((var_fs1 != *arg4) && (sp40 != 0.0f)) {
            sp48 += sp3C * ((var_fs1 - *arg4) / sp40);
        }
        *arg0 = var_fs0;
        *arg1 = var_fs2;
        *arg2 = sp4C;
        *arg3 = var_fs3;
        *arg4 = var_fs1;
        *arg5 = sp48;
    }
}

// Pilotwings 64 func_80215D7C
void func_ISCT_020A0(Mtx4F *arg0, s16 arg1, Vec3F *arg2) {
    switch (arg1) {
        case -1:
            arg2->x = -arg0->m[0][0];
            arg2->y = -arg0->m[0][1];
            arg2->z = -arg0->m[0][2];
            break;
        case 1:
            arg2->x = arg0->m[0][0];
            arg2->y = arg0->m[0][1];
            arg2->z = arg0->m[0][2];
            break;
        case -2:
            arg2->x = -arg0->m[1][0];
            arg2->y = -arg0->m[1][1];
            arg2->z = -arg0->m[1][2];
            break;
        case 2:
            arg2->x = arg0->m[1][0];
            arg2->y = arg0->m[1][1];
            arg2->z = arg0->m[1][2];
            break;
        case -3:
            arg2->x = -arg0->m[2][0];
            arg2->y = -arg0->m[2][1];
            arg2->z = -arg0->m[2][2];
            break;
        case 3:
            arg2->x = arg0->m[2][0];
            arg2->y = arg0->m[2][1];
            arg2->z = arg0->m[2][2];
            break;
        default:
            break;
    }
}

// The `z > 0.f` test uses a different literal text from FABS's `0.0f`, so the two zero tests are
// separate constants that are materialised at each test instead of one zero held in f12 (the
// code generator's float temporaries then rotate as in the ROM); `pad[3]` places the two spilled
// differences at the ROM's slots.
s32 func_ISCT_021A0(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8,
                    f32 arg9, f32 arg10, f32 arg11, f32 arg12, f32 arg13, f32 arg14, f32 *arg15, Vec3F *arg16) {
    s32 pad[3];
    f32 spE0;
    f32 spDC;
    f32 var_fa0;
    f32 var_fa1;
    f32 var_ft4;
    f32 var_ft5;
    f32 var_fv0;
    f32 var_fv1;
    f32 temp_fa0;

    if (arg0 < arg3) {
        var_ft4 = arg0;
        var_ft5 = arg3;
    } else {
        var_ft4 = arg3;
        var_ft5 = arg0;
    }
    if (((arg6 < var_ft4) && (arg9 < var_ft4) && (arg12 < var_ft4)) ||
        ((var_ft5 < arg6) && (var_ft5 < arg9) && (var_ft5 < arg12))) {
        return 0;
    }
    if (arg1 < arg4) {
        var_fa0 = arg1;
        var_fa1 = arg4;
    } else {
        var_fa0 = arg4;
        var_fa1 = arg1;
    }
    if (((arg7 < var_fa0) && (arg10 < var_fa0) && (arg13 < var_fa0)) ||
        ((var_fa1 < arg7) && (var_fa1 < arg10) && (var_fa1 < arg13))) {
        return 0;
    }
    if (arg2 < arg5) {
        var_fv0 = arg2;
        var_fv1 = arg5;
    } else {
        var_fv0 = arg5;
        var_fv1 = arg2;
    }
    if (((arg8 < var_fv0) && (arg11 < var_fv0) && (arg14 < var_fv0)) ||
        ((var_fv1 < arg8) && (var_fv1 < arg11) && (var_fv1 < arg14))) {
        return 0;
    }

    spDC = ((arg6 - arg0) * arg16->x) + ((arg7 - arg1) * arg16->y) + ((arg8 - arg2) * arg16->z);

    spE0 = ((arg3 - arg0) * arg16->x) + ((arg4 - arg1) * arg16->y) + ((arg5 - arg2) * arg16->z);

    if (spE0 == 0.0f) {
        return 0;
    }
    temp_fa0 = spDC / spE0;
    *arg15 = temp_fa0;

    if ((temp_fa0 < 0.0f) || (temp_fa0 > 1.0f)) {
        return 0;
    }
    if (FABS(arg16->z) < 0.1f) {
        if (func_ISCT_010F0(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1,
                            ((arg5 - arg2) * temp_fa0) + arg2, arg16->x, arg16->y, arg16->z, arg6, arg7, arg8, arg9,
                            arg10, arg11, arg12, arg13, arg14) != 0) {
            return 1;
        }
        return 0;
    }
    if (arg16->z > 0.f) {
        if (func_ISCT_00E60(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1, arg6, arg7, arg9,
                            arg10, arg12, arg13, 1.0f) != 0) {
            return 1;
        }
        return 0;
    }
    if (func_ISCT_00FA8(((arg3 - arg0) * temp_fa0) + arg0, ((arg4 - arg1) * temp_fa0) + arg1, arg6, arg7, arg9, arg10,
                        arg12, arg13, 1.0f) != 0) {
        return 1;
    }
    return 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(IsctInterface *);
    s32 unk8;
    s32 unkC;
} D_ISCT_D00000 = { 0x44, 0, func_ISCT_00000, 0, 0 };

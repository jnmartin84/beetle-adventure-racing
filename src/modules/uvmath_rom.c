// uvmath_rom.o: engine math module (MATH)
// uvSinF, uvCosF, uvLength2D, uvLength3D and uvAtan2F are unchanged from Pilotwings 64's
// src/kernel/math.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"
#include "macros.h"

typedef struct {
    f64 d;
} Double;

typedef struct {
    f32 f;
} Float;

extern f32 func_80010050(f32);
extern u32 func_800056D0(void);
u32 D_MATH_D00000 = 1; // random seed

void func_MATH_00000();

static const double sSinCoeffs[] = {
    1.0, -0.166666595504277565, 0.00833306624608215474, -0.000198096029019379492, 2.60578063796803717e-06,
};
static const Double sInvPi = { 0.318309886183790691 };
static const Double sPiHi = { 3.14159262180328369 };
static const Double sPiLo = { 3.17865095470563921e-08 };
static const Float sZero = { 0.0f };

void func_MATH_00108(void);
f32 uvSqrtF(f32 x);
f32 uvSinF(f32 x);
f32 uvCosF(f32 x);
f32 func_MATH_0049C(f32 x);
f32 uvLength2D(f32 x, f32 y);
f32 uvLength3D(f32 x, f32 y, f32 z);
f32 func_MATH_00544(f32 x);
f32 func_MATH_00630(f32 x);
f32 uvAtan2F(f32 y, f32 x);
s32 func_MATH_00838(s32 x);
f32 func_MATH_00850(f32 x);
void func_MATH_00880(s32 seed);
f32 func_MATH_0088C(void);
f32 func_MATH_008E4(void);
s32 func_MATH_0092C(void);
f32 func_MATH_00938(f32 x, f32 max, f32 min);
f32 func_MATH_00978(f32 x);
f32 func_MATH_009EC(f32 x);

// interface table the loader allocates in front of the module (COMM header size 0x50)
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
    s32 (*unk28)(s32);
    f32 (*unk2C)(f32);
    void (*unk30)(s32);
    f32 (*unk34)(void);
    f32 (*unk38)(void);
    s32 (*unk3C)(void);
    f32 (*unk40)(f32, f32, f32);
    f32 (*unk44)(f32);
    f32 (*unk48)(f32);
} MathInterface;

extern void func_800019A8(void *iface);

void func_MATH_00000(MathInterface *iface) {
    func_800019A8(iface);
    iface->unk00 = func_MATH_00108;
    iface->unk28 = func_MATH_00838;
    iface->sqrtF = uvSqrtF;
    iface->unk2C = func_MATH_00850;
    iface->sinF = uvSinF;
    iface->unk30 = func_MATH_00880;
    iface->cosF = uvCosF;
    iface->unk34 = func_MATH_0088C;
    iface->unk10 = func_MATH_0049C;
    iface->unk38 = func_MATH_008E4;
    iface->length2D = uvLength2D;
    iface->unk3C = func_MATH_0092C;
    iface->length3D = uvLength3D;
    iface->unk40 = func_MATH_00938;
    iface->unk1C = func_MATH_00544;
    iface->unk44 = func_MATH_00978;
    iface->unk20 = func_MATH_00630;
    iface->unk48 = func_MATH_009EC;
    iface->atan2F = uvAtan2F;
}

void func_MATH_00108(void) {
}

f32 uvSqrtF(f32 x) {
    f32 ret;

    if (x < 0.0f) {
        ret = 0.0f;
    } else {
        ret = func_80010050(x);
    }
    return ret;
}

f32 uvSinF(f32 x) {
    f64 dx;
    f64 xsq;
    f64 poly;
    f64 temp_fa1;
    s32 number;
    s32 ix;

    ix = *(s32*)&x;

    if (((ix >> 22) & 0x1FF) < 0xFF) {
        dx = x;
        if (((ix >> 22) & 0x1FF) >= 0xE6) {
            xsq = SQ(dx);

            temp_fa1 = ((((sSinCoeffs[4] * xsq) + sSinCoeffs[3]) * xsq + sSinCoeffs[2]) * xsq + sSinCoeffs[1]);

            return (dx * xsq) * temp_fa1 + dx;
        }
        return x;
    }

    if (((ix >> 22) & 0x1FF) < 0x136) {
        dx = x;

        number = ROUNDF(dx * sInvPi.d);

        dx -= ((poly = number) * sPiHi.d);
        dx -= (poly * sPiLo.d);
        xsq = dx * dx;

        temp_fa1 = ((((sSinCoeffs[4] * xsq) + sSinCoeffs[3]) * xsq + sSinCoeffs[2]) * xsq + sSinCoeffs[1]);

        if (!(number & 1)) {
            return (f32)((dx * xsq) * temp_fa1 + dx);
        } else {
            return -(f32)((dx * xsq) * temp_fa1 + dx);
        }
    }
    if (x != x) {
        return 2.1401436e9f;
    }
    return 0.0f;
}

f32 uvCosF(f32 x) {
    s32 ix = *(s32*)&x;
    f32 var_fv0;
    f64 fabsA0;
    f64 temp_fa1;
    f64 temp_ft4;
    f64 temp_fv0;
    f64 temp_fv1;
    s32 number;
    f32 temp;
    f64 poly;
    f64 dx;
    f64 xsq;

    if (((ix >> 22) & 0x1FF) < 0x136) {
        dx = (f32)FABS(x);

        poly = dx * sInvPi.d + 0.5;
        number = ROUNDF(poly);

        dx -= ((poly = (number - 0.5)) * sPiHi.d);
        dx -= (poly * sPiLo.d);
        xsq = dx * dx;

        temp_fa1 = ((((sSinCoeffs[4] * xsq) + sSinCoeffs[3]) * xsq + sSinCoeffs[2]) * xsq + sSinCoeffs[1]);

        if (!(number & 1)) {
            return (f32)((dx * xsq) * temp_fa1 + dx);
        } else {
            return -(f32)((dx * xsq) * temp_fa1 + dx);
        }
    }
    if (x != x) {
        return 2.1401436e9f;
    }
    return 0.0f;
}

f32 func_MATH_0049C(f32 x) {
    return uvSinF(x) / uvCosF(x);
}

f32 uvLength2D(f32 x, f32 y) {
    return uvSqrtF(SQ(x) + SQ(y));
}

f32 uvLength3D(f32 x, f32 y, f32 z) {
    return uvSqrtF(SQ(x) + SQ(y) + SQ(z));
}

f32 func_MATH_00544(f32 x) {
    f32 ax;
    f32 t;

    if (x > 1.0f) {
        ax = 1.0f;
        x = 1.0f;
    } else if (x < -1.0f) {
        ax = 1.0f;
        x = -1.0f;
    } else {
        ax = FABS(x);
    }
    if (ax < 0.5f) {
        return uvAtan2F(x, uvSqrtF(1.0f - x * x));
    }
    t = 1.0f - ax;
    return uvAtan2F(x, uvSqrtF(2.0f * t - t * t));
}

f32 func_MATH_00630(f32 x) {
    f32 t = x + 1.0f;

    if (FABS(t) < 0.00001f) {
        return UV_PI;
    }
    if (((x > 1.0f) ? (x - 1.0f) : -(x - 1.0f)) < 0.00001f) {
        return 0.0f;
    }
    return 2.0f * uvAtan2F(uvSqrtF((1.0f - x) / t), 1.0f);
}

f32 uvAtan2F(f32 y, f32 x) {
    s32 flag;
    f32 ret;
    f32 absY;
    f32 absX;
    f32 tmp;
    f32 absdiff;

    if ((x == 0.0f) && (y == 0.0f)) {
        return 0.0f;
    }
    absX = FABS(x);
    absY = FABS(y);
    flag = 0;
    if (absX < absY) {
        tmp = absX;
        absX = absY;
        absY = tmp;
        flag = 1;
    }
    tmp = (absY / absX);
    absdiff = FABS(absY - absX);
    ret = (UV_PI_4 * (absY / absX)) + (0.309f * absdiff * tmp);

    tmp = 0; // fake store to prevent emitting additional mov instr.
    if (x >= 0.0f) {
        if (flag) {
            ret = UV_PI_2 - ret;
        }
    } else if (flag) {
        ret = UV_PI_2 + ret;
    } else {
        ret = UV_PI - ret;
    }

    if (y >= 0.0f) {
        return ret;
    } else {
        return -ret;
    }
}

s32 func_MATH_00838(s32 x) {
    return (x < 0) ? -x : x;
}

f32 func_MATH_00850(f32 x) {
    f32 ret;

    if (x < 0.0f) {
        ret = -x;
    } else {
        ret = x;
    }
    return ret;
}

void func_MATH_00880(s32 seed) {
    D_MATH_D00000 = seed;
}

f32 func_MATH_0088C(void) {
    u32 val;
    D_MATH_D00000 = (D_MATH_D00000 * 1103515245) + 12345;
    val = (D_MATH_D00000 >> 16) & 0x7FFF;
    return (f32)val / 32768.0f;
}

f32 func_MATH_008E4(void) {
    return (u32)(func_800056D0() & 0xFFFF) / 65535.0f;
}

s32 func_MATH_0092C(void) {
    return D_MATH_D00000;
}

f32 func_MATH_00938(f32 x, f32 max, f32 min) {
    if (max < x) {
        return max;
    }
    if (x < min) {
        return min;
    }
    return x;
}

f32 func_MATH_00978(f32 x) {
    f32 ret = x;

    while (ret > UV_PI) {
        ret -= 2.0f * UV_PI;
    }
    while (ret < -UV_PI) {
        ret += 2.0f * UV_PI;
    }
    return ret;
}

f32 func_MATH_009EC(f32 x) {
    f32 a = func_MATH_00978(x);

    if (a > UV_PI_2) {
        return UV_PI - a;
    }
    if (a < -UV_PI_2) {
        return -UV_PI - a;
    }
    return a;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_MATH_D00004 = { 0x4C, 0, func_MATH_00000, 0 };

// uvquat_rom.o: engine quaternions (QUAT): from a rotation matrix, from three angles, to a matrix,
// integration of an angular velocity, product, copy and normalised blend. func_QUAT_000D8 is
// Pilotwings 64's uvSc_8022B0A0 from src/kernel/sched.c (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) with the square root taken through the MATH interface.
#include "common.h"
#include "macros.h"

typedef union {
    float m[4][4];
} Mtx4F;

typedef struct {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Quat;

// interface table of the MATH module (uvmath_rom.o), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
} MathInterface;

// FMTX module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[7];
    void (*mul)(Mtx4F*, Mtx4F*, Mtx4F*);
    void* unk24[23];
    void (*unk80)(Mtx4F*, f32, f32, f32);
} FmtxInterface;

// interface table this module fills (COMM header size 0x20)
typedef struct {
    void (*unk00)(void);
    void (*fromMatrix)(Quat*, Mtx4F*);
    void (*fromAngles)(Quat*, f32, f32, f32);
    void (*toMatrix)(Mtx4F*, Quat*);
    void (*integrate)(Quat*, Quat*, f32, f32, f32, f32);
    void (*mul)(Quat*, Quat*, Quat*);
    void (*copy)(Quat*, Quat*);
    void (*blend)(Quat*, Quat*, Quat*, f32);
} QuatInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);

static MathInterface* D_QUAT_B00000;
static FmtxInterface* D_QUAT_B00004;
static Mtx4F D_QUAT_B00008; // axis change applied by func_QUAT_00524

void func_QUAT_000A8(void);
void func_QUAT_000D8(Quat* q, Mtx4F* m);
void func_QUAT_00384(Quat* q, f32 a, f32 b, f32 c);
void func_QUAT_00524(Mtx4F* m, Quat* q);
void func_QUAT_0070C(Quat* dst, Quat* q, f32 avx, f32 avy, f32 avz, f32 dt);
void func_QUAT_0087C(Quat* dst, Quat* a, Quat* b);
void func_QUAT_00998(Quat* dst, Quat* src);
void func_QUAT_009BC(Quat* dst, Quat* a, Quat* b, f32 t);

// IDO's assembler breaks scheduling ties by source line: the 'MATH' tag load lands in the ROM's
// slot (before the first table address) only when the lookup carries the line of the
// uvFtSetCurrent call; the second #line restores real numbering.
void func_QUAT_00000(QuatInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_QUAT_000A8;
    iface->fromMatrix = func_QUAT_000D8;
    iface->fromAngles = func_QUAT_00384;
    iface->toMatrix = func_QUAT_00524;
    iface->integrate = func_QUAT_0070C;
    iface->mul = func_QUAT_0087C;
    iface->copy = func_QUAT_00998;
    iface->blend = func_QUAT_009BC;
#line 69
    D_QUAT_B00000 = uvModuleGet('MATH');
#line 81
    D_QUAT_B00004 = uvModuleGet('FMTX');
}

void func_QUAT_000A8(void) {
    uvModuleRelease('MATH');
    uvModuleRelease('FMTX');
}

void func_QUAT_000D8(Quat* q, Mtx4F* m) {
    f32 trace;
    f32 s;
    f32 r;
    s32 i;

    trace = m->m[0][0] + m->m[1][1] + m->m[2][2];

    if (trace >= 0.0f) {
        s = D_QUAT_B00000->sqrtF(trace + 1.0f);
        r = 0.5f / s;
        q->w = s * 0.5f;
        q->x = (m->m[2][1] - m->m[1][2]) * r;
        q->y = (m->m[0][2] - m->m[2][0]) * r;
        q->z = (m->m[1][0] - m->m[0][1]) * r;
        return;
    }
    i = 0;
    if (m->m[0][0] < m->m[1][1]) {
        i = 1;
    }
    if (m->m[i][i] < m->m[2][2]) {
        i = 2;
    }
    switch (i) {
        case 0:
            s = D_QUAT_B00000->sqrtF((m->m[0][0] - (m->m[1][1] + m->m[2][2])) + 1.0f);
            r = 0.5f / s;
            q->x = s * 0.5f;
            q->y = (m->m[0][1] + m->m[1][0]) * r;
            q->z = (m->m[2][0] + m->m[0][2]) * r;
            q->w = (m->m[2][1] - m->m[1][2]) * r;
            break;
        case 1:
            s = D_QUAT_B00000->sqrtF((m->m[1][1] - (m->m[2][2] + m->m[0][0])) + 1.0f);
            r = 0.5f / s;
            q->y = s * 0.5f;
            q->z = (m->m[1][2] + m->m[2][1]) * r;
            q->x = (m->m[0][1] + m->m[1][0]) * r;
            q->w = (m->m[0][2] - m->m[2][0]) * r;
            break;
        case 2:
            s = D_QUAT_B00000->sqrtF((m->m[2][2] - (m->m[0][0] + m->m[1][1])) + 1.0f);
            r = 0.5f / s;
            q->z = s * 0.5f;
            q->x = (m->m[2][0] + m->m[0][2]) * r;
            q->y = (m->m[1][2] + m->m[2][1]) * r;
            q->w = (m->m[1][0] - m->m[0][1]) * r;
            break;
    }
}

void func_QUAT_00384(Quat* q, f32 a, f32 b, f32 c) {
    f32 ca;
    f32 cb;
    f32 cc;
    f32 sa;
    f32 sb;
    f32 sc;
    f32 cbcc;
    f32 sbsc;
    f32 cbsc;
    f32 sbcc;
    f32 angle;

    angle = (a + UV_PI_2) * 0.5f;
    sa = D_QUAT_B00000->sinF(angle);
    ca = D_QUAT_B00000->cosF(angle);
    angle = -b * 0.5f;
    sb = D_QUAT_B00000->sinF(angle);
    cb = D_QUAT_B00000->cosF(angle);
    angle = (c - UV_PI) * 0.5f;
    sc = D_QUAT_B00000->sinF(angle);
    cc = D_QUAT_B00000->cosF(angle);
    // the definition order sets the float registers; IDO computes each product at its first use
    sbsc = sb * sc;
    sbcc = sb * cc;
    cbcc = cb * cc;
    cbsc = cb * sc;
    q->x = ca * cbcc + sa * sbsc;
    q->y = ca * cbsc - sa * sbcc;
    q->z = ca * sbcc + sa * cbsc;
    q->w = -ca * sbsc + sa * cbcc;
}

void func_QUAT_00524(Mtx4F* m, Quat* q) {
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
    // a function-scope static (the first .data word): a file-scope flag gets its address shared
    // between the load and the store (MEASURED: 16 words)
    static s32 sAxisReady = 0;

    if (sAxisReady == 0) {
        sAxisReady = 1;
        D_QUAT_B00004->unk80(&D_QUAT_B00008, -1.5707964f, 0.0f, 3.1415927f);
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
    D_QUAT_B00004->mul(m, m, &D_QUAT_B00008);
}

// the squared norm is written w first: `x*x + y*y + z*z + w*w` puts the operands of the last add
// and the float registers of the four loads in the other order (MEASURED, 59 words)
void func_QUAT_0070C(Quat* dst, Quat* q, f32 avx, f32 avy, f32 avz, f32 dt) {
    f32 k;

    k = (1.0f - (q->w * q->w + (q->x * q->x + q->y * q->y + q->z * q->z))) * (0.99f / dt);
    dst->x = q->x * k + -0.5f * (q->y * avz + q->z * avy + q->w * avx);
    dst->y = q->y * k + 0.5f * (q->x * avz - q->w * avy + q->z * avx);
    dst->z = q->z * k + 0.5f * (q->w * avz + q->x * avy - q->y * avx);
    dst->w = q->w * k + 0.5f * (-q->z * avz + q->y * avy + q->x * avx);
}

// the w term multiplies b->x by a->z where the product rule has b->z (Beetle's code)
void func_QUAT_0087C(Quat* dst, Quat* a, Quat* b) {
    Quat tmp;

    tmp.x = a->w * b->x + a->x * b->w + a->y * b->z - b->y * a->z;
    tmp.y = a->w * b->y + a->y * b->w + a->z * b->x - b->z * a->x;
    tmp.z = a->w * b->z + a->z * b->w + a->x * b->y - b->x * a->y;
    tmp.w = a->w * b->w - a->x * b->x - a->y * b->y - b->x * a->z;
    func_QUAT_00998(dst, &tmp);
}

void func_QUAT_00998(Quat* dst, Quat* src) {
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    dst->w = src->w;
}

// normalised blend; the dot product is a named local computed before s (MEASURED: 64 words with
// the dot inside the condition)
void func_QUAT_009BC(Quat* dst, Quat* a, Quat* b, f32 t) {
    f32 dot;
    f32 s;
    f32 len;

    dot = b->w * a->w + (a->x * b->x + a->y * b->y + a->z * b->z);
    s = 1.0f - t;
    if (dot < 0.0f) {
        t = -t;
    }
    dst->x = b->x * t + a->x * s;
    dst->y = b->y * t + a->y * s;
    dst->z = b->z * t + a->z * s;
    dst->w = b->w * t + a->w * s;
    len = D_QUAT_B00000->sqrtF(dst->w * dst->w + (dst->x * dst->x + dst->y * dst->y + dst->z * dst->z));
    if (len != 0.0f) {
        dst->x /= len;
        dst->y /= len;
        dst->z /= len;
        dst->w /= len;
    }
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(QuatInterface*);
} D_QUAT_D00004 = { 0x20, 0, func_QUAT_00000 };

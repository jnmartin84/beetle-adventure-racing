// uvfmtx_rom.o: engine float matrix module (FMTX)
// uvMat4Copy, uvMat4CopyXYZ, uvMat4CopyL2F, uvMat4SetIdentity, uvMat4MulBA,
// uvMat4InvertTranslationRotation, uvMat4LocalToWorld and uvMat4SetFrustrum are unchanged from
// Pilotwings 64's src/kernel/matrix.c, func_FMTX_030FC from its src/app/code_D1ED0.c
// (func_8034ABB0); types Mtx4F, Mtx_u and Vec3F from its include/kernel headers
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"
#include "macros.h"

typedef union {
    float m[4][4];
} Mtx4F;

typedef struct Mtx_u {
    u16 i[4][4];
    u16 f[4][4];
} Mtx_u;

typedef struct {
    union {
        struct { f32 x, y, z; };
        f32 f[3];
    };
} Vec3F;

#define MTX_TO_PART(mtx) (*(Mtx_u*)&(mtx))
#define L2F(mtx, i1, i2) ((((s16)MTX_TO_PART(mtx).i[(i1)][(i2)] << 0x10) | ((s16)MTX_TO_PART(mtx).f[(i1)][(i2)] & 0xFFFF)) / 65536.0f)

// interface table of the MATH module (uvmath_rom.o)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
    f32 (*tanF)(f32);
    f32 (*length2D)(f32, f32);
    f32 (*length3D)(f32, f32, f32);
    f32 (*asinF)(f32);
    f32 (*acosF)(f32);
    f32 (*atan2F)(f32, f32);
} MathInterface;

// interface table of the FVEC module (float vectors)
typedef struct {
    void (*unk00)(void);
    void (*set)(Vec3F* v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F* dst, Vec3F* src);
    void *unk0C;
    void *unk10;
    void *unk14;
    void *unk18;
    void (*copy)(Vec3F* dst, Vec3F* src);
    void *unk20;
    void (*cross)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*add)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void *unk2C;
    void *unk30;
    void (*sub)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*scale)(Vec3F* dst, Vec3F* src, f32 s);
    void *unk3C;
    void *unk40;
    void *unk44;
    void (*unk48)(Vec3F* dst, Vec3F* src);
} FvecInterface;

// interface table of the IMTX module (fixed-point matrices)
typedef struct {
    void (*unk00)(void);
    void (*copyL)(Mtx* dst, Mtx src);
    void (*unk08)(Mtx* mtx);
    void *unk0C;
    void *unk10;
    void (*unk14)(Mtx mtx);
    void (*unk18)(void);
    void (*unk1C)(Mtx mtx);
    void (*unk20)(Mtx mtx, s32 flags);
} ImtxInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern f32 func_80010050(f32);

static MathInterface *D_FMTX_B00000;
static FvecInterface *D_FMTX_B00004;
static ImtxInterface *D_FMTX_B00008;
static Mtx4F D_FMTX_B00010;
static Mtx4F D_FMTX_B00050;
static Mtx4F D_FMTX_B00090;
static f32 D_FMTX_B000D0;
static f32 D_FMTX_B000D4;
static f32 D_FMTX_B000D8;

// interface table this module fills (COMM header size 0xCC): one slot per function, in text order
typedef struct {
    void (*unk00)(void);
    void (*unk04)(f32, f32, f32);
    void (*unk08)(Mtx4F*, Mtx4F*);
    void (*unk0C)(Mtx4F*, Mtx4F*);
    void (*unk10)(Mtx4F*, Mtx4F*);
    void (*unk14)(Mtx4F*, Mtx);
    void (*unk18)(Mtx*, Mtx4F*);
    void (*unk1C)(Mtx4F*);
    void (*unk20)(Mtx4F*, Mtx4F*, Mtx4F*);
    void (*unk24)(Mtx4F*);
    void (*unk28)(Mtx4F*, float, char);
    void (*unk2C)(Mtx4F*, float, float, float);
    void (*unk30)(Mtx4F*, float, float, float);
    void (*unk34)(Mtx4F*, f32, f32, f32, f32, f32, f32, char, char, char, f32, f32, f32);
    void (*unk38)(Mtx4F*, Mtx4F*);
    s32 (*unk3C)(Mtx4F*, Mtx4F*);
    void (*unk40)(Mtx4F*, Mtx4F*);
    void (*unk44)(Mtx4F*, Mtx4F*, f32, f32);
    void (*unk48)(Mtx4F*, Vec3F*, Vec3F*);
    void (*unk4C)(Mtx4F*, Mtx4F*, Mtx4F*);
    void (*unk50)(Mtx4F*, float, float, float, float, float, float);
    void (*unk54)(Mtx4F*, float, float, float, float, float, float);
    void (*unk58)(Mtx4F*, float, float, float, float);
    void (*unk5C)(Mtx4F*, float, float, float, float, float, float, float, float, float);
    void (*unk60)(Mtx4F*, float, float, float, float);
    void (*unk64)(Mtx4F*, Vec3F*, f32, f32);
    void (*unk68)(Mtx4F*, u16);
    void (*unk6C)(Mtx4F*);
    void (*unk70)(void);
    void (*unk74)(Mtx4F*);
    void (*unk78)(Mtx4F*);
    void (*unk7C)(Mtx4F*);
    void (*unk80)(Mtx4F*, f32, f32, f32);
    void (*unk84)(Mtx4F*, f32, f32, f32);
    void (*unk88)(Vec3F*, Mtx4F*);
    void (*unk8C)(Vec3F*, Mtx4F*);
    void (*unk90)(Vec3F*, Mtx4F*);
    void (*unk94)(Vec3F*, Mtx4F*);
    void (*unk98)(Vec3F*, Mtx4F*);
    void (*unk9C)(Vec3F*, Mtx4F*);
    void (*unkA0)(Vec3F*, Mtx4F*);
    void (*unkA4)(Vec3F*, Mtx4F*);
    void (*unkA8)(Mtx4F*, f32*, f32*, f32*);
    void (*unkAC)(Mtx4F*, Vec3F*, Vec3F*);
    void (*unkB0)(Mtx4F*, Vec3F*, Vec3F*);
    f32 (*unkB4)(Mtx4F*, Vec3F*, Vec3F*);
    void (*unkB8)(Mtx4F*, Vec3F*, Vec3F*);
    void (*unkBC)(Mtx4F*, Mtx4F*, Mtx4F*);
    void (*unkC0)(Mtx4F*, Vec3F*, f32, f32, f32, f32);
    void (*unkC4)(Mtx4F*, Vec3F*, Vec3F*, f32, f32);
    void (*unkC8)(Mtx4F*);
} FmtxInterface;

void func_FMTX_00310(void);
void func_FMTX_0034C(f32 x, f32 y, f32 z);
void func_FMTX_00370(Mtx4F* dst, Mtx4F* src);
void uvMat4Copy(Mtx4F* dst, Mtx4F* src);
void uvMat4CopyXYZ(Mtx4F* dst, Mtx4F* src);
void uvMat4CopyL2F(Mtx4F* dst, Mtx src);
void func_FMTX_00894(Mtx* dst, Mtx4F* src);
void uvMat4SetIdentity(Mtx4F* dst);
void uvMat4MulBA(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2);
void func_FMTX_00FF8(Mtx4F* arg0);
void func_FMTX_01000(Mtx4F* dst, float angle, char axis);
void func_FMTX_01408(Mtx4F* dst, float x, float y, float z);
void func_FMTX_014D0(Mtx4F* dst, float x, float y, float z);
void func_FMTX_01580(Mtx4F* dst, f32 tx, f32 ty, f32 tz, f32 angle0, f32 angle1, f32 angle2, char axis0, char axis1, char axis2, f32 sx, f32 sy, f32 sz);
void uvMat4InvertTranslationRotation(Mtx4F* dst, Mtx4F* mat2);
s32 func_FMTX_01790(Mtx4F* out, Mtx4F* in);
void func_FMTX_01B88(Mtx4F* dst, Mtx4F* src);
void func_FMTX_01C3C(Mtx4F* dst, Mtx4F* src, f32 a, f32 b);
void uvMat4LocalToWorld(Mtx4F* src, Vec3F* dst, Vec3F* vec2);
void func_FMTX_01DA8(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2);
void uvMat4SetFrustrum(Mtx4F* dst, float left, float right, float top, float bottom, float near, float far);
void func_FMTX_02038(Mtx4F* dst, float left, float right, float top, float bottom, float near, float far);
void func_FMTX_02110(Mtx4F* dst, float left, float right, float top, float bottom);
void func_FMTX_021E0(Mtx4F* mf, float xEye, float yEye, float zEye, float xAt, float yAt, float zAt, float xUp, float yUp, float zUp);
void func_FMTX_0246C(Mtx4F* dst, float arg1, float arg2, float arg3, float arg4);
void func_FMTX_02628(Mtx4F* dst, Vec3F* axis, f32 s, f32 c);
void func_FMTX_027CC(Mtx4F* src, u16 flags);
void func_FMTX_02858(Mtx4F* src);
void func_FMTX_028DC(void);
void func_FMTX_02908(Mtx4F* src);
void func_FMTX_029B8(Mtx4F* dst);
void func_FMTX_029DC(Mtx4F* src);
void func_FMTX_02B30(Mtx4F* arg3, f32 arg0, f32 arg1, f32 arg2);
void func_FMTX_02D40(Mtx4F* m, f32 x, f32 y, f32 z);
void func_FMTX_02D84(Vec3F* dst, Mtx4F* m);
void func_FMTX_02DB0(Vec3F* dst, Mtx4F* m);
void func_FMTX_02DFC(Vec3F* dst, Mtx4F* m);
void func_FMTX_02E2C(Vec3F* dst, Mtx4F* m);
void func_FMTX_02E7C(Vec3F* dst, Mtx4F* m);
void func_FMTX_02EAC(Vec3F* dst, Mtx4F* m);
void func_FMTX_02EFC(Vec3F* dst, Mtx4F* m);
void func_FMTX_02F2C(Vec3F* dst, Mtx4F* m);
void func_FMTX_02F5C(Mtx4F* m, f32* x, f32* y, f32* z);
void func_FMTX_03020(Mtx4F* m, Vec3F* pos, Vec3F* rot);
void func_FMTX_030FC(Mtx4F* arg0, Vec3F* arg1, Vec3F* arg2);
f32 func_FMTX_03180(Mtx4F* m, Vec3F* dst, Vec3F* src);
void func_FMTX_03248(Mtx4F* m, Vec3F* dst, Vec3F* src);
void func_FMTX_03290(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2);
void func_FMTX_03480(Mtx4F* m, Vec3F* pivot, f32 qx, f32 qy, f32 qz, f32 qw);
void func_FMTX_03568(Mtx4F* m, Vec3F* pivot, Vec3F* axis, f32 s, f32 c);
void func_FMTX_03648(Mtx4F* dst);

// IDO's assembler breaks scheduling ties by source line: the 'MATH'
// lookup must carry the first table store's line; the second #line restores real numbering.
void func_FMTX_00000(FmtxInterface* iface) {
    func_800019A8(iface);
    iface->unk04 = (void*)func_FMTX_0034C;
    iface->unk08 = (void*)func_FMTX_00370;
    iface->unk0C = (void*)uvMat4Copy;
    iface->unk10 = (void*)uvMat4CopyXYZ;
    iface->unk14 = (void*)uvMat4CopyL2F;
    iface->unk18 = (void*)func_FMTX_00894;
    iface->unk1C = (void*)uvMat4SetIdentity;
    iface->unk20 = (void*)uvMat4MulBA;
    iface->unk24 = (void*)func_FMTX_00FF8;
    iface->unk00 = (void*)func_FMTX_00310;
    iface->unk50 = (void*)uvMat4SetFrustrum;
    iface->unk54 = (void*)func_FMTX_02038;
    iface->unkA0 = (void*)func_FMTX_02EFC;
    iface->unk58 = (void*)func_FMTX_02110;
    iface->unkA4 = (void*)func_FMTX_02F2C;
    iface->unk5C = (void*)func_FMTX_021E0;
    iface->unkA8 = (void*)func_FMTX_02F5C;
    iface->unk60 = (void*)func_FMTX_0246C;
    iface->unkAC = (void*)func_FMTX_03020;
    iface->unk64 = (void*)func_FMTX_02628;
    iface->unkB0 = (void*)func_FMTX_030FC;
    iface->unk68 = (void*)func_FMTX_027CC;
    iface->unkB4 = (void*)func_FMTX_03180;
    iface->unk6C = (void*)func_FMTX_02858;
    iface->unkB8 = (void*)func_FMTX_03248;
    iface->unk70 = (void*)func_FMTX_028DC;
    iface->unkBC = (void*)func_FMTX_03290;
    iface->unk74 = (void*)func_FMTX_02908;
    iface->unkC0 = (void*)func_FMTX_03480;
    iface->unkC4 = (void*)func_FMTX_03568;
    iface->unk28 = (void*)func_FMTX_01000;
    iface->unk2C = (void*)func_FMTX_01408;
    iface->unk30 = (void*)func_FMTX_014D0;
    iface->unk78 = (void*)func_FMTX_029B8;
    iface->unk34 = (void*)func_FMTX_01580;
    iface->unk7C = (void*)func_FMTX_029DC;
    iface->unkC8 = (void*)func_FMTX_03648;
    iface->unk38 = (void*)uvMat4InvertTranslationRotation;
    iface->unk80 = (void*)func_FMTX_02B30;
    iface->unk3C = (void*)func_FMTX_01790;
    iface->unk84 = (void*)func_FMTX_02D40;
    iface->unk40 = (void*)func_FMTX_01B88;
    iface->unk88 = (void*)func_FMTX_02D84;
    iface->unk44 = (void*)func_FMTX_01C3C;
    iface->unk8C = (void*)func_FMTX_02DB0;
    iface->unk48 = (void*)uvMat4LocalToWorld;
    iface->unk90 = (void*)func_FMTX_02DFC;
    iface->unk4C = (void*)func_FMTX_01DA8;
    iface->unk94 = (void*)func_FMTX_02E2C;
    iface->unk98 = (void*)func_FMTX_02E7C;
    iface->unk9C = (void*)func_FMTX_02EAC;
#line 206
    D_FMTX_B00000 = func_80003520('MATH');
#line 260
    D_FMTX_B00004 = func_80003520('FVEC');
    D_FMTX_B00008 = func_80003520('IMTX');
    uvMat4SetIdentity(&D_FMTX_B00050);
    uvMat4SetIdentity(&D_FMTX_B00010);
    uvMat4SetIdentity(&D_FMTX_B00090);
    D_FMTX_B000D0 = D_FMTX_B000D4 = D_FMTX_B000D8 = 0.0f;
}

void func_FMTX_00310(void) {
    func_80003760('MATH');
    func_80003760('FVEC');
    func_80003760('IMTX');
}

void func_FMTX_0034C(f32 x, f32 y, f32 z) {
    D_FMTX_B000D0 = x;
    D_FMTX_B000D4 = y;
    D_FMTX_B000D8 = z;
}

void func_FMTX_00370(Mtx4F* dst, Mtx4F* src) {
    dst->m[0][0] = src->m[0][0] + src->m[0][3] * -D_FMTX_B000D0;
    dst->m[0][1] = src->m[0][1] + src->m[0][3] * -D_FMTX_B000D4;
    dst->m[0][2] = src->m[0][2] + src->m[0][3] * -D_FMTX_B000D8;
    dst->m[1][0] = src->m[1][0] + src->m[1][3] * -D_FMTX_B000D0;
    dst->m[1][1] = src->m[1][1] + src->m[1][3] * -D_FMTX_B000D4;
    dst->m[1][2] = src->m[1][2] + src->m[1][3] * -D_FMTX_B000D8;
    dst->m[2][0] = src->m[2][0] + src->m[2][3] * -D_FMTX_B000D0;
    dst->m[2][1] = src->m[2][1] + src->m[2][3] * -D_FMTX_B000D4;
    dst->m[2][2] = src->m[2][2] + src->m[2][3] * -D_FMTX_B000D8;
    dst->m[3][0] = src->m[3][0] + src->m[3][3] * -D_FMTX_B000D0;
    dst->m[3][1] = src->m[3][1] + src->m[3][3] * -D_FMTX_B000D4;
    dst->m[3][2] = src->m[3][2] + src->m[3][3] * -D_FMTX_B000D8;
    if (dst != src) {
        dst->m[0][3] = src->m[0][3];
        dst->m[1][3] = src->m[1][3];
        dst->m[2][3] = src->m[2][3];
        dst->m[3][3] = src->m[3][3];
    }
}


void uvMat4Copy(Mtx4F* dst, Mtx4F* src) {
    dst->m[0][0] = src->m[0][0];
    dst->m[0][1] = src->m[0][1];
    dst->m[0][2] = src->m[0][2];
    dst->m[0][3] = src->m[0][3];

    dst->m[1][0] = src->m[1][0];
    dst->m[1][1] = src->m[1][1];
    dst->m[1][2] = src->m[1][2];
    dst->m[1][3] = src->m[1][3];

    dst->m[2][0] = src->m[2][0];
    dst->m[2][1] = src->m[2][1];
    dst->m[2][2] = src->m[2][2];
    dst->m[2][3] = src->m[2][3];

    dst->m[3][0] = src->m[3][0];
    dst->m[3][1] = src->m[3][1];
    dst->m[3][2] = src->m[3][2];
    dst->m[3][3] = src->m[3][3];
}

void uvMat4CopyXYZ(Mtx4F* dst, Mtx4F* src) {
    dst->m[0][0] = src->m[0][0];
    dst->m[0][1] = src->m[0][1];
    dst->m[0][2] = src->m[0][2];

    dst->m[1][0] = src->m[1][0];
    dst->m[1][1] = src->m[1][1];
    dst->m[1][2] = src->m[1][2];

    dst->m[2][0] = src->m[2][0];
    dst->m[2][1] = src->m[2][1];
    dst->m[2][2] = src->m[2][2];
}

void uvMat4CopyL2F(Mtx4F* dst, Mtx src) {
    Mtx4F* dst2 = dst;
    s32 pad;
    Mtx4F sp18;

    if (dst2 == (Mtx4F*)&src) {
        dst2 = &sp18;
    }
    dst2->m[0][0] = L2F(src, 0, 0);
    dst2->m[0][1] = L2F(src, 0, 1);
    dst2->m[0][2] = L2F(src, 0, 2);
    dst2->m[0][3] = L2F(src, 0, 3);
    dst2->m[1][0] = L2F(src, 1, 0);
    dst2->m[1][1] = L2F(src, 1, 1);
    dst2->m[1][2] = L2F(src, 1, 2);
    dst2->m[1][3] = L2F(src, 1, 3);
    dst2->m[2][0] = L2F(src, 2, 0);
    dst2->m[2][1] = L2F(src, 2, 1);
    dst2->m[2][2] = L2F(src, 2, 2);
    dst2->m[2][3] = L2F(src, 2, 3);
    dst2->m[3][0] = L2F(src, 3, 0);
    dst2->m[3][1] = L2F(src, 3, 1);
    dst2->m[3][2] = L2F(src, 3, 2);
    dst2->m[3][3] = L2F(src, 3, 3);

    if (dst2 == (Mtx4F*)&src) {
        uvMat4Copy(dst, &sp18);
    }
}

void func_FMTX_00894(Mtx* dst, Mtx4F* src) {
    Mtx_u* dst2;
    Mtx spA0;
    s32 xx;
    s32 yx;
    s32 zx;
    s32 wx;
    s32 xy;
    s32 yy;
    s32 zy;
    s32 wy;
    s32 xz;
    s32 yz;
    s32 zz;
    s32 wz;
    s32 xw;
    s32 yw;
    s32 zw;
    s32 ww;

    dst2 = (Mtx_u*)dst;
    if ((Mtx4F*)dst2 == src) {
        dst2 = (Mtx_u*)&spA0;
    }
    xx = (s32)((src->m[0][0] * 65536.0f) + 0.5f);
    dst2->i[0][0] = xx >> 0x10;
    dst2->f[0][0] = xx & 0xFFFF;
    yx = (s32)((src->m[0][1] * 65536.0f) + 0.5f);
    dst2->i[0][1] = yx >> 0x10;
    dst2->f[0][1] = yx & 0xFFFF;
    zx = (s32)((src->m[0][2] * 65536.0f) + 0.5f);
    dst2->i[0][2] = zx >> 0x10;
    dst2->f[0][2] = zx & 0xFFFF;
    wx = (s32)((src->m[0][3] * 65536.0f) + 0.5f);
    dst2->i[0][3] = wx >> 0x10;
    dst2->f[0][3] = wx & 0xFFFF;
    xy = (s32)((src->m[1][0] * 65536.0f) + 0.5f);
    dst2->i[1][0] = xy >> 0x10;
    dst2->f[1][0] = xy & 0xFFFF;
    yy = (s32)((src->m[1][1] * 65536.0f) + 0.5f);
    dst2->i[1][1] = yy >> 0x10;
    dst2->f[1][1] = yy & 0xFFFF;
    zy = (s32)((src->m[1][2] * 65536.0f) + 0.5f);
    dst2->i[1][2] = zy >> 0x10;
    dst2->f[1][2] = zy & 0xFFFF;
    wy = (s32)((src->m[1][3] * 65536.0f) + 0.5f);
    dst2->i[1][3] = wy >> 0x10;
    dst2->f[1][3] = wy & 0xFFFF;
    xz = (s32)((src->m[2][0] * 65536.0f) + 0.5f);
    dst2->i[2][0] = xz >> 0x10;
    dst2->f[2][0] = xz & 0xFFFF;
    yz = (s32)((src->m[2][1] * 65536.0f) + 0.5f);
    dst2->i[2][1] = yz >> 0x10;
    dst2->f[2][1] = yz & 0xFFFF;
    zz = (s32)((src->m[2][2] * 65536.0f) + 0.5f);
    dst2->i[2][2] = zz >> 0x10;
    dst2->f[2][2] = zz & 0xFFFF;
    wz = (s32)((src->m[2][3] * 65536.0f) + 0.5f);
    dst2->i[2][3] = wz >> 0x10;
    dst2->f[2][3] = wz & 0xFFFF;
    xw = (s32)((src->m[3][0] * 65536.0f) + 0.5f);
    dst2->i[3][0] = xw >> 0x10;
    dst2->f[3][0] = xw & 0xFFFF;
    yw = (s32)((src->m[3][1] * 65536.0f) + 0.5f);
    dst2->i[3][1] = yw >> 0x10;
    dst2->f[3][1] = yw & 0xFFFF;
    zw = (s32)((src->m[3][2] * 65536.0f) + 0.5f);
    dst2->i[3][2] = zw >> 0x10;
    dst2->f[3][2] = zw & 0xFFFF;
    ww = (s32)((src->m[3][3] * 65536.0f) + 0.5f);
    dst2->i[3][3] = ww >> 0x10;
    dst2->f[3][3] = ww & 0xFFFF;
    if ((Mtx4F*)dst2 == src) {
        D_FMTX_B00008->copyL(dst, spA0);
    }
}

void uvMat4SetIdentity(Mtx4F* dst) {
    dst->m[0][0] = 1.0f;
    dst->m[0][1] = 0.0f;
    dst->m[0][2] = 0.0f;
    dst->m[0][3] = 0.0f;

    dst->m[1][0] = 0.0f;
    dst->m[1][1] = 1.0f;
    dst->m[1][2] = 0.0f;
    dst->m[1][3] = 0.0f;

    dst->m[2][0] = 0.0f;
    dst->m[2][1] = 0.0f;
    dst->m[2][2] = 1.0f;
    dst->m[2][3] = 0.0f;

    dst->m[3][0] = 0.0f;
    dst->m[3][1] = 0.0f;
    dst->m[3][2] = 0.0f;
    dst->m[3][3] = 1.0f;
}

void uvMat4MulBA(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2) {
    float unused1, unused2; // stack
    Mtx4F* pdst;
    Mtx4F temp;

    pdst = dst;
    if (src1 == dst || src2 == dst) {
        pdst = &temp;
    }
    pdst->m[0][0] = src2->m[0][0] * src1->m[0][0] + src2->m[0][1] * src1->m[1][0] + src2->m[0][2] * src1->m[2][0] + src2->m[0][3] * src1->m[3][0];
    pdst->m[0][1] = src2->m[0][0] * src1->m[0][1] + src2->m[0][1] * src1->m[1][1] + src2->m[0][2] * src1->m[2][1] + src2->m[0][3] * src1->m[3][1];
    pdst->m[0][2] = src2->m[0][0] * src1->m[0][2] + src2->m[0][1] * src1->m[1][2] + src2->m[0][2] * src1->m[2][2] + src2->m[0][3] * src1->m[3][2];
    pdst->m[0][3] = src2->m[0][0] * src1->m[0][3] + src2->m[0][1] * src1->m[1][3] + src2->m[0][2] * src1->m[2][3] + src2->m[0][3] * src1->m[3][3];
    pdst->m[1][0] = src2->m[1][0] * src1->m[0][0] + src2->m[1][1] * src1->m[1][0] + src2->m[1][2] * src1->m[2][0] + src2->m[1][3] * src1->m[3][0];
    pdst->m[1][1] = src2->m[1][0] * src1->m[0][1] + src2->m[1][1] * src1->m[1][1] + src2->m[1][2] * src1->m[2][1] + src2->m[1][3] * src1->m[3][1];
    pdst->m[1][2] = src2->m[1][0] * src1->m[0][2] + src2->m[1][1] * src1->m[1][2] + src2->m[1][2] * src1->m[2][2] + src2->m[1][3] * src1->m[3][2];
    pdst->m[1][3] = src2->m[1][0] * src1->m[0][3] + src2->m[1][1] * src1->m[1][3] + src2->m[1][2] * src1->m[2][3] + src2->m[1][3] * src1->m[3][3];
    pdst->m[2][0] = src2->m[2][0] * src1->m[0][0] + src2->m[2][1] * src1->m[1][0] + src2->m[2][2] * src1->m[2][0] + src2->m[2][3] * src1->m[3][0];
    pdst->m[2][1] = src2->m[2][0] * src1->m[0][1] + src2->m[2][1] * src1->m[1][1] + src2->m[2][2] * src1->m[2][1] + src2->m[2][3] * src1->m[3][1];
    pdst->m[2][2] = src2->m[2][0] * src1->m[0][2] + src2->m[2][1] * src1->m[1][2] + src2->m[2][2] * src1->m[2][2] + src2->m[2][3] * src1->m[3][2];
    pdst->m[2][3] = src2->m[2][0] * src1->m[0][3] + src2->m[2][1] * src1->m[1][3] + src2->m[2][2] * src1->m[2][3] + src2->m[2][3] * src1->m[3][3];
    pdst->m[3][0] = src2->m[3][0] * src1->m[0][0] + src2->m[3][1] * src1->m[1][0] + src2->m[3][2] * src1->m[2][0] + src2->m[3][3] * src1->m[3][0];
    pdst->m[3][1] = src2->m[3][0] * src1->m[0][1] + src2->m[3][1] * src1->m[1][1] + src2->m[3][2] * src1->m[2][1] + src2->m[3][3] * src1->m[3][1];
    pdst->m[3][2] = src2->m[3][0] * src1->m[0][2] + src2->m[3][1] * src1->m[1][2] + src2->m[3][2] * src1->m[2][2] + src2->m[3][3] * src1->m[3][2];
    pdst->m[3][3] = src2->m[3][0] * src1->m[0][3] + src2->m[3][1] * src1->m[1][3] + src2->m[3][2] * src1->m[2][3] + src2->m[3][3] * src1->m[3][3];
    if (src1 == dst || src2 == dst) {
        uvMat4Copy(dst, &temp);
    }
}

void func_FMTX_00FF8(Mtx4F* arg0) {
}

// uvMat4RotateAxis, with sine and cosine taken through the MATH interface
void func_FMTX_01000(Mtx4F* dst, float angle, char axis) {
    float sp6C;
    float fv0;
    float unused1;
    float unused2;
    Mtx4F temp;

    if (angle != 0.0f) {
        sp6C = D_FMTX_B00000->sinF(angle);
        fv0 = D_FMTX_B00000->cosF(angle);
        switch (axis) {
        case 'x':
            temp.m[0][0] = dst->m[0][0];
            temp.m[0][1] = dst->m[0][1];
            temp.m[0][2] = dst->m[0][2];
            temp.m[0][3] = dst->m[0][3];
            temp.m[1][0] = (fv0 * dst->m[1][0]) + (sp6C * dst->m[2][0]);
            temp.m[1][1] = (fv0 * dst->m[1][1]) + (sp6C * dst->m[2][1]);
            temp.m[1][2] = (fv0 * dst->m[1][2]) + (sp6C * dst->m[2][2]);
            temp.m[1][3] = (fv0 * dst->m[1][3]) + (sp6C * dst->m[2][3]);
            temp.m[2][0] = (fv0 * dst->m[2][0]) - (sp6C * dst->m[1][0]);
            temp.m[2][1] = (fv0 * dst->m[2][1]) - (sp6C * dst->m[1][1]);
            temp.m[2][2] = (fv0 * dst->m[2][2]) - (sp6C * dst->m[1][2]);
            temp.m[2][3] = (fv0 * dst->m[2][3]) - (sp6C * dst->m[1][3]);
            temp.m[3][0] = dst->m[3][0];
            temp.m[3][1] = dst->m[3][1];
            temp.m[3][2] = dst->m[3][2];
            temp.m[3][3] = dst->m[3][3];
            break;
        case 'y':
            temp.m[0][0] = (fv0 * dst->m[0][0]) - (sp6C * dst->m[2][0]);
            temp.m[0][1] = (fv0 * dst->m[0][1]) - (sp6C * dst->m[2][1]);
            temp.m[0][2] = (fv0 * dst->m[0][2]) - (sp6C * dst->m[2][2]);
            temp.m[0][3] = (fv0 * dst->m[0][3]) - (sp6C * dst->m[2][3]);
            temp.m[1][0] = dst->m[1][0];
            temp.m[1][1] = dst->m[1][1];
            temp.m[1][2] = dst->m[1][2];
            temp.m[1][3] = dst->m[1][3];
            temp.m[2][0] = (sp6C * dst->m[0][0]) + (fv0 * dst->m[2][0]);
            temp.m[2][1] = (sp6C * dst->m[0][1]) + (fv0 * dst->m[2][1]);
            temp.m[2][2] = (sp6C * dst->m[0][2]) + (fv0 * dst->m[2][2]);
            temp.m[2][3] = (sp6C * dst->m[0][3]) + (fv0 * dst->m[2][3]);
            temp.m[3][0] = dst->m[3][0];
            temp.m[3][1] = dst->m[3][1];
            temp.m[3][2] = dst->m[3][2];
            temp.m[3][3] = dst->m[3][3];
            break;
        case 'z':
            temp.m[0][0] = (fv0 * dst->m[0][0]) + (sp6C * dst->m[1][0]);
            temp.m[0][1] = (fv0 * dst->m[0][1]) + (sp6C * dst->m[1][1]);
            temp.m[0][2] = (fv0 * dst->m[0][2]) + (sp6C * dst->m[1][2]);
            temp.m[0][3] = (fv0 * dst->m[0][3]) + (sp6C * dst->m[1][3]);
            temp.m[1][0] = (fv0 * dst->m[1][0]) - (sp6C * dst->m[0][0]);
            temp.m[1][1] = (fv0 * dst->m[1][1]) - (sp6C * dst->m[0][1]);
            temp.m[1][2] = (fv0 * dst->m[1][2]) - (sp6C * dst->m[0][2]);
            temp.m[1][3] = (fv0 * dst->m[1][3]) - (sp6C * dst->m[0][3]);
            temp.m[2][0] = dst->m[2][0];
            temp.m[2][1] = dst->m[2][1];
            temp.m[2][2] = dst->m[2][2];
            temp.m[2][3] = dst->m[2][3];
            temp.m[3][0] = dst->m[3][0];
            temp.m[3][1] = dst->m[3][1];
            temp.m[3][2] = dst->m[3][2];
            temp.m[3][3] = dst->m[3][3];
            break;
        default:
            return;
        }
        uvMat4Copy(dst, &temp);
    }
}

// uvMat4LocalTranslate, done in place
void func_FMTX_01408(Mtx4F* dst, float x, float y, float z) {
    f32 a, b, c, d;

    a = (x * dst->m[0][0]) + (y * dst->m[1][0]) + (z * dst->m[2][0]) + dst->m[3][0];
    b = (x * dst->m[0][1]) + (y * dst->m[1][1]) + (z * dst->m[2][1]) + dst->m[3][1];
    c = (x * dst->m[0][2]) + (y * dst->m[1][2]) + (z * dst->m[2][2]) + dst->m[3][2];
    d = (x * dst->m[0][3]) + (y * dst->m[1][3]) + (z * dst->m[2][3]) + dst->m[3][3];
    dst->m[3][0] = a;
    dst->m[3][1] = b;
    dst->m[3][2] = c;
    dst->m[3][3] = d;
}

// uvMat4Scale, done in place
void func_FMTX_014D0(Mtx4F* dst, float x, float y, float z) {
    dst->m[0][0] *= x;
    dst->m[0][1] *= x;
    dst->m[0][2] *= x;
    dst->m[0][3] *= x;
    dst->m[1][0] *= y;
    dst->m[1][1] *= y;
    dst->m[1][2] *= y;
    dst->m[1][3] *= y;
    dst->m[2][0] *= z;
    dst->m[2][1] *= z;
    dst->m[2][2] *= z;
    dst->m[2][3] *= z;
}

void func_FMTX_01580(Mtx4F* dst, f32 tx, f32 ty, f32 tz, f32 angle0, f32 angle1, f32 angle2, char axis0, char axis1, char axis2, f32 sx, f32 sy, f32 sz) {
    func_FMTX_014D0(dst, sx, sy, sz);
    func_FMTX_01000(dst, angle0, axis0);
    func_FMTX_01000(dst, angle1, axis1);
    func_FMTX_01000(dst, angle2, axis2);
    func_FMTX_01408(dst, tx, ty, tz);
}

void uvMat4InvertTranslationRotation(Mtx4F* dst, Mtx4F* mat2) {
    Mtx4F sp50;
    s32 i;
    s32 j;

    uvMat4Copy(&sp50, mat2);

    for (i = 0; i < 3; i++) {
        for (j = 0; j < i; j++) {
            sp50.m[i][j] = mat2->m[j][i];
            sp50.m[j][i] = mat2->m[i][j];
        }
    }

    sp50.m[3][0] = 0.0f;
    sp50.m[3][1] = 0.0f;
    sp50.m[3][2] = 0.0f;
    func_FMTX_01408(&sp50, -mat2->m[3][0], -mat2->m[3][1], -mat2->m[3][2]);
    uvMat4Copy(dst, &sp50);
}

// affine inverse (the Graphics Gems II "fast matrix inversion" algorithm); FALSE when singular
s32 func_FMTX_01790(Mtx4F* out, Mtx4F* in) {
    f32 det_1;
    f64 pos, neg, temp;

    pos = neg = 0.0;
    temp = in->m[0][0] * in->m[1][1] * in->m[2][2];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }
    temp = in->m[0][1] * in->m[1][2] * in->m[2][0];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }
    temp = in->m[0][2] * in->m[1][0] * in->m[2][1];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }
    temp = -in->m[0][2] * in->m[1][1] * in->m[2][0];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }
    temp = -in->m[0][1] * in->m[1][0] * in->m[2][2];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }
    temp = -in->m[0][0] * in->m[1][2] * in->m[2][1];
    if (temp >= 0.0) {
        pos += temp;
    } else {
        neg += temp;
    }

    if ((pos + neg == 0) || (pos == neg)) {
        return FALSE;
    }

    det_1 = 1.0 / (pos + neg);
    out->m[0][0] = (in->m[1][1] * in->m[2][2] - in->m[1][2] * in->m[2][1]) * det_1;
    out->m[1][0] = -(in->m[1][0] * in->m[2][2] - in->m[1][2] * in->m[2][0]) * det_1;
    out->m[2][0] = (in->m[1][0] * in->m[2][1] - in->m[1][1] * in->m[2][0]) * det_1;
    out->m[0][1] = -(in->m[0][1] * in->m[2][2] - in->m[0][2] * in->m[2][1]) * det_1;
    out->m[1][1] = (in->m[0][0] * in->m[2][2] - in->m[0][2] * in->m[2][0]) * det_1;
    out->m[2][1] = -(in->m[0][0] * in->m[2][1] - in->m[0][1] * in->m[2][0]) * det_1;
    out->m[0][2] = (in->m[0][1] * in->m[1][2] - in->m[0][2] * in->m[1][1]) * det_1;
    out->m[1][2] = -(in->m[0][0] * in->m[1][2] - in->m[0][2] * in->m[1][0]) * det_1;
    out->m[2][2] = (in->m[0][0] * in->m[1][1] - in->m[0][1] * in->m[1][0]) * det_1;

    out->m[3][0] = -(in->m[3][0] * out->m[0][0] + in->m[3][1] * out->m[1][0] + in->m[3][2] * out->m[2][0]);
    out->m[3][1] = -(in->m[3][0] * out->m[0][1] + in->m[3][1] * out->m[1][1] + in->m[3][2] * out->m[2][1]);
    out->m[3][2] = -(in->m[3][0] * out->m[0][2] + in->m[3][1] * out->m[1][2] + in->m[3][2] * out->m[2][2]);

    out->m[2][3] = out->m[1][3] = out->m[0][3] = 0.0f;
    out->m[3][3] = 1.0f;
    return TRUE;
}

void func_FMTX_01B88(Mtx4F* dst, Mtx4F* src) {
    Mtx4F* pdst = dst;
    s32 pad;
    Mtx4F temp;

    if (src == dst) {
        pdst = &temp;
    }
    pdst->m[0][0] = src->m[0][0];
    pdst->m[0][3] = src->m[0][3];
    pdst->m[1][1] = src->m[1][1];
    pdst->m[1][3] = src->m[1][3];
    pdst->m[2][2] = src->m[2][2];
    pdst->m[2][3] = src->m[2][3];
    pdst->m[3][0] = src->m[3][0];
    pdst->m[3][1] = src->m[3][1];
    pdst->m[3][2] = src->m[3][2];
    pdst->m[3][3] = src->m[3][3];
    pdst->m[0][1] = src->m[1][0];
    pdst->m[0][2] = src->m[2][0];
    pdst->m[1][0] = src->m[0][1];
    pdst->m[1][2] = src->m[2][1];
    pdst->m[2][0] = src->m[0][2];
    pdst->m[2][1] = src->m[1][2];
    if (pdst == &temp) {
        uvMat4Copy(dst, &temp);
    }
}

// inv is never read, but declaring it is what gives a and b their registers (f12, f14)
void func_FMTX_01C3C(Mtx4F* dst, Mtx4F* src, f32 a, f32 b) {
    f32 inv = 1.0f / a;
    dst->m[0][0] = src->m[0][0] * (b * (1.0f / a));
    dst->m[0][1] = src->m[0][1] * (b * (1.0f / a));
    dst->m[0][2] = src->m[0][2] * (b * (1.0f / a));
    dst->m[0][3] = src->m[0][3];
    dst->m[1][0] = src->m[1][0] * (b * (1.0f / a));
    dst->m[1][1] = src->m[1][1] * (b * (1.0f / a));
    dst->m[1][2] = src->m[1][2] * (b * (1.0f / a));
    dst->m[1][3] = src->m[1][3];
    dst->m[2][0] = src->m[2][0] * (b * (1.0f / a));
    dst->m[2][1] = src->m[2][1] * (b * (1.0f / a));
    dst->m[2][2] = src->m[2][2] * (b * (1.0f / a));
    dst->m[2][3] = src->m[2][3];
    dst->m[3][0] = src->m[3][0] * (1.0f / a);
    dst->m[3][1] = src->m[3][1] * (1.0f / a);
    dst->m[3][2] = src->m[3][2] * (1.0f / a);
    dst->m[3][3] = src->m[3][3];
}


void uvMat4LocalToWorld(Mtx4F* src, Vec3F* dst, Vec3F* vec2) {
    float x = vec2->f[0];
    float y = vec2->f[1];
    float z = vec2->f[2];
    dst->f[0] = x * src->m[0][0] + y * src->m[1][0] + z * src->m[2][0] + src->m[3][0];
    dst->f[1] = x * src->m[0][1] + y * src->m[1][1] + z * src->m[2][1] + src->m[3][1];
    dst->f[2] = x * src->m[0][2] + y * src->m[1][2] + z * src->m[2][2] + src->m[3][2];
}

// uvMat4UnkOp6, with the vector operations taken through the FVEC interface
void func_FMTX_01DA8(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2) {
    Vec3F v1;
    Vec3F v2;
    Vec3F v3;

    v1.f[0] = src1->m[3][0] - src2->m[3][0];
    v1.f[1] = src1->m[3][1] - src2->m[3][1];
    v1.f[2] = src1->m[3][2] - src2->m[3][2];
    if (D_FMTX_B00004->normal(&v1, &v1) != 0) {
        v2.f[0] = src2->m[2][0];
        v2.f[1] = src2->m[2][1];
        v2.f[2] = src2->m[2][2];
        D_FMTX_B00004->cross(&v3, &v1, &v2);
        if (D_FMTX_B00004->normal(&v3, &v3) == 0) {
            v3.f[0] = src2->m[0][0];
            v3.f[1] = src2->m[0][1];
            v3.f[2] = 0.0f;
            D_FMTX_B00004->normal(&v3, &v3);
        }
        D_FMTX_B00004->cross(&v2, &v3, &v1);
        D_FMTX_B00004->normal(&v2, &v2);
        dst->m[0][0] = v3.f[0];
        dst->m[0][1] = v3.f[1];
        dst->m[0][2] = v3.f[2];
        dst->m[1][0] = v1.f[0];
        dst->m[1][1] = v1.f[1];
        dst->m[1][2] = v1.f[2];
        dst->m[2][0] = v2.f[0];
        dst->m[2][1] = v2.f[1];
        dst->m[2][2] = v2.f[2];
        dst->m[3][0] = src2->m[3][0];
        dst->m[3][1] = src2->m[3][1];
        dst->m[3][2] = src2->m[3][2];
        dst->m[0][3] = 0.0f;
        dst->m[1][3] = 0.0f;
        dst->m[2][3] = 0.0f;
        dst->m[3][3] = 1.0f;
    }
}

void uvMat4SetFrustrum(Mtx4F* dst, float left, float right, float top, float bottom, float near, float far) {
    dst->m[0][0] = (2.0f * near) / (right - left);
    dst->m[1][1] = (2.0f * near) / (bottom - top);
    dst->m[2][0] = (right + left) / (right - left);
    dst->m[2][1] = (bottom + top) / (bottom - top);
    dst->m[2][2] = -(far + near) / (far - near);
    dst->m[2][3] = -1.0f;
    dst->m[3][2] = -((2.0f * near) * far) / (far - near);
    if (0) { } // fakematch
    dst->m[0][1] = dst->m[0][2] = dst->m[0][3] = dst->m[1][0] = dst->m[1][2] = dst->m[1][3] = dst->m[3][0] = dst->m[3][1] = dst->m[3][3] = 0.0f;
}

// uvMat4SetOrtho with near and far planes. The copy `m` of the destination makes its sixteen
// reads free in the optimiser's 20-local-read block cut, so the whole function is one block:
// every float value then interferes with every other, and colouring goes by priority (the zero
// constant first in $f0) instead of creation order.
void func_FMTX_02038(Mtx4F* dst, float left, float right, float top, float bottom, float near, float far) {
    Mtx4F* m = dst;

    m->m[0][0] = 2.0f / (right - left);
    m->m[1][1] = 2.0f / (bottom - top);
    m->m[2][2] = -2.0f / (far - near);
    m->m[3][0] = -(right + left) / (right - left);
    m->m[3][1] = -(bottom + top) / (bottom - top);
    m->m[3][2] = -(far + near) / (far - near);
    m->m[0][1] = 0.0f;
    m->m[0][2] = 0.0f;
    m->m[0][3] = 0.0f;
    m->m[1][0] = 0.0f;
    m->m[1][2] = 0.0f;
    m->m[1][3] = 0.0f;
    m->m[2][0] = 0.0f;
    m->m[2][1] = 0.0f;
    m->m[2][3] = 0.0f;
    m->m[3][3] = 1.0f;
}

// uvMat4SetOrtho followed by a quarter turn about x
void func_FMTX_02110(Mtx4F* dst, float left, float right, float top, float bottom) {
    dst->m[0][0] = 2.0f / (right - left);
    dst->m[1][1] = 2.0f / (bottom - top);
    dst->m[2][2] = -1.0f;
    dst->m[3][0] = -(right + left) / (right - left);
    dst->m[3][1] = -(bottom + top) / (bottom - top);
    dst->m[0][1] = 0.0f;
    dst->m[0][2] = 0.0f;
    dst->m[0][3] = 0.0f;
    dst->m[1][0] = 0.0f;
    dst->m[1][2] = 0.0f;
    dst->m[1][3] = 0.0f;
    dst->m[2][0] = 0.0f;
    dst->m[2][1] = 0.0f;
    dst->m[2][3] = 0.0f;
    dst->m[3][2] = 0.0f;
    dst->m[3][3] = 1.0f;
    func_FMTX_01000(dst, 1.5707962f, 'x');
}

// libultra guLookAtF in single precision, without the guMtxIdentF call
void func_FMTX_021E0(Mtx4F* mf, float xEye, float yEye, float zEye, float xAt, float yAt, float zAt, float xUp, float yUp, float zUp) {
    float len, xLook, yLook, zLook, xRight, yRight, zRight;

    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;

    len = -1.0f / func_80010050(xLook * xLook + yLook * yLook + zLook * zLook);
    xLook *= len;
    yLook *= len;
    zLook *= len;

    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = 1.0f / func_80010050(xRight * xRight + yRight * yRight + zRight * zRight);
    xRight *= len;
    yRight *= len;
    zRight *= len;

    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    len = 1.0f / func_80010050(xUp * xUp + yUp * yUp + zUp * zUp);
    xUp *= len;
    yUp *= len;
    zUp *= len;

    mf->m[0][0] = xRight;
    mf->m[1][0] = yRight;
    mf->m[2][0] = zRight;
    mf->m[3][0] = -(xEye * xRight + yEye * yRight + zEye * zRight);

    mf->m[0][1] = xUp;
    mf->m[1][1] = yUp;
    mf->m[2][1] = zUp;
    mf->m[3][1] = -(xEye * xUp + yEye * yUp + zEye * zUp);

    mf->m[0][2] = xLook;
    mf->m[1][2] = yLook;
    mf->m[2][2] = zLook;
    mf->m[3][2] = -(xEye * xLook + yEye * yLook + zEye * zLook);

    mf->m[0][3] = 0;
    mf->m[1][3] = 0;
    mf->m[2][3] = 0;
    mf->m[3][3] = 1;
}

// uvMat4SetQuaternionRotation, each row renormalised through the FVEC interface
void func_FMTX_0246C(Mtx4F* dst, float arg1, float arg2, float arg3, float arg4) {
    dst->m[0][0] = 1.0f - (2.0f * (SQ(arg2) + SQ(arg3)));
    dst->m[0][1] = 2.0f * (arg1 * arg2 - arg3 * arg4);
    dst->m[0][2] = 2.0f * (arg3 * arg1 + arg2 * arg4);
    D_FMTX_B00004->normal((Vec3F*)dst->m[0], (Vec3F*)dst->m[0]);
    dst->m[1][0] = 2.0f * (arg1 * arg2 + arg3 * arg4);
    dst->m[1][1] = 1.0f - (2.0f * (SQ(arg3) + SQ(arg1)));
    dst->m[1][2] = 2.0f * (arg2 * arg3 - arg1 * arg4);
    D_FMTX_B00004->normal((Vec3F*)dst->m[1], (Vec3F*)dst->m[1]);
    dst->m[2][0] = 2.0f * (arg3 * arg1 - arg2 * arg4);
    dst->m[2][1] = 2.0f * (arg2 * arg3 + arg1 * arg4);
    dst->m[2][2] = 1.0f - (2.0f * (SQ(arg2) + SQ(arg1)));
    D_FMTX_B00004->normal((Vec3F*)dst->m[2], (Vec3F*)dst->m[2]);
}

void func_FMTX_02628(Mtx4F* dst, Vec3F* axis, f32 s, f32 c) {
    f32 t = 1.0f - c;
    f32 xy = axis->f[1] * (axis->f[0] * t);
    f32 yz = axis->f[2] * (axis->f[1] * t);
    f32 zx = axis->f[0] * (axis->f[2] * t);
    Vec3F sv;

    D_FMTX_B00004->scale(&sv, axis, s);
    dst->m[0][0] = axis->f[0] * axis->f[0] * t + c;
    dst->m[0][1] = xy - sv.z;
    dst->m[0][2] = zx + sv.y;
    D_FMTX_B00004->normal((Vec3F*)dst->m[0], (Vec3F*)dst->m[0]);
    dst->m[1][0] = xy + sv.z;
    dst->m[1][1] = axis->f[1] * axis->f[1] * t + c;
    dst->m[1][2] = yz - sv.x;
    D_FMTX_B00004->normal((Vec3F*)dst->m[1], (Vec3F*)dst->m[1]);
    dst->m[2][0] = zx - sv.y;
    dst->m[2][1] = yz + sv.x;
    dst->m[2][2] = axis->f[2] * axis->f[2] * t + c;
    D_FMTX_B00004->normal((Vec3F*)dst->m[2], (Vec3F*)dst->m[2]);
}

void func_FMTX_027CC(Mtx4F* src, u16 flags) {
    Mtx mtx;

    func_FMTX_00894(&mtx, src);
    D_FMTX_B00008->unk20(mtx, flags);
}

void func_FMTX_02858(Mtx4F* src) {
    Mtx mtx;

    func_FMTX_00894(&mtx, src);
    D_FMTX_B00008->unk20(mtx, 3);
}

void func_FMTX_028DC(void) {
    D_FMTX_B00008->unk18();
}

void func_FMTX_02908(Mtx4F* src) {
    Mtx mtx;

    uvMat4Copy(&D_FMTX_B00050, src);
    uvMat4MulBA(&D_FMTX_B00090, &D_FMTX_B00050, &D_FMTX_B00010);
    func_FMTX_00894(&mtx, &D_FMTX_B00090);
    D_FMTX_B00008->unk1C(mtx);
}

void func_FMTX_029B8(Mtx4F* dst) {
    uvMat4Copy(dst, &D_FMTX_B00010);
}

void func_FMTX_029DC(Mtx4F* src) {
    Mtx mtx;
    Mtx4F rot;

    uvMat4Copy(&D_FMTX_B00010, src);
    uvMat4SetIdentity(&rot);
    func_FMTX_01000(&rot, -1.5707962f, 'x');
    uvMat4MulBA(&D_FMTX_B00010, &rot, &D_FMTX_B00010);
    uvMat4MulBA(&D_FMTX_B00090, &D_FMTX_B00050, &D_FMTX_B00010);
    func_FMTX_00894(&mtx, &D_FMTX_B00090);
    D_FMTX_B00008->unk1C(mtx);
    D_FMTX_B00008->unk08(&mtx);
    D_FMTX_B00008->unk14(mtx);
}

// Pilotwings 64 func_8034AD6C (code_D1ED0.c) taking radians, sine and cosine through MATH
void func_FMTX_02B30(Mtx4F* arg3, f32 arg0, f32 arg1, f32 arg2) {
    f32 var_fs2;
    f32 var_fs3;
    f32 var_fa1;
    f32 sp5C;
    f32 var_fs1;
    f32 sp50;
    f32 var_ft4;
    f32 var_ft5;

    if (arg0 == 0.0f) {
        var_fs2 = 1.0f;
        var_fs3 = 0.0f;
    } else {
        var_fs3 = D_FMTX_B00000->sinF(arg0);
        var_fs2 = D_FMTX_B00000->cosF(arg0);
    }

    if (arg1 == 0.0f) {
        var_fa1 = 1.0f;
        var_fs1 = 0.0f;
    } else {
        var_fs1 = D_FMTX_B00000->sinF(arg1);
        var_fa1 = D_FMTX_B00000->cosF(arg1);
    }

    if (arg2 == 0.0f) {
        sp5C = 1.0f;
        sp50 = 0.0f;
        var_ft4 = sp50 * var_fs1;
        var_ft5 = sp5C * var_fs1;
    } else {
        sp50 = D_FMTX_B00000->sinF(arg2);
        sp5C = D_FMTX_B00000->cosF(arg2);
        var_ft4 = sp50 * var_fs1;
        var_ft5 = sp5C * var_fs1;
    }

    arg3->m[0][0] = (sp5C * var_fs2) - (var_ft4 * var_fs3);
    arg3->m[1][0] = -var_fa1 * var_fs3;
    arg3->m[2][0] = (sp50 * var_fs2) + (var_ft5 * var_fs3);
    arg3->m[3][0] = 0.0f;
    arg3->m[0][1] = (sp5C * var_fs3) + (var_ft4 * var_fs2);
    arg3->m[1][1] = var_fa1 * var_fs2;
    arg3->m[2][1] = (sp50 * var_fs3) - (var_ft5 * var_fs2);
    arg3->m[3][1] = 0.0f;
    arg3->m[0][2] = -sp50 * var_fa1;
    arg3->m[1][2] = var_fs1;
    arg3->m[2][2] = sp5C * var_fa1;
    arg3->m[3][2] = 0.0f;
    arg3->m[0][3] = 0.0f;
    arg3->m[1][3] = 0.0f;
    arg3->m[2][3] = 0.0f;
    arg3->m[3][3] = 1.0f;
}

void func_FMTX_02D40(Mtx4F* m, f32 x, f32 y, f32 z) {
    D_FMTX_B00004->set(m->m[3], x, y, z);
}

void func_FMTX_02D84(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[0]);
}

void func_FMTX_02DB0(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[0]);
    D_FMTX_B00004->unk48(dst, dst);
}

void func_FMTX_02DFC(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[1]);
}

void func_FMTX_02E2C(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[1]);
    D_FMTX_B00004->unk48(dst, dst);
}

void func_FMTX_02E7C(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[2]);
}

void func_FMTX_02EAC(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[2]);
    D_FMTX_B00004->unk48(dst, dst);
}

void func_FMTX_02EFC(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[1]);
}

void func_FMTX_02F2C(Vec3F* dst, Mtx4F* m) {
    D_FMTX_B00004->copy(dst, (Vec3F*)m->m[3]);
}

void func_FMTX_02F5C(Mtx4F* m, f32* x, f32* y, f32* z) {
    *x = D_FMTX_B00000->atan2F(-m->m[1][0], m->m[1][1]);
    *y = D_FMTX_B00000->atan2F(m->m[1][2], D_FMTX_B00000->sqrtF(SQ(m->m[1][0]) + SQ(m->m[1][1])));
    *z = D_FMTX_B00000->atan2F(-m->m[0][2], m->m[2][2]);
}

void func_FMTX_03020(Mtx4F* m, Vec3F* pos, Vec3F* rot) {
    rot->f[0] = D_FMTX_B00000->atan2F(-m->m[1][0], m->m[1][1]);
    rot->f[1] = D_FMTX_B00000->atan2F(m->m[1][2], D_FMTX_B00000->sqrtF(SQ(m->m[1][0]) + SQ(m->m[1][1])));
    rot->f[2] = D_FMTX_B00000->atan2F(-m->m[0][2], m->m[2][2]);
    pos->f[0] = m->m[3][0];
    pos->f[1] = m->m[3][1];
    pos->f[2] = m->m[3][2];
}

void func_FMTX_030FC(Mtx4F* arg0, Vec3F* arg1, Vec3F* arg2) {
    f32 x = arg2->f[0];
    f32 y = arg2->f[1];
    f32 z = arg2->f[2];
    arg1->f[0] = (x * arg0->m[0][0]) + (y * arg0->m[1][0]) + (z * arg0->m[2][0]);
    arg1->f[1] = (x * arg0->m[0][1]) + (y * arg0->m[1][1]) + (z * arg0->m[2][1]);
    arg1->f[2] = (x * arg0->m[0][2]) + (y * arg0->m[1][2]) + (z * arg0->m[2][2]);
}

f32 func_FMTX_03180(Mtx4F* m, Vec3F* dst, Vec3F* src) {
    f32 x = src->f[0];
    f32 y = src->f[1];
    f32 z = src->f[2];

    dst->f[0] = x * m->m[0][0] + y * m->m[1][0] + z * m->m[2][0] + m->m[3][0];
    dst->f[1] = x * m->m[0][1] + y * m->m[1][1] + z * m->m[2][1] + m->m[3][1];
    dst->f[2] = x * m->m[0][2] + y * m->m[1][2] + z * m->m[2][2] + m->m[3][2];
    return x * m->m[0][3] + y * m->m[1][3] + z * m->m[2][3] + m->m[3][3];
}

void func_FMTX_03248(Mtx4F* m, Vec3F* dst, Vec3F* src) {
    f32 x = src->f[0];
    f32 y = src->f[1];

    dst->f[0] = x * m->m[0][0] + y * m->m[1][0];
    dst->f[1] = x * m->m[0][1] + y * m->m[1][1];
    dst->f[2] = 0.0f;
}

void func_FMTX_03290(Mtx4F* dst, Mtx4F* src1, Mtx4F* src2) {
    float unused1, unused2; // stack
    Mtx4F* pdst;
    Mtx4F temp;

    pdst = dst;
    if (src1 == dst || src2 == dst) {
        pdst = &temp;
    }
    pdst->m[0][0] = src2->m[0][0] * src1->m[0][0] + src2->m[0][1] * src1->m[1][0] + src2->m[0][2] * src1->m[2][0];
    pdst->m[0][1] = src2->m[0][0] * src1->m[0][1] + src2->m[0][1] * src1->m[1][1] + src2->m[0][2] * src1->m[2][1];
    pdst->m[0][2] = src2->m[0][0] * src1->m[0][2] + src2->m[0][1] * src1->m[1][2] + src2->m[0][2] * src1->m[2][2];
    pdst->m[1][0] = src2->m[1][0] * src1->m[0][0] + src2->m[1][1] * src1->m[1][0] + src2->m[1][2] * src1->m[2][0];
    pdst->m[1][1] = src2->m[1][0] * src1->m[0][1] + src2->m[1][1] * src1->m[1][1] + src2->m[1][2] * src1->m[2][1];
    pdst->m[1][2] = src2->m[1][0] * src1->m[0][2] + src2->m[1][1] * src1->m[1][2] + src2->m[1][2] * src1->m[2][2];
    pdst->m[2][0] = src2->m[2][0] * src1->m[0][0] + src2->m[2][1] * src1->m[1][0] + src2->m[2][2] * src1->m[2][0];
    pdst->m[2][1] = src2->m[2][0] * src1->m[0][1] + src2->m[2][1] * src1->m[1][1] + src2->m[2][2] * src1->m[2][1];
    pdst->m[2][2] = src2->m[2][0] * src1->m[0][2] + src2->m[2][1] * src1->m[1][2] + src2->m[2][2] * src1->m[2][2];
    if (src1 == dst || src2 == dst) {
        uvMat4CopyXYZ(dst, &temp);
    }
}

void func_FMTX_03480(Mtx4F* m, Vec3F* pivot, f32 qx, f32 qy, f32 qz, f32 qw) {
    Mtx4F rot;
    Mtx4F quat;
    Vec3F before;
    Vec3F local;

    D_FMTX_B00004->copy(&local, pivot);
    uvMat4LocalToWorld(m, &before, &local);
    func_FMTX_0246C(&quat, qx, qy, qz, qw);
    func_FMTX_01B88(&rot, &quat);
    func_FMTX_03290(&rot, m, &rot);
    uvMat4CopyXYZ(m, &rot);
    uvMat4LocalToWorld(m, &local, &local);
    D_FMTX_B00004->sub(&before, &before, &local);
    D_FMTX_B00004->add((Vec3F*)m->m[3], (Vec3F*)m->m[3], &before);
}

void func_FMTX_03568(Mtx4F* m, Vec3F* pivot, Vec3F* axis, f32 s, f32 c) {
    Mtx4F rot;
    Mtx4F axisRot;
    Vec3F before;
    Vec3F local;

    D_FMTX_B00004->copy(&local, pivot);
    uvMat4LocalToWorld(m, &before, &local);
    func_FMTX_02628(&axisRot, axis, s, c);
    func_FMTX_01B88(&rot, &axisRot);
    func_FMTX_03290(&rot, m, &rot);
    uvMat4CopyXYZ(m, &rot);
    uvMat4LocalToWorld(m, &local, &local);
    D_FMTX_B00004->sub(&before, &before, &local);
    D_FMTX_B00004->add((Vec3F*)m->m[3], (Vec3F*)m->m[3], &before);
}

void func_FMTX_03648(Mtx4F* dst) {
    uvMat4Copy(dst, &D_FMTX_B00090);
}

// module descriptor: interface size, then the entry
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FmtxInterface*);
    s32 unk8;
} D_FMTX_D00000 = { 0xCC, 0, func_FMTX_00000, 0 };

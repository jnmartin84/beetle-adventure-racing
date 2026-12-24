// uvimtx_rom.o: engine fixed-point matrix module (IMTX)
// uvMat4CopyL and uvMat4SetIdentityL are unchanged from Pilotwings 64's src/kernel/matrix.c
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"

// fixed-point matrix seen as its integer and fraction halves
typedef struct {
    s16 i[4][4];
    s16 f[4][4];
} MtxParts;

// GMGR module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    Gfx **(*unk08)(void); // display list head (INFERRED from its use)
    void (*unk0C)(void);
    s32 (*unk10)(s32);
} GmgrInterface;

// CBCK module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(s32, void (*)(s32), s32, s32); // registers a callback (INFERRED)
    void (*unk14)(s32, void (*)(s32));           // removes it (INFERRED)
} CbckInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern s16 *func_80003B64(s32 id);
extern void *func_80002F6C(s32 size, s32 align);
extern void func_800031A8(void *ptr);

static s32 D_IMTX_B00000[2];
static s32 D_IMTX_B00008[2];
static GmgrInterface *D_IMTX_B00010;
static CbckInterface *D_IMTX_B00014;
static s16 D_IMTX_B00018;
static s16 D_IMTX_B0001A;
static s16 D_IMTX_B0001C;
static Mtx *D_IMTX_B00020[2];

void func_IMTX_0018C(void);
void func_IMTX_0020C(s32 arg0);
void uvMat4CopyL(Mtx *dst, Mtx src);
void uvMat4SetIdentityL(Mtx *dst);
void func_IMTX_00324(Mtx src);
void func_IMTX_00338(Mtx *dst, Mtx src);
Mtx *func_IMTX_00410(Mtx src);
void func_IMTX_0048C(void);
Mtx *func_IMTX_004D8(Mtx src);
Mtx *func_IMTX_00554(Mtx src, u16 flags);
void func_IMTX_0062C(Mtx *mtx, u16 flags);
s32 func_IMTX_006E0(s32 which);

// interface table the loader allocates in front of the module (COMM header size 0x30)
typedef struct {
    void (*unk00)(void);
    void (*copyL)(Mtx *, Mtx);
    void (*setIdentityL)(Mtx *);
    void (*unk0C)(Mtx);
    void (*unk10)(Mtx *, Mtx);
    Mtx *(*unk14)(Mtx);
    void (*unk18)(void);
    Mtx *(*unk1C)(Mtx);
    Mtx *(*unk20)(Mtx, u16);
    void (*unk24)(Mtx *, u16);
    s32 (*unk28)(s32);
} ImtxInterface;

void func_IMTX_00000(ImtxInterface *iface) {
    s16 *config;

    func_800019A8(iface);
    iface->unk00 = func_IMTX_0018C;
    iface->unk28 = func_IMTX_006E0;
    iface->copyL = uvMat4CopyL;
    iface->setIdentityL = uvMat4SetIdentityL;
    iface->unk0C = func_IMTX_00324;
    iface->unk10 = func_IMTX_00338;
    iface->unk14 = func_IMTX_00410;
    iface->unk18 = func_IMTX_0048C;
    iface->unk1C = func_IMTX_004D8;
    iface->unk20 = func_IMTX_00554;
    iface->unk24 = func_IMTX_0062C;
    config = func_80003B64(8);
    if (config == NULL) {
        D_IMTX_B00018 = 100;
    } else if (*config != 0) {
        D_IMTX_B00018 = *config;
    } else {
        D_IMTX_B00018 = 100;
    }
    D_IMTX_B00010 = func_80003520('GMGR');
    D_IMTX_B00014 = func_80003520('CBCK');
    D_IMTX_B00020[0] = func_80002F6C(D_IMTX_B00018 * (s32)sizeof(Mtx), 16);
    D_IMTX_B00020[1] = func_80002F6C(D_IMTX_B00018 * (s32)sizeof(Mtx), 16);
    D_IMTX_B00014->unk10(D_IMTX_B00010->unk10(1), func_IMTX_0020C, 0, 0);
}

void func_IMTX_0018C(void) {
    func_800031A8(D_IMTX_B00020[0]);
    func_800031A8(D_IMTX_B00020[1]);
    D_IMTX_B00014->unk14(D_IMTX_B00010->unk10(1), func_IMTX_0020C);
    func_80003760('GMGR');
    func_80003760('CBCK');
}

void func_IMTX_0020C(s32 arg0) {
    D_IMTX_B0001A ^= 1;
    D_IMTX_B00000[D_IMTX_B0001A] = 0;
    D_IMTX_B00008[D_IMTX_B0001A] = 0;
    D_IMTX_B0001C = 0;
}

void uvMat4CopyL(Mtx *dst, Mtx src) {
    dst->m[0][0] = src.m[0][0];
    dst->m[0][1] = src.m[0][1];
    dst->m[0][2] = src.m[0][2];
    dst->m[0][3] = src.m[0][3];
    dst->m[1][0] = src.m[1][0];
    dst->m[1][1] = src.m[1][1];
    dst->m[1][2] = src.m[1][2];
    dst->m[1][3] = src.m[1][3];
    dst->m[2][0] = src.m[2][0];
    dst->m[2][1] = src.m[2][1];
    dst->m[2][2] = src.m[2][2];
    dst->m[2][3] = src.m[2][3];
    dst->m[3][0] = src.m[3][0];
    dst->m[3][1] = src.m[3][1];
    dst->m[3][2] = src.m[3][2];
    dst->m[3][3] = src.m[3][3];
}

void uvMat4SetIdentityL(Mtx *dst) {
    dst->m[0][0] = 0x10000;
    dst->m[0][1] = 0;
    dst->m[0][2] = 1;
    dst->m[0][3] = 0;

    dst->m[1][1] = 0x10000;
    dst->m[1][0] = 0;
    dst->m[1][3] = 1;
    dst->m[1][2] = 0;

    dst->m[2][0] = 0;
    dst->m[2][1] = 0;
    dst->m[2][2] = 0;
    dst->m[2][3] = 0;

    dst->m[3][0] = 0;
    dst->m[3][1] = 0;
    dst->m[3][2] = 0;
    dst->m[3][3] = 0;
}

void func_IMTX_00324(Mtx src) {
}

void func_IMTX_00338(Mtx *dst, Mtx src) {
    MtxParts *dst2 = (MtxParts *)dst;
    MtxParts *s = (MtxParts *)&src;
    Mtx tmp;

    if (dst2 == s) {
        dst2 = (MtxParts *)&tmp;
    }
    dst2->i[0][1] = s->i[1][0];
    dst2->i[0][2] = s->i[2][0];
    dst2->i[1][0] = s->i[0][1];
    dst2->i[1][2] = s->i[2][1];
    dst2->i[2][0] = s->i[0][2];
    dst2->i[2][1] = s->i[1][2];
    dst2->f[0][1] = s->f[1][0];
    dst2->f[0][2] = s->f[2][0];
    dst2->f[1][0] = s->f[0][1];
    dst2->f[1][2] = s->f[2][1];
    dst2->f[2][0] = s->f[0][2];
    dst2->f[2][1] = s->f[1][2];
    if (s == dst2) {
        uvMat4CopyL(dst, tmp);
    }
}

Mtx *func_IMTX_00410(Mtx src) {
    return func_IMTX_00554(src, 2);
}

void func_IMTX_0048C(void) {
    Gfx **dl = D_IMTX_B00010->unk08();

    gSPPopMatrix((*dl)++, G_MTX_MODELVIEW);
}

Mtx *func_IMTX_004D8(Mtx src) {
    return func_IMTX_00554(src, 6);
}

Mtx *func_IMTX_00554(Mtx src, u16 flags) {
    Mtx *dst;

    if (D_IMTX_B0001C >= D_IMTX_B00018) {
        return NULL;
    }
    dst = &D_IMTX_B00020[D_IMTX_B0001A][D_IMTX_B0001C];
    uvMat4CopyL(dst, src);
    D_IMTX_B0001C++;
    func_IMTX_0062C(dst, flags);
    return dst;
}

void func_IMTX_0062C(Mtx *mtx, u16 flags) {
    Gfx **dl = D_IMTX_B00010->unk08();

    gSPMatrix((*dl)++, (u32)mtx + 0x80000000, flags);
    if (!(flags & G_MTX_LOAD)) {
        D_IMTX_B00008[D_IMTX_B0001A]++;
    }
    D_IMTX_B00000[D_IMTX_B0001A]++;
}

s32 func_IMTX_006E0(s32 which) {
    switch (which) {
        case 0:
            return D_IMTX_B00000[1 - D_IMTX_B0001A];
        case 1:
            return D_IMTX_B00008[1 - D_IMTX_B0001A];
        default:
            return 0;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_IMTX_D00000 = { 0x2C, 0, func_IMTX_00000, 0 };

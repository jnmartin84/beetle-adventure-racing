// uvgfxstate_rom.o: engine graphics state module (STAT): the render state word (geometry mode,
// render mode, texture), its stack, look-at and highlight setup, fog, culling and the frame
// counters. Beetle's version of the state half of Pilotwings 64's src/kernel/graphics.c
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md): func_STAT_01498 is uvGfxStateDrawDL,
// func_STAT_017EC uvGfxStateDraw, func_STAT_01CE8 uvGfxResetState, func_STAT_01E60
// uvGfxEnableZBuffer, func_STAT_020F8 uvGfxEnableCull, func_STAT_02218 uvGfxStatePush,
// func_STAT_02254 uvGfxStatePop, func_STAT_01314 uvGfxSetFlags, func_STAT_01354
// uvGfxClearFlags, func_STAT_01398 uvGfxBindTexture, func_STAT_029B8 uvGfxGetCnt,
// func_STAT_0049C uvGfxLookAt and func_STAT_00870 uvGfxClampLook. func_STAT_00C68 is libultra's
// guLookAtHiliteF (src/gu/lookathil.c) without the matrix.
#include "common.h"
#include "kernel.h"
#include "macros.h"

#define GFX_STATE_TEXTURE_MASK 0xFFF
#define GFX_STATE_TEXTURE_NONE 0xFFF

typedef f32 Mtx4F[4][4];

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} Vec3F;

// a draw call: state word, display list and counters
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 state;
    /* 0x08 */ Gfx* dlist;
    /* 0x0C */ s16 unkC; // light set, -1: none
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s16 unk14;
} uvGfxState; // size = 0x18

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x8];
    Gfx** (*getDlist)(void);
    u8 padC[0x10 - 0xC];
    s32 (*unk10)(s32);
    u8 pad14[0x68 - 0x14];
    void* (*unk68)(void);
    void* (*unk6C)(void);
    u8 pad70[0x84 - 0x70];
    u16 (*unk84)(void);
    u16 (*unk88)(void);
} GfxManagerInterface;

// interface table of the texture module (tag TEXT)
typedef struct {
    u8 pad0[0x10];
    s32 (*unk10)(s32);
    void (*unk14)(void);
    s32 (*unk18)(s32);
} TextureInterface;

// interface table of the light module (tag LGHT)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32);
} LightInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*unk10)(s32, void (*)(s32), s32, s32);
    void (*unk14)(s32, void (*)(s32));
} CallbackInterface;

// interface table of the fixed-point matrix module (tag IMTX)
typedef struct {
    u8 pad0[0x28];
    s32 (*unk28)(s32);
} ImtxInterface;

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x38];
    void (*unk38)(Mtx4F*, Mtx4F*);
    u8 pad3C[0x78 - 0x3C];
    void (*unk78)(Mtx4F*);
} FmtxInterface;

// interface table this module fills (COMM header size 0x7C)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32);
    void (*unk08)(Mtx4F*, s32);
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32);
    void (*unk18)(uvGfxState*, s32);
    void (*unk1C)(uvGfxState*, s32);
    void (*unk20)(uvGfxState*, s32);
    void (*unk24)(uvGfxState*, s32, s32);
    s32 (*unk28)(uvGfxState*, s32);
    void (*unk2C)(s32);
    void (*unk30)(s32);
    void (*unk34)(uvGfxState*);
    void (*unk38)(uvGfxState*);
    void (*unk3C)(void);
    void (*unk40)(s32);
    void (*unk44)(f32, f32);
    void (*unk48)(f32*, f32*);
    void (*unk4C)(s32, s32);
    void (*unk50)(void);
    void (*unk54)(void);
    void (*unk58)(void);
    void (*unk5C)(s32, s32, s32, s32, f32, f32, f32, f32);
    s32 (*unk60)(u32);
    void (*unk64)(s32, s32);
    void (*unk68)(s32, Vec3F);
    void (*unk6C)(void);
    s32* unk70;
    s32* unk74;
    s32* unk78;
} GfxStateInterface;

extern void* uvParamGet(s32 id);

static s32 D_STAT_B00000;
static s32 D_STAT_B00004;
static s32 D_STAT_B00008;
static GfxManagerInterface* D_STAT_B0000C;
static void* D_STAT_B00010;
static TextureInterface* D_STAT_B00014;
static LightInterface* D_STAT_B00018;
static CallbackInterface* D_STAT_B0001C;
static ImtxInterface* D_STAT_B00020;
static FmtxInterface* D_STAT_B00024;
static void* D_STAT_B00028;
static s32 D_STAT_B0002C;
static s32 D_STAT_B00030;     // frame index
static s32 D_STAT_B00038[2];  // vertex transforms per frame
static s32 D_STAT_B00040[2];
static s32 D_STAT_B00048[2];  // display lists per frame
static s32 D_STAT_B00050[2];
static s32 D_STAT_B00058[2];
static s32 D_STAT_B00060[2];  // pipe syncs per frame
static s32 D_STAT_B00068[32]; // state stack
static u8 D_STAT_B000E8;      // state stack index
static s32 D_STAT_B000EC;     // look-ats per frame
static s32 D_STAT_B000F0;     // look-ats this frame
static LookAt* D_STAT_B000F8[2];
static s32 D_STAT_B00100;     // highlights per frame
static s32 D_STAT_B00104;     // highlights this frame
static Hilite* D_STAT_B00108[2];

s32 D_STAT_D00000[2] = { -1, -1 };
static u32 D_STAT_D00008 = GFX_STATE_TEXTURE_NONE; // current state word
static s32 D_STAT_D0000C = 0;
static s32 D_STAT_D00010 = 0;
static f32 D_STAT_D00014 = 0.0f; // fog start
static f32 D_STAT_D00018 = 1.0f; // fog end
static s32 D_STAT_D0001C = GFX_STATE_TEXTURE_NONE;
static Vec3F D_STAT_D00020[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.57f, 0.57f } }; // highlight lights

// default state (Pilotwings 64 gGfxDList1)
static Gfx D_STAT_D00038[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPPipelineMode(G_PM_NPRIMITIVE),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_PASS2),
    gsDPSetCombineKey(G_CK_NONE),
    gsDPSetAlphaCompare(G_AC_NONE),
    gsDPSetDepthSource(G_ZS_PIXEL),
    gsDPSetRenderMode(G_RM_OPA_SURF, G_RM_OPA_SURF2),
    gsDPSetColorDither(G_CD_MAGICSQ),
    gsDPSetAlphaDither(G_AD_DISABLE),
    gsSPClearGeometryMode(G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR),
    gsDPSetTextureLUT(G_TT_NONE),
    gsDPSetTexturePersp(G_TP_PERSP),
    gsDPSetTextureConvert(G_TC_FILT),
    gsSPTexture(0, 0, 0, G_TX_RENDERTILE, G_OFF),
    gsSPEndDisplayList(),
};

void func_STAT_00390(void);
void func_STAT_00440(s32 dither);
void func_STAT_0049C(Mtx4F* arg0, s32 arg1);
void func_STAT_00870(LookAt* lookAt, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp,
                     f32 zUp);
void func_STAT_00C68(LookAt* l, Hilite* h, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp,
                     f32 yUp, f32 zUp, f32 xl1, f32 yl1, f32 zl1, f32 xl2, f32 yl2, f32 zl2, s32 twidth,
                     s32 theight);
void func_STAT_01314(s32 flags);
void func_STAT_01354(s32 flags);
void func_STAT_01398(s32 flags);
void func_STAT_013DC(uvGfxState* arg0, s32 flags);
void func_STAT_013F0(uvGfxState* arg0, s32 flags);
void func_STAT_01400(uvGfxState* arg0, s32 textureId);
void func_STAT_01418(uvGfxState* arg0, s32 oldId, s32 newId);
s32 func_STAT_0143C(uvGfxState* arg0, s32 textureId);
void func_STAT_01460(s32 arg0);
void func_STAT_0146C(s32 arg0);
void func_STAT_01498(uvGfxState* arg0);
void func_STAT_017EC(uvGfxState* arg0);
void func_STAT_01CE8(void);
void func_STAT_01DD0(s32 arg0);
void func_STAT_01E60(s32 enable);
void func_STAT_01F54(f32 start, f32 end);
void func_STAT_020DC(f32* start, f32* end);
void func_STAT_020F8(s32 enableFront, s32 enableBack);
void func_STAT_02218(void);
void func_STAT_02254(void);
void func_STAT_022B0(void);
void func_STAT_02350(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1);
s32 func_STAT_029B8(u32 type);
void func_STAT_02B14(s32 arg0, s32 arg1);
void func_STAT_02B28(s32 idx, Vec3F dir);
void func_STAT_02B78(void);

// IDO's assembler breaks scheduling ties by source line: the uvParamGet argument lands before the
// last group of table stores only when the call carries the first table store's line (the recipe
// of uvgfxmgr_rom.c); the second #line restores the real numbering.
void func_STAT_00000(GfxStateInterface* iface) {
    s32* params;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unk04 = func_STAT_00440;
    iface->unk08 = func_STAT_0049C;
    iface->unk0C = func_STAT_01314;
    iface->unk10 = func_STAT_01354;
    iface->unk14 = func_STAT_01398;
    iface->unk18 = func_STAT_013DC;
    iface->unk1C = func_STAT_013F0;
    iface->unk20 = func_STAT_01400;
    iface->unk24 = func_STAT_01418;
    iface->unk00 = func_STAT_00390;
    iface->unk28 = func_STAT_0143C;
    iface->unk50 = func_STAT_02218;
    iface->unk2C = func_STAT_01460;
    iface->unk54 = func_STAT_02254;
    iface->unk30 = func_STAT_0146C;
    iface->unk58 = func_STAT_022B0;
    iface->unk34 = func_STAT_01498;
    iface->unk5C = func_STAT_02350;
    iface->unk38 = func_STAT_017EC;
    iface->unk60 = func_STAT_029B8;
    iface->unk3C = func_STAT_01CE8;
    iface->unk64 = func_STAT_02B14;
    iface->unk40 = func_STAT_01E60;
    iface->unk68 = func_STAT_02B28;
    iface->unk44 = func_STAT_01F54;
    iface->unk6C = func_STAT_02B78;
    iface->unk48 = func_STAT_020DC;
    iface->unk4C = func_STAT_020F8;
    iface->unk70 = &D_STAT_B00000;
    iface->unk74 = &D_STAT_B00004;
    iface->unk78 = &D_STAT_B00008;
#line 224
    params = uvParamGet(20);
#line 258
    // the goto form (a branch to the second arm) colours the two address registers in the ROM's
    // order; the if/else spelling swaps s3 and s4
    if (params != NULL) {
        goto use_params;
    }
    D_STAT_B000EC = 30;
    D_STAT_B00100 = 1;
    goto done;
use_params:
    D_STAT_B000EC = (params[0] != 0) ? params[0] : 30;
    D_STAT_B00100 = (params[1] != 0) ? params[1] : 1;
done:
    for (i = 0; i < 2; i++) {
        if (D_STAT_B000EC > 0) {
            D_STAT_B000F8[i] = _uvMemAlloc(D_STAT_B000EC * sizeof(LookAt), 8);
        }
        if (D_STAT_B00100 > 0) {
            D_STAT_B00108[i] = _uvMemAlloc(D_STAT_B00100 * sizeof(Hilite), 8);
        }
    }
    D_STAT_B0000C = uvModuleGet('GMGR');
    D_STAT_B00010 = uvModuleGet('GEOM');
    D_STAT_B00014 = uvModuleGet('TEXT');
    D_STAT_B00018 = uvModuleGet('LGHT');
    D_STAT_B0001C = uvModuleGet('CBCK');
    D_STAT_B00020 = uvModuleGet('IMTX');
    D_STAT_B00024 = uvModuleGet('FMTX');
    D_STAT_B00028 = uvModuleGet('MATH');
    D_STAT_D0000C = 0;
    D_STAT_D00010 = 0;
    D_STAT_B0001C->unk10(D_STAT_B0000C->unk10(1), func_STAT_01DD0, 0, 0);
}

void func_STAT_00390(void) {
    D_STAT_B0001C->unk14(D_STAT_B0000C->unk10(1), func_STAT_01DD0);
    uvModuleRelease('GMGR');
    uvModuleRelease('GEOM');
    uvModuleRelease('TEXT');
    uvModuleRelease('CBCK');
    uvModuleRelease('LGHT');
    uvModuleRelease('IMTX');
    uvModuleRelease('FMTX');
    uvModuleRelease('MATH');
}

void func_STAT_00440(s32 dither) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    func_STAT_02B78();
    gDPSetColorDither((*gdl)++, dither);
}

// Pilotwings 64 uvGfxLookAt
void func_STAT_0049C(Mtx4F* arg0, s32 arg1) {
    Mtx4F look;
    Mtx4F temp;
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    if (D_STAT_B000F0 < D_STAT_B000EC) {
        D_STAT_B00024->unk78(&look);
        D_STAT_B00024->unk38(&temp, &look);
        if (arg1 != 0) {
            func_STAT_00870(&D_STAT_B000F8[D_STAT_B00030][D_STAT_B000F0], temp[3][0], temp[3][1], temp[3][2],
                            (*arg0)[3][0], (*arg0)[3][1], (*arg0)[3][2], temp[1][0], temp[1][1], temp[1][2]);
        } else {
            if (D_STAT_B00104 >= D_STAT_B00100) {
                return;
            }
            func_STAT_00C68(&D_STAT_B000F8[D_STAT_B00030][D_STAT_B000F0], &D_STAT_B00108[D_STAT_B00030][D_STAT_B00104],
                            0.0f, 0.0f, 500.0f, (*arg0)[3][0], (*arg0)[3][1], (*arg0)[3][2], 0.0f, 1.0f, 0.0f,
                            D_STAT_D00020[0].x, D_STAT_D00020[0].y, D_STAT_D00020[0].z, D_STAT_D00020[1].x,
                            D_STAT_D00020[1].y, D_STAT_D00020[1].z, 32, 32);
            gDPSetHilite1Tile((*gdl)++, G_TX_RENDERTILE, &D_STAT_B00108[D_STAT_B00030][D_STAT_B00104], 32, 32);
            gDPSetHilite2Tile((*gdl)++, 1, &D_STAT_B00108[D_STAT_B00030][D_STAT_B00104], 32, 32);
            D_STAT_B00104++;
        }
        func_STAT_02B78();
        gSPLookAt((*gdl)++, &D_STAT_B000F8[D_STAT_B00030][D_STAT_B000F0]);
        D_STAT_B000F0++;
    }
}

// Pilotwings 64 uvGfxClampLook
void func_STAT_00870(LookAt* lookAt, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp,
                     f32 zUp) {
    f32 len;
    f32 xLook;
    f32 yLook;
    f32 zLook;
    f32 xRight;
    f32 yRight;
    f32 zRight;

    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;

    len = sqrtf(SQ(xLook) + SQ(yLook) + SQ(zLook));
    if (len != 0.0f) {
        len = -1.0f / len;
    } else {
        len = -255.0f;
    }
    xLook *= len;
    yLook *= len;
    zLook *= len;

    xRight = (yUp * zLook) - (zUp * yLook);
    yRight = (zUp * xLook) - (xUp * zLook);
    zRight = (xUp * yLook) - (yUp * xLook);

    len = sqrtf(SQ(xRight) + SQ(yRight) + SQ(zRight));
    if (len != 0.0f) {
        len = 1.0f / len;
    } else {
        len = 255.0f;
    }
    xRight *= len;
    yRight *= len;
    zRight *= len;

    xUp = (yLook * zRight) - (zLook * yRight);
    yUp = (zLook * xRight) - (xLook * zRight);
    zUp = (xLook * yRight) - (yLook * xRight);

    len = sqrtf(SQ(xUp) + SQ(yUp) + SQ(zUp));
    if (len != 0.0f) {
        len = 1.0f / len;
    } else {
        len = 255.0f;
    }
    xUp *= len;
    yUp *= len;
    zUp *= len;

    lookAt->l[0].l.dir[0] = FTOFRAC8(xRight);
    lookAt->l[0].l.dir[1] = FTOFRAC8(yRight);
    lookAt->l[0].l.dir[2] = FTOFRAC8(zRight);
    lookAt->l[1].l.dir[0] = FTOFRAC8(xUp);
    lookAt->l[1].l.dir[1] = FTOFRAC8(yUp);
    lookAt->l[1].l.dir[2] = FTOFRAC8(zUp);
    lookAt->l[0].l.col[0] = 0;
    lookAt->l[0].l.col[1] = 0;
    lookAt->l[0].l.col[2] = 0;
    lookAt->l[0].l.pad1 = 0;
    lookAt->l[0].l.colc[0] = 0;
    lookAt->l[0].l.colc[1] = 0;
    lookAt->l[0].l.colc[2] = 0;
    lookAt->l[0].l.pad2 = 0;
    lookAt->l[1].l.col[0] = 0;
    lookAt->l[1].l.col[1] = 0x80;
    lookAt->l[1].l.col[2] = 0;
    lookAt->l[1].l.pad1 = 0;
    lookAt->l[1].l.colc[0] = 0;
    lookAt->l[1].l.colc[1] = 0x80;
    lookAt->l[1].l.colc[2] = 0;
    lookAt->l[1].l.pad2 = 0;
}

// libultra guLookAtHiliteF without the matrix
void func_STAT_00C68(LookAt* l, Hilite* h, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp,
                     f32 yUp, f32 zUp, f32 xl1, f32 yl1, f32 zl1, f32 xl2, f32 yl2, f32 zl2, s32 twidth,
                     s32 theight) {
    f32 len, xLook, yLook, zLook, xRight, yRight, zRight;
    f32 xHilite, yHilite, zHilite;

    xLook = xAt - xEye;
    yLook = yAt - yEye;
    zLook = zAt - zEye;

    /* Negate because positive Z is behind us: */
    len = -1.0 / sqrtf(xLook * xLook + yLook * yLook + zLook * zLook);
    xLook *= len;
    yLook *= len;
    zLook *= len;

    /* Right = Up x Look */

    xRight = yUp * zLook - zUp * yLook;
    yRight = zUp * xLook - xUp * zLook;
    zRight = xUp * yLook - yUp * xLook;
    len = 1.0 / sqrtf(xRight * xRight + yRight * yRight + zRight * zRight);
    xRight *= len;
    yRight *= len;
    zRight *= len;

    /* Up = Look x Right */

    xUp = yLook * zRight - zLook * yRight;
    yUp = zLook * xRight - xLook * zRight;
    zUp = xLook * yRight - yLook * xRight;
    len = 1.0 / sqrtf(xUp * xUp + yUp * yUp + zUp * zUp);
    xUp *= len;
    yUp *= len;
    zUp *= len;

    /* hilite vectors */

    len = 1.0 / sqrtf(xl1 * xl1 + yl1 * yl1 + zl1 * zl1);
    xl1 *= len;
    yl1 *= len;
    zl1 *= len;

#define THRESH2 0.1
    xHilite = xl1 + xLook;
    yHilite = yl1 + yLook;
    zHilite = zl1 + zLook;

    len = sqrtf(xHilite * xHilite + yHilite * yHilite + zHilite * zHilite);

    if (len > THRESH2) {
        len = 1.0 / len;
        xHilite *= len;
        yHilite *= len;
        zHilite *= len;

        h->h.x1 = twidth * 4 + (xHilite * xRight + yHilite * yRight + zHilite * zRight) * twidth * 2;

        h->h.y1 = theight * 4 + (xHilite * xUp + yHilite * yUp + zHilite * zUp) * theight * 2;
    } else {
        h->h.x1 = twidth * 2;
        h->h.y1 = theight * 2;
    }

    len = 1.0 / sqrtf(xl2 * xl2 + yl2 * yl2 + zl2 * zl2);
    xl2 *= len;
    yl2 *= len;
    zl2 *= len;

    xHilite = xl2 + xLook;
    yHilite = yl2 + yLook;
    zHilite = zl2 + zLook;
    len = sqrtf(xHilite * xHilite + yHilite * yHilite + zHilite * zHilite);
    if (len > THRESH2) {
        len = 1.0 / len;
        xHilite *= len;
        yHilite *= len;
        zHilite *= len;

        h->h.x2 = twidth * 4 + (xHilite * xRight + yHilite * yRight + zHilite * zRight) * twidth * 2;

        h->h.y2 = theight * 4 + (xHilite * xUp + yHilite * yUp + zHilite * zUp) * theight * 2;
    } else {
        h->h.x2 = twidth * 2;
        h->h.y2 = theight * 2;
    }

    /* reflectance vectors = Up and Right */

    l->l[0].l.dir[0] = FTOFRAC8(xRight);
    l->l[0].l.dir[1] = FTOFRAC8(yRight);
    l->l[0].l.dir[2] = FTOFRAC8(zRight);
    l->l[1].l.dir[0] = FTOFRAC8(xUp);
    l->l[1].l.dir[1] = FTOFRAC8(yUp);
    l->l[1].l.dir[2] = FTOFRAC8(zUp);
    l->l[0].l.col[0] = 0x00;
    l->l[0].l.col[1] = 0x00;
    l->l[0].l.col[2] = 0x00;
    l->l[0].l.pad1 = 0x00;
    l->l[0].l.colc[0] = 0x00;
    l->l[0].l.colc[1] = 0x00;
    l->l[0].l.colc[2] = 0x00;
    l->l[0].l.pad2 = 0x00;
    l->l[1].l.col[0] = 0x00;
    l->l[1].l.col[1] = 0x80;
    l->l[1].l.col[2] = 0x00;
    l->l[1].l.pad1 = 0x00;
    l->l[1].l.colc[0] = 0x00;
    l->l[1].l.colc[1] = 0x80;
    l->l[1].l.colc[2] = 0x00;
    l->l[1].l.pad2 = 0x00;
}

// Pilotwings 64 uvGfxSetFlags
void func_STAT_01314(s32 flags) {
    u32 newState;
    uvGfxState gfxState;

    newState = flags | D_STAT_D00008;
    if (newState != D_STAT_D00008) {
        gfxState.state = newState;
        gfxState.unkC = -1;
        gfxState.dlist = NULL;
        func_STAT_017EC(&gfxState);
    }
}

// Pilotwings 64 uvGfxClearFlags
void func_STAT_01354(s32 flags) {
    u32 newState;
    uvGfxState gfxState;

    newState = ~flags & D_STAT_D00008;
    if (newState != D_STAT_D00008) {
        gfxState.state = newState;
        gfxState.unkC = -1;
        gfxState.dlist = NULL;
        func_STAT_017EC(&gfxState);
    }
}

// Pilotwings 64 uvGfxBindTexture
void func_STAT_01398(s32 flags) {
    uvGfxState gfxState;

    gfxState.dlist = NULL;
    gfxState.unkC = -1;
    gfxState.state = (D_STAT_D00008 & ~GFX_STATE_TEXTURE_MASK) | flags;
    func_STAT_017EC(&gfxState);
}

void func_STAT_013DC(uvGfxState* arg0, s32 flags) {
    arg0->state &= ~flags;
}

void func_STAT_013F0(uvGfxState* arg0, s32 flags) {
    arg0->state |= flags;
}

void func_STAT_01400(uvGfxState* arg0, s32 textureId) {
    arg0->state = (arg0->state & ~GFX_STATE_TEXTURE_MASK) | textureId;
}

void func_STAT_01418(uvGfxState* arg0, s32 oldId, s32 newId) {
    if (oldId == (arg0->state & GFX_STATE_TEXTURE_MASK)) {
        arg0->state = (arg0->state & ~GFX_STATE_TEXTURE_MASK) | newId;
    }
}

s32 func_STAT_0143C(uvGfxState* arg0, s32 textureId) {
    if (textureId == (arg0->state & GFX_STATE_TEXTURE_MASK)) {
        return TRUE;
    }
    return FALSE;
}

void func_STAT_01460(s32 arg0) {
    D_STAT_D00010 = arg0;
}

void func_STAT_0146C(s32 arg0) {
    if (arg0 == -1) {
        D_STAT_D0000C = 0;
        D_STAT_D00010 = 0;
    } else {
        D_STAT_D0000C = arg0;
    }
}

// Pilotwings 64 uvGfxStateDrawDL
void func_STAT_01498(uvGfxState* arg0) {
    Gfx** gdl;
    void* fb;
    void* zb;

    gdl = D_STAT_B0000C->getDlist();
    fb = D_STAT_B0000C->unk6C();
    zb = D_STAT_B0000C->unk68();
    gSPClearGeometryMode((*gdl)++, G_CULL_BACK | G_LIGHTING);
    gSPSetGeometryMode((*gdl)++, G_ZBUFFER | G_SHADE | G_CULL_FRONT);
    func_STAT_02B78();
    gDPSetCycleType((*gdl)++, G_CYC_2CYCLE);
    gDPSetTextureLOD((*gdl)++, G_TL_TILE);
    gDPSetCombineLERP((*gdl)++, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
    gDPSetAlphaCompare((*gdl)++, G_AC_NONE);
    func_STAT_02B78();
    gDPSetRenderMode((*gdl)++, G_RM_PASS, G_RM_ZB_XLU_SURF2);
    gDPSetColorImage((*gdl)++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_STAT_B0000C->unk88(), osVirtualToPhysical(zb));
    gSPDisplayList((*gdl)++, arg0->dlist);
    func_STAT_02B78();
    gDPSetColorImage((*gdl)++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_STAT_B0000C->unk88(), osVirtualToPhysical(fb));
    gDPSetCombineMode((*gdl)++, G_CC_SHADE, G_CC_PASS2);
    gDPSetRenderMode((*gdl)++, G_RM_PASS, G_RM_ZB_XLU_SURF2);
    gSPClearGeometryMode((*gdl)++, G_CULL_FRONT);
    gSPSetGeometryMode((*gdl)++, G_CULL_BACK);
    gSPDisplayList((*gdl)++, arg0->dlist);
    D_STAT_B00038[D_STAT_B00030] += arg0->unk10 * 2;
    D_STAT_B00050[D_STAT_B00030] += arg0->unk14 * 2;
    D_STAT_B00058[D_STAT_B00030] += arg0->unkE * 2;
    D_STAT_B00040[D_STAT_B00030] += arg0->unk12 * 2;
    D_STAT_B00048[D_STAT_B00030] += 2;
    func_STAT_022B0();
}

// Pilotwings 64 uvGfxStateDraw, Beetle's version: the display list pointer is held in a local
// and written back around each call. The state word D_STAT_D00008 is u32 (with s32, the two
// render-mask ANDs need different constants and the mask is not held in a register),
// texFlags is read before the render-mode test, and `(prevTex | 0)` puts the texture compare's
// operands in the ROM's order (a plain local is always emitted first otherwise).
void func_STAT_017EC(uvGfxState* arg0) {
    u32 clearMode;
    u32 setMode;
    u32 renderMode2;
    u32 texFlags;
    u32 prevTex;
    u32 state;
    Gfx* gfx;
    Gfx** gdl;
    u32 renderMask;

    state = arg0->state;
    gdl = D_STAT_B0000C->getDlist();
    gfx = *gdl;
    if (state & 0x40000) {
        *gdl = gfx;
        D_STAT_B00018->unk04(arg0->unkC);
        gfx = *gdl;
    }
    if (state != D_STAT_D00008) {
        gDPPipeSync(gfx++);
        prevTex = D_STAT_D00008 & GFX_STATE_TEXTURE_MASK;
        if (prevTex != (state & GFX_STATE_TEXTURE_MASK)) {
            *gdl = gfx;
            D_STAT_D0001C = D_STAT_B00014->unk10(state);
            gfx = *gdl;
        }
        renderMask = 0x1E00000;
        texFlags = D_STAT_D0001C;
        if (((state & renderMask) != (D_STAT_D00008 & renderMask)) ||
            ((prevTex | 0) != (state & GFX_STATE_TEXTURE_MASK))) {
            if (state & 0x1000000) {
                switch (state & 0xC00000) {
                case 0x400000:
                    renderMode2 = G_RM_AA_ZB_OPA_DECAL2;
                    break;
                case 0xC00000:
                    renderMode2 = G_RM_AA_ZB_XLU_DECAL2;
                    break;
                case 0x800000:
                    renderMode2 = G_RM_ZB_XLU_DECAL2;
                    break;
                case 0:
                    renderMode2 = G_RM_ZB_OPA_DECAL2;
                    break;
                }
            } else if (state & 0x800000) {
                switch (state & 0x600000) {
                case 0x600000:
                    if ((state & GFX_STATE_TEXTURE_MASK) == GFX_STATE_TEXTURE_NONE) {
                        renderMode2 = G_RM_AA_ZB_XLU_INTER2;
                    } else if (texFlags & 0x10000) {
                        renderMode2 = AA_EN | Z_CMP | Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | CVG_X_ALPHA | FORCE_BL |
                                      GBL_c2(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA);
                    } else if ((texFlags & 0x8000) || (texFlags & 0x4000) || (state & 0x04000000)) {
                        renderMode2 = G_RM_AA_ZB_XLU_SURF2;
                    } else {
                        renderMode2 = G_RM_AA_ZB_TEX_TERR2;
                    }
                    break;
                case 0x400000:
                    if ((state & GFX_STATE_TEXTURE_MASK) == GFX_STATE_TEXTURE_NONE) {
                        renderMode2 = G_RM_AA_XLU_SURF2;
                    } else if ((texFlags & 0x8000) || (texFlags & 0x4000) || (state & 0x04000000)) {
                        renderMode2 = G_RM_AA_XLU_SURF2;
                    } else {
                        renderMode2 = G_RM_AA_TEX_TERR2;
                    }
                    break;
                case 0x200000:
                    if ((state & GFX_STATE_TEXTURE_MASK) == GFX_STATE_TEXTURE_NONE) {
                        renderMode2 = G_RM_ZB_CLD_SURF2;
                    } else if (texFlags & 0x10000) {
                        renderMode2 = AA_EN | Z_CMP | Z_UPD | IM_RD | CVG_DST_FULL | ZMODE_OPA | CVG_X_ALPHA | FORCE_BL |
                                      GBL_c2(G_BL_CLR_IN, G_BL_A_IN, G_BL_CLR_MEM, G_BL_1MA);
                    } else {
                        renderMode2 = G_RM_ZB_XLU_SURF2;
                    }
                    break;
                case 0:
                    if ((state & GFX_STATE_TEXTURE_MASK) == GFX_STATE_TEXTURE_NONE) {
                        renderMode2 = G_RM_CLD_SURF2;
                    } else {
                        renderMode2 = G_RM_XLU_SURF2;
                    }
                    break;
                }
            } else {
                switch (state & 0x600000) {
                case 0x200000:
                    renderMode2 = G_RM_ZB_OPA_SURF2;
                    break;
                case 0x400000:
                    renderMode2 = G_RM_AA_OPA_TERR2;
                    break;
                case 0x600000:
                    renderMode2 = G_RM_AA_ZB_OPA_TERR2;
                    break;
                case 0:
                    renderMode2 = G_RM_OPA_SURF2;
                    break;
                }
            }
            gDPSetRenderMode(gfx++, G_RM_PASS, renderMode2);
        }
        if ((state & 0x887C0000) != (D_STAT_D00008 & 0x887C0000)) {
            setMode = 0;
            clearMode = 0;
            if (state & 0x08000000) {
                setMode = G_TEXTURE_GEN;
            } else {
                clearMode = G_TEXTURE_GEN;
            }
            if (state & 0x100000) {
                setMode |= G_CULL_BACK;
            } else {
                clearMode |= G_CULL_BACK;
            }
            if (state & 0x80000) {
                setMode |= G_CULL_FRONT;
            } else {
                clearMode |= G_CULL_FRONT;
            }
            if (state & 0x08040000) {
                setMode |= G_LIGHTING;
            } else {
                clearMode |= G_LIGHTING;
            }
            if (state & 0x200000) {
                setMode |= G_ZBUFFER;
            } else {
                clearMode |= G_ZBUFFER;
            }
            if (clearMode != 0) {
                gSPClearGeometryMode(gfx++, clearMode);
            }
            if (setMode != 0) {
                gSPSetGeometryMode(gfx++, setMode);
            }
        }
        D_STAT_D00008 = state;
    }
    if (arg0->dlist != NULL) {
        gSPDisplayList(gfx++, arg0->dlist);
        D_STAT_B00038[D_STAT_B00030] += arg0->unk10;
        D_STAT_B00050[D_STAT_B00030] += arg0->unk14;
        D_STAT_B00058[D_STAT_B00030] += arg0->unkE;
        D_STAT_B00040[D_STAT_B00030] += arg0->unk12;
        D_STAT_B00048[D_STAT_B00030]++;
    }
    *gdl = gfx;
}

// Pilotwings 64 uvGfxResetState
void func_STAT_01CE8(void) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    if (D_STAT_D00014 > 0.0f) {
        gSPSetGeometryMode((*gdl)++, G_ZBUFFER | G_SHADE | G_CULL_BACK | G_FOG | G_SHADING_SMOOTH);
    } else {
        gSPSetGeometryMode((*gdl)++, G_ZBUFFER | G_SHADE | G_CULL_BACK | G_SHADING_SMOOTH);
    }
    gSPDisplayList((*gdl)++, D_STAT_D00038);
    D_STAT_D00008 = 0x500FFF;
    D_STAT_B00014->unk14();
    func_STAT_01F54(D_STAT_D00014, D_STAT_D00018);
}

void func_STAT_01DD0(s32 arg0) {
    D_STAT_B000F0 = 0;
    D_STAT_B00104 = 0;
    D_STAT_B00030 ^= 1;
    D_STAT_B00038[D_STAT_B00030] = 0;
    D_STAT_B00050[D_STAT_B00030] = 0;
    D_STAT_B00058[D_STAT_B00030] = 0;
    D_STAT_B00060[D_STAT_B00030] = 0;
    D_STAT_B00040[D_STAT_B00030] = 0;
    D_STAT_B00048[D_STAT_B00030] = 0;
    func_STAT_01CE8();
}

// Pilotwings 64 uvGfxEnableZBuffer
void func_STAT_01E60(s32 enable) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    if (enable != FALSE) {
        gDPSetRenderMode((*gdl)++, G_RM_PASS, G_RM_AA_ZB_OPA_TERR2);
        gSPSetGeometryMode((*gdl)++, G_ZBUFFER);
        D_STAT_D00008 |= 0x200000;
    } else {
        gDPSetRenderMode((*gdl)++, G_RM_PASS, G_RM_AA_OPA_TERR2);
        gSPClearGeometryMode((*gdl)++, G_ZBUFFER);
        D_STAT_D00008 &= ~0x200000;
    }
}

// Pilotwings 64 uvGfxSetFogFactor
void func_STAT_01F54(f32 start, f32 end) {
    Gfx** gdl;
    f32 fm;

    gdl = D_STAT_B0000C->getDlist();
    if (start < 0.0f) {
        start = 0.0f;
    } else if (start > 1.0f) {
        start = 1.0f;
    }
    if (end < 0.0f) {
        end = 0.0f;
    } else if (end > 1.0f) {
        end = 1.0f;
    }
    D_STAT_D00014 = start;
    D_STAT_D00018 = end;
    if (start > 0.0f) {
        gSPSetGeometryMode((*gdl)++, G_FOG);
        end *= 255.0f;
        fm = end / (1.0f - start);
        if (fm > 32767.0f) {
            fm = 32767.0f;
        }
        if (fm < -32467.0f) {
            fm = -32467.0f;
        }
        gSPFogFactor((*gdl)++, (s32)fm, (s32)(end - fm));
    } else {
        gSPClearGeometryMode((*gdl)++, G_FOG);
    }
}

void func_STAT_020DC(f32* start, f32* end) {
    *start = D_STAT_D00014;
    *end = D_STAT_D00018;
}

// Pilotwings 64 uvGfxEnableCull
void func_STAT_020F8(s32 enableFront, s32 enableBack) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    if (enableFront != FALSE) {
        gSPSetGeometryMode((*gdl)++, G_CULL_FRONT);
        D_STAT_D00008 |= 0x80000;
    } else {
        gSPClearGeometryMode((*gdl)++, G_CULL_FRONT);
        D_STAT_D00008 &= ~0x80000;
    }
    if (enableBack != FALSE) {
        gSPSetGeometryMode((*gdl)++, G_CULL_BACK);
        D_STAT_D00008 |= 0x100000;
    } else {
        gSPClearGeometryMode((*gdl)++, G_CULL_BACK);
        D_STAT_D00008 &= ~0x100000;
    }
}

// Pilotwings 64 uvGfxStatePush
void func_STAT_02218(void) {
    if (D_STAT_B000E8 < 31) {
        D_STAT_B00068[D_STAT_B000E8++] = D_STAT_D00008;
    }
}

// Pilotwings 64 uvGfxStatePop
void func_STAT_02254(void) {
    u32 newState;
    uvGfxState gfxState;

    if (D_STAT_B000E8 != 0) {
        --D_STAT_B000E8;
        newState = D_STAT_B00068[D_STAT_B000E8];
        gfxState.state = newState;
        gfxState.unkC = -1;
        gfxState.dlist = NULL;
        func_STAT_017EC(&gfxState);
    }
}

void func_STAT_022B0(void) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    gDPSetCycleType((*gdl)++, G_CYC_2CYCLE);
    gDPSetCombineMode((*gdl)++, G_CC_SHADE, G_CC_PASS2);
    D_STAT_D00008 = (D_STAT_D00008 & ~GFX_STATE_TEXTURE_MASK) | GFX_STATE_TEXTURE_NONE;
    D_STAT_B00014->unk14();
}

// UVTX texture header, as far as func_STAT_02350 uses it
typedef struct {
    u8 pad0[0x14];
    s32 unk14;
    u8 pad18[4];
    u16 width;
    u16 height;
} ParsedUVTX;

// Textured rectangle clipped to the screen, through libultra's gSPScisTextureRectangle (whose
// MAX expands its arguments twice, hence the repeated screen-height calls). The reciprocal reads
// the texture width again (`1.0f / (u32)uvtx->width`) so that the converted width is a common
// subexpression held apart from `width`; `len = 1.0f; len += dx;` and `x1++` give the ROM's
// evaluation order.
void func_STAT_02350(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1) {
    f32 width;
    f32 height;
    f32 len;
    s32 textureId;
    s16 s;
    s16 t;
    s16 dsdx;
    s16 dtdy;
    ParsedUVTX* uvtx;
    s32 dx;
    s32 dy;
    Gfx** gdl;
    f32 inv;

    textureId = D_STAT_D00008 & GFX_STATE_TEXTURE_MASK;
    gdl = D_STAT_B0000C->getDlist();
    dx = x1 - x0;
    if (dx <= 0) {
        return;
    }
    dy = y1 - y0;
    if (dy <= 0) {
        return;
    }
    if (textureId < 0xFFE) {
        uvtx = uvFtGetData('UVTX', textureId);
        width = (u32)uvtx->width;
        height = (u32)uvtx->height;
        inv = 1.0f / (u32)uvtx->width;
        s0 += inv;
        s1 += inv;
        s = (u32)uvtx->width * s0 * 32.0f;
        t = height * t1 * 32.0f;
        if (s0 <= s1) {
            len = 1.0f;
            len += dx;
        } else {
            len = dx;
        }
        dsdx = (1024.0f * width * (s1 - s0)) / len;
        dtdy = (1024.0f * height * (t1 - t0)) / (1.0f + dy);
        func_STAT_02B78();
        if (!(uvtx->unk14 & 0x1000)) {
            gDPSetCombineMode((*gdl)++, G_CC_MODULATEIA_PRIM, G_CC_PASS2);
        }
        gDPSetTexturePersp((*gdl)++, G_TP_NONE);
    } else {
        func_STAT_02B78();
        gDPSetCombineMode((*gdl)++, G_CC_PRIMITIVE, G_CC_PASS2);
        dsdx = 0;
        dtdy = 0;
        s = 0;
        t = 0;
    }
    y0--;
    x1++;
    gSPScisTextureRectangle((*gdl)++, x0 << 2, (D_STAT_B0000C->unk84() - y1) << 2, x1 << 2,
                            (D_STAT_B0000C->unk84() - y0) << 2, 1, s, t, dsdx, -dtdy);
}

// Pilotwings 64 uvGfxGetCnt
s32 func_STAT_029B8(u32 type) {
    switch (type) {
    case 0:
        return D_STAT_B00038[1 - D_STAT_B00030];
    case 1:
        return D_STAT_B00040[1 - D_STAT_B00030];
    case 5:
        return D_STAT_B00048[1 - D_STAT_B00030];
    case 6:
        return D_STAT_B00050[1 - D_STAT_B00030];
    case 7:
        return D_STAT_B00058[1 - D_STAT_B00030];
    case 8:
        return D_STAT_B00060[1 - D_STAT_B00030];
    case 4:
        return D_STAT_B00014->unk18(0);
    case 2:
        return D_STAT_B00020->unk28(0);
    case 3:
        return D_STAT_B00020->unk28(1);
    default:
        return 0;
    }
}

void func_STAT_02B14(s32 arg0, s32 arg1) {
    D_STAT_B0002C = arg1;
    D_STAT_D00000[0] = arg0;
}

void func_STAT_02B28(s32 idx, Vec3F dir) {
    if (idx < 3) {
        D_STAT_D00020[idx] = dir;
    }
}

void func_STAT_02B78(void) {
    Gfx** gdl;

    gdl = D_STAT_B0000C->getDlist();
    if (D_STAT_B00000 != 2) {
        D_STAT_B00060[D_STAT_B00030]++;
        gDPPipeSync((*gdl)++);
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GfxStateInterface*);
} D_STAT_D000B8 = { 0x7C, 0, func_STAT_00000 };

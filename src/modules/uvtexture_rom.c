// uvtexture_rom.o: engine texture module (TEXT): binds UVTX textures into the display list (tile
// sizes of scrolling textures, palettes, alpha compare, texture enable) and keeps the texture
// state word. func_TEXT_00244 is Pilotwings 64's _uvTxtDraw (src/kernel/sprite.c) and
// func_TEXT_009F0 its uvGfxTextureDL (src/kernel/graphics.c); func_TEXT_00500 is the texture half
// of its uvGfxStateDraw (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"
#include "kernel.h"
#include <compiler/ido/stdarg.h>

#define TEXTURE_NONE 0xFFF

// scrolling texture coordinates of a loaded texture
typedef struct {
    u8 pad0[0x8];
    f32 unk8;
    f32 unkC;
    f32 unk10; // s offset, fraction of the width
    f32 unk14; // t offset, fraction of the height
    u8 pad18[0x1A - 0x18];
    u8 unk1A; // scrolling enabled
} TextureScroll;

// the parts of a loaded UVTX texture this module reads
typedef struct {
    /* 0x00 */ Gfx* dlist; // physical address of the texture's load display list
    /* 0x04 */ TextureScroll* unk4;
    /* 0x08 */ TextureScroll* unk8;
    /* 0x0C */ void* buf;
    /* 0x10 */ u16* palettes;
    /* 0x14 */ s32 unk14; // state bits above the texture id
    /* 0x18 */ u16 unk18;  // texture id of the second tile
    /* 0x1A */ u8 pad1A[0x1C - 0x1A];
    /* 0x1C */ u16 width;
    /* 0x1E */ u16 height;
    /* 0x20 */ u8 unk20;   // texture sequence of an animated texture
    /* 0x21 */ u8 fmt;     // 0: colour-indexed
    /* 0x22 */ u8 levels;
    /* 0x23 */ u8 alpha;   // alpha compare threshold, 0xFF: none
    /* 0x24 */ u8 pad24[0x27 - 0x24];
    /* 0x27 */ u8 unk27;
} ParsedUVTX;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x8];
    Gfx** (*getDlist)(void);
    u8 padC[0x10 - 0xC];
    s32 (*unk10)(s32);
} GfxManagerInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CallbackInterface;

// interface table of the texture sequence module (tag TSEQ)
typedef struct {
    u8 pad0[0x14];
    s32 (*unk14)(s32, s32);
} TexSeqInterface;

// interface table this module fills (COMM header size 0x2C)
typedef struct {
    void (*unk00)(void);
    u8 (*unk04)(s32);
    TextureScroll* (*unk08)(s32, f32*, f32*);
    void (*unk0C)(s32);
    s32 (*unk10)(s32);
    void (*unk14)(void);
    s32 (*unk18)(s32);
    void (*unk1C)(s32, ...);
    void* (*unk20)(void);
    void* (*unk24)(void);
    s32* unk28;
} TextureInterface;

static s32 D_TEXT_B00000;
static s32 D_TEXT_B00004;
static s32 D_TEXT_B00008;          // frame index
static s32 D_TEXT_B00010[2];       // texture loads per frame
static GfxManagerInterface* D_TEXT_B00018;
static TexSeqInterface* D_TEXT_B0001C;
static CallbackInterface* D_TEXT_B00020;
static s32 D_TEXT_B00024;          // texture state word
static void* D_TEXT_B00028;
static s32 D_TEXT_B0002C;          // file table class of 'UVTX'

// D_TEXT_D00000 and D_TEXT_D00028 were non-static while func_TEXT_00500 was assembly; this comment
// keeps the entry's #line pins below on their line numbers

// state of an untextured surface (Pilotwings 64 gGfxDList2)
static Gfx D_TEXT_D00000[] = {
    gsSPSetGeometryMode(G_SHADE),
    gsDPSetCycleType(G_CYC_2CYCLE),
    gsDPSetTextureLOD(G_TL_TILE),
    gsDPSetCombineMode(G_CC_SHADE, G_CC_PASS2),
    gsSPEndDisplayList(),
};
static u8 D_TEXT_D00028 = 0xFF; // alpha compare threshold in the display list, 0xFF: none
static s32 D_TEXT_D0002C = 0;

#define TEXTURE(id) ((ParsedUVTX*)gFtClasses[D_TEXT_B0002C].entries[id].data)

extern uvFtClass* gFtClasses;
s32 uvFtFindClass2(u32 tag);

void func_TEXT_00134(void);
u8 func_TEXT_00164(s32 textureId);
TextureScroll* func_TEXT_001C0(s32 textureId, f32* arg1, f32* arg2);
void func_TEXT_00244(s32 textureId);
s32 func_TEXT_00500(s32 state);
void func_TEXT_009F0(Gfx** gdl, s32 textureId, s32 xparam);
void func_TEXT_00B10(s32 arg0);
void func_TEXT_00B7C(void);
s32 func_TEXT_00B8C(s32 type);
void func_TEXT_00BBC(s32 textureId, ...);
void* func_TEXT_00C6C(void);
void* func_TEXT_00CB0(void);

// IDO's assembler breaks scheduling ties by source line: the 'GMGR' tag load lands in the ROM's slot
// only when the lookup carries the line of the second table store (iface->unk04, whose address load
// precedes the tag lui in the ROM); the second #line restores the real numbering.
void func_TEXT_00000(TextureInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_TEXT_00134;
    iface->unk04 = func_TEXT_00164;
    iface->unk08 = func_TEXT_001C0;
    iface->unk0C = func_TEXT_00244;
    iface->unk10 = func_TEXT_00500;
    iface->unk14 = func_TEXT_00B7C;
    iface->unk18 = func_TEXT_00B8C;
    iface->unk1C = func_TEXT_00BBC;
    iface->unk20 = func_TEXT_00C6C;
    iface->unk24 = func_TEXT_00CB0;
    iface->unk28 = &D_TEXT_B00000;
#line 127
    D_TEXT_B00018 = uvModuleGet('GMGR');
#line 140
    D_TEXT_B00020 = uvModuleGet('CBCK');
    D_TEXT_B0001C = uvModuleGet('TSEQ');
    D_TEXT_B0002C = uvFtFindClass2('UVTX');
    D_TEXT_B00020->unk10(D_TEXT_B00018->unk10(1), func_TEXT_00B10, 0, 0);
}

void func_TEXT_00134(void) {
    uvModuleRelease('GMGR');
    uvModuleRelease('CBCK');
}

u8 func_TEXT_00164(s32 textureId) {
    ParsedUVTX* uvtx;

    if (textureId == TEXTURE_NONE) {
        return 0;
    }
    uvtx = TEXTURE(textureId);
    if (uvtx != NULL) {
        return uvtx->unk27;
    }
    return 0;
}

TextureScroll* func_TEXT_001C0(s32 textureId, f32* arg1, f32* arg2) {
    ParsedUVTX* uvtx;

    if (textureId == TEXTURE_NONE) {
        return NULL;
    }
    uvtx = TEXTURE(textureId);
    if (uvtx == NULL) {
        return NULL;
    }
    if (uvtx->unk4 == NULL) {
        return NULL;
    }
    *arg1 = uvtx->unk4->unk8;
    *arg2 = uvtx->unk4->unkC;
    return uvtx->unk4;
}

// Pilotwings 64 _uvTxtDraw, with a tile size per mipmap level
void func_TEXT_00244(s32 textureId) {
    Gfx** gdl;
    TextureScroll* scroll;
    ParsedUVTX* uvtx;
    ParsedUVTX* other;
    s32 width;
    s32 height;
    s32 uls;
    s32 ult;
    s32 i;
    s32 lrs;
    s32 lrt;

    gdl = D_TEXT_B00018->getDlist();
    uvtx = TEXTURE(textureId);
    if (uvtx == NULL) {
        return;
    }
    D_TEXT_B00010[D_TEXT_B00008]++;
    gSPDisplayList((*gdl)++, OS_PHYSICAL_TO_K0(uvtx->dlist));

    if (uvtx->unk4 != NULL) {
        scroll = uvtx->unk4;
        if (scroll->unk1A != 0) {
            width = uvtx->width;
            height = uvtx->height;
            for (i = 1; i <= uvtx->levels; i++) {
                uls = scroll->unk10 * width * 4.0f;
                ult = scroll->unk14 * height * 4.0f;
                lrs = ((uvtx->width * 4) + uls) - 1;
                lrt = ((uvtx->height * 4) + ult) - 1;
                gDPSetTileSize((*gdl)++, i, uls, ult, lrs, lrt);
                width >>= 1;
                height >>= 1;
            }
        }
    }

    if (uvtx->unk8 != NULL) {
        scroll = uvtx->unk8;
        if (scroll->unk1A != 0) {
            other = TEXTURE(uvtx->unk18);
            if (other != NULL) {
                width = other->width;
                height = other->height;
                uls = scroll->unk10 * width * 4.0f;
                ult = scroll->unk14 * height * 4.0f;
                gDPSetTileSize((*gdl)++, 2, uls, ult, (((width * 4) + uls) - 1), (((height * 4) + ult) - 1));
            }
        }
    }
}

s32 func_TEXT_00500(s32 state) {
    Gfx** gdl;
    s32 textureId;
    ParsedUVTX* uvtx;
    s32 fogXlu;
    s32 texState;
    u8 alpha;
    s32 xparam;
    s32 i;

    gdl = D_TEXT_B00018->getDlist();
    textureId = state & 0xFFF;
    if (textureId == 0xFFE) {
        textureId++;
    }
    texState = TEXTURE_NONE;
    if (textureId >= TEXTURE_NONE) {
        uvtx = NULL;
    } else {
        uvtx = TEXTURE(textureId);
        texState = (uvtx->unk14 & ~0xFFF) | textureId;
        if (texState & 0x80000) {
            textureId = D_TEXT_B0001C->unk14(uvtx->unk20, state);
            uvtx = TEXTURE(textureId);
        }
        if (uvtx == NULL) {
            return TEXTURE_NONE;
        }
        texState = (uvtx->unk14 & ~0xFFF) | textureId;
    }
    if (state & 0x01000000) {
        texState |= 0x2000;
    }
    fogXlu = (state & 0x80000000) && (state & 0x00800000);
    if (texState | 0x40000) {
        fogXlu = FALSE;
    }
    if (((textureId != (D_TEXT_B00024 & 0xFFF)) && ((D_TEXT_B00000 == 0) || (D_TEXT_B00004 == 0))) ||
        (D_TEXT_B00000 == 1)) {
        if ((textureId >= 0xFFE) || (D_TEXT_B00000 == 3)) {
            gSPDisplayList((*gdl)++, D_TEXT_D00000);
            if (fogXlu) {
                gDPSetCombineLERP((*gdl)++, 0, 0, 0, SHADE, 0, 0, 0, 1, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
            }
        } else {
            D_TEXT_B00004 = 1;
            func_TEXT_00244(textureId);
            if (fogXlu && !(texState & 0x1000)) {
                if (uvtx->levels >= 2) {
                    gDPSetCombineLERP((*gdl)++, TEXEL1, TEXEL0, LOD_FRACTION, TEXEL0, TEXEL1, TEXEL0, LOD_FRACTION,
                                      TEXEL0, COMBINED, 0, SHADE, 0, 0, 0, 0, COMBINED);
                } else {
                    gDPSetCombineMode((*gdl)++, G_CC_MODULATEIDECALA, G_CC_PASS2);
                }
            }
        }
    }
    if (uvtx != NULL) {
        alpha = uvtx->alpha;
    } else {
        alpha = 0xFF;
    }
    // u8 alpha and the operands in this order: the compare's root reverses two equal-weight
    // operands, so the loaded byte comes first as in the ROM
    if (alpha != D_TEXT_D00028) {
        if (alpha == 0xFF) {
            gDPSetAlphaCompare((*gdl)++, G_AC_NONE);
        } else {
            gDPSetAlphaCompare((*gdl)++, G_AC_THRESHOLD);
            gDPSetBlendColor((*gdl)++, 255, 255, 255, alpha);
        }
        D_TEXT_D00028 = alpha;
    }
    if (D_TEXT_D00028 != 0xFF) {
        texState |= 0x10000;
    }
    xparam = (texState & 0x2000) ? 0x10 : 0;
    func_TEXT_009F0(gdl, textureId, xparam);
    if ((uvtx != NULL) && (uvtx->fmt == 0)) {
        for (i = 0; i < uvtx->levels; i++) {
            gDPLoadTLUT_pal16((*gdl)++, i + 1, (u8*)&uvtx->palettes[i * 64] + 0x80000000);
        }
        texState |= 0x20000;
    } else {
        gDPSetTextureLUT((*gdl)++, G_TT_NONE);
        texState &= ~0x20000;
    }
    D_TEXT_B00024 = texState;
    if ((uvtx != NULL) && (uvtx->fmt == 1)) {
        texState |= 0x4000;
    } else {
        texState &= ~0x4000;
    }
    D_TEXT_B00024 = texState;
    return texState;
}

void func_TEXT_009F0(Gfx** gdl, s32 textureId, s32 xparam) {
    ParsedUVTX* uvtx;
    s32 changed;
    u32 currTextureId;

    changed = (xparam != D_TEXT_D0002C) ? 1 : 0;
    if (textureId == TEXTURE_NONE) {
        currTextureId = D_TEXT_B00024 & 0xFFF;
        if (currTextureId == TEXTURE_NONE) {
            if (changed == 0) {
                return;
            }
        }
        gSPTextureL((*gdl)++, 0, 0, 0, xparam, G_TX_RENDERTILE, G_OFF);
    } else {
        uvtx = TEXTURE(textureId);
        if (xparam != 0) {
            Gfx* dlist = uvtx->dlist;
            (*gdl)->words.w0 = (dlist->words.w0 & 0xFF00FFFF) | _SHIFTL(xparam, 16, 8);
            (*gdl)->words.w1 = dlist->words.w1;
            (*gdl)++;
        } else if (changed != 0) {
            Gfx* dlist = uvtx->dlist;
            (*gdl)->words.w0 = (dlist->words.w0 & 0xFF00FFFF) | _SHIFTL(0, 16, 8);
            (*gdl)->words.w1 = dlist->words.w1;
            (*gdl)++;
        }
    }
}

void func_TEXT_00B10(s32 arg0) {
    D_TEXT_B00008 ^= 1;
    D_TEXT_B00010[D_TEXT_B00008] = 0;
    D_TEXT_B00024 = 0xFFD;
    D_TEXT_B00004 = 0;
    if (D_TEXT_B00028 != NULL) {
        uvMemSet(D_TEXT_B00028, 0xFF, 0x1000);
    }
}

void func_TEXT_00B7C(void) {
    D_TEXT_B00024 = 0xFFE;
}

s32 func_TEXT_00B8C(s32 type) {
    if (type == 0) {
        return D_TEXT_B00010[1 - D_TEXT_B00008];
    }
    return 0;
}

void func_TEXT_00BBC(s32 textureId, ...) {
    ParsedUVTX* uvtx;
    va_list args;
    s32 prop;

    if (textureId == TEXTURE_NONE) {
        return;
    }
    uvtx = TEXTURE(textureId);
    va_start(args, textureId);
    if (uvtx == NULL) {
        return;
    }
    while (TRUE) {
        prop = va_arg(args, s32);
        switch (prop) {
        case 0:
            return;
        case 1:
            *va_arg(args, s32*) = uvtx->width;
            *va_arg(args, s32*) = uvtx->height;
            break;
        default:
            return;
        }
    }
}

void* func_TEXT_00C6C(void) {
    if (D_TEXT_B00028 == NULL) {
        D_TEXT_B00028 = _uvMemAlloc(0x1000, 8);
    }
    return D_TEXT_B00028;
}

void* func_TEXT_00CB0(void) {
    return D_TEXT_B00028;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TextureInterface*);
} D_TEXT_D00030 = { 0x2C, 0, func_TEXT_00000 };

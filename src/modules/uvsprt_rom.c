// uvsprt_rom.o: engine sprite module (SPRT): screen sprites built from textures and blits, drawn
// with the libultra sprite library (spX2*, the F3DEX_GBI_2 build of sp/sprite.c).
// uvSprtFromBitmap, func_SPRT_000A4, uvSprtFindFree, uvSprtDisplayList, uvSprtDrawAll, uvSprtDraw,
// uvSprtSetBlit, uvSprtGetWidth, uvSprtGetHeight and uvSprtProps are adapted from Pilotwings 64's
// src/kernel/sprite.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"
#include <compiler/ido/stdarg.h>
#include <assert.h>

#define GFX_STATE_TEXTURE_NONE 0xFFF

#define SPRT_PROPID_END         0
#define SPRT_PROPID_DIM         1  // s32 width, s32 height (sets the scale)
#define SPRT_PROPID_POS         2  // s32 x, s32 y
#define SPRT_PROPID_ENABLED     3  // s32
#define SPRT_PROPID_UNK6        6  // s32
#define SPRT_PROPID_COLOR       7  // s32 r, g, b, a
#define SPRT_PROPID_BLIT        9  // s32 blit id
#define SPRT_PROPID_TEX_ID      10 // s32 texture id
#define SPRT_PROPID_TRANSPARENT 11 // s32
#define SPRT_PROPID_CUTOUT      12 // s32
#define SPRT_PROPID_SCALE       13 // f32 x, f32 y
#define SPRT_PROPID_EXTERN      14 // s32

// the parts of a loaded UVTX texture this module reads
typedef struct {
    u8 pad0[0xC];
    void* buf;
    u8 pad10[0x1C - 0x10];
    u16 width;
    u16 height;
    u8 pad20;
    u8 fmt;
    u8 pad22[0x24 - 0x22];
    u8 bitdepth;
} ParsedUVTX;

// a loaded UVBT blit (Pilotwings 64 ParsedUVBT)
typedef struct {
    u8 pad0[0x2];
    s16 bmfmt;
    s16 bitdepth;
    s16 width;
    s16 height;
    s16 unkA;
    s16 texelHeight;
    s16 nbitmaps;
    void* buf;
    Bitmap* bitmap;
} ParsedUVBT;

typedef struct {
    /* 00 */ u8 enabled;
    /* 01 */ u8 used;
    /* 02 */ u8 unk2;
    /* 04 */ s32 pad4;
    /* 08 */ u16 textureId;
    /* 0C */ Bitmap* bitmap;
    /* 10 */ Sprite sprite;
} uvSprite_t; // size = 0x54

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x8];
    Gfx** (*getDlist)(void);
    u8 padC[0x84 - 0xC];
    s32 (*screenHeight)(void);
} GfxManagerInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0x58];
    void (*unk58)(void);
} GfxStateInterface;

extern void func_800019A8(void* iface);
extern void* func_800019B8(s32 tag, s32 index);
extern void* func_80001724(s32 tag, s32 index);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern s32* func_80003B64(s32 id);
extern void* _uvMemAllocAlign8(s32 size);
extern void uvMemSet(void* dst, s32 value, s32 size);

static uvSprite_t* D_SPRT_B00000; // sprite table (Pilotwings 64 gSprtTable1, a fixed array there)
static s32 D_SPRT_B00004;         // sprite count
static GfxManagerInterface* D_SPRT_B00008;
static GfxStateInterface* D_SPRT_B0000C;

// interface table this module fills (COMM header size 0x2C)
typedef struct {
    void (*unk00)(void);
    s32 (*findFree)(void);
    void (*unk08)(s32 spriteId);
    void (*drawAll)(void);
    void (*draw)(s32 spriteId);
    s16 (*getWidth)(s32 spriteId);
    s16 (*getHeight)(s32 spriteId);
    void (*props)(s32 spriteId, ...);
    void (*init)(Gfx** glistp);
    Gfx* (*spDraw)(Sprite* s);
    void (*finish)(Gfx** glistp);
} SpriteInterface;

void uvSprtFromBitmap(uvSprite_t* sprite, ParsedUVTX* uvtx);
void func_SPRT_000A4(uvSprite_t* sprite, ParsedUVTX* uvtx);
s32 uvSprtFindFree(void);
void func_SPRT_0023C(s32 spriteId);
void func_SPRT_00274(void);
void func_SPRT_00298(SpriteInterface* iface);
void uvSprtDisplayList(Gfx** gdl, uvSprite_t* sprite);
void uvSprtDrawAll(void);
void uvSprtDraw(s32 spriteId);
void uvSprtSetBlit(uvSprite_t* sprite, s32 blitId);
s16 uvSprtGetWidth(s32 spriteId);
s16 uvSprtGetHeight(s32 spriteId);
void uvSprtProps(s32 spriteId, ...);

void uvSprtFromBitmap(uvSprite_t* sprite, ParsedUVTX* uvtx) {
    if (sprite->textureId == 0xFFFF) {
        sprite->bitmap = NULL;
    }
    if (sprite->bitmap == NULL) {
        sprite->bitmap = _uvMemAllocAlign8(sizeof(Bitmap));
    }
    sprite->bitmap->width = uvtx->width - 1;
    sprite->bitmap->width_img = uvtx->width;
    sprite->bitmap->s = 0;
    sprite->bitmap->t = 0;
    sprite->bitmap->buf = uvtx->buf;
    sprite->bitmap->actualHeight = uvtx->height;
    sprite->bitmap->LUToffset = 0;
}

// Pilotwings 64 uvSprt_80230750
void func_SPRT_000A4(uvSprite_t* sprite, ParsedUVTX* uvtx) {
    Sprite* sp = &sprite->sprite;

    if (uvtx != NULL) {
        sp->width = uvtx->width - 1;
        sp->height = uvtx->height - 1;
        sp->bmheight = uvtx->height - 1;
        sp->bmHreal = uvtx->height;
        sp->bmfmt = 0;
        sp->bmsiz = 2;
        sp->attr = SP_TEXSHUF;
        if (uvtx->fmt != 1) {
            sp->attr |= SP_TRANSPARENT;
        }
        if (uvtx->fmt == 1) {
            sp->bmfmt = G_IM_FMT_I;
        } else if (uvtx->fmt == 2) {
            sp->bmfmt = G_IM_FMT_IA;
        } else {
            sp->bmfmt = G_IM_FMT_RGBA;
        }

        if (uvtx->bitdepth == 4) {
            sp->bmsiz = G_IM_SIZ_4b;
        } else if (uvtx->bitdepth == 8) {
            sp->bmsiz = G_IM_SIZ_8b;
        } else {
            sp->bmsiz = G_IM_SIZ_16b;
        }
        sp->scalex = 1.0f;
        sp->scaley = 1.0f;
    }

    sp->expx = 0;
    sp->expy = 0;
    sp->zdepth = 0x1234;
    sp->red = 255;
    sp->green = 255;
    sp->blue = 255;
    sp->alpha = 255;
    sp->startTLUT = 0;
    sp->nTLUT = 0;
    sp->LUT = NULL;
    sp->istart = 0;
    sp->istep = 1;
    sp->nbitmaps = 1;
    sp->ndisplist = (1 + 2) * 0xC;
    sp->scalex = 1.0f;
    sp->scaley = 1.0f;
    sp->bitmap = sprite->bitmap;
    sp->frac_s = 0;
    sp->frac_t = 0;
}

s32 uvSprtFindFree(void) {
    s32 i;

    for (i = 0; i < D_SPRT_B00004; i++) {
        if (D_SPRT_B00000[i].used == FALSE) {
            D_SPRT_B00000[i].used = TRUE;
            return i;
        }
    }
    return -1;
}

void func_SPRT_0023C(s32 spriteId) {
    D_SPRT_B00000[spriteId].enabled = FALSE;
    D_SPRT_B00000[spriteId].used = FALSE;
}

void func_SPRT_00274(void) {
    func_80003760('GMGR');
}

void func_SPRT_00298(SpriteInterface* iface) {
    uvSprite_t* sprite;
    s32* count;
    s32 i;

    func_800019A8(iface);
    iface->unk00 = func_SPRT_00274;
    iface->finish = spFinish;
    iface->findFree = uvSprtFindFree;
    iface->unk08 = func_SPRT_0023C;
    iface->drawAll = uvSprtDrawAll;
    iface->draw = uvSprtDraw;
    iface->getWidth = uvSprtGetWidth;
    iface->getHeight = uvSprtGetHeight;
    iface->props = uvSprtProps;
    iface->init = spInit;
    iface->spDraw = spDraw;
    count = func_80003B64(6);
    if (count == NULL) {
        D_SPRT_B00004 = 20;
    } else if (*count != 0) {
        D_SPRT_B00004 = *count;
    } else {
        D_SPRT_B00004 = 20;
    }
    D_SPRT_B00008 = func_80003520('GMGR');
    D_SPRT_B0000C = func_80003520('STAT');
    D_SPRT_B00000 = _uvMemAllocAlign8(D_SPRT_B00004 * sizeof(uvSprite_t));
    uvMemSet(D_SPRT_B00000, 0, D_SPRT_B00004 * sizeof(uvSprite_t));
    for (i = 0; i < D_SPRT_B00004; i++) {
        sprite = &D_SPRT_B00000[i];
        sprite->enabled = FALSE;
        sprite->used = FALSE;
        sprite->unk2 = FALSE;
        sprite->sprite.red = sprite->sprite.green = sprite->sprite.blue = sprite->sprite.alpha = 255;
        sprite->textureId = GFX_STATE_TEXTURE_NONE;
        sprite->bitmap = NULL;
    }
}

void uvSprtDisplayList(Gfx** gdl, uvSprite_t* sprite) {
    Sprite* sp = &sprite->sprite;

    sp->rsp_dl = *gdl;
    sp->rsp_dl_next = NULL;
    sp->attr &= ~SP_FASTCOPY;
    if (spDraw(sp) != NULL) {
        *gdl = sp->rsp_dl_next;
        (*gdl)--;
    }
}

void uvSprtDrawAll(void) {
    Gfx** gdl;
    uvSprite_t* sprite;
    s32 i;

    gdl = D_SPRT_B00008->getDlist();
    spInit(gdl);
    for (i = 0; i < D_SPRT_B00004; i++) {
        sprite = &D_SPRT_B00000[i];
        if ((sprite->enabled == FALSE) || (sprite->unk2 == FALSE)) {
            continue;
        }
        if (sprite->textureId == GFX_STATE_TEXTURE_NONE) {
            continue;
        }
        uvSprtDisplayList(gdl, sprite);
    }
    spFinish(gdl);
    (*gdl)--;
    if (D_SPRT_B0000C != NULL) {
        D_SPRT_B0000C->unk58();
    }
}

void uvSprtDraw(s32 spriteId) {
    uvSprite_t* sprite;
    Gfx** gdl;

    if (spriteId < D_SPRT_B00004) {
        sprite = &D_SPRT_B00000[spriteId];
        if (sprite->textureId != GFX_STATE_TEXTURE_NONE) {
            gdl = D_SPRT_B00008->getDlist();
            spInit(gdl);
            uvSprtDisplayList(gdl, sprite);
            spFinish(gdl);
            (*gdl)--;
            D_SPRT_B0000C->unk58();
        }
    }
}

void uvSprtSetBlit(uvSprite_t* sprite, s32 blitId) {
    ParsedUVBT* uvbt;
    Sprite* sp = &sprite->sprite;

    if ((uvbt = func_80001724('UVBT', blitId)) == NULL) {
        if ((uvbt = func_800019B8('UVBT', blitId)) == NULL) {
            return;
        }
    }
    sprite->sprite.bitmap = uvbt->bitmap;
    sprite->textureId = 0xFFFF;
    sprite->sprite.width = uvbt->width;
    sprite->sprite.height = uvbt->height;
    sprite->sprite.bitmap = uvbt->bitmap;
    sprite->sprite.nbitmaps = uvbt->nbitmaps;
    sprite->sprite.ndisplist = (uvbt->nbitmaps + 2) * 0xC;
    sprite->sprite.bmheight = uvbt->texelHeight;
    sprite->sprite.bmHreal = uvbt->texelHeight;
    sprite->sprite.bmfmt = uvbt->bmfmt;

    switch (uvbt->bitdepth) {
    case 4:
        sprite->sprite.bmsiz = G_IM_SIZ_4b;
        break;
    case 8:
        sprite->sprite.bmsiz = G_IM_SIZ_8b;
        break;
    case 16:
        sprite->sprite.bmsiz = G_IM_SIZ_16b;
        break;
    case 32:
        sprite->sprite.bmsiz = G_IM_SIZ_32b;
        break;
    }
    sprite->sprite.istart = 0;
    sprite->sprite.istep = 1;

    switch (uvbt->bmfmt) {
    case G_IM_FMT_RGBA:
        if (uvbt->bitdepth == 16) {
            sp->attr = SP_TEXSHUF;
        } else {
            sp->attr = 0;
        }
        break;
    case G_IM_FMT_IA:
    case G_IM_FMT_I:
        sp->attr = SP_TEXSHUF;
        break;
    }

    sp->expx = 0;
    sp->expy = 0;
    sp->zdepth = 0x1234;
    sp->red = 255;
    sp->green = 255;
    sp->blue = 255;
    sp->alpha = 255;
    sp->startTLUT = 0;
    sp->nTLUT = 0;
    sp->LUT = NULL;
    sp->frac_s = 0;
    sp->frac_t = 0;
    sp->scalex = 1.0f;
    sp->scaley = 1.0f;
}

s16 uvSprtGetWidth(s32 spriteId) {
    if (spriteId >= D_SPRT_B00004) {
        return 0;
    }
    return D_SPRT_B00000[spriteId].sprite.width;
}

s16 uvSprtGetHeight(s32 spriteId) {
    if (spriteId >= D_SPRT_B00004) {
        return 0;
    }
    return D_SPRT_B00000[spriteId].sprite.height;
}

void uvSprtProps(s32 spriteId, ...) {
    ParsedUVTX* uvtx;
    uvSprite_t* sprite;
    Sprite* sp;
    va_list args;
    s32 token;
    s32 w;
    s32 h;

    if (spriteId >= D_SPRT_B00004) {
        return;
    }

    sprite = &D_SPRT_B00000[spriteId];
    sp = &sprite->sprite;
    va_start(args, spriteId);

    while (TRUE) {
        token = va_arg(args, s32);
        switch (token) {
        case SPRT_PROPID_END:
            return;
        case SPRT_PROPID_DIM:
            w = va_arg(args, s32);
            if (w <= 0) {
                w = 1;
            }
            h = va_arg(args, s32);
            if (h <= 0) {
                h = 1;
            }
            if (sp->width > 0) {
                sp->scalex = (f32)w / sp->width;
            }
            if (sp->height > 0) {
                sp->scaley = (f32)h / sp->height;
            }
            if (sp->scalex == 1.0f && sp->scaley == 1.0f) {
                sp->attr &= ~SP_SCALE;
            } else {
                sp->attr |= SP_SCALE;
            }
            break;
        case SPRT_PROPID_SCALE:
            sp->scalex = va_arg(args, f32);
            sp->scaley = va_arg(args, f32);
            if (sp->scalex == 1.0f && sp->scaley == 1.0f) {
                sp->attr &= ~SP_SCALE;
            } else {
                sp->attr |= SP_SCALE;
            }
            break;
        case SPRT_PROPID_POS:
            sp->x = va_arg(args, s32);
            sp->y = D_SPRT_B00008->screenHeight() - va_arg(args, s32) - sp->height;
            break;
        case SPRT_PROPID_COLOR:
            sp->red = va_arg(args, s32);
            sp->green = va_arg(args, s32);
            sp->blue = va_arg(args, s32);
            sp->alpha = va_arg(args, s32);
            break;
        case SPRT_PROPID_ENABLED:
            sprite->enabled = va_arg(args, s32);
            break;
        case SPRT_PROPID_UNK6:
            sprite->unk2 = va_arg(args, s32);
            break;
        case SPRT_PROPID_BLIT:
            uvSprtSetBlit(sprite, va_arg(args, s32));
            break;
        case SPRT_PROPID_TEX_ID:
            sprite->textureId = va_arg(args, s32);
            if (sprite->textureId != GFX_STATE_TEXTURE_NONE) {
                uvtx = func_80001724('UVTX', sprite->textureId);
                if (uvtx == NULL) {
                    sprite->textureId = GFX_STATE_TEXTURE_NONE;
                } else {
                    uvSprtFromBitmap(sprite, uvtx);
                    func_SPRT_000A4(sprite, uvtx);
                }
            }
            break;
        case SPRT_PROPID_TRANSPARENT:
            if (va_arg(args, s32) == 0) {
                sp->attr &= ~SP_TRANSPARENT;
            } else {
                sp->attr |= SP_TRANSPARENT;
            }
            break;
        case SPRT_PROPID_CUTOUT:
            if (va_arg(args, s32) == 0) {
                sp->attr &= ~SP_CUTOUT;
            } else {
                sp->attr |= SP_CUTOUT;
            }
            break;
        case SPRT_PROPID_EXTERN:
            if (va_arg(args, s32) == 0) {
                sp->attr &= ~SP_EXTERN;
            } else {
                sp->attr |= SP_EXTERN;
            }
            break;
        }
    }
}

// The libultra sprite library (ultralib src/sp/sprite.c, built as spriteex2.c with F3DEX_GBI_2;
// see tools/ultralib/PROVENANCE.md), without spSetZ, spMove and spScissor.
// The library's statics keep their address names (the defines below give the library's names).
static s32 D_SPRT_B00010;
static s32 D_SPRT_B00014;
static s32 D_SPRT_B00018;
static s32 D_SPRT_B0001C;
#define scissor_xmax D_SPRT_B00010
#define scissor_ymax D_SPRT_B00014
#define scissor_xmin D_SPRT_B00018
#define scissor_ymin D_SPRT_B0001C

static int* D_SPRT_D00000 = NULL;
#define prev_bmbuf D_SPRT_D00000

/*
 * drawbitmap()
 *
 *   Draws a bitmap from a sprite at a location on the screen.  If the
 *   "usevert" flag is set, then the routine will use vertices and triangles
 *   to draw the bitmap.  Otherwise, the texture rectangle instruction
 *   will be used.
 */

static void
drawbitmap (Gfx **glp, Sprite *s, Bitmap *b,
	    s32 x, s32 y, s32 xx, s32 yy, s32 fs, s32 ft, s32 sx, s32 sy)
{
    s32 rs, rt;
    s32 rxh, ryh;
    s32 rxl, ryl;
    Gfx *gl;
    s32 tex_width, tex_height;
    Gtexrect gt, *g;
    s32 s_clamp, t_clamp,
	s_mask,  t_mask, 
	s_lod,   t_lod;

    g = &gt;

    tex_width = b->width_img;
    tex_height= s->bmHreal;
    
#ifdef rmDEBUG
    rmonPrintf("\tdrawbitmap (buf= 0x%08x; x,y= %d,%d; w,h= %d,%d )\n",
	    b->buf, x, y, b->width, s->bmheight );
#endif
    gl = *glp;

    /* Scissoring */
    if( (x >= scissor_xmax) || (y >= scissor_ymax) ) {
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Upper Left corner (%d,%d) beyond range (%d,%d)\n",
		x, y, scissor_xmax, scissor_ymax );
#endif
	return;
    }

    if( (xx < scissor_xmin) || (yy < scissor_ymin) ) {
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Lower Right corner (%d,%d) not in range (%d,%d)\n",
		xx, yy, scissor_xmin, scissor_ymin );
#endif
	return;
    }


	if (x < scissor_xmin) {
	    rxh = scissor_xmin*4;
	    rs = (b->s<<5) + fs + (((scissor_xmin - x)*sx)>>5);
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Left Edge (%d) not in range (%d,%d)\n",
		x, scissor_xmin, scissor_xmax );
#endif
	} else {
	    rxh = x*4;
	    rs = (b->s<<5) + fs;
	};

	if (y < scissor_ymin) {
	    ryh = scissor_ymin*4;
	    rt = (b->t<<5) + ft + (((scissor_ymin-y)*sy)>>5);
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Top Edge (%d) not in range (%d,%d)\n",
		y, scissor_ymin, scissor_ymax );
#endif
	} else {
	    ryh = y*4;
	    rt = (b->t<<5) + ft;
	}

	if( xx >= scissor_xmax ) {
	    rxl = scissor_xmax*4;
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Right Edge (%d) not in range (%d,%d)\n",
		xx, scissor_xmin, scissor_xmax );
#endif
	} else {
	    rxl = xx*4;
	};

	if( yy >= scissor_ymax ) {
	    ryl = scissor_ymax*4;
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: Bottom Edge (%d) not in range (%d,%d)\n",
		yy, scissor_ymin, scissor_ymax );
#endif
	} else {
	    ryl = yy*4;
	};

	s_clamp = G_TX_CLAMP;	t_clamp = G_TX_CLAMP;
	s_mask  = G_TX_NOMASK;	t_mask  = G_TX_NOMASK;
	s_lod   = G_TX_NOLOD;	t_lod   = G_TX_NOLOD;

#define LOAD_TEX

#ifdef LOAD_TEX
    if( b->buf != prev_bmbuf ) {
	switch(s->bmsiz) 
	  {
#if BUILD_VERSION >= VERSION_J
	  case G_IM_SIZ_DD:
		gDPLoadTextureTile_4b(gl++, b->buf, s->bmfmt, tex_width, tex_height,
							  b->s, b->t,
							  b->s + b->width,b->t + b->actualHeight,
							  0,
							  s_clamp, t_clamp,
							  s_mask,  t_mask, 
							  s_lod,   t_lod);
		break;
#endif
	  case G_IM_SIZ_4b:
		if (s->attr & SP_TEXSHUF) {
		  gDPLoadTextureBlock_4bS(gl++, b->buf, s->bmfmt,
								  tex_width, tex_height, 0, 
								  s_clamp, t_clamp,
								  s_mask,  t_mask, 
								  s_lod,   t_lod);
		} else {
		  gDPLoadTextureBlock_4b(gl++, b->buf, s->bmfmt,
								 tex_width, tex_height, 0, 
								 s_clamp, t_clamp,
								 s_mask,  t_mask, 
								 s_lod,   t_lod);
		};
	    break;

	  case G_IM_SIZ_8b:
	    if (s->attr & SP_TEXSHUF) {
		gDPLoadTextureBlockS(gl++, b->buf, s->bmfmt, G_IM_SIZ_8b,
				    tex_width, tex_height, 0,
				       s_clamp, t_clamp,
				       s_mask,  t_mask, 
				       s_lod,   t_lod);
	    } else {
		gDPLoadTextureBlock(gl++, b->buf, s->bmfmt, G_IM_SIZ_8b,
				    tex_width, tex_height, 0,
				       s_clamp, t_clamp,
				       s_mask,  t_mask, 
				       s_lod,   t_lod);
	    };
	    break;
	  case G_IM_SIZ_16b:
	    if (s->bmfmt == G_IM_FMT_YUV ) {
		if (s->attr & SP_TEXSHUF) {
		    gDPLoadTextureBlockYuvS(gl++, b->buf, s->bmfmt, G_IM_SIZ_16b,
					tex_width, tex_height, 0,
					   s_clamp, t_clamp,
					   s_mask,  t_mask, 
					   s_lod,   t_lod);
		} else {
		    if( b->LUToffset != 0 ) { /* Split Y and UV areas */
			unsigned char *uv, *addr;
			int j;
			s32 tmem, siz;

			gDPSetTextureImage( gl++, G_IM_FMT_I, G_IM_SIZ_8b, 1, b->buf);
			gDPSetTile( gl++, G_IM_FMT_I, G_IM_SIZ_8b, 0, 256, G_TX_LOADTILE, 0,
					t_clamp, t_mask, t_lod,
					s_clamp, s_mask, s_lod );
			gDPLoadSync( gl++ );
			gDPLoadBlock( gl++, G_TX_LOADTILE, 0,0, tex_width*tex_height -1,
				      CALC_DXT(tex_width,1) );
			gDPLoadSync( gl++ );

			uv = ((unsigned char *)b->buf) +
				((tex_width*tex_height)/2)*b->LUToffset;

			for( j=0; j<=(tex_height/2); j++ ) {
			    addr = uv + ((tex_height/2) -2 -j)*tex_width;
			    siz = 3*tex_width;
			    tmem = (tex_width/8)*(tex_height - 2 - 2*j);
			    if( tmem < 0 ) {
				addr += (-tmem)*8;
				siz -= (-tmem)*8;
				tmem = 0;
			    };
			    if( j == 0 )
				siz = 2*tex_width;

			    gDPSetTextureImage( gl++, G_IM_FMT_I, G_IM_SIZ_8b, 1, addr);
			    gDPSetTile( gl++, G_IM_FMT_I, G_IM_SIZ_8b, 0, tmem,
					    G_TX_LOADTILE, 0,
					    t_clamp, t_mask, t_lod,
					    s_clamp, s_mask, s_lod );
			    gDPLoadSync( gl++ );
			    gDPLoadBlock( gl++, G_TX_LOADTILE, 0,0, siz -1,
					  CALC_DXT(tex_width,1) );
			    gDPLoadSync( gl++ );
			};

			gDPSetTile( gl++, s->bmfmt, G_IM_SIZ_16b, (((tex_width) * 1)+7)>>3, 0,
				    G_TX_RENDERTILE, 0,
				    t_clamp, t_mask, t_lod,
				    s_clamp, s_mask, s_lod );
			gDPSetTileSize( gl++, G_TX_RENDERTILE, 0, 0,
					((tex_width)-1) << G_TEXTURE_IMAGE_FRAC,
					((tex_height)-1) << G_TEXTURE_IMAGE_FRAC );

		    } else {
			gDPLoadTextureBlockYuv(gl++, b->buf, s->bmfmt, G_IM_SIZ_16b,
					    tex_width, tex_height, 0,
					       s_clamp, t_clamp,
					       s_mask,  t_mask, 
					       s_lod,   t_lod);
		    };
		};
	    } else {
		if (s->attr & SP_TEXSHUF) {
		    gDPLoadTextureBlockS(gl++, b->buf, s->bmfmt, G_IM_SIZ_16b,
					tex_width, tex_height, 0,
					   s_clamp, t_clamp,
					   s_mask,  t_mask, 
					   s_lod,   t_lod);
		} else {
		    gDPLoadTextureBlock(gl++, b->buf, s->bmfmt, G_IM_SIZ_16b,
					tex_width, tex_height, 0,
					   s_clamp, t_clamp,
					   s_mask,  t_mask, 
					   s_lod,   t_lod);
		};
	    };
	    break;
	  case G_IM_SIZ_32b:
	    if (s->attr & SP_TEXSHUF) {
		gDPLoadTextureBlockS(gl++, b->buf, s->bmfmt, G_IM_SIZ_32b,
				    tex_width, tex_height, 0,
				       s_clamp, t_clamp,
				       s_mask,  t_mask, 
				       s_lod,   t_lod);
	    } else {
		gDPLoadTextureBlock(gl++, b->buf, s->bmfmt, G_IM_SIZ_32b,
				    tex_width, tex_height, 0,
				       s_clamp, t_clamp,
				       s_mask,  t_mask, 
				       s_lod,   t_lod);
	    };
	    break;
       }
       prev_bmbuf = b->buf;
    }
#endif /* LOAD_TEX */


	g->cmd = G_TEXRECT;
	g->tile = 0;

	g->xh = rxh;
	g->xl = rxl;
	g->yh = ryh;
	g->yl = ryl;

	g->s = rs;
	g->t = rt;

	if ((s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
	    g->dsdx = sx * 4;
	else
	    g->dsdx = sx;

	g->dtdy = sy;

#ifdef rmDEBUG
    rmonPrintf("\trect (xh,l= %d,%d, yh,l= %d,%d, s,t= %d,%d, dsdx=%d, dtdy=%d )\n",
	    rxh,rxl,ryh,ryl,rs,rt,g->dsdx,sy );
#endif

    gSPTextureRectangle(gl++,g->xh,g->yh,g->xl,g->yl,g->tile,g->s,g->t,g->dsdx,g->dtdy);

    gDPPipeSync(gl++);

    *glp = gl;
}

static u16 D_SPRT_D00004 = 0;
#define sp_attr D_SPRT_D00004

void
spInit( Gfx **glistp )
{
    Gfx		*gl;

    gl = *glistp;

#ifdef DEBUG
    emPrintf("spInit ()\n" );
#endif
    sp_attr = 0;

    scissor_xmin = 0;
    scissor_ymin = 0;

    scissor_xmax = 320;
    scissor_ymax = 240;

    /* Turn on texturing */
    gDPPipeSync         ( gl++ );
    gDPSetCycleType     ( gl++, G_CYC_1CYCLE);
    gSPTexture          ( gl++, 0x8000, 0x8000, 0,  G_TX_RENDERTILE, G_ON);
    gDPSetAlphaCompare  ( gl++, G_AC_NONE   );
    gDPSetTexturePersp  ( gl++, G_TP_NONE   );
    gDPSetTextureFilter ( gl++, G_TF_BILERP );
    gDPSetTextureConvert( gl++, G_TC_FILT   );
    gDPSetTextureDetail ( gl++, G_TD_CLAMP  );
    gDPSetTextureLOD    ( gl++, G_TL_TILE   );
    gDPSetTextureLUT    ( gl++, G_TT_NONE   );

#define SPRITE_SURF	G_RM_TEX_EDGE
#define SPRITE_SURF2	G_RM_TEX_EDGE2

    gDPSetRenderMode( gl++, SPRITE_SURF, SPRITE_SURF2);

    *glistp = gl;
}


// spX2Draw: ultralib src/sp/sprite.c spDraw with Beetle's combine-mode block. Unnatural spellings
// that byte-match (each MEASURED):
// - the three sp_attr stores go through a pointer local (pattr): direct `lui $at` stores while
//   the reads keep the register-held address;
// - dead stores at the top (ft, tx, x2) and before the bitmap loop (tx) number the b->width,
//   isy, x + b->width and loop ty items early: the temporary slots of isy and s->nbitmaps and
//   the order of the reloads after the drawbitmap call;
// - gDPLoadTLUT and the second gDPLoadSync written out with `_g = (Gfx *)((u32)_g | 0);`: three
//   packet pointers outrank the s->bmfmt value, which then takes $t0;
// - three `s = (Sprite *)((u32)s | 0);` before the drawbitmap call keep s in $a1.

/*
 * spDraw()
 *
 *   Draws all of the sprites that are associated with bitmaps and that
 *   are supposed to be drawn (spDraw()).  They are drawn from 0 to maxsp,
 *   so sprites with higher numbers will overwrite lower-numbered sprites.
 *
 */
Gfx *
spDraw ( Sprite   *s )
{
    int		i;
    s32		x, y;
    float	sx, sy;
    Bitmap 	*b;
    Gfx		*gl;
#ifndef NDEBUG
    Gfx		*ogl;
#endif
    Gfx		*dl_start;
    s32		isx, isy;
    s32		tx, ty;
    s32		tx2, ty2;
    s32		x2, y2;
    float	ftx, fty;
    s32		fs, ft;
    s32		ex, ey;
    u16 *pattr = &sp_attr;

#ifdef rmDEBUG
    rmonPrintf("spDraw (Sprite 0x%08x )\n", s );
#endif

    if (s->attr & SP_HIDDEN)
	return(NULL);

    prev_bmbuf = NULL;

    gl = s->rsp_dl_next;
    if( gl == NULL )
	gl = s->rsp_dl;
    dl_start = gl;

#ifndef NDEBUG
    ogl = gl;
#endif

    b  = s->bitmap;
    ft = b->width; // dead stores (see above)
    tx = (int) ((1<<10) / sy + 0.5F);
    x2 = x + b->width;
    ex = 0;
    ey = 0;

    if (sp_attr & SP_EXTERN)	/* previous attr was extern? */
	*pattr = ~s->attr;	/* Assume previous modes are all different
				   from new ones */

    if (s->attr & SP_EXTERN)	/* current attr is extern? */
	*pattr = s->attr;	/* Assume all settings should remain the same */

    if (s->attr != sp_attr) {
	if ((s->attr & SP_TRANSPARENT) && !(sp_attr & SP_TRANSPARENT)) {
	    gDPSetRenderMode( gl++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
	} else if (!(s->attr & SP_TRANSPARENT) &&
		   (sp_attr & SP_TRANSPARENT)) {
	    gDPSetRenderMode( gl++,
			     SPRITE_SURF, SPRITE_SURF2);
	}

	if ((s->attr & SP_CUTOUT) && !(sp_attr & SP_CUTOUT)) {
	    gDPSetBlendColor ( gl++, 0xff, 0xff, 0xff, 0x01);
	    gDPSetAlphaCompare ( gl++, G_AC_THRESHOLD) ;
	} else if (!(s->attr & SP_CUTOUT) && (sp_attr & SP_CUTOUT)) {
	    gDPSetAlphaCompare ( gl++, G_AC_NONE) ;
	}

	if( (s->attr & SP_TEXSHIFT) && !(sp_attr & SP_TEXSHIFT) ) {
	    gDPSetTextureFilter( gl++, G_TF_AVERAGE );
	} else if( !(s->attr & SP_TEXSHIFT) && (sp_attr & SP_TEXSHIFT) ) {
	    gDPSetTextureFilter( gl++, G_TF_BILERP );
	};

    };

    *pattr = s->attr;

    if( sp_attr & SP_Z ) {
	gDPSetPrimDepth(gl++, s->zdepth, 0);
    };


    gDPSetPrimColor( gl++, 0, 0, s->red, s->green, s->blue, s->alpha);

    if (s->bmfmt == G_IM_FMT_IA) {
	if( s->alpha == 255 ) {
	    gDPSetCombineMode ( gl++,
			       G_CC_MODULATEIA_PRIM,
			       G_CC_MODULATEIA_PRIM);
	} else {
	    gDPSetCombineMode ( gl++,
			       G_CC_MODULATEIA_PRIM,
			       G_CC_MODULATEIA_PRIM);
	};
    } else if (s->bmfmt == G_IM_FMT_I) {
	gDPSetCombineMode ( gl++,
			   G_CC_MODULATEI_PRIM,
			   G_CC_MODULATEI_PRIM);
    } else {
	if( s->alpha == 255 ) {
	    gDPSetCombineMode ( gl++,
			       G_CC_MODULATEIDECALA_PRIM,
			       G_CC_MODULATEIDECALA_PRIM);
	} else {
	    gDPSetCombineMode ( gl++,
			       G_CC_MODULATERGBA_PRIM,
			       G_CC_MODULATERGBA_PRIM);
	};
    }


    if( s->bmfmt == G_IM_FMT_CI ) {
	gDPSetTextureLUT( gl++, G_TT_RGBA16);
	{ gDPSetTextureImage(gl++, G_IM_FMT_RGBA, G_IM_SIZ_16b, 1, s->LUT); gDPTileSync(gl++); gDPSetTile(gl++, 0, 0, 0, 256+s->startTLUT, G_TX_LOADTILE, 0 , 0, 0, 0, 0, 0, 0); gDPLoadSync(gl++); { Gfx *_g = (Gfx *)gl++; _g = (Gfx *)((u32)_g | 0); _g->words.w0 = _SHIFTL(G_LOADTLUT, 24, 8); _g->words.w1 = _SHIFTL((G_TX_LOADTILE), 24, 3) | _SHIFTL((s->nTLUT-1), 14, 10); } { Gfx *_g = (Gfx *)(gl++); _g = (Gfx *)((u32)_g | 0); _g->words.w0 = _SHIFTL(G_RDPPIPESYNC, 24, 8); _g->words.w1 = 0; } }
	{ Gfx *_g = (Gfx *)(gl++); _g = (Gfx *)((u32)_g | 0); _g->words.w0 = _SHIFTL(G_RDPLOADSYNC, 24, 8); _g->words.w1 = 0; }
    };

#define MY_K0   (175 & 0x1ff)
#define MY_K1   (-43 & 0x1ff)
#define MY_K2   (-89 & 0x1ff)
#define MY_K3   (222 & 0x1ff)
#define MY_K4   (114 & 0x1ff)
#define MY_K5   (42 & 0x1ff)

    if( (s->bmfmt == G_IM_FMT_YUV) && (s->attr & SP_FASTCOPY) ) {
	gDPSetTextureConvert( gl++, G_TC_CONV);
	gDPSetTextureFilter( gl++, G_TF_POINT);
	gDPSetCombineMode( gl++, G_CC_1CYUV2RGB, G_CC_1CYUV2RGB);
	gDPSetConvert( gl++, MY_K0, MY_K1, MY_K2, MY_K3, MY_K4, MY_K5);
    } else if(s->bmfmt == G_IM_FMT_YUV) {
	gDPSetCycleType( gl++, G_CYC_2CYCLE );
	gDPSetTextureFilter( gl++, G_TF_BILERP);
	gDPSetTextureConvert( gl++, G_TC_FILTCONV);
	gDPSetConvert( gl++, MY_K0, MY_K1, MY_K2, MY_K3, MY_K4, MY_K5);
	gDPSetCombineMode( gl++, G_CC_YUV2RGB, G_CC_PASS2);
    }

    if (s->attr & SP_SCALE) {
	sx = s->scalex;
	sy = s->scaley;
    } else {
	sx = 1.0F;
	sy = 1.0F;
    }

    isx = (int) ((1<<10) / sx + 0.5F);
    isy = (int) ((1<<10) / sy + 0.5F);

    if( b ) {

	if( (s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
	    gDPSetCycleType( gl++, G_CYC_COPY);

	x = 0.0F;
	y = 0.0F;

	fty = s->y+y*sy;
	ty = (int) ( fty  + 0.99999F);
	ft = (int) (isy * (ty - fty));
	ft = (ft + 16)>>5;
	if( s->attr & SP_TEXSHIFT )
	    ft += 16;			/* 1/2 Texel for AntiAliasing */

	if( s->attr & SP_FRACPOS )
	    ft += s->frac_t;		/* Micro-positioning */

	y2 = y + s->bmheight;
	ty2 = (int) (s->y+y2*sy + 0.99999F);

	if( (s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
	    ty2--;


#ifdef rmDEBUG
    rmonPrintf("\tiscale=(%d,%d), %d bitmaps, sprite_size=(%d,%d)\n",
	    isx, isy, s->nbitmaps, s->width, s->height );
#endif

	tx = (int) ( fty  + 0.9999F); // dead store (see above)
	for( i=0; (i < s->nbitmaps) && (b->width > 0); i++, b++ ) {

	    if( (x+b->width) > s->width ) { /* Next bitmap hits edge? */
		int bh;

		x = 0;
		fs = 0;
		ex = 0;
		ey += s->expy;
		y += s->bmheight;	     /* Wrap to next line */
		y2 = y + s->bmheight;	     /* Wrap to next line */

	        fty = s->y+y*sy;
		ty = (int) ( fty  + 0.9999F);
		ft = (int) (isy * (ty - fty));
		ft = (ft + 16)>>5;
		if( s->attr & SP_TEXSHIFT )
		    ft += 16;			/* 1/2 Texel for AntiAliasing */

		if( s->attr & SP_FRACPOS )
		    ft += s->frac_t;		/* Micro-positioning */

		ty2 = (int) (s->y+y2*sy + 0.9999F);

		ty  += ey;
		ty2 += ey;

		if( (s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
		    ty2--;

		/* Fill out to rect. bdy? */

		if( (b->actualHeight != 0) )
		    bh = b->actualHeight;
		else
		    bh = s->bmheight;

		if( (y + bh) > s->height ) /* Can't wrap any more? */
		    break;
	    };

#ifdef rmDEBUG
    rmonPrintf("bm# %d, x,y=(%d,%d) width=%d \n", i, x, y, b->width );
#endif

	    ftx = s->x+x*sx;
	    tx = (s32) (ftx + 0.9999F);
	    fs = (s32) (isx * (tx - ftx));
	    fs = (fs + 16)>>5;
	    if( s->attr & SP_TEXSHIFT )
		fs += 16;			/* 1/2 Texel for AntiAliasing */

	    if( s->attr & SP_FRACPOS )
		fs += s->frac_s;		/* Micro-positioning */

	    x2 = x + b->width;
	    tx2 = (int) (s->x+x2*sx + 0.9999F);

	    if( (b->actualHeight != 0) ) {
		y2 = y + b->actualHeight;
		ty2 = (s32) (s->y+y2*sy + 0.9999F);
		ty2 += ey;

		if( (s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
		    ty2--;
	    };

#ifdef rmDEBUG
	    rmonPrintf("\tfull(%g,%g) = int(%d,%d) + frac(%d,%d)\n",
		    ftx, fty, tx,ty, fs,ft );
#endif

	    tx  += ex;
	    tx2 += ex;

	    if( (s->attr & SP_FASTCOPY) && (s->bmfmt != G_IM_FMT_YUV) )
		tx2--;

	    if( b->buf != NULL ) { 	/* Skip over null bitmaps (blanks) */
		// three identity assignments: six more references to s in the call block
		// (priority 211/32 -> 271/32), so s is coloured before b->width and takes $a1
		s = (Sprite *)((u32)s | 0);
		s = (Sprite *)((u32)s | 0);
		s = (Sprite *)((u32)s | 0);
		drawbitmap ( &gl, s, b, tx, ty, tx2, ty2, fs, ft, isx, isy);
	    }

	    x += b->width;
	    ex += s->expx;
	}

	if (s->attr & SP_FASTCOPY)
	    gDPSetCycleType( gl++, G_CYC_1CYCLE);

	if(s->bmfmt == G_IM_FMT_YUV) {
	    gDPSetCycleType( gl++, G_CYC_1CYCLE);
	    gDPSetTextureFilter ( gl++, G_TF_BILERP );
	    gDPSetTextureConvert( gl++, G_TC_FILT   );
	};

    } else {
	int rgba;

	x = (s32)s->x;
	y = (s32)s->y;
	x2 = s->x + (s->width*sx)-1;
	y2 = s->y + (s->height*sy)-1;

	if( ( x >= scissor_xmax) || (y >= scissor_ymax) ) {
#ifdef DEBUG_SCISSOR
	    emPrintf("Sprite Scissoring: FILL Upper Left corner (%d,%d) beyond range (%d,%d)\n",
		    x, y, scissor_xmax, scissor_ymax );
#endif
	} else if( ( x2 < scissor_xmin) || (y2 < scissor_ymin) ) {
#ifdef DEBUG_SCISSOR
	emPrintf("Sprite Scissoring: FILL Lower Right corner (%d,%d) below range (%d,%d)\n",
		x2, y2, scissor_xmin, scissor_ymin );
#endif
	} else {

	    if( x < scissor_xmin )
		x = scissor_xmin;

	    if( x2 >= scissor_xmax )
		x2 = scissor_xmax - 1;

	    if( y < scissor_ymin )
		y = scissor_ymin;

	    if( y2 >= scissor_ymax )
		y2 = scissor_ymax - 1;

	    rgba = GPACK_RGBA5551((s->red), (s->green), (s->blue), (s->alpha>>7));

	    gSPTexture ( gl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
	    gDPSetCycleType( gl++, G_CYC_FILL);
	    gDPSetFillColor( gl++, (rgba << 16) | (rgba) );

	    gDPFillRectangle(  gl++, x,y, x2,y2 );
	    gDPSetCycleType( gl++, G_CYC_1CYCLE);
	    gSPTexture ( gl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_ON);
	}
    }

    if( s->bmfmt == G_IM_FMT_CI ) {
	gDPSetTextureLUT( gl++, G_TT_NONE);
    };

    gSPEndDisplayList ( gl++ );

    assert((gl - ogl) < s->ndisplist);
    s->rsp_dl_next   = gl;
    return(  dl_start );
}

void
spFinish( Gfx **glistp )
{
    Gfx *gl;

    gl = *glistp;

    /* Turn off texturing */
    gSPTexture ( gl++, 0x8000, 0x8000, 0, G_TX_RENDERTILE, G_OFF);
    gDPSetCombineMode ( gl++, G_CC_SHADE, G_CC_SHADE);

    if (sp_attr & SP_TRANSPARENT) {
	/* Turn off transparency */
	gDPSetRenderMode( gl++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    }

    if (sp_attr & SP_CUTOUT) {
	/* Turn off Alpha write enable */
	gDPSetAlphaCompare ( gl++, G_AC_NONE) ;
    }

    gSPEndDisplayList ( gl++ );

    *glistp = gl;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SpriteInterface*);
} D_SPRT_D00008 = { 0x2C, 0, func_SPRT_00298 };

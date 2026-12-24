// uvfont_rom.o: engine font module (FONT): bitmap-font text drawn with the sprite module.
// uvFontScale, uvFontColor, uvFontWidth and uvFontHeight are Pilotwings 64's src/kernel/font.c
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md); the other functions are adapted from it.
#include "common.h"

#define FONT_MAX_MSG_LEN 50
#define FONT_MSG_COUNT 50

// a loaded UVFT font object (Pilotwings 64 ParsedUVFT)
typedef struct ParsedUVFT {
    char* str;
    u8 pad4[0x4];
    u8 bmfmt;
    u8 bmsiz;
    Bitmap* bitmap;
} ParsedUVFT;

// one printed string: position, scale, colour, glyph indices and font (Pilotwings 64 Unk80289380)
typedef struct FontMessage {
    s32 x;
    s32 y;
    f32 scaleX;
    f32 scaleY;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s16 str16[FONT_MAX_MSG_LEN];
    ParsedUVFT* font;
} FontMessage; // size = 0x7C

// interface table of the string module (tag STRG)
typedef struct {
    void (*unk00)(void);
    char* (*strchr)(const char* str, char ch);
    s32 (*strlen)(const char* str);
} StringInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x8];
    Gfx** (*getDlist)(void);
    u8 padC[0x10 - 0xC];
    void* (*unk10)(s32);
    u8 pad14[0x84 - 0x14];
    s32 (*screenHeight)(void);
} GfxManagerInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*add)(void* list, void (*func)(s32), s32, s32);
    void (*remove)(void* list, void (*func)(s32));
} CallbackInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0x58];
    void (*unk58)(void);
} GfxStateInterface;

// interface table of the sprite module (tag SPRT)
typedef struct {
    u8 pad0[0x20];
    void (*init)(Gfx** gdl);
    Gfx* (*draw)(Sprite* sprite);
    void (*finish)(Gfx** gdl);
} SpriteInterface;

extern void func_800019A8(void* iface);
extern void* func_800019B8(s32 tag, s32 index);
extern void* func_80001724(s32 tag, s32 index);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);

static Bitmap D_FONT_B00000[FONT_MAX_MSG_LEN];      // Pilotwings 64 sFontBitmaps
static FontMessage D_FONT_B00320[FONT_MSG_COUNT];   // Pilotwings 64 sFontMessages
static s32 D_FONT_B01B58;                           // messages drawn this frame
static StringInterface* D_FONT_B01B5C;
static GfxManagerInterface* D_FONT_B01B60;
static CallbackInterface* D_FONT_B01B64;
static GfxStateInterface* D_FONT_B01B68;
static SpriteInterface* D_FONT_B01B6C;

Sprite D_FONT_D00000 = {
    0,                      // x
    0,                      // y
    0,                      // width
    0,                      // height
    1.0f,                   // scalex
    1.0f,                   // scaley
    0,                      // expx
    0,                      // expy
    1,                      // attr
    0x1234,                 // zdepth
    255,                    // red
    255,                    // green
    255,                    // blue
    255,                    // alpha
    0,                      // startTLUT
    0,                      // nTLUT
    NULL,                   // LUT
    0,                      // istart
    1,                      // istep
    25 * FONT_MAX_MSG_LEN,  // nbitmaps
    15024,                  // ndisplist
    15,                     // bmheight
    128,                    // bmHreal
    G_IM_FMT_IA,            // bmfmt
    G_IM_SIZ_4b,            // bmsiz
    D_FONT_B00000,          // bitmap
    NULL,                   // rsp_dl
    NULL,                   // rsp_dl_next
    0,                      // frac_s
    0                       // frac_t
}; // Pilotwings 64 sFontSprite

u8 D_FONT_D00044 = 0xFF; // Pilotwings 64 sFontColorR
u8 D_FONT_D00048 = 0xFF; // Pilotwings 64 sFontColorG
u8 D_FONT_D0004C = 0xFF; // Pilotwings 64 sFontColorB
u8 D_FONT_D00050 = 0xFF; // Pilotwings 64 sFontColorA
s32 D_FONT_D00054 = 0;
s32 D_FONT_D00058 = 0;
f32 D_FONT_D0005C = 1.0f; // Pilotwings 64 sFontScaleX
f32 D_FONT_D00060 = 1.0f; // Pilotwings 64 sFontScaleY
s32 D_FONT_D00064 = 8;    // Pilotwings 64 sFontCurWidth
s32 D_FONT_D00068 = 0;    // Pilotwings 64 sFontMsgCount
ParsedUVFT* D_FONT_D0006C = NULL; // current font


// interface table this module fills (COMM header size 0x2C)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    s32 (*unk10)(s16* str16);
    s32 (*unk14)(s16* str16);
    s32 (*width)(const char* str);
    s32 (*height)(void);
    s32 (*printStr16)(s32 x, s32 y, s16* str16, s32 strLen, s32 end);
    void (*printStr)(s32 x, s32 y, char* str);
    void (*genDlist)(void);
} FontInterface;

void func_FONT_00148(void);
void uvFontSet(s32 fontId);
void uvFontScale(f64 x, f64 y);
void uvFontColor(u8 r, u8 g, u8 b, u8 a);
s32 func_FONT_0028C(s16* str16);
s32 func_FONT_00298(s16* str16);
s32 uvFontStrWidth(ParsedUVFT* font, const char* str);
s32 uvFontWidth(const char* str);
s32 uvFontHeight(void);
s32 uvFontPrintStr16(s32 x, s32 y, s16* str16, s32 strLen, s32 end);
void uvFontPrintStr(s32 x, s32 y, char* str);
s32 uvFontSpriteWidth(Sprite* sprite, s16* str16, ParsedUVFT* font);
void uvFontMsgGenDlist(Gfx** gdl, FontMessage* msg);
void func_FONT_00840(s32 arg0);
void uvFontGenDlist(void);

// IDO's assembler breaks instruction-scheduling ties by source line number. The ROM issues the
// STRG tag load after the second address of the table store group, so the lookup must carry the
// line number of the third table store (iface->set): the first #line gives it that number, the
// second restores the file's real numbering (the same law as uvcolor_rom.c's and uvfmtx_rom.c's
// entries).
void func_FONT_00000(FontInterface* iface) {
    func_800019A8(iface);
    iface->unk00 = func_FONT_00148;
    iface->genDlist = uvFontGenDlist;
    iface->set = uvFontSet;
    iface->scale = uvFontScale;
    iface->color = uvFontColor;
    iface->unk10 = func_FONT_0028C;
    iface->unk14 = func_FONT_00298;
    iface->width = uvFontWidth;
    iface->height = uvFontHeight;
    iface->printStr16 = uvFontPrintStr16;
    iface->printStr = uvFontPrintStr;
#line 171
    D_FONT_B01B5C = func_80003520('STRG');
#line 183
    D_FONT_B01B60 = func_80003520('GMGR');
    D_FONT_B01B64 = func_80003520('CBCK');
    D_FONT_B01B68 = func_80003520('STAT');
    D_FONT_B01B6C = func_80003520('SPRT');
    D_FONT_B01B64->add(D_FONT_B01B60->unk10(1), func_FONT_00840, 0, 0);
}

void func_FONT_00148(void) {
    D_FONT_B01B64->remove(D_FONT_B01B60->unk10(1), func_FONT_00840);
    func_80003760('STRG');
    func_80003760('GMGR');
    func_80003760('CBCK');
    func_80003760('STAT');
}

void uvFontSet(s32 fontId) {
    if ((D_FONT_D0006C = func_80001724('UVFT', fontId)) == NULL) {
        if ((D_FONT_D0006C = func_800019B8('UVFT', fontId)) == NULL) {
            return;
        }
    }
    D_FONT_D00064 = D_FONT_D0006C->bitmap->width;
}

void uvFontScale(f64 x, f64 y) {
    D_FONT_D0005C = x;
    D_FONT_D00060 = y;
}

void uvFontColor(u8 r, u8 g, u8 b, u8 a) {
    D_FONT_D00044 = r;
    D_FONT_D00048 = g;
    D_FONT_D0004C = b;
    D_FONT_D00050 = a;
}

s32 func_FONT_0028C(s16* str16) {
    return 0;
}

s32 func_FONT_00298(s16* str16) {
    return 0;
}

// returns scaled width of ASCII string for a given font
s32 uvFontStrWidth(ParsedUVFT* font, const char* str) {
    s32 len;
    char* ch;
    s32 width;
    s32 i;
    s32 j;

    len = D_FONT_B01B5C->strlen(str);

    width = 0;
    for (i = 0, j = 0; i < len; i++, j++) {
        if (str[j] == 0) {
            return width;
        }
        if (str[j] == '\n') {
            continue;
        }
        ch = D_FONT_B01B5C->strchr(font->str, str[j]);
        if (ch != 0) {
            width += font->bitmap[ch - font->str].width;
        } else {
            width += D_FONT_D00064;
        }
    }

    return width * D_FONT_D0005C;
}

// returns scaled width of ASCII string for the current font
s32 uvFontWidth(const char* str) {
    return uvFontStrWidth(D_FONT_D0006C, str);
}

// returns scaled height for the current font
s32 uvFontHeight(void) {
    return D_FONT_D0006C->bitmap[0].actualHeight * D_FONT_D00060;
}

s32 uvFontPrintStr16(s32 x, s32 y, s16* str16, s32 strLen, s32 end) {
    return 0;
}

// Pilotwings 64's uvFontPrintStr with Beetle's clamp and message-count guard. `dbg` is never
// assigned: the empty tests in the loop keep it, and the reference to D_FONT_B01B58 inside, as two
// live ranges through register colouring, where they take s7 and s6 ahead of the -2 constant and
// strLen; the optimiser then deletes the tests and the assembler the one dead entry load left, so
// s7 is saved and restored but never written and strLen is held in a2 across the strchr call,
// as in the ROM. dbg is declared before strLen so that only the two of them get frame words.
void uvFontPrintStr(s32 x, s32 y, char* str) {
    s32 dbg;
    s32 strLen;
    char* chrPos;
    s32 i;

    y += (s32)(D_FONT_D0006C->bitmap[0].actualHeight * D_FONT_D00060);
    y = D_FONT_B01B60->screenHeight() - y;
    D_FONT_B00320[D_FONT_D00068].x = x;
    D_FONT_B00320[D_FONT_D00068].y = y;
    D_FONT_B00320[D_FONT_D00068].r = D_FONT_D00044;
    D_FONT_B00320[D_FONT_D00068].g = D_FONT_D00048;
    D_FONT_B00320[D_FONT_D00068].b = D_FONT_D0004C;
    D_FONT_B00320[D_FONT_D00068].a = D_FONT_D00050;
    D_FONT_B00320[D_FONT_D00068].scaleX = D_FONT_D0005C;
    D_FONT_B00320[D_FONT_D00068].scaleY = D_FONT_D00060;
    strLen = D_FONT_B01B5C->strlen(str);
    if (strLen > FONT_MAX_MSG_LEN) {
        str[FONT_MAX_MSG_LEN - 1] = '\0';
        strLen = FONT_MAX_MSG_LEN;
    }
    if (strLen > 0) {
        i = 0;
        do {
            chrPos = D_FONT_B01B5C->strchr(D_FONT_D0006C->str, str[i]);
            if (chrPos != NULL) {
                D_FONT_B00320[D_FONT_D00068].str16[i] = chrPos - D_FONT_D0006C->str;
            } else {
                D_FONT_B00320[D_FONT_D00068].str16[i] = -2;
            }
            if (dbg) {
                if (D_FONT_B01B58) {
                }
            }
            i++;
        } while (i != strLen);
    }
    D_FONT_B00320[D_FONT_D00068].str16[strLen] = -1;
    D_FONT_B00320[D_FONT_D00068].font = D_FONT_D0006C;
    if (D_FONT_D00068 < FONT_MSG_COUNT - 1) {
        D_FONT_D00068++;
    }
}

s32 uvFontSpriteWidth(Sprite* sprite, s16* str16, ParsedUVFT* font) {
    s32 width;
    s32 i;
    Bitmap* bitmap;

    bitmap = sprite->bitmap;
    for (i = 0, width = 0; str16[i] != -1; i++) {
        if (i >= FONT_MAX_MSG_LEN) {
            break;
        }
        if ((str16[i] == -2) || (str16[i] == -3)) {
            bitmap[i] = font->bitmap[0];
            bitmap[i].buf = NULL;
            width += font->bitmap[0].width;
        } else {
            bitmap[i] = font->bitmap[str16[i]];
            width += font->bitmap[str16[i]].width;
        }
    }
    sprite->nbitmaps = i;
    return width;
}

// generate font dlist for one string of text
void uvFontMsgGenDlist(Gfx** gdl, FontMessage* msg) {
    Gfx* dlist;

    D_FONT_D00000.height = msg->font->bitmap[0].actualHeight;
    D_FONT_D00000.width = uvFontSpriteWidth(&D_FONT_D00000, msg->str16, msg->font);
    D_FONT_D00000.bmfmt = msg->font->bmfmt;
    D_FONT_D00000.bmsiz = msg->font->bmsiz;
    D_FONT_D00000.x = msg->x;
    D_FONT_D00000.y = msg->y;
    D_FONT_D00000.red = msg->r;
    D_FONT_D00000.green = msg->g;
    D_FONT_D00000.blue = msg->b;
    D_FONT_D00000.alpha = msg->a;
    D_FONT_D00000.scalex = msg->scaleX;
    D_FONT_D00000.scaley = msg->scaleY;
    D_FONT_D00000.rsp_dl = *gdl;
    D_FONT_D00000.rsp_dl_next = NULL;
    dlist = D_FONT_B01B6C->draw(&D_FONT_D00000);
    if (dlist != NULL) {
        *gdl = D_FONT_D00000.rsp_dl_next;
        (*gdl)--;
    }
}

void func_FONT_00840(s32 arg0) {
    static s32 D_FONT_D00070 = -1;

    if (++D_FONT_D00070 != 0) {
        D_FONT_D00070 = -1;
        D_FONT_B01B58 = 0;
    }
}

void uvFontGenDlist(void) {
    Gfx** gdl;
    s32 i;

    if (D_FONT_D00068 == 0) {
        return;
    }

    gdl = D_FONT_B01B60->getDlist();
    D_FONT_B01B6C->init(gdl);
    for (i = 0; i < D_FONT_D00068; i++) {
        uvFontMsgGenDlist(gdl, &D_FONT_B00320[i]);
    }
    D_FONT_B01B6C->finish(gdl);
    (*gdl)--;
    D_FONT_B01B58 += D_FONT_D00068;
    D_FONT_D00068 = 0;
    if (D_FONT_B01B68 != NULL) {
        D_FONT_B01B68->unk58();
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FontInterface*);
} D_FONT_D00074 = { 0x2C, 0, func_FONT_00000 };

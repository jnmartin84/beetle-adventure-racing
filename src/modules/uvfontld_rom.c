// uvfontld_rom.o: loader of the file table's 'UVFT' class (fonts). uvParseTopUVFT is Pilotwings 64's
// src/kernel/font.c function of the same name (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md)
// reading through the file table's block reader: the font being built is a file-scope pointer, the
// image count lives in the font, and the character string is cut at the bitmap count. The font
// state variables at the top of Pilotwings 64's font.c are still defined here, unused.
#include "common.h"
#include "kernel.h"

// Pilotwings 64 ParsedUVFT (Japanese size)
typedef struct {
    char* str;
    s32 imagCount;
    u8 bmfmt;
    u8 bmsiz;
    Bitmap* bitmap;
    void* imag[0x28];
} ParsedUVFT; // size = 0xB0

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVFT* (*load)(s32 romAddr);
    void (*release)(ParsedUVFT* font);
} FontLoaderInterface;

void func_UVFT_00048(void);
ParsedUVFT* uvParseTopUVFT(s32 romAddr);
void func_UVFT_00324(ParsedUVFT* font);

u8 sFontColorR = 0xFF;
u8 sFontColorG = 0xFF;
u8 sFontColorB = 0xFF;
u8 sFontColorA = 0xFF;
s32 D_UVFT_D00010 = 0; // Pilotwings 64 D_80248E74
s32 D_UVFT_D00014 = 0; // Pilotwings 64 D_80248E78
f32 sFontScaleX = 1.0f;
f32 sFontScaleY = 1.0f;
u32 sFontCurId = 0;
u32 sFontCurWidth = 8;
s32 sFontMsgCount = 0;

static ParsedUVFT* D_UVFT_D0002C = NULL; // font being loaded

void func_UVFT_00000(FontLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = uvParseTopUVFT;
    iface->unk00 = func_UVFT_00048;
    iface->release = func_UVFT_00324;
}

void func_UVFT_00048(void) {
}

ParsedUVFT* uvParseTopUVFT(s32 romAddr) {
    s32 idx;
    u32 nbytes;
    void* srcAddr;
    s32 i;
    u32 tag;
    s32 bitmCount;
    s32 frmt[2];

    D_UVFT_D0002C = (ParsedUVFT*)_uvMemAllocAlign8(sizeof(ParsedUVFT));
    D_UVFT_D0002C->imagCount = 0;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &nbytes, &srcAddr, 1)) != 0) {
        switch (tag) {
            case 'STRG':
                D_UVFT_D0002C->str = _uvMemAllocAlign8(nbytes + 1);
                _uvMediaCopy(D_UVFT_D0002C->str, srcAddr, nbytes);
                D_UVFT_D0002C->str[nbytes] = 0;
                _uvMemFree(srcAddr);
                break;
            case 'FRMT':
                _uvMediaCopy(frmt, srcAddr, nbytes);
                D_UVFT_D0002C->bmfmt = frmt[0];
                D_UVFT_D0002C->bmsiz = frmt[1];
                _uvMemFree(srcAddr);
                break;
            case 'BITM':
                bitmCount = nbytes / sizeof(Bitmap);
                D_UVFT_D0002C->bitmap = srcAddr;
                break;
            case 'IMAG':
                D_UVFT_D0002C->imag[D_UVFT_D0002C->imagCount] = _uvMemAlloc(nbytes, 8);
                _uvMediaCopy(D_UVFT_D0002C->imag[D_UVFT_D0002C->imagCount], srcAddr, nbytes);
                _uvMemFree(srcAddr);
                D_UVFT_D0002C->imagCount++;
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    D_UVFT_D0002C->str[bitmCount] = 0;
    // update indexes to pointers allocated above
    for (i = 0; i < bitmCount; i++) {
        D_UVFT_D0002C->bitmap[i].buf = D_UVFT_D0002C->imag[(u32)D_UVFT_D0002C->bitmap[i].buf];
    }
    return D_UVFT_D0002C;
}

void func_UVFT_00324(ParsedUVFT* font) {
    s32 i;
    ParsedUVFT* f = font;

    for (i = 0; i < f->imagCount; i++) {
        _uvMemFree(font->imag[i]);
    }
    _uvMemFree(font->str);
    _uvMemFree(font->bitmap);
    _uvMemFree(font);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FontLoaderInterface*);
} D_UVFT_D00030 = { 0xC, 0, func_UVFT_00000 };

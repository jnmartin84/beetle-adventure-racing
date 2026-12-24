// uvblit_rom.o: engine blit module (UVBT): loads a UVBT bitmap file and splits it into
// Bitmap tiles. _uvParseUVBT is Pilotwings 64's src/kernel/texture.c function of the same name
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md), with the texel height clamped to the
// image height.
#include "common.h"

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
} ParsedUVBT; // size = 0x18

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVBT* (*load)(s32);
    void (*release)(ParsedUVBT*);
} BlitInterface;

extern void func_800019A8(void* iface);
extern u32 func_80001CF4(s32 idx, u32* sizeOut, void** src, s32 arg3); // Pilotwings 64 uvFileReadBlock
extern void func_80001DDC(void* dst, u8** ptr, s32 size);                // Pilotwings 64 uvConsumeBytes
extern s32 func_800023E0(s32 addr);                                     // Pilotwings 64 uvFileReadHeader
extern void func_80002484(s32 idx);                                     // Pilotwings 64 uvFile_80223F30
extern void func_800026B0(void* vAddr, void* devAddr, u32 nbytes);      // Pilotwings 64 _uvMediaCopy
extern void* func_80002F6C(s32 size, s32 align);                        // Pilotwings 64 _uvMemAlloc
extern void func_800031A8(void* ptr);
extern void* _uvMemAllocAlign8(s32 size);

void func_UVBT_00048(void);
ParsedUVBT* uvParseTopUVBT(s32 arg0);
ParsedUVBT* _uvParseUVBT(u8* src);
void func_UVBT_006B8(ParsedUVBT* uvbt);

void func_UVBT_00000(BlitInterface* iface) {
    func_800019A8(iface);
    iface->load = uvParseTopUVBT;
    iface->unk00 = func_UVBT_00048;
    iface->release = func_UVBT_006B8;
}

void func_UVBT_00048(void) {
}

// Beetle's version frees the block copy it asked the file reader for
ParsedUVBT* uvParseTopUVBT(s32 arg0) {
    s32 idx;
    u32 tag;
    u32 sp3C;
    void* src;
    void* buf;
    ParsedUVBT* ret;

    idx = func_800023E0(arg0);
    while ((tag = func_80001CF4(idx, &sp3C, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvParseUVBT(buf);
                func_800031A8(buf);
                break;
            default:
                break;
        }
    }
    func_80002484(idx);
    return ret;
}

ParsedUVBT* _uvParseUVBT(u8* src) {
    u8* var_a1;
    u16 sp9A;
    u16 sp98;
    u16 sp96;
    u16 sp94;
    u16 sp92;
    u16 sp90;
    u16 sp8E;
    s8 remainder2;
    s8 remainder1;
    s32 j;
    u64 sp80;
    s32 i;
    ParsedUVBT* ret;
    s32 sp74;
    s32 sp70;
    Bitmap* temp_v0_3;
    u32 temp;

    remainder2 = 0;
    remainder1 = 0;

    func_800026B0(&sp80, src, 4);
    sp80 >>= 32;
    sp9A = (sp80 & 0xFFFF0000) >> 16;
    sp98 = sp80;
    src += 4;

    func_800026B0(&sp80, src, 4);
    sp80 >>= 32;
    sp96 = (sp80 & 0xFFFF0000) >> 16;
    sp94 = sp80;
    src += 4;

    func_800026B0(&sp80, src, 4);
    sp80 >>= 32;
    sp92 = (sp80 & 0xFFFF0000) >> 16;
    sp90 = sp80;
    src += 4;

    func_800026B0(&sp80, src, 4);
    sp80 >>= 32;
    temp = (sp80 & 0xFFFF0000) >> 16;
    src += 2;
    // the repeated masks are Pilotwings 64's spelling; they shift IDO's temporary registers into
    // the ROM's order (MEASURED: one mask leaves 154 differing instructions)
    sp8E = temp & 0xFFFF & 0xFFFF & 0xFFFF;
    if (sp92 < sp8E) {
        sp8E = sp92;
    }

    ret = (ParsedUVBT*)_uvMemAllocAlign8(sizeof(ParsedUVBT));
    ret->bmfmt = sp9A;
    ret->bitdepth = sp98;
    ret->width = sp96;
    ret->height = sp92;
    ret->unkA = sp90;
    ret->texelHeight = sp8E;

    // the buffer size reuses temp (u32): a separate variable moves the spill slots by one word
    temp = (sp94 * sp92 * sp98) / 8;
    ret->buf = (void*)func_80002F6C(temp, 8);
    func_80001DDC(ret->buf, &src, temp);

    sp74 = sp96 / sp90;
    sp70 = sp92 / sp8E;
    if (sp96 % sp90) {
        sp74++;
        remainder1 = 1;
    }
    if (sp92 % sp8E) {
        sp70++;
        remainder2 = 1;
    }
    ret->nbitmaps = sp74 * sp70;
    ret->bitmap = (Bitmap*)_uvMemAllocAlign8(ret->nbitmaps * sizeof(Bitmap));

    var_a1 = ret->buf;
    for (i = 0; i < sp70; i++) {
        for (j = 0; j < sp74; j++) {
            temp_v0_3 = &ret->bitmap[j + i * sp74];
            temp = i + 1;
            if (remainder2 && sp70 == temp) {
                temp_v0_3->actualHeight = sp92 % sp8E;
            } else {
                temp_v0_3->actualHeight = sp8E;
            }
            temp = j + 1;
            if (remainder1 && sp74 == temp) {
                temp_v0_3->width = sp96 - (sp90 * (sp74 - 1));
            } else {
                temp_v0_3->width = sp90;
            }
            // fake, should chain assign
            temp_v0_3->LUToffset = 0;
            temp_v0_3->t = temp_v0_3->LUToffset;
            temp_v0_3->s = temp_v0_3->LUToffset;
            temp_v0_3->width_img = sp90;
            temp_v0_3->buf = var_a1;
            var_a1 += (temp_v0_3->actualHeight * sp90 * sp98) / 8;
        }
    }
    return ret;
}

void func_UVBT_006B8(ParsedUVBT* uvbt) {
    func_800031A8(uvbt->buf);
    func_800031A8(uvbt->bitmap);
    func_800031A8(uvbt);
}

// module descriptor: 8 bytes; IDO pads .data to 16 (MEASURED on uvled_rom.o, whose descriptor
// ends the section at 0x4B0)
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(BlitInterface*);
} D_UVBT_D00000 = { 0xC, 0, func_UVBT_00000 };

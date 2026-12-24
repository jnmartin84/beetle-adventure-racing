// uvtexturexref_rom.o: loader of the file table's 'UVTP' class (texture cross-reference table:
// texture index indices[i] is replaced by texture values[i]). _uvParseUVTP is Pilotwings 64's
// src/kernel/texture.c function of the same name (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) with 8-byte aligned allocations.
#include "common.h"
#include "kernel.h"

// interface table the loader allocates in front of this module (COMM header size 8)
typedef struct {
    void (*unk00)(void);
    uvFtPalette* (*load)(s32 romAddr);
} TexXrefLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVTP_0003C(void);
uvFtPalette* uvParseTopUVTP(s32 romAddr);
uvFtPalette* _uvParseUVTP(u8* src);

void func_UVTP_00000(TexXrefLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_UVTP_0003C;
    iface->load = uvParseTopUVTP;
}

void func_UVTP_0003C(void) {
}

uvFtPalette* uvParseTopUVTP(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    uvFtPalette* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFileReadBlock(idx, &size, &src)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = _uvMemAllocAlign8(size);
                _uvMediaCopy(buf, src, size);
                ret = _uvParseUVTP(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

uvFtPalette* _uvParseUVTP(u8* src) {
    uvFtPalette* temp_s2;
    u16 i;
    u16 count;

    uvFtReadValue(&count, &src, sizeof(count));
    temp_s2 = (uvFtPalette*)_uvMemAllocAlign8(sizeof(uvFtPalette));
    temp_s2->indices = (u16*)_uvMemAllocAlign8(count * 2);
    temp_s2->values = (u16*)_uvMemAllocAlign8(count * 2);

    for (i = 0; i < count; i++) {
        uvFtReadValue(&temp_s2->indices[i], &src, sizeof(temp_s2->indices[i]));
        uvFtReadValue(&temp_s2->values[i], &src, sizeof(temp_s2->values[i]));
    }
    temp_s2->count = count;
    return temp_s2;
}

// module descriptor: interface size 8, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TexXrefLoaderInterface*);
} D_UVTP_D00000 = { 0x8, 0, func_UVTP_00000 };

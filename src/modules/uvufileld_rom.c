// uvufileld_rom.o: loader of the file table's 'UVRW' class (raw user files). func_UVRW_00060 is
// Pilotwings 64's uvUserFileRead (src/kernel/user_file.c, Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) driven by a mode flag instead of a request argument: the file's COMM chunk
// is copied to a new allocation, or its ROM address is returned as it is.
#include "common.h"
#include "kernel.h"

// interface table the loader allocates in front of this module (COMM header size 0x10)
typedef struct {
    void (*unk00)(void);
    void* (*load)(void* romAddr);
    void (*release)(void* data);
    void (*setRomOffsetMode)(s32 on);
} UfileLoaderInterface;

void func_UVRW_00058(void);
void* func_UVRW_00060(void* src);
void func_UVRW_0010C(void* data);
void func_UVRW_0012C(s32 on);

static s32 D_UVRW_B00000; // nonzero: load returns the ROM address of the COMM chunk

void func_UVRW_00000(UfileLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVRW_00060;
    iface->unk00 = func_UVRW_00058;
    iface->release = func_UVRW_0010C;
    iface->setRomOffsetMode = func_UVRW_0012C;
    D_UVRW_B00000 = 0;
}

void func_UVRW_00058(void) {
}

void* func_UVRW_00060(void* src) {
    void* ret;
    s32 idx;
    u32 len;

    idx = uvFileReadHeader((s32)src);
    len = uvFileGetCurLength(idx);
    if (uvFileGetCurTag(idx) == 'UVRW') {
        uvFile_80224170(idx, &len, &src, 'COMM', 0);
    }
    if (D_UVRW_B00000 == 0) {
        ret = _uvMemAlloc(len, 8);
        _uvMediaCopy(ret, src, len);
    } else {
        ret = src;
    }
    uvFile_80223F30(idx);
    return ret;
}

void func_UVRW_0010C(void* data) {
    _uvMemFree(data);
}

void func_UVRW_0012C(s32 on) {
    D_UVRW_B00000 = on;
}

// module descriptor: interface size 0x10, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(UfileLoaderInterface*);
} D_UVRW_D00000 = { 0x10, 0, func_UVRW_00000 };

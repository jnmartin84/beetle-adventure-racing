// uvdsetld_rom.o: loader of the file table's 'UVDS' class (data sets). A data set's COMM chunk is a
// list of groups {four-character class tag, u16 count, count u16 entry indices}, ended by a zero
// tag. Loading a data set acquires every listed file-table entry and releasing it releases them;
// the loaded data is the data set's own ROM address.
#include "common.h"
#include "kernel.h"

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    s32 (*load)(s32 romAddr);
    void (*release)(s32 romAddr);
} DataSetLoaderInterface;

typedef void (*DataSetEntryFunc)(u32 tag, s32 idx);

void func_UVDS_00048(void);
s32 func_UVDS_00204(s32 romAddr);
void func_UVDS_00230(s32 romAddr);

void func_UVDS_00000(DataSetLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVDS_00204;
    iface->unk00 = func_UVDS_00048;
    iface->release = func_UVDS_00230;
}

void func_UVDS_00048(void) {
}

void func_UVDS_00050(u8* src, DataSetEntryFunc fn) {
    u32 tag;
    s32 i;
    s32 count;
    s32 idx;

    tag = (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3];
    src += 4;
    while (tag != 0) {
        if (tag != 'UVMO') {
            uvModuleGet(tag);
        }
        count = *(u16*)src;
        src += 2;
        for (i = 0; i < count; i++) {
            idx = *(u16*)src;
            src += 2;
            fn(tag, idx);
        }
        if (tag != 'UVMO') {
            uvModuleRelease(tag);
        }
        tag = (src[0] << 24) | (src[1] << 16) | (src[2] << 8) | src[3];
        src += 4;
    }
}

void func_UVDS_0014C(s32 romAddr, DataSetEntryFunc fn) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;

    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                func_UVDS_00050(buf, fn);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
}

s32 func_UVDS_00204(s32 romAddr) {
    func_UVDS_0014C(romAddr, (DataSetEntryFunc)uvFtAcquire);
    return romAddr;
}

void func_UVDS_00230(s32 romAddr) {
    func_UVDS_0014C(romAddr, (DataSetEntryFunc)uvFtRelease);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(DataSetLoaderInterface*);
} D_UVDS_D00000 = { 0xC, 0, func_UVDS_00000 };

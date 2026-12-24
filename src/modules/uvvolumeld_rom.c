// uvvolumeld_rom.o: loader of the file table's 'UVVL' class (volumes). The VOBJ chunk holds a
// count of 0x18-byte volumes, each a count of 0x1C-byte points followed by 0x10 bytes of fields.
#include "common.h"
#include "kernel.h"

typedef struct {
    u8 unk0[0x1C];
} VolumePoint; // size = 0x1C

typedef struct {
    s32 pointCount;
    VolumePoint* points;
    u8 unk8[0xC];
    s32 unk14;
} Volume; // size = 0x18

typedef struct {
    s32 count;
    Volume* volumes;
} ParsedUVVL; // size = 0x8

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVVL* (*load)(s32 romAddr);
    void (*release)(ParsedUVVL* vl);
} VolumeLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVVL_00048(void);
ParsedUVVL* func_UVVL_00050(s32 romAddr);
void func_UVVL_001F8(ParsedUVVL* vl);

void func_UVVL_00000(VolumeLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVVL_00050;
    iface->unk00 = func_UVVL_00048;
    iface->release = func_UVVL_001F8;
}

void func_UVVL_00048(void) {
}

ParsedUVVL* func_UVVL_00050(s32 romAddr) {
    s32 idx;
    u32 size;
    void* src;
    u32 tag;
    void* buf;
    s32 i;
    u8* ptr;
    Volume* vol;
    ParsedUVVL* ret;

    ret = (ParsedUVVL*)_uvMemAllocAlign8(sizeof(ParsedUVVL));
    ret->count = 0;
    ret->volumes = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'VOBJ':
                buf = src;
                ptr = buf;
                uvFtReadValue(&ret->count, &ptr, sizeof(ret->count));
                ret->volumes = (Volume*)_uvMemAllocAlign8(ret->count * sizeof(Volume));
                for (i = 0; i < ret->count; i++) {
                    vol = &ret->volumes[i];
                    uvFtReadValue(&vol->pointCount, &ptr, sizeof(vol->pointCount));
                    vol->points = (VolumePoint*)_uvMemAllocAlign8(vol->pointCount * sizeof(VolumePoint));
                    uvFtReadValue(vol->points, &ptr, vol->pointCount * sizeof(VolumePoint));
                    uvFtReadValue(vol->unk8, &ptr, sizeof(vol->unk8));
                    uvFtReadValue(&vol->unk14, &ptr, sizeof(vol->unk14));
                }
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

void func_UVVL_001F8(ParsedUVVL* vl) {
    s32 i;

    for (i = 0; i < vl->count; i++) {
        _uvMemFree(vl->volumes[i].points);
    }
    _uvMemFree(vl->volumes);
    _uvMemFree(vl);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(VolumeLoaderInterface*);
} D_UVVL_D00000 = { 0xC, 0, func_UVVL_00000 };

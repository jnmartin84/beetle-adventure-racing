// uvtrackld_rom.o: loader of the file table's 'UVTT' class (track files): a PNTS chunk of 0x38-byte
// points and a LNKS chunk of 8-byte links, each preceded by its count.
#include "common.h"
#include "kernel.h"

typedef struct {
    u8 unk0[0x38];
} TrackPoint; // size = 0x38

typedef struct {
    u8 unk0[0x8];
} TrackLink; // size = 0x8

typedef struct {
    u32 pointCount;
    u32 linkCount;
    TrackPoint* points;
    TrackLink* links;
} ParsedUVTT; // size = 0x10

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVTT* (*load)(s32 romAddr);
    void (*release)(ParsedUVTT* track);
} TrackLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVTT_00048(void);
ParsedUVTT* func_UVTT_00050(s32 romAddr);
void func_UVTT_001E0(ParsedUVTT* track);

void func_UVTT_00000(TrackLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVTT_00050;
    iface->unk00 = func_UVTT_00048;
    iface->release = func_UVTT_001E0;
}

void func_UVTT_00048(void) {
}

ParsedUVTT* func_UVTT_00050(s32 romAddr) {
    s32 idx;
    u32 size;
    void* src;
    u32 tag;
    void* buf;
    u8* ptr;
    ParsedUVTT* ret;

    ret = (ParsedUVTT*)_uvMemAllocAlign8(sizeof(ParsedUVTT));
    ret->pointCount = 0;
    ret->linkCount = 0;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'PNTS':
                buf = src;
                ptr = buf;
                uvFtReadValue(&ret->pointCount, &ptr, sizeof(ret->pointCount));
                ret->points = (TrackPoint*)_uvMemAllocAlign8(ret->pointCount * sizeof(TrackPoint));
                uvFtReadValue(ret->points, &ptr, ret->pointCount * sizeof(TrackPoint));
                _uvMemFree(buf);
                break;
            case 'LNKS':
                buf = src;
                ptr = buf;
                uvFtReadValue(&ret->linkCount, &ptr, sizeof(ret->linkCount));
                ret->links = (TrackLink*)_uvMemAllocAlign8(ret->linkCount * sizeof(TrackLink));
                uvFtReadValue(ret->links, &ptr, ret->linkCount * sizeof(TrackLink));
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

void func_UVTT_001E0(ParsedUVTT* track) {
    _uvMemFree(track->links);
    _uvMemFree(track->points);
    _uvMemFree(track);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TrackLoaderInterface*);
} D_UVTT_D00000 = { 0xC, 0, func_UVTT_00000 };

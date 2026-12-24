// uvtseqld_rom.o: loader of the file table's 'UVTS' class (texture sequences). _uvParseUVSQ is
// Pilotwings 64's function of the same name (src/kernel/texture.c, Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) with a leading flag byte: when it is set, every frame's texture is acquired
// from the file table.
#include "common.h"
#include "kernel.h"

// Pilotwings 64 uvSeqFrame
typedef struct {
    u16 textureId;
    u8 unused;
    f32 frameTime;
} uvSeqFrame; // size = 0x8

// Pilotwings 64 ParsedUVSQ
typedef struct {
    u8 frameCount;
    uvSeqFrame* frameTable;
    u8 mode;
    u8 reverse;
    f32 framerate;
} ParsedUVSQ; // size = 0x10

// interface table the loader allocates in front of this module (COMM header size 0x10)
typedef struct {
    void (*unk00)(void);
    ParsedUVSQ* (*load)(s32 romAddr);
    void (*release)(ParsedUVSQ* seq);
    s32 (*getFirstTexture)(s32 idx);
} TexSeqLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVTS_00054(void);
ParsedUVSQ* func_UVTS_0005C(s32 romAddr);
ParsedUVSQ* _uvParseUVSQ(u8* src);
void func_UVTS_0027C(ParsedUVSQ* seq);
s32 func_UVTS_0029C(s32 idx);

static s32 D_UVTS_B00000; // nonzero: do not acquire the frames' textures

void func_UVTS_00000(TexSeqLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVTS_0005C;
    iface->unk00 = func_UVTS_00054;
    iface->release = func_UVTS_0027C;
    iface->getFirstTexture = func_UVTS_0029C;
}

void func_UVTS_00054(void) {
}

ParsedUVSQ* func_UVTS_0005C(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    ParsedUVSQ* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvParseUVSQ(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

ParsedUVSQ* _uvParseUVSQ(u8* src) {
    u16 i;
    u8 frameCount;
    u8 acquire;
    uvSeqFrame* frameTable;
    ParsedUVSQ* uvsq;

    uvFtReadValue(&acquire, &src, 1);
    uvFtReadValue(&frameCount, &src, 1);
    frameTable = (uvSeqFrame*)_uvMemAllocAlign8(frameCount * sizeof(uvSeqFrame));

    for (i = 0; i < (s32)frameCount; i++) {
        uvFtReadValue(&frameTable[i].textureId, &src, sizeof(frameTable[i].textureId));
        uvFtReadValue(&frameTable[i].frameTime, &src, sizeof(frameTable[i].frameTime));
        frameTable[i].unused = 0xFF;
        if (acquire && D_UVTS_B00000 == 0) {
            uvFtAcquire('UVTX', frameTable[i].textureId);
        }
    }

    uvsq = (ParsedUVSQ*)_uvMemAllocAlign8(sizeof(ParsedUVSQ));
    uvFtReadValue(&uvsq->mode, &src, sizeof(uvsq->mode));
    uvFtReadValue(&uvsq->reverse, &src, sizeof(uvsq->reverse));
    uvFtReadValue(&uvsq->framerate, &src, sizeof(uvsq->framerate));
    uvsq->frameTable = frameTable;
    uvsq->frameCount = frameCount;
    return uvsq;
}

void func_UVTS_0027C(ParsedUVSQ* seq) {
    _uvMemFree(seq);
}

s32 func_UVTS_0029C(s32 idx) {
    u32 romAddr;
    ParsedUVSQ* seq;
    s32 ret;

    romAddr = uvFtGetRomAddr('UVTS', idx);
    if (romAddr == 0) {
        return 0xFFF;
    }
    D_UVTS_B00000 = 1;
    seq = func_UVTS_0005C(romAddr);
    D_UVTS_B00000 = 0;
    ret = seq->frameTable[0].textureId;
    func_UVTS_0027C(seq);
    return ret;
}

// module descriptor: interface size 0x10, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TexSeqLoaderInterface*);
} D_UVTS_D00000 = { 0x10, 0, func_UVTS_00000 };

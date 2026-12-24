// uvtextureld_rom.o: loader of the file table's 'UVTX' class (textures). _uvExpandTextureImg and the
// parser are descendants of Pilotwings 64's src/kernel/texture.c functions of the same names
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md): the texture image is allocated from a counted
// pool, or taken from the texture module when the pool is exhausted, and textures animated by a
// texture sequence (UVTS) are registered with the sequence module.
#include "common.h"
#include "kernel.h"

// texture coordinate animation (Pilotwings 64 UnkUVTX_1C)
typedef struct {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    f32 unk14;
    u8 unk18;
    u8 unk19;
    u8 unk1A;
} UnkUVTX_1C; // size = 0x1C

typedef struct {
    Gfx* dlist;
    UnkUVTX_1C* scroll0;
    UnkUVTX_1C* scroll1;
    void* img;
    void* unk10;
    u32 flags; // texture index in bits 0-11, sequenced when bit 19 is set
    u16 texId2;
    u16 size;
    u16 width;
    u16 height;
    u8 seqId;
    u8 unk21;
    u8 unk22;
    u8 unk23;
    u8 unk24;
    u8 unk25;
    u8 unk26;
    u8 unk27;
} ParsedUVTX; // size = 0x28

// interface table of the texture module (tag TEXT)
typedef struct {
    u8 pad0[0x20];
    void* (*allocImage)(void);
    void* (*getSharedImage)(void);
} TextInterface;

// interface table of the texture sequence module (tag TSEQ)
typedef struct {
    u8 pad0[0x4];
    void (*setSequence)(s32 id, s32 seq);
    u8 pad8[0xC - 0x8];
    s32 (*create)(void);
    void (*release)(s32 id);
    u8 pad14[0x18 - 0x14];
    s32 (*getFrameCount)(s32 id);
    s32 (*getFrame)(s32 id, s32 frame);
} TseqInterface;

// interface table of the texture sequence loader (tag UVTS, uvtseqld_rom.c)
typedef struct {
    u8 pad0[0xC];
    s32 (*getFirstTexture)(s32 idx);
} TexSeqLoaderInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    void* (*load)(s32 romAddr);
    void (*release)(ParsedUVTX* tex);
} TexLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVTX_000C4(void);
void* func_UVTX_0010C(s32 romAddr);
void* _uvExpandTextureImg(u8* src);
ParsedUVTX* _uvExpandTexture(u8* src);
void func_UVTX_00A40(ParsedUVTX* tex);

static void* D_UVTX_B00000;         // graphics manager (tag GMGR)
static TextInterface* D_UVTX_B00004; // texture module (tag TEXT)
static TseqInterface* D_UVTX_B00008; // texture sequence module (tag TSEQ)
static TexSeqLoaderInterface* D_UVTX_B0000C;
static u16 D_UVTX_B00010;            // images allocated from the heap
static u16 D_UVTX_B00012;            // heap image limit (parameter 18, default 10000)

void func_UVTX_00000(TexLoaderInterface* iface) {
    u16* limit;

    uvFtSetCurrent(iface);
    iface->load = func_UVTX_0010C;
    iface->unk00 = func_UVTX_000C4;
    iface->release = func_UVTX_00A40;
    limit = (u16*)uvParamGet(18);
    if (limit == NULL) {
        D_UVTX_B00012 = 10000;
    } else {
        D_UVTX_B00012 = *limit;
    }
    D_UVTX_B00000 = uvModuleGet('GMGR');
    D_UVTX_B00004 = uvModuleGet('TEXT');
    D_UVTX_B00008 = uvModuleGet('TSEQ');
    D_UVTX_B0000C = uvModuleGet('UVTS');
    D_UVTX_B00010 = 0;
}

void func_UVTX_000C4(void) {
    uvModuleRelease('GMGR');
    uvModuleRelease('TEXT');
    uvModuleRelease('TSEQ');
    uvModuleRelease('UVTS');
}

void* func_UVTX_0010C(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    void* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvExpandTexture(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

void* _uvExpandTextureImg(u8* src) {
    void* retBuf;
    u16 sp3A;
    u16 size;
    u32 sp34;
    u32 sp30;
    u32 sp2C;
    u32 sp28;

    uvFtReadValue(&size, &src, sizeof(size));
    if (size > 0x1000) {
        size = 0x1000;
    }
    uvFtReadValue(&sp3A, &src, sizeof(sp3A));
    uvFtReadValue(&sp34, &src, sizeof(sp34));
    uvFtReadValue(&sp30, &src, sizeof(sp30));
    uvFtReadValue(&sp34, &src, sizeof(sp34));
    uvFtReadValue(&sp30, &src, sizeof(sp30));
    uvFtReadValue(&sp2C, &src, sizeof(sp2C));
    uvFtReadValue(&sp28, &src, sizeof(sp28));
    if (D_UVTX_B00010 < D_UVTX_B00012) {
        D_UVTX_B00010++;
        retBuf = _uvMemAlloc(size, 8);
        _uvMediaCopy(retBuf, src, size);
    } else {
        retBuf = D_UVTX_B00004->allocImage();
    }
    return retBuf;
}

// The image address is held as a u32 so both K0 conversions below add the same unsigned constant,
// which the optimiser then keeps in a register for the whole patch loop as the ROM does.
ParsedUVTX* _uvExpandTexture(u8* src) {
    u32 img;
    Gfx* dlist;
    ParsedUVTX* tex;
    s32 i;
    s32 j;
    s32 n;
    s32 count;
    u8 cmd;
    u16 gfxCount;
    u16 size;
    UnkUVTX_1C* scroll0;
    UnkUVTX_1C* scroll1;
    f32 x0;
    f32 y0;
    Gfx* gfxCmd;
    u8* start;
    f32 x1;
    f32 y1;
    u32 unused138;
    u16 unused136;
    u8 unused135;
    u16 tiles[7][16];
    s32 found;
    ParsedUVTX* other;
    s32 frames;
    u32* dram;

    start = src;
    uvFtReadValue(&size, &src, sizeof(size));
    if (size > 0x1000) {
        size = 0x1000;
    }
    uvFtReadValue(&gfxCount, &src, sizeof(gfxCount));
    uvFtReadValue(&x0, &src, sizeof(x0));
    uvFtReadValue(&y0, &src, sizeof(y0));
    if (x0 != 0.0f || y0 != 0.0f) {
        scroll0 = (UnkUVTX_1C*)_uvMemAllocAlign8(sizeof(UnkUVTX_1C));
        scroll0->unk0 = 1.0f;
        scroll0->unk4 = 1.0f;
        scroll0->unk8 = x0;
        scroll0->unkC = y0;
        scroll0->unk10 = 0.0f;
        scroll0->unk14 = 0.0f;
        scroll0->unk18 = 0;
        scroll0->unk19 = 0;
        scroll0->unk1A = 1;
    } else {
        scroll0 = NULL;
    }
    uvFtReadValue(&x0, &src, sizeof(x0));
    uvFtReadValue(&y0, &src, sizeof(y0));
    uvFtReadValue(&x1, &src, sizeof(x1));
    uvFtReadValue(&y1, &src, sizeof(y1));
    if (x0 != 0.0f || y0 != 0.0f || x1 != 0.0f || y1 != 0.0f) {
        scroll1 = (UnkUVTX_1C*)_uvMemAllocAlign8(sizeof(UnkUVTX_1C));
        scroll1->unk0 = 1.0f;
        scroll1->unk4 = 1.0f;
        scroll1->unk8 = x0;
        scroll1->unkC = y0;
        scroll1->unk10 = x1;
        scroll1->unk14 = y1;
        scroll1->unk18 = 0;
        scroll1->unk19 = 0;
        scroll1->unk1A = 1;
    } else {
        scroll1 = NULL;
    }
    src += size;
    dlist = (Gfx*)_uvMemAlloc(gfxCount * sizeof(Gfx), 8);
    uvFtReadValue(dlist, &src, gfxCount * sizeof(Gfx));

    tex = (ParsedUVTX*)_uvMemAllocAlign8(sizeof(ParsedUVTX));
    uvFtReadValue(&tex->width, &src, sizeof(tex->width));
    uvFtReadValue(&tex->height, &src, sizeof(tex->height));
    uvFtReadValue(&tex->unk24, &src, sizeof(tex->unk24));
    uvFtReadValue(&tex->unk25, &src, sizeof(tex->unk25));
    uvFtReadValue(&tex->unk26, &src, sizeof(tex->unk26));
    uvFtReadValue(&tex->flags, &src, sizeof(tex->flags));
    uvFtReadValue(&tex->texId2, &src, sizeof(tex->texId2));
    uvFtReadValue(&unused136, &src, sizeof(unused136));
    tex->unk27 = unused136;
    uvFtReadValue(&tex->unk21, &src, sizeof(tex->unk21));
    uvFtReadValue(&unused135, &src, sizeof(unused135));
    uvFtReadValue(&unused135, &src, sizeof(unused135));
    uvFtReadValue(&unused135, &src, sizeof(unused135));
    uvFtReadValue(&unused135, &src, sizeof(unused135));
    uvFtReadValue(&unused138, &src, sizeof(unused138));
    uvFtReadValue(&tex->unk23, &src, sizeof(tex->unk23));
    uvFtReadValue(&tex->unk22, &src, sizeof(tex->unk22));
    tex->seqId = 0xFF;
    if (tex->flags & 0x80000) {
        found = 0;
        tex->seqId = D_UVTX_B00008->create();
        if (tex->seqId != 0xFF) {
            n = uvFtGetCount('UVTS');
            for (i = 0; i < n; i++) {
                if (D_UVTX_B0000C->getFirstTexture(i) == (tex->flags & 0xFFF)) {
                    found = 1;
                    uvFtAcquire('UVTS', i);
                    D_UVTX_B00008->setSequence(tex->seqId, i);
                    frames = D_UVTX_B00008->getFrameCount(tex->seqId);
                    for (j = 1; j < frames; j++) {
                        uvFtAcquire('UVTX', D_UVTX_B00008->getFrame(tex->seqId, j));
                    }
                    break;
                }
            }
        }
        if (found == 0) {
            tex->flags &= ~0x80000;
            if (tex->seqId != 0xFF) {
                D_UVTX_B00008->release(tex->seqId);
            }
            tex->seqId = 0xFF;
        }
    }
    if (tex->unk21 == 0) {
        for (i = 0; i < tex->unk22; i++) {
            uvFtReadValue(tiles[i], &src, sizeof(tiles[i]));
        }
    }
    tex->size = size;
    img = (u32)_uvExpandTextureImg(start);
    tex->dlist = dlist;
    tex->img = (void*)img;
    tex->scroll0 = scroll0;
    tex->scroll1 = scroll1;
    count = 0;
    for (i = 0; i < gfxCount; i++) {
        gfxCmd = &dlist[i];
        cmd = gfxCmd->setimg.cmd;
        if (cmd == G_SETTIMG) {
            if (count == 0) {
                gfxCmd->setimg.dram |= (u32)OS_PHYSICAL_TO_K0(img);
            } else {
                if (tex->texId2 == (tex->flags & 0xFFF)) {
                    other = tex;
                } else {
                    other = uvFtAcquire('UVTX', tex->texId2);
                }
                dram = &gfxCmd->setimg.dram;
                // the empty first arm is the ROM's: `if (other != NULL)` gives a shorter loop
                if (other == NULL) {
                } else {
                    *dram |= (u32)OS_PHYSICAL_TO_K0(other->img);
                }
            }
            count++;
        }
    }
    if (tex->unk21 == 0) {
        tex->unk10 = _uvMemAlloc(tex->unk22 << 7, 16);
        for (j = 0; j < tex->unk22; j++) {
            for (i = 0; i < 16; i++) {
                ((u16*)tex->unk10)[j * 64 + i] = ((u16*)tex->unk10)[j * 64 + i + 16] =
                    ((u16*)tex->unk10)[j * 64 + i + 32] = ((u16*)tex->unk10)[j * 64 + i + 48] = tiles[j][i];
            }
        }
    } else {
        tex->unk10 = NULL;
    }
    return tex;
}

void func_UVTX_00A40(ParsedUVTX* tex) {
    u16 unused; // takes the frame slot above img (MEASURED: without it img moves to 0x24)
    void* img;

    img = tex->img;
    if (tex->texId2 != 0xFFF && tex->texId2 != (tex->flags & 0xFFF)) {
        uvFtRelease('UVTX', tex->texId2);
    }
    if (tex->seqId != 0xFF) {
        D_UVTX_B00008->release(tex->seqId);
    }
    if (tex->scroll0 != NULL) {
        _uvMemFree(tex->scroll0);
    }
    if (tex->scroll1 != NULL) {
        _uvMemFree(tex->scroll1);
    }
    if (tex->dlist != NULL) {
        _uvMemFree(tex->dlist);
    }
    if (img != NULL && D_UVTX_B00004->getSharedImage() != img) {
        _uvMemFree(img);
        D_UVTX_B00010--;
    }
    _uvMemFree(tex);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TexLoaderInterface*);
} D_UVTX_D00000 = { 0xC, 0, func_UVTX_00000 };

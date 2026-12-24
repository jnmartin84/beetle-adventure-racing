// uvpfxld_rom.o: loader of the file table's 'UVPX' class (particle effects). A file holds a COMM
// chunk (the effect), a PHDR chunk (particle header), a PDAT chunk (particle data), a TEXT chunk
// (texture) and a PIID chunk. Every instance of the effect takes a slot in the particle module's
// (UPFX) effect table, and its properties are set through the particle module.
#include "common.h"
#include "kernel.h"

typedef f32 Mtx4F[4][4];

typedef struct {
    s16 count;
    f32* values;
    s16 unk8;
    u8 unkA[0x18 - 0xA];
    f32 unk18;
} PfxAnim; // size = 0x1C

typedef struct {
    s16 unk0;
    f32 unk4;
    s16 unk8;
    f32 unkC;
} PfxHeader; // size = 0x10

typedef struct {
    s16 count; // instances
    s16 id;
    s16 type;
    s16 unk6;
    s32 unk8;
    s32 unkC;
    s16 unk10;
    u8 unk12[0x1E - 0x12];
    s16 unk1E;
    u8 unk20[0x24 - 0x20];
    s16 unk24;
    PfxAnim* anim;
    PfxHeader* header;
    s16* data;
    f32 unk34;
    u8 unk38[0x3C - 0x38];
} Pfx; // size = 0x3C

typedef struct {
    u8 unk0[0x4];
    f32 unk4;
    u8 unk8[0xC - 0x8];
    f32 unkC;
    f32 unk10;
    f32 unk14;
    f32 unk18;
    u8 unk1C[0x22 - 0x1C];
    s16 unk22;
    s16 unk24;
    u8 unk26[0x28 - 0x26];
    s16 unk28;
    s16 unk2A;
    s16 unk2C;
    u8 unk2E[0x6E - 0x2E];
    s16 unk6E;
    u8 unk70[0x80 - 0x70];
    Mtx4F unk80;
    f32 unkC0[3];
    f32 unkCC[3];
    u8 unkD8[0xE4 - 0xD8];
    s32 unkE4;
    u8 unkE8[0xEC - 0xE8];
} PfxInst; // size = 0xEC

// an entry of the particle module's effect table
typedef struct {
    Pfx* pfx;
    PfxInst* inst;
    void* unk8;
} PfxSlot; // size = 0xC

// interface table of the particle module (tag UPFX)
typedef struct {
    u8 pad0[0x14];
    void (*setProps)(s32 slot, ...);
    u8 pad18[0x40 - 0x18];
    PfxSlot** slots;
    s32* slotMax;
    s32* slotCount;
} UpfxInterface;

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x1C];
    void (*setIdentity)(Mtx4F m);
} FmtxInterface;

// interface table of the float vector module (tag FVEC)
typedef struct {
    u8 pad0[0x4];
    void (*set)(f32* v, f32 x, f32 y, f32 z);
} FvecInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    Pfx* (*load)(s32 romAddr);
    void (*release)(Pfx* pfx);
} PfxLoaderInterface;

typedef struct {
    s32 unk0;
    f32 unk4;
    s32 unk8;
    f32 unkC;
    s32 unk10;
    s32 unk14;
} PfxHeaderChunk;

// the COMM chunk
typedef struct {
    s32 type;
    s32 unk4;
    s32 count;
    s32 unkC;
    f32 unk10;
    s32 texMode;
    s32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    s32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    s32 unk38;
    s32 unk3C;
    f32 unk40;
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    f32 unk50;
    f32 unk54;
    f32 unk58;
    f32 unk5C;
    f32 unk60;
    f32 unk64;
    f32 unk68;
} PfxChunk;

void func_UVPX_00094(void);
Pfx* func_UVPX_000DC(s32 romAddr);
void func_UVPX_002DC(PfxChunk* chunk);
void func_UVPX_00994(PfxHeaderChunk* chunk);
void func_UVPX_00B98(void* chunk);
void func_UVPX_00BD4(s32* chunk);
void func_UVPX_00CBC(s32* chunk);
void func_UVPX_00CD0(Pfx* pfx);

static PfxSlot* D_UVPX_B00000;
static Pfx* D_UVPX_B00004;
static PfxInst* D_UVPX_B00008[0x100];
static FmtxInterface* D_UVPX_B00408;
static void* D_UVPX_B0040C; // texture sequence module (tag TSEQ)
static FvecInterface* D_UVPX_B00410;
static UpfxInterface* D_UVPX_B00414;

s32 D_UVPX_D00000[2] = { 0, 0 };
f32 D_UVPX_D00008[4] = { 0.6f, 0.8f, 0.9f, 0.95f };
s32 D_UVPX_D00018 = 0;     // effect table slots in use
s32 D_UVPX_D0001C = 0x100; // effect table size
s32 D_UVPX_D00020 = 0;     // PDAT entries
s32 D_UVPX_D00024 = 0;
s32 D_UVPX_D00028 = 0;

void func_UVPX_00000(PfxLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVPX_000DC;
    iface->unk00 = func_UVPX_00094;
    iface->release = func_UVPX_00CD0;
#line 173
    D_UVPX_B0040C = uvModuleGet('TSEQ');
#line 179
    D_UVPX_B00408 = uvModuleGet('FMTX');
    D_UVPX_B00410 = uvModuleGet('FVEC');
    D_UVPX_B00414 = uvModuleGet('UPFX');
}

void func_UVPX_00094(void) {
    uvModuleRelease('TSEQ');
    uvModuleRelease('FMTX');
    uvModuleRelease('FVEC');
    uvModuleRelease('UPFX');
}

Pfx* func_UVPX_000DC(s32 romAddr) {
    s32 i;
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;

    D_UVPX_D00018 = *D_UVPX_B00414->slotCount;
    D_UVPX_D0001C = *D_UVPX_B00414->slotMax;
    D_UVPX_B00000 = *D_UVPX_B00414->slots;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                func_UVPX_002DC(buf);
                _uvMemFree(buf);
                break;
            case 'TEXT':
                buf = src;
                func_UVPX_00BD4(buf);
                _uvMemFree(buf);
                break;
            case 'PIID':
                buf = src;
                func_UVPX_00CBC(buf);
                _uvMemFree(buf);
                break;
            case 'PHDR':
                buf = src;
                func_UVPX_00994(buf);
                _uvMemFree(buf);
                break;
            case 'PDAT':
                buf = src;
                func_UVPX_00B98(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    for (i = 0; i < D_UVPX_B00004->count; i++) {
        if (D_UVPX_D00018 < D_UVPX_D0001C) {
            D_UVPX_D00018++;
        }
    }
    *D_UVPX_B00414->slotCount = D_UVPX_D00018;
    uvFile_80223F30(idx);
    return D_UVPX_B00004;
}

void func_UVPX_002DC(PfxChunk* chunk) {
    s32 i;
    PfxInst** inst;

    D_UVPX_D00028 = chunk->texMode;
    D_UVPX_B00004 = (Pfx*)_uvMemAllocAlign8(sizeof(Pfx));
    D_UVPX_B00004->count = chunk->count;
    for (i = 0; i < D_UVPX_B00004->count; i++) {
        if (D_UVPX_D00018 + i < D_UVPX_D0001C) {
            D_UVPX_B00008[i] = (PfxInst*)_uvMemAllocAlign8(sizeof(PfxInst));
            (D_UVPX_B00000 + D_UVPX_D00018)[i].inst = D_UVPX_B00008[i];
            (D_UVPX_B00000 + D_UVPX_D00018)[i].pfx = D_UVPX_B00004;
        } else {
            _uvMemFree(D_UVPX_B00004);
            return;
        }
    }
    D_UVPX_B00004->unk1E = 3;
    D_UVPX_B00004->unk34 = 1.0f;
    D_UVPX_B00004->unk24 = chunk->unk18;
    D_UVPX_B00004->unk6 = chunk->unk4;
    if (D_UVPX_B00004->unk24 == 0) {
        chunk->unk30 = 1.0f;
    }
    D_UVPX_B00004->unkC = 0x1F560000;
    D_UVPX_B00004->unk8 = 0xA00000;
    if (chunk->type == 0) {
        D_UVPX_B00004->type = 2;
        D_UVPX_B00004->header = (PfxHeader*)_uvMemAllocAlign8(sizeof(PfxHeader));
        D_UVPX_B00004->anim = NULL;
    } else {
        D_UVPX_B00004->type = 1;
        D_UVPX_B00004->header = NULL;
        D_UVPX_B00004->data = NULL;
        D_UVPX_B00004->anim = (PfxAnim*)_uvMemAllocAlign8(sizeof(PfxAnim));
        D_UVPX_B00004->unk10 = chunk->unk38;
        D_UVPX_B00004->anim->count = chunk->unk3C;
        D_UVPX_B00004->anim->unk18 = chunk->unk34;
        D_UVPX_B00004->anim->unk8 = 4;
        D_UVPX_B00004->anim->values = (f32*)_uvMemAllocAlign8(D_UVPX_B00004->anim->count * sizeof(f32));
        _uvMediaCopy(D_UVPX_B00004->anim->values, D_UVPX_D00008, sizeof(D_UVPX_D00008));
        D_UVPX_B00414->setProps(D_UVPX_D00018, 0x4027, chunk->unk2C, 0x4029, chunk->unk30, 0x4026, chunk->unk50,
                                chunk->unk54, chunk->unk58, chunk->unk5C, 0x1019, 300.0f, 0x1003, chunk->unk1C,
                                chunk->unk20, chunk->unk24, 0);
    }
    D_UVPX_B00414->setProps(D_UVPX_D00018, 0x1022, 20.0f, 0x1023, chunk->unk28, 0x1005, chunk->unk40, chunk->unk44,
                            chunk->unk48, chunk->unk4C, 0x1008, 0xFFF, 0x1013, 0xFF, 0);
    for (i = 0; i < D_UVPX_B00004->count; i++) {
        if (D_UVPX_D00018 + i < D_UVPX_D0001C) {
            inst = &D_UVPX_B00008[i];
            (*inst)->unk28 = 0xFF;
            if (D_UVPX_D00028 == 2) {
                (*inst)->unk2A = 2;
            } else {
                (*inst)->unk2A = 1;
            }
            (*inst)->unk2C = 0xFFF;
            (*inst)->unk4 = 0.0f;
            if (chunk->unkC == 1) {
                (*inst)->unk10 = 1000000.0f;
            } else {
                (*inst)->unk10 = chunk->unk10;
            }
            (*inst)->unkC = -2000000.0f;
            (*inst)->unk24 = 0;
            (*inst)->unk6E = 0;
            (*inst)->unkE4 = 0;
            D_UVPX_B00408->setIdentity((*inst)->unk80);
            D_UVPX_B00410->set((*inst)->unkC0, 0.0f, 0.0f, 0.0f);
            D_UVPX_B00410->set((*inst)->unkCC, 0.0f, 0.0f, 0.0f);
            D_UVPX_B00414->setProps(D_UVPX_D00018 + i, 0x1007, 1.0f, 0x1020, 0, 0x1019, 300.0f, 0x1003, chunk->unk1C,
                                    chunk->unk20, chunk->unk24, 0);
            if (chunk->type == 1) {
                (*inst)->unk22 = -1;
                // an integer zero: IDO materializes it apart from the hoisted 0.0f (MEASURED: 0.0f
                // reuses the loop's zero register and the function is one instruction shorter)
                (*inst)->unk14 = 0;
                (*inst)->unk18 = 0.5f;
                D_UVPX_B00414->setProps(D_UVPX_D00018 + i, 0x4033, chunk->unk60, chunk->unk64, chunk->unk68, 0);
                (D_UVPX_B00000 + D_UVPX_D00018)[i].unk8 =
                    _uvMemAllocAlign8(D_UVPX_B00004->anim->count * 0xC);
            }
        }
    }
}

void func_UVPX_00994(PfxHeaderChunk* chunk) {
    s32 i;
    PfxInst* inst;

    D_UVPX_D00020 = chunk->unk14;
    D_UVPX_D00024 = chunk->unk10;
    D_UVPX_B00004->data = (s16*)_uvMemAllocAlign8(chunk->unk14 * sizeof(s16));
    D_UVPX_B00004->unk10 = chunk->unk0;
    D_UVPX_B00004->header->unk0 = chunk->unk10;
    D_UVPX_B00004->header->unk8 = chunk->unk8;
    D_UVPX_B00004->header->unkC = chunk->unk4;
    D_UVPX_B00004->header->unk4 = 1.0f / chunk->unkC;
    for (i = 0; i < D_UVPX_B00004->count; i++) {
        if (D_UVPX_D00018 + i < D_UVPX_D0001C) {
            inst = D_UVPX_B00008[i];
            if (inst->unk10 == 0.0f) {
                inst->unk10 = chunk->unk4;
            }
            if (chunk->unk10 == 9) {
                (D_UVPX_B00000 + D_UVPX_D00018)[i].unk8 = _uvMemAllocAlign8(D_UVPX_B00004->unk10 * 0xC);
            } else {
                (D_UVPX_B00000 + D_UVPX_D00018)[i].unk8 = NULL;
            }
        }
    }
}

void func_UVPX_00B98(void* chunk) {
    _uvMediaCopy(D_UVPX_B00004->data, chunk, D_UVPX_D00020 * sizeof(s16));
}

void func_UVPX_00BD4(s32* chunk) {
    s32 i;
    s32 texId;

    texId = *chunk;
    for (i = 0; i < D_UVPX_B00004->count; i++) {
        if (D_UVPX_D00028 == 0) {
            D_UVPX_B00414->setProps(D_UVPX_D00018 + i, 0x1008, texId, 0);
        } else {
            D_UVPX_B00414->setProps(D_UVPX_D00018 + i, 0x1013, texId, 0);
        }
    }
}

void func_UVPX_00CBC(s32* chunk) {
    D_UVPX_B00004->id = *chunk;
}

void func_UVPX_00CD0(Pfx* pfx) {
    s32 i;
    s32 j;

    D_UVPX_D00018 = *D_UVPX_B00414->slotCount;
    D_UVPX_B00000 = *D_UVPX_B00414->slots;
    for (i = 0; i < D_UVPX_D00018; i++) {
        if (pfx == D_UVPX_B00000[i].pfx) {
            if (D_UVPX_B00000[i].unk8 != NULL) {
                _uvMemFree(D_UVPX_B00000[i].unk8);
            }
            _uvMemFree(D_UVPX_B00000[i].inst);
            if (D_UVPX_D00018 > 1) {
                D_UVPX_D00018--;
                for (j = i; j < D_UVPX_D00018; j++) {
                    D_UVPX_B00000[j].pfx = D_UVPX_B00000[j + 1].pfx;
                    D_UVPX_B00000[j].inst = D_UVPX_B00000[j + 1].inst;
                    D_UVPX_B00000[j].unk8 = D_UVPX_B00000[j + 1].unk8;
                }
                i--;
            } else {
                D_UVPX_D00018 = 0;
            }
        }
    }
    *D_UVPX_B00414->slotCount = D_UVPX_D00018;
    if (pfx->header != NULL) {
        _uvMemFree(pfx->header);
    }
    if (pfx->anim != NULL) {
        if (pfx->anim->values != NULL) {
            _uvMemFree(pfx->anim->values);
        }
        _uvMemFree(pfx->anim);
    }
    if (pfx->data != NULL) {
        _uvMemFree(pfx->data);
    }
    _uvMemFree(pfx);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(PfxLoaderInterface*);
} D_UVPX_D0002C = { 0xC, 0, func_UVPX_00000 };

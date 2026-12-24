// uvmodelld_rom.o: loader of the file table's 'UVMD' class (models: levels of detail made of parts,
// each part a list of meshes). Pilotwings 64's _uvParseUVMD (src/kernel/texture.c,
// Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md) is the older form of the parser; the triangle
// packing function is the same as the contour loader's (uvcontourld_rom.c).
#include "common.h"
#include "kernel.h"

typedef struct {
    Vtx* vtx;
    u32 flags; // texture index in bits 0-11, light in bit 18, bit 27 marks the part
    Gfx* dlist;
    s16 lightId;
    s16 vtxCount;
    s16 unk10;
    s16 unk12;
    s16 unk14;
    u8 unk16[0x18 - 0x16];
} ModelMesh; // size = 0x18

typedef struct {
    ModelMesh* meshes;
    u8 meshCount;
    u8 unk5;
    u8 unk6;
    u8 unk7;
    f32 unk8[6]; // two corner points, scaled by the model scale
    u8 unk20;
    u8 unk21[0x2C - 0x21];
} ModelPart; // size = 0x2C

typedef struct {
    ModelPart* parts;
    f32 unk4; // stored squared
    u8 partCount;
    u8 unk9;
    u8 unkA[0xC - 0xA];
} ModelLod; // size = 0xC

typedef struct {
    f32 unk0[10];
    u8 unk28;
    s32 unk2C; // model id or -1
    s32 unk30; // model id or -1
    s32 unk34; // UVPX id or -1
    s32 unk38;
} ModelExtra; // size = 0x3C

typedef struct {
    ModelLod* lods;
    u8 lodCount;
    u8 flags;
    u8 partCount;
    u8 unk7;
    Mtx* mtx;
    f32 unkC;
    f32 unk10; // scale
    f32 unk14;
    void* unk18; // the one allocation (vertices first)
    u16 vtxCount;
    ModelExtra* extra;
} ParsedUVMD; // size = 0x24

// light description passed to the light module (its table entries have this layout)
typedef struct {
    u8 unk0[0x24];
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    s32 unk30;
} LightDesc; // size = 0x34

// interface table of the light module (tag LGHT)
typedef struct {
    u8 pad0[0x28];
    s16 (*create)(LightDesc* light);
    void (*release)(s32 id);
} LightInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVMD* (*load)(s32 romAddr);
    void (*release)(ParsedUVMD* md);
} ModelLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVMD_0006C(void);
ParsedUVMD* uvParseTopUVMD(s32 romAddr);
void func_UVMD_00158(Gfx* gfx, u16 tri1, u16 tri2);
ParsedUVMD* _uvParseUVMD(u8* src);
void func_UVMD_00D38(ParsedUVMD* md);

static LightInterface* D_UVMD_B00000;
static void* D_UVMD_B00004; // float matrix module (tag FMTX)

void func_UVMD_00000(ModelLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = uvParseTopUVMD;
    iface->unk00 = func_UVMD_0006C;
    iface->release = func_UVMD_00D38;
#line 99
    D_UVMD_B00000 = uvModuleGet('LGHT');
#line 105
    D_UVMD_B00004 = uvModuleGet('FMTX');
}

void func_UVMD_0006C(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('LGHT');
}

ParsedUVMD* uvParseTopUVMD(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    ParsedUVMD* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvParseUVMD(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

// one or two triangles; each u16 holds three 5-bit vertex indices
void func_UVMD_00158(Gfx* gfx, u16 tri1, u16 tri2) {
    if (tri2) {
        gSP2Triangles(gfx, (tri1 & 0x7C00) >> 10, (tri1 & 0x3E0) >> 5, tri1 & 0x1F, 0,
                      (tri2 & 0x7C00) >> 10, (tri2 & 0x3E0) >> 5, tri2 & 0x1F, 0);
    } else {
        gSP1Triangle(gfx, (tri1 & 0x7C00) >> 10, (tri1 & 0x3E0) >> 5, tri1 & 0x1F, 0);
    }
}

// Parses a model: the header, the optional extra block, then one allocation carved into vertices,
// display lists, meshes, the ParsedUVMD itself, the level-of-detail table, the part tables and the
// matrices. The spellings below were each measured against the ROM:
// - `dlist` is also the carve pointer for the level-of-detail table, each part table and the
//   matrix table (`dlist = (Gfx*)partCursor; partCursor += size; ...`). The ROM keeps the display
//   list, the level-of-detail table and each part table in $s3; `lods` and `parts` are copies the
//   assembler folds back into it, and reading the matrices through `dlist` leaves the part cursor
//   without an argument use, so it can take $t1.
// - `k0` and `l` are borrowed as the matrix size and the size sum; the empty tests after the
//   allocation call keep both live, so the product and the sum get registers ($t0, $t2).
ParsedUVMD* _uvParseUVMD(u8* src) {
    s16 id;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 m;
    ParsedUVMD* md;
    s32 tex;
    u32 k0; // the KSEG0 offset in the loops, held in $fp
    Gfx* gfx;
    Gfx* dlist;
    Vtx* vtxCursor;
    s32 vtxSize;
    LightDesc light;
    u16 cmdCount;
    u16 gfxCount;
    u16 meshCount;
    u16 cmd;
    u16 pending;
    u8 vtxByte;
    u8 hasX;
    s32 vtxUsed;
    u8* base;
    u8* partCursor;
    u8* cursor;
    s32 remaining;
    s32 offset;
    ParsedUVMD hdr;
    ModelLod* lods;
    ModelPart* parts;
    ModelMesh* meshes;
    u8 b93;
    u8 b92;
    s32 lodSize;

    uvFtReadValue(&hdr.lodCount, &src, sizeof(hdr.lodCount));
    uvFtReadValue(&hdr.partCount, &src, sizeof(hdr.partCount));
    uvFtReadValue(&hdr.flags, &src, sizeof(hdr.flags));
    uvFtReadValue(&hdr.unk7, &src, sizeof(hdr.unk7));
    uvFtReadValue(&hdr.vtxCount, &src, sizeof(hdr.vtxCount));
    uvFtReadValue(&meshCount, &src, sizeof(meshCount));
    uvFtReadValue(&gfxCount, &src, sizeof(gfxCount));
    if (hdr.flags & 0x80) {
        hdr.extra = _uvMemAllocAlign8(sizeof(ModelExtra));
        uvFtReadValue(&hdr.extra->unk0[0], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[1], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[2], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[3], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[4], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[5], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[6], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[7], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[8], &src, sizeof(f32));
        uvFtReadValue(&hdr.extra->unk0[9], &src, sizeof(f32));
        uvFtReadValue(&id, &src, sizeof(id));
        hdr.extra->unk2C = id;
        uvFtReadValue(&id, &src, sizeof(id));
        hdr.extra->unk30 = id;
        uvFtReadValue(&id, &src, sizeof(id));
        hdr.extra->unk34 = id;
        uvFtReadValue(&hdr.extra->unk28, &src, sizeof(hdr.extra->unk28));
        if (hdr.extra->unk30 == -1 && hdr.extra->unk34 == -1 && hdr.extra->unk2C == -1) {
            hdr.extra->unk0[1] = 1000.0f;
        }
        hdr.extra->unk0[0] *= 0.44704f;     // miles per hour to metres per second
        hdr.extra->unk0[1] *= 0.44704f;
        hdr.extra->unk0[3] *= 0.44704f;
        hdr.extra->unk0[4] *= 0.44704f;
        hdr.extra->unk0[6] *= 0.01745329f;  // degrees to radians
        hdr.extra->unk0[7] *= 0.0390419f;
        hdr.extra->unk38 = 0;
        if (hdr.extra->unk2C != -1) {
            uvFtAcquire('UVMD', hdr.extra->unk2C);
        }
        if (hdr.extra->unk30 != -1) {
            uvFtAcquire('UVMD', hdr.extra->unk30);
        }
        if (hdr.extra->unk34 != -1) {
            uvFtAcquire('UVPX', hdr.extra->unk34);
        }
    } else {
        hdr.extra = NULL;
    }
    uvFtReadValue(&hdr.unkC, &src, sizeof(hdr.unkC));
    uvFtReadValue(&hdr.unk10, &src, sizeof(hdr.unk10));
    uvFtReadValue(&hdr.unk14, &src, sizeof(hdr.unk14));

    vtxSize = hdr.vtxCount * sizeof(Vtx);
    lodSize = hdr.lodCount * sizeof(ModelLod);
    k0 = hdr.partCount * sizeof(Mtx);
    offset = vtxSize + gfxCount * sizeof(Gfx) + meshCount * sizeof(ModelMesh);
    l = offset + k0 + lodSize + hdr.lodCount * hdr.partCount * sizeof(ModelPart);
    remaining = l + sizeof(ParsedUVMD);
    base = _uvMemAlloc(remaining, 8);
    if (k0) { }
    if (l) { }
    md = (ParsedUVMD*)(base + offset);
    // line pin: the assembler places the part cursor's add before md's copy, as in the ROM
#line 254
    partCursor = (u8*)(md + 1);
#line 257
    remaining -= sizeof(ParsedUVMD);
    *md = hdr;
    offset -= vtxSize;
    cursor = base + vtxSize;
    md->unk18 = base;
    vtxUsed = 0;
    dlist = (Gfx*)partCursor;
    remaining -= vtxSize;
    vtxCursor = (Vtx*)base;
    remaining -= lodSize;
    partCursor += lodSize;
    md->lods = (ModelLod*)dlist;
    lods = (ModelLod*)dlist;
    k0 = 0x80000000;

    for (i = 0; i < md->lodCount; i++) {
        uvFtReadValue(&lods[i].partCount, &src, sizeof(lods[i].partCount));
        uvFtReadValue(&lods[i].unk9, &src, sizeof(lods[i].unk9));
        uvFtReadValue(&lods[i].unk4, &src, sizeof(lods[i].unk4));
        lods[i].unk4 = lods[i].unk4 * lods[i].unk4;
        // one physical line: the assembler then orders the loads, sums and stores as in the ROM
        dlist = (Gfx*)partCursor; partCursor += lods[i].partCount * sizeof(ModelPart); remaining -= lods[i].partCount * sizeof(ModelPart);
        lods[i].parts = (ModelPart*)dlist;
        parts = (ModelPart*)dlist;
        for (j = 0; j < lods[i].partCount; j++) {
            hasX = FALSE;
            uvFtReadValue(&parts[j].unk5, &src, sizeof(parts[j].unk5));
            uvFtReadValue(&parts[j].unk6, &src, sizeof(parts[j].unk6));
            uvFtReadValue(&parts[j].unk7, &src, sizeof(parts[j].unk7));
            // `&parts[j].unk8[0]` (not the bare array): the +8 induction variable takes its
            // temporary slot before the element pointer's, as in the ROM
            uvFtReadValue(&parts[j].unk8[0], &src, sizeof(parts[j].unk8));
            parts[j].unk8[0] *= md->unk10;
            parts[j].unk8[3] *= md->unk10;
            parts[j].unk8[1] *= md->unk10;
            parts[j].unk8[4] *= md->unk10;
            parts[j].unk8[2] *= md->unk10;
            parts[j].unk8[5] *= md->unk10;
            uvFtReadValue(&b93, &src, sizeof(b93));
            uvFtReadValue(&b92, &src, sizeof(b92));
            uvFtReadValue(&parts[j].meshCount, &src, sizeof(parts[j].meshCount));
            if (parts[j].meshCount != 0) {
                meshes = (ModelMesh*)cursor;
                remaining -= parts[j].meshCount * sizeof(ModelMesh); offset -= parts[j].meshCount * sizeof(ModelMesh);
                parts[j].meshes = meshes;
                cursor += parts[j].meshCount * sizeof(ModelMesh);
            } else {
                meshes = NULL;
                parts[j].meshes = meshes;
            }
            for (k = 0; k < parts[j].meshCount; k++) {
                uvFtReadValue(&meshes[k].flags, &src, sizeof(meshes[k].flags));
                uvFtReadValue(&light.unk2C, &src, sizeof(light.unk2C));
                uvFtReadValue(&light.unk28, &src, sizeof(light.unk28));
                uvFtReadValue(&light.unk24, &src, sizeof(light.unk24));
                uvFtReadValue(&meshes[k].vtxCount, &src, sizeof(meshes[k].vtxCount));
                uvFtReadValue(&meshes[k].unk12, &src, sizeof(meshes[k].unk12));
                uvFtReadValue(&meshes[k].unk10, &src, sizeof(meshes[k].unk10));
                uvFtReadValue(&meshes[k].unk14, &src, sizeof(meshes[k].unk14));
                uvFtReadValue(&cmdCount, &src, sizeof(cmdCount));
                uvFtReadValue(&gfxCount, &src, sizeof(gfxCount));
                tex = meshes[k].flags & 0xFFF;
                if (tex != 0xFFF) {
                    uvFtAcquire('UVTX', tex);
                }
                if (meshes[k].flags & 0x40000) {
                    meshes[k].lightId = D_UVMD_B00000->create(&light);
                } else {
                    meshes[k].lightId = -1;
                }
                if (meshes[k].flags & 0x08000000) {
                    hasX = TRUE;
                }
                meshes[k].vtx = vtxCursor;
                _uvMediaCopy(vtxCursor, src, meshes[k].vtxCount * sizeof(Vtx));
                // product first: the code generator evaluates it before loading src (scratch order)
                src = meshes[k].vtxCount * sizeof(Vtx) + src;
                vtxUsed += meshes[k].vtxCount;
                remaining -= gfxCount * sizeof(Gfx); offset -= gfxCount * sizeof(Gfx);
                dlist = (Gfx*)cursor;
                cursor += gfxCount * sizeof(Gfx);
                meshes[k].dlist = (Gfx*)((u32)dlist + k0);
                pending = 0;
                for (m = 0, l = 0; l < cmdCount; l++) {
                    uvFtReadValue(&cmd, &src, sizeof(cmd));
                    if (cmd & 0x8000) {
                        if (pending == 0) {
                            pending = cmd;
                        } else {
                            func_UVMD_00158(&dlist[m], pending, cmd);
                            pending = 0;
                            m++;
                        }
                    } else {
                        if (pending != 0) {
                            func_UVMD_00158(&dlist[m], pending, 0);
                            pending = 0;
                            m++;
                        }
                        uvFtReadValue(&vtxByte, &src, sizeof(vtxByte));
                        gfx = &dlist[m++]; gSPVertex(gfx, (u32)&vtxCursor[cmd & 0x1FFF] + k0, (((cmd & 0x6000) >> 10) | ((vtxByte & 0xE0) >> 5)) + 1, vtxByte & 0x1F);
                    }
                }
                vtxCursor = &((Vtx*)md->unk18)[vtxUsed];
                if (pending != 0) {
                    func_UVMD_00158(&dlist[m], pending, 0);
                    m++;
                }
                // the dead increment keeps the optimiser from hoisting `m = 0` to the mesh loop top
                gfx = &dlist[m++];
                gSPEndDisplayList(gfx);
            }
            parts[j].unk20 = hasX;
        }
    }
    dlist = (Gfx*)partCursor;
    partCursor += md->partCount * sizeof(Mtx);
    md->mtx = (Mtx*)dlist;
    uvFtReadValue(dlist, &src, md->partCount * sizeof(Mtx));
    return md;
}
#line 382

void func_UVMD_00D38(ParsedUVMD* md) {
    ParsedUVMD* m = md;
    ModelLod* lod;
    ModelPart* part;
    ModelMesh* mesh;
    s32 i;
    s32 j;
    s32 k;
    s32 tex;

    for (i = 0; i < m->lodCount; i++) {
        lod = &md->lods[i];
        for (j = 0; j < lod->partCount; j++) {
            part = &lod->parts[j];
            for (k = 0; k < part->meshCount; k++) {
                mesh = &part->meshes[k];
                tex = mesh->flags & 0xFFF;
                if (tex != 0xFFF) {
                    uvFtRelease('UVTX', tex);
                }
                if (mesh->lightId != -1) {
                    D_UVMD_B00000->release(mesh->lightId);
                }
            }
        }
    }
    _uvMemFree(md->unk18);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ModelLoaderInterface*);
} D_UVMD_D00000 = { 0xC, 0, func_UVMD_00000 };

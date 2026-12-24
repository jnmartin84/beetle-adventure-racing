// uvcontourld_rom.o: loader of the file table's 'UVCT' class (contours: terrain meshes and the
// models placed on them). The parser is a descendant of Pilotwings 64's _uvParseUVCT
// (src/kernel/texture.c, Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md): each mesh's vertices are
// copied into one table, its triangle list is expanded into an F3DEX2 display list, and its texture
// and optional light are acquired.
#include "common.h"
#include "kernel.h"

// a model placed on the contour (Pilotwings 64 UnkSobjDraw)
typedef struct {
    u16 modelId;
    u16 mtxCount;
    Mtx* mtx;
    s32 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
    u16 unk18;
    u16 unk1A;
    s32 unk1C;
    u8 unk20[0x30 - 0x20];
    f32 unk30;
    f32 unk34;
    s32 unk38;
    f32 unk3C;
    s32 unk40;
    u8 unk44[0x4C - 0x44];
} ContourModel; // size = 0x4C

// a mesh of the contour (Pilotwings 64 Unk80225FBC_0x28)
typedef struct {
    Vtx* vtx;
    u32 flags; // texture index in bits 0-11, lit when bit 18 is set
    Gfx* dlist;
    s16 lightId;
    s16 vtxCount;
    u16 unk10;
    u16 unk12;
    u16 unk14;
    u64* state;
    u16 unk1C;
    u16 unk1E;
    u16 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
    f32 unk34;
    u8 unk38[0x3C - 0x38];
} ContourMesh; // size = 0x3C

typedef struct {
    Vtx* vtxTable;
    u16 vtxCount;
    ContourMesh* meshes;
    u16 meshCount;
    ContourModel* models;
    u16 modelCount;
    f32 unk18;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    f32 unk28;
    f32 unk2C;
    f32 unk30;
} ParsedUVCT; // size = 0x34

// light description passed to the light module (its table entries have this layout)
typedef struct {
    u8 unk0[0x24];
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    s32 unk30;
} LightDesc; // size = 0x34

// start of a loaded model (UVMD)
typedef struct {
    u8 unk0[0x5];
    u8 unk5;
} ParsedUVMDHead;

// interface table of the light module (tag LGHT)
typedef struct {
    u8 pad0[0x28];
    s16 (*create)(LightDesc* light);
    void (*release)(s32 id);
} LightInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVCT* (*load)(s32 romAddr);
    void (*release)(ParsedUVCT* ct);
} ContourLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVCT_00058(void);
ParsedUVCT* uvParseTopUVCT(s32 romAddr);
void func_UVCT_00138(Gfx* gfx, u16 tri1, u16 tri2);
ParsedUVCT* _uvParseUVCT(u8* src);
void func_UVCT_00A74(ParsedUVCT* ct);

static LightInterface* D_UVCT_B00000;

void func_UVCT_00000(ContourLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = uvParseTopUVCT;
    iface->unk00 = func_UVCT_00058;
    iface->release = func_UVCT_00A74;
#line 109
    D_UVCT_B00000 = uvModuleGet('LGHT');
#line 115
}

void func_UVCT_00058(void) {
    uvModuleRelease('LGHT');
}

ParsedUVCT* uvParseTopUVCT(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    ParsedUVCT* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvParseUVCT(buf);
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
void func_UVCT_00138(Gfx* gfx, u16 tri1, u16 tri2) {
    if (tri2) {
        gSP2Triangles(gfx, (tri1 & 0x7C00) >> 10, (tri1 & 0x3E0) >> 5, tri1 & 0x1F, 0,
                      (tri2 & 0x7C00) >> 10, (tri2 & 0x3E0) >> 5, tri2 & 0x1F, 0);
    } else {
        gSP1Triangle(gfx, (tri1 & 0x7C00) >> 10, (tri1 & 0x3E0) >> 5, tri1 & 0x1F, 0);
    }
}

ParsedUVCT* _uvParseUVCT(u8* src) {
    Vtx* vtxCursor;
    Vtx* vtx;
    Vtx* vtxTable;
    u64* states;
    ContourMesh* meshes;
    ContourModel* model;
    ContourModel* models;
    ContourMesh* mesh;
    Gfx* dlist;
    ParsedUVCT* ret;
    Gfx* gfx;
    u16 statesCount;
    u16 meshCount;
    u16 modelCount;
    u16 pending;
    s32 tex;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    u8 mtxCount;
    u8 vtxByte;
    u16 vtxCount;
    u16 cmdCount;
    u16 gfxCount;
    u16 cmd;
    f32 spC0;
    f32 spBC;
    f32 spB8;
    LightDesc light;
    s32 vtxUsed;


    uvFtReadValue(&vtxCount, &src, sizeof(vtxCount));
    uvFtReadValue(&statesCount, &src, sizeof(statesCount));
    uvFtReadValue(&modelCount, &src, sizeof(modelCount));
    uvFtReadValue(&meshCount, &src, sizeof(meshCount));
    uvFtReadValue(&spBC, &src, sizeof(spBC));
    uvFtReadValue(&spC0, &src, sizeof(spC0));
    uvFtReadValue(&spB8, &src, sizeof(spB8));

    vtxTable = (Vtx*)_uvMemAlloc(vtxCount * sizeof(Vtx), 8);
    vtxCursor = vtxTable;
    vtxUsed = 0;

    states = (u64*)_uvMemAllocAlign8(statesCount * sizeof(u64));
    _uvMediaCopy(states, src, statesCount * sizeof(u64));
    src += statesCount * sizeof(u64);

    if (modelCount != 0) {
        models = (ContourModel*)_uvMemAllocAlign8(modelCount * sizeof(ContourModel));
    }
    for (i = 0; i < modelCount; i++) {
        model = &models[i];
        uvFtReadValue(&mtxCount, &src, sizeof(mtxCount));
        model->mtx = (Mtx*)_uvMemAllocAlign8(mtxCount * sizeof(Mtx));
        uvFtReadValue(model->mtx, &src, mtxCount * sizeof(Mtx));
        model->mtxCount = mtxCount;
        model->unk38 = 0;
        uvFtReadValue(&model->modelId, &src, sizeof(model->modelId));
        uvFtReadValue(&model->unk8, &src, sizeof(model->unk8));
        uvFtReadValue(&model->unkC, &src, sizeof(model->unkC));
        uvFtReadValue(&model->unk10, &src, sizeof(model->unk10));
        uvFtReadValue(&model->unk14, &src, sizeof(model->unk14));
        uvFtReadValue(&model->unk18, &src, sizeof(model->unk18));
        uvFtReadValue(&model->unk1A, &src, sizeof(model->unk1A));
        model->unk30 = spBC;
        model->unk34 = spC0;
        if (((ParsedUVMDHead*)uvFtAcquire('UVMD', model->modelId))->unk5 & 0x76) {
            model->unk40 = 1;
        } else {
            model->unk40 = 0;
        }
        model->unk3C = 1000000.0f;
        model->unk1C = 0;
    }

    meshes = (ContourMesh*)_uvMemAllocAlign8(meshCount * sizeof(ContourMesh));
    for (i = 0; i < meshCount; i++) {
        mesh = &meshes[i];
        mesh->vtx = NULL;
        uvFtReadValue(&mesh->flags, &src, sizeof(mesh->flags));
        uvFtReadValue(&light.unk2C, &src, sizeof(light.unk2C));
        uvFtReadValue(&light.unk28, &src, sizeof(light.unk28));
        uvFtReadValue(&light.unk24, &src, sizeof(light.unk24));
        uvFtReadValue(&mesh->vtxCount, &src, sizeof(mesh->vtxCount));
        uvFtReadValue(&mesh->unk12, &src, sizeof(mesh->unk12));
        uvFtReadValue(&mesh->unk10, &src, sizeof(mesh->unk10));
        uvFtReadValue(&mesh->unk14, &src, sizeof(mesh->unk14));
        tex = mesh->flags & 0xFFF;
        if (tex != 0xFFF) {
            uvFtAcquire('UVTX', tex);
        }
        if (mesh->flags & 0x40000) {
            mesh->lightId = D_UVCT_B00000->create(&light);
        } else {
            mesh->lightId = -1;
        }
        uvFtReadValue(&cmdCount, &src, sizeof(cmdCount));
        uvFtReadValue(&gfxCount, &src, sizeof(gfxCount));
        _uvMediaCopy(vtxCursor, src, mesh->vtxCount * sizeof(Vtx));
        mesh->vtx = vtxCursor;
        src += mesh->vtxCount * sizeof(Vtx);
        vtxUsed += mesh->vtxCount;
        mesh->unk34 = 0.0f;
        for (k = 0; k < mesh->vtxCount; k++) {
            if (mesh->unk34 < vtxCursor[k].v.ob[2]) {
                mesh->unk34 = vtxCursor[k].v.ob[2];
            }
        }
        mesh->unk34 /= spC0;
        dlist = (Gfx*)_uvMemAlloc(gfxCount * sizeof(Gfx), 8);
        pending = 0;
        for (j = 0, l = 0; l < cmdCount; l++) {
            uvFtReadValue(&cmd, &src, sizeof(cmd));
            if (cmd & 0x8000) {
                if (pending == 0) {
                    pending = cmd;
                } else {
                    func_UVCT_00138(&dlist[j], pending, cmd);
                    pending = 0;
                    j++;
                }
            } else {
                if (pending != 0) {
                    func_UVCT_00138(&dlist[j], pending, 0);
                    pending = 0;
                    j++;
                }
                uvFtReadValue(&vtxByte, &src, sizeof(vtxByte));
                vtx = &vtxCursor[cmd & 0x1FFF];
                // one physical line: the assembler then keeps the increment after the stores
                gfx = &dlist[j++]; gSPVertex(gfx, OS_PHYSICAL_TO_K0(vtx), (((cmd & 0x6000) >> 10) | ((vtxByte & 0xE0) >> 5)) + 1, vtxByte & 0x1F);
            }
        }
        vtxCursor = &vtxTable[vtxUsed];
        if (pending != 0) {
            func_UVCT_00138(&dlist[j], pending, 0);
            j++;
        }
        // the dead increment keeps the optimiser from hoisting `j = 0` to the top of the loop
        gfx = &dlist[j++];
        gSPEndDisplayList(gfx);
        mesh->dlist = dlist;
        uvFtReadValue(&cmd, &src, sizeof(cmd));
        mesh->state = &states[cmd];
        uvFtReadValue(&cmd, &src, sizeof(cmd));
        mesh->unk1C = cmd;
        uvFtReadValue(&mesh->unk1E, &src, sizeof(mesh->unk1E));
        uvFtReadValue(&mesh->unk20, &src, sizeof(mesh->unk20));
        uvFtReadValue(&mesh->unk24, &src, sizeof(mesh->unk24));
        uvFtReadValue(&mesh->unk28, &src, sizeof(mesh->unk28));
        uvFtReadValue(&mesh->unk2C, &src, sizeof(mesh->unk2C));
        uvFtReadValue(&mesh->unk30, &src, sizeof(mesh->unk30));
        mesh->unk34 = 1000000.0f;
    }

    ret = (ParsedUVCT*)_uvMemAllocAlign8(sizeof(ParsedUVCT));
    ret->vtxTable = vtxTable;
    ret->vtxCount = vtxCount;
    ret->meshes = meshes;
    ret->meshCount = meshCount;
    ret->models = models;
    ret->modelCount = modelCount;
    uvFtReadValue(&ret->unk18, &src, sizeof(ret->unk18));
    uvFtReadValue(&ret->unk1C, &src, sizeof(ret->unk1C));
    uvFtReadValue(&ret->unk20, &src, sizeof(ret->unk20));
    uvFtReadValue(&ret->unk24, &src, sizeof(ret->unk24));
    ret->unk2C = spBC;
    ret->unk30 = spC0;
    ret->unk28 = spB8;
    return ret;
}

void func_UVCT_00A74(ParsedUVCT* ct) {
    s32 i;
    ContourModel* model;
    ContourMesh* mesh;
    ContourMesh* m;
    s32 tex;
    ParsedUVCT* c = ct;

    _uvMemFree(ct->vtxTable);
    for (i = 0; i < c->meshCount; i++) {
        m = &ct->meshes[i];
        tex = m->flags & 0xFFF;
        if (tex != 0xFFF) {
            uvFtRelease('UVTX', tex);
        }
    }
    for (i = 0; i < c->modelCount; i++) {
        model = &ct->models[i];
        tex = model->modelId;
        if (tex != 0xFFFF) {
            uvFtRelease('UVMD', tex);
        }
        _uvMemFree(model->mtx);
    }
    if (ct->modelCount != 0) {
        _uvMemFree(ct->models);
    }
    for (i = 0; i < c->meshCount; i++) {
        mesh = &ct->meshes[i];
        if (i == 0) {
            _uvMemFree(mesh->state);
        }
        _uvMemFree(mesh->dlist);
        if (mesh->lightId != 0xFFFF) {
            D_UVCT_B00000->release(mesh->lightId);
        }
    }
    if (ct->meshCount != 0) {
        _uvMemFree(ct->meshes);
    }
    _uvMemFree(ct);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ContourLoaderInterface*);
} D_UVCT_D00000 = { 0xC, 0, func_UVCT_00000 };

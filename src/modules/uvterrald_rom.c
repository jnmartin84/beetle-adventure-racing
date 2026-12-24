// uvterrald_rom.o: loader of the file table's 'UVTR' class (terrains: a grid of tiles, each placing
// a contour (UVCT) with a matrix). Pilotwings 64's _uvParseUVTR (src/kernel/texture.c,
// Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md) is the older form of the parser; Beetle adds the
// inverse tile matrix, the tile radius and an optional user file ('UVRW') of 0x28-byte records for
// every contour mesh and model.
#include "common.h"
#include "kernel.h"

typedef f32 Mtx4F[4][4];

// the parts of a contour (UVCT) this module touches
typedef struct {
    u8 unk0[0x34];
    f32 radius;
    void* unk38;
} TerrContourMesh; // size = 0x3C

typedef struct {
    u8 unk0[0x44];
    void* tile;
    void* unk48;
} TerrContourModel; // size = 0x4C

typedef struct {
    Vtx* vtxTable;
    u16 vtxCount;
    TerrContourMesh* meshes;
    u16 meshCount;
    TerrContourModel* models;
    u16 modelCount;
} TerrContour;

typedef struct {
    Mtx4F mtx;
    TerrContour* contour;
    u16 contourId;
    f32 radius;
    Mtx4F invMtx;
} TerrTile; // size = 0x8C

// Pilotwings 64 uvUnkTeraStruct
typedef struct {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    f32 unk14;
} uvUnkTeraStruct; // size = 0x18

typedef struct {
    uvUnkTeraStruct unk0;
    u8 unk18;
    u8 unk19;
    f32 unk1C;
    f32 unk20;
    f32 unk24;
    TerrTile* tiles;
    u16 hasUserFile;
    u16 userFileId;
    s32 unk30;
} ParsedUVTR; // size = 0x34

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x1C];
    void (*setIdentity)(Mtx4F m);
    u8 pad20[0x38 - 0x20];
    void (*invertTranslationRotation)(Mtx4F dst, Mtx4F src);
} FmtxInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVTR* (*load)(s32 romAddr);
    void (*release)(ParsedUVTR* tr);
} TerrLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVTR_0006C(void);
ParsedUVTR* uvParseTopUVTR(s32 romAddr);
ParsedUVTR* _uvParseUVTR(u8* src);
void func_UVTR_008C8(ParsedUVTR* tr);

static FmtxInterface* D_UVTR_B00000;
static void* D_UVTR_B00004; // terrain module (tag TERR)

extern s32 D_8002D1A8;

void func_UVTR_00000(TerrLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = uvParseTopUVTR;
    iface->unk00 = func_UVTR_0006C;
    iface->release = func_UVTR_008C8;
#line 92
    D_UVTR_B00000 = uvModuleGet('FMTX');
#line 99
    D_UVTR_B00004 = uvModuleGet('TERR');
}

void func_UVTR_0006C(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('TERR');
}

ParsedUVTR* uvParseTopUVTR(s32 romAddr) {
    s32 idx;
    u32 size;
    void* src;
    void* buf;
    ParsedUVTR* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    if (uvFile_80224170(idx, &size, &src, 'COMM', 0) != 0) {
        buf = _uvMemAllocAlign8(size);
        _uvMediaCopy(buf, src, size);
        ret = _uvParseUVTR(buf);
        _uvMemFree(buf);
    }
    uvFile_80223F30(idx);
    return ret;
}

ParsedUVTR* _uvParseUVTR(u8* src) {
    ParsedUVTR* tr;
    TerrTile* tile;
    s32 i;
    s32 k;
    s32 count;
    u8 present;
    s32 junk;
    s32 idx;
    u32 size;
    void* romAddr;
    TerrContour* ct;
    s32 meshCount;
    TerrContourMesh* mesh;
    TerrContourModel* model;
    s32 pad1; // unused named words: they keep the homes of m..hi and modelCount where the ROM has them
    s16 m;
    s16 n;
    s16 lo;
    s16 hi;
    s32 pad2;
    s32 modelCount;
    TerrTile* userTile;

    tr = (ParsedUVTR*)_uvMemAllocAlign8(sizeof(ParsedUVTR));
    uvFtReadValue(&tr->unk0, &src, sizeof(tr->unk0));
    uvFtReadValue(&tr->unk18, &src, sizeof(tr->unk18));
    uvFtReadValue(&tr->unk19, &src, sizeof(tr->unk19));
    uvFtReadValue(&tr->unk1C, &src, sizeof(tr->unk1C));
    uvFtReadValue(&tr->unk20, &src, sizeof(tr->unk20));
    uvFtReadValue(&tr->unk24, &src, sizeof(tr->unk24));
    count = tr->unk18 * tr->unk19;
    tr->tiles = (TerrTile*)_uvMemAllocAlign8(count * sizeof(TerrTile));
    if (count > 0) {
        i = 0;
        do {
        tile = &tr->tiles[i];
        uvFtReadValue(&present, &src, sizeof(present));
        if (present == 0) {
            uvMemSet(tile, 0, sizeof(TerrTile));
        } else {
            uvFtReadValue(tile->mtx, &src, sizeof(tile->mtx));
            uvFtReadValue(&junk, &src, 1);
            D_UVTR_B00000->setIdentity(tile->invMtx);
            tile->invMtx[3][0] = tile->mtx[3][0];
            tile->invMtx[3][1] = tile->mtx[3][1];
            tile->invMtx[3][2] = tile->mtx[3][2];
            D_UVTR_B00000->invertTranslationRotation(tile->invMtx, tile->invMtx);
            uvFtReadValue(&tile->contourId, &src, sizeof(tile->contourId));
            tile->contour = uvFtAcquire('UVCT', tile->contourId);
            if (tile->contour != NULL) {
                if (tile->contour->modelCount != 0) {
                    tile->radius = 1000000.0f;
                    for (k = 0; k < tile->contour->modelCount; k++) {
                        tile->contour->models[k].tile = tile;
                    }
                } else {
                    tile->radius = 0.0f;
                    for (k = 0; k < tile->contour->meshCount; k++) {
                        if (tile->radius < tile->contour->meshes[k].radius) {
                            tile->radius = tile->contour->meshes[k].radius;
                        }
                    }
                }
            } else {
                tile->radius = 1000000.0f;
            }
        }
        i++;
        } while (i != count);
    }
    uvFtReadValue(&tr->hasUserFile, &src, sizeof(tr->hasUserFile));
    uvFtReadValue(&tr->userFileId, &src, sizeof(tr->userFileId));
    if (D_8002D1A8 == 0) {
        tr->hasUserFile = 0;
    }
    if (tr->hasUserFile != 0) {
        romAddr = uvFtAcquire('UVRW', tr->userFileId);
        idx = uvFileReadHeader((s32)romAddr);
        size = uvFileGetCurLength(idx);
        uvFile_80224170(idx, &size, &romAddr, 'COMM', 0);
        src = _uvMemAllocAlign8(size);
        _uvMediaCopy(src, romAddr, size);
        uvFtReadValue(&tr->unk30, &src, sizeof(tr->unk30));
        uvFtReadValue(&n, &src, sizeof(n));
        uvFtReadValue(&lo, &src, sizeof(lo));
        uvFtReadValue(&hi, &src, sizeof(hi));
        if (n != count) {
            tr->hasUserFile = 0;
        } else {
            for (i = 0; i < n; i++) {
                ct = tr->tiles[i].contour;
                if (ct != NULL) {
                    modelCount = ct->modelCount;
                    meshCount = ct->meshCount;
                    if (i < lo || i >= hi) {
                        userTile = &tr->tiles[i];
                        if (userTile != NULL) {
                            for (k = 0; k < meshCount; k++) {
                                userTile->contour->meshes[k].unk38 = NULL;
                            }
                            for (k = 0; k < modelCount; k++) {
                                userTile->contour->models[k].unk48 = NULL;
                            }
                        }
                    } else {
                        uvFtReadValue(&m, &src, sizeof(m));
                        if (m != meshCount + modelCount) {
                            tr->hasUserFile = 0;
                        }
                        userTile = &tr->tiles[i];
                        if (userTile != NULL) {
                            for (k = 0; k < meshCount; k++) {
                                mesh = &userTile->contour->meshes[k];
                                mesh->unk38 = src;
                                src += 0x28;
                            }
                            for (k = 0; k < modelCount; k++) {
                                model = &userTile->contour->models[k];
                                model->unk48 = src;
                                src += 0x28;
                            }
                        }
                    }
                }
            }
        }
        uvFile_80223F30(idx);
    }
    return tr;
}

void func_UVTR_008C8(ParsedUVTR* terr) {
    ParsedUVTR* tr = terr;
    s32 count;
    s32 i;
    s32 j;
    TerrContour* ct;
    TerrTile* tile;
    TerrContourMesh* mesh;
    TerrContourModel* model;
    s32 meshCount;
    s32 modelCount;

    count = tr->unk18 * tr->unk19;
    if (tr->hasUserFile != 0 && count > 0) {
        i = 0;
        do {
            ct = tr->tiles[i].contour;
            tile = &tr->tiles[i];
            if (ct != NULL) {
                modelCount = ct->modelCount;
                if (tile != NULL) {
                meshCount = ct->meshCount;
                if (meshCount > 0) {
                    j = 0;
                    do {
                        mesh = &tile->contour->meshes[j];
                        _uvMemFree(mesh->unk38);
                        j++;
                    } while (j != meshCount);
                }
                if (modelCount > 0) {
                    j = 0;
                    do {
                        model = &tile->contour->models[j];
                        _uvMemFree(model->unk48);
                        j++;
                    } while (j != modelCount);
                }
                }
            }
            i++;
        } while (i != count);
    }
    if (count > 0) {
        i = 0;
        do {
            if (tr->tiles[i].contour != NULL) {
                // The zero-valued term references the tag constant (as u32, the parameter's type) a
                // second time in the call block: it raises the tag's register priority above the
                // loop end's, so the tag takes s0 as in the ROM. It folds away; no code.
                uvFtRelease('UVCT', tr->tiles[i].contourId + (((u32)tr & (u32)'UVCT') * 0));
            }
            i++;
        } while (i != count);
    }
    _uvMemFree(tr->tiles);
    _uvMemFree(tr);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TerrLoaderInterface*);
} D_UVTR_D00000 = { 0xC, 0, func_UVTR_00000 };

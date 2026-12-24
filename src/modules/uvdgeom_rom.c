// uvdgeom_rom.o: engine dynamic geometry module (DGEO)
// uvVtxReset, uvVtxBeginPoly, uvBeginGrid and uvBeginTmesh are unchanged from Pilotwings 64's
// src/kernel/geometry.c; uvVtx, uvEndTmesh, uvEndGrid and uvVtxEndPoly are its relatives, with the
// vertex buffers allocated at run time and the display lists built by the GEOM module
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
#include "common.h"

// display-list block header filled by the GEOM module (uvgeom_rom.o)
typedef struct {
    Vtx *vtx;
    s32 unk4;
    Gfx *dl;
    s16 unkC;
    s16 unkE;
    s16 vtxCount;
    s16 triCount;
    s32 unk14;
} GeomBlock;

// vertex buffer configuration returned by func_80003B64(14)
typedef struct {
    s32 count;
} DgeoConfig;

// interface table of the GEOM module (uvgeom_rom.o)
typedef struct {
    void (*unk00)(void);
    void (*endTmesh)(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
    void (*endGrid)(s32, s32, s32, s32, s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
    void (*unk0C)(f32, f32, f32, f32);
    void (*unk10)(s32, s32, s32, s32);
    void (*endPoly)(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
} GeomInterface;

// interface table of the CBCK module (uvcback_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    void *unk08;
    void *unk0C;
    void (*add)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    Gfx **(*getDl)(void);
    void *unk0C;
    s32 (*unk10)(s32);
} GmgrInterface;

// interface table this module fills (COMM header size 0x28)
typedef struct {
    void (*unk00)(void);
    s16 (*vtx)(s32, s32, s32, s32, s32, s32, s32, s32, s32);
    void (*unk08)(s32, s32);
    void (*beginPoly)(void);
    void (*beginGrid)(void);
    void (*beginTmesh)(void);
    void (*endTmesh)(void);
    void (*endGrid)(s32, s32, s32, s32);
    void (*endPoly)(void);
    s16 (*unk24)(s32, s32, s32, s32, s32, s32, s32, s32, s32);
} DgeoInterface;

extern void func_800019A8(void *iface);
extern void *func_80002F6C(s32 size, s32 align);
extern void func_800031A8(void *ptr);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern DgeoConfig *func_80003B64(s32 arg0);
extern void uvMemSet(void *dst, u8 value, u32 size);

static Vtx *gGeomVertexData[2];
static Vtx *gGeomVertexPtrs;
static s16 gGeomVertexToggle;
static s16 gGeomVertexCount;
static s16 gGeomFirstTmesh;
static s16 gGeomFirstPoly;
static s16 gGeomFirstGrid;
static s16 D_DGEO_B00016;
static s16 D_DGEO_B00018;
static f32 D_DGEO_B0001C;
static f32 D_DGEO_B00020;
static s8 D_DGEO_B00024;
static s32 D_DGEO_B00028;
static CbckInterface *D_DGEO_B0002C;
static GeomInterface *D_DGEO_B00030;
static GmgrInterface *D_DGEO_B00034;

void func_DGEO_0023C(void);
s16 uvVtx(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
void uvVtxReset(u8 flip);
void func_DGEO_00400(s32 arg0);
void func_DGEO_00424(s32 first, s32 count);
void uvVtxBeginPoly(void);
void uvBeginGrid(void);
void uvBeginTmesh(void);
void uvEndTmesh(void);
void uvEndGrid(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
void uvVtxEndPoly(void);
s16 func_DGEO_00640(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);

void func_DGEO_00000(DgeoInterface *iface) {
    DgeoConfig *cfg;

    func_800019A8(iface);
    iface->unk00 = func_DGEO_0023C;
    iface->vtx = uvVtx;
    iface->unk08 = func_DGEO_00424;
    iface->beginPoly = uvVtxBeginPoly;
    iface->beginGrid = uvBeginGrid;
    iface->beginTmesh = uvBeginTmesh;
    iface->endTmesh = uvEndTmesh;
    iface->endGrid = uvEndGrid;
    iface->endPoly = uvVtxEndPoly;
    iface->unk24 = func_DGEO_00640;
    cfg = func_80003B64(14);
    if (cfg == NULL) {
        D_DGEO_B00028 = 100;
    } else if (cfg->count != 0) {
        D_DGEO_B00028 = cfg->count;
    } else {
        D_DGEO_B00028 = 100;
    }
    gGeomVertexData[0] = func_80002F6C(D_DGEO_B00028 * sizeof(Vtx), 16);
    gGeomVertexData[1] = func_80002F6C(D_DGEO_B00028 * sizeof(Vtx), 16);
    uvMemSet(gGeomVertexData[0], 0, D_DGEO_B00028 * sizeof(Vtx));
    uvMemSet(gGeomVertexData[1], 0, D_DGEO_B00028 * sizeof(Vtx));
    gGeomVertexToggle = 0;
    gGeomVertexPtrs = gGeomVertexData[gGeomVertexToggle];
    gGeomVertexCount = 0;
    D_DGEO_B00016 = D_DGEO_B00018 = -1;
    D_DGEO_B0001C = 1.0f;
    D_DGEO_B00020 = 1.0f;
    D_DGEO_B00024 = 0;
    D_DGEO_B00030 = func_80003520('GEOM');
    D_DGEO_B0002C = func_80003520('CBCK');
    D_DGEO_B00034 = func_80003520('GMGR');
    D_DGEO_B0002C->add(D_DGEO_B00034->unk10(1), func_DGEO_00400, 0, 0);
}

void func_DGEO_0023C(void) {
    func_800031A8(gGeomVertexData[0]);
    func_800031A8(gGeomVertexData[1]);
    func_80003760('GEOM');
    func_80003760('CBCK');
    func_80003760('GMGR');
}

s16 uvVtx(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a) {
    if (gGeomVertexCount > D_DGEO_B00028) {
        return gGeomVertexCount;
    }
    gGeomVertexPtrs[gGeomVertexCount].v.ob[0] = x;
    gGeomVertexPtrs[gGeomVertexCount].v.ob[1] = y;
    gGeomVertexPtrs[gGeomVertexCount].v.ob[2] = z;
    gGeomVertexPtrs[gGeomVertexCount].v.tc[0] = s;
    gGeomVertexPtrs[gGeomVertexCount].v.tc[1] = t;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[0] = r;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[1] = g;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[2] = b;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[3] = a;
    gGeomVertexCount += 1;
    D_DGEO_B00016 = -1;
    return gGeomVertexCount - 1;
}

void uvVtxReset(u8 flip) {
    gGeomVertexCount = 0;
    if (flip) {
        gGeomVertexToggle ^= 1;
        gGeomVertexPtrs = gGeomVertexData[gGeomVertexToggle];
    }
}

void func_DGEO_00400(s32 arg0) {
    uvVtxReset(1);
}

void func_DGEO_00424(s32 first, s32 count) {
    D_DGEO_B00016 = first;
    D_DGEO_B00018 = first + count;
}

void uvVtxBeginPoly(void) {
    gGeomFirstPoly = gGeomVertexCount;
}

void uvBeginGrid(void) {
    gGeomFirstGrid = gGeomVertexCount;
}

void uvBeginTmesh(void) {
    gGeomFirstTmesh = gGeomVertexCount;
}

void uvEndTmesh(void) {
    GeomBlock blk;
    Gfx **gfx;
    s16 end;

    gfx = D_DGEO_B00034->getDl();
    end = gGeomVertexCount;
    if (D_DGEO_B00016 != -1) {
        gGeomFirstTmesh = D_DGEO_B00016;
        end = D_DGEO_B00018;
    }
    D_DGEO_B00030->endTmesh(end - gGeomFirstTmesh, &gGeomVertexPtrs[gGeomFirstTmesh], &blk, gfx);
}

void uvEndGrid(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
    GeomBlock blk;
    Gfx **gfx;
    s16 end;

    gfx = D_DGEO_B00034->getDl();
    end = gGeomVertexCount;
    if (D_DGEO_B00016 != -1) {
        gGeomFirstGrid = D_DGEO_B00016;
        end = D_DGEO_B00018;
    }
    D_DGEO_B00030->endGrid(arg0, arg1, arg2, arg3, end - gGeomFirstGrid, &gGeomVertexPtrs[gGeomFirstGrid], &blk, gfx);
}

void uvVtxEndPoly(void) {
    GeomBlock blk;
    Gfx **gfx;
    s16 end;

    gfx = D_DGEO_B00034->getDl();
    end = gGeomVertexCount;
    if (D_DGEO_B00016 != -1) {
        gGeomFirstPoly = D_DGEO_B00016;
        end = D_DGEO_B00018;
    }
    D_DGEO_B00030->endPoly(end - gGeomFirstPoly, &gGeomVertexPtrs[gGeomFirstPoly], &blk, gfx);
}

s16 func_DGEO_00640(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a) {
    if (gGeomVertexCount > D_DGEO_B00028) {
        return gGeomVertexCount;
    }
    gGeomVertexPtrs[gGeomVertexCount].v.ob[0] = x;
    gGeomVertexPtrs[gGeomVertexCount].v.ob[1] = y;
    gGeomVertexPtrs[gGeomVertexCount].v.ob[2] = z;
    gGeomVertexPtrs[gGeomVertexCount].v.tc[0] = s;
    gGeomVertexPtrs[gGeomVertexCount].v.tc[1] = t;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[0] = r;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[1] = g;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[2] = b;
    gGeomVertexPtrs[gGeomVertexCount].v.cn[3] = a;
    gGeomVertexCount += 1;
    D_DGEO_B00016 = -1;
    return gGeomVertexCount - 1;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_DGEO_D00000 = { 0x28, 0, func_DGEO_00000, 0 };

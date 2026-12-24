// uvgeom_rom.o: engine display-list geometry module (GEOM)
// func_GEOM_001F0, func_GEOM_00398, func_GEOM_00760 and func_GEOM_01518 are Pilotwings 64's
// uvEndTmesh, uvEndGridWide, uvEndGrid and uvVtxEndPoly (src/kernel/geometry.c, Pilotwings64Decomp,
// MIT; see docs/THIRD_PARTY.md), reworked to build into a caller's display list (or this module's
// own buffer) and to count the vertices and triangles they emit.
#include "common.h"

// display-list block header filled by func_GEOM_0019C
typedef struct {
    Vtx *vtx;       // 0x00 vertex base
    s32 unk4;       // 0x04
    Gfx *dl;        // 0x08 first command of the block
    s16 unkC;       // 0x0C
    s16 unkE;       // 0x0E
    s16 vtxCount;   // 0x10
    s16 triCount;   // 0x12
} GeomBlock;

// display buffer configuration returned by func_80003B64(7)
typedef struct {
    s32 size;
    Gfx *buf;
} GeomConfig;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    Gfx **(*getDl)(void);
    void *unk0C[30];
    s32 (*height)(void);
    s32 (*width)(void);
} GmgrInterface;

// interface table this module fills (COMM header size 0x18)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, Vtx *, GeomBlock *, Gfx **);
    void (*unk08)(s32, s32, s32, s32, s32, Vtx *, GeomBlock *, Gfx **);
    void (*unk0C)(f32, f32, f32, f32);
    void (*unk10)(s32, s32, s32, s32);
    void (*unk14)(s32, Vtx *, GeomBlock *, Gfx **);
} GeomInterface;

extern void func_800019A8(void *iface);
extern void *func_80002F6C(s32 size, s32 align);
extern void func_800031A8(void *ptr);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern GeomConfig *func_80003B64(s32 arg0);

static s32 D_GEOM_B00000;
static Gfx *D_GEOM_B00004;
static GmgrInterface *D_GEOM_B00008;
static Gfx *D_GEOM_B0000C;
static u16 D_GEOM_B00010;

void func_GEOM_00124(void);
void func_GEOM_00168(s32 own, Gfx **gfx);
s16 func_GEOM_0019C(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
void func_GEOM_001F0(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
void func_GEOM_00398(s16 arg0, s16 arg1, u8 arg2, u8 arg3, s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
void func_GEOM_00760(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);
void func_GEOM_00F40(f32 r, f32 g, f32 b, f32 a);
void func_GEOM_01270(s32 x0, s32 y0, s32 x1, s32 y1);
void func_GEOM_01518(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx);

void func_GEOM_00000(GeomInterface *iface) {
    GeomConfig *cfg;

    func_800019A8(iface);
    iface->unk14 = func_GEOM_01518;
    iface->unk00 = func_GEOM_00124;
    iface->unk04 = func_GEOM_001F0;
    iface->unk08 = func_GEOM_00760;
    iface->unk0C = func_GEOM_00F40;
    iface->unk10 = func_GEOM_01270;
    cfg = func_80003B64(7);
    if (cfg == NULL) {
        D_GEOM_B00000 = 1000;
        D_GEOM_B00004 = NULL;
    } else {
        if (cfg->size != 0) {
            D_GEOM_B00000 = cfg->size;
        } else {
            D_GEOM_B00000 = 1000;
        }
        D_GEOM_B00004 = cfg->buf;
    }
    if (D_GEOM_B00004 == NULL) {
        D_GEOM_B00004 = func_80002F6C(D_GEOM_B00000 * sizeof(Gfx), 16);
        D_GEOM_B00010 |= 1;
    }
    D_GEOM_B0000C = D_GEOM_B00004;
    D_GEOM_B00008 = func_80003520('GMGR');
}

void func_GEOM_00124(void) {
    func_80003760('GMGR');
    if (D_GEOM_B00010 & 1) {
        func_800031A8(D_GEOM_B00004);
    }
}

void func_GEOM_00168(s32 own, Gfx **gfx) {
    if (own == 0) {
        gSPEndDisplayList((*gfx)++);
        D_GEOM_B0000C = *gfx;
    }
}

s16 func_GEOM_0019C(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx) {
    s16 own;

    if (*gfx == NULL) {
        *gfx = D_GEOM_B0000C;
        own = 0;
    } else {
        own = 1;
    }
    blk->unk4 = 0x160FFF;
    blk->vtxCount = 0;
    blk->triCount = 0;
    blk->unkC = -1;
    blk->unkE = count;
    blk->vtx = vtx;
    blk->dl = *gfx;
    return own;
}

void func_GEOM_001F0(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx) {
    s32 pad;
    s16 flip;
    s16 own;
    s16 n;
    s16 i;
    Vtx *v;

    if (count < 3) {
        return;
    }
    flip = 0;
    own = func_GEOM_0019C(count, vtx, blk, gfx);
    v = blk->vtx;
    while (count >= 3) {
        if (count < 16) {
            n = count;
        } else {
            n = 16;
        }
        blk->vtxCount += n;
        gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(v), n, 0);
        n -= 2;
        count -= n;
        v += n;
        for (i = 0; i < n; i++) {
            blk->triCount++;
            if (flip) {
                gSP1Triangle((*gfx)++, i, i + 2, i + 1, 0);
            } else {
                gSP1Triangle((*gfx)++, i, i + 1, i + 2, 0);
            }
            flip ^= 1;
        }
    }
    func_GEOM_00168(own, gfx);
}

void func_GEOM_00398(s16 arg0, s16 arg1, u8 arg2, u8 arg3, s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx) {
    Vtx *var_s3;
    Vtx *var_s4;
    s32 var_t3;
    s32 temp_a3;
    s32 var_t4;
    s32 i;
    s32 j;
    Vtx *base;
    s32 pad;
    s32 var_t2;
    s32 var_t1;
    s32 own;

    var_t1 = 0;
    var_t2 = 0;
    var_t3 = 0;
    own = func_GEOM_0019C(count, vtx, blk, gfx);
    var_s4 = blk->vtx;
    base = var_s4;

    for (i = 0; i < (arg1 + arg3) - 1; i++) {
        var_t4 = 1;

        if (arg1 == i + 1) {
            var_s3 = base;
        } else {
            var_s3 = var_s4 + arg0;
        }
        for (j = 0; j < arg0 * 2; j++) {
            if (var_t4) {
                temp_a3 = var_t2;
                var_t2 = var_t1;
                var_t1 = var_t3 % 16;
                gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(var_s4 + j / 2), 1, var_t1);
                var_t3++;
                if (j >= 2) {
                    gSP1Triangle((*gfx)++, temp_a3, var_t2, var_t1, 0);
                }
            } else {
                temp_a3 = var_t2;
                var_t2 = var_t1;
                var_t1 = var_t3 % 16;
                gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(var_s3 + j / 2), 1, var_t1);
                var_t3++;
                if (j >= 2) {
                    gSP1Triangle((*gfx)++, temp_a3, var_t1, var_t2, 0);
                }
            }
            var_t4 ^= 1;
        }
        if (arg2) {
            temp_a3 = var_t2;
            var_t2 = var_t1;
            var_t1 = var_t3 % 16;
            gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(var_s4), 1, var_t1);
            var_t3++;
            gSP1Triangle((*gfx)++, temp_a3, var_t2, var_t1, 0);

            temp_a3 = var_t2;
            var_t2 = var_t1;
            var_t1 = var_t3 % 16;
            gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(var_s3), 1, var_t1);
            var_t3++;
            gSP1Triangle((*gfx)++, temp_a3, var_t1, var_t2, 0);
        }
        var_s4 += arg0;
    }
    func_GEOM_00168(own, gfx);
}


void func_GEOM_00760(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx) {
    s32 i;
    s32 j;
    s16 spC6;
    s16 spC7;
    s16 spC5;
    s16 spC4;
    s16 spC3;
    Vtx *spC0;
    Vtx *base;
    s16 spBC[2];
    s16 own;
    s32 pad;

    if (arg1 < arg0) {
        spC7 = arg1; spC6 = arg0; spC5 = arg3; spC4 = arg2;
    } else {
        spC7 = arg0; spC6 = arg1; spC5 = arg2; spC4 = arg3;
    }

    if (spC7 >= 9) {
        func_GEOM_00398(spC7, spC6, spC4, spC5, count, vtx, blk, gfx);
        return;
    }

    if (spC6 < 2) {
        return;
    }
    own = func_GEOM_0019C(count, vtx, blk, gfx);
    base = blk->vtx;
    spBC[0] = 0;
    spBC[1] = spC7;
    spC0 = base;

    gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(spC0), spC7, spBC[0]);

    spC0 += spC7;

    spC3 = 1;
    for (i = 1; i < spC6; i++) {
        gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(spC0), spC7, spBC[spC3]);

        if (spC3) {
            for (j = 0; j < spC7 - 1; j++) {
                gSP1Triangle((*gfx)++, j, j + spC7, j + spC7 + 1, 0);
                gSP1Triangle((*gfx)++, j, j + spC7 + 1, j + 1, 0);
            }

            if (spC5) {
                gSP1Triangle((*gfx)++, j, j + spC7, spC7, 0);
                gSP1Triangle((*gfx)++, j, spC7, 0, 0);
            }
        } else {
            for (j = 0; j < spC7 - 1; j++) {
                gSP1Triangle((*gfx)++, j + spC7, j, j + 1, 0);
                gSP1Triangle((*gfx)++, j + spC7, j + 1, j + spC7 + 1, 0);
            }
            if (spC5) {
                gSP1Triangle((*gfx)++, j + spC7, 0, spC7, 0);
                gSP1Triangle((*gfx)++, j + spC7, j, 0, 0);
            }
        }
        spC0 += spC7;
        spC3 ^= 1;
    }

    if (spC4) {
        gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(base), spC7, spBC[0]);

        for (j = 0; j < spC7 - 1; j++) {
            gSP1Triangle((*gfx)++, j + spC7, j, j + 1, 0);
            gSP1Triangle((*gfx)++, j + spC7, j + 1, j + spC7 + 1, 0);
        }

        if (spC5) {
            gSP1Triangle((*gfx)++, j + spC7, 0, spC7, 0);
            gSP1Triangle((*gfx)++, j + spC7, j, 0, 0);
        }
    }
    func_GEOM_00168(own, gfx);
}

void func_GEOM_00F40(f32 r, f32 g, f32 b, f32 a) {
    u8 r8;
    u8 g8;
    u8 b8;
    u8 a8;
    Gfx **gfx;

    r8 = r * 255.0f;
    g8 = g * 255.0f;
    b8 = b * 255.0f;
    a8 = a * 255.0f;
    gfx = D_GEOM_B00008->getDl();
    gDPPipeSync((*gfx)++);
    gDPSetPrimColor((*gfx)++, 0, 0, r8, g8, b8, a8);
    gDPSetFillColor((*gfx)++, (GPACK_RGBA5551(r8, g8, b8, a8) << 16) | GPACK_RGBA5551(r8, g8, b8, a8));
}

void func_GEOM_01270(s32 x0, s32 y0, s32 x1, s32 y1) {
    Gfx **gfx;

    gfx = D_GEOM_B00008->getDl();
    y1 = D_GEOM_B00008->height() - y1 - 1;
    y0 = D_GEOM_B00008->height() - y0 - 1;
    if (x0 < 0) {
        x0 = 0;
    } else if (x0 >= D_GEOM_B00008->width()) {
        x0 = D_GEOM_B00008->width() - 1;
    }
    if (x1 < 0) {
        x1 = 0;
    } else if (x1 >= D_GEOM_B00008->width()) {
        x1 = D_GEOM_B00008->width() - 1;
    }
    if (y1 < 0) {
        y1 = 0;
    } else if (y1 >= D_GEOM_B00008->height()) {
        y1 = D_GEOM_B00008->height() - 1;
    }
    if (y0 < 0) {
        y0 = 0;
    } else if (y0 >= D_GEOM_B00008->height()) {
        y0 = D_GEOM_B00008->height() - 1;
    }
    gDPPipeSync((*gfx)++);
    gDPSetCycleType((*gfx)++, G_CYC_FILL);
    gDPSetRenderMode((*gfx)++, G_RM_PASS, G_RM_NOOP2);
    gDPPipeSync((*gfx)++);
    gDPFillRectangle((*gfx)++, x0, y1, x1, y0);
    gDPPipeSync((*gfx)++);
    gDPSetCycleType((*gfx)++, G_CYC_2CYCLE);
}

void func_GEOM_01518(s32 count, Vtx *vtx, GeomBlock *blk, Gfx **gfx) {
    s16 pad0;
    s16 own;
    s32 pad1;
    s16 first;
    s16 n;
    s16 ntri;
    s16 i;
    Vtx *v;

    first = 1;
    if (count < 3) {
        return;
    }
    own = func_GEOM_0019C(count, vtx, blk, gfx);
    v = blk->vtx;
    while (count > 0) {
        if (first) {
            if (count < 16) {
                n = count;
            } else {
                n = 16;
            }
            gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(v), n, 0);
            ntri = n - 2;
            first = 0;
        } else {
            if (count >= 15) {
                n = 15;
                gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(v), 14, 1);
                gSP1Triangle((*gfx)++, 0, 15, 1, 0);
                gSPVertex((*gfx)++, (u32)v + 0x80000000 + 14 * sizeof(Vtx), 1, 15);
            } else {
                n = count;
                gSPVertex((*gfx)++, OS_K0_TO_PHYSICAL(v), n, 1);
                gSP1Triangle((*gfx)++, 0, 15, 1, 0);
            }
            ntri = n - 1;
        }
        v += n;
        count -= n;
        for (i = 0; i < ntri; i++) {
            gSP1Triangle((*gfx)++, 0, i + 1, i + 2, 0);
        }
    }
    func_GEOM_00168(own, gfx);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_GEOM_D00000 = { 0x18, 0, func_GEOM_00000, 0 };

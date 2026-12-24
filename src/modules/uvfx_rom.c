// uvfx_rom.o: engine effects module (FXFX): a pool of ten textured billboard effects, their
// properties and the per-channel draw callbacks. Beetle's version of Pilotwings 64's
// src/kernel/fx.c (uvFxProps keeps its name; Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md),
// rewritten around the DGEO, TSEQ and TERR modules. func_FXFX_00E90 is still assembly: its C
// draft is two words off.
#include "common.h"
#include "macros.h"
#include "compiler/ido/stdarg.h"

typedef f32 Mtx4F[4][4];

// effect record (0x94 bytes)
typedef struct {
    /* 0x00 */ u8 type;       // 2 billboard facing the camera, 3 camera-aligned
    /* 0x01 */ u8 kind;       // 0xFF: none
    /* 0x02 */ u16 seqId;     // texture sequence, 0xFF: none
    /* 0x04 */ f32 lifetime;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 age;
    /* 0x14 */ f32 scaleX;
    /* 0x18 */ f32 scaleY;
    /* 0x1C */ f32 scaleZ;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 sizeX;
    /* 0x28 */ f32 sizeY;
    /* 0x2C */ f32 sizeZ;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 alpha;
    /* 0x40 */ u16 textureId; // 0xFFF: none
    /* 0x42 */ u8 colorR;
    /* 0x43 */ u8 colorG;
    /* 0x44 */ u8 colorB;
    /* 0x45 */ u8 colorA;
    /* 0x48 */ Mtx4F mtx;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ s16 vtxIndex;  // first cached vertex plus one
    /* 0x8E */ u8 active;
    /* 0x8F */ u8 updated;
    /* 0x90 */ s32 unk90;
} FxEntry; // size = 0x94

// the parts of a UVTX texture this module reads
typedef struct {
    u8 pad0[0x1C];
    u16 width;
    u16 height;
} FxTexture;

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x8];
    void (*camera)(Mtx4F dst, Mtx4F src);
    void (*copy)(Mtx4F dst, Mtx4F src);
    void (*copyXYZ)(Mtx4F dst, Mtx4F src);
    u8 pad14[0x1C - 0x14];
    void (*setIdentity)(Mtx4F m);
    u8 pad20[0x68 - 0x20];
    void (*viewLoad)(Mtx4F m, s32 flags);
    u8 pad6C[0x70 - 0x6C];
    void (*viewPop)(void);
} FmtxInterface;

// interface table of the math module (tag MATH)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x10];
    s32 (*unk10)(s32);
    u8 pad14[0x34 - 0x14];
    f32 (*getFrameTime)(void);
} GfxManagerInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0xC];
    void (*setState)(s32 state);
    void (*setMode)(s32 mode);
    void (*setTexture)(s32 id);
    u8 pad18[0x50 - 0x18];
    void (*push)(void);
    void (*pop)(void);
} StateInterface;

// interface table of the dynamic geometry module (tag DGEO)
typedef struct {
    void (*unk00)(void);
    s32 (*vertex)(s32 x, s32 y, s32 z, u16 s, u16 t, s32 r, s32 g, s32 b, s32 a);
    void (*redraw)(s32 index, s32 count);
    void (*begin)(void);
    u8 pad10[0x20 - 0x10];
    void (*end)(void);
} DgeoInterface;

// interface table of the texture sequence module (tag TSEQ)
typedef struct {
    u8 pad0[0x14];
    u16 (*getTexture)(s32 seqId);
} TseqInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*add)(s32 chan, void (*func)(s32), s32 arg, s32 priority);
} CallbackInterface;

// interface table of the channel module (tag CHAN)
typedef struct {
    void (*unk00)(void);
    void (*getProps)(s32 chan, ...);
    u8 pad8[0x2C - 0x8];
    s32 (*isVisible)(s32 chan, f32 x, f32 y, f32 z, f32 radius);
} ChanInterface;

// interface table of the terrain module (tag TERR)
typedef struct {
    u8 pad0[0xAC];
    void (*addSorted)(s32 chan, s32 arg1, f32 x, f32 y, void (*func)(s32, FxEntry*), FxEntry* fx, f32 dist);
} TerrInterface;

// interface table the loader allocates in front of this module (COMM header size 0x1C)
typedef struct {
    void* unk00;
    void* unk04;
    void* unk08;
    void* unk0C;
    void* unk10;
    void* unk14;
    void* unk18;
} FxInterface;

extern void func_800019A8(void* iface);
extern void* func_80001724(s32 tag, s32 index);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern void uvMemSet(void* dst, s32 value, s32 size);

static FxEntry D_FXFX_B00000[10];
static u8 D_FXFX_B005C8;
static FmtxInterface* D_FXFX_B005CC;
static void* D_FXFX_B005D0; // IMTX
static MathInterface* D_FXFX_B005D4;
static GfxManagerInterface* D_FXFX_B005D8;
static StateInterface* D_FXFX_B005DC;
static DgeoInterface* D_FXFX_B005E0;
static TseqInterface* D_FXFX_B005E4;
static CallbackInterface* D_FXFX_B005E8;
static ChanInterface* D_FXFX_B005EC;
static void* D_FXFX_B005F0; // ISCT
static TerrInterface* D_FXFX_B005F4;

void func_FXFX_001CC(s32 chan);
void func_FXFX_00224(void);
void func_FXFX_002C0(s32 arg0);
u8 func_FXFX_0033C(s32 id);
void func_FXFX_0037C(s32 id, Mtx4F mtx);
void uvFxProps(s32 id, ...);
s32 func_FXFX_006C8(s32 id, s32 kind);
void func_FXFX_00838(u16 id);
void func_FXFX_00C90(s32 chan);
void func_FXFX_00E90(s32 chan, FxEntry* fx);
s32 func_FXFX_0104C(s32 arg0);

void func_FXFX_00000(FxInterface* iface) {
    s32 i;

    func_800019A8(iface);
    iface->unk14 = func_FXFX_006C8;
    iface->unk00 = func_FXFX_00224;
    iface->unk18 = func_FXFX_0104C;
    iface->unk04 = func_FXFX_001CC;
    iface->unk08 = func_FXFX_0033C;
    iface->unk0C = func_FXFX_0037C;
    iface->unk10 = uvFxProps;
    // IDO's assembler breaks scheduling ties by source line: the GMGR lookup carries the line of
    // the fourth table store (the recipe of uvcolor_rom.c and uvfmtx_rom.c; lines 173-175 and 177
    // leave one to three words out of place)
#line 177
    D_FXFX_B005D8 = func_80003520('GMGR');
#line 187
    D_FXFX_B005DC = func_80003520('STAT');
    D_FXFX_B005E8 = func_80003520('CBCK');
    D_FXFX_B005EC = func_80003520('CHAN');
    D_FXFX_B005CC = func_80003520('FMTX');
    D_FXFX_B005D0 = func_80003520('IMTX');
    D_FXFX_B005D4 = func_80003520('MATH');
    D_FXFX_B005E0 = func_80003520('DGEO');
    D_FXFX_B005F0 = func_80003520('ISCT');
    D_FXFX_B005E4 = func_80003520('TSEQ');
    D_FXFX_B005F4 = func_80003520('TERR');
    // clang-format off: the loop body shares the for line (as1 orders the unrolled stores by line)
    for (i = 0; i < ARRAY_COUNT(D_FXFX_B00000); i++) { D_FXFX_B00000[i].active = FALSE; }
    // clang-format on
    D_FXFX_B005E8->add(D_FXFX_B005D8->unk10(1), func_FXFX_002C0, 0, 0);
    D_FXFX_B005C8 = 0;
}

void func_FXFX_001CC(s32 chan) {
    s32 id;

    D_FXFX_B005EC->getProps(chan, 6, &id, 0);
    D_FXFX_B005E8->add(id, func_FXFX_00C90, 0, 0x41);
}

void func_FXFX_00224(void) {
    func_80003760('GMGR');
    func_80003760('STAT');
    func_80003760('CBCK');
    func_80003760('CHAN');
    func_80003760('FMTX');
    func_80003760('IMTX');
    func_80003760('MATH');
    func_80003760('DGEO');
    func_80003760('ISCT');
    func_80003760('TSEQ');
    func_80003760('TERR');
}

void func_FXFX_002C0(s32 arg0) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(D_FXFX_B00000); i++) {
        D_FXFX_B00000[i].updated = FALSE;
        D_FXFX_B00000[i].unk88 = 0;
        D_FXFX_B00000[i].vtxIndex = 0;
    }
}

u8 func_FXFX_0033C(s32 id) {
    if (D_FXFX_B00000[id].active) {
        return D_FXFX_B00000[id].kind;
    }
    return 0xFF;
}

void func_FXFX_0037C(s32 id, Mtx4F mtx) {
    if (id != 0xFF) {
        D_FXFX_B005CC->copy(D_FXFX_B00000[id].mtx, mtx);
    }
}

void uvFxProps(s32 id, ...) {
    f32 max;
    f32 radius;
    s16 property;
    FxEntry* fx;
    va_list args;

    if (id == 0xFF) {
        return;
    }
    fx = &D_FXFX_B00000[id];
    va_start(args, id);
    while (TRUE) {
        property = va_arg(args, s32);
        switch (property) {
            case 0:
                return;
            case 1:
                fx->lifetime = va_arg(args, f64);
                break;
            case 7:
                fx->alpha = va_arg(args, f64);
                break;
            case 8:
                fx->textureId = va_arg(args, s32);
                if (fx->textureId != 0xFFF) {
                    if (func_80001724('UVTX', fx->textureId) == NULL) {
                        fx->textureId = 0xFFF;
                    }
                }
                break;
            case 3:
                fx->sizeX = va_arg(args, f64);
                fx->scaleX = fx->sizeX * 0.005f;
                fx->sizeY = va_arg(args, f64);
                fx->scaleY = fx->sizeY * 0.005f;
                fx->sizeZ = va_arg(args, f64);
                fx->scaleZ = fx->sizeZ * 0.005f;
                max = (fx->sizeY < fx->sizeX) ? fx->sizeX : fx->sizeY;
                radius = (max < fx->sizeZ) ? fx->sizeZ : max;
                fx->radius = radius;
                break;
            case 11:
                fx->active = va_arg(args, s32);
                break;
            case 21:
                D_FXFX_B005C8 = va_arg(args, s32);
                break;
            default:
                return;
        }
    }
}

s32 func_FXFX_006C8(s32 id, s32 kind) {
    FxEntry* fx;

    if (id == 0xFF) {
        return FALSE;
    }
    fx = &D_FXFX_B00000[id];
    uvMemSet(fx, 0, sizeof(FxEntry));
    fx->kind = kind;
    if (kind == 0xFF) {
        return TRUE;
    }
    fx->colorR = 0xFF;
    fx->colorG = 0xFF;
    fx->colorB = 0xFF;
    fx->colorA = 0xFF;
    fx->seqId = 0xFF;
    fx->textureId = 0xFFF;
    fx->active = TRUE;
    fx->lifetime = 1.0f;
    fx->sizeX = 1.0f;
    fx->sizeY = 1.0f;
    fx->sizeZ = 1.0f;
    fx->unk30 = 1.0f;
    fx->unk34 = 1.0f;
    fx->unk38 = 1.0f;
    fx->unkC = 1.0f;
    fx->alpha = 1.0f;
    fx->scaleX = 0.005f;
    fx->scaleY = 0.005f;
    fx->scaleZ = 0.005f;
    fx->radius = 0.5f;
    D_FXFX_B005CC->setIdentity(fx->mtx);
    switch (kind) {
        case 6:
            fx->type = 2;
            fx->lifetime = 1e20f;
            break;
        case 7:
            fx->type = 3;
            fx->lifetime = 1e20f;
            break;
        default:
            return FALSE;
    }
    return TRUE;
}

void func_FXFX_00838(u16 id) {
    FxEntry* fx;
    Mtx4F mtx;
    FxTexture* tex;
    u16 texId;
    u16 unused; // two frame bytes the ROM reserves
    u8 alpha;
    u16 st[8];
    Mtx4F view;

    fx = &D_FXFX_B00000[id];
    if (fx->seqId != 0xFF) {
        texId = D_FXFX_B005E4->getTexture(fx->seqId);
    } else if (fx->textureId != 0xFFF) {
        texId = fx->textureId;
    } else {
        texId = 0xFFF;
    }
    if (texId != 0xFFF) {
        tex = func_80001724('UVTX', texId);
        if (tex == NULL) {
            return;
        }
        D_FXFX_B005DC->setTexture(texId);
        st[0] = 0;
        st[1] = 0;
        st[2] = tex->width << 5;
        st[3] = 0;
        st[4] = tex->width << 5;
        st[5] = tex->height << 5;
        st[6] = 0;
        st[7] = tex->height << 5;
    } else {
        D_FXFX_B005DC->setState(0xFFF);
        st[0] = 0;
        st[1] = 0;
        st[2] = 0;
        st[3] = 0;
        st[4] = 0;
        st[5] = 0;
        st[6] = 0;
        st[7] = 0;
    }
    D_FXFX_B005CC->copy(mtx, fx->mtx);
    mtx[0][0] *= fx->scaleX;
    mtx[0][1] *= fx->scaleX;
    mtx[0][2] *= fx->scaleX;
    mtx[2][0] *= fx->scaleZ;
    mtx[2][1] *= fx->scaleZ;
    mtx[2][2] *= fx->scaleZ;
    alpha = fx->alpha * fx->colorA;
    D_FXFX_B005CC->camera(view, mtx);
    D_FXFX_B005CC->viewLoad(view, 1);
    D_FXFX_B005E0->begin();
    if (fx->vtxIndex != 0) {
        D_FXFX_B005E0->redraw(fx->vtxIndex - 1, 4);
    } else {
        fx->vtxIndex = D_FXFX_B005E0->vertex(-100, 0, 0, st[0], st[1], fx->colorR, fx->colorG, fx->colorB, alpha) + 1;
        D_FXFX_B005E0->vertex(100, 0, 0, st[2], st[3], fx->colorR, fx->colorG, fx->colorB, alpha);
        D_FXFX_B005E0->vertex(100, 0, 200, st[4], st[5], fx->colorR, fx->colorG, fx->colorB, alpha);
        D_FXFX_B005E0->vertex(-100, 0, 200, st[6], st[7], fx->colorR, fx->colorG, fx->colorB, alpha);
    }
    D_FXFX_B005E0->end();
    D_FXFX_B005CC->viewPop();
}

void func_FXFX_00C90(s32 chan) {
    s32 i;
    FxEntry* fx;
    f32 frameTime;
    f32 dx;
    f32 dy;
    f32 dz;
    Mtx4F camera;

    D_FXFX_B005EC->getProps(chan, 3, camera, 0);
    for (i = 0; i < ARRAY_COUNT(D_FXFX_B00000); i++) {
        fx = &D_FXFX_B00000[i];
        if (!fx->active) {
            continue;
        }
        if (fx->kind == 0xFF) {
            continue;
        }
        if (!fx->updated && !D_FXFX_B005C8) {
            frameTime = D_FXFX_B005D8->getFrameTime();
            fx->updated = TRUE;
            if (frameTime != 0.0f) {
                fx->age += frameTime;
            }
            if (fx->lifetime <= fx->age) {
                fx->active = FALSE;
                continue;
            }
        }
        dx = fx->mtx[3][0] - camera[3][0];
        dy = fx->mtx[3][1] - camera[3][1];
        dz = fx->mtx[3][2] - camera[3][2];
        if (D_FXFX_B005EC->isVisible(chan, dx, dy, dz, fx->radius)) {
            D_FXFX_B005F4->addSorted(chan, 1, fx->mtx[3][0], fx->mtx[3][1], func_FXFX_00E90, fx, D_FXFX_B005D4->sqrtF(dx * dx + dy * dy + dz * dz));
        }
    }
}

// Pilotwings 64 _uvFxDraw: billboard orientation, statement order as in that template
void func_FXFX_00E90(s32 chan, FxEntry* fx) {
    f32 dx;
    f32 dy;
    f32 len;
    f32 inv;
    f32 unused1; // two frame words the ROM reserves
    f32 unused2;
    Mtx4F camera;

    D_FXFX_B005DC->push();
    D_FXFX_B005DC->setState(0x04E20FFF);
    D_FXFX_B005DC->setMode(0x9B1C0000);
    D_FXFX_B005EC->getProps(chan, 3, camera, 0);
    if (fx->type == 2) {
        dx = fx->mtx[3][0] - camera[3][0];
        dy = fx->mtx[3][1] - camera[3][1];
        len = D_FXFX_B005D4->sqrtF(dx * dx + dy * dy);
        if (len != 0.0f) {
            inv = 1.0f / len;
        } else {
            inv = 1.0f;
        }
        dx *= inv;
        dy *= inv;
        fx->mtx[0][2] = 0.0f;
        fx->mtx[1][2] = 0.0f;
        fx->mtx[2][0] = 0.0f;
        fx->mtx[2][1] = 0.0f;
        fx->mtx[0][1] = dx;
        fx->mtx[1][0] = dx;
        fx->mtx[2][2] = 1.0f;
        fx->mtx[1][1] = dy;
        fx->mtx[0][0] = -dy;
    } else if (fx->type == 3) {
        D_FXFX_B005CC->copyXYZ(fx->mtx, camera);
    }
    if ((fx->kind == 6) || (fx->kind == 7)) {
        func_FXFX_00838(fx - D_FXFX_B00000);
    }
    D_FXFX_B005DC->pop();
}

s32 func_FXFX_0104C(s32 arg0) {
    u16 i;

    for (i = 0; i < ARRAY_COUNT(D_FXFX_B00000); i++) {
        if (!D_FXFX_B00000[i].active) {
            return i;
        }
    }
    return 0xFF;
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(FxInterface*);
} D_FXFX_D00000 = { 0x1C, 0, func_FXFX_00000 };

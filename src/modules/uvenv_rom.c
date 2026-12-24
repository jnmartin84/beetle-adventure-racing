// uvenv_rom.o: engine environment module (UENV): per-channel environments (clear colour, fog,
// fog table), the environment draw callback and the fog-table post pass. uvEnvProps,
// uvEnvGetProps, uvEnvFunc and _uvEnvDraw are Pilotwings 64's src/kernel/env.c functions of
// those names grown by Beetle's properties (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md).
// The entry's lookup is pinned with absolute #line numbers: keep the line count above it
// unchanged.
#include "common.h"
#include "macros.h"
#include "compiler/ido/stdarg.h"

typedef f32 Mtx4F[4][4];

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} Vec3F;

// axis-aligned box: minimum x, y, z then maximum x, y, z
typedef struct {
    f32 unk0;
    f32 unk4;
    f32 unk8;
    f32 unkC;
    f32 unk10;
    f32 unk14;
} ModelBox;

// graphics state of a model part (0x18 bytes)
typedef struct {
    s32 unk0;
    s32 state;
    Gfx* dlist;
    u8 padC[0x18 - 0xC];
} ModelState;

typedef struct {
    ModelState* stateTable;
    u8 stateCount;
    u8 unk5;
    u8 unk6;
    ModelBox box;
    u8 pad20[0x2C - 0x20];
} ModelPart; // size = 0x2C

typedef struct {
    ModelPart* partTable;
    f32 radius;
    u8 partCount;
} ModelLOD; // size = 0xC

typedef struct {
    ModelLOD* lodTable;
    u8 lodCount;
    u8 unk5;
    Mtx4F* mtxTable;
    f32 unkC;
    f32 unk10;
} ModelUVMD;

// model of an environment (Pilotwings 64 uvEnvModel)
typedef struct {
    u16 modelId;
    u8 flag;
    u8 pad3;
} EnvModel;

// Pilotwings 64 ParsedUVEN, grown
typedef struct {
    /* 0x00 */ u8 screenR;
    /* 0x01 */ u8 screenG;
    /* 0x02 */ u8 screenB;
    /* 0x03 */ u8 fogR;
    /* 0x04 */ u8 fogG;
    /* 0x05 */ u8 fogB;
    /* 0x06 */ u8 unk6;
    /* 0x07 */ u8 unk7;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 unk9;
    /* 0x0A */ u8 unkA;
    /* 0x0B */ u8 unkB;
    /* 0x0C */ u8 unkC;
    /* 0x0D */ u8 unkD;
    /* 0x0E */ u8 unkE;
    /* 0x0F */ u8 unkF;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 unk11;
    /* 0x12 */ u8 pad12[0x1C - 0x12];
    /* 0x1C */ u8 fogEnabled;
    /* 0x1D */ u8 fogTableEnabled;
    /* 0x1E */ u8 pad1E[0x2E - 0x1E];
    /* 0x2E */ u8 clearEnabled;
    /* 0x30 */ EnvModel* modelTable;
    /* 0x34 */ u8 modelCount;
    /* 0x38 */ void (*callback)(void);
    /* 0x3C */ f32 fogMin;
    /* 0x40 */ f32 fogMax;
    /* 0x44 */ u16* fogTable;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 unk54;
    /* 0x58 */ u8 unk58;
    /* 0x5C */ void (*preCallback)(void);
} ParsedUVEN; // size = 0x60

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x8];
    void (*camera)(Mtx4F dst, Mtx4F src);
    u8 padC[0x1C - 0xC];
    void (*setIdentity)(Mtx4F m);
    u8 pad20[0x50 - 0x20];
    void (*setFrustrum)(Mtx4F m, f32 left, f32 right, f32 top, f32 bottom, f32 near, f32 far);
    u8 pad54[0x68 - 0x54];
    void (*viewLoad)(Mtx4F m, s32 flags);
    u8 pad6C[0x70 - 0x6C];
    void (*viewPop)(void);
    void (*projPush)(Mtx4F m);
} FmtxInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0x38];
    void (*draw)(ModelState* state);
    u8 pad3C[0x44 - 0x3C];
    void (*setFog)(f32 min, f32 max);
    u8 pad48[0x58 - 0x48];
    void (*unk58)(void);
    u8 pad5C[0x6C - 0x5C];
    void (*unk6C)(void);
} StateInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x8];
    Gfx** (*getDisplayList)(void);
    u8 padC[0x50 - 0xC];
    void (*clear)(s32 r, s32 g, s32 b);
    u8 pad54[0x68 - 0x54];
    u16* (*getDepthBuffer)(void);
    u8 pad6C[0x84 - 0x6C];
    s32 (*getHeight)(void);
    s32 (*getWidth)(void);
} GfxManagerInterface;

// interface table of the channel module (tag CHAN)
typedef struct {
    void (*unk00)(void);
    void (*getProps)(s32 chan, ...);
} ChanInterface;

// interface table of the callback module (tag CBCK)
typedef struct {
    u8 pad0[0x10];
    void (*add)(s32 chan, void (*func)(s32), s32 arg, s32 priority);
} CallbackInterface;

// interface table of the model module (tag MODL)
typedef struct {
    u8 pad0[0x1C];
    u8 (*getLodIndex)(ModelUVMD* uvmd, f32 dist2);
} ModelInterface;

// interface table the loader allocates in front of this module (COMM header size 0x30)
typedef struct {
    void* unk00;
    void* unk04;
    void* unk08;
    void* unk0C;
    void* unk10;
    void* unk14;
    void* unk18;
    void* unk1C;
    void* unk20;
    void* unk24;
    s32* unk28;
    s32* unk2C;
} EnvInterface;

extern void func_800019A8(void* iface);
extern void* func_800019B8(s32 tag, s32 index);
extern void* func_80001724(s32 tag, s32 index);
extern void func_800026B0(void* dst, void* src, u32 nbytes); // Pilotwings 64 _uvMediaCopy
extern void* func_80002F6C(s32 size, s32 align);            // Pilotwings 64 _uvMemAlloc
extern void func_800031A8(void* ptr);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern void* _uvMemAllocAlign8(s32 size);

static s32 D_UENV_B00000;
static s32 D_UENV_B00004;
static s32* D_UENV_B00008;
static s32 D_UENV_B0000C;
static FmtxInterface* D_UENV_B00010;
static StateInterface* D_UENV_B00014;
static GfxManagerInterface* D_UENV_B00018;
static ChanInterface* D_UENV_B0001C;
static CallbackInterface* D_UENV_B00020;
static ModelInterface* D_UENV_B00024;

void func_UENV_001B4(void);
void func_UENV_00220(f32 fogMin, f32 fogMax, u16* table, ParsedUVEN* uven);
void uvEnvProps(s32 envId, ...);
void uvEnvGetProps(s32 envId, ...);
void uvEnvFunc(s32 envId, s32 which, void (*callback)(void));
void func_UENV_01FE0(s32 chan);
void func_UENV_0205C(s32 chan);
void _uvEnvDraw(s32 chan);
void func_UENV_02DD8(s32 chan, s32 envId);
void func_UENV_02E68(s32 dstId, s32 srcId);
void func_UENV_02F00(s32 dstId, s32 aId, s32 bId, f32 t);
s32 func_UENV_03AFC(s32 chan);

void func_UENV_00000(EnvInterface* iface) {
    s32 i;

    func_800019A8(iface);
    iface->unk00 = func_UENV_001B4;
    iface->unk04 = func_UENV_00220;
    iface->unk08 = uvEnvProps;
    iface->unk0C = uvEnvGetProps;
    iface->unk10 = uvEnvFunc;
    iface->unk14 = func_UENV_01FE0;
    iface->unk18 = func_UENV_02DD8;
    iface->unk1C = func_UENV_02E68;
    iface->unk20 = func_UENV_02F00;
    iface->unk24 = func_UENV_03AFC;
    iface->unk28 = &D_UENV_B00000;
    iface->unk2C = &D_UENV_B00004;
    // IDO's assembler breaks scheduling ties by source line: the FMTX lookup carries the line of
    // the first table store (the recipe of uvcolor_rom.c and uvfmtx_rom.c)
#line 219
    D_UENV_B00010 = func_80003520('FMTX');
#line 236
    D_UENV_B00014 = func_80003520('STAT');
    D_UENV_B00018 = func_80003520('GMGR');
    D_UENV_B0001C = func_80003520('CHAN');
    D_UENV_B00020 = func_80003520('CBCK');
    D_UENV_B00024 = func_80003520('MODL');
    D_UENV_B0001C->getProps(0, 13, &D_UENV_B0000C, 0);
    D_UENV_B00008 = _uvMemAllocAlign8(D_UENV_B0000C * 4);
    for (i = 0; i < D_UENV_B0000C; i++) {
        D_UENV_B00008[i] = 0xFFFF;
    }
}

void func_UENV_001B4(void) {
    func_800031A8(D_UENV_B00008);
    func_80003760('FMTX');
    func_80003760('STAT');
    func_80003760('GMGR');
    func_80003760('CHAN');
    func_80003760('CBCK');
    func_80003760('MODL');
}

// builds the fog colour table: transparent up to fogMin, a ramp to the end of the table
void func_UENV_00220(f32 fogMin, f32 fogMax, u16* table, ParsedUVEN* uven) {
    f32 end;
    s32 i;
    s32 start;
    f32 range;
    f32 f;
    s32 c;

    end = 1.0f;
    for (i = 0; i < uven->modelCount; i++) {
        if (uven->modelTable[i].flag & 2) {
            end = 0.0f;
        }
    }
    start = fogMin * 248.0f;
    range = 248 - start;
    if (range == 0.0f) {
        range = 1000000.0f;
    }
    for (i = 0; i < 256; i++) {
        if (i < start) {
            f = 0.0f;
        } else if (i < 249) {
            f = (i - start) / range;
        } else {
            f = end;
        }
        c = f * fogMax * 255.0f;
        table[i] = (c << 8) | c;
    }
}

void uvEnvProps(s32 envId, ...) {
    ParsedUVEN* uven;
    va_list args;
    s32 property;
    f32 fogMin;
    f32 fogMax;

    uven = func_80001724('UVEN', envId);
    if (uven == NULL) {
        return;
    }
    va_start(args, envId);
    while (TRUE) {
        property = va_arg(args, s32);
        switch (property) {
            case 0:
                return;
            case 2:
                fogMin = va_arg(args, f64);
                fogMax = va_arg(args, f64);
                if ((fogMin > 1.0f) || (fogMin < 0.0f)) {
                } else {
                    D_UENV_B00014->setFog(fogMin, fogMax);
                    if ((fogMin == 0.0f) || (fogMin == 1.0f)) {
                        uven->fogEnabled = FALSE;
                    } else {
                        uven->fogEnabled = TRUE;
                        uven->fogTableEnabled = FALSE;
                        uven->fogMin = fogMin;
                        uven->fogMax = fogMax;
                    }
                }
                break;
            case 3:
                fogMin = va_arg(args, f64);
                fogMax = va_arg(args, f64);
                if ((fogMin > 1.0f) || (fogMin < 0.0f)) {
                } else if ((fogMin != 0.0f) && (fogMin != 1.0f)) {
                    uven->fogMin = fogMin;
                    uven->fogMax = fogMax;
                    uven->fogTableEnabled = TRUE;
                    uven->fogEnabled = FALSE;
                    if (uven->fogTable == NULL) {
                        uven->fogTable = func_80002F6C(0x200, 8);
                    }
                    func_UENV_00220(fogMin, fogMax, uven->fogTable, uven);
                } else {
                    uven->fogTableEnabled = FALSE;
                }
                break;
            case 5:
                uven->unkC = va_arg(args, f64) * 255.0;
                uven->unkD = va_arg(args, f64) * 255.0;
                uven->unkE = va_arg(args, f64) * 255.0;
                break;
            case 1:
                uven->fogR = va_arg(args, f64) * 255.0;
                uven->fogG = va_arg(args, f64) * 255.0;
                uven->fogB = va_arg(args, f64) * 255.0;
                break;
            case 4:
                uven->unkF = va_arg(args, f64) * 255.0;
                uven->unk10 = va_arg(args, f64) * 255.0;
                uven->unk11 = va_arg(args, f64) * 255.0;
                break;
            case 8:
                uven->unk6 = va_arg(args, f64) * 255.0;
                uven->unk7 = va_arg(args, f64) * 255.0;
                uven->unk8 = va_arg(args, f64) * 255.0;
                break;
            case 9:
                uven->unk9 = va_arg(args, f64) * 255.0;
                uven->unkA = va_arg(args, f64) * 255.0;
                uven->unkB = va_arg(args, f64) * 255.0;
                break;
            case 6:
                uven->unk4C = (u8)(va_arg(args, f64) * 255.0);
                uven->unk50 = (u8)(va_arg(args, f64) * 255.0);
                uven->unk54 = (u8)(va_arg(args, f64) * 255.0);
                break;
            case 10:
                uven->screenR = va_arg(args, f64) * 255.0;
                uven->screenG = va_arg(args, f64) * 255.0;
                uven->screenB = va_arg(args, f64) * 255.0;
                break;
            case 7:
                uven->unk48 = va_arg(args, f64);
                break;
            case 12:
                uven->unk58 = va_arg(args, s32);
                break;
            case 13:
                uven->clearEnabled = va_arg(args, s32);
                break;
        }
    }
}

void uvEnvGetProps(s32 envId, ...) {
    f32 fogMin;
    f32 fogMax;
    s32 property;
    ParsedUVEN* uven;
    va_list args;
    s32* list;
    s32 i;

    uven = func_80001724('UVEN', envId);
    va_start(args, envId);
    if (uven == NULL) {
        *(s32*)NULL = 0;
        return;
    }
    while (TRUE) {
        property = va_arg(args, s32);
        switch (property) {
            case 0:
                return;
            case 2:
                if (uven->fogEnabled) {
                    fogMin = uven->fogMin;
                    fogMax = uven->fogMax;
                } else {
                    fogMin = 0.0f;
                    fogMax = 0.0f;
                }
                *va_arg(args, f32*) = fogMin;
                *va_arg(args, f32*) = fogMax;
                break;
            case 3:
                if (uven->fogTableEnabled) {
                    fogMin = uven->fogMin;
                    fogMax = uven->fogMax;
                } else {
                    fogMin = 0.0f;
                    fogMax = 0.0f;
                }
                *va_arg(args, f32*) = fogMin;
                *va_arg(args, f32*) = fogMax;
                break;
            case 11:
                *va_arg(args, s32*) = uven->modelCount;
                list = va_arg(args, s32*);
                for (i = 0; i < uven->modelCount; i++) {
                    list[i] = uven->modelTable[i].modelId;
                }
                break;
            case 1:
                *va_arg(args, f32*) = uven->fogR * 0.0039215684f;
                *va_arg(args, f32*) = uven->fogG * 0.0039215684f;
                *va_arg(args, f32*) = uven->fogB * 0.0039215684f;
                break;
            case 5:
                *va_arg(args, f32*) = uven->unkC * 0.0039215684f;
                *va_arg(args, f32*) = uven->unkD * 0.0039215684f;
                *va_arg(args, f32*) = uven->unkE * 0.0039215684f;
                break;
            case 4:
                *va_arg(args, f32*) = uven->unkF * 0.0039215684f;
                *va_arg(args, f32*) = uven->unk10 * 0.0039215684f;
                *va_arg(args, f32*) = uven->unk11 * 0.0039215684f;
                break;
            case 8:
                *va_arg(args, f32*) = uven->unk6 * 0.0039215684f;
                *va_arg(args, f32*) = uven->unk7 * 0.0039215684f;
                *va_arg(args, f32*) = uven->unk8 * 0.0039215684f;
                break;
            case 6:
                *va_arg(args, f32*) = uven->unk4C;
                *va_arg(args, f32*) = uven->unk50;
                *va_arg(args, f32*) = uven->unk54;
                break;
            case 9:
                *va_arg(args, f32*) = uven->unk9 * 0.0039215684f;
                *va_arg(args, f32*) = uven->unkA * 0.0039215684f;
                *va_arg(args, f32*) = uven->unkB * 0.0039215684f;
                break;
            case 10:
                *va_arg(args, f32*) = uven->screenR * 0.0039215684f;
                *va_arg(args, f32*) = uven->screenG * 0.0039215684f;
                *va_arg(args, f32*) = uven->screenB * 0.0039215684f;
                break;
            case 7:
                *va_arg(args, f32*) = uven->unk48;
                break;
            case 12:
                *va_arg(args, s32*) = uven->unk58;
                break;
            case 14:
                *va_arg(args, s32*) = uven->unk58;
                break;
        }
    }
}

void uvEnvFunc(s32 envId, s32 which, void (*callback)(void)) {
    ParsedUVEN* uven;

    uven = func_80001724('UVEN', envId);
    if (uven == NULL) {
        return;
    }
    switch (which) {
        case 0:
            uven->callback = callback;
            break;
        case 1:
            uven->preCallback = callback;
            break;
    }
}

void func_UENV_01FE0(s32 chan) {
    s32 id;

    D_UENV_B0001C->getProps(chan, 6, &id, 0);
    D_UENV_B00020->add(id, _uvEnvDraw, 0, 0x14);
    D_UENV_B00020->add(id, func_UENV_0205C, 0, 0x57);
}

// draws the depth buffer through the fog table (the fog-table post pass)
void func_UENV_0205C(s32 chan) {
    s32 envId;
    ParsedUVEN* uven;
    u16* zbuf;
    Gfx** gdl;
    s32 height;
    s32 width;
    s32 i;

    gdl = D_UENV_B00018->getDisplayList();
    envId = D_UENV_B00008[chan];
    if (D_UENV_B00000 != 0) {
        return;
    }
    height = D_UENV_B00018->getHeight();
    width = D_UENV_B00018->getWidth();
    if (envId == 0xFFFF) {
        return;
    }
    uven = func_80001724('UVEN', envId);
    if (uven == NULL) {
        return;
    }
    if (!uven->fogTableEnabled) {
        return;
    }
    zbuf = D_UENV_B00018->getDepthBuffer();
    D_UENV_B00014->unk6C();
    gSPTexture((*gdl)++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE + 1, G_ON);
    gDPSetTextureLOD((*gdl)++, G_TL_TILE);
    gDPSetTextureFilter((*gdl)++, G_TF_POINT);
    gDPSetTextureDetail((*gdl)++, G_TD_CLAMP);
    gDPSetTexturePersp((*gdl)++, G_TP_NONE);
    gDPSetTileSize((*gdl)++, 1, 0, 0, (320 - 1) << G_TEXTURE_IMAGE_FRAC, (3 - 1) << G_TEXTURE_IMAGE_FRAC);
    gDPSetTile((*gdl)++, G_IM_FMT_IA, G_IM_SIZ_16b, 80, 0, 1, 0, G_TX_NOMIRROR | G_TX_CLAMP, 2, G_TX_NOLOD,
               G_TX_NOMIRROR | G_TX_CLAMP, 9, G_TX_NOLOD);
    gDPSetCycleType((*gdl)++, G_CYC_2CYCLE);
    gDPLoadTLUT_pal256((*gdl)++, (u32)uven->fogTable - 0x80000000);
    gDPSetTextureLUT((*gdl)++, G_TT_IA16);
    gDPSetFogColor((*gdl)++, uven->fogR, uven->fogG, uven->fogB, 0xFF);
    gDPSetRenderMode((*gdl)++, 0x3C184348 & 0xFFFF0000, 0x3C184348 & 0xFFFF);
    gDPSetCombineLERP((*gdl)++, 0, 0, 0, 0, 0, 0, 0, TEXEL0, 0, 0, 0, COMBINED, 0, 0, 0, COMBINED);
    gDPSetColorDither((*gdl)++, G_CD_NOISE);
    gDPSetAlphaDither((*gdl)++, G_AD_NOISE);
    gDPSetTile((*gdl)++, G_IM_FMT_CI, G_IM_SIZ_16b, 0, 0, G_TX_LOADTILE, 0, G_TX_NOMIRROR | G_TX_CLAMP, 2, G_TX_NOLOD,
               G_TX_NOMIRROR | G_TX_CLAMP, 9, G_TX_NOLOD);
    zbuf = &zbuf[width * height];
    for (i = 0; i <= height - 3; i += 3) {
        gDPSetTextureImage((*gdl)++, G_IM_FMT_CI, G_IM_SIZ_16b, 1, (u8*)zbuf - width * 2 * (i + 3));
        gDPLoadBlock((*gdl)++, G_TX_LOADTILE, 0, 0, 320 * 3 - 1, CALC_DXT(320, G_IM_SIZ_16b_BYTES));
        gSPTextureRectangle((*gdl)++, 0, (height - i - 3) << 2, (320 - 1) << 2, (height - i) << 2, 1, 0, 0, 1 << 10, 1 << 10);
    }
    gDPSetTextureLUT((*gdl)++, G_TT_NONE);
    D_UENV_B00014->unk58();
}

// One G_MOVEWORD command written through a named pointer: gMoveWd's own block-scope `Gfx *_g`
// would take a frame word here (the function has address-taken locals); one physical line, so the
// two stores come out in reverse order as in the GBI macro.
#define gMoveWdNamed(g, pkt, index, offset, data) g = (pkt); g->words.w0 = _SHIFTL(G_MOVEWORD, 24, 8) | _SHIFTL(index, 16, 8) | _SHIFTL(offset, 0, 16); g->words.w1 = (data)

// Pilotwings 64's _uvEnvDraw grown by Beetle's level-of-detail choice, frustum models and clip
// ratio. Every GBI command here is spelled through a named Gfx pointer (one per command, so each
// is its own live range) except gDPSetEnvColor, and the box distances are written as expressions:
// the named locals then fill the ROM's frame exactly (MEASURED: frame 0x230, every offset).
void _uvEnvDraw(s32 chan) {
    s32 envId;
    ParsedUVEN* uven;
    ModelUVMD* uvmd;
    ModelPart* part;
    u32 i;
    u32 j;
    f32 fogMin;
    f32 fogMax;
    Gfx** gdl;
    u8 flag;
    s32 useFrustum;
    Vec3F pos;
    f32 left;
    f32 right;
    f32 bottom;
    f32 top;
    f32 near;
    f32 far;
    Mtx4F scale;
    Mtx4F view;
    Mtx4F frustum;
    u32 count;
    s32 lod;
    s32 hasClear;
    Mtx4F proj;
    s32 state;
    f32 dist;
    f32 d;
    Gfx* g;
    Gfx* c1;
    Gfx* c2;
    Gfx* c3;
    Gfx* c4;
    ModelBox box;

    gdl = D_UENV_B00018->getDisplayList();
    envId = D_UENV_B00008[chan];
    hasClear = FALSE;
    if (D_UENV_B00004 != 0) {
        D_UENV_B00018->clear(0, 0, 0);
        return;
    }
    if (chan >= D_UENV_B0000C) {
        return;
    }
    D_UENV_B0001C->getProps(chan, 7, &pos, 0);
    if (envId == 0xFFFF) {
        uven = NULL;
    } else {
        uven = func_80001724('UVEN', envId);
    }
    if (uven == NULL) {
        return;
    }
    if (uven->preCallback != NULL) {
        uven->preCallback();
    }
    if (uven->fogEnabled) {
        fogMin = uven->fogMin;
        fogMax = uven->fogMax;
    } else {
        fogMin = 0.0f;
        fogMax = 0.0f;
    }
    if (uven->clearEnabled) {
        D_UENV_B00018->clear(uven->screenR, uven->screenG, uven->screenB);
        hasClear = TRUE;
    }
    g = (*gdl)++;
    g->words.w0 = _SHIFTL(G_SETFOGCOLOR, 24, 8);
    g->words.w1 = (_SHIFTL(uven->fogR, 24, 8) | _SHIFTL(uven->fogG, 16, 8) | _SHIFTL(uven->fogB, 8, 8) | _SHIFTL(0xFF, 0, 8));
    if (uven->unk58) {
        count = uven->modelCount;
    } else {
        count = 0;
    }
    for (i = 0; i != count; i++) {
        if (i == 0) {
            // gSPClipRatio((*gdl)++, FRUSTRATIO_1)
            gMoveWdNamed(c1, (*gdl)++, G_MW_CLIP, G_MWO_CLIP_RNX, FR_NEG_FRUSTRATIO_1);
            gMoveWdNamed(c2, (*gdl)++, G_MW_CLIP, G_MWO_CLIP_RNY, FR_NEG_FRUSTRATIO_1);
            gMoveWdNamed(c3, (*gdl)++, G_MW_CLIP, G_MWO_CLIP_RPX, FR_POS_FRUSTRATIO_1);
            gMoveWdNamed(c4, (*gdl)++, G_MW_CLIP, G_MWO_CLIP_RPY, FR_POS_FRUSTRATIO_1);
        }
        uvmd = func_80001724('UVMD', uven->modelTable[i].modelId);
        if (uvmd == NULL) {
            return;
        }
        flag = uven->modelTable[i].flag;
        useFrustum = flag & 2;
        if (useFrustum && (uven->fogMax > 0.95) && uven->fogTableEnabled) {
            if (!hasClear) {
                D_UENV_B00018->clear(uven->fogR, uven->fogG, uven->fogB);
                hasClear = TRUE;
            }
            continue;
        }
        if (uvmd->lodCount >= 2) {
            dist = 0.0f;
            for (lod = 0; lod < uvmd->lodCount; lod++) {
                if (uvmd->lodTable[lod].partTable->stateCount == 0) {
                    continue;
                }
                box = uvmd->lodTable[lod].partTable->box;
                break;
            }
            d = ((box.unk0 - pos.x) < (pos.x - box.unkC)) ? (pos.x - box.unkC) : (box.unk0 - pos.x);
            if (d > dist) {
                dist = d;
            }
            d = ((box.unk4 - pos.y) < (pos.y - box.unk10)) ? (pos.y - box.unk10) : (box.unk4 - pos.y);
            if (d > dist) {
                dist = d;
            }
            d = ((box.unk8 - pos.z) < (pos.z - box.unk14)) ? (pos.z - box.unk14) : (box.unk8 - pos.z);
            if (d > dist) {
                dist = d;
            }
            lod = D_UENV_B00024->getLodIndex(uvmd, dist * dist);
            if (lod == 0xFF) {
                continue;
            }
        } else {
            lod = 0;
            j = 0;
        }
        part = uvmd->lodTable[lod].partTable;
        if (flag & 4) {
            D_UENV_B00014->setFog(fogMin, fogMax);
        } else {
            D_UENV_B00014->setFog(0.0f, 0.0f);
        }
        if (useFrustum) {
            D_UENV_B0001C->getProps(chan, 4, &left, &right, &top, &bottom, &near, &far, 1, view, 0);
            D_UENV_B00010->setFrustrum(frustum, left, right, top, bottom, near, 27000.0f);
            D_UENV_B00010->projPush(frustum);
            if (uven->fogTableEnabled) {
                gDPSetEnvColor((*gdl)++, uven->fogR, uven->fogG, uven->fogB, (u8)(255.0f * uven->fogMax));
            } else {
                gDPSetEnvColor((*gdl)++, uven->fogR, uven->fogG, uven->fogB, 0);
            }
        }
        D_UENV_B00010->setIdentity(scale);
        if (flag & 8) {
            scale[3][0] = pos.x;
            scale[3][1] = pos.y;
        }
        scale[0][0] = scale[1][1] = scale[2][2] = 1.0f / uvmd->unk10;
        D_UENV_B00010->camera(proj, scale);
        D_UENV_B00010->viewLoad(proj, 3);
        for (j = 0; j < part->stateCount; j++) {
            state = part->stateTable[j].state;
            if (!(flag & 1)) {
                part->stateTable[j].state &= ~0x200000;
            }
            if (flag & 0x10) {
                part->stateTable[j].state &= ~0x400000;
            }
            D_UENV_B00014->draw(&part->stateTable[j]);
            part->stateTable[j].state = state;
        }
        if (useFrustum) {
            D_UENV_B00010->projPush(view);
        }
        D_UENV_B00010->viewPop();
    }
    D_UENV_B00014->setFog(fogMin, fogMax);
    if (uven->callback != NULL) {
        uven->callback();
    }
}

void func_UENV_02DD8(s32 chan, s32 envId) {
    if (chan > D_UENV_B0000C) {
        return;
    }
    if (envId == -1) {
        envId = 0xFFFF;
    }
    if ((u16)envId != 0xFFFF) {
        if (func_80001724('UVEN', envId) == NULL) {
            if (func_800019B8('UVEN', envId) == NULL) {
                envId = 0xFFFF;
            }
        }
    }
    D_UENV_B00008[chan] = envId;
}

void func_UENV_02E68(s32 dstId, s32 srcId) {
    ParsedUVEN* dst;
    ParsedUVEN* src;

    dst = func_80001724('UVEN', dstId);
    src = func_80001724('UVEN', srcId);
    if ((dst != NULL) && (src != NULL)) {
        func_800026B0(dst, src, sizeof(ParsedUVEN));
        if (dst->fogTable != NULL) {
            dst->fogTable = func_80002F6C(0x200, 8);
            func_800026B0(dst->fogTable, src->fogTable, 0x200);
        }
    }
}

void func_UENV_02F00(s32 dstId, s32 aId, s32 bId, f32 t) {
    ParsedUVEN* dst;
    ParsedUVEN* a;
    ParsedUVEN* b;
    f32 s;
    f32 fa;
    f32 fb;

    if (t == 0.0f) {
        func_UENV_02E68(dstId, aId);
        return;
    }
    if (t == 1.0f) {
        func_UENV_02E68(dstId, bId);
        return;
    }
    dst = func_80001724('UVEN', dstId);
    a = func_80001724('UVEN', aId);
    b = func_80001724('UVEN', bId);
    if ((dst != NULL) && (a != NULL) && (b != NULL)) {
        s = 1.0f - t;
        dst->screenR = a->screenR * s + b->screenR * t;
        dst->screenG = a->screenG * s + b->screenG * t;
        dst->screenB = a->screenB * s + b->screenB * t;
        dst->fogR = a->fogR * s + b->fogR * t;
        dst->fogG = a->fogG * s + b->fogG * t;
        dst->fogB = a->fogB * s + b->fogB * t;
        dst->unk6 = a->unk6 * s + b->unk6 * t;
        dst->unk7 = a->unk7 * s + b->unk7 * t;
        dst->unk8 = a->unk8 * s + b->unk8 * t;
        dst->unk9 = a->unk9 * s + b->unk9 * t;
        dst->unkA = a->unkA * s + b->unkA * t;
        dst->unkB = a->unkB * s + b->unkB * t;
        dst->unk4C = b->unk4C * t + a->unk4C * s;
        dst->unk50 = b->unk50 * t + a->unk50 * s;
        dst->unk54 = b->unk54 * t + a->unk54 * s;
        dst->unk48 = a->unk48 * s + b->unk48 * t;
        dst->fogMax = a->fogMax * s + b->fogMax * t;
        fa = (a->fogMin == 0.0f) ? 1.0f : a->fogMin;
        fb = (b->fogMin == 0.0f) ? 1.0f : b->fogMin;
        dst->fogMin = fa * s + fb * t;
        if (a->fogTableEnabled || b->fogTableEnabled) {
            dst->fogTableEnabled = TRUE;
        } else {
            dst->fogTableEnabled = FALSE;
        }
        if (a->fogEnabled || b->fogEnabled) {
            dst->fogEnabled = TRUE;
        } else {
            dst->fogEnabled = FALSE;
        }
        if (a->clearEnabled || b->clearEnabled) {
            dst->clearEnabled = TRUE;
        } else {
            dst->clearEnabled = FALSE;
        }
    }
}

s32 func_UENV_03AFC(s32 chan) {
    if (chan > D_UENV_B0000C) {
        return -1;
    }
    return D_UENV_B00008[chan];
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(EnvInterface*);
} D_UENV_D00000 = { 0x30, 0, func_UENV_00000 };

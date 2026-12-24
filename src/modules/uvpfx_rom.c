// uvpfx_rom.o: engine particle effect module (UPFX). Keeps the effect table (one slot per effect
// instance, filled by the UVPX loader uvpfxld_rom.o), sets and reads instance properties through
// tagged argument lists, ages the instances once per frame and draws them through the dynamic
// geometry module (DGEO): type 2 effects are particle bursts from PHDR/PDAT data, type 1 effects
// are trails.
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef f32 Mtx4F[4][4];

typedef struct {
    f32 x, y, z;
} Vec3F;

// trail description of a type 1 effect
typedef struct {
    /* 0x00 */ s16 count;  // trail points
    /* 0x04 */ f32* values;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;   // property 0x4027, hundredths
    /* 0x0C */ s16 unkC;   // property 0x4029, hundredths
    /* 0x0E */ s16 colR;   // property 0x4026, colour times 255
    /* 0x10 */ s16 colG;
    /* 0x12 */ s16 colB;
    /* 0x14 */ s16 colA;
    /* 0x18 */ f32 unk18;
} PfxAnim; // size = 0x1C

// particle header of a type 2 effect (PHDR chunk)
typedef struct {
    /* 0x00 */ s16 unk0;   // 9: the particles keep a point list
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s16 unk8;   // emission mode
    /* 0x0C */ f32 unkC;   // emission period
} PfxHeader; // size = 0x10

// an effect (one per UVPX file)
typedef struct {
    /* 0x00 */ s16 count;  // instances
    /* 0x02 */ s16 id;
    /* 0x04 */ s16 type;   // 1 trail, 2 particles
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s32 unk8;   // render mode bits set
    /* 0x0C */ s32 unkC;   // render mode bits cleared
    /* 0x10 */ s16 unk10;  // points per instance
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14;
    /* 0x16 */ s16 colR;   // property 0x1005, colour times 255
    /* 0x18 */ s16 colG;
    /* 0x1A */ s16 colB;
    /* 0x1C */ s16 colA;
    /* 0x1E */ s16 unk1E;  // colour mode
    /* 0x20 */ f32 unk20;  // colour mode 4: weight of the effect colour
    /* 0x24 */ s16 unk24;
    /* 0x28 */ PfxAnim* anim;
    /* 0x2C */ PfxHeader* header;
    /* 0x30 */ s16* data;
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;  // bounding radius
} Pfx; // size = 0x3C

typedef void (*PfxCallback)(s32 arg);

// texture coordinates of one particle triangle
typedef struct {
    s16 st[6];
} PfxTexCoords; // size = 0xC

// an instance of an effect
typedef struct {
    /* 0x00 */ s16 unk0;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ f32 unk4;   // delay
    /* 0x08 */ f32 unk8;   // age
    /* 0x0C */ f32 unkC;   // start time
    /* 0x10 */ f32 unk10;  // lifetime
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ s16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ s16 unk24;  // state: -1 idle, 0 finished, 2 started, 3 running
    /* 0x26 */ s16 unk26;  // alpha
    /* 0x28 */ s16 unk28;  // texture sequence, 0xFF: none
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;  // texture, 0xFFF: none
    /* 0x2E */ s16 unk2E;  // texture width
    /* 0x30 */ s16 unk30;  // texture height
    /* 0x32 */ PfxTexCoords tc[5];
    /* 0x6E */ s16 unk6E;
    /* 0x70 */ Vec3F unk70; // size
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ Mtx4F unk80;
    /* 0xC0 */ Vec3F unkC0;
    /* 0xCC */ Vec3F unkCC;
    /* 0xD8 */ Vec3F unkD8;
    /* 0xE4 */ PfxCallback unkE4; // called with unkE8 before the instance is drawn
    /* 0xE8 */ s32 unkE8;
} PfxInst; // size = 0xEC

// an entry of the effect table
typedef struct {
    Pfx* pfx;
    PfxInst* inst;
    Vec3F* points;
} PfxSlot; // size = 0xC

// the parts of a UVTX texture this module reads
typedef struct {
    u8 pad0[0x1C];
    u16 width;
    u16 height;
} PfxTexture;

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x8];
    void (*unk08)(Mtx4F dst, Mtx4F src); // func_FMTX_00370
    void (*copy)(Mtx4F dst, Mtx4F src);
    u8 pad10[0x1C - 0x10];
    void (*setIdentity)(Mtx4F m);
    void (*mulBA)(Mtx4F dst, Mtx4F a, Mtx4F b);
    u8 pad24[0x28 - 0x24];
    void (*rotate)(Mtx4F m, f32 angle, char axis);
    u8 pad2C[0x30 - 0x2C];
    void (*scale)(Mtx4F m, f32 x, f32 y, f32 z);
    u8 pad34[0x38 - 0x34];
    void (*invertTranslationRotation)(Mtx4F dst, Mtx4F src);
    u8 pad3C[0x68 - 0x3C];
    void (*push)(Mtx4F m, u16 flags);
    u8 pad6C[0x70 - 0x6C];
    void (*pop)(void);
    u8 pad74[0xB0 - 0x74];
    void (*transform)(Mtx4F m, Vec3F* dst, Vec3F* src);
    f32 (*project)(Mtx4F m, Vec3F* dst, Vec3F* src);
} FmtxInterface;

// interface table of the float vector module (tag FVEC)
typedef struct {
    void (*unk00)(void);
    void (*set)(Vec3F* v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F* dst, Vec3F* src);
    f32 (*length)(Vec3F* v);
    u8 pad10[0x1C - 0x10];
    void (*copy)(Vec3F* dst, Vec3F* src);
    u8 pad20[0x24 - 0x20];
    void (*cross)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*add)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*mul)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*addScaled)(Vec3F* dst, Vec3F* a, f32 s, Vec3F* b);
    void (*sub)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*scale)(Vec3F* dst, Vec3F* a, f32 s);
} FvecInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0xC];
    void (*setFlags)(s32 flags);
    void (*clearFlags)(s32 flags);
    void (*setTexture)(s32 id);
    u8 pad18[0x3C - 0x18];
    void (*unk3C)(void);
    u8 pad40[0x44 - 0x40];
    void (*unk44)(f32, f32);
    void (*unk48)(f32*, f32*);
    u8 pad4C[0x50 - 0x4C];
    void (*push)(void);
    void (*pop)(void);
    u8 pad58[0x5C - 0x58];
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1); // func_STAT_02350
} StateInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x34];
    f32 (*getFrameTime)(void);
    u8 pad38[0x40 - 0x38];
    void (*unk40)(s16 r, s16 g, s16 b, s16 a); // func_GMGR_01370
    void (*unk44)(f32 r, f32 g, f32 b, f32 a); // func_GMGR_01430
    u8 pad48[0x90 - 0x48];
    void (*setDepthSource)(s32 prim); // func_GMGR_021F4
    void (*setPrimDepth)(s32 z);      // func_GMGR_02234
} GfxManagerInterface;

// interface table of the math module (tag MATH)
typedef struct {
    u8 pad0[0x34];
    f32 (*random)(void);
} MathInterface;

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

// interface table of the dynamic geometry module (tag DGEO)
typedef struct {
    void (*unk00)(void);
    s16 (*vertex)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a); // uvVtx
    void (*redraw)(s32 first, s32 count);
    void (*beginPoly)(void);
    void (*beginGrid)(void);
    void (*beginTmesh)(void);
    void (*endTmesh)(void);
    void (*endGrid)(s32, s32, s32, s32);
    void (*endPoly)(void);
} DgeoInterface;

// interface table of the texture sequence module (tag TSEQ)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 seq, s32 id);
    void (*unk08)(s32 seq, ...);
    s32 (*unk0C)(void);
    u8 pad10[0x14 - 0x10];
    u16 (*getTexture)(s32 seq);          // func_TSEQ_0093C
    u8 (*unk18)(s32 seq);                 // func_TSEQ_0096C
    u16 (*getFrameTexture)(s32 seq, s32 frame); // func_TSEQ_0098C
    u8 (*unk20)(s32 seq);                 // func_TSEQ_009F0
    f32 (*unk24)(s32 seq);                // func_TSEQ_00A10
} TseqInterface;

// interface table this module fills (COMM header size 0x50)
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
    void* unk28;
    void* unk2C;
    void* unk30;
    void* unk34;
    void* unk38;
    void* unk3C;
    PfxSlot** slots;
    s32* slotMax;
    s32* slotCount;
    s32* hidden;
} UpfxInterface;

extern s32* uvParamGet(s32 id);

void func_UPFX_00264(s32 chan);
s32 func_UPFX_002BC(s32 id);
s32 func_UPFX_00398(s32 id);
void func_UPFX_00488(s32 slot, Mtx4F m);
void func_UPFX_004D0(s32 slot, ...);
void func_UPFX_012CC(s32 slot, ...);
void func_UPFX_01810(void);
void func_UPFX_01888(s32 slot, s32 random);
void func_UPFX_019A4(s32 i, f32 angle, s32 slot);
s32 func_UPFX_01C6C(s32 slot);
void func_UPFX_01D88(f32 dt);
void func_UPFX_01E7C(s32 chan);
void func_UPFX_02008(s32 slot);
void func_UPFX_020D4(s32 slot);
void func_UPFX_0211C(s32 slot);
void func_UPFX_021FC(s32 slot, f32 dt);
void func_UPFX_0242C(s32 slot, s32 chan);
void func_UPFX_0374C(s32 slot);
void func_UPFX_0381C(s32 slot, f32 value);
void func_UPFX_03848(s32 slot, f32* values, s16 count);
void func_UPFX_03898(s32 slot);
void func_UPFX_03AC8(s32 slot, s32 chan);
void func_UPFX_04A60(Vec3F* pos, Vec3F* a, Vec3F* b, f32 sa, f32 sb, s16* st, s16* rgba);
void func_UPFX_04D2C(void);
void func_UPFX_00000(UpfxInterface* iface);

static PfxSlot* D_UPFX_B00000; // effect table
static s32 D_UPFX_B00004;      // effect table size
static s32 D_UPFX_B00008;      // slots in use
static s32 D_UPFX_B0000C;      // nonzero: drawing disabled
static Vec3F D_UPFX_B00010[256];
static FmtxInterface* D_UPFX_B00C10;
static FvecInterface* D_UPFX_B00C14;
static StateInterface* D_UPFX_B00C18;
static GfxManagerInterface* D_UPFX_B00C1C;
static MathInterface* D_UPFX_B00C20;
static ChanInterface* D_UPFX_B00C24;
static CallbackInterface* D_UPFX_B00C28;
static DgeoInterface* D_UPFX_B00C2C;
static TseqInterface* D_UPFX_B00C30;

f32 D_UPFX_D00000 = 0.0f; // effect clock
f32 D_UPFX_D00004[4] = { 0.25f, 0.65f, 1.33f, 1.33f };
f32 D_UPFX_D00014[4] = { 0.25f, 0.65f, 1.33f, 1.33f };
f32 D_UPFX_D00024[4] = { 0.6f, 0.8f, 0.9f, 0.95f };
f32 D_UPFX_D00034[8] = { 0.1f, 0.3f, 0.5f, 0.7f, 0.8f, 0.85f, 0.9f, 0.95f };

void func_UPFX_00000(UpfxInterface* iface) {
    s32* cfg;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unk00 = func_UPFX_01810;
    iface->unk28 = func_UPFX_02008;
    iface->unk04 = func_UPFX_00264;
    iface->unk2C = func_UPFX_020D4;
    iface->unk08 = func_UPFX_002BC;
    iface->unk30 = func_UPFX_0211C;
    iface->unk0C = func_UPFX_00398;
    iface->unk34 = func_UPFX_0374C;
    iface->unk10 = func_UPFX_00488;
    iface->unk38 = func_UPFX_0381C;
    iface->unk14 = func_UPFX_004D0;
    iface->unk3C = func_UPFX_03848;
    iface->unk18 = func_UPFX_012CC;
    iface->unk1C = func_UPFX_01C6C;
    iface->unk20 = func_UPFX_01D88;
    iface->unk24 = func_UPFX_01E7C;
    iface->slots = &D_UPFX_B00000;
    iface->slotMax = &D_UPFX_B00004;
    iface->slotCount = &D_UPFX_B00008;
    iface->hidden = &D_UPFX_B0000C;
    D_UPFX_B00008 = 0;
    cfg = uvParamGet(0x13);
    if (cfg == NULL) {
        D_UPFX_B00004 = 0x100;
    } else {
        D_UPFX_B00004 = (*cfg != 0) ? *cfg : 0x100;
    }
    D_UPFX_B00000 = _uvMemAllocAlign8(D_UPFX_B00004 * sizeof(PfxSlot));
    for (i = 0; i < D_UPFX_B00004; i++) {
        D_UPFX_B00000[i].pfx = NULL;
    }
    D_UPFX_B00C10 = uvModuleGet('FMTX');
    D_UPFX_B00C14 = uvModuleGet('FVEC');
    D_UPFX_B00C20 = uvModuleGet('MATH');
    D_UPFX_B00C2C = uvModuleGet('DGEO');
    D_UPFX_B00C18 = uvModuleGet('STAT');
    D_UPFX_B00C1C = uvModuleGet('GMGR');
    D_UPFX_B00C24 = uvModuleGet('CHAN');
    D_UPFX_B00C28 = uvModuleGet('CBCK');
    D_UPFX_B00C30 = uvModuleGet('TSEQ');
}

void func_UPFX_00264(s32 chan) {
    s32 id;

    D_UPFX_B00C24->getProps(chan, 6, &id, 0);
    D_UPFX_B00C28->add(id, func_UPFX_01E7C, 0, 0x65);
}

s32 func_UPFX_002BC(s32 id) {
    s32 i;
    s32 found;
    Pfx* pfx;
    PfxInst* inst;

    found = -1;
    for (i = 0; i < D_UPFX_B00008; i++) {
        pfx = D_UPFX_B00000[i].pfx;
        inst = D_UPFX_B00000[i].inst;
        if (id == pfx->id && inst->unk24 == 0) {
            inst->unk24 = -1;
            found = i;
            inst->unkC = 1000000.0f;
            break;
        }
    }
    if (found < 0) {
        return -1;
    }
    pfx = D_UPFX_B00000[found].pfx;
    if (pfx->type == 1) {
        func_UPFX_0374C(found);
    } else {
        func_UPFX_0211C(found);
    }
    return found;
}

s32 func_UPFX_00398(s32 id) {
    s32 i;
    s32 oldest;
    s32 found;
    f32 maxAge;
    Pfx* pfx;
    PfxInst* inst;

    found = -1;
    maxAge = -2000000.0f;
    for (i = 0; i < D_UPFX_B00008; i++) {
        pfx = D_UPFX_B00000[i].pfx;
        inst = D_UPFX_B00000[i].inst;
        if (id == pfx->id) {
            if (maxAge < inst->unk8) {
                maxAge = inst->unk8;
                oldest = i;
            }
            if (inst->unk24 == 0) {
                found = i;
            }
        }
    }
    if (found < 0) {
        found = oldest;
    }
    pfx = D_UPFX_B00000[found].pfx;
    if (pfx->type == 1) {
        func_UPFX_0374C(found);
    } else {
        func_UPFX_0211C(found);
    }
    return found;
}

void func_UPFX_00488(s32 slot, Mtx4F m) {
    PfxInst* inst = D_UPFX_B00000[slot].inst;

    D_UPFX_B00C10->copy(inst->unk80, m);
}

void func_UPFX_004D0(s32 slot, ...) {
    Pfx* pfx;
    PfxInst* inst;
    PfxAnim* anim;
    s16 tag;
    va_list args;
    f32 m1;
    f32 m2;
    f32 f;
    s32 seq;
    PfxTexture* tex;
    s32 texId;

    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    va_start(args, slot);
    anim = pfx->anim;
    while (TRUE) {
        tag = va_arg(args, s32);
        if ((tag & 0x2000) && pfx->type == 1) {
            return;
        }
        if ((tag & 0x4000) && pfx->type == 2) {
            return;
        }
        switch (tag) {
            case 0:
                return;
            case 0x1001:
                inst->unk10 = va_arg(args, f64);
                break;
            case 0x1019:
                inst->unk7C = va_arg(args, f64);
                break;
            case 0x1002:
                inst->unk4 = va_arg(args, f64);
                break;
            case 0x1014:
                inst->unk2A = va_arg(args, s32);
                break;
            case 0x1013:
                seq = (s16)va_arg(args, s32);
                if (seq != 0xFF) {
                    tex = NULL;
                    inst->unk28 = D_UPFX_B00C30->unk0C();
                    if (inst->unk28 != 0xFF) {
                        D_UPFX_B00C30->unk04(inst->unk28, seq);
                        texId = D_UPFX_B00C30->getTexture(inst->unk28);
                    }
                    if (texId != 0xFFF) {
                        tex = uvFtAcquire('UVTX', texId);
                    }
                    if (tex != NULL) {
                        inst->unk2C = 0xFFF;
                        inst->unk2E = tex->width;
                        inst->unk30 = tex->height;
                        func_UPFX_01888(slot, 0);
                    }
                } else {
                    inst->unk28 = 0xFF;
                }
                break;
            case 0x1007:
                inst->unk1C = va_arg(args, f64);
                break;
            case 0x1008:
                inst->unk2C = va_arg(args, s32);
                if (inst->unk2C != 0xFFF) {
                    tex = uvFtAcquire('UVTX', inst->unk2C);
                    if (tex != NULL) {
                        inst->unk2E = tex->width;
                        inst->unk30 = tex->height;
                        func_UPFX_01888(slot, 0);
                    }
                    inst->unk28 = 0xFF;
                }
                break;
            case 0x1015:
                func_UPFX_01888(slot, va_arg(args, s32));
                break;
            case 0x1003:
                D_UPFX_B00C14->set(&inst->unk70, va_arg(args, f64), va_arg(args, f64), va_arg(args, f64));
                m1 = MAX(inst->unk70.x, inst->unk70.y);
                m2 = MAX(inst->unk70.z, m1);
                pfx->unk38 = pfx->unk34 * m2 * 0.5f;
                break;
            case 0x1025:
                D_UPFX_B00C14->set(&inst->unkC0, va_arg(args, f64), va_arg(args, f64), va_arg(args, f64));
                break;
            case 0x2004:
                pfx->unk1E = va_arg(args, s32);
                break;
            case 0x1005:
                pfx->colR = (f32)va_arg(args, f64) * 255.0f;
                pfx->colG = (f32)va_arg(args, f64) * 255.0f;
                pfx->colB = (f32)va_arg(args, f64) * 255.0f;
                pfx->colA = (f32)va_arg(args, f64) * 255.0f;
                break;
            case 0x4026:
                if (pfx->type == 1) {
                    anim->colR = (f32)va_arg(args, f64) * 255.0f;
                    anim->colG = (f32)va_arg(args, f64) * 255.0f;
                    anim->colB = (f32)va_arg(args, f64) * 255.0f;
                    anim->colA = (f32)va_arg(args, f64) * 255.0f;
                } else {
                    va_arg(args, f64);
                    va_arg(args, f64);
                    va_arg(args, f64);
                    va_arg(args, f64);
                }
                break;
            case 0x1010:
                inst->unk80[3][0] = va_arg(args, f64);
                inst->unk80[3][1] = va_arg(args, f64);
                inst->unk80[3][2] = va_arg(args, f64);
                break;
            case 0x1020:
                inst->unk0 = va_arg(args, s32);
                break;
            case 0x1022:
                pfx->unk12 = (f32)va_arg(args, f64);
                break;
            case 0x1023:
                pfx->unk14 = va_arg(args, s32);
                break;
            case 0x1024:
                if (va_arg(args, s32)) {
                    pfx->unk8 |= 0x400000;
                    pfx->unkC &= ~0x400000;
                } else {
                    pfx->unkC |= 0x400000;
                    pfx->unk8 &= ~0x400000;
                }
                break;
            case 0x1026:
                if (va_arg(args, s32)) {
                    pfx->unk8 |= 0x200000;
                    pfx->unkC &= ~0x200000;
                } else {
                    pfx->unkC |= 0x200000;
                    pfx->unk8 &= ~0x200000;
                }
                break;
            case 0x4027:
                f = va_arg(args, f64);
                anim->unkA = f * 100.0f;
                break;
            case 0x1027:
                inst->unk6E = va_arg(args, s32);
                break;
            case 0x1028:
                inst->unkE4 = va_arg(args, PfxCallback);
                inst->unkE8 = va_arg(args, s32);
                break;
            case 0x4029:
                f = va_arg(args, f64);
                anim->unkC = f * 100.0f;
                break;
            case 0x4030:
                inst->unk18 = (s16)va_arg(args, s32);
                break;
            case 0x4033:
                inst->unkD8.x = va_arg(args, f64);
                inst->unkD8.y = va_arg(args, f64);
                inst->unkD8.z = va_arg(args, f64);
                break;
            default:
                return;
        }
    }
}

void func_UPFX_012CC(s32 slot, ...) {
    Pfx* pfx;
    PfxInst* inst;
    PfxAnim* anim;
    PfxHeader* hdr;
    s16 tag;
    va_list args;

    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    anim = pfx->anim;
    hdr = pfx->header;
    va_start(args, slot);
    while (TRUE) {
        tag = va_arg(args, s32);
        switch (tag) {
            case 0:
                return;
            case 0x1001:
                *va_arg(args, f32*) = inst->unk10;
                break;
            case 0x1019:
                *va_arg(args, f32*) = inst->unk7C;
                break;
            case 0x1002:
                *va_arg(args, f32*) = inst->unk4;
                break;
            case 0x1013:
                *va_arg(args, s32*) = inst->unk28;
                break;
            case 0x1014:
                *va_arg(args, s32*) = inst->unk2A;
                break;
            case 0x1007:
                *va_arg(args, f32*) = inst->unk1C;
                break;
            case 0x1008:
                *va_arg(args, s32*) = inst->unk2C;
                break;
            case 0x1003:
                *va_arg(args, f32*) = inst->unk70.x;
                *va_arg(args, f32*) = inst->unk70.y;
                *va_arg(args, f32*) = inst->unk70.z;
                break;
            case 0x2004:
                *va_arg(args, s16*) = pfx->unk1E;
                break;
            case 0x1005:
                *va_arg(args, f32*) = pfx->colR / 255.0f;
                *va_arg(args, f32*) = pfx->colG / 255.0f;
                *va_arg(args, f32*) = pfx->colB / 255.0f;
                *va_arg(args, f32*) = pfx->colA / 255.0f;
                break;
            case 0x4026:
                if (pfx->type == 1) {
                    *va_arg(args, f32*) = anim->colR / 255.0f;
                    *va_arg(args, f32*) = anim->colG / 255.0f;
                    *va_arg(args, f32*) = anim->colB / 255.0f;
                    *va_arg(args, f32*) = anim->colA / 255.0f;
                } else {
                    *va_arg(args, f32*) = 1.0f;
                    *va_arg(args, f32*) = 1.0f;
                    *va_arg(args, f32*) = 1.0f;
                    *va_arg(args, f32*) = 1.0f;
                }
                break;
            case 0x1010:
                *va_arg(args, f32*) = inst->unk80[3][0];
                *va_arg(args, f32*) = inst->unk80[3][1];
                *va_arg(args, f32*) = inst->unk80[3][2];
                break;
            case 0x1011:
                *va_arg(args, s32*) = inst->unk24 > 0;
                break;
            case 0x1012:
                *va_arg(args, f32*) = hdr->unkC;
                break;
            case 0x1022:
                *va_arg(args, f32*) = pfx->unk12;
                break;
            case 0x1023:
                *va_arg(args, u8*) = pfx->unk14;
                break;
            case 0x1024:
                *va_arg(args, s16*) = pfx->unk8 & 0x400000;
                break;
            case 0x1026:
                *va_arg(args, s16*) = pfx->unk8 & 0x200000;
                break;
            case 0x4027:
                *va_arg(args, f32*) = anim->unkA * 0.01f;
                break;
            case 0x4029:
                *va_arg(args, f32*) = anim->unkC * 0.01f;
                break;
            case 0x4030:
                *va_arg(args, s16*) = inst->unk18;
                break;
            case 0x4033:
                *va_arg(args, f32*) = inst->unkD8.x;
                *va_arg(args, f32*) = inst->unkD8.y;
                *va_arg(args, f32*) = inst->unkD8.z;
                break;
            default:
                return;
        }
    }
}

void func_UPFX_01810(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('FVEC');
    uvModuleRelease('MATH');
    uvModuleRelease('DGEO');
    uvModuleRelease('STAT');
    uvModuleRelease('CHAN');
    uvModuleRelease('CBCK');
    uvModuleRelease('TSEQ');
}

void func_UPFX_01888(s32 slot, s32 random) {
    s32 i;
    f32 t;

    t = 0.0f;
    for (i = 0; i < 5; i++) {
        if (random) {
            t = 2.0f * D_UPFX_B00C20->random() * 3.1415927f;
        }
        func_UPFX_019A4(i, t, slot);
    }
    for (i = 0; i < 256; i++) {
        t = D_UPFX_B00C20->random() - 0.5f;
        D_UPFX_B00010[i].x = 2.0f * t;
        t = D_UPFX_B00C20->random() - 0.5f;
        D_UPFX_B00010[i].y = 2.0f * t;
        t = D_UPFX_B00C20->random() - 0.5f;
        D_UPFX_B00010[i].z = 2.0f * t;
    }
}

void func_UPFX_019A4(s32 i, f32 angle, s32 slot) {
    f32 a[2];
    f32 b[2];
    f32 c[2];
    Mtx4F m;
    Vec3F v;
    PfxInst* inst;

    inst = D_UPFX_B00000[slot].inst;
    D_UPFX_B00C10->setIdentity(m);
    D_UPFX_B00C10->rotate(m, angle, 'z');
    D_UPFX_B00C14->set(&v, 0.0f, 1.0f, 0.0f);
    D_UPFX_B00C10->transform(m, &v, &v);
    a[0] = v.x + 0.5f;
    a[1] = v.y + 0.5f;
    D_UPFX_B00C14->set(&v, -0.866f, -0.5f, 0.0f);
    D_UPFX_B00C10->transform(m, &v, &v);
    b[0] = v.x + 0.5f;
    b[1] = v.y + 0.5f;
    D_UPFX_B00C14->set(&v, 0.866f, -0.5f, 0.0f);
    D_UPFX_B00C10->transform(m, &v, &v);
    c[0] = v.x + 0.5f;
    c[1] = v.y + 0.5f;
    inst->tc[i].st[0] = (s16)(a[0] * inst->unk2E) << 5;
    inst->tc[i].st[1] = (s16)(a[1] * inst->unk2E) << 5;
    inst->tc[i].st[2] = (s16)(b[0] * inst->unk2E) << 5;
    inst->tc[i].st[3] = (s16)(b[1] * inst->unk2E) << 5;
    inst->tc[i].st[4] = (s16)(c[0] * inst->unk2E) << 5;
    inst->tc[i].st[5] = (s16)(c[1] * inst->unk2E) << 5;
}

s32 func_UPFX_01C6C(s32 slot) {
    PfxInst* inst;
    Pfx* pfx;
    f32 t;
    s32 ret;

    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    inst->unk8 = D_UPFX_D00000 - inst->unkC - inst->unk4;
    if (inst->unk8 < 0.0f) {
        inst->unk24 = -1;
        ret = 0;
    } else if (inst->unk10 < inst->unk8) {
        inst->unk24 = 0;
        ret = 0;
    } else if (inst->unk24 == 3) {
        t = inst->unk8 + 1.0f - inst->unk10;
        if (t > 0.0f && pfx->unk14 != 0) {
            inst->unk26 = (1.0f - t) * 254.0f;
        } else {
            inst->unk26 = 0xFF;
        }
        ret = 1;
    } else if (inst->unk24 == 2) {
        inst->unk24 = 3;
        ret = 1;
    } else {
        inst->unk24 = 2;
        ret = 1;
    }
    return ret;
}

void func_UPFX_01D88(f32 dt) {
    s32 i;
    Pfx* pfx;

    D_UPFX_D00000 += dt;
    for (i = 0; i < D_UPFX_B00008; i++) {
        pfx = D_UPFX_B00000[i].pfx;
        if (pfx == NULL) {
            continue;
        }
        if (func_UPFX_01C6C(i)) {
            if (pfx->type == 1) {
                func_UPFX_03898(i);
            } else if (pfx->type == 2) {
                func_UPFX_021FC(i, dt);
            }
        }
    }
}

void func_UPFX_01E7C(s32 chan) {
    s32 i;
    Pfx* pfx;
    PfxInst* inst;
    f32 x;
    f32 y;

    if (D_UPFX_B0000C != 0) {
        return;
    }
    D_UPFX_B00C18->push();
    D_UPFX_B00C18->unk48(&x, &y);
    D_UPFX_B00C18->unk44(0.0f, 0);
    D_UPFX_B00C18->unk3C();
    for (i = 0; i < D_UPFX_B00008; i++) {
        pfx = D_UPFX_B00000[i].pfx;
        if (pfx != NULL) {
            inst = D_UPFX_B00000[i].inst;
            if (inst->unk24 > 0 && inst->unk0 == 0 && pfx->id != -1) {
                if (pfx->type == 1) {
                    func_UPFX_03AC8(i, chan);
                } else {
                    func_UPFX_0242C(i, chan);
                }
            }
        }
    }
    D_UPFX_B00C18->unk44(x, y);
    D_UPFX_B00C18->pop();
}

void func_UPFX_02008(s32 slot) {
    Pfx* pfx;
    PfxInst* inst;
    s32 seq;

    inst = D_UPFX_B00000[slot].inst;
    pfx = D_UPFX_B00000[slot].pfx;
    seq = inst->unk28;
    if (seq != 0xFF) {
        D_UPFX_B00C30->unk08(seq, 1, 1, 3, 0, 0);
    }
    inst->unkC = D_UPFX_D00000;
    if (pfx->type == 1) {
        func_UPFX_0374C(slot);
    } else {
        func_UPFX_0211C(slot);
    }
    inst->unk24 = -1;
}

void func_UPFX_020D4(s32 slot) {
    PfxInst* inst = D_UPFX_B00000[slot].inst;

    inst->unkC = D_UPFX_D00000 - inst->unk10 + 1.0f - inst->unk4;
}

void func_UPFX_0211C(s32 slot) {
    PfxInst* inst;
    Pfx* pfx;
    Vec3F* pt;
    s32 i;

    inst = D_UPFX_B00000[slot].inst;
    pfx = D_UPFX_B00000[slot].pfx;
    inst->unk20 = 0;
    inst->unk14 = 0.0f;
    inst->unk4 = 0.0f;
    if (pfx->header->unk0 == 9) {
        pt = D_UPFX_B00000[slot].points;
        for (i = 0; i < pfx->unk10; i++) {
            D_UPFX_B00C14->set(&pt[i], 0.0f, 0.0f, 0.0f);
        }
    }
}

void func_UPFX_021FC(s32 slot, f32 dt) {
    Pfx* pfx;
    PfxInst* inst;
    PfxHeader* hdr;
    Vec3F* pt;
    s32 n;
    s16 i;

    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    hdr = pfx->header;
    pt = D_UPFX_B00000[slot].points;
    switch (hdr->unk8) {
        case 0:
            if (inst->unk10 < 2.0f * hdr->unkC) {
                inst->unk10 = 2.0f * hdr->unkC;
            }
            break;
        case 1:
            if (inst->unk10 < hdr->unkC) {
                inst->unk10 = hdr->unkC;
            }
            break;
    }
    n = inst->unk10 / hdr->unkC;
    if (n <= 0) {
        n = 1;
    }
    inst->unk10 = n * hdr->unkC;
    if (inst->unk24 != 0) {
        if (inst->unk20 >= n - 1) {
            inst->unk22 = 1;
        } else {
            inst->unk22 = 0;
        }
        inst->unk14 += dt;
    } else {
        inst->unk2 = 1;
        return;
    }
    if (hdr->unkC < inst->unk14) {
        inst->unk20++;
        inst->unk14 = 0.0f;
    }
    if (inst->unk2 != 0) {
        inst->unk20 = 1;
        inst->unk2 = 0;
        if (hdr->unk0 == 9) {
            for (i = 0; i < pfx->unk10; i++) {
                D_UPFX_B00C14->set(&pt[i], 0.0f, 0.0f, 0.0f);
            }
        }
        if (hdr->unk8 == 0) {
            inst->unk14 = 0.0f - hdr->unkC;
        } else {
            inst->unk14 = 0.0f;
        }
    }
}

// particle drawing. `pad0` is an unused word at the top of the frame (the ROM's frame has it,
// MEASURED: without it every slot is 4 lower). The empty do-while after `fade = 1.0f;` adds a
// block to the 1.0f range only, so 0.5f outranks it (f24) and 1.0f takes f26 as in the ROM.
void func_UPFX_0242C(s32 slot, s32 chan) {
    s32 pad0;
    s32 tex;
    s32 perFrame;
    Pfx* pfx;
    PfxInst* inst;
    f32 dist;
    f32 near;
    s16 rgba[4];
    Vec3F pos;
    f32 inv;
    f32 ifrac;
    s16 i;
    s16 k;
    f32 t;
    Vec3F a;
    Vec3F dir;
    Vec3F b;
    Vec3F c;
    Mtx4F proj;
    Mtx4F view;
    Mtx4F camera;
    Mtx4F mvp;
    Mtx4F m;
    f32 period;
    f32 base;
    f32 step;
    f32 frac;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    f32 fade;
    Vec3F* pts;
    s16 idx;
    s16 j0;
    s16 j1;
    PfxHeader* hdr;
    f32 fheight;
    f32 fwidth;
    s16* p0;
    s16* p1;
    f32 sa;
    f32 sb;
    f32 mix;
    s32 cx;
    s32 xr;
    s32 cy;
    s32 yr;
    Vec3F e;
    f32 w;
    f32 rot;
    f32 pa;
    f32 pb;
    f32 r;
    f32 size;
    Vec3F up;

    perFrame = 0;
    fade = 1.0f;
    do {} while (0);
    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    pts = D_UPFX_B00000[slot].points;
    hdr = pfx->header;
    if (inst->unkE4 != NULL) {
        inst->unkE4(inst->unkE8);
    }
    if (pfx->unk6 != 0) {
        D_UPFX_B00C1C->setDepthSource(1);
        D_UPFX_B00C24->getProps(chan, 5, &x0, &x1, &y0, &y1, 1, proj, 2, view, 3, camera, 0);
        D_UPFX_B00C10->rotate(proj, -1.5707963f, 'x');
        D_UPFX_B00C10->mulBA(mvp, proj, view);
        fheight = y1 - y0;
        fwidth = x1 - x0;
    } else {
        D_UPFX_B00C24->getProps(chan, 3, camera, 0);
        D_UPFX_B00C10->invertTranslationRotation(view, inst->unk80);
        D_UPFX_B00C10->mulBA(view, view, camera);
    }
    dir.x = inst->unk80[3][0] - camera[3][0];
    dir.y = inst->unk80[3][1] - camera[3][1];
    dir.z = inst->unk80[3][2] - camera[3][2];
    dist = D_UPFX_B00C14->length(&dir);
    if (dist < 0.1f) {
        return;
    }
    if (inst->unk7C < dist) {
        return;
    }
    near = inst->unk7C * 0.8f;
    if (near < dist) {
        fade = (inst->unk7C - dist) / (inst->unk7C - near);
    }
    inv = 1.0f / dist;
    dir.x *= inv;
    dir.y *= inv;
    dir.z *= inv;
    if (pfx->unk6 == 0) {
        if (hdr->unk0 == 8) {
            if (pfx->unk24 == 1) {
                D_UPFX_B00C14->set(&a, 0.0f, pfx->unk12, 0.0f);
                D_UPFX_B00C14->set(&b, pfx->unk12, 0, 0.0f);
            } else {
                D_UPFX_B00C14->set(&a, 0.0f, 0.0f, pfx->unk12);
                D_UPFX_B00C10->transform(view, &a, &a);
                D_UPFX_B00C14->set(&b, pfx->unk12, 0, 0.0f);
                D_UPFX_B00C10->transform(view, &b, &b);
            }
        }
        D_UPFX_B00C10->setIdentity(m);
        D_UPFX_B00C10->scale(m, inst->unk70.x * (1.0f / pfx->unk12), inst->unk70.y * (1.0f / pfx->unk12),
                             inst->unk70.z * (1.0f / pfx->unk12));
        D_UPFX_B00C10->unk08(view, inst->unk80);
        D_UPFX_B00C10->push(view, 1);
        D_UPFX_B00C10->push(m, 0);
    }
    if (inst->unk2C != 0xFFF) {
        tex = inst->unk2C;
    } else if (inst->unk28 != 0xFF) {
        if (inst->unk2A & 1) {
            tex = D_UPFX_B00C30->getTexture(inst->unk28);
        } else {
            perFrame = 1;
        }
        if (inst->unk2A & 4) {
            D_UPFX_B00C1C->unk44(0.0f, 0.0f, 0.0f, D_UPFX_B00C30->unk24(inst->unk28));
        }
    } else {
        tex = 0xFFF;
    }
    D_UPFX_B00C18->setFlags(pfx->unk8);
    D_UPFX_B00C18->clearFlags(pfx->unkC);
    period = hdr->unkC * hdr->unk4;
    base = inst->unk14 * hdr->unk4;
    step = hdr->unkC / pfx->unk10;
    for (i = 0; i < pfx->unk10; i++) {
        if (hdr->unk8 == 0) {
            t = (inst->unk14 + step * i) * hdr->unk4;
            if (period < t) {
                t -= period;
                if (inst->unk22 != 0) {
                    continue;
                }
            } else if (t < 0) {
                t = 0;
            }
        } else {
            t = base;
        }
        k = t;
        idx = k * pfx->unk10 + i;
        frac = t - k;
        ifrac = 1.0f - frac;
        j0 = idx * hdr->unk0;
        j1 = (idx + pfx->unk10) * hdr->unk0;
        p0 = &pfx->data[j0];
        p1 = &pfx->data[j1];
        switch (pfx->unk1E) {
            default:
            case 1:
                rgba[0] = pfx->colR;
                rgba[1] = pfx->colG;
                rgba[2] = pfx->colB;
                break;
            case 3:
                rgba[0] = p0[3] * ifrac + p1[3] * frac;
                rgba[1] = p0[4] * ifrac + p1[4] * frac;
                rgba[2] = p0[5] * ifrac + p1[5] * frac;
                rgba[0] = rgba[0] * pfx->colR / 255;
                rgba[1] = rgba[1] * pfx->colG / 255;
                rgba[2] = rgba[2] * pfx->colB / 255;
                break;
            case 4:
                rgba[0] = p0[3] * ifrac + p1[3] * frac;
                rgba[1] = p0[4] * ifrac + p1[4] * frac;
                rgba[2] = p0[5] * ifrac + p1[5] * frac;
                mix = 1.0f - pfx->unk20;
                rgba[0] = rgba[0] * mix + pfx->colR * pfx->unk20;
                rgba[1] = rgba[1] * mix + pfx->colG * pfx->unk20;
                rgba[2] = rgba[2] * mix + pfx->colB * pfx->unk20;
                break;
            case 0:
                rgba[0] = p0[3] * ifrac + p1[3] * frac;
                rgba[1] = p0[4] * ifrac + p1[4] * frac;
                rgba[2] = p0[5] * ifrac + p1[5] * frac;
                break;
        }
        sa = ifrac * 0.001f;
        sb = frac * 0.001f;
        pa = sa;
        pb = sb;
        w = p0[7] * pa + p1[7] * pb;
        if (hdr->unk0 == 9) {
            rot = p0[8] * pa + p1[8] * pb;
        } else {
            rot = -1.0f;
        }
        if (p1[7] == 0) {
            p1[6] = 0;
            pa = 0.001f;
            pb = 0.0f;
        }
        rgba[3] = p0[6] * ifrac + p1[6] * frac;
        rgba[3] = MIN(inst->unk26, rgba[3] * pfx->colA * 0.00392f * inst->unk1C * fade);
        pos.x = p0[0] * pa + p1[0] * pb + inst->unkC0.x;
        pos.y = p0[1] * pa + p1[1] * pb + inst->unkC0.y;
        pos.z = p0[2] * pa + p1[2] * pb + inst->unkC0.z;
        if (pfx->unk6 != 0) {
            pos.x = inst->unk80[3][0] + pos.x * inst->unk70.x;
            pos.y = inst->unk80[3][1] + pos.y * inst->unk70.y;
            pos.z = inst->unk80[3][2] + pos.z * inst->unk70.z;
            inv = D_UPFX_B00C10->project(mvp, &e, &pos);
            size = 0.5f * w;
            if (e.z < 0.0f) {
                e.z = 0.0f;
            }
            if (!(inv < 1e-05) || !(inv > -1e-05)) {
                inv = 1.0f / inv;
            } else {
                inv = 1.0f;
            }
            r = size * inv * fwidth;
            e.x *= inv;
            e.y *= inv;
            e.z *= inv;
            cx = x0 + (e.x + 1.0f) * fwidth * 0.5f + 0.5f;
            cy = y0 + (e.y + 1.0f) * fheight * 0.5f + 0.5f;
            xr = cx + r * inst->unk70.x;
            if (xr < x0) {
                continue;
            }
            yr = cy + r * inst->unk70.z;
            if (yr < y0) {
                continue;
            }
            cx = cx - r * inst->unk70.x;
            if (x1 < cx) {
                continue;
            }
            cy = cy - r * inst->unk70.z;
            if (y1 < cy) {
                continue;
            }
            if (perFrame) {
                tex = D_UPFX_B00C30->getFrameTexture(inst->unk28, i);
            }
            D_UPFX_B00C18->setTexture(tex);
            D_UPFX_B00C1C->unk40(rgba[0], rgba[1], rgba[2], rgba[3]);
            if (pfx->unk8 & 0x200000) {
                D_UPFX_B00C1C->setPrimDepth((u32)(e.z * 32736.0f));
            }
            D_UPFX_B00C18->rect(cx, xr, cy, yr, 0, 1.0f, 0.0f, 1.0f);
        } else {
            if (hdr->unk0 == 9) {
                D_UPFX_B00C14->sub(&c, &pos, &pts[i]);
                D_UPFX_B00C14->normal(&c, &c);
                D_UPFX_B00C14->scale(&a, &c, pfx->unk12 * rot);
                if (pfx->unk24 == 1) {
                    D_UPFX_B00C14->set(&up, 0, 0, 1);
                    D_UPFX_B00C14->cross(&b, &c, &up);
                } else {
                    D_UPFX_B00C14->cross(&b, &c, &dir);
                }
                D_UPFX_B00C14->normal(&b, &b);
                D_UPFX_B00C14->scale(&b, &b, pfx->unk12);
                D_UPFX_B00C14->copy(&pts[i], &pos);
            }
            D_UPFX_B00C14->scale(&pos, &pos, pfx->unk12);
            if (perFrame) {
                tex = D_UPFX_B00C30->getFrameTexture(inst->unk28, i);
            }
            D_UPFX_B00C18->setTexture(tex);
            func_UPFX_04A60(&pos, &a, &b, inst->unk6E ? -w : w, w, inst->tc[i % 4].st, rgba);
        }
    }
    if (pfx->unk6 != 0) {
        D_UPFX_B00C1C->setDepthSource(0);
    }
    D_UPFX_B00C10->pop();
}

void func_UPFX_0374C(s32 slot) {
    PfxInst* inst;
    Pfx* pfx;
    Vec3F* pt;
    s32 i;

    inst = D_UPFX_B00000[slot].inst;
    pfx = D_UPFX_B00000[slot].pfx;
    pt = D_UPFX_B00000[slot].points;
    inst->unk22 = -1;
    inst->unk14 = 0;
    for (i = 0; i < pfx->anim->count; i++) {
        D_UPFX_B00C14->set(&pt[i], 0.0f, 0.0f, 0.0f);
    }
}

void func_UPFX_0381C(s32 slot, f32 value) {
    Pfx* pfx = D_UPFX_B00000[slot].pfx;
    PfxAnim* anim = pfx->anim;

    anim->unk18 = value;
}

void func_UPFX_03848(s32 slot, f32* values, s16 count) {
    Pfx* pfx = D_UPFX_B00000[slot].pfx;
    PfxAnim* anim = pfx->anim;

    anim->unk8 = (count < anim->count) ? count : anim->count;
    anim->values = values;
}

void func_UPFX_03898(s32 slot) {
    f32 dt;
    PfxInst* inst;
    Vec3F* pt;
    PfxAnim* anim;
    s16 i;

    dt = D_UPFX_B00C1C->getFrameTime();
    inst = D_UPFX_B00000[slot].inst;
    pt = D_UPFX_B00000[slot].points;
    anim = D_UPFX_B00000[slot].pfx->anim;
    if (inst->unk22 == -1) {
        inst->unk22 = 0;
        inst->unk20 = 0;
        inst->unkCC.x = inst->unk80[3][0];
        inst->unkCC.y = inst->unk80[3][1];
        inst->unkCC.z = inst->unk80[3][2];
        return;
    }
    if (inst->unk22 < anim->count && inst->unk20 == 0) {
        inst->unk22++;
    }
    i = inst->unk22 - 1;
    inst->unkCC.x -= inst->unk80[3][0] - inst->unkD8.x * dt;
    inst->unkCC.y -= inst->unk80[3][1] - inst->unkD8.y * dt;
    inst->unkCC.z -= inst->unk80[3][2] - inst->unkD8.z * dt;
    for (; i > 0; i--) {
        D_UPFX_B00C14->copy(&pt[i], &pt[i - 1]);
        D_UPFX_B00C14->add(&pt[i], &pt[i], &inst->unkCC);
    }
    D_UPFX_B00C14->set(&pt[0], 0.0f, 0.0f, 0);
    inst->unkCC.x = inst->unk80[3][0];
    inst->unkCC.y = inst->unk80[3][1];
    inst->unkCC.z = inst->unk80[3][2];
    inst->unk14 += inst->unk18;
    if (inst->unk14 >= anim->count - 1) {
        inst->unk14 -= anim->count - 1;
    }
}

// trail drawing. `pad0` is an unused word at the top of the frame and `pad1`, `pad2` two unused
// words at the bottom of the named locals (MEASURED: without pad0 every slot is 4 lower, without
// pad1 and pad2 every named local is 8 lower; the temporaries below them do not move). The empty
// do-while before the length call adds a block to the range of `anim` only, so the FVEC table
// address outranks it (s6) and `anim` takes s7 as in the ROM.
void func_UPFX_03AC8(s32 slot, s32 chan) {
    s32 pad0;
    s32 tex;
    s32 perFrame;
    PfxInst* inst;
    Vec3F pos;
    Vec3F a;
    Vec3F dir;
    Vec3F b;
    Pfx* pfx;
    PfxAnim* anim;
    f32 dist;
    f32 near;
    f32 inv;
    f32 step;
    f32 s;
    s16 rgba[4];
    Mtx4F proj;
    Mtx4F mvp;
    Mtx4F camera;
    Mtx4F view;
    Mtx4F m;
    f32 t;
    f32 fade;
    f32 size;
    s32 k;
    f32 u;
    f32 frac;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 width;
    s32 height;
    Vec3F* pts;
    f32 ifrac;
    f32 w;
    f32 f;
    f32 g;
    f32 r;
    Vec3F e;
    s32 cx;
    s32 xr;
    s32 cy;
    s32 yr;
    f32 pw;
    s16 i;
    s16 j;
    s32 pad1;
    s32 pad2;

    perFrame = 0;
    fade = 1.0f;
    pfx = D_UPFX_B00000[slot].pfx;
    inst = D_UPFX_B00000[slot].inst;
    pts = D_UPFX_B00000[slot].points;
    anim = pfx->anim;
    if (inst->unk22 < 2) {
        return;
    }
    if (pfx->unk6 != 0) {
        D_UPFX_B00C1C->setDepthSource(1);
        D_UPFX_B00C24->getProps(chan, 5, &x0, &x1, &y0, &y1, 1, proj, 2, view, 3, camera, 0);
        D_UPFX_B00C10->rotate(proj, -1.5707963f, 'x');
        D_UPFX_B00C10->mulBA(mvp, proj, view);
        height = y1 - y0;
        width = x1 - x0;
    } else {
        D_UPFX_B00C24->getProps(chan, 3, camera, 0);
        D_UPFX_B00C10->invertTranslationRotation(view, inst->unk80);
        D_UPFX_B00C10->mulBA(view, view, camera);
    }
    dir.x = inst->unk80[3][0] - camera[3][0];
    dir.y = inst->unk80[3][1] - camera[3][1];
    dir.z = inst->unk80[3][2] - camera[3][2];
    do {} while (0);
    dist = D_UPFX_B00C14->length(&dir);
    if (dist < 0.1f) {
        return;
    }
    if (inst->unk7C < dist) {
        return;
    }
    near = inst->unk7C * 0.8f;
    if (near < dist) {
        fade = (inst->unk7C - dist) / (inst->unk7C - near);
    }
    inv = 1.0f / dist;
    dir.x *= inv;
    dir.y *= inv;
    dir.z *= inv;
    if (pfx->unk6 == 0) {
        if (pfx->unk24 == 1) {
            D_UPFX_B00C14->set(&a, 0.0f, 1.0f, 0.0f);
            D_UPFX_B00C14->set(&b, 1.0f, 0, 0.0f);
            D_UPFX_B00C14->mul(&a, &a, &inst->unk70);
            D_UPFX_B00C14->scale(&a, &a, pfx->unk12);
            D_UPFX_B00C14->mul(&b, &b, &inst->unk70);
            D_UPFX_B00C14->scale(&b, &b, pfx->unk12);
        } else if (pfx->unk24 == 0) {
            D_UPFX_B00C14->set(&a, 0.0f, 0.0f, 1.0f);
            D_UPFX_B00C10->transform(view, &a, &a);
            D_UPFX_B00C14->normal(&a, &a);
            D_UPFX_B00C14->set(&b, 1.0f, 0, 0.0f);
            D_UPFX_B00C10->transform(view, &b, &b);
            D_UPFX_B00C14->normal(&b, &b);
            D_UPFX_B00C14->mul(&a, &a, &inst->unk70);
            D_UPFX_B00C14->scale(&a, &a, pfx->unk12);
            D_UPFX_B00C14->mul(&b, &b, &inst->unk70);
            D_UPFX_B00C14->scale(&b, &b, pfx->unk12);
        }
        D_UPFX_B00C10->setIdentity(m);
        s = 1.0f / pfx->unk12;
        D_UPFX_B00C10->scale(m, s, s, s);
        m[3][0] = inst->unk80[3][0];
        m[3][1] = inst->unk80[3][1];
        m[3][2] = inst->unk80[3][2];
        D_UPFX_B00C10->unk08(m, m);
        D_UPFX_B00C10->push(m, 1);
    }
    if (inst->unk2C != 0xFFF) {
        tex = inst->unk2C;
    } else if (inst->unk28 != 0xFF) {
        if (inst->unk2A & 1) {
            tex = D_UPFX_B00C30->getTexture(inst->unk28);
        } else {
            perFrame = 1;
        }
        if (inst->unk2A & 4) {
            D_UPFX_B00C1C->unk44(0.0f, 0.0f, 0.0f, D_UPFX_B00C30->unk24(inst->unk28));
        }
    } else {
        tex = 0xFFF;
    }
    D_UPFX_B00C18->setFlags(pfx->unk8);
    D_UPFX_B00C18->clearFlags(pfx->unkC);
    step = (f32)(anim->count - 1) / pfx->unk10;
    for (i = 0; i < pfx->unk10; i++) {
        t = inst->unk14 + step * i;
        if (anim->count - 1 <= t) {
            t -= anim->count - 1;
        }
        k = t;
        j = k;
        u = t / inst->unk22;
        frac = t - j;
        ifrac = 1.0f - frac;
        if (k < inst->unk22 - 1) {
            if (j < anim->unk8 - 1) {
                w = (anim->values[j] * ifrac + anim->values[j + 1] * frac) * (0.01f * anim->unkA);
            } else {
                w = anim->unkA * 0.01f;
            }
            pos.x = pts[j].x * ifrac + pts[j + 1].x * frac + inst->unkC0.x;
            pos.y = pts[j].y * ifrac + pts[j + 1].y * frac + inst->unkC0.y;
            pos.z = pts[j].z * ifrac + pts[j + 1].z * frac + inst->unkC0.z;
            D_UPFX_B00C14->addScaled(&pos, &pos, anim->unk18 * u, &D_UPFX_B00010[i]);
            if (pfx->unk24 == 2) {
                D_UPFX_B00C14->sub(&a, &pts[j], &pts[j + 1]);
                D_UPFX_B00C14->cross(&b, &a, &dir);
                D_UPFX_B00C14->normal(&b, &b);
                D_UPFX_B00C14->mul(&a, &a, &inst->unk70);
                D_UPFX_B00C14->mul(&b, &b, &inst->unk70);
                D_UPFX_B00C14->scale(&a, &a, pfx->unk12);
                D_UPFX_B00C14->scale(&b, &b, pfx->unk12);
            }
            f = 3.0f * u;
            if (f > 1.0f) {
                f = 1.0f;
            }
            g = 1.0f - f;
            rgba[0] = pfx->colR * f + anim->colR * g;
            rgba[1] = pfx->colG * f + anim->colG * g;
            rgba[2] = pfx->colB * f + anim->colB * g;
            rgba[3] = (1.0f - u) * (pfx->colA * f + anim->colA * g) * inst->unk1C * fade;
            if (inst->unk26 < rgba[3]) {
                rgba[3] = inst->unk26;
            }
            size = anim->unkC * 0.01f * w;
            if (pfx->unk6 != 0) {
                pos.x = inst->unk80[3][0] + pos.x;
                pos.y = inst->unk80[3][1] + pos.y;
                pos.z = inst->unk80[3][2] + pos.z;
                pw = D_UPFX_B00C10->project(mvp, &e, &pos);
                if (e.z < 0.0f) {
                    e.z = 0.0f;
                }
                if (pw != 0.0f) {
                    inv = 1.0f / pw;
                } else {
                    inv = 1.0f;
                }
                r = w * 0.5 * inv * width;
                e.x *= inv;
                e.y *= inv;
                e.z *= inv;
                cx = x0 + (e.x + 1.0f) * width * 0.5f + 0.5f;
                cy = y0 + (e.y + 1.0f) * height * 0.5f + 0.5f;
                xr = cx + r * inst->unk70.x;
                if (xr < x0) {
                    continue;
                }
                yr = cy + r * inst->unk70.z;
                if (yr < y0) {
                    continue;
                }
                cx = cx - r * inst->unk70.x;
                if (x1 < cx) {
                    continue;
                }
                cy = cy - r * inst->unk70.z;
                if (y1 < cy) {
                    continue;
                }
                if (perFrame) {
                    tex = D_UPFX_B00C30->getFrameTexture(inst->unk28, i);
                }
                D_UPFX_B00C18->setTexture(tex);
                D_UPFX_B00C1C->unk40(rgba[0], rgba[1], rgba[2], rgba[3]);
                if (pfx->unk8 & 0x200000) {
                    D_UPFX_B00C1C->setPrimDepth((u32)(e.z * 32736.0f));
                }
                D_UPFX_B00C18->rect(cx, xr, cy, yr, 0, 1.0f, 0.0f, 1.0f);
            } else {
                D_UPFX_B00C14->scale(&pos, &pos, pfx->unk12);
                if (perFrame) {
                    tex = D_UPFX_B00C30->getFrameTexture(inst->unk28, i);
                }
                D_UPFX_B00C18->setTexture(tex);
                func_UPFX_04A60(&pos, &a, &b, inst->unk6E ? -size : size, w, inst->tc[i % 4].st, rgba);
            }
        }
    }
    D_UPFX_B00C10->pop();
    if (pfx->unk6 != 0) {
        D_UPFX_B00C1C->setDepthSource(0);
    }
}

void func_UPFX_04A60(Vec3F* pos, Vec3F* a, Vec3F* b, f32 sa, f32 sb, s16* st, s16* rgba) {
    s16 v[9];
    f32 ha;
    f32 hb;
    f32 ux;
    f32 uy;
    f32 uz;
    f32 wx;
    f32 wy;
    f32 wz;

    ha = -0.5f * sa;
    ux = a->x * ha;
    uy = a->y * ha;
    uz = a->z * ha;
    hb = 0.866f * sb;
    wx = b->x * hb;
    wy = b->y * hb;
    wz = b->z * hb;
    v[0] = pos->x + a->x * sa;
    v[1] = pos->y + a->y * sa;
    v[2] = pos->z + a->z * sa;
    v[3] = pos->x + ux + wx;
    v[4] = pos->y + uy + wy;
    v[5] = pos->z + uz + wz;
    v[6] = pos->x + ux - wx;
    v[7] = pos->y + uy - wy;
    v[8] = pos->z + uz - wz;
    D_UPFX_B00C1C->unk40(rgba[0], rgba[1], rgba[2], rgba[3]);
    D_UPFX_B00C2C->beginPoly();
    D_UPFX_B00C2C->vertex(v[0], v[1], v[2], st[0], st[1], rgba[0], rgba[1], rgba[2], rgba[3]);
    D_UPFX_B00C2C->vertex(v[3], v[4], v[5], st[2], st[3], rgba[0], rgba[1], rgba[2], rgba[3]);
    D_UPFX_B00C2C->vertex(v[6], v[7], v[8], st[4], st[5], rgba[0], rgba[1], rgba[2], rgba[3]);
    D_UPFX_B00C2C->endPoly();
}

void func_UPFX_04D2C(void) {
}

// module descriptor: interface size 0x50, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(UpfxInterface*);
} D_UPFX_D00054 = { 0x50, 0, func_UPFX_00000 };

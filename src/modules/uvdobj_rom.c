// uvdobj_rom.o: engine display object module (DOBJ)
// A relative of Pilotwings 64's src/kernel/dobj.c (uvDobjModel, uvDobjProps, uvDobjPosm,
// uvDobjGetPosm, uvDobjState, uvDobjAllocIdx, uvDobj_80217B4C, uvDobj_802180DC), reworked for
// run-time sized object tables and per-object part matrices (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md).
#include "common.h"
#include "macros.h"

// IDO varargs (the compiler's own stdarg.h, as in Pilotwings 64's include/libc/stdarg.h)
typedef char *va_list;
#define _FP 1
#define _INT 0
#define _STRUCT 2
#define _VA_FP_SAVE_AREA 0x10
#define _VA_ALIGN(p, a) (((unsigned int)(((char *)p) + ((a) > 4 ? (a) : 4) - 1)) & -((a) > 4 ? (a) : 4))
#define va_start(vp, parmN) (vp = ((va_list)&parmN + sizeof(parmN)))
#define __va_stack_arg(list, mode)                                       \
    (                                                                    \
        ((list) = (char *)_VA_ALIGN(list, __builtin_alignof(mode)) +     \
                  _VA_ALIGN(sizeof(mode), 4)),                           \
        (((char *)list) - (_VA_ALIGN(sizeof(mode), 4) - sizeof(mode))))
#define __va_double_arg(list, mode)                                                                    \
    (                                                                                                  \
        (((long)list & 0x1)                                                                            \
             ? (list = (char *)((long)list + 7), (char *)((long)list - 6 - _VA_FP_SAVE_AREA))          \
             : (((long)list & 0x2)                                                                     \
                    ? (list = (char *)((long)list + 10), (char *)((long)list - 24 - _VA_FP_SAVE_AREA)) \
                    : __va_stack_arg(list, mode))))
#define va_arg(list, mode) ((mode *)(((__builtin_classof(mode) == _FP &&          \
                                       __builtin_alignof(mode) == sizeof(double)) \
                                          ? __va_double_arg(list, mode)           \
                                          : __va_stack_arg(list, mode))))[-1]
#define va_end(__list)

typedef struct {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    f32 x, y, z;
} Vec3F;

// graphics state block drawn by the STAT module
typedef struct {
    s32 unk0;
    s32 state;
    u8 pad8[0x10];
} GfxStateBlock; // size 0x18

typedef struct {
    GfxStateBlock *states; // 0x00
    u8 stateCount;         // 0x04
    u8 mtxIdx;             // 0x05
    u8 depth;              // 0x06
    u8 flags;              // 0x07
    u8 pad8[0x18];
    u8 lighting;           // 0x20
    u8 pad21[0xB];
} ModelPart; // size 0x2C

typedef struct {
    ModelPart *parts; // 0x00
    u8 pad4[4];
    u8 partCount;     // 0x08
    u8 billboard;     // 0x09
    u8 padA[2];
} ModelLod; // size 0xC

// UVMD asset
typedef struct {
    ModelLod *lods; // 0x00
    u8 unk4;
    u8 flags;       // 0x05
    u8 mtxCount;    // 0x06
    u8 unk7;        // 0x07
    Mtx4F *mtxs;    // 0x08
    f32 radius;     // 0x0C
    f32 scale;      // 0x10
} Model;

typedef struct DobjObj {
    u16 modelId;   // 0x00
    s16 light;     // 0x02
    u8 state;      // 0x04
    u8 used;       // 0x05
    u8 lod;        // 0x06
    u8 unk7;       // 0x07
    f32 dx;        // 0x08
    f32 dy;        // 0x0C
    f32 radius;    // 0x10
    s32 hidden;    // 0x14
    u8 pad18[2];
    s16 mtxCount;  // 0x1A
    Mtx4F *mtx;    // 0x1C
    void (*preDraw)(s32);  // 0x20
    void (*postDraw)(s32); // 0x24
    s32 preArg;    // 0x28
    s32 postArg;   // 0x2C
} DobjObj; // size 0x30

typedef struct {
    f32 v[4];
} Quat;

// light description handed to the LGHT module
typedef struct {
    u8 pad0[0x24];
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
} LightDesc;

// object table configuration returned by func_80003B64(10)
typedef struct {
    s32 maxObjs;
    s32 unk4;
    s32 unk8;
} DobjConfig;

// interface table of the FMTX module (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    void (*unk08)(Mtx4F *dst, Mtx4F *src);
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[8];
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[13];
    void (*unk68)(Mtx4F *m, u16 flags);
    void *unk6C;
    void (*pop)(void);
} FmtxInterface;

// interface table of the MATH module (uvmath_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of the QUAT module
typedef struct {
    void *unk00;
    void (*fromMtx)(Quat *dst, Mtx4F *src);
} QuatInterface;

// interface table of the FVEC module (uvfvec_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    s32 (*normal)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of the STAT module (uvgfxstate_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    void (*lookAt)(Mtx4F *m, s32 arg1);
    void *unk0C[11];
    void (*draw)(GfxStateBlock *blk);
    void *unk3C[12];
    void (*unk6C)(void);
} StatInterface;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    Gfx **(*getDl)(void);
    void *unk0C[23];
    void *(*unk68)(void);
    void *(*unk6C)(void);
    void *unk70[6];
    s32 (*width)(void);
} GmgrInterface;

// interface table of the MODL module (uvmodel_rom.o), as far as this module uses it
typedef struct {
    void *unk00[7];
    u8 (*lodIndex)(Model *mdl, f32 dist);
    s32 (*sphereTest)(f32 x, f32 y, f32 z, f32 r, s32 arg4, ModelPart *part, Model *mdl);
    s32 (*segmentTest)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 arg6, ModelPart *part, Model *mdl);
    s32 (*test)(f32 x, f32 y, f32 z, s32 arg3, ModelPart *part);
    void *unk2C[2];
    void (*begin)(void);
    s32 (*unk38)(void);
    void (*push)(Mtx4F *m);
    void (*pop)(void);
} ModlInterface;

// interface table of the CHAN module (uvchannel_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void (*get)(s32 id, ...);
    void *unk08[9];
    s32 (*visible)(s32 id, f32 x, f32 y, f32 z, f32 r);
} ChanInterface;

// interface table of the CBCK module (uvcback_rom.o), as far as this module uses it
typedef struct {
    void *unk00[4];
    void (*add)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of the QERY module, as far as this module uses it
typedef struct {
    void *unk00;
    f32 *(*unk04)(void);
    s32 *(*unk08)(void);
    Vec3F *(*unk0C)(void);
    s32 (*unk10)(void);
    s32 *(*unk14)(void);
    s32 *(*unk18)(void);
    s32 *(*unk1C)(void);
    void (*unk20)(void);
    void *unk24[6];
    s32 *(*unk3C)(void);
} QeryInterface;

// interface table of the ISCT module (uvintersect_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    s32 (*segment)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, s32 *);
    s32 (*sphere)(f32, f32, f32, f32, f32, f32, f32);
    s32 (*spheres)(f32, f32, f32, f32, f32, f32, f32, f32);
    s32 (*capsule)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32);
} IsctInterface;

// interface table of the TERR module (uvterra_rom.o), as far as this module uses it
typedef struct {
    void *unk00[43];
    void (*unkAC)(s32, s32, f32, f32, void (*)(s32, DobjObj *), DobjObj *, f32);
} TerrInterface;

// interface table of the LGHT module (uvlight_rom.o), as far as this module uses it
typedef struct {
    void *unk00[10];
    s16 (*add)(LightDesc *desc);
    void (*remove)(s32 id);
    void (*unk30)(s32 id);
} LghtInterface;

// interface table this module fills (COMM header size 0x68)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, s32);
    s32 (*unk08)(s32, s32, s32);
    void (*unk0C)(void);
    void (*unk10)(s32, s32);
    void (*unk14)(s32, s32);
    u16 (*unk18)(s32);
    void (*unk1C)(s32, ...);
    void (*unk20)(s32, ...);
    void (*unk24)(s32, s32, Mtx4F *);
    void (*unk28)(s32, s32, Mtx4F *);
    void (*unk2C)(s32, s32);
    void (*unk30)(s32, s32);
    u8 (*unk34)(s32);
    void (*unk38)(s32, s32);
    s32 (*unk3C)(void);
    void (*unk40)(s32);
    void (*unk44)(s32, f32);
    s32 (*unk48)(f32, f32, f32);
    s32 (*unk4C)(f32, f32, f32, f32, f32, f32, f32, s32 **);
    s32 (*unk50)(f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
    s32 (*unk54)(f32, f32, f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
    s32 (*unk58)(s32, Quat *, u8 *);
    void (*unk5C)(s32, s32, s32, s32);
    u16 (*unk60)(s32 **);
    s32 *unk64;
} DobjInterface;

extern void func_800019A8(void *iface);
extern void *func_80001724(s32 tag, s32 index);
extern void *_uvMemAllocAlign8(s32 size);
extern void func_800031A8(void *ptr);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern DobjConfig *func_80003B64(s32 arg0);
extern void uvMemSet(void *dst, u8 value, u32 size);
extern u32 osVirtualToPhysical(void *addr);

static s32 D_DOBJ_B00000;
static DobjObj *D_DOBJ_B00004;
static s32 *D_DOBJ_B00008;
static u16 D_DOBJ_B0000C;
static s16 D_DOBJ_B0000E;
static s32 D_DOBJ_B00010;
static s32 D_DOBJ_B00014;
static s32 D_DOBJ_B00018;
static s32 D_DOBJ_B0001C;
static f32 *D_DOBJ_B00020;
static s32 *D_DOBJ_B00024;
static Vec3F *D_DOBJ_B00028;
static s32 *D_DOBJ_B0002C;
static s32 *D_DOBJ_B00030;
static s32 *D_DOBJ_B00034;
static f32 *D_DOBJ_B00038;
static s32 D_DOBJ_B0003C;
static s32 D_DOBJ_B00040;
static s32 D_DOBJ_B00044;
static s32 *D_DOBJ_B00048;
static FmtxInterface *D_DOBJ_B0004C;
static QuatInterface *D_DOBJ_B00050;
static FvecInterface *D_DOBJ_B00054;
static void *D_DOBJ_B00058;
static StatInterface *D_DOBJ_B0005C;
static GmgrInterface *D_DOBJ_B00060;
static ModlInterface *D_DOBJ_B00064;
static MathInterface *D_DOBJ_B00068;
static ChanInterface *D_DOBJ_B0006C;
static CbckInterface *D_DOBJ_B00070;
static QeryInterface *D_DOBJ_B00074;
static IsctInterface *D_DOBJ_B00078;
static TerrInterface *D_DOBJ_B0007C;
static LghtInterface *D_DOBJ_B00080;

void func_DOBJ_00544(s32 first, s32 last);
s32 func_DOBJ_00558(s32 arg0, s32 arg1, s32 arg2);
void func_DOBJ_0056C(s32 arg0);
void func_DOBJ_005C4(void);
void func_DOBJ_00704(s32 id, s32 modelId);
void func_DOBJ_00770(s32 id, s32 modelId);
u16 func_DOBJ_00A00(s32 id);
void func_DOBJ_00A20(s32 id, ...);
void func_DOBJ_00C7C(s32 id, ...);
void func_DOBJ_00D5C(s32 id, s32 part, Mtx4F *src);
void func_DOBJ_00EC0(s32 id, s32 part, Mtx4F *dst);
void func_DOBJ_00FF0(s32 id, s32 state);
void func_DOBJ_01028(s32 id, s32 flags);
u8 func_DOBJ_01074(s32 id);
void func_DOBJ_010B4(s32 id, s32 flags);
s32 func_DOBJ_01104(void);
void func_DOBJ_011CC(s32 id);
void func_DOBJ_01210(s32 arg0);
void func_DOBJ_01240(s32 arg0, s32 arg1);
void func_DOBJ_01598(s32 id, f32 scale);
void func_DOBJ_015C0(s32 arg0, DobjObj *obj);
void func_DOBJ_01ABC(s32 arg0, DobjObj *obj);
s32 func_DOBJ_01F14(f32 x, f32 y, f32 z);
s32 func_DOBJ_02138(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 r, s32 **out);
s32 func_DOBJ_02420(f32 x, f32 y, f32 z, f32 r, s32 **ids, f32 **dists, Vec3F **dirs);
s32 func_DOBJ_02870(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 **ids, f32 **dists, Vec3F **dirs);
s16 func_DOBJ_02D68(f32 x, f32 y, f32 z, f32 r, DobjObj *obj);
s16 func_DOBJ_03054(f32 x, f32 y, f32 z, DobjObj *obj);
s16 func_DOBJ_032DC(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, DobjObj *obj);
s32 func_DOBJ_0359C(s32 id, Quat *dst, u8 *idx);
void func_DOBJ_0368C(void);
void func_DOBJ_038C4(s32 id, s32 arg1, s32 arg2, s32 arg3);
u16 func_DOBJ_03954(s32 **list);

void func_DOBJ_00000(DobjInterface *iface) {
    DobjConfig *cfg;
    s32 i;

    func_800019A8(iface);
    iface->unk04 = func_DOBJ_00544;
    iface->unk08 = func_DOBJ_00558;
    iface->unk0C = func_DOBJ_0056C;
    iface->unk10 = func_DOBJ_00704;
    iface->unk14 = func_DOBJ_00770;
    iface->unk18 = func_DOBJ_00A00;
    iface->unk1C = func_DOBJ_00A20;
    iface->unk20 = func_DOBJ_00C7C;
    iface->unk24 = func_DOBJ_00D5C;
    iface->unk00 = func_DOBJ_005C4;
    iface->unk28 = func_DOBJ_00EC0;
    iface->unk50 = func_DOBJ_02420;
    iface->unk2C = func_DOBJ_00FF0;
    iface->unk54 = func_DOBJ_02870;
    iface->unk30 = func_DOBJ_01028;
    iface->unk58 = func_DOBJ_0359C;
    iface->unk34 = func_DOBJ_01074;
    iface->unk5C = func_DOBJ_038C4;
    iface->unk38 = func_DOBJ_010B4;
    iface->unk60 = func_DOBJ_03954;
    iface->unk3C = func_DOBJ_01104;
    iface->unk40 = func_DOBJ_011CC;
    iface->unk44 = func_DOBJ_01598;
    iface->unk48 = func_DOBJ_01F14;
    iface->unk4C = func_DOBJ_02138;
    iface->unk64 = &D_DOBJ_B00000;
    cfg = func_80003B64(10);
    if (cfg == NULL) {
        D_DOBJ_B00010 = 100;
        D_DOBJ_B00018 = 100;
        D_DOBJ_B0001C = 300;
    } else {
        if (cfg->maxObjs != 0) {
            D_DOBJ_B00010 = cfg->maxObjs;
        } else {
            D_DOBJ_B00010 = 100;
        }
        if (cfg->unk4 != 0) {
            D_DOBJ_B00018 = cfg->unk4;
        } else {
            D_DOBJ_B00018 = 100;
        }
        if (cfg->unk8 != 0) {
            D_DOBJ_B0001C = cfg->unk8;
        } else {
            D_DOBJ_B0001C = 300;
        }
    }
    D_DOBJ_B00058 = func_80003520('IMTX');
    D_DOBJ_B0004C = func_80003520('FMTX');
    D_DOBJ_B00050 = func_80003520('QUAT');
    D_DOBJ_B00054 = func_80003520('FVEC');
    D_DOBJ_B0005C = func_80003520('STAT');
    D_DOBJ_B00060 = func_80003520('GMGR');
    D_DOBJ_B00068 = func_80003520('MATH');
    D_DOBJ_B00064 = func_80003520('MODL');
    D_DOBJ_B0006C = func_80003520('CHAN');
    D_DOBJ_B00070 = func_80003520('CBCK');
    D_DOBJ_B00074 = func_80003520('QERY');
    D_DOBJ_B00078 = func_80003520('ISCT');
    D_DOBJ_B0007C = func_80003520('TERR');
    D_DOBJ_B00080 = func_80003520('LGHT');
    D_DOBJ_B0006C->get(0, 13, &D_DOBJ_B00044, 0);
    D_DOBJ_B00038 = _uvMemAllocAlign8(D_DOBJ_B00044 * sizeof(f32));
    for (i = 0; i < D_DOBJ_B00044; i++) {
        D_DOBJ_B00038[i] = 1.0f;
    }
    D_DOBJ_B00004 = _uvMemAllocAlign8(D_DOBJ_B00010 * sizeof(DobjObj));
    D_DOBJ_B00008 = _uvMemAllocAlign8(D_DOBJ_B00010 * sizeof(s32));
    uvMemSet(D_DOBJ_B00004, 0, D_DOBJ_B00010 * sizeof(DobjObj));
    uvMemSet(D_DOBJ_B00008, 0, D_DOBJ_B00010 * sizeof(s32));
    for (i = 0; i < D_DOBJ_B00010; i++) {
        D_DOBJ_B00004[i].modelId = 0xFFFF;
    }
    D_DOBJ_B0000E = 0;
    D_DOBJ_B00020 = D_DOBJ_B00074->unk04();
    D_DOBJ_B00024 = D_DOBJ_B00074->unk08();
    D_DOBJ_B00028 = D_DOBJ_B00074->unk0C();
    D_DOBJ_B00034 = D_DOBJ_B00074->unk14();
    D_DOBJ_B00030 = D_DOBJ_B00074->unk18();
    D_DOBJ_B0002C = D_DOBJ_B00074->unk1C();
    D_DOBJ_B00048 = D_DOBJ_B00074->unk3C();
    D_DOBJ_B0003C = -1;
    D_DOBJ_B00040 = -1;
}

void func_DOBJ_00544(s32 first, s32 last) {
    D_DOBJ_B0003C = first;
    D_DOBJ_B00040 = last;
}

s32 func_DOBJ_00558(s32 arg0, s32 arg1, s32 arg2) {
    return 0;
}

void func_DOBJ_0056C(s32 arg0) {
    s32 id;

    D_DOBJ_B0006C->get(arg0, 6, &id, 0);
    D_DOBJ_B00070->add(id, func_DOBJ_01210, 0, 60);
}

void func_DOBJ_005C4(void) {
    s32 i;

    for (i = 0; i < D_DOBJ_B00010; i++) {
        if (D_DOBJ_B00004[i].mtx != NULL) {
            func_800031A8(D_DOBJ_B00004[i].mtx);
        }
    }
    func_800031A8(D_DOBJ_B00004);
    func_800031A8(D_DOBJ_B00008);
    func_80003760('FMTX');
    func_80003760('QUAT');
    func_80003760('FVEC');
    func_80003760('IMTX');
    func_80003760('STAT');
    func_80003760('GMGR');
    func_80003760('MATH');
    func_80003760('MODL');
    func_80003760('CHAN');
    func_80003760('CBCK');
    func_80003760('QERY');
    func_80003760('ISCT');
    func_80003760('TERR');
    func_80003760('LGHT');
}

void func_DOBJ_00704(s32 id, s32 modelId) {
    DobjObj *obj;

    if (modelId != 0xFFFF && id >= 0) {
        obj = &D_DOBJ_B00004[id];
        if (modelId != obj->modelId) {
            if (func_80001724('UVMD', modelId) != NULL) {
                obj->modelId = modelId;
            }
        }
    }
}

void func_DOBJ_00770(s32 id, s32 modelId) {
    DobjObj *obj;
    Model *old;
    Model *mdl;
    s32 i;
    f32 s;
    Mtx4F *oldMtx;
    u8 keep;
    u8 count;

    obj = &D_DOBJ_B00004[id];
    if (modelId == obj->modelId) {
        return;
    }
    if (id >= D_DOBJ_B00014) {
        return;
    }
    if (obj->modelId != 0xFFFF) {
        old = func_80001724('UVMD', obj->modelId);
        if (old == NULL) {
            *(s32 *)0 = 0;
        }
    } else {
        old = NULL;
    }
    if (modelId == 0xFFFF) {
        obj->modelId = 0xFFFF;
        if (obj->mtx != NULL) {
            func_800031A8(obj->mtx);
            obj->mtx = NULL;
            obj->mtxCount = 0;
        }
        return;
    }
    mdl = func_80001724('UVMD', modelId);
    if (mdl == NULL) {
        return;
    }
    obj->hidden = 0;
    obj->radius = mdl->radius;
    if (obj->modelId == 0xFFFF) {
        keep = 0;
    } else if (old != NULL) {
        keep = old->mtxCount;
    } else {
        keep = 0;
        if (obj->mtx != NULL) {
            func_800031A8(obj->mtx);
            obj->mtx = NULL;
            obj->mtxCount = 0;
        }
    }
    oldMtx = obj->mtx;
    count = mdl->mtxCount;
    obj->mtx = _uvMemAllocAlign8(count * sizeof(Mtx4F));
    obj->mtxCount = count;
    for (i = 0; i < keep; i++) {
        D_DOBJ_B0004C->copy((Mtx4F *)((u8 *)obj->mtx + i * sizeof(Mtx4F)), (Mtx4F *)((u8 *)oldMtx + i * sizeof(Mtx4F)));
        func_800031A8(oldMtx);
    }
    for (i = keep; i < count; i++) {
        D_DOBJ_B0004C->copy((Mtx4F *)((u8 *)obj->mtx + i * sizeof(Mtx4F)), (Mtx4F *)((u8 *)mdl->mtxs + i * sizeof(Mtx4F)));
    }
    if (keep == 0) {
        if (mdl->scale != 1.0f) {
            s = 1.0f / mdl->scale;
            D_DOBJ_B0004C->scale(obj->mtx, s, s, s);
        }
    }
    obj->modelId = modelId;
    if (mdl->flags & 0x76) {
        func_DOBJ_00FF0(id, 3);
    } else {
        func_DOBJ_00FF0(id, 2);
    }
}


u16 func_DOBJ_00A00(s32 id) {
    return D_DOBJ_B00004[id].modelId;
}

void func_DOBJ_00A20(s32 id, ...) {
    DobjObj *obj;
    s16 prop;
    f32 f;
    va_list args;

    if (id >= D_DOBJ_B00010) {
        return;
    }
    obj = &D_DOBJ_B00004[id];
    va_start(args, id);
    if (obj->modelId == 0xFFFF) {
        *(s32 *)0 = 0;
        return;
    }
    while (TRUE) {
        prop = va_arg(args, s32);
        switch (prop) {
            case 0:
                return;
            case 10:
                obj->unk7 = va_arg(args, s32);
                break;
            case 1:
                f = va_arg(args, f64);
                obj->radius = ((Model *)func_80001724('UVMD', obj->modelId))->radius * f;
                break;
            case 7:
                obj->radius = va_arg(args, f64);
                break;
            case 2:
                obj->hidden &= ~(1 << va_arg(args, s32));
                break;
            case 3:
                obj->hidden |= (1 << va_arg(args, s32));
                break;
            case 6:
                obj->hidden = va_arg(args, s32);
                break;
            case 4:
                obj->preDraw = va_arg(args, void *);
                obj->preArg = va_arg(args, s32);
                break;
            case 5:
                obj->postDraw = va_arg(args, void *);
                obj->postArg = va_arg(args, s32);
                break;
            default:
                *(s32 *)0 = 0;
                break;
        }
    }
}

void func_DOBJ_00C7C(s32 id, ...) {
    DobjObj *obj;
    s16 prop;
    va_list args;

    if (id < D_DOBJ_B00014) {
        obj = &D_DOBJ_B00004[id];
        va_start(args, id);
        while (TRUE) {
            prop = va_arg(args, s32);
            switch (prop) {
                case 0:
                    return;
                case 7:
                    *va_arg(args, f32 *) = obj->radius;
                    break;
                case 8:
                    *va_arg(args, s32 *) = obj->modelId;
                    break;
                case 6:
                    *va_arg(args, s32 *) = obj->hidden;
                    break;
            }
        }
    }
}

void func_DOBJ_00D5C(s32 id, s32 part, Mtx4F *src) {
    DobjObj *obj;
    Model *mdl;
    s32 off;

    if (id > D_DOBJ_B00014) {
        return;
    }
    obj = &D_DOBJ_B00004[id];
    if (obj->modelId == 0xFFFF) {
        return;
    }
    if (part < 0) {
        return;
    }
    off = part * sizeof(Mtx4F);
    D_DOBJ_B0004C->copy((Mtx4F *)((u8 *)obj->mtx + off), src);
    mdl = func_80001724('UVMD', obj->modelId);
    if (mdl == NULL) {
        return;
    }
    if (part >= mdl->lods->partCount) {
        return;
    }
    if (off == 0) {
        if (mdl->scale != 1.0f) {
            D_DOBJ_B0004C->scale((Mtx4F *)((u8 *)obj->mtx + off), 1.0f / mdl->scale, 1.0f / mdl->scale, 1.0f / mdl->scale);
        }
    } else {
        ((Mtx4F *)((u8 *)obj->mtx + off))->m[3][0] *= mdl->scale;
        ((Mtx4F *)((u8 *)obj->mtx + off))->m[3][1] *= mdl->scale;
        ((Mtx4F *)((u8 *)obj->mtx + off))->m[3][2] *= mdl->scale;
    }
}

void func_DOBJ_00EC0(s32 id, s32 part, Mtx4F *dst) {
    DobjObj *obj;
    Model *mdl;

    if (id > D_DOBJ_B00014) {
        return;
    }
    obj = &D_DOBJ_B00004[id];
    if (obj->modelId == 0xFFFF) {
        return;
    }
    if (part < 0) {
        return;
    }
    D_DOBJ_B0004C->copy(dst, &obj->mtx[part]);
    mdl = func_80001724('UVMD', obj->modelId);
    if (mdl == NULL) {
        return;
    }
    if ((part << 6) == 0) {
        if (mdl->scale != 1.0f) {
            D_DOBJ_B0004C->scale(dst, mdl->scale, mdl->scale, mdl->scale);
        }
    } else {
        dst->m[3][0] /= mdl->scale;
        dst->m[3][1] /= mdl->scale;
        dst->m[3][2] /= mdl->scale;
    }
}

void func_DOBJ_00FF0(s32 id, s32 state) {
    DobjObj *obj;

    if (id <= D_DOBJ_B00014) {
        obj = &D_DOBJ_B00004[id];
        obj->state = state;
    }
}

void func_DOBJ_01028(s32 id, s32 flags) {
    if (id <= D_DOBJ_B00014) {
        func_DOBJ_00FF0(id, D_DOBJ_B00004[id].state | flags);
    }
}

u8 func_DOBJ_01074(s32 id) {
    if (id > D_DOBJ_B00014) {
        return 0;
    }
    return D_DOBJ_B00004[id].state;
}

void func_DOBJ_010B4(s32 id, s32 flags) {
    if (id <= D_DOBJ_B00014) {
        func_DOBJ_00FF0(id, D_DOBJ_B00004[id].state & ~flags);
    }
}

s32 func_DOBJ_01104(void) {
    s32 i;

    for (i = 0; i < D_DOBJ_B00010; i++) {
        if (D_DOBJ_B00004[i].used == 0) {
            D_DOBJ_B00004[i].used = 1;
            D_DOBJ_B00004[i].light = -1;
            D_DOBJ_B00004[i].unk7 = 0;
            D_DOBJ_B00004[i].preDraw = NULL;
            D_DOBJ_B00004[i].postDraw = NULL;
            D_DOBJ_B00004[i].mtxCount = 0;
            D_DOBJ_B00004[i].mtx = NULL;
            if (D_DOBJ_B00014 < i + 1) {
                D_DOBJ_B00014 = i + 1;
            }
            return i;
        }
    }
    return 0xFFFF;
}

void func_DOBJ_011CC(s32 id) {
    func_DOBJ_00770(id, 0xFFFF);
    D_DOBJ_B00004[id].used = 0;
}

void func_DOBJ_01210(s32 arg0) {
    if (D_DOBJ_B00000 == 0) {
        func_DOBJ_01240(arg0, 0);
    }
}

void func_DOBJ_01240(s32 cam, s32 arg1) {
    DobjObj *obj;
    Model *mdl;
    s32 i;
    s32 lod;
    s32 opaque;
    void (*draw)(s32, DobjObj *);
    f32 px;
    f32 py;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist2;
    s32 spCC;
    s32 spC8;
    s32 spC4;
    s32 spC0;
    s32 spBC;
    s32 spB8;
    f32 pz;
    Vec3F eye;

    D_DOBJ_B0000C = 0;
    D_DOBJ_B0006C->get(cam, 7, &eye, 4, &spCC, &spC8, &spC4, &spC0, &spBC, &spB8, 0);
    for (i = 0; i < D_DOBJ_B00014; i++) {
        obj = &D_DOBJ_B00004[i];
        if (obj->modelId == 0xFFFF) {
            continue;
        }
        if (!(obj->state & 2)) {
            continue;
        }
        if (obj->state & 4) {
            continue;
        }
        mdl = func_80001724('UVMD', obj->modelId);
        if (mdl == NULL) {
            continue;
        }
        px = obj->mtx->m[3][0];
        py = obj->mtx->m[3][1];
        pz = obj->mtx->m[3][2];
        dx = px - eye.x;
        dy = py - eye.y;
        dz = pz - eye.z;
        if (!(obj->state & 0x40)) {
            if (D_DOBJ_B0006C->visible(cam, dx, dy, dz, obj->radius) == 0) {
                continue;
            }
        }
        dist2 = SQ(dx) + SQ(dy) + SQ(dz);
        lod = D_DOBJ_B00064->lodIndex(mdl, (D_DOBJ_B00038[cam] == 1.0f) ? dist2 : dist2 * D_DOBJ_B00038[cam] * D_DOBJ_B00038[cam]);
        if (lod == 0xFF) {
            continue;
        }
        opaque = ((mdl->flags & 1) || (lod < mdl->unk7)) ? 1 : 0;
        draw = mdl->lods[lod].billboard ? func_DOBJ_01ABC : func_DOBJ_015C0;
        obj->lod = lod;
        obj->dx = dx;
        obj->dy = dy;
        D_DOBJ_B0007C->unkAC(cam, opaque, px, py, draw, obj, dist2);
    }
}

void func_DOBJ_01598(s32 id, f32 scale) {
    D_DOBJ_B00038[id] = 1.0f / scale;
}

void func_DOBJ_015C0(s32 arg0, DobjObj *obj) {
    ModelLod *lod;
    Model *mdl;
    u8 lodId;
    s32 i;
    s32 j;
    s32 n;
    s32 depth;
    s32 hit;
    ModelPart *part;
    u32 visMask;
    s32 count;
    s32 k;
    s32 stateVal;
    s32 billboard;
    s32 mode;
    s32 lighting;
    Mtx4F spD8;
    Mtx4F sp98;
    Mtx4F sp58;
    s32 pad[1];

    lighting = 0;
    if (obj->preDraw != NULL) {
        obj->preDraw(obj->preArg);
    }
    if (!(obj->state & 2)) {
        return;
    }
    lodId = obj->lod;
    mdl = func_80001724('UVMD', obj->modelId);
    D_DOBJ_B00080->unk30(obj->light);
    D_DOBJ_B00008[D_DOBJ_B0000C] = obj - D_DOBJ_B00004;
    D_DOBJ_B0000C++;
    if (obj->state & 8) {
        func_DOBJ_0368C();
    }
    lod = &mdl->lods[lodId];
    depth = 0;
    billboard = obj->state & 0x80;
    if (billboard) {
        mode = 3;
    } else {
        mode = 1;
    }
    visMask = ~obj->hidden;
    for (i = 0; i < lod->partCount; i++) {
        part = &lod->parts[i];
        if (visMask < (1 << i)) {
            break;
        }
        if ((obj->hidden & (1 << i)) || (part->flags & 1)) {
            hit = 0;
        } else {
            hit = 1;
        }
        if (!hit && (part->flags & 2)) {
            depth++;
            n = lod->parts[i].depth - lod->parts[i + 1].depth;
            for (j = 0; j < n; j++) { D_DOBJ_B0004C->pop(); depth--; }
            continue;
        }
        if (i == 0 || billboard) {
            D_DOBJ_B0004C->unk08(&spD8, &obj->mtx[part->mtxIdx]);
            D_DOBJ_B0004C->unk68(&spD8, 3);
        } else {
            D_DOBJ_B0004C->unk68(&obj->mtx[part->mtxIdx], mode);
        }
        depth++;
        if (hit) {
            if (part->lighting && obj->unk7 == 0 && lighting != 1) {
                D_DOBJ_B0004C->unk08(&sp98, obj->mtx);
                lighting = 1;
                D_DOBJ_B0005C->lookAt(&sp98, 1);
            }
            if (obj->unk7 != 0 && lighting != 2) {
                D_DOBJ_B0004C->unk08(&sp58, obj->mtx);
                lighting = 2;
                D_DOBJ_B0005C->lookAt(&sp58, 0);
            }
            count = part->stateCount;
            k = 0;
            if (count > 0) {
                do {
                    if ((obj->state & 0x20) && i == 0 && k == 0) {
                        stateVal = part->states[k].state;
                        part->states[k].state = stateVal | 0x10000000;
                        D_DOBJ_B0005C->draw(&part->states[k]);
                        part->states[k].state = stateVal;
                    } else {
                        D_DOBJ_B0005C->draw(&part->states[k]);
                    }
                    k++;
                } while (k != count);
            }
        }
        if (i + 1 == lod->partCount) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) { D_DOBJ_B0004C->pop(); depth--; }
    }
    for (i = 0; i < depth; i++) {
        D_DOBJ_B0004C->pop();
    }
    if (obj->postDraw != NULL) {
        obj->postDraw(obj->postArg);
    }
}
void func_DOBJ_01ABC(s32 arg0, DobjObj *obj) {
    ModelLod *lod;
    Model *mdl;
    u8 lodId;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 depth;
    s32 hit;
    Mtx4F *m;
    s32 count;
    s32 off;
    f32 scale;
    f32 m00;
    f32 m01;
    f32 m10;
    f32 m11;
    ModelPart *part;
    f32 dx;
    f32 dy;
    f32 len;
    Mtx4F sp54;

    dx = obj->dx;
    dy = obj->dy;
    if (obj->preDraw != NULL) {
        obj->preDraw(obj->preArg);
    }
    lodId = obj->lod;
    mdl = func_80001724('UVMD', obj->modelId);
    scale = mdl->scale;
    D_DOBJ_B00008[D_DOBJ_B0000C] = obj - D_DOBJ_B00004;
    D_DOBJ_B0000C++;
    lod = &mdl->lods[lodId];
    m = obj->mtx;
    m00 = m->m[0][0];
    m01 = m->m[0][1];
    m10 = m->m[1][0];
    m11 = m->m[1][1];
    len = (1.0f > D_DOBJ_B00068->sqrtF(SQ(dx) + SQ(dy))) ? 1.0f : D_DOBJ_B00068->sqrtF(SQ(dx) + SQ(dy));
    dx /= len;
    dy /= len;
    m->m[0][0] = -dy / scale;
    m->m[0][1] = dx / scale;
    m->m[1][1] = -dy / scale;
    m->m[1][0] = -dx / scale;
    depth = 0;
    for (i = 0; i < lod->partCount; i++) {
        part = &lod->parts[i];
        if ((obj->hidden & (1 << i)) || (part->flags & 1)) {
            hit = 0;
        } else {
            hit = 1;
        }
        if (!hit && (part->flags & 2)) {
            depth++;
            n = lod->parts[i].depth - lod->parts[i + 1].depth;
            for (j = 0; j < n; j++) { D_DOBJ_B0004C->pop(); depth--; }
            continue;
        }
        off = i * sizeof(Mtx4F);
        if (i == 0) {
            D_DOBJ_B0004C->unk08(&sp54, (Mtx4F *)((u8 *)obj->mtx + off));
            D_DOBJ_B0004C->unk68(&sp54, 3);
        } else {
            D_DOBJ_B0004C->unk68((Mtx4F *)((u8 *)obj->mtx + off), 1);
        }
        depth++;
        if (hit) {
            count = part->stateCount;
            if (count > 0) {
                k = 0;
                do {
                    D_DOBJ_B0005C->draw(&part->states[k]);
                    k++;
                } while (k != count);
            }
        }
        if (i + 1 == lod->partCount) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) { D_DOBJ_B0004C->pop(); depth--; }
    }
    for (i = 0; i < depth; i++) {
        D_DOBJ_B0004C->pop();
    }
    m->m[0][0] = m00;
    m->m[0][1] = m01;
    m->m[1][0] = m10;
    m->m[1][1] = m11;
    if (obj->postDraw != NULL) {
        obj->postDraw(obj->postArg);
    }
}
s32 func_DOBJ_01F14(f32 x, f32 y, f32 z) {
    DobjObj *obj;
    s32 i;
    s32 start;
    s32 end;
    f32 r;
    f32 px;
    f32 py;
    f32 pz;

    if (D_DOBJ_B0003C == -1) {
        end = D_DOBJ_B00014;
        start = 0;
    } else {
        start = D_DOBJ_B0003C;
        end = start + 1;
    }
    for (i = start; i < end; i++) {
        obj = &D_DOBJ_B00004[i];
        if (obj->modelId == 0xFFFF) {
            continue;
        }
        if (!(obj->state & 1)) {
            continue;
        }
        r = obj->radius;
        px = obj->mtx->m[3][0];
        py = obj->mtx->m[3][1];
        pz = obj->mtx->m[3][2];
        if (x + r < px) {
            continue;
        }
        if (px < x - r) {
            continue;
        }
        if (y + r < py) {
            continue;
        }
        if (py < y - r) {
            continue;
        }
        if (z + r < pz) {
            continue;
        }
        if (pz < z - r) {
            continue;
        }
        if (D_DOBJ_B00078->sphere(x, y, z, px, py, pz, r) != 0) {
            if (!(((Model *)func_80001724('UVMD', obj->modelId))->flags & 2)) {
                return i;
            }
            *D_DOBJ_B00030 = i;
            if (func_DOBJ_03054(x, y, z, obj) >= 0) {
                return *D_DOBJ_B00030;
            }
        }
    }
    return 0xFFFF;
}
s32 func_DOBJ_02138(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 r, s32 **out) {
    DobjObj *obj;
    s32 i;
    s32 start;
    s32 end;
    f32 px;
    f32 py;
    f32 pz;
    f32 rad;

    *D_DOBJ_B00034 = 0;
    if (D_DOBJ_B0003C == -1) {
        end = D_DOBJ_B00014;
        start = 0;
    } else {
        start = D_DOBJ_B0003C;
        end = start + 1;
    }
    for (i = start; i < end; i++) {
        obj = &D_DOBJ_B00004[i];
        if (obj->modelId == 0xFFFF) {
            continue;
        }
        if (!(obj->state & 1)) {
            continue;
        }
        px = obj->mtx->m[3][0];
        py = obj->mtx->m[3][1];
        pz = obj->mtx->m[3][2];
        rad = obj->radius;
        if (px + rad + r < ((x0 < x1) ? x0 : x1)) {
            continue;
        }
        if (((x0 > x1) ? x0 : x1) < px - rad - r) {
            continue;
        }
        if (py + rad + r < ((y0 < y1) ? y0 : y1)) {
            continue;
        }
        if (((y0 > y1) ? y0 : y1) < py - rad - r) {
            continue;
        }
        if (pz + rad + r < ((z0 < z1) ? z0 : z1)) {
            continue;
        }
        if (((z0 > z1) ? z0 : z1) < pz - rad - r) {
            continue;
        }
        if (D_DOBJ_B00078->capsule(px, py, pz, rad, x0, y0, z0, x1, y1, z1, r) == 0) {
            continue;
        }
        D_DOBJ_B00024[*D_DOBJ_B00034] = i;
        (*D_DOBJ_B00034)++;
        if (*D_DOBJ_B00034 >= D_DOBJ_B00074->unk10()) {
            break;
        }
    }
    if (*D_DOBJ_B00034 != 0) {
        *out = D_DOBJ_B00024;
    }
    return *D_DOBJ_B00034;
}
s32 func_DOBJ_02420(f32 x, f32 y, f32 z, f32 r, s32 **ids, f32 **dists, Vec3F **dirs) {
    s32 pad0[2];
    DobjObj *obj;
    Mtx4F *m;
    Model *mdl;
    s32 i;
    s32 start;
    s32 end;
    f32 rad;
    f32 px;
    f32 py;
    f32 pz;
    Vec3F *dir;
    f32 d;

    if (D_DOBJ_B0003C == -1) {
        end = D_DOBJ_B00014;
        start = 0;
    } else {
        start = D_DOBJ_B0003C; end = start + 1;
    }
    *D_DOBJ_B00034 = 0;
    *D_DOBJ_B00048 = 0;
    for (i = start; i < end; i++) {
        obj = &D_DOBJ_B00004[i];
        if (obj->modelId == 0xFFFF) {
            continue;
        }
        if (!(obj->state & 1)) {
            continue;
        }
        rad = obj->radius;
        m = obj->mtx;
        px = m->m[3][0];
        py = m->m[3][1];
        pz = m->m[3][2];
        if (x + r + rad < px) {
            continue;
        }
        if (px < x - r - rad) {
            continue;
        }
        if (y + r + rad < py) {
            continue;
        }
        if (py < y - r - rad) {
            continue;
        }
        if (z + r + rad < pz) {
            continue;
        }
        if (pz < z - r - rad) {
            continue;
        }
        if (D_DOBJ_B00078->spheres(x, y, z, r, px, py, pz, rad) == 0) {
            continue;
        }
        mdl = func_80001724('UVMD', obj->modelId);
        *D_DOBJ_B00030 = i;
        if (mdl->flags & 0x76) {
            func_DOBJ_02D68(x, y, z, r, obj);
            if (*D_DOBJ_B00034 >= D_DOBJ_B00074->unk10()) {
                break;
            }
        } else {
            D_DOBJ_B00024[*D_DOBJ_B00034] = *D_DOBJ_B00030;
            dir = &D_DOBJ_B00028[*D_DOBJ_B00034];
            dir->x = x - m->m[3][0];
            dir->y = y - m->m[3][1];
            dir->z = z - m->m[3][2];
            D_DOBJ_B00054->normal(dir, dir);
            d = (mdl->radius - D_DOBJ_B00068->sqrtF(SQ(dir->x) + SQ(dir->y) + SQ(dir->z))) / r;
            if (d < 0.0f) {
                D_DOBJ_B00020[*D_DOBJ_B00034] = d;
            } else {
                D_DOBJ_B00020[*D_DOBJ_B00034] = 0.0f;
            }
            D_DOBJ_B0002C[*D_DOBJ_B00034] |= 1;
            (*D_DOBJ_B00034)++;
            if (*D_DOBJ_B00034 >= D_DOBJ_B00074->unk10()) {
                break;
            }
        }
    }
    if (*D_DOBJ_B00034 != 0) {
        *ids = D_DOBJ_B00024;
        *dists = D_DOBJ_B00020;
        *dirs = D_DOBJ_B00028;
    }
    return *D_DOBJ_B00034;
}
// fa and fb hold the segment delta first and then the object radius and x position: the ROM's
// frame has no separate slots for them (MEASURED: separate variables add two frame slots).
s32 func_DOBJ_02870(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 **ids, f32 **dists, Vec3F **dirs) {
    DobjObj *obj;
    s32 i;
    s32 start;
    u16 hit;
    s32 spBC;
    f32 fa;
    f32 fb;
    s32 end;
    f32 cx;
    f32 cy;
    f32 cz;
    f32 cr;
    f32 dz;
    f32 py;
    f32 pz;
    s32 n;

    *D_DOBJ_B00034 = 0;
    if (x0 == x1 && y0 == y1 && z0 == z1) {
        hit = func_DOBJ_01F14(x0, y0, z0);
        if (hit == 0xFFFF) {
            *ids = NULL;
            *dists = NULL;
            *dirs = NULL;
            return 0;
        }
        D_DOBJ_B00024[0] = hit;
        D_DOBJ_B00020[0] = 0.0f;
        D_DOBJ_B00028[0].x = 0.0f;
        D_DOBJ_B00028[0].y = 0.0f;
        D_DOBJ_B00028[0].z = 1.0f;
        *ids = D_DOBJ_B00024;
        *dists = D_DOBJ_B00020;
        *dirs = D_DOBJ_B00028;
        return 1;
    }
    if (D_DOBJ_B0003C == -1) {
        end = D_DOBJ_B00014;
        start = 0;
    } else {
        start = D_DOBJ_B0003C; end = start + 1;
    }
    n = end - start;
    if (n >= 6) {
        fa = x1 - x0;
        fb = y1 - y0;
        dz = z1 - z0;
        cr = D_DOBJ_B00068->sqrtF(SQ(fa) + SQ(fb) + SQ(dz)) * 0.5f;
        cx = 0.5f * fa + x0;
        cy = 0.5f * fb + y0;
        cz = 0.5f * dz + z0;
    }
    for (i = start; i < end; i++) {
        obj = &D_DOBJ_B00004[i];
        if (obj->modelId == 0xFFFF) {
            continue;
        }
        if (!(obj->state & 1)) {
            continue;
        }
        fa = obj->radius;
        fb = obj->mtx->m[3][0];
        py = obj->mtx->m[3][1];
        pz = obj->mtx->m[3][2];
        if (fb + fa < ((x0 < x1) ? x0 : x1)) {
            continue;
        }
        if (((x0 > x1) ? x0 : x1) < fb - fa) {
            continue;
        }
        if (py + fa < ((y0 < y1) ? y0 : y1)) {
            continue;
        }
        if (((y0 > y1) ? y0 : y1) < py - fa) {
            continue;
        }
        if (pz + fa < ((z0 < z1) ? z0 : z1)) {
            continue;
        }
        if (((z0 > z1) ? z0 : z1) < pz - fa) {
            continue;
        }
        if (n >= 6) {
            if (D_DOBJ_B00078->spheres(cx, cy, cz, cr, fb, py, pz, fa) == 0) {
                continue;
            }
        }
        if (D_DOBJ_B00078->segment(x0, y0, z0, x1, y1, z1, fb, py, pz, fa, &spBC) == 0) {
            continue;
        }
        if (!(((Model *)func_80001724('UVMD', obj->modelId))->flags & 6)) {
            continue;
        }
        *D_DOBJ_B00030 = i;
        func_DOBJ_032DC(x0, y0, z0, x1, y1, z1, obj);
    }
    *ids = D_DOBJ_B00024;
    *dists = D_DOBJ_B00020;
    *dirs = D_DOBJ_B00028;
    D_DOBJ_B00074->unk20();
    return *D_DOBJ_B00034;
}
s16 func_DOBJ_02D68(f32 x, f32 y, f32 z, f32 r, DobjObj *obj) {
    ModelLod *lod;
    s32 partCount;
    ModelPart *part;
    s32 hit;
    s16 i;
    s16 depth;
    Model *mdl;
    s16 j;
    s16 n;
    s16 total;

    mdl = func_80001724('UVMD', obj->modelId);
    lod = mdl->lods;
    total = -1;
    partCount = lod->partCount;
    D_DOBJ_B00064->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        if (*D_DOBJ_B00034 >= D_DOBJ_B00074->unk10()) {
            return D_DOBJ_B00074->unk10();
        }
        part = &lod->parts[i];
        if ((obj->hidden & (1 << i)) || (part->flags & 1) || (D_DOBJ_B00040 != -1 && i != D_DOBJ_B00040)) {
            hit = 0;
        } else {
            hit = 1;
        }
        if (!hit && (part->flags & 2)) {
            continue;
        }
        D_DOBJ_B00064->push(&obj->mtx[i]);
        depth++;
        if (hit) {
            *D_DOBJ_B00030 = (*D_DOBJ_B00030 & 0xFFFFFF) | (i << 24);
            total += D_DOBJ_B00064->sphereTest(x, y, z, r, D_DOBJ_B00064->unk38(), &lod->parts[i], mdl);
        }
        if (i == partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) { D_DOBJ_B00064->pop(); depth--; }
    }
    for (i = 0; i < depth; i++) {
        D_DOBJ_B00064->pop();
    }
    return -1;
}
s16 func_DOBJ_03054(f32 x, f32 y, f32 z, DobjObj *obj) {
    ModelLod *lod;
    s32 partCount;
    s16 i;
    s16 depth;
    s16 j;
    s16 n;
    s32 hit;
    s32 r;
    s16 rs;
    ModelPart *part;

    lod = ((Model *)func_80001724('UVMD', obj->modelId))->lods;
    partCount = lod->partCount;
    D_DOBJ_B00064->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        part = &lod->parts[i];
        if ((obj->hidden & (1 << i)) || (part->flags & 1) || (D_DOBJ_B00040 != -1 && i != D_DOBJ_B00040)) {
            hit = 0;
        } else {
            hit = 1;
        }
        if (!hit && (part->flags & 2)) {
            continue;
        }
        D_DOBJ_B00064->push(&obj->mtx[i]);
        depth++;
        if (hit) {
            *D_DOBJ_B00030 = (*D_DOBJ_B00030 & 0xFFFFFF) | (i << 24);
            rs = r = D_DOBJ_B00064->test(x, y, z, D_DOBJ_B00064->unk38(), &lod->parts[i]);
            if (r >= 0) {
                return rs;
            }
        }
        if (i + 1 == partCount) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) { D_DOBJ_B00064->pop(); depth--; }
    }
    for (i = 0; i < depth; i++) {
        D_DOBJ_B00064->pop();
    }
    return -1;
}
s16 func_DOBJ_032DC(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, DobjObj *obj) {
    ModelLod *lod;
    s32 partCount;
    ModelPart *part;
    s16 i;
    s16 depth;
    Model *mdl;
    s32 hit;
    s16 j;
    s16 n;

    mdl = func_80001724('UVMD', obj->modelId);
    lod = mdl->lods;
    partCount = lod->partCount;
    D_DOBJ_B00064->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        part = &lod->parts[i];
        if ((obj->hidden & (1 << i)) || (part->flags & 1) || (D_DOBJ_B00040 != -1 && i != D_DOBJ_B00040)) {
            hit = 0;
        } else {
            hit = 1;
        }
        if (!hit && (part->flags & 2)) {
            continue;
        }
        D_DOBJ_B00064->push(&obj->mtx[i]);
        depth++;
        if (hit) {
            *D_DOBJ_B00030 = (*D_DOBJ_B00030 & 0xFFFFFF) | (i << 24);
            D_DOBJ_B00064->segmentTest(x0, y0, z0, x1, y1, z1, D_DOBJ_B00064->unk38(), &lod->parts[i], mdl);
        }
        if (i == partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) { D_DOBJ_B00064->pop(); depth--; }
    }
    for (i = 0; i < depth; i++) {
        D_DOBJ_B00064->pop();
    }
    return -1;
}

s32 func_DOBJ_0359C(s32 id, Quat *dst, u8 *idx) {
    DobjObj *obj;
    Model *mdl;
    s32 count;
    s32 i;

    obj = &D_DOBJ_B00004[id];
    mdl = func_80001724('UVMD', func_DOBJ_00A00(id));
    count = (mdl->mtxCount >= 2) ? mdl->mtxCount - 1 : 0;
    for (i = 0; i < count; i++, dst++) {
        D_DOBJ_B00050->fromMtx(dst, (Mtx4F *)((u8 *)obj->mtx + (i + 1) * sizeof(Mtx4F)));
        idx[i] = i + 1;
    }
    return count;
}

void func_DOBJ_0368C(void) {
    Gfx **gfx;
    void *zbuf;
    void *cfb;

    gfx = D_DOBJ_B00060->getDl();
    zbuf = D_DOBJ_B00060->unk68();
    cfb = D_DOBJ_B00060->unk6C();
    D_DOBJ_B0005C->unk6C();
    gDPSetRenderMode((*gfx)++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    D_DOBJ_B0005C->unk6C();
    gDPSetCycleType((*gfx)++, G_CYC_FILL);
    D_DOBJ_B0005C->unk6C();
    gDPSetFillColor((*gfx)++, 0);
    D_DOBJ_B0005C->unk6C();
    gDPSetColorImage((*gfx)++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_DOBJ_B00060->width(), osVirtualToPhysical(zbuf));
    D_DOBJ_B0005C->unk6C();
    gDPFillRectangle((*gfx)++, 2, 120, 310, 235);
    D_DOBJ_B0005C->unk6C();
    D_DOBJ_B0005C->unk6C();
    gDPSetCycleType((*gfx)++, G_CYC_2CYCLE);
    D_DOBJ_B0005C->unk6C();
    gDPSetColorImage((*gfx)++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_DOBJ_B00060->width(), osVirtualToPhysical(cfb));
    D_DOBJ_B0005C->unk6C();
}

void func_DOBJ_038C4(s32 id, s32 arg1, s32 arg2, s32 arg3) {
    DobjObj *obj;
    LightDesc desc;
    s32 light;

    obj = &D_DOBJ_B00004[id];
    desc.unk2C = arg1;
    desc.unk28 = arg2;
    desc.unk24 = arg3;
    light = obj->light;
    if (light != -1) {
        D_DOBJ_B00080->remove(light);
    }
    obj->light = D_DOBJ_B00080->add(&desc);
}

u16 func_DOBJ_03954(s32 **list) {
    *list = D_DOBJ_B00008;
    return D_DOBJ_B0000C;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)();
    s32 unk8;
} D_DOBJ_D00000 = { 0x68, 0, func_DOBJ_00000, 0 };

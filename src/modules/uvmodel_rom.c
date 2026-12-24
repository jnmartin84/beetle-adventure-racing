// uvmodel_rom.o: engine model module (MODL): model properties, level-of-detail choice,
// point, segment and sphere tests against model parts, and the debug matrix stack.
// func_MODL_02224 and func_MODL_022E4 are unchanged from Pilotwings 64's src/kernel/code_8170.c,
// uvModelGetPosm and uvModelGetProps are adapted from the same file and the matrix stack from
// src/kernel/matrix.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md). The Pilotwings 64 name
// of each address-named function is given in a comment above it. The module is entirely C; the
// read-only data is the dead debug prints of func_MODL_006B4 (`if (0)` statements, whose block
// boundaries the code needs) and func_MODL_0199C (bare argument lists, which leave no code),
// followed by the float constants.
#include "common.h"
#include "macros.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} Vec3F;

// Beetle's matrices are plain arrays (MEASURED on the matrix stack: indexing a pointer to a
// struct matrix computes the index before loading the base; the ROM loads the base first)
typedef f32 Mtx4F[4][4];

// axis-aligned box: minimum x, y, z then maximum x, y, z (Pilotwings 64 UnkUVMD_24_Unk4)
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
    u8 pad0[0x38];
    s32 unk38;
} ModelUnk20;

// the parts of a UVMD level object this module reads
typedef struct {
    ModelLOD* lodTable;
    u8 lodCount;
    u8 unk5;
    Mtx4F* mtxTable;
    f32 unkC;
    f32 unk10;
    f32 unk14;
    Vtx* vtxTable;
    u16 vtxCount;
    ModelUnk20* unk20;
} ModelUVMD;

// cylinder hit record of the collision query module (0x28 bytes)
typedef struct {
    s32 id;
    s32 state;
    Vec3F end;
    Vec3F start;
    f32 len;
    f32 offset;
} ModelCylHit;

// surface hit record of the collision query module (0x78 bytes)
typedef struct {
    f32 v[9];
    Vec3F nrm;
    Mtx4F mtx;
    s32 flags;
    s32 state;
} ModelHit;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0xC];
    void (*copy)(Mtx4F dst, Mtx4F src);
    u8 pad10[0x20 - 0x10];
    void (*mulBA)(Mtx4F dst, Mtx4F src1, Mtx4F src2);
    u8 pad24[0x3C - 0x24];
    s32 (*invert)(Mtx4F dst, Mtx4F src);
    u8 pad40[0x48 - 0x40];
    void (*localToWorld)(Mtx4F src, Vec3F* dst, Vec3F* vec);
    u8 pad4C[0xB0 - 0x4C];
    void (*rotate)(Mtx4F src, Vec3F* dst, Vec3F* vec);
} FmtxInterface;

// interface table of the float vector module (tag FVEC)
typedef struct {
    u8 pad0[0x8];
    void (*normal)(Vec3F* dst, Vec3F* src);
    u8 padC[0x38 - 0xC];
    void (*mul)(Vec3F* dst, Vec3F* src, f32 scale);
} FvecInterface;

// interface table of the collision query module (tag QERY)
typedef struct {
    void (*unk00)(void);
    f32* (*getHitDists)(void);
    s32* (*getHitIds)(void);
    Vec3F* (*getHitNormals)(void);
    s32 (*getMaxHits)(void);
    s32* (*getHitCount)(void);
    s32* (*getCurrentId)(void);
    s32* (*getHitFlags)(void);
    void (*unk20)(void);
    ModelHit* (*getHits)(void);
    void (*unk28)(s32, ...);
    void (*get)(s32, ...);
    void (*unk30)(s32, s32);
    void (*unk34)(s32, s32);
    ModelCylHit* (*getCyls)(void);
    s32* (*unk3C)(void);
    s32 (*unk40)(void);
    u16 (*getCylMax)(void);
} QueryInterface;

// interface table of the intersection module (tag ISCT)
typedef struct {
    u8 pad0[0x1C];
    s32 (*sphereTriangle)(f32 x, f32 y, f32 z, f32 radius, f32 arg4, f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz, f32 cx,
                          f32 cy, f32 cz, Vec3F* nrm, f32* dist);
    u8 pad20[0x2C - 0x20];
    s32 (*segTriangle)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 ax, f32 ay, f32 az, f32 bx, f32 by, f32 bz,
                       f32 cx, f32 cy, f32 cz, f32 arg15, f32 arg16, f32* t, Vec3F* nrm);
    u8 pad30[0x3C - 0x30];
    void (*faceNormal)(Mtx4F mtx, s16 face, Vec3F* nrm);
} IsctInterface;

// interface table of the math module (tag MATH)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of the graphics state module (tag STAT)
typedef struct {
    u8 pad0[0x24];
    void (*unk24)(ModelState* state, s32 arg1, s32 arg2);
    s32 (*unk28)(ModelState* state, s32 arg1);
} StateInterface;

// interface table the loader allocates in front of this module (COMM header size 0x50)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32);
    void (*unk08)(s32, s32);
    void (*unk0C)(s32, s32, s32);
    void* (*unk10)(s32);
    void (*getPosm)(s32, s32, Mtx4F);
    void (*getProps)(s32, ...);
    u8 (*getLodIndex)(ModelUVMD*, f32);
    s16 (*unk20)(f32, f32, f32, f32, Mtx4F, ModelPart*, ModelUVMD*);
    s16 (*unk24)(f32, f32, f32, f32, f32, f32, Mtx4F, ModelPart*, ModelUVMD*);
    s32 (*unk28)(f32, f32, f32, Mtx4F, ModelPart*);
    s32 (*unk2C)(f32, f32, f32, ModelBox*);
    u8 (*unk30)(f32, f32, f32, f32, f32, f32, ModelBox*, f32*, f32*, s16*, s16*);
    void (*mstackReset)(void);
    Mtx4F* (*mstackTop)(void);
    void (*mstackPush)(Mtx4F);
    void (*mstackPop)(void);
    void (*unk44)(ModelUVMD*, s32, s32);
    s32 (*unk48)(ModelUVMD*, ModelState**, s32);
    void (*unk4C)(s32, s32);
} ModelInterface;

extern void func_800019A8(void* iface);
extern void* func_80001724(s32 tag, s32 index);
extern void func_800031A8(void* ptr);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern s32* func_80003B64(s32 arg0);
extern void* _uvMemAllocAlign8(s32 size);
extern void uvMemSet(void* dst, s32 value, s32 size);
extern void _uvDebugPrintf(char* fmt, ...);

// the debug matrix stack index (.data, first object)
s32 D_MODL_D00000 = 0;

// uninitialised data, in ROM order
static s32 D_MODL_B00000;
static f32* D_MODL_B00004;
static s32* D_MODL_B00008;
static s32* D_MODL_B0000C;
static Vec3F* D_MODL_B00010;
static s32* D_MODL_B00014;
static s32* D_MODL_B00018;
static s32* D_MODL_B0001C;
static Mtx4F* D_MODL_B00020;
static FmtxInterface* D_MODL_B00024;
static FvecInterface* D_MODL_B00028;
static QueryInterface* D_MODL_B0002C;
static IsctInterface* D_MODL_B00030;
static MathInterface* D_MODL_B00034;
static StateInterface* D_MODL_B00038;

void func_MODL_002BC(void);
void func_MODL_0031C(s32 arg0);
void func_MODL_00324(s32 arg0, s32 arg1);
void func_MODL_00330(s32 arg0, s32 arg1, s32 arg2);
void* func_MODL_00340(s32 modelId);
void uvModelGetPosm(s32 modelId, s32 partIndex, Mtx4F posm);
void uvModelGetProps(s32 modelId, ...);
u8 func_MODL_00608(ModelUVMD* uvmd, f32 dist);
s16 func_MODL_006B4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, Mtx4F arg4, ModelPart* arg5, ModelUVMD* arg6);
s16 func_MODL_0199C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, Mtx4F arg6, ModelPart* arg7, ModelUVMD* arg8);
s32 func_MODL_0215C(f32 arg0, f32 arg1, f32 arg2, Mtx4F arg3, ModelPart* arg4);
s32 func_MODL_02224(f32 arg0, f32 arg1, f32 arg2, ModelBox* arg3);
u8 func_MODL_022E4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, ModelBox* arg6, f32* arg7, f32* arg8, s16* arg9, s16* arg10);
void _uvDbMstackReset(void);
Mtx4F* _uvDbMstackTop(void);
void _uvDbMstackPush(Mtx4F src);
void _uvDbMstackPop(void);
void func_MODL_02BB8(ModelUVMD* uvmd, s32 arg1, s32 arg2);
s32 func_MODL_02CEC(ModelUVMD* uvmd, ModelState** arg1, s32 arg2);
void func_MODL_02E50(s32 modelId, s32 arg1);

void func_MODL_00000(ModelInterface* iface) {
    s32* temp_v0;

    func_800019A8(iface);
    iface->unk04 = func_MODL_0031C;
    iface->unk08 = func_MODL_00324;
    iface->unk0C = func_MODL_00330;
    iface->unk10 = func_MODL_00340;
    iface->getPosm = uvModelGetPosm;
    iface->getProps = uvModelGetProps;
    iface->getLodIndex = func_MODL_00608;
    iface->unk20 = func_MODL_006B4;
    iface->unk24 = func_MODL_0199C;
    iface->unk00 = func_MODL_002BC;
    iface->unk28 = func_MODL_0215C;
    iface->unk2C = func_MODL_02224;
    iface->unk30 = func_MODL_022E4;
    iface->mstackReset = _uvDbMstackReset;
    iface->mstackTop = _uvDbMstackTop;
    iface->mstackPush = _uvDbMstackPush;
    iface->mstackPop = _uvDbMstackPop;
    iface->unk44 = func_MODL_02BB8;
    iface->unk48 = func_MODL_02CEC;
    iface->unk4C = func_MODL_02E50;
    temp_v0 = func_80003B64(9);
    if (temp_v0 == NULL) {
        D_MODL_B00000 = 5;
    } else if (*temp_v0 != 0) {
        D_MODL_B00000 = *temp_v0;
    } else {
        D_MODL_B00000 = 5;
    }
    D_MODL_B00020 = _uvMemAllocAlign8(D_MODL_B00000 * sizeof(Mtx4F));
    uvMemSet(D_MODL_B00020, 0, D_MODL_B00000 * sizeof(Mtx4F));
    D_MODL_B00024 = func_80003520('FMTX');
    D_MODL_B00028 = func_80003520('FVEC');
    D_MODL_B0002C = func_80003520('QERY');
    D_MODL_B00030 = func_80003520('ISCT');
    D_MODL_B00034 = func_80003520('MATH');
    D_MODL_B00038 = func_80003520('STAT');
    D_MODL_B00004 = D_MODL_B0002C->getHitDists();
    D_MODL_B00008 = D_MODL_B0002C->getHitIds();
    D_MODL_B00010 = D_MODL_B0002C->getHitNormals();
    D_MODL_B00018 = D_MODL_B0002C->getHitCount();
    D_MODL_B00014 = D_MODL_B0002C->getCurrentId();
    D_MODL_B0000C = D_MODL_B0002C->getHitFlags();
    D_MODL_B0001C = D_MODL_B0002C->unk3C();
}

void func_MODL_002BC(void) {
    func_800031A8(D_MODL_B00020);
    func_80003760('FMTX');
    func_80003760('FVEC');
    func_80003760('QERY');
    func_80003760('ISCT');
    func_80003760('MATH');
}

void func_MODL_0031C(s32 arg0) {
}

void func_MODL_00324(s32 arg0, s32 arg1) {
}

void func_MODL_00330(s32 arg0, s32 arg1, s32 arg2) {
}

void* func_MODL_00340(s32 modelId) {
    ModelUVMD* uvmd;

    uvmd = func_80001724('UVMD', modelId);
    if (uvmd == NULL) {
        return NULL;
    }
    if (uvmd->lodTable->partTable->stateCount == 0) {
        return NULL;
    }
    return &uvmd->lodTable->partTable->stateTable->state;
}

void uvModelGetPosm(s32 modelId, s32 partIndex, Mtx4F posm) {
    ModelUVMD* uvmd;

    uvmd = func_80001724('UVMD', modelId);
    if (uvmd == NULL) {
        return;
    }
    if (partIndex >= uvmd->lodTable->partCount) {
        return;
    }

    D_MODL_B00024->copy(posm, uvmd->mtxTable[partIndex]);
    posm[3][0] /= uvmd->unk10;
    posm[3][1] /= uvmd->unk10;
    posm[3][2] /= uvmd->unk10;
}

void uvModelGetProps(s32 modelId, ...) {
    ModelUVMD* uvmd;
    s32 var_a0;
    s32 property;
    va_list args;
    s32 index;

    if (modelId == 0xFFFF) {
        return;
    }
    uvmd = func_80001724('UVMD', modelId);
    if (uvmd == NULL) {
        return;
    }
    va_start(args, modelId);

    while (TRUE) {
        property = va_arg(args, s32);
        switch (property) {
            case 0:
                return;
            case 2:
                *va_arg(args, s32*) = uvmd->lodCount;
                break;
            case 5:
                if (uvmd->lodTable->partTable->stateCount == 0) {
                    var_a0 = 0;
                } else if (uvmd->lodTable->partTable->stateTable->state & 0x2000000) {
                    var_a0 = 1;
                } else {
                    var_a0 = 0;
                }
                *va_arg(args, u8*) = var_a0;
                break;
            case 4:
                *va_arg(args, s32*) = uvmd->lodTable->partCount;
                break;
            case 1:
                *va_arg(args, f32*) = uvmd->unkC;
                break;
            case 9:
                *va_arg(args, f32*) = uvmd->unk10;
                break;
            case 8:
                *va_arg(args, s32*) = uvmd->unk5;
                break;
            case 7:
                index = va_arg(args, s32);
                *va_arg(args, s32*) = uvmd->lodTable->partTable[index].unk6;
                break;
        }
    }
}

// Pilotwings 64 uvDobjGetLODIndex, with a zero-radius test first. lodCount is read before
// lodTable (MEASURED: the other order swaps $v0 and $v1).
u8 func_MODL_00608(ModelUVMD* uvmd, f32 dist) {
    ModelLOD* lodTable;
    u8 lodCount;
    u8 i;

    lodCount = uvmd->lodCount;
    lodTable = uvmd->lodTable;
    if (lodTable[0].radius == 0.0f) {
        return 0;
    }
    if (lodTable[lodCount - 1].radius <= dist) {
        return 0xFF;
    }

    for (i = lodCount; i > 0; i--) {
        if (lodTable[i - 1].radius < dist) {
            return i;
        }
    }
    return 0;
}

// Sphere (centre arg0..arg2, radius arg3) against one model part: bounding box, the three axis
// cylinders, the box interior, then the part's display-list triangles through the ISCT
// sphere-triangle slot. Spellings that decide the match (each MEASURED):
// the declaration order (homes at the ROM's offsets), the integer zeros, the dead prints and
// their positions, and the empty do-while statements in the cylinder blocks.
s16 func_MODL_006B4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, Mtx4F arg4, ModelPart* arg5, ModelUVMD* arg6) {
    Mtx4F inv;
    Vec3F center;
    Vec3F rad;
    ModelBox* box;
    ModelCylHit* cyl;
    ModelHit* hit;
    s32 startCount;
    Vec3F* nrm;
    s32 query;
    f32 h;
    f32 len;
    f32 max;
    s32 ret;
    s32 i0;
    s32 i1;
    s32 n;
    s32 i2;
    s32 base;
    s32 first;
    f32 d0;
    f32 d1;
    f32 d2;
    f32 d3;
    f32 d4;
    f32 d5;
    s32 count;
    s32 cmd;
    Vec3F tmp;
    Vtx* vtx;
    Gfx* dl;
    s32 vtxIdx[32];
    u32 w0;
    u32 w1;
    s32 k;
    f32 dz;
    f32 dy;
    f32 dx;
    s16* v0;
    s16* v1;
    s16* v2;
    s32 face;
    s32* p;
    s32 i;

    startCount = *D_MODL_B00018;
    center.x = arg0; center.y = arg1; center.z = arg2;
    rad.x = arg3; rad.y = arg3; rad.z = arg3;
    if (D_MODL_B00024->invert(inv, arg4) == 0) {
        return -1;
    }
    D_MODL_B00024->localToWorld(inv, &center, &center);
    D_MODL_B00024->rotate(inv, &rad, &rad);
    rad.x = FABS(rad.x);
    rad.y = FABS(rad.y);
    rad.z = FABS(rad.z);
    arg3 = MAX(MAX(rad.x, rad.y), rad.z);
    D_MODL_B0002C->get(0, 1, &query, 0);
    if (arg6->unk5 & 2) {
        box = &arg5->box;
        d0 = box->unk0 - center.x;
        if (arg3 < d0) {
            return -1;
        }
        d1 = center.x - box->unkC;
        if (arg3 < d1) {
            return -1;
        }
        d2 = box->unk4 - center.y;
        if (arg3 < d2) {
            return -1;
        }
        d3 = center.y - box->unk10;
        if (arg3 < d3) {
            return -1;
        }
        d4 = box->unk8 - center.z;
        if (arg3 < d4) {
            return -1;
        }
        d5 = center.z - box->unk14;
        if (arg3 < d5) {
            return -1;
        }
        if (0) {
            _uvDebugPrintf("        checking bboxs %f %f %f\n", center.x, center.y, center.z);
        }
        if (0) {
            _uvDebugPrintf("        passed bbox test\n");
        }
    }
    if (arg6->unk5 & 0x10) {
        if ((query != 0) && (*D_MODL_B0001C < D_MODL_B0002C->getCylMax())) {
            box = &arg5->box;
            h = (arg3 * arg3) - ((center.y * center.y) + (center.z * center.z));
            if (((center.y * center.y) + (center.z * center.z)) <= (arg3 * arg3)) {
                h = D_MODL_B00034->sqrtF(h);
                len = arg5->box.unkC - arg5->box.unk0;
                if (len > 0.00001f) {
                    if ((box->unk0 <= (center.x + h)) && ((center.x - h) <= box->unkC)) {
                        cyl = &D_MODL_B0002C->getCyls()[*D_MODL_B0001C];
                        cyl->id = *D_MODL_B00014;
                        tmp.x = box->unk0;
                        tmp.y = 0;
                        tmp.z = 0;
                        D_MODL_B00024->localToWorld(arg4, &cyl->start, &tmp);
                        tmp.x = box->unkC;
                        D_MODL_B00024->localToWorld(arg4, &cyl->end, &tmp);
                        cyl->len = len;
                        cyl->offset = -box->unk0 / len;
                        if (arg5->stateCount != 0) {
                            do {
                            } while (0);
                            cyl->state = arg5->stateTable->state;
                        }
                        *D_MODL_B0001C += 1;
                    }
                }
            }
        }
    } else if (arg6->unk5 & 0x20) {
        if ((query != 0) && (*D_MODL_B0001C < D_MODL_B0002C->getCylMax())) {
            box = &arg5->box;
            h = (arg3 * arg3) - ((center.x * center.x) + (center.z * center.z));
            if (((center.x * center.x) + (center.z * center.z)) <= (arg3 * arg3)) {
                h = D_MODL_B00034->sqrtF(h);
                len = arg5->box.unk10 - arg5->box.unk4;
                if (len > 0.00001f) {
                    if ((box->unk4 <= (center.y + h)) && ((center.y - h) <= box->unk10)) {
                        cyl = &D_MODL_B0002C->getCyls()[*D_MODL_B0001C];
                        cyl->id = *D_MODL_B00014;
                        tmp.y = box->unk4;
                        tmp.x = 0;
                        tmp.z = 0;
                        D_MODL_B00024->localToWorld(arg4, &cyl->start, &tmp);
                        tmp.y = box->unk10;
                        D_MODL_B00024->localToWorld(arg4, &cyl->end, &tmp);
                        cyl->len = len;
                        cyl->offset = -box->unk4 / len;
                        do {
                        } while (0);
                        if (arg5->stateCount != 0) {
                            cyl->state = arg5->stateTable->state;
                        }
                        *D_MODL_B0001C += 1;
                    }
                }
            }
        }
    } else if (arg6->unk5 & 0x40) {
        if ((query != 0) && (*D_MODL_B0001C < D_MODL_B0002C->getCylMax())) {
            box = &arg5->box;
            h = (arg3 * arg3) - ((center.x * center.x) + (center.y * center.y));
            if (((center.x * center.x) + (center.y * center.y)) <= (arg3 * arg3)) {
                h = D_MODL_B00034->sqrtF(h);
                len = arg5->box.unk14 - arg5->box.unk8;
                if (len > 0.00001f) {
                    if ((box->unk8 <= (center.z + h)) && ((center.z - h) <= box->unk14)) {
                        cyl = &D_MODL_B0002C->getCyls()[*D_MODL_B0001C];
                        cyl->id = *D_MODL_B00014;
                        tmp.z = box->unk8;
                        tmp.x = 0;
                        tmp.y = 0;
                        D_MODL_B00024->localToWorld(arg4, &cyl->start, &tmp);
                        tmp.z = box->unk14;
                        D_MODL_B00024->localToWorld(arg4, &cyl->end, &tmp);
                        cyl->len = len;
                        cyl->offset = -box->unk8 / len;
                        do {
                        } while (0);
                        if (arg5->stateCount != 0) {
                            cyl->state = arg5->stateTable->state;
                        }
                        *D_MODL_B0001C += 1;
                    }
                }
            }
        }
    } else if (!(arg6->unk5 & 4)) {
        if (0) {
            _uvDebugPrintf("in bbox\n");
        }
        nrm = &D_MODL_B00010[*D_MODL_B00018];
        dz = 0;
        dy = 0;
        dx = 0;
        if (d0 > 0) {
            dx += d0 / arg3;
        }
        if (d1 > 0) {
            dx += d1 / arg3;
        }
        if (d2 > 0) {
            dy += d2 / arg3;
        }
        if (d3 > 0) {
            dy += d3 / arg3;
        }
        if (d4 > 0) {
            dz += d4 / arg3;
        }
        if (d5 > 0) {
            dz += d5 / arg3;
        }
        if (0) {
            _uvDebugPrintf("   tv = %f %f %f\n", dx, dy, dz);
        }
        if (0) {
            _uvDebugPrintf("   inside case\n");
        }
        if ((dx == 0) && (dy == 0) && (dz == 0)) {
            max = -1e10f;
            if (max < d1) {
                max = d1;
                face = 1;
            }
            if (max < d0) {
                max = d0;
                face = -1;
            }
            if (max < d3) {
                max = d3;
                face = 2;
            }
            if (max < d2) {
                max = d2;
                face = -2;
            }
            if (max < d5) {
                max = d5;
                face = 3;
            }
            if (max < d4) {
                max = d4;
                face = -3;
            }
            if (0) {
                _uvDebugPrintf("   max = %f  face = %d _dbnhits = %d\n", max, face, *D_MODL_B00018);
            }
            D_MODL_B00030->faceNormal(arg4, face, nrm);
            D_MODL_B00004[*D_MODL_B00018] = MIN(-max / arg3, 1.0);
            D_MODL_B0000C[*D_MODL_B00018] |= 1;
        } else {
            if (0) {
                _uvDebugPrintf("   outside case\n");
            }
            arg3 = D_MODL_B00034->sqrtF((dx * dx) + (dy * dy) + (dz * dz));
            if (arg3 > 1.0f) {
                return -1;
            }
            nrm->x = -dx / arg3;
            nrm->y = -dy / arg3;
            nrm->z = -dz / arg3;
            D_MODL_B00024->rotate(arg4, nrm, nrm);
            D_MODL_B00004[*D_MODL_B00018] = arg3;
        }
        if (0) {
            _uvDebugPrintf("  hits = %d  dist = %f  nrm = %f %f %f\n", *D_MODL_B00018, D_MODL_B00004[*D_MODL_B00018], nrm->x, nrm->y, nrm->z);
        }
        D_MODL_B00008[*D_MODL_B00018] = *D_MODL_B00014;
        if (query != 0) {
            hit = &D_MODL_B0002C->getHits()[*D_MODL_B00018];
            hit->v[0] = box->unk0;
            hit->v[1] = box->unk4;
            hit->v[2] = box->unk8;
            hit->v[3] = box->unkC;
            hit->v[4] = box->unk10;
            hit->v[5] = box->unk14;
            D_MODL_B00024->copy(hit->mtx, inv);
            hit->flags &= ~1;
            if (arg5->stateCount != 0) {
                hit->state = arg5->stateTable->state;
            }
        }
        *D_MODL_B00018 += 1;
        return 1;
    }
    if (!(arg6->unk5 & 4)) {
        return *D_MODL_B00018 - startCount;
    }
    vtx = arg6->vtxTable;
    if (0) {
        _uvDebugPrintf("       checking surfaces for sphere\n");
    }
    for (p = vtxIdx; p < &vtxIdx[32]; p++) {
        *p = -1;
    }
    for (i = 0; i < arg5->stateCount; i++) {
        dl = arg5->stateTable[i].dlist;
        dl = (Gfx*)((u32)dl | 0x80000000);
        while (TRUE) {
            w0 = dl->words.w0;
            w1 = dl->words.w1;
            cmd = w0 & 0xFF000000;
            if (cmd == 0xDF000000) {
                break;
            }
            if (cmd == 0x01000000) {
                base = (w1 - (u32)arg6->vtxTable + 0x80000000) >> 4;
                count = (w0 & 0xFF000) >> 12;
                first = ((w0 & 0xFE) >> 1) - count;
                for (k = 0; k < count; k++) {
                    vtxIdx[k + first] = base + k;
                }
            } else {
                n = 1;
                if (cmd == 0x06000000) {
                    n = 2;
                }
                for (k = 0; k < n; k++) {
                    if (k == 0) {
                        i0 = (w0 & 0xFF0000) >> 17;
                        i1 = (w0 & 0xFF00) >> 9;
                        i2 = (w0 & 0xFF) >> 1;
                    } else {
                        i0 = (w1 & 0xFF0000) >> 17;
                        i1 = (w1 & 0xFF00) >> 9;
                        i2 = (w1 & 0xFF) >> 1;
                    }
                    i0 = vtxIdx[i0];
                    i1 = vtxIdx[i1];
                    i2 = vtxIdx[i2];
                    v0 = vtx[i0].v.ob;
                    v1 = vtx[i1].v.ob;
                    v2 = vtx[i2].v.ob;
                    ret = D_MODL_B00030->sphereTriangle(center.x, center.y, center.z, arg3, 1.0f, v0[0], v0[1], v0[2], v1[0],
                                                        v1[1], v1[2], v2[0], v2[1], v2[2],
                                                        &D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00004[*D_MODL_B00018]);
                    if (ret != 0) {
                        D_MODL_B00008[*D_MODL_B00018] = *D_MODL_B00014;
                        D_MODL_B00004[*D_MODL_B00018] /= -arg3;
                        if (0) {
                            _uvDebugPrintf("         hit surf with *_dbnhits = %d\n", *D_MODL_B00018);
                        }
                        if (ret == 1) {
                            D_MODL_B0000C[*D_MODL_B00018] |= 1;
                        }
                        D_MODL_B00024->rotate(arg4, &D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018]);
                        D_MODL_B00028->normal(&D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018]);
                        if (query != 0) {
                            hit = &D_MODL_B0002C->getHits()[*D_MODL_B00018];
                            hit->v[0] = v0[0];
                            hit->v[1] = v0[1];
                            hit->v[2] = v0[2];
                            hit->v[3] = v1[0];
                            hit->v[4] = v1[1];
                            hit->v[5] = v1[2];
                            hit->v[6] = v2[0];
                            hit->v[7] = v2[1];
                            hit->v[8] = v2[2];
                            hit->flags |= 1;
                            hit->state = arg5->stateTable[i].state;
                            D_MODL_B00024->localToWorld(arg4, (Vec3F*)&hit->v[0], (Vec3F*)&hit->v[0]);
                            D_MODL_B00024->localToWorld(arg4, (Vec3F*)&hit->v[3], (Vec3F*)&hit->v[3]);
                            D_MODL_B00024->localToWorld(arg4, (Vec3F*)&hit->v[6], (Vec3F*)&hit->v[6]);
                            hit->nrm = D_MODL_B00010[*D_MODL_B00018];
                        }
                        *D_MODL_B00018 += 1;
                        if (*D_MODL_B00018 >= D_MODL_B0002C->getMaxHits()) {
                            *D_MODL_B00018 -= 1;
                            return *D_MODL_B00018 - startCount;
                        }
                    }
                }
            }
            dl++;
        }
    }
    return *D_MODL_B00018 - startCount;
}

s16 func_MODL_0199C(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, Mtx4F arg6, ModelPart* arg7, ModelUVMD* arg8) {
    Mtx4F inv;
    Vec3F start;
    Vec3F end;
    u8 boxHits;
    f32 t;
    f32 t0;
    f32 t1;
    s16 hits;
    s16 i;
    s16 j;
    s16 face0;
    s16 face1;
    s16 k;
    Gfx* dl;
    s32 w0;
    s32 w1;
    s32 cmd;
    s32 n;
    Vtx* vtx;
    s32 i0;
    s32 i1;
    s32 i2;
    s32 base;
    s32 first;
    s32 vtxIdx[32];
    s32 count;

    if (D_MODL_B00024->invert(inv, arg6) == 0) {
        return -1;
    }
    start.x = arg0;
    start.y = arg1;
    start.z = arg2;
    end.x = arg3;
    end.y = arg4;
    end.z = arg5;
    D_MODL_B00024->localToWorld(inv, &start, &start);
    D_MODL_B00024->localToWorld(inv, &end, &end);
    hits = 0;
    if (arg8->unk5 & 2) {
        boxHits = func_MODL_022E4(start.x, start.y, start.z, end.x, end.y, end.z, &arg7->box, &t0, &t1, &face0, &face1);
        ("             checking seg in bbox returned %d hits\n", boxHits);
        if (boxHits == 0) {
            return -1;
        }
    }
    if (!(arg8->unk5 & 4)) {
        ("               no surfaces %d hits\n", boxHits);
        D_MODL_B00030->faceNormal(arg6, face0, &D_MODL_B00010[*D_MODL_B00018]);
        D_MODL_B00028->mul(&D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018], arg8->unk10);
        D_MODL_B00008[*D_MODL_B00018] = *D_MODL_B00014;
        if (boxHits == 1) {
            D_MODL_B00004[*D_MODL_B00018] = t0;
        } else if (boxHits == 2) {
            D_MODL_B00004[*D_MODL_B00018] = t0;
            *D_MODL_B00018 += 1;
            D_MODL_B00008[*D_MODL_B00018] = *D_MODL_B00014;
            D_MODL_B00030->faceNormal(arg6, face1, &D_MODL_B00010[*D_MODL_B00018]);
            D_MODL_B00028->mul(&D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018], arg8->unk10);
            D_MODL_B00004[*D_MODL_B00018] = t1;
        } else if (boxHits == 3) {
            D_MODL_B00004[*D_MODL_B00018] = 1.0f;
        }
        *D_MODL_B00018 += 1;
        return 1;
    }
    ("                checking surfaces for seg\n");
    for (j = 0; j < 32; j++) {
        vtxIdx[j] = -1;
    }
    for (i = 0; i < arg7->stateCount; i++) {
        dl = arg7->stateTable[i].dlist;
        dl = (Gfx*)((u32)dl | 0x80000000);
        while (TRUE) {
            w0 = dl->words.w0;
            w1 = dl->words.w1;
            cmd = w0 & 0xFF000000;
            if (cmd == 0xDF000000) {
                break;
            }
            k = 0;
            if (cmd == 0x01000000) {
                base = (w1 - (s32)arg8->vtxTable + 0x80000000) >> 4;
                count = (w0 & 0xFF000) >> 12;
                first = ((w0 & 0xFE) >> 1) - count;
                // one line: IDO's assembler breaks scheduling ties by source line, and the ROM
                // issues the store address before the loop test (MEASURED: two lines swap them)
                for (; k < count; k++) vtxIdx[k + first] = k + base;
            } else {
                n = 1;
                if (cmd == 0x06000000) {
                    n = 2;
                }
                for (; k < n; k++) {
                    vtx = arg8->vtxTable;
                    if (k == 0) {
                        i0 = (w0 & 0xFF0000) >> 17;
                        i1 = (w0 & 0xFF00) >> 9;
                        i2 = (w0 & 0xFF) >> 1;
                    } else {
                        i0 = (w1 & 0xFF0000) >> 17;
                        i1 = (w1 & 0xFF00) >> 9;
                        i2 = (w1 & 0xFF) >> 1;
                    }
                    i0 = vtxIdx[i0];
                    i1 = vtxIdx[i1];
                    i2 = vtxIdx[i2];
                    ("          seg: (%.1f %.1f %.1f) - (%.1f %.1f %.1f)\n", start.x, start.y, start.z, end.x, end.y, end.z);
                    ("          v0:  (%d %d %d)\n", vtx[i0].v.ob[0], vtx[i0].v.ob[1], vtx[i0].v.ob[2]);
                    ("          v1:  (%d %d %d)\n", vtx[i1].v.ob[0], vtx[i1].v.ob[1], vtx[i1].v.ob[2]);
                    ("          v2:  (%d %d %d)\n", vtx[i2].v.ob[0], vtx[i2].v.ob[1], vtx[i2].v.ob[2]);
                    if (D_MODL_B00030->segTriangle(start.x, start.y, start.z, end.x, end.y, end.z, vtx[i0].v.ob[0],
                                                   vtx[i0].v.ob[1], vtx[i0].v.ob[2], vtx[i1].v.ob[0], vtx[i1].v.ob[1], vtx[i1].v.ob[2],
                                                   vtx[i2].v.ob[0], vtx[i2].v.ob[1], vtx[i2].v.ob[2], 1.0f, 1.0f, &t,
                                                   &D_MODL_B00010[*D_MODL_B00018]) != 0) {
                        ("          hit a surface\n");
                        D_MODL_B00008[*D_MODL_B00018] = *D_MODL_B00014;
                        D_MODL_B00004[*D_MODL_B00018] = t;
                        D_MODL_B00024->rotate(arg6, &D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018]);
                        D_MODL_B00028->mul(&D_MODL_B00010[*D_MODL_B00018], &D_MODL_B00010[*D_MODL_B00018], arg8->unk10);
                        *D_MODL_B00018 += 1;
                        hits++;
                    }
                }
            }
            dl++;
        }
    }
    if (hits != 0) {
        return hits;
    }
    return -1;
}

s32 func_MODL_0215C(f32 arg0, f32 arg1, f32 arg2, Mtx4F arg3, ModelPart* arg4) {
    Mtx4F sp28;
    Vec3F sp1C;

    if (arg4->box.unk0 == 1e10f) {
        return -1;
    }
    sp1C.x = arg0;
    sp1C.y = arg1;
    sp1C.z = arg2;
    if (D_MODL_B00024->invert(sp28, arg3) == 0) {
        return -1;
    }
    D_MODL_B00024->localToWorld(sp28, &sp1C, &sp1C);
    if (func_MODL_02224(sp1C.x, sp1C.y, sp1C.z, &arg4->box) != 0) {
        return 0;
    }
    return -1;
}

// Pilotwings 64 func_80215CBC
s32 func_MODL_02224(f32 arg0, f32 arg1, f32 arg2, ModelBox* arg3) {
    if (arg0 < arg3->unk0) {
        return 0;
    }
    if (arg3->unkC < arg0) {
        return 0;
    }
    if (arg1 < arg3->unk4) {
        return 0;
    }
    if (arg3->unk10 < arg1) {
        return 0;
    }
    if (arg2 < arg3->unk8) {
        return 0;
    }
    if (arg3->unk14 < arg2) {
        return 0;
    }
    return 1;
}

// Pilotwings 64 func_802153D8
u8 func_MODL_022E4(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, ModelBox* arg6, f32* arg7, f32* arg8, s16* arg9, s16* arg10) {
    s32 i;
    f32* sp5C[2];
    s16* sp54[2];
    s32 pad[2];
    f32 var_fa0;
    f32 sp44;
    f32 sp40;
    f32 var_fa1;
    f32 sp38;
    f32 sp34;
    f32 var_fv1;
    f32 temp_fv0;
    f32 temp_fv1;
    f32 temp_fa0;
    f32 temp_fa1;

    i = 0;

    sp5C[0] = arg7;
    sp5C[1] = arg8;
    sp54[0] = arg9;
    sp54[1] = arg10;
    if (arg3 < arg0) {
        sp44 = arg0;
        sp38 = arg3;
    } else {
        sp44 = arg3;
        sp38 = arg0;
    }
    if (arg4 < arg1) {
        sp40 = arg1;
        sp34 = arg4;
    } else {
        sp40 = arg4;
        sp34 = arg1;
    }
    if (arg5 < arg2) {
        var_fa1 = arg2;
        var_fv1 = arg5;
    } else {
        // clang-format off
        var_fa1 = arg5; \
        var_fv1 = arg2;
        // clang format on
    }

    if (sp44 < arg6->unk0) {
        *sp54[i] = -1;
        return 0;
    }

    if (arg6->unkC < sp38) {
        *sp54[i] = 1;
        return 0;
    }

    if (sp40 < arg6->unk4) {
        *sp54[i] = -2;
        return 0;
    }

    if (arg6->unk10 < sp34) {
        *sp54[i] = 2;
        return 0;
    }

    if (var_fa1 < arg6->unk8) {
        *sp54[i] = -3;
        return 0;
    }

    if (arg6->unk14 < var_fv1) {
        *sp54[i] = 3;
        return 0;
    }
    if ((sp44 <= arg6->unkC) && (arg6->unk0 <= sp38) && (sp40 <= arg6->unk10) && (arg6->unk4 <= sp34) && (var_fa1 <= arg6->unk14) && (arg6->unk8 <= var_fv1)) {
        *sp54[i] = -1;
        return 3;
    }

    temp_fa1 = arg3 - arg0;
    temp_fa0 = arg4 - arg1;
    temp_fv1 = arg5 - arg2;

    if (var_fv1 <= arg6->unk8) {
        if (temp_fv1 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unk8 - arg2) / temp_fv1;
        }
        temp_fv0 = (var_fa0 * temp_fa1) + arg0;
        if ((arg6->unk0 <= temp_fv0) && (temp_fv0 <= arg6->unkC)) {
            temp_fv0 = (var_fa0 * temp_fa0) + arg1;
            if ((arg6->unk4 <= temp_fv0) && (temp_fv0 <= arg6->unk10)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = -3;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    if (arg6->unk14 <= var_fa1) {
        if (temp_fv1 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unk14 - arg2) / temp_fv1;
        }
        temp_fv0 = (var_fa0 * temp_fa1) + arg0;
        if ((arg6->unk0 <= temp_fv0) && (temp_fv0 <= arg6->unkC)) {
            temp_fv0 = (var_fa0 * temp_fa0) + arg1;
            if ((arg6->unk4 <= temp_fv0) && (temp_fv0 <= arg6->unk10)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = 3;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    if (sp34 <= arg6->unk4) {
        if (temp_fa0 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unk4 - arg1) / temp_fa0;
        }
        temp_fv0 = (var_fa0 * temp_fa1) + arg0;
        if ((arg6->unk0 <= temp_fv0) && (temp_fv0 <= arg6->unkC)) {
            temp_fv0 = (var_fa0 * temp_fv1) + arg2;
            if ((arg6->unk8 <= temp_fv0) && (temp_fv0 <= arg6->unk14)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = -2;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    if (arg6->unk10 <= sp40) {
        if (temp_fa0 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unk10 - arg1) / temp_fa0;
        }
        temp_fv0 = (var_fa0 * temp_fa1) + arg0;
        if ((arg6->unk0 <= temp_fv0) && (temp_fv0 <= arg6->unkC)) {
            temp_fv0 = (var_fa0 * temp_fv1) + arg2;
            if ((arg6->unk8 <= temp_fv0) && (temp_fv0 <= arg6->unk14)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = 2;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    if (sp38 <= arg6->unk0) {
        if (temp_fa1 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unk0 - arg0) / temp_fa1;
        }
        temp_fv0 = (var_fa0 * temp_fv1) + arg2;
        if ((arg6->unk8 <= temp_fv0) && (temp_fv0 <= arg6->unk14)) {
            temp_fv0 = (var_fa0 * temp_fa0) + arg1;
            if ((arg6->unk4 <= temp_fv0) && (temp_fv0 <= arg6->unk10)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = -1;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    if (arg6->unkC <= sp44) {
        if (temp_fa1 == 0.0f) {
            var_fa0 = 0.0f;
        } else {
            var_fa0 = (arg6->unkC - arg0) / temp_fa1;
        }
        temp_fv0 = (var_fa0 * temp_fv1) + arg2;
        if ((arg6->unk8 <= temp_fv0) && (temp_fv0 <= arg6->unk14)) {
            temp_fv0 = (var_fa0 * temp_fa0) + arg1;
            if ((arg6->unk4 <= temp_fv0) && (temp_fv0 <= arg6->unk10)) {
                *sp5C[i] = var_fa0;
                *sp54[i] = 1;
                i++;
                if (i == 2) {
                    return 2;
                }
            }
        }
    }

    return i;
}

// Pilotwings 64 _uvDbMstackReset
void _uvDbMstackReset(void) {
    D_MODL_D00000 = -1;
}

Mtx4F* _uvDbMstackTop(void) {
    return &D_MODL_B00020[D_MODL_D00000];
}

void _uvDbMstackPush(Mtx4F src) {
    D_MODL_D00000 = D_MODL_D00000 + 1;
    if (D_MODL_D00000 >= D_MODL_B00000) {
        return;
    }
    if (D_MODL_D00000 == 0) {
        D_MODL_B00024->copy(D_MODL_B00020[D_MODL_D00000], src);
        return;
    }
    D_MODL_B00024->mulBA(D_MODL_B00020[D_MODL_D00000], D_MODL_B00020[D_MODL_D00000 - 1], src);
}

void _uvDbMstackPop(void) {
    if (D_MODL_D00000 < 0) {
        return;
    }
    D_MODL_D00000 -= 1;
}

// the state pointer local moves the spill slot to the ROM's 0x40 (MEASURED)
void func_MODL_02BB8(ModelUVMD* uvmd, s32 arg1, s32 arg2) {
    s32 i;
    s32 j;
    s32 k;
    ModelLOD* lod;
    ModelPart* part;
    ModelState* state;

    for (i = 0; i < uvmd->lodCount; i++) {
        lod = &uvmd->lodTable[i];
        for (j = 0; j < lod->partCount; j++) {
            part = &lod->partTable[j];
            for (k = 0; k < part->stateCount; k++) {
                state = &part->stateTable[k];
                D_MODL_B00038->unk24(state, arg1, arg2);
            }
        }
    }
}

s32 func_MODL_02CEC(ModelUVMD* uvmd, ModelState** arg1, s32 arg2) {
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    ModelLOD* lod;
    ModelPart* part;
    ModelState* state;

    count = 0;
    for (i = 0; i < uvmd->lodCount; i++) {
        lod = &uvmd->lodTable[i];
        for (j = 0; j < lod->partCount; j++) {
            part = &lod->partTable[j];
            for (k = 0; k < part->stateCount; k++) {
                state = &part->stateTable[k];
                if (D_MODL_B00038->unk28(state, arg2) != 0) {
                    arg1[count] = state;
                    count++;
                }
            }
        }
    }
    return count;
}

void func_MODL_02E50(s32 modelId, s32 arg1) {
    ModelUVMD* uvmd;

    uvmd = func_80001724('UVMD', modelId);
    if (uvmd != NULL && uvmd->unk20 != NULL) {
        uvmd->unk20->unk38 = arg1;
    }
}

// module descriptor: interface size and entry function (the last .data object)
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ModelInterface*);
} D_MODL_D00004 = { 0x50, 0, func_MODL_00000 };

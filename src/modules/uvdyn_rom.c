// uvdyn_rom.o: engine dynamics module (udyn). Rigid-body integration helpers, vehicles (DynVehicle:
// a body with up to two collision shapes and wheels), free bodies (DynBody), collision shapes
// (DynShape, each driving an isct query object) and groups (DynGroup) that step vehicles and
// bodies together. New in Beetle: Pilotwings 64 has no counterpart.
// All functions match.
#include "common.h"
#include "kernel.h"
#include "macros.h"

typedef struct {
    union {
        struct {
            f32 x, y, z;
        };
        f32 f[3];
    };
} Vec3F;

typedef struct {
    f32 m[4][4];
} Mtx4F;

// Data model. Offsets are measured from the users; names are inferred.
typedef struct Quat {
    f32 x; // 0x0
    f32 y; // 0x4
    f32 z; // 0x8
    f32 w; // 0xC
} Quat; // size 0x10

typedef struct ModelBounds {
    Vec3F min; // 0x0
    Vec3F max; // 0xC
} ModelBounds; // size 0x18

typedef struct ModelHeader {
    u8 pad0[0x5];
    u8 flags; // 0x5
    u8 pad6[0x2];
} ModelHeader; // size 0x8

typedef struct ModelPart {
    u8 pad0[0x8];
    ModelBounds bounds; // 0x8
    u8 pad20[0xC];
} ModelPart; // size 0x2C

typedef struct DynSphere {
    Vec3F c; // 0x0
    f32 r; // 0xC
} DynSphere; // size 0x10

typedef struct DynHitRef {
    struct IsctHit* hit; // 0x0
    struct DynShape* shape; // 0x4: shape of the vehicle that hit
    s32 seg; // 0x8: segment of the shape's segment list
    u16 end; // 0xC: which end of the segment (0 p0, 1 p1)
    u16 type; // 0xE: 1 other, 2 body, 3 vehicle
    void* target; // 0x10
    f32 unk14; // 0x14
    f32 unk18; // 0x18
    u8 pad1C[0x4];
    f32 unk20; // 0x20
    f32 unk24; // 0x24
    f32 unk28; // 0x28
    Vec3F unk2C; // 0x2C
    Vec3F unk38; // 0x38
    Vec3F unk44; // 0x44
    Vec3F unk50; // 0x50
    Vec3F unk5C; // 0x5C
    Vec3F unk68; // 0x68
    Vec3F unk74; // 0x74
    Vec3F unk80; // 0x80
    Vec3F unk8C; // 0x8C
    Vec3F unk98; // 0x98
    Vec3F unkA4; // 0xA4
    Vec3F unkB0; // 0xB0
    Vec3F unkBC; // 0xBC
    Vec3F unkC8; // 0xC8
    Vec3F unkD4; // 0xD4
    Vec3F unkE0; // 0xE0
    Vec3F unkEC; // 0xEC
    Vec3F unkF8; // 0xF8
    Vec3F unk104; // 0x104
    Vec3F unk110; // 0x110
    Vec3F unk11C; // 0x11C
    Vec3F unk128; // 0x128
    Vec3F unk134; // 0x134
    Vec3F unk140; // 0x140
    Vec3F unk14C; // 0x14C
    Vec3F unk158; // 0x158
    Vec3F unk164; // 0x164
} DynHitRef; // size 0x170 (the vehicle's wheel records, see func_udyn_0A188)

typedef struct DynEvent {
    void* unk0; // 0x0
    s32 unk4; // 0x4
    s16 unk8; // 0x8
    u16 unkA; // 0xA
} DynEvent; // size 0xC

typedef struct DynHit {
    s32 unk0; // 0x0
    u16 unk4; // 0x4
    u8 pad6[0x2];
} DynHit; // size 0x8

typedef struct IsctSegXf {
    Vec3F p0; // 0x0
    Vec3F p1; // 0xC
    s32 unk18; // 0x18
} IsctSegXf; // size 0x1C

typedef struct IsctSeg {
    Vec3F p0; // 0x0
    Vec3F p1; // 0xC
    s32 flags; // 0x18
} IsctSeg; // size 0x1C

typedef struct IsctSegList {
    s32 count; // 0x0
    struct IsctSeg* src[20]; // 0x4: caller segments
    IsctSegXf xf[20]; // 0x54: segments moved by the query matrix
    s32 mode[20]; // 0x284
} IsctSegList; // size 0x2D4

typedef struct IsctSphere {
    Vec3F center; // 0x0
    f32 radius; // 0xC
    Vec3F world; // 0x10: center moved by the query matrix
} IsctSphere; // size 0x1C

typedef union IsctShapeU {
    IsctSegList segs;
    IsctSphere sphere;
} IsctShapeU; // size 0x2D4

typedef struct IsctShape {
    s32 id; // 0x0
    s32 type; // 0x4: 0 segment list, 1 sphere
    IsctShapeU u; // 0x8
    u8 pad2DC[0x6C];
} IsctShape; // size 0x348

typedef struct IsctHit {
    void* src; // 0x0
    s32 type; // 0x4
    s32 kind; // 0x8
    u32 unk0C; // 0xC: id of the object hit (display object id | part << 24)
    s32 flags; // 0x10
    Vec3F pos; // 0x14
    u8 pad20[0xC];
    f32 t; // 0x2C
    u8 pad30[0x4];
    Vec3F normal; // 0x34
    u8 pad40[0x18];
} IsctHit; // size 0x58

typedef struct IsctObj {
    s32 id; // 0x0
    u8 pad4[0x8];
    s32 unk0C; // 0xC
    u8 flags; // 0x10
    u8 pad11[0x7];
    struct IsctShape* shape; // 0x18
    u8 pad1C[0xE68];
    Mtx4F mtx; // 0xE84
    u8 padEC4[0x1C];
    s32 unkEE0[5]; // 0xEE0
    f32 unkEF4[5]; // 0xEF4
    u16 unkF08[5]; // 0xF08
    u16 unkF12; // 0xF12: count of unkEF4/unkF08 entries
} IsctObj; // size 0xF14

typedef struct DynWord {
    struct DynVehicle* veh; // 0x0
} DynWord; // size 0x4

typedef struct DynGroupEntry {
    s32 unk0; // 0x0
    u8 pad4[0x74];
} DynGroupEntry; // size 0x78

typedef struct DynContact {
    s32 unk0; // 0x0
    u8 pad4[0x24];
} DynContact; // size 0x28

typedef struct DynWheel {
    s32 unk0; // 0x0
    u8 pad4[0x16C];
} DynWheel; // size 0x170

typedef struct DynShapeSphere {
    Vec3F center; // 0x0: sphere center at the previous step
    Vec3F dir; // 0xC: previous center minus current center, normalised
    f32 dist; // 0x18: distance moved
} DynShapeSphere; // size 0x1C

typedef union DynShapeU {
    Vec3F segs[40]; // segment list: end point pairs (world space) at the previous step
    DynShapeSphere sphere;
} DynShapeU; // size 0x1E0

typedef struct DynShape {
    s32 id; // 0x0
    u16 active; // 0x4
    u8 pad6[0x2];
    struct DynVehicle* owner; // 0x8
    struct IsctObj* isct; // 0xC
    s32 unk10; // 0x10
    f32 unk14; // 0x14
    f32 unk18; // 0x18
    DynShapeU u; // 0x1C
    u8 pad1FC[0x40];
    u16 unk23C; // 0x23C
    u8 pad23E[0x2];
    void (*callbacks[6])(); // 0x240: called with (shape, args[i]) or (data, args[i], shape)
    void* args[6]; // 0x258
} DynShape; // size 0x270

typedef struct DynVehicle {
    s32 id; // 0x0
    s32 unk4; // 0x4: -1: no contacts with other vehicles; else count of others[]
    struct DynVehicle* others[2]; // 0x8
    s32 unk10; // 0x10
    struct DynGroup* group; // 0x14
    s32 shapeCount; // 0x18
    struct DynShape* shapes[2]; // 0x1C
    s32 unk24; // 0x24
    s32 unk28; // 0x28
    s32 unk2C; // 0x2C
    f32 unk30; // 0x30: smallest hit fraction of this step
    s32 unk34; // 0x34: hit count (hits[])
    s32 wheelCount; // 0x38
    IsctHit hits[10]; // 0x3C: segment hits found by func_udyn_0C570
    DynWheel wheels[10]; // 0x3AC
    s32 unk120C; // 0x120C
    u16 unk1210; // 0x1210
    u8 pad1212[0x2];
    s32 unk1214[4]; // 0x1214
    u16 unk1224[4]; // 0x1224
    s32 unk122C[4]; // 0x122C
    Vec3F unk123C[4]; // 0x123C
    u16 unk126C[4]; // 0x126C: state of the unk122C entries (1 kept, 2 hit again, 3 other)
    s32 unk1274; // 0x1274
    s32 unk1278[4]; // 0x1278
    u16 unk1288[4]; // 0x1288
    s32 unk1290[4]; // 0x1290
    struct IsctHit* unk12A0[4]; // 0x12A0
    f32 unk12B0; // 0x12B0
    u16 unk12B4; // 0x12B4
    u16 unk12B6; // 0x12B6
    f32 unk12B8; // 0x12B8
    f32 unk12BC; // 0x12BC
    Vec3F unk12C0; // 0x12C0
    u16 unk12CC; // 0x12CC
    u16 unk12CE; // 0x12CE
    u16 unk12D0; // 0x12D0
    u16 unk12D2; // 0x12D2
    u16 unk12D4; // 0x12D4
    u16 unk12D6; // 0x12D6
    u16 unk12D8; // 0x12D8
    u16 unk12DA; // 0x12DA
    DynSphere sphere; // 0x12DC: bounds of the last step's motion
    Mtx4F mtx; // 0x12EC
    Mtx4F prevMtx; // 0x132C
    Mtx4F deltaMtx; // 0x136C
    Mtx4F unk13AC; // 0x13AC
    Mtx4F unk13EC; // 0x13EC
    Mtx4F unk142C; // 0x142C
    Vec3F unk146C; // 0x146C
    Vec3F unk1478; // 0x1478
    s32 flags; // 0x1484
    f32 unk1488; // 0x1488
    f32 unk148C; // 0x148C
    Vec3F unk1490; // 0x1490
    Vec3F unk149C; // 0x149C
    s32 unk14A8; // 0x14A8
    f32 unk14AC; // 0x14AC
    f32 unk14B0; // 0x14B0
    f32 unk14B4; // 0x14B4
    s32 unk14B8; // 0x14B8
    Vec3F unk14BC; // 0x14BC
    Vec3F unk14C8; // 0x14C8
    Vec3F unk14D4; // 0x14D4
    Vec3F unk14E0; // 0x14E0
    Vec3F unk14EC; // 0x14EC
    Vec3F unk14F8; // 0x14F8
    Vec3F unk1504; // 0x1504
    Vec3F unk1510; // 0x1510
    u16 unk151C; // 0x151C
    u16 unk151E; // 0x151E
    Vec3F unk1520; // 0x1520
    Vec3F unk152C; // 0x152C
    Vec3F unk1538; // 0x1538
    u16 unk1544; // 0x1544
    u8 pad1546[0x2];
    u16 unk1548; // 0x1548: stepped this round (func_udyn_0C570)
    u8 pad154A[0x2];
    u16 unk154C; // 0x154C
    u8 pad154E[0x2];
    void (*callbacks[10])(); // 0x1550: called with (veh, args[i]) or (data, args[i], veh)
    void* args[10]; // 0x1578
} DynVehicle; // size 0x15A0

typedef struct DynBody {
    s32 id; // 0x0
    u16 unk4; // 0x4
    u8 pad6[0x2];
    struct DynGroup* group; // 0x8
    s32 unkC; // 0xC
    s32 dobj; // 0x10: display object
    s32 part; // 0x14: model part
    Mtx4F mtx; // 0x18
    Mtx4F prevMtx; // 0x58
    Mtx4F deltaMtx; // 0x98
    Mtx4F unkD8; // 0xD8
    Vec3F unk118; // 0x118
    Vec3F unk124; // 0x124
    u8 pad130[0x4];
    f32 unk134; // 0x134
    f32 unk138; // 0x138
    DynSphere sphere; // 0x13C
    Vec3F localVel; // 0x14C
    Vec3F prevLocalVel; // 0x158
    Vec3F vel; // 0x164
    Vec3F prevVel; // 0x170
    Vec3F angVel; // 0x17C
    Vec3F prevAngVel; // 0x188
    Vec3F unk194; // 0x194
    u16 unk1A0; // 0x1A0
    u16 unk1A2; // 0x1A2
    u16 unk1A4; // 0x1A4
    u8 pad1A6[0x2];
} DynBody; // size 0x1A8

typedef struct DynGroup {
    s32 id; // 0x0
    u16 unk4; // 0x4
    u8 pad6[0xA];
    s32 consCount; // 0x10
    struct DynHitRef* cons[20]; // 0x14
    u16 consFlags[20]; // 0x64: nonzero: record already filled this step (func_udyn_0C570)
    f32** A; // 0x8C: constraint matrix rows (20 x 20)
    f32* b; // 0x90: constraint vector
    s32 vehicleCount; // 0x94
    struct DynVehicle* vehicles[10]; // 0x98
    DynGroupEntry unkC0[220]; // 0xC0
    s32 unk67E0[220]; // 0x67E0
    s32 unk6B50[220]; // 0x6B50
    DynContact contacts[20]; // 0x6EC0
    s32 unk71E0[50]; // 0x71E0: display objects found by the segment query
    u16 unk72A8[50]; // 0x72A8
    DynGroupEntry unk730C[150]; // 0x730C
    u32 unkB95C[150]; // 0xB95C: u32, see func_udyn_0F78C
    s32 unkBBB4[30]; // 0xBBB4
    u16 unkBC2C[30]; // 0xBC2C
    u16 unkBC68[30]; // 0xBC68
    DynWord unkBCA4[30]; // 0xBCA4
    DynGroupEntry unkBD1C[120]; // 0xBD1C
    s32 unkF55C[120]; // 0xF55C
    u16 unkF73C; // 0xF73C
    u16 unkF73E; // 0xF73E
    u16 unkF740; // 0xF740
    u16 unkF742; // 0xF742
    u16 unkF744; // 0xF744
    u16 unkF746; // 0xF746
    s32 bodyCount; // 0xF748
    struct DynBody* bodies[20]; // 0xF74C
    u16 unkF79C; // 0xF79C
    u16 unkF79E; // 0xF79E
    u16 unkF7A0; // 0xF7A0
    u8 padF7A2[0x2];
} DynGroup; // size 0xF7A4

// FMTX module interface (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void *unk00[3];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void (*copyXYZ)(Mtx4F *dst, Mtx4F *src);
    void *unk14[2];
    void (*identity)(Mtx4F *m);
    void (*mulBA)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
    void *unk24[2];
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk30[2];
    void (*invertTR)(Mtx4F *dst, Mtx4F *src);
    void *unk3C;
    void (*transpose)(Mtx4F *dst, Mtx4F *src);
    void *unk44;
    void (*localToWorld)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unk4C[5];
    void (*fromQuat)(Mtx4F *m, f32 x, f32 y, f32 z, f32 w);
    void *unk64[19];
    void (*rotate)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unkB4[2];
    void (*unkBC)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
    void *unkC0;
    void (*unkC4)(Mtx4F *m, Vec3F *pivot, Vec3F *axis, f32 s, f32 c);
} FmtxInterface;

// FVEC module interface (uvfvec_rom.o), as far as this module uses it
typedef struct {
    void *unk00[2];
    s32 (*normal)(Vec3F *dst, Vec3F *src);
    f32 (*length)(Vec3F *v);
    f32 (*lengthSq)(Vec3F *v);
    void *unk14;
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *dst, Vec3F *src);
    void *unk20;
    void (*cross)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*add)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void *unk2C[2];
    void (*sub)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*mul)(Vec3F *dst, Vec3F *src, f32 s);
} FvecInterface;

// MATH module interface (uvmath_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
    void *unk10[5];
    f32 (*atan2F)(f32, f32);
} MathInterface;

// QUAT module interface (uvquat_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void (*fromMtx)(Quat *q, Mtx4F *m);
} QuatInterface;
// isct module interface (uvisect_rom.o), as far as this module uses it
typedef struct {
    void *unk00[8];
    void (*unk20)(IsctObj *obj, s32 which, Mtx4F *m);
    void *unk24[4];
    s32 (*unk34)(IsctObj *obj);
    void (*unk38)(IsctObj *obj, s32 dobj);
    void *unk3C;
    void (*unk40)(s32 id, DynGroupEntry *a, s32 *b, s32 *c);
    void (*unk44)(s32 kind, u16 start, u16 end, DynGroupEntry *entries, s32 *ids);
    void (*unk48)(IsctObj *obj);
    void (*unk4C)(s32 a, s32 b);
    u16 (*unk50)(Vec3F *pos, s32 kind, s32 dobj, s32 id, IsctHit *hit);
    void *unk54[2];
    u16 (*unk5C)(Vec3F *a, s32 id, u32 other, Vec3F *pos);
    void *unk60[8];
    void (*unk80)(f32 value);
    s32 (*unk84)(s32 id, u32 other, s32 kind);
    void *unk88[3];
    void (*unk94)(IsctHit *hit, Vec3F *pos, s32 id);
    void *unk98;
    void (*unk9C)(s32 id, IsctHit *hit);
    void *unkA0[2];
    s32 (*unkA8)(Vec3F *pos, s32 kind, s32 id, s32 dobj, IsctHit *hit);
    void *unkAC[3];
    void (*unkB8)(DynGroupEntry *e, s16 face, Vec3F *n);
    s16 (*unkBC)(DynGroupEntry *e, Vec3F *p);
    s32 (*unkC0)(Mtx4F *m, f32 x, f32 y, Vec3F *n);
    s32 (*unkC4)(s32 id, DynContact *contact, Mtx4F *mtx, Mtx4F *inv, Mtx4F *delta, IsctHit *hit);
} IsctModInterface;
// DOBJ module interface (uvdobj_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void (*unk04)(s32 a, s32 b);
    void *unk08[4];
    u16 (*unk18)(s32 dobj);
    void *unk1C;
    void (*unk20)(s32 dobj, s32 which, void *out, s32 arg3);
    void (*unk24)(s32 dobj, s32 arg1, Mtx4F *m);
    void *unk28;
    void (*unk2C)(s32 dobj, s32 flags);
    void *unk30;
    s32 (*unk34)(s32 dobj);
    void *unk38[5];
    s32 (*unk4C)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 r, s32 **ids);
    s32 (*unk50)(f32 x, f32 y, f32 z, f32 r, s32 **ids, s32 *b, s32 *c);
} DobjInterface;
// TERR module interface (uvterra_rom.o), as far as this module uses it
typedef struct {
    void *unk00[17];
    s32 (*unk44)(s32 id, s32 kind, f32 x, f32 y, f32 z, f32 r, s32 **a, s32 *b, s32 *c, s32 **d);
} TerrInterface;
// ISCT module interface (uvisct_rom.o), as far as this module uses it
typedef struct {
    void *unk00[3];
    s32 (*unkC)(f32 x, f32 y, f32 z, f32 r, f32 x2, f32 y2, f32 z2, f32 r2); // spheres overlap
} IsctInterface;
// MODL module interface, as far as this module uses it (func_udyn_050EC)
typedef struct {
    void *unk00[11];
    s32 (*unk2C)(f32 x, f32 y, f32 z, DynGroupEntry *e);
    u8 (*unk30)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, DynGroupEntry *e, f32 *t, s32 *a, s16 *face, s16 *b);
} ModlInterface;
// QERY module interface (uvquery_rom.o), as far as this module uses it
typedef struct {
    void *unk00[10];
    void (*unk28)(s32 a, s32 b, s32 c, s32 d);
    void *unk2C;
    void (*unk30)(void *buf, s32 max);
    void (*unk34)(void *buf, u16 max);
    void *unk38[2];
    s32 (*unk40)(void);
} QeryInterface;

// interface table this module fills (COMM header size 0x180)
typedef struct {
    void *unk00;
    void *unk04;
    void *unk08;
    void *unk0C;
    void *unk10;
    void *unk14;
    void *unk18;
    void *unk1C;
    void *unk20;
    void *unk24;
    void *unk28;
    void *unk2C;
    void *unk30;
    void *unk34;
    void *unk38;
    void *unk3C;
    void *unk40;
    void *unk44;
    void *unk48;
    void *unk4C;
    void *unk50;
    void *unk54;
    void *unk58;
    void *unk5C;
    void *unk60;
    void *unk64;
    void *unk68;
    void *unk6C;
    void *unk70;
    void *unk74;
    void *unk78;
    void *unk7C;
    void *unk80;
    void *unk84;
    void *unk88;
    void *unk8C;
    void *unk90;
    void *unk94;
    void *unk98;
    void *unk9C;
    void *unkA0;
    void *unkA4;
    void *unkA8;
    void *unkAC;
    void *unkB0;
    void *unkB4;
    void *unkB8;
    void *unkBC;
    void *unkC0;
    void *unkC4;
    void *unkC8;
    void *unkCC;
    void *unkD0;
    void *unkD4;
    void *unkD8;
    void *unkDC;
    void *unkE0;
    void *unkE4;
    void *unkE8;
    void *unkEC;
    void *unkF0;
    void *unkF4;
    void *unkF8;
    void *unkFC;
    void *unk100;
    void *unk104;
    void *unk108;
    void *unk10C;
    void *unk110;
    void *unk114;
    void *unk118;
    void *unk11C;
    void *unk120;
    void *unk124;
    void *unk128;
    void *unk12C;
    void *unk130;
    void *unk134;
    void *unk138;
    void *unk13C;
    void *unk140;
    void *unk144;
    void *unk148;
    void *unk14C;
    void *unk150;
    void *unk154;
    void *unk158;
    void *unk15C;
    void *unk160;
    void *unk164;
    void *unk168;
    void *unk16C;
    void *unk170;
    void *unk174;
    void *unk178;
} UdynInterface;

// initialised data (the module descriptor is the last .data object, at the end of the file)
static u16 D_udyn_D00000[] = { 1, 1, 2 };

// uninitialised data, in ROM order (arrays are 8-aligned)
static s32 D_udyn_B00000;               // largest query result count seen
static f32 D_udyn_B00004;               // time step
static f32 *D_udyn_B00008;              // points at D_udyn_B00004
static DynVehicle *D_udyn_B00010[10];   // vehicles
static u16 D_udyn_B00038;               // vehicle count
static DynBody *D_udyn_B00040[30];      // bodies
static u16 D_udyn_B000B8;               // body count
static DynShape *D_udyn_B000C0[10];     // shapes
static DynShape *D_udyn_B000E8[10];     // active shapes
static u16 D_udyn_B00110;               // shape count
static u16 D_udyn_B00112;               // active shape count
static DynGroup *D_udyn_B00118[10];     // groups
static DynGroup *D_udyn_B00140[10];     // active groups
static u16 D_udyn_B00168;               // group count
static u16 D_udyn_B0016A;               // active group count
static s32 D_udyn_B00170[20];            // ludcmp row permutation for the contact solves
static FmtxInterface *D_udyn_B001C0;
static FvecInterface *D_udyn_B001C4;
static QuatInterface *D_udyn_B001C8;
static IsctModInterface *D_udyn_B001CC;
static MathInterface *D_udyn_B001D0;
static DobjInterface *D_udyn_B001D4;
static TerrInterface *D_udyn_B001D8;
static IsctInterface *D_udyn_B001DC;
static ModlInterface *D_udyn_B001E0;
static QeryInterface *D_udyn_B001E4;
static s32 D_udyn_B001E8;
static s32 D_udyn_B001EC;
static s32 D_udyn_B001F0;

// Prototypes in text order (functions still in assembly are declared unprototyped unless a C
// caller needs the real signature).
void func_udyn_00000(UdynInterface *iface);
void func_udyn_00564(void);
void func_udyn_005F4(void);
void func_udyn_00664(void);
void func_udyn_006D4(s32 which, f32 value);
f32 func_udyn_006EC(s32 which);
f32 *func_udyn_00710(void);
void func_udyn_0071C(s32 mode, Mtx4F *mtx, Mtx4F *inv, Vec3F *localVel, Vec3F *vel, Vec3F *angVel, Vec3F *prevVel, Vec3F *prevAngVel, f32 dt);
void func_udyn_009BC(Mtx4F *delta, Mtx4F *cur, Mtx4F *prev);
void func_udyn_00A14(Mtx4F *cur, Mtx4F *prev, Vec3F *localVel, Vec3F *vel, Vec3F *angVel, Vec3F *prevVel, Vec3F *prevAngVel, f32 dt);
u16 func_udyn_00C08(Mtx4F *arg0, Mtx4F *arg1, f32 *dist, Vec3F *arg3, Vec3F *pts, u16 count);
s32 func_udyn_00E40(u16 flag, f32 t, f32 dist, Vec3F *a, Vec3F *b, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 *count);
u16 func_udyn_01014(u16 start, Mtx4F *m, Mtx4F *out, Vec3F *n, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 count, u16 flag);
u16 func_udyn_01D54(Vec3F *dir, Mtx4F *m, Mtx4F *out, Vec3F *n, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 count, u16 flag);
void func_udyn_0232C(f32 **a, s32 n, s32 *indx, f32 *d);
void func_udyn_02BD4(f32 **a, s32 n, s32 *indx, f32 *b);
s32 func_udyn_02E38(f32 **a, s32 n, f32 *b);
s32 func_udyn_03294(DynSphere *a, DynSphere *b);
s32 func_udyn_033F4(Vec3F *seg, DynSphere *s);
void func_udyn_034C8(DynSphere *s, Vec3F *a, Vec3F *b, f32 extra);
void func_udyn_03574(void);
DynVehicle *func_udyn_035A0(void);
void func_udyn_03724(DynVehicle *veh);
void func_udyn_037F0(void);
void func_udyn_03860(DynVehicle *veh);
void func_udyn_03A1C(DynVehicle *veh, s32 which, f32 value);
f32 func_udyn_03C38(DynVehicle *veh, s32 which);
void func_udyn_03D90(DynVehicle *veh, s32 which, Vec3F v);
Vec3F *func_udyn_03F98(DynVehicle *veh, s32 which);
void func_udyn_04018(DynVehicle *veh, s32 which, Vec3F *out);
void func_udyn_041CC(DynVehicle *veh, s32 which, Mtx4F *m);
Mtx4F *func_udyn_04384(DynVehicle *veh, s32 which);
void func_udyn_043E0(DynVehicle *veh, s32 which, Mtx4F *out);
void func_udyn_044D0(DynVehicle *veh, s32 value);
void func_udyn_044E4(DynVehicle *veh, DynSphere *out);
void func_udyn_04538(DynVehicle *veh, DynGroup *grp);
DynGroup *func_udyn_045A8(DynVehicle *veh);
void func_udyn_045B0(DynVehicle *veh, DynShape *shape);
void func_udyn_04674(DynVehicle *veh, DynShape *shape);
DynShape *func_udyn_046B4(DynVehicle *veh, s32 i);
s32 func_udyn_046E0(DynVehicle *veh);
DynWheel *func_udyn_046FC(DynVehicle *veh, s32 i);
s32 func_udyn_04734(DynVehicle *veh);
void func_udyn_04750(DynVehicle *veh, s32 dobj);
s32 func_udyn_0481C(DynVehicle *veh);
void func_udyn_04824(DynVehicle *veh, s32 value);
s32 func_udyn_0482C(DynVehicle *veh);
void func_udyn_04834(DynVehicle *veh, s32 which, void (*cb)(), void *arg);
void func_udyn_0492C(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_udyn_04940(DynVehicle *veh);
void func_udyn_0495C(DynVehicle *veh, u16 i, s32 *arg2, s32 *arg3, u16 *arg4, Vec3F *arg5);
void func_udyn_049F8(DynVehicle *veh, Vec3F *v, f32 a, f32 b);
u16 func_udyn_04A58(DynVehicle *veh, Vec3F *v, f32 *a, f32 *b);
void func_udyn_04ACC(DynVehicle *veh);
s32 func_udyn_04AD4(DynVehicle *veh);
void func_udyn_04AF0(DynVehicle *veh, u16 i, s32 *arg2, s32 *arg3, u16 *arg4, Vec3F *arg5, s32 *arg6, s32 *arg7);
u16 func_udyn_04BA4(DynVehicle *veh);
s32 func_udyn_04BC0(DynVehicle *veh, u16 i, s32 *arg2, u16 *arg3, DynWord *arg4);
u16 func_udyn_04C60(DynVehicle *veh, u16 i);
DynGroupEntry *func_udyn_04CE8(DynVehicle *veh, u16 i, u16 j);
void func_udyn_04DE0(DynVehicle *veh);
void func_udyn_04F08(DynVehicle *veh);
void func_udyn_04F34(DynVehicle *veh);
void func_udyn_04F60(DynVehicle *veh);
u16 func_udyn_04F8C(DynVehicle *veh, s32 arg1);
void func_udyn_04FE0(DynVehicle *veh);
void func_udyn_0500C(DynVehicle *veh, void *arg1);
void func_udyn_05040(DynVehicle *veh);
u16 func_udyn_050EC(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, f32 arg5, u8 arg6);
s32 func_udyn_07594(DynVehicle *veh, IsctHit *hit);
s32 func_udyn_0771C(DynVehicle *veh, IsctHit *hit);
u8 func_udyn_079B8(DynVehicle *veh, u16 blend, f32 k, IsctHit *hit);
void func_udyn_07C04(DynVehicle *veh);
void func_udyn_07C98(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, u8 arg5);
void func_udyn_07DF0(DynVehicle *veh);
void func_udyn_088EC(DynVehicle *veh, DynSphere *s, u8 force);
s32 func_udyn_08ACC(DynVehicle *veh, IsctHit *hit);
s32 func_udyn_08DC8(DynVehicle *veh);
u16 func_udyn_09010(DynVehicle *veh);
void func_udyn_09318(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, f32 arg5);
void func_udyn_094CC(DynVehicle *veh);
void func_udyn_0954C(DynVehicle *veh, f32 alpha, f32 dt);
f32 func_udyn_0981C(DynVehicle *veh, s32 id);
s32 func_udyn_09960(DynVehicle *veh, s32 id, f32 *best, IsctHit *hit);
u16 func_udyn_09A40(DynVehicle *veh);
DynContact *func_udyn_09A48(DynVehicle *veh);
void func_udyn_09A68(void);
DynShape *func_udyn_09A7C(void);
void func_udyn_09AF0(DynShape *shape);
void func_udyn_09BC0(DynShape *shape);
DynVehicle *func_udyn_09BCC(DynShape *shape);
void func_udyn_09BD4(DynShape *shape);
void func_udyn_09CE4(DynShape *shape);
void func_udyn_09E18(DynShape *shape, s32 which, f32 value);
f32 func_udyn_0A05C(DynShape *shape, s32 which);
void func_udyn_0A0D8(DynShape *shape, IsctObj *isct);
IsctObj *func_udyn_0A180(DynShape *shape);
void func_udyn_0A188(DynHitRef *ref, u16 flag, f32 alpha);
void func_udyn_0AFAC(DynShape *shape);
void func_udyn_0AFD8(DynShape *shape, void *arg1);
void func_udyn_0B00C(DynShape *shape, u16 i);
void func_udyn_0B070(DynShape *shape, s32 i, void (*callback)(), void *arg);
f32 func_udyn_0B08C(DynShape *shape, s32 seg, IsctHit *hit, u16 end);
s32 func_udyn_0B75C(DynShape *shape, s32 id, f32 *best, IsctHit *hit, s32 arg4, u16 arg5);
s32 func_udyn_0B838(DynShape *shape, s32 i, IsctHit *hit, f32 *out, u16 end, Vec3F *dir, f32 len);
void func_udyn_0BAA0(void);
DynGroup *func_udyn_0BAD4(void);
void func_udyn_0BB5C(DynGroup *grp);
void func_udyn_0BC48(DynGroup *grp);
void func_udyn_0BCE4(DynGroup *grp);
void func_udyn_0BD14(DynGroup *grp, s32 which, f32 value);
f32 func_udyn_0BFD8(DynGroup *grp, s32 which);
void func_udyn_0C064(DynGroup *grp, DynVehicle *veh);
void func_udyn_0C100(DynGroup *grp, DynVehicle *veh);
void func_udyn_0C1A0(DynGroup *grp, DynBody *body);
void func_udyn_0C20C(DynGroup *grp, DynBody *body);
void func_udyn_0C2C4(DynGroup *grp);
void func_udyn_0C3B8(DynGroup *grp);
void func_udyn_0C464(DynGroup *grp);
void func_udyn_0C570(DynGroup *grp);
void func_udyn_0E4E8(DynGroup *grp, DynHitRef *c, s32 n);
u16 func_udyn_0E8E8(DynGroup *grp, u16 mode, u16 n, u16 *flags);
s32 func_udyn_0F78C(DynGroup *grp, Vec3F *pos, s32 dobj, IsctHit *hit, u16 a, u16 b, u16 c, u16 d, s32 arg8);
u16 func_udyn_0FC88(DynGroup *grp, Vec3F *from, Vec3F *to, s32 dobj, f32 radius, DynSphere *sphere);
u16 func_udyn_10250(DynGroup *grp, s32 dobj, DynSphere *sphere, u8 arg3, DynVehicle *veh);
u16 func_udyn_107FC(DynGroup *grp, s32 id, DynSphere *sphere);
void func_udyn_10A88(DynGroup *grp, u16 i, u16 id);
void func_udyn_10AEC(DynGroup *grp, u16 a, u16 b, u16 c, u16 d);
void func_udyn_10C40(DynGroup *grp, DynHitRef *ref);
void func_udyn_10D54(void);
DynBody *func_udyn_10D80(void);
void func_udyn_10E24(DynBody *body);
void func_udyn_10EF0(void);
void func_udyn_10F60(DynBody *body);
void func_udyn_11014(DynBody *body, s32 which, f32 value);
f32 func_udyn_110D4(DynBody *body, s32 which);
void func_udyn_11148(DynBody *body, s32 which, Vec3F v);
Vec3F *func_udyn_11300(DynBody *body, s32 which);
void func_udyn_1138C(DynBody *body, s32 which, Vec3F *out);
void func_udyn_11454(DynBody *body, s32 which, Mtx4F *m);
Mtx4F *func_udyn_11644(DynBody *body, s32 which);
void func_udyn_116A0(DynBody *body, s32 which, Mtx4F *out);
void func_udyn_11744(DynBody *body, DynGroup *grp);
DynGroup *func_udyn_117B8(DynBody *body);
void func_udyn_117C0(DynBody *body, s32 dobj, s32 part);
s32 func_udyn_118C8(DynBody *body);
void func_udyn_118D0(DynBody *body, f32 dt);
void func_udyn_11954(DynBody *body);

const char D_udyn_R00000[] =
    "   pntrn: %f %f %f, dot: %f, dtmp1: %f\n\0"
    "hpos: %f %f %f, hnrm: %f %f %f\n";

void func_udyn_00000(UdynInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk130 = (void *)func_udyn_0FC88;
    iface->unk134 = (void *)func_udyn_10250;
    iface->unk138 = (void *)func_udyn_107FC;
    iface->unk13C = (void *)func_udyn_10D80;
    iface->unk04 = (void *)func_udyn_005F4;
    iface->unk08 = (void *)func_udyn_00664;
    iface->unk0C = (void *)func_udyn_006D4;
    iface->unk10 = (void *)func_udyn_006EC;
    iface->unk14 = (void *)func_udyn_0071C;
    iface->unk18 = (void *)func_udyn_009BC;
    iface->unk1C = (void *)func_udyn_00A14;
    iface->unk20 = (void *)func_udyn_00C08;
    iface->unk24 = (void *)func_udyn_0232C;
    iface->unkA0 = (void *)func_udyn_04834;
    iface->unkA4 = (void *)func_udyn_0492C;
    iface->unkA8 = (void *)func_udyn_04940;
    iface->unkAC = (void *)func_udyn_0495C;
    iface->unk140 = (void *)func_udyn_10E24;
    iface->unkB0 = (void *)func_udyn_049F8;
    iface->unk144 = (void *)func_udyn_10F60;
    iface->unkB4 = (void *)func_udyn_04A58;
    iface->unk148 = (void *)func_udyn_11014;
    iface->unkB8 = (void *)func_udyn_04ACC;
    iface->unk14C = (void *)func_udyn_110D4;
    iface->unkBC = (void *)func_udyn_04AD4;
    iface->unk150 = (void *)func_udyn_11148;
    iface->unkC0 = (void *)func_udyn_04AF0;
    iface->unk154 = (void *)func_udyn_11300;
    iface->unkC4 = (void *)func_udyn_04BA4;
    iface->unk158 = (void *)func_udyn_1138C;
    iface->unk15C = (void *)func_udyn_11454;
    iface->unk160 = (void *)func_udyn_11644;
    iface->unk164 = (void *)func_udyn_116A0;
    iface->unk28 = (void *)func_udyn_02BD4;
    iface->unk2C = (void *)func_udyn_02E38;
    iface->unk30 = (void *)func_udyn_03294;
    iface->unk34 = (void *)func_udyn_033F4;
    iface->unkC8 = (void *)func_udyn_04BC0;
    iface->unk38 = (void *)func_udyn_034C8;
    iface->unkCC = (void *)func_udyn_04C60;
    iface->unk3C = (void *)func_udyn_035A0;
    iface->unkD0 = (void *)func_udyn_04CE8;
    iface->unk40 = (void *)func_udyn_03724;
    iface->unkD4 = (void *)func_udyn_088EC;
    iface->unk44 = (void *)func_udyn_03860;
    iface->unk168 = (void *)func_udyn_11744;
    iface->unkD8 = (void *)func_udyn_08ACC;
    iface->unk48 = (void *)func_udyn_03A1C;
    iface->unk16C = (void *)func_udyn_117B8;
    iface->unkDC = (void *)func_udyn_08DC8;
    iface->unk4C = (void *)func_udyn_03C38;
    iface->unk170 = (void *)func_udyn_117C0;
    iface->unkE0 = (void *)func_udyn_09010;
    iface->unk174 = (void *)func_udyn_118C8;
    iface->unkE4 = (void *)func_udyn_09A40;
    iface->unk178 = (void *)func_udyn_118D0;
    iface->unkE8 = (void *)func_udyn_09A48;
    iface->unkEC = (void *)func_udyn_09A7C;
    iface->unk00 = (void *)func_udyn_00564;
    iface->unk50 = (void *)func_udyn_03D90;
    iface->unk54 = (void *)func_udyn_03F98;
    iface->unk58 = (void *)func_udyn_04018;
    iface->unk5C = (void *)func_udyn_041CC;
    iface->unk60 = (void *)func_udyn_04384;
    iface->unkF0 = (void *)func_udyn_09AF0;
    iface->unk64 = (void *)func_udyn_043E0;
    iface->unkF4 = (void *)func_udyn_09BC0;
    iface->unk68 = (void *)func_udyn_044D0;
    iface->unkF8 = (void *)func_udyn_09BCC;
    iface->unk6C = (void *)func_udyn_044E4;
    iface->unkFC = (void *)func_udyn_09E18;
    iface->unk70 = (void *)func_udyn_04538;
    iface->unk100 = (void *)func_udyn_0A05C;
    iface->unk74 = (void *)func_udyn_045A8;
    iface->unk104 = (void *)func_udyn_0A0D8;
    iface->unk108 = (void *)func_udyn_0A180;
    iface->unk10C = (void *)func_udyn_0A188;
    iface->unk110 = (void *)func_udyn_0B070;
    iface->unk114 = (void *)func_udyn_0B838;
    iface->unk78 = (void *)func_udyn_045B0;
    iface->unk7C = (void *)func_udyn_04674;
    iface->unk80 = (void *)func_udyn_046B4;
    iface->unk84 = (void *)func_udyn_046E0;
    iface->unk118 = (void *)func_udyn_0BAD4;
    iface->unk88 = (void *)func_udyn_046FC;
    iface->unk11C = (void *)func_udyn_0BB5C;
    iface->unk8C = (void *)func_udyn_04734;
    iface->unk120 = (void *)func_udyn_0BC48;
    iface->unk90 = (void *)func_udyn_04750;
    iface->unk124 = (void *)func_udyn_0BCE4;
    iface->unk94 = (void *)func_udyn_0481C;
    iface->unk128 = (void *)func_udyn_0BD14;
    iface->unk98 = (void *)func_udyn_04824;
    iface->unk12C = (void *)func_udyn_0BFD8;
    iface->unk9C = (void *)func_udyn_0482C;
    // IDO's assembler breaks scheduling ties by source line: the 'FMTX' lookup must carry a line
    // earlier than the last table store (the one before it works); the second #line restores
    // real numbering.
#line 856
    D_udyn_B001C0 = uvModuleGet('FMTX');
#line 864
    D_udyn_B001C4 = uvModuleGet('FVEC');
    D_udyn_B001C8 = uvModuleGet('QUAT');
    D_udyn_B001D0 = uvModuleGet('MATH');
    D_udyn_B001CC = uvModuleGet('isct');
    D_udyn_B001D4 = uvModuleGet('DOBJ');
    D_udyn_B001D8 = uvModuleGet('TERR');
    D_udyn_B001DC = uvModuleGet('ISCT');
    D_udyn_B001E0 = uvModuleGet('MODL');
    D_udyn_B001E4 = uvModuleGet('QERY');
    func_udyn_0BAA0();
}

void func_udyn_00564(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('FVEC');
    uvModuleRelease('QUAT');
    uvModuleRelease('MATH');
    uvModuleRelease('isct');
    uvModuleRelease('DOBJ');
    uvModuleRelease('TERR');
    uvModuleRelease('ISCT');
    uvModuleRelease('MODL');
    uvModuleRelease('QERY');
}

void func_udyn_005F4(void) {
    u16 i;

    for (i = 0; i < D_udyn_B00168; i++) {
        func_udyn_0BC48(D_udyn_B00118[i]);
    }
}

void func_udyn_00664(void) {
    u16 i;

    for (i = 0; i < D_udyn_B0016A; i++) {
        func_udyn_0BCE4(D_udyn_B00140[i]);
    }
}

void func_udyn_006D4(s32 which, f32 value) {
    if (which == 0) {
        D_udyn_B00004 = value;
    }
}

f32 func_udyn_006EC(s32 which) {
    if (which == 0) {
        return D_udyn_B00004;
    }
    return -1.0f;
}

f32 *func_udyn_00710(void) {
    return &D_udyn_B00004;
}

void func_udyn_0071C(s32 mode, Mtx4F *mtx, Mtx4F *inv, Vec3F *localVel, Vec3F *vel, Vec3F *angVel, Vec3F *prevVel, Vec3F *prevAngVel, f32 dt) {
    f32 half;
    f32 angle;
    f32 s;
    f32 c;
    Vec3F axis;
    Mtx4F m1;
    Mtx4F m2;

    half = 0.5f * dt;
    axis.x = (prevAngVel->x + angVel->x) * 0.5f;
    axis.y = (prevAngVel->y + angVel->y) * 0.5f;
    axis.z = (prevAngVel->z + angVel->z) * 0.5f;
    angle = D_udyn_B001C4->length(&axis);
    if (angle > 0.00001f) {
        D_udyn_B001C4->mul(&axis, &axis, 1.0f / angle);
        angle *= 0.5f * dt;
        c = D_udyn_B001D0->cosF(angle);
        s = D_udyn_B001D0->sinF(angle);
        D_udyn_B001C0->fromQuat(&m2, s * axis.x, s * axis.y, s * axis.z, c);
        D_udyn_B001C0->transpose(&m1, &m2);
        D_udyn_B001C0->unkBC(&m1, mtx, &m1);
        D_udyn_B001C0->copyXYZ(mtx, &m1);
    }
    if (mode == 0) {
        D_udyn_B001C0->rotate(mtx, vel, localVel);
    }
    mtx->m[3][0] += half * (vel->x + prevVel->x);
    mtx->m[3][1] += half * (vel->y + prevVel->y);
    mtx->m[3][2] += half * (vel->z + prevVel->z);
    D_udyn_B001C0->transpose(inv, mtx);
    if (mode == 1) {
        D_udyn_B001C0->rotate(inv, localVel, vel);
    }
}

void func_udyn_009BC(Mtx4F *delta, Mtx4F *cur, Mtx4F *prev) {
    D_udyn_B001C0->invertTR(delta, prev);
    D_udyn_B001C0->mulBA(delta, cur, delta);
}

void func_udyn_00A14(Mtx4F *cur, Mtx4F *prev, Vec3F *localVel, Vec3F *vel, Vec3F *angVel, Vec3F *prevVel, Vec3F *prevAngVel, f32 dt) {
    f32 angle;
    f32 scale;
    f32 len;
    Mtx4F inv;
    Mtx4F rel;
    Quat q;
    Vec3F d;

    D_udyn_B001C4->sub(&d, (Vec3F *)cur->m[3], (Vec3F *)prev->m[3]);
    if (D_udyn_B001C4->length(&d) > 0.00001f) {
        D_udyn_B001C4->mul(vel, &d, 1.0f / dt);
    } else {
        vel->x = 0.0f;
        vel->y = 0.0f;
        vel->z = 0.0f;
    }
    D_udyn_B001C0->transpose(&inv, cur);
    D_udyn_B001C0->rotate(&inv, localVel, vel);
    D_udyn_B001C0->unkBC(&rel, &inv, prev);
    D_udyn_B001C8->fromMtx(&q, &rel);
    len = D_udyn_B001C4->length((Vec3F *)&q);
    if (len > 0.00001f) {
        angle = D_udyn_B001D0->atan2F(len, q.w);
        scale = angle / (0.5f * dt) / len;
        D_udyn_B001C4->mul(angVel, (Vec3F *)&q, scale);
    } else {
        angVel->x = 0.0f;
        angVel->y = 0.0f;
        angVel->z = 0.0f;
    }
}

u16 func_udyn_00C08(Mtx4F *arg0, Mtx4F *arg1, f32 *dist, Vec3F *arg3, Vec3F *pts, u16 count) {
    u16 i;
    u16 result;
    f32 d;
    f32 t;
    f32 dists[3];
    f32 ts[3];
    Vec3F n;
    Vec3F *as[3];
    Vec3F *bs[3];

    result = 0;
    if (count == 0) {
        return 0;
    }
    D_udyn_B001C4->copy(&n, &pts[0]);
    for (i = 1; i < count; i++) {
        D_udyn_B001C4->add(&n, &n, &pts[i]);
    }
    if (D_udyn_B001C4->normal(&n, &n) == 0) {
        n.x = 0;
        n.y = 0;
        n.z = 1.0f;
    }
    for (i = 0; i < count; i++) {
        d = D_udyn_B001C4->dot(&n, &pts[i]);
        if (d == 0.0f) {
            t = 1.0f;
        } else {
            t = dist[i] / d;
        }
        func_udyn_00E40(0, t, dist[i], &arg3[i], &pts[i], ts, dists, as, bs, &result);
    }
    return func_udyn_01014(0, arg0, arg1, &n, ts, dists, as, bs, result, 0);
}

s32 func_udyn_00E40(u16 flag, f32 t, f32 dist, Vec3F *a, Vec3F *b, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 *count) {
    s32 ret = -1;
    u16 n = *count;
    u16 i;
    u16 j;
    u16 k;

    for (i = 0; i < n; i++) {
        if (ts[i] < t) {
            if (n < 3 - flag) {
                n++;
            }
            for (j = n - 1; i < j; j--) {
                k = j - 1;
                ts[j] = ts[k];
                dists[j] = dists[k];
                as[j] = as[k];
                bs[j] = bs[k];
            }
            ts[i] = t;
            dists[i] = dist;
            as[i] = a;
            bs[i] = b;
            ret = i;
            break;
        }
    }
    if (i >= n && n < 3 - flag) {
        ts[n] = t;
        dists[n] = dist;
        as[n] = a;
        bs[n] = b;
        ret = n;
        n++;
    }
    *count = n;
    return ret;
}

// Moves the matrix m so that up to three contact points (as, with normals bs and distances dists)
// are resolved in turn: a translation (case 0), a rotation about the first axis (case 1) and a
// rotation about the edge between the second and third points (case 2); returns 0 when a
// rotation is impossible. Matched (round 11): case 1 compares against an integer 0 and case 2
// against 0.0f (one shared zero constant everywhere crowds the callee-saved float registers;
// one shared zero per case is what the ROM's colouring needs), and in both `fabs(a) - 1 < eps`
// tests the sqrt follows the if/else (the ROM's `return 0` block sits before the sqrt call).
// `pad`, `r` and `e` are unused frame words.
u16 func_udyn_01014(u16 start, Mtx4F *m, Mtx4F *out, Vec3F *n, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 count, u16 flag) {
    Vec3F pivot;
    Vec3F v;
    Vec3F d;
    s32 pad;
    Vec3F axis;
    Vec3F perp;
    f32 b;
    f32 a;
    f32 sn;
    f32 c;
    f32 c2;
    f32 q;
    f32 t;
    f32 r;
    f32 e;
    f32 len;
    u16 end;
    u16 i;
    u16 j;
    u16 moved;

    moved = 0;
    end = start + count;
    t = 0.0f;
    for (i = start; i < end; i++) {
        switch (i) {
        case 0:
            if (!(dists[end - 1] < 1e-5 && dists[end - 1] > -1e-5)) {
                if (flag) {
                    D_udyn_B001C4->mul(&v, bs[end - 1], ts[end - 1]);
                } else {
                    D_udyn_B001C4->mul(&v, n, ts[end - 1]);
                }
                D_udyn_B001C4->add((Vec3F *)m->m[3], (Vec3F *)m->m[3], &v);
            }
            if (end == 1 || flag) {
                return 1;
            }
            if (!(dists[end - 1] < 1e-5 && dists[end - 1] > -1e-5)) {
                for (j = 0; j < end; j++) {
                    dists[j] -= D_udyn_B001C4->dot(&v, bs[j]);
                }
            }
            break;
        case 1:
            if (!(dists[end - 2] < 1e-5 && dists[end - 2] > -1e-5)) {
                a = 1.0f - D_udyn_B001C4->dot(bs[end - 2], bs[end - 1]);
                D_udyn_B001C4->sub(&d, as[end - 2], as[end - 1]);
                D_udyn_B001C0->rotate(m, &d, &d);
                sn = D_udyn_B001C4->dot(&d, bs[end - 2]);
                len = D_udyn_B001C4->length(&d);
                D_udyn_B001C4->mul(&d, &d, 1.0f / len);
                D_udyn_B001C4->cross(&axis, &d, n);
                D_udyn_B001C4->normal(&axis, &axis);
                if (((sn > 0) ? sn : -sn) > 0.00001f) {
                    if (a > 0.00001f) {
                        t = dists[end - 2] / sn + 1.0f;
                    } else {
                        t = 0.0f;
                    }
                    D_udyn_B001C4->cross(&perp, bs[end - 2], &axis);
                    D_udyn_B001C4->normal(&perp, &perp);
                    if (D_udyn_B001C4->dot(&d, &perp) > 0) {
                        sn = D_udyn_B001C4->dot(&d, &perp);
                    } else {
                        sn = -D_udyn_B001C4->dot(&d, &perp);
                    }
                    if (t < 0) {
                        sn = -sn;
                    }
                    if (sn < -1.0f) {
                        sn = -1.0f;
                    } else if (sn > 1.0f) {
                        sn = 1.0f;
                    }
                    c = D_udyn_B001D0->sqrtF(1.0f - sn * sn);
                    if (a < 0.00001f) {
                        a = c;
                        moved = 1;
                        b = (sn > 0) ? sn : -sn;
                    } else {
                        q = c * t;
                        if (q < -1.0f) {
                            q = -1.0f;
                        } else if (q > 1.0f) {
                            q = 1.0f;
                        }
                        c2 = D_udyn_B001D0->sqrtF(1.0f - q * q);
                        if (t > 0) {
                            c2 = -c2;
                        }
                        a = c * c2 + sn * q;
                        if (((a > 0) ? a : -a) - 1.0f < 0.00001f) {
                            moved = 1;
                            if (a < -1.0f) {
                                a = -1.0f;
                            } else if (a > 1.0f) {
                                a = 1.0f;
                            }
                        } else {
                            return 0;
                        }
                        b = D_udyn_B001D0->sqrtF(1.0f - a * a);
                    }
                    if (dists[end - 2] < 0) {
                        a = -a;
                    }
                } else {
                    moved = 1;
                    if (!(len < 1e-5 && len > -1e-5)) {
                        a = dists[end - 2] / len;
                        if (a < -1.0f) {
                            a = -1.0f;
                        } else if (a > 1.0f) {
                            a = 1.0f;
                        }
                        b = D_udyn_B001D0->sqrtF(1.0f - a * a);
                    } else {
                        a = 0.0f;
                        b = 1.0f;
                    }
                }
                D_udyn_B001C0->rotate(out, &axis, &axis);
                if (end == 3) {
                    D_udyn_B001C0->localToWorld(m, &d, as[0]);
                }
                D_udyn_B001C0->unkC4(m, as[end - 1], &axis, a, b);
                if (end == 2) {
                    D_udyn_B001C0->transpose(out, m);
                }
            }
            if (end == 2) {
                return 1;
            }
            if (moved) {
                D_udyn_B001C0->localToWorld(m, &v, as[0]);
                D_udyn_B001C4->sub(&v, &v, &d);
                dists[0] -= D_udyn_B001C4->dot(&v, bs[0]);
            }
            break;
        case 2:
            if (!(dists[0] < 1e-5 && dists[0] > -1e-5)) {
                a = 1.0f - D_udyn_B001C4->dot(n, bs[0]);
                D_udyn_B001C4->sub(&axis, as[1], as[2]);
                D_udyn_B001C4->normal(&axis, &axis);
                D_udyn_B001C4->sub(&d, as[0], as[2]);
                D_udyn_B001C4->mul(&pivot, &axis, D_udyn_B001C4->dot(&d, &axis));
                D_udyn_B001C4->add(&pivot, &pivot, as[2]);
                D_udyn_B001C4->cross(&perp, &axis, &d);
                D_udyn_B001C0->rotate(m, &perp, &perp);
                if (D_udyn_B001C4->dot(&perp, bs[0]) < 0.0f) {
                    D_udyn_B001C4->mul(&axis, &axis, -1.0f);
                }
                D_udyn_B001C4->sub(&d, as[0], &pivot);
                D_udyn_B001C0->rotate(m, &d, &d);
                if (a > 0.00001f) {
                    t = dists[0] / D_udyn_B001C4->dot(&d, bs[0]) + 1.0f;
                }
                D_udyn_B001C4->normal(&d, &d);
                D_udyn_B001C0->rotate(m, &axis, &axis);
                D_udyn_B001C4->cross(&perp, bs[0], &axis);
                D_udyn_B001C4->normal(&perp, &perp);
                if (D_udyn_B001C4->dot(&d, &perp) > 0.0f) {
                    sn = D_udyn_B001C4->dot(&d, &perp);
                } else {
                    sn = -D_udyn_B001C4->dot(&d, &perp);
                }
                if (t < 0.0f) {
                    sn = -sn;
                }
                if (sn < -1.0f) {
                    sn = -1.0f;
                } else if (sn > 1.0f) {
                    sn = 1.0f;
                }
                c = D_udyn_B001D0->sqrtF(1.0f - sn * sn);
                if (a < 0.00001f) {
                    a = c;
                    b = (sn > 0.0f) ? sn : -sn;
                } else {
                    c2 = D_udyn_B001D0->sqrtF(1.0f - c * c);
                    if (t > 0.0f) {
                        c2 = -c2;
                    }
                    a = c * c2 + sn * (c * t);
                    if (((a > 0.0f) ? a : -a) - 1.0f < 0.00001f) {
                        if (a < -1.0f) {
                            a = -1.0f;
                        } else if (a > 1.0f) {
                            a = 1.0f;
                        }
                    } else {
                        return 0;
                    }
                    b = D_udyn_B001D0->sqrtF(1.0f - a * a);
                }
                if (dists[0] < 0.0f) {
                    a = -a;
                }
                D_udyn_B001C0->rotate(out, &axis, &axis);
                D_udyn_B001C0->unkC4(m, &pivot, &axis, a, b);
                D_udyn_B001C0->transpose(out, m);
            }
            break;
        }
    }
    return 1;
}

// Rotates the vehicle about the axis `dir` through the second contact point so that the first one
// lies on the contact plane. The two empty `do {} while (0);` statements, the three spellings of
// the zero and the u16 carrier `cnt` decide the register allocation; the dead store `pad = num;`
// at the top of case 1 makes the optimiser number the loop bound's conversion before the two
// roots, which puts its home at 0x94 (round 14).
u16 func_udyn_01D54(Vec3F *dir, Mtx4F *m, Mtx4F *out, Vec3F *n, f32 *ts, f32 *dists, Vec3F **as, Vec3F **bs, u16 count, u16 flag) {
    Vec3F v;
    s32 pad;
    Vec3F d;
    Vec3F a;
    Vec3F b;
    Vec3F w;
    Mtx4F frame;
    Mtx4F inv;
    f32 len2;
    f32 len;
    f32 c;
    f32 k;
    f32 e;
    f32 qb;
    f32 qa;
    f32 h2;
    f32 h;
    f32 disc;
    f32 root;
    f32 r1;
    f32 r2;
    f32 t;
    u16 cnt;
    u16 pad3;
    u16 num;
    u16 i;

    do {} while (0);
    num = count;
    cnt = count;
    for (i = 0; i < num; i++) {
        switch (i) {
        case 0:
            if (dists[cnt - 1] < 1e-5 && dists[cnt - 1] > -1e-5) {
            } else {
                if (flag) {
                    D_udyn_B001C4->mul(&v, bs[cnt - 1], ts[cnt - 1]);
                } else {
                    D_udyn_B001C4->mul(&v, n, ts[cnt - 1]);
                }
                D_udyn_B001C4->add((Vec3F *)m->m[3], (Vec3F *)m->m[3], &v);
            }
            if (cnt == 1 || flag) {
                return 1;
            }
            dists[0] -= D_udyn_B001C4->dot(&v, bs[0]);
            break;
        case 1:
            pad = num;
            if (dists[cnt - 2] < 0.00001 && dists[cnt - 2] > -1e-5) {
                break;
            }
            D_udyn_B001C0->localToWorld(m, &a, as[0]);
            D_udyn_B001C0->localToWorld(m, &b, as[1]);
            D_udyn_B001C4->sub(&d, &a, &b);
            len2 = D_udyn_B001C4->lengthSq(&d);
            len = D_udyn_B001D0->sqrtF(len2);
            c = D_udyn_B001C4->dot(&d, dir) / len;
            h2 = (1.0f - c * c) * len2;
            h = D_udyn_B001D0->sqrtF(h2);
            D_udyn_B001C4->mul((Vec3F *)frame.m[3], dir, len * c);
            D_udyn_B001C4->add((Vec3F *)frame.m[3], (Vec3F *)frame.m[3], &b);
            D_udyn_B001C4->copy((Vec3F *)frame.m[2], dir);
            D_udyn_B001C4->sub((Vec3F *)frame.m[1], &a, (Vec3F *)frame.m[3]);
            D_udyn_B001C4->normal((Vec3F *)frame.m[1], (Vec3F *)frame.m[1]);
            D_udyn_B001C4->cross((Vec3F *)frame.m[0], (Vec3F *)frame.m[1], dir);
            D_udyn_B001C4->normal((Vec3F *)frame.m[0], (Vec3F *)frame.m[0]);
            frame.m[3][3] = 1.0f;
            do {} while (0);
            frame.m[0][3] = 0.0f;
            frame.m[1][3] = 0.f;
            frame.m[2][3] = .0f;
            D_udyn_B001C0->invertTR(&inv, &frame);
            D_udyn_B001C0->rotate(&inv, &w, bs[0]);
            if (((w.x > 0.0f) ? w.x : -w.x) < 1e-5f) {
                continue;
            }
            D_udyn_B001C0->localToWorld(&inv, &a, &a);
            disc = w.y * (a.y + dists[0] * w.y) - (dists[0] * w.x + a.x) * w.x;
            k = w.y / w.x;
            e = disc / w.x;
            qa = 2.0f * (k * k + 1.0f);
            qb = -2.0f * k * e;
            disc = -(2.0f * qa * (e * e - h2)) + qb * qb;
            if (!(disc < 0.0f)) {
                root = D_udyn_B001D0->sqrtF(disc);
                r1 = (root - qb) / qa;
                r2 = (-qb - root) / qa;
                t = (r2 < r1) ? r1 : r2;
                D_udyn_B001C0->unkC4(m, as[cnt - 1], dir, -(e - t * k) / h, t / h);
                D_udyn_B001C0->transpose(out, m);
            }
            break;
        }
    }
    return 1;
}

void func_udyn_0232C(f32 **a, s32 n, s32 *indx, f32 *d) {
    s32 i;
    s32 imax;
    s32 j;
    s32 k;
    f32 big;
    f32 dum;
    f32 sum;
    f32 temp;
    static s32 first = 1;
    static f32 *vv;

    if (first) {
        first = 0;
        vv = _uvMemAllocAlign8(0x50);
    }
    *d = 1.0f;
    for (i = 0; i < n; i++) {
        big = 0.0f;
        for (j = 0; j < n; j++) {
            if ((temp = (a[i][j] > 0.0f) ? a[i][j] : -a[i][j]) > big) {
                big = temp;
            }
        }
        if (big == 0.0) {
            return;
        }
        vv[i] = 1.0 / big;
    }
    for (j = 0; j < n; j++) {
        for (i = 0; i < j; i++) {
            sum = a[i][j];
            for (k = 0; k < i; k++) {
                sum -= a[i][k] * a[k][j];
            }
            a[i][j] = sum;
        }
        big = 0.0f;
        for (i = j; i < n; i++) {
            sum = a[i][j];
            for (k = 0; k < j; k++) {
                sum -= a[i][k] * a[k][j];
            }
            a[i][j] = sum;
            if ((dum = vv[i] * ((sum > 0.0f) ? sum : -sum)) >= big) {
                big = dum;
                imax = i;
            }
        }
        if (j != imax) {
            for (k = 0; k < n; k++) {
                dum = a[imax][k];
                a[imax][k] = a[j][k];
                a[j][k] = dum;
            }
            *d = -(*d);
            vv[imax] = vv[j];
        }
        indx[j] = imax;
        if (a[j][j] == 0.0) {
            a[j][j] = 1.0e-20f;
        }
        if (j != n - 1) {
            dum = 1.0 / a[j][j];
            for (i = j + 1; i < n; i++) {
                a[i][j] *= dum;
            }
        }
    }
}

void func_udyn_02BD4(f32 **a, s32 n, s32 *indx, f32 *b) {
    s32 i;
    s32 ii = 0;
    s32 ip;
    s32 j;
    f32 sum;

    for (i = 0; i < n; i++) {
        ip = indx[i];
        sum = b[ip];
        b[ip] = b[i];
        if (ii) {
            for (j = ii - 1; j <= i - 1; j++) {
                sum -= a[i][j] * b[j];
            }
        } else if (sum) {
            ii = i + 1;
        }
        b[i] = sum;
    }
    for (i = n - 1; i >= 0; i--) {
        sum = b[i];
        for (j = i + 1; j < n; j++) {
            sum -= a[i][j] * b[j];
        }
        b[i] = sum / a[i][i];
    }
}

// Special case of the 4x4 constraint solve: when the right-hand side holds two pairs of equal
// values (b[i] = b[p] and b[q] = b[r]) and the matrix has the matching symmetry, the system
// reduces to 2x2 and is solved by Cramer's rule. Returns 1 when it applied.
// The zero index is a variable (i = 0 in every branch): the stores through b[i] then use an
// address copy in a0, the loads of the solve are fresh, and the row-0 expressions are numbered
// after constant propagation, as in the ROM. The indices are s16, which packs four of them into
// two frame words.
s32 func_udyn_02E38(f32 **a, s32 n, f32 *b) {
    s16 p;
    s16 q;
    s16 r;
    s16 i;
    f32 det;
    f32 m00;
    f32 m01;
    f32 m10;
    f32 m11;
    f32 b0;
    f32 bq;

    if (n == 4) {
        if (FABS(b[0] - b[1]) < 1e-5f && FABS(b[2] - b[3]) < 1e-5f) {
            p = 1;
            q = 2;
            r = 3;
            i = 0;
            goto found;
        }
        if (FABS(b[0] - b[2]) < 1e-5f && FABS(b[1] - b[3]) < 1e-5f) {
            p = 2;
            q = 1;
            r = 3;
            i = 0;
            goto found;
        }
        if (FABS(b[0] - b[3]) < 1e-5f && FABS(b[1] - b[2]) < 1e-5f) {
            p = 3;
            q = 1;
            r = 2;
            i = 0;
            goto found;
        }
        return 0;
    found:
        if (FABS(a[i][i] - a[p][p]) < 1e-8f &&
            FABS(a[i][q] - a[p][r]) < 1e-8f &&
            FABS(a[i][r] - a[p][q]) < 1e-8f &&
            FABS(a[q][i] - a[r][p]) < 1e-8f &&
            FABS(a[q][p] - a[r][i]) < 1e-8f &&
            FABS(a[q][q] - a[r][r]) < 1e-8f) {
            m00 = a[i][i] + a[i][p];
            m01 = a[i][q] + a[i][r];
            m10 = a[q][i] + a[q][p];
            m11 = a[q][q] + a[q][r];
            b0 = b[i];
            bq = b[q];
            det = m00 * m11 - m01 * m10;
            if (FABS(det) < 1e-5f) {
                return 0;
            }
            b[i] = b[p] = (m11 * b0 - m01 * bq) / det;
            b[q] = b[r] = (m00 * bq - m10 * b0) / det;
            return 1;
        }
    }
    return 0;
}

s32 func_udyn_03294(DynSphere *a, DynSphere *b) {
f32 dist;
    f32 r;
    f32 len;
    Vec3F dir;

dist = D_udyn_B001D0->sqrtF((a->c.x - b->c.x) * (a->c.x - b->c.x) + (a->c.y - b->c.y) * (a->c.y - b->c.y) + (a->c.z - b->c.z) * (a->c.z - b->c.z));
    if (a->r + dist <= b->r) {
        return 0;
    }
    r = (b->r + a->r + dist) * 0.5f;
    D_udyn_B001C4->sub(&dir, &a->c, &b->c);
    len = D_udyn_B001C4->length(&dir);
    if (len > 0.00001f) {
        D_udyn_B001C4->mul(&dir, &dir, (r - b->r) / len);
        D_udyn_B001C4->add(&b->c, &b->c, &dir);
    }
    b->r = r;
    return 1;
}

// The squared distance is written z + (y + x) into a named dist: the term order decides which
// common subexpressions the optimiser keeps in registers (c.x, c.y) and which it keeps in stack
// temporaries (c.z, the y and z differences).
s32 func_udyn_033F4(Vec3F *seg, DynSphere *s) {
    f32 r2;
    f32 dist;

    r2 = s->r * s->r;
    dist = (seg[0].z - s->c.z) * (seg[0].z - s->c.z) + ((seg[0].y - s->c.y) * (seg[0].y - s->c.y) + (seg[0].x - s->c.x) * (seg[0].x - s->c.x));
    if (r2 < dist) {
        return 0;
    }
    dist = (seg[1].z - s->c.z) * (seg[1].z - s->c.z) + ((seg[1].y - s->c.y) * (seg[1].y - s->c.y) + (seg[1].x - s->c.x) * (seg[1].x - s->c.x));
    if (r2 < dist) {
        return 0;
    }
    return 1;
}

void func_udyn_034C8(DynSphere *s, Vec3F *a, Vec3F *b, f32 extra) {
    D_udyn_B001C4->sub(&s->c, b, a);
    D_udyn_B001C4->mul(&s->c, &s->c, 0.5f);
    s->r = D_udyn_B001C4->length(&s->c) + extra;
    D_udyn_B001C4->add(&s->c, a, &s->c);
}

void func_udyn_03574(void) {
    D_udyn_B00008 = func_udyn_00710();
    D_udyn_B00038 = 0;
}

DynVehicle *func_udyn_035A0(void) {
    DynVehicle *veh;
    Vec3F v;

    veh = _uvMemAllocAlign8(sizeof(DynVehicle));
    uvMemSet(veh, 0, sizeof(DynVehicle));
    D_udyn_B00010[D_udyn_B00038] = veh;
    veh->id = D_udyn_B00038;
    D_udyn_B00038++;
    func_udyn_03A1C(veh, 2, 1.0f);
    func_udyn_03A1C(veh, 10, 0.02f);
    v.x = 1.0f;
    v.y = 1.0f;
    v.z = 1.0f;
    func_udyn_03D90(veh, 5, v);
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    func_udyn_03D90(veh, 4, v);
    D_udyn_B001C0->identity(&veh->mtx);
    D_udyn_B001C0->identity(&veh->unk13EC);
    D_udyn_B001C0->identity(&veh->unk142C);
    veh->unk12B6 = 0;
    veh->unk154C = 0;
    veh->unk1210 = 1;
    veh->unk4 = -1;
    veh->unk1488 = 0.0f;
    func_udyn_03A1C(veh, 14, -1.0f);
    veh->unk14B8 = 0;
    return veh;
}

void func_udyn_03724(DynVehicle *veh) {
    u16 i;
    u16 j;

    func_udyn_04538(veh, NULL);
    for (i = 0; i < D_udyn_B00038; i++) {
        if (veh == D_udyn_B00010[i]) {
            break;
        }
    }
    if (i != D_udyn_B00038) {
        D_udyn_B00038--;
        for (j = i; j < D_udyn_B00038; j++) {
            D_udyn_B00010[j] = D_udyn_B00010[j + 1];
            D_udyn_B00010[j]->id = j;
        }
    }
}

void func_udyn_037F0(void) {
    u16 i;

    for (i = 0; i < D_udyn_B00038; i++) {
        func_udyn_03860(D_udyn_B00010[i]);
    }
}

void func_udyn_03860(DynVehicle *veh) {
    u16 i;
    u16 j;
    DynShape *shape;
    IsctShape *ishape;
    IsctSegList *segs;

    D_udyn_B001C4->copy(&veh->unk1478, &veh->unk146C);
    D_udyn_B001C0->copy(&veh->prevMtx, &veh->mtx);
    D_udyn_B001C4->copy(&veh->unk14C8, &veh->unk14BC);
    D_udyn_B001C4->copy(&veh->unk14EC, &veh->unk14E0);
    if (veh->unk1544 != 1) {
        veh->flags |= 1;
    }
    for (i = 0; i < veh->shapeCount; i++) {
        shape = veh->shapes[i];
        if (shape == NULL) {
            continue;
        }
        if (shape->isct == NULL) {
            continue;
        }
        ishape = shape->isct->shape;
        D_udyn_B001CC->unk20(shape->isct, 3, &veh->mtx);
        func_udyn_09CE4(shape);
        if (veh->unk1544 == 1) {
            continue;
        }
        if (ishape->type == 0) {
            segs = &ishape->u.segs;
            if (segs->count != 0) {
                for (j = 0; j < segs->count; j++) {
                    segs->src[j]->flags |= 1;
                }
            }
        }
    }
    veh->unk1544 = 1;
}

void func_udyn_03A1C(DynVehicle *veh, s32 which, f32 value) {
    u16 i;
    DynShape *shape;

    if (veh != NULL) {
        switch (which) {
            case 2:
                veh->unk1520.x = veh->unk1520.y = veh->unk1520.z = value;
                break;
            case 0:
                if ((veh->unk24 = value) == 0) {
                    for (i = 0; i < veh->shapeCount; i++) {
                        shape = veh->shapes[i];
                        if (shape->isct != NULL) {
                            D_udyn_B001CC->unk38(shape->isct, veh->unk28);
                        }
                    }
                }
                break;
            case 9:
                veh->unk14AC = value;
                break;
            case 11:
                veh->unk154C = value;
                break;
            case 10:
                veh->unk12B0 = value;
                break;
            case 12:
                veh->unk1210 = value;
                break;
            case 13:
                veh->unk4 = value;
                break;
            case 14:
                veh->unk10 = value;
                break;
        }
    }
}

f32 func_udyn_03C38(DynVehicle *veh, s32 which) {
    if (veh == NULL) {
        return -1.0f;
    }
    switch (which) {
        case 2:
            return veh->unk1520.y;
        case 0:
            return veh->unk24;
        case 8:
            return veh->unk14A8;
        case 9:
            return veh->unk14AC;
        case 11:
            return veh->unk154C;
        case 10:
            return veh->unk12B0;
        case 12:
            return veh->unk1210;
        case 13:
            return veh->unk4;
        case 14:
            return veh->unk10;
        case 23:
            return veh->unk151C;
        case 24:
            return veh->unk30;
        case 26:
            return veh->unk12B4;
        case 27:
            return veh->id;
        default:
            return -1.0f;
    }
}

void func_udyn_03D90(DynVehicle *veh, s32 which, Vec3F v) {
    if (veh != NULL) {
        switch (which) {
            case 3:
                D_udyn_B001C4->copy(&veh->unk152C, &v);
                veh->unk1488 = D_udyn_B001C4->length(&veh->unk152C);
                D_udyn_B001C0->localToWorld(&veh->mtx, &veh->unk146C, &veh->unk152C);
                break;
            case 2:
                D_udyn_B001C4->copy(&veh->unk1520, &v);
                break;
            case 5:
                D_udyn_B001C4->copy(&veh->unk1538, &v);
                break;
            case 6:
                D_udyn_B001C4->copy((Vec3F *)veh->mtx.m[3], &v);
                func_udyn_07C04(veh);
                break;
            case 17:
                D_udyn_B001C4->copy(&veh->unk14BC, &v);
                break;
            case 19:
                D_udyn_B001C0->rotate(&veh->unk142C, &veh->unk14BC, &v);
                break;
            case 18:
                D_udyn_B001C4->copy(&veh->unk14E0, &v);
                break;
            case 20:
                D_udyn_B001C4->copy(&veh->unk14C8, &v);
                break;
            case 21:
                D_udyn_B001C4->copy(&veh->unk14EC, &v);
                break;
            case 4:
                D_udyn_B001C4->copy(&veh->unk1490, &v);
                break;
        }
    }
}

Vec3F *func_udyn_03F98(DynVehicle *veh, s32 which) {
    Vec3F *ret;

    if (veh == NULL) {
        return NULL;
    }
    switch (which) {
        case 2:
        case 3:
        case 5:
            return NULL;
        case 6:
            ret = (Vec3F *)veh->mtx.m[3];
            break;
        case 7:
            ret = &veh->unk149C;
            break;
        case 17:
            ret = &veh->unk14BC;
            break;
        case 18:
            ret = &veh->unk14E0;
            break;
        case 4:
            ret = &veh->unk1490;
            break;
    }
    return ret;
}

void func_udyn_04018(DynVehicle *veh, s32 which, Vec3F *out) {
    if (veh != NULL) {
        switch (which) {
            case 3:
                D_udyn_B001C4->copy(out, &veh->unk152C);
                break;
            case 5:
                D_udyn_B001C4->copy(out, &veh->unk1538);
                break;
            case 6:
                D_udyn_B001C4->copy(out, (Vec3F *)veh->mtx.m[3]);
                break;
            case 7:
                D_udyn_B001C4->copy(out, &veh->unk149C);
                break;
            case 17:
                D_udyn_B001C4->copy(out, &veh->unk14BC);
                break;
            case 19:
                D_udyn_B001C0->rotate(&veh->mtx, out, &veh->unk14BC);
                break;
            case 18:
                D_udyn_B001C4->copy(out, &veh->unk14E0);
                break;
            case 20:
                D_udyn_B001C4->copy(out, &veh->unk14C8);
                break;
            case 21:
                D_udyn_B001C4->copy(out, &veh->unk14EC);
                break;
            case 4:
                D_udyn_B001C4->copy(out, &veh->unk1490);
                break;
        }
    }
}

void func_udyn_041CC(DynVehicle *veh, s32 which, Mtx4F *m) {
    if (veh == NULL) {
        return;
    }
    switch (which) {
        case 6:
            D_udyn_B001C0->copy(&veh->mtx, m);
            func_udyn_07C04(veh);
            D_udyn_B001C0->copy(&veh->unk13EC, m);
            veh->unk13EC.m[3][0] = 0.0f;
            veh->unk13EC.m[3][1] = 0.0f;
            veh->unk13EC.m[3][2] = 0.0f;
            D_udyn_B001C0->transpose(&veh->unk142C, &veh->unk13EC);
            func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
            func_udyn_094CC(veh);
            break;
        case 16:
            D_udyn_B001C0->copyXYZ(&veh->unk142C, m);
            D_udyn_B001C0->transpose(&veh->unk13EC, &veh->unk142C);
            D_udyn_B001C0->copyXYZ(&veh->mtx, &veh->unk13EC);
            func_udyn_07C04(veh);
            break;
        case 15:
            D_udyn_B001C0->copyXYZ(&veh->unk13EC, m);
            D_udyn_B001C0->transpose(&veh->unk142C, m);
            D_udyn_B001C0->copyXYZ(&veh->mtx, m);
            func_udyn_07C04(veh);
            break;
    }
}

Mtx4F *func_udyn_04384(DynVehicle *veh, s32 which) {
    Mtx4F *ret;

    if (veh == NULL) {
        return NULL;
    }
    switch (which) {
        case 6:
            ret = &veh->mtx;
            break;
        case 16:
            ret = &veh->unk142C;
            break;
        case 15:
            ret = &veh->unk13EC;
            break;
    }
    return ret;
}

void func_udyn_043E0(DynVehicle *veh, s32 which, Mtx4F *out) {
    if (veh != NULL) {
        switch (which) {
            case 6:
                D_udyn_B001C0->copy(out, &veh->mtx);
                break;
            case 16:
                D_udyn_B001C0->copy(out, &veh->unk142C);
                break;
            case 15:
                D_udyn_B001C0->copy(out, &veh->unk13EC);
                break;
            case 22:
                D_udyn_B001C0->copy(out, &veh->prevMtx);
                break;
            case 25:
                D_udyn_B001C0->copy(out, &veh->deltaMtx);
                break;
        }
    }
}

void func_udyn_044D0(DynVehicle *veh, s32 value) {
    if (veh != NULL) {
        veh->unk14B8 = value;
    }
}

void func_udyn_044E4(DynVehicle *veh, DynSphere *out) {
    if (veh != NULL) {
        D_udyn_B001C4->copy(&out->c, &veh->sphere.c);
        out->r = veh->sphere.r;
    }
}

void func_udyn_04538(DynVehicle *veh, DynGroup *grp) {
    if (grp == NULL || grp->vehicleCount != 10) {
        if (veh->group != NULL) {
            if (grp == veh->group) {
                return;
            }
            func_udyn_0C100(veh->group, veh);
        }
        veh->group = grp;
        if (grp != NULL) {
            func_udyn_0C064(grp, veh);
        }
    }
}

DynGroup *func_udyn_045A8(DynVehicle *veh) {
    return veh->group;
}

void func_udyn_045B0(DynVehicle *veh, DynShape *shape) {
    u16 i;

    if (shape != NULL) {
        for (i = 0; i < veh->shapeCount; i++) {
            if (shape == veh->shapes[i]) {
                return;
            }
        }
        if (veh->shapeCount != 2) {
            veh->shapes[veh->shapeCount] = shape;
            veh->shapeCount++;
            if (shape->owner != NULL) {
                func_udyn_04674(shape->owner, shape);
            }
            shape->owner = veh;
            if (shape->isct != NULL && veh->unk24 == 0) {
                D_udyn_B001CC->unk38(shape->isct, veh->unk28);
            }
        }
    }
}

void func_udyn_04674(DynVehicle *veh, DynShape *shape) {
    u16 i;

    if (veh != NULL) {
        for (i = 0; i < veh->shapeCount; i++) {
            if (shape == veh->shapes[i]) {
                break;
            }
        }
    }
}

DynShape *func_udyn_046B4(DynVehicle *veh, s32 i) {
    if (veh->shapeCount < i) {
        return NULL;
    }
    return veh->shapes[i];
}

s32 func_udyn_046E0(DynVehicle *veh) {
    if (veh == NULL) {
        return 0;
    }
    return veh->shapeCount;
}

DynWheel *func_udyn_046FC(DynVehicle *veh, s32 i) {
    if (veh->wheelCount < i) {
        return NULL;
    }
    return &veh->wheels[i];
}

s32 func_udyn_04734(DynVehicle *veh) {
    if (veh == NULL) {
        return 0;
    }
    return veh->wheelCount;
}

void func_udyn_04750(DynVehicle *veh, s32 dobj) {
    u16 i;
    DynShape *shape;

    veh->unk28 = dobj;
    if (veh->unk24 == 0) {
        D_udyn_B001D4->unk20(dobj, 7, &veh->unk14AC, 0);
        veh->unk14B0 = veh->unk14AC;
        for (i = 0; i < veh->shapeCount; i++) {
            shape = veh->shapes[i];
            if (shape->isct != NULL) {
                D_udyn_B001CC->unk38(shape->isct, dobj);
            }
        }
    }
}

s32 func_udyn_0481C(DynVehicle *veh) {
    return veh->unk28;
}

void func_udyn_04824(DynVehicle *veh, s32 value) {
    veh->unk2C = value;
}

s32 func_udyn_0482C(DynVehicle *veh) {
    return veh->unk2C;
}

void func_udyn_04834(DynVehicle *veh, s32 which, void (*cb)(), void *arg) {
    u16 i;
    u16 j;
    DynShape *shape;
    IsctShape *ishape;
    IsctSegList *segs;

    if (veh != NULL) {
        if (which == 5 && veh->callbacks[which] == NULL) {
            veh->flags = veh->flags | 2;
            if (veh->shapeCount > 0) {
                i = 0;
                do {
                    shape = veh->shapes[i];
                    if (shape == NULL) {
                        continue;
                    }
                    if (shape->isct == NULL) {
                        continue;
                    }
                    ishape = shape->isct->shape;
                    if (ishape->type == 0) {
                        segs = &ishape->u.segs;
                        if (segs->count != 0) {
                            for (j = 0; j < segs->count; j++) {
                                segs->src[j]->flags |= 2;
                            }
                        }
                    }
                } while (++i < veh->shapeCount);
            }
        }
        veh->callbacks[which] = cb;
        veh->args[which] = arg;
    }
}

void func_udyn_0492C(s32 arg0, s32 arg1, s32 arg2, s32 arg3) {
}

s32 func_udyn_04940(DynVehicle *veh) {
    if (veh == NULL) {
        return 0;
    }
    return veh->unk120C;
}

void func_udyn_0495C(DynVehicle *veh, u16 i, s32 *arg2, s32 *arg3, u16 *arg4, Vec3F *arg5) {
    if (veh == NULL || i >= veh->unk120C) {
        return;
    }
    *arg2 = veh->unk122C[i];
    *arg3 = veh->unk1214[i];
    *arg4 = veh->unk1224[i];
    D_udyn_B001C4->copy(arg5, &veh->unk123C[i]);
}

void func_udyn_049F8(DynVehicle *veh, Vec3F *v, f32 a, f32 b) {
    veh->unk12B6 = 1;
    D_udyn_B001C4->copy(&veh->unk12C0, v);
    veh->unk12B8 = a;
    veh->unk12BC = b;
}

u16 func_udyn_04A58(DynVehicle *veh, Vec3F *v, f32 *a, f32 *b) {
    if (veh->unk12B6 != 0) {
        D_udyn_B001C4->copy(v, &veh->unk12C0);
        *a = veh->unk12B8;
        *b = veh->unk12BC;
    }
    return veh->unk12B6;
}

void func_udyn_04ACC(DynVehicle *veh) {
    veh->unk12B6 = 0;
}

s32 func_udyn_04AD4(DynVehicle *veh) {
    if (veh == NULL) {
        return 0;
    }
    return veh->unk1274;
}

void func_udyn_04AF0(DynVehicle *veh, u16 i, s32 *arg2, s32 *arg3, u16 *arg4, Vec3F *arg5, s32 *arg6, s32 *arg7) {
    if (veh == NULL) {
        return;
    }
    if (i >= veh->unk1274) {
        return;
    }
    *arg2 = veh->unk1290[i];
    *arg3 = veh->unk1278[i];
    *arg4 = veh->unk1288[i];
    D_udyn_B001C4->copy(arg5, &veh->unk12A0[i]->normal);
    *arg6 = veh->unk12A0[i]->kind;
    *arg7 = veh->unk12A0[i]->unk0C;
}

u16 func_udyn_04BA4(DynVehicle *veh) {
    if (veh == NULL) {
        return 0;
    }
    return veh->unk12DA;
}

s32 func_udyn_04BC0(DynVehicle *veh, u16 i, s32 *arg2, u16 *arg3, DynWord *arg4) {
    DynGroup *grp;
    u16 k;

    if (veh == NULL) {
        return 0;
    }
    if (i >= veh->unk12DA) {
        return 0;
    }
    k = veh->unk12D2 + i;
    grp = veh->group;
    *arg2 = grp->unkBBB4[k];
    *arg3 = grp->unkBC68[k];
    *arg4 = grp->unkBCA4[k];
    return 1;
}

u16 func_udyn_04C60(DynVehicle *veh, u16 i) {
    u16 ret;

    if (veh == NULL) {
        return 0;
    }
    if (i == 0 && veh->unk12D2 == 0) {
        ret = veh->group->unkBC2C[0] + 1;
    } else {
        ret = veh->group->unkBC2C[veh->unk12D2 + i] - veh->group->unkBC2C[veh->unk12D2 + i - 1];
    }
    return ret;
}

DynGroupEntry *func_udyn_04CE8(DynVehicle *veh, u16 i, u16 j) {
    DynGroup *grp = veh->group;
    u16 start;
    u16 end;

    if (veh == NULL) {
        return NULL;
    }
    if (i >= veh->unk12DA) {
        return NULL;
    }
    if (i == 0 && veh->unk12D2 == 0) {
        start = 0;
    } else {
        start = grp->unkBC2C[veh->unk12D2 + i - 1];
    }
    end = grp->unkBC2C[veh->unk12D2 + i] - 1;
    if (end < start) {
        return NULL;
    }
    if (end - start < j) {
        *(s32 *)NULL = 0;
        return NULL;
    }
    return &grp->unkBD1C[start + j];
}

void func_udyn_04DE0(DynVehicle *veh) {
    u16 i;

    if (veh->callbacks[1] != NULL) {
        veh->callbacks[1](veh, veh->args[1]);
    }
    veh->unk120C = 0;
    D_udyn_B001C4->copy(&veh->unk14EC, &veh->unk14E0);
    D_udyn_B001C4->copy(&veh->unk14C8, &veh->unk14BC);
    for (i = 0; i < veh->shapeCount; i++) {
        D_udyn_B001CC->unk20(veh->shapes[i]->isct, 3, &veh->mtx);
    }
    D_udyn_B001C0->copy(&veh->prevMtx, &veh->mtx);
    D_udyn_B001C4->copy(&veh->unk1478, &veh->unk146C);
    veh->unk148C = 1.1f;
    veh->unk14A8 = -1;
}

void func_udyn_04F08(DynVehicle *veh) {
    if (veh->callbacks[9] != NULL) {
        veh->callbacks[9](veh, veh->args[9]);
    }
}

void func_udyn_04F34(DynVehicle *veh) {
    if (veh->callbacks[2] != NULL) {
        veh->callbacks[2](veh, veh->args[2]);
    }
}

void func_udyn_04F60(DynVehicle *veh) {
    if (veh->callbacks[6] != NULL) {
        veh->callbacks[6](veh, veh->args[6]);
    }
}

u16 func_udyn_04F8C(DynVehicle *veh, s32 arg1) {
    void (*cb)() = veh->callbacks[7];
    DynEvent ev;

    if (cb != NULL) {
        ev.unkA = 1;
        ev.unk0 = arg1;
        ev.unk4 = -1;
        ev.unk8 = 0;
        cb(&ev, veh->args[7], veh);
        return ev.unkA;
    }
    return 1;
}

void func_udyn_04FE0(DynVehicle *veh) {
    if (veh->callbacks[4] != NULL) {
        veh->callbacks[4](veh, veh->args[4]);
    }
}

void func_udyn_0500C(DynVehicle *veh, void *arg1) {
    if (veh->callbacks[8] != NULL) {
        veh->callbacks[8](arg1, veh->args[8], veh);
    }
}

void func_udyn_05040(DynVehicle *veh) {
    D_udyn_B001C4->add(&veh->unk14BC, &veh->unk14BC, &veh->unk1504);
    D_udyn_B001C4->add(&veh->unk14E0, &veh->unk14E0, &veh->unk1510);
    D_udyn_B001C4->mul(&veh->unk1504, &veh->unk1504, 0.0f);
    D_udyn_B001C4->mul(&veh->unk1510, &veh->unk1510, 0.0f);
}

// The vehicle contact solver. Spellings that decide the match:
// the five empty `if (veh) { }` tests in the unk1210 loop keep the split remainder of veh
// alive until that loop, where it takes the ROM's a0 piece; `(s32)src2 * 0` raises src2 above h;
// the empty `do {} while (0);` gives the kind 2 block the join that keeps used[hi] in v0; the
// bare truth test `used[hi] ?` in the main k loop makes the raw load its own optimiser range,
// which moves the dead save of &h->pos to the ROM's temporary slot; the empty test on
// hitIdx[j] before the final loop's address evaluates the index first while the address keeps
// the base as its first operand.
typedef struct DynHitList {
    s32 count;          // 0x0
    IsctHit hits[40];   // 0x4
    s32 unkDC4;         // 0xDC4
    s32 segs[40];       // 0xDC8
} DynHitList;

u16 func_udyn_050EC(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, f32 arg5, u8 arg6) {
    u16 j;
    u16 nhit;
    u16 hi;
    u16 k;
    u16 i;
    u16 e0;
    u16 mm;
    u16 sl;
    u16 l;
    u16 cnt;
    u16 endv;
    u16 sel[1];
    u16 kind[2];
    u16 order[2];
    u16 rank[4];
    u16 shapeIdx[4];
    u16 hitIdx[4];
    u16 ends[4];
    u16 axis;
    u16 idx;
    u16 found;
    u16 nsel;
    u16 nrank;
    u16 flag;
    u16 ok;
    u16 ret;
    u16 valid[40];
    u16 used[40];
    s32 seg;
    s32 mode;
    s32 id;
    f32 d;
    f32 dot;
    f32 ts[3];
    f32 dists[3];
    Vec3F n;
    Vec3F tmp;
    Vec3F *pa;
    Vec3F *pb;
    Vec3F *as[3];
    Vec3F *bs[3];
    Vec3F centre;
    Vec3F diff;
    Vec3F *pts[1];
    IsctHit hit;
    IsctHit hit2;
    s32 rv;
    DynShape *shape;
    s32 pad0;
    IsctSegXf *xf;
    DynSphere sphere;
    u8 moved;
    Mtx4F mtx;
    IsctHit *h;
    DynGroupEntry *ent;
    void (*cb)(DynEvent *, void *);
    DynEvent ev;
    u16 type;
    u16 state;
    s32 type2;
    DynWord other;
    f32 len;
    Vec3F p;
    Vec3F q;
    Vec3F r;
    Vec3F s;
    Vec3F t;
    IsctSeg *segp;
    s32 c;
    IsctSeg *src;
    DynVehicle *ov;
    s16 e;
    s16 face;
    s32 unk118;
    f32 frac;
    IsctSegXf *xf2;
    IsctSeg *src2;
    Vec3F w;
    s32 pad3;
    s32 selSeg;
    s32 pad5;
    s32 pad6;
    DynHitRef *ref;
    s32 pad8;
    s32 x;
    void (*fn)(DynEvent *, void *);
    IsctObj *isct;
    u8 res;
    Vec3F dir;
    Vec3F u;
    Vec3F v;
    u16 num;
    u16 n2;

    axis = 0;
    flag = 1;
    nsel = 0;
    nrank = 0;
    ok = 1;
    moved = 0;
    id = veh->shapes[0]->isct->unk0C;
    func_udyn_034C8(&sphere, (Vec3F *)veh->prevMtx.m[3], (Vec3F *)veh->mtx.m[3], veh->unk14B4);
    func_udyn_088EC(veh, &sphere, arg6);
    veh->shapes[0]->isct->unkF12 = 0;
    found = func_udyn_0F78C(veh->group, &veh->unk146C, veh->unk28, &hit, veh->unk12D2, veh->unk12DA, veh->unk12D0, veh->unk12D8, (s32)veh->shapes[0]->isct);
    if (veh->unk4 == -1) {
        if (found == 0) {
            found = D_udyn_B001CC->unk50(&veh->unk146C, 9, veh->unk28, id, &hit);
        } else if (D_udyn_B001CC->unk50(&veh->unk146C, 9, veh->unk28, id, &hit2) != 0 && hit2.t < hit.t) {
            D_udyn_B001CC->unk9C((s32)&hit, &hit2);
        }
        D_udyn_B001CC->unk4C((s32)veh->shapes[0]->isct, 8);
    }
    if (found) {
        k = 0;
        isct = veh->shapes[0]->isct;
        if (isct->unkF12) {
            for (; k < isct->unkF12; k++) {
                if (isct->unkEF4[k] < hit.t) {
                    func_udyn_0B00C(veh->shapes[0], k);
                }
            }
        }
    } else {
        isct = veh->shapes[0]->isct;
        for (k = 0; k < isct->unkF12; k++) {
            func_udyn_0B00C(veh->shapes[0], k);
        }
    }
    if (found && hit.kind == 1 && D_udyn_B001CC->unk84(id, hit.unk0C, 4) != 0) {
        hit.kind = 4;
    }
    if (found) {
        found = func_udyn_04F8C(veh, (s32)&hit);
    }
    D_udyn_B001C0->copy(&mtx, &veh->mtx);
    if (found && hit.kind != 4) {
        ok = func_udyn_07594(veh, &hit);
        rv = func_udyn_0771C(veh, &hit);
        moved = rv;
        if (rv != 0) {
            func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
            func_udyn_094CC(veh);
        }
    }
    nhit = 0;
    func_udyn_10AEC(veh->group, veh->unk12D0, veh->unk12D8, veh->unk12D2, veh->unk12DA);
    for (j = 0; j < veh->shapeCount; j++) {
        shape = veh->shapes[j];
        D_udyn_B001CC->unk20(shape->isct, 3, &veh->mtx);
        shape->isct->unkF12 = 0;
        D_udyn_B001CC->unk48(shape->isct);
        for (k = 0; k < shape->isct->unkF12; k++) {
            func_udyn_0B00C(shape, k);
        }
        if (((DynHitList *)shape->unk10)->count != 0) {
            for (hi = 0; hi < ((DynHitList *)shape->unk10)->count; hi++) {
                valid[hi] = 1;
                used[hi] = 0;
            }
            for (hi = 0; hi < ((DynHitList *)shape->unk10)->count; hi++) {
                if (valid[hi] != 0) {
                seg = ((DynHitList *)shape->unk10)->segs[hi];
                h = &((DynHitList *)shape->unk10)->hits[hi];
                fn =(void (*)(DynEvent *, void *))shape->callbacks[4];
                if (fn != NULL) {
                    ev.unkA = 1;
                    ev.unk0 = h;
                    ev.unk4 = seg;
                    ev.unk8 = 0;
                    fn(&ev, shape->args[4]);
                    if (ev.unkA == 0) {
                        valid[hi] = 0;
                        for (k = hi + 1; k < ((DynHitList *)shape->unk10)->count; k++) {
                            if (h->unk0C == ((DynHitList *)shape->unk10)->hits[k].unk0C) {
                                valid[k] = 0;
                            }
                        }
                        continue;
                    }
                }
                if (h->kind == 2) {
                    state = 0;
                    mode = shape->isct->shape->u.segs.mode[seg];
                    xf2 = &shape->isct->shape->u.segs.xf[seg];
                    src = shape->isct->shape->u.segs.src[seg];
                    for (k = 0; k < veh->unk12DA; k++) {
                        func_udyn_04BC0(veh, k, &type2, &type, &other);
                        if (type == 3 && other.veh->unk28 == (h->unk0C & 0xFFFFFF)) {
                            h->flags |= 0x20;
                            ent = func_udyn_04CE8(veh, k, 0);
                            if (ent != NULL) {
                                state = 1;
                                func_udyn_009BC(&other.veh->deltaMtx, &other.veh->mtx, &other.veh->prevMtx);
                                if (mode == 0 || mode == 2) {
                                    segp = src;
                                    D_udyn_B001C0->localToWorld((Mtx4F *)((u8 *)ent + 0x30), &p, &xf2->p0);
                                    if (D_udyn_B001E0->unk2C(p.x, p.y, p.z, ent) != 0) {
                                        D_udyn_B001C4->copy(&s, &shape->u.segs[seg * 2]);
                                        used[hi] = 1;
                                    }
                                }
                                if (used[hi] == 0 && (mode == 1 || mode == 2)) {
                                    segp = (IsctSeg *)&src->p1;
                                    D_udyn_B001C0->localToWorld((Mtx4F *)((u8 *)ent + 0x30), &p, &xf2->p1);
                                    if (D_udyn_B001E0->unk2C(p.x, p.y, p.z, ent) != 0) {
                                        D_udyn_B001C4->copy(&s, &shape->u.segs[seg * 2 + 1]);
                                        used[hi] = 2;
                                    }
                                    do {} while (0);
                                }
                                if (used[hi] != 0) {
                                    D_udyn_B001C0->localToWorld(&other.veh->deltaMtx, &r, &s);
                                    D_udyn_B001C0->localToWorld((Mtx4F *)((u8 *)ent + 0x30), &s, &r);
                                    if (veh->unk12B6 != 0 && other.veh->unk12B6 != 0) {
                                        s.z = p.z;
                                    }
                                    res = D_udyn_B001E0->unk30(s.x, s.y, s.z, p.x, p.y, p.z, ent, &frac, &unk118, &face, &e);
                                    if (res == 3) {
                                        face = D_udyn_B001CC->unkBC(ent, &s);
                                    }
                                    if (res == 1 || res == 3) {
                                        len = other.veh->unk14AC * 2.0f;
                                        D_udyn_B001CC->unkB8(ent, face, &h->normal);
                                        if (veh->unk12B6 == 0 || other.veh->unk12B6 == 0 || D_udyn_B001CC->unkC0(&veh->mtx, segp->p0.x, segp->p0.y, &h->normal) != 0) {
                                            used[hi] = 1;
                                            if (used[hi] != 0) {
                                                D_udyn_B001C4->copy(&q, &xf2->p0);
                                            } else {
                                                D_udyn_B001C4->copy(&q, &xf2->p1);
                                            }
                                            D_udyn_B001C4->mul(&t, &h->normal, len);
                                            D_udyn_B001C4->add(&r, &q, &t);
                                            D_udyn_B001C0->localToWorld((Mtx4F *)((u8 *)ent + 0x30), &s, &r);
                                            if (D_udyn_B001E0->unk30(s.x, s.y, s.z, p.x, p.y, p.z, ent, &frac, &unk118, &face, &e) == 1) {
                                                state = 2;
                                                D_udyn_B001C4->mul(&tmp, &h->normal, (1.0f - frac) * len);
                                                D_udyn_B001C4->add(&h->pos, &tmp, &q);
                                                break;
                                            }
                                        }
                                    }
                                }
                            }
                        } else if (type == 2 && ((DynBody *)other.veh)->dobj == (h->unk0C & 0xFFFFFF)) {
                            h->flags |= 0x20;
                        }
                    }
                    if (state == 1) {
                        valid[hi] = 0;
                        continue;
                    }
                }
                D_udyn_B001CC->unk94(h, (Vec3F *)veh->prevMtx.m[3], shape->isct->unk0C);
                if (ok < 2) {
                    ok = func_udyn_07594(veh, h);
                }
                if (h->kind == 1 && D_udyn_B001CC->unk84(id, h->unk0C, 4) != 0) {
                    h->kind = 4;
                }
                if (h->kind == 4) {
                    continue;
                }
                if (nhit == 0) {
                    D_udyn_B001C4->copy(&n, &h->normal);
                } else {
                    D_udyn_B001C4->add(&n, &n, &h->normal);
                }
                nhit++;
                if (veh->unk1210 != 0) {
                    for (k = 0; k < veh->unk120C; k++) {
                        if (veh) {
                        }
                        if (veh) {
                        }
                        if (veh) {
                        }
                        if (veh) {
                        }
                        if (veh) {
                        }
                        if (veh->unk126C[k] == 1 && shape == (DynShape *)veh->unk122C[k] && veh->unk1214[k] == ((DynHitList *)shape->unk10)->segs[hi]) {
                            veh->unk126C[k] = 2;
                        }
                    }
                }
                }
            }
        }
    }
    if (nhit >= 2 && D_udyn_B001C4->normal(&n, &n) == 0) {
        cnt = 0;
        for (j = 0; j < veh->shapeCount; j++) {
            shape = veh->shapes[j];
            for (hi = 0; hi < ((DynHitList *)shape->unk10)->count; hi++) {
                if (valid[hi] != 0) {
                    h = &((DynHitList *)shape->unk10)->hits[hi];
                    D_udyn_B001C4->sub(&w, (Vec3F *)veh->mtx.m[3], &h->pos);
                    if (D_udyn_B001C4->dot(&w, &h->normal) < 0.0f) {
                        D_udyn_B001C4->mul(&h->normal, &h->normal, -1.0f);
                    }
                    if (cnt == 0) {
                        D_udyn_B001C4->copy(&n, &h->normal);
                    } else {
                        D_udyn_B001C4->add(&n, &n, &h->normal);
                    }
                    cnt++;
                }
            }
        }
        if (D_udyn_B001C4->normal(&n, &n) == 0) {
            nhit = 0;
        }
    }
    if (veh->unk1210 != 0) {
        for (j = 0; j < veh->unk120C; j++) {
            if (veh->unk126C[j] == 1) {
                endv = veh->unk1224[j];
                shape = (DynShape *)veh->unk122C[j];
                selSeg = veh->unk1214[j];
                if (func_udyn_0B838(shape, selSeg, &hit2, &d, endv, &veh->unk123C[j], veh->unk12B0 * 2.0f) == 0) {
                    veh->unk126C[j] = 0;
                    continue;
                }
                if (1.0f - D_udyn_B001C4->dot(&hit2.normal, &veh->unk123C[j]) > 0.00001f) {
                    if (d <= veh->unk12B0) {
                        D_udyn_B001C4->copy(&veh->unk123C[j], &hit2.normal);
                    } else {
                        veh->unk126C[j] = 0;
                        continue;
                    }
                }
                sel[nsel] = j;
                kind[nsel] = 1;
                nsel++;
            } else if (veh->unk126C[j] == 3) {
                sel[nsel] = j;
                kind[nsel] = 3;
                nsel++;
            }
        }
        veh->unk120C = 0;
        for (j = 0; j < nsel; j++) {
            k = sel[j];
            sl = 0;
            veh->unk126C[veh->unk120C] = kind[j];
            veh->unk122C[veh->unk120C] = veh->unk122C[k];
            veh->unk1214[veh->unk120C] = veh->unk1214[k];
            veh->unk1224[veh->unk120C] = veh->unk1224[k];
            D_udyn_B001C4->copy(&veh->unk123C[veh->unk120C], &veh->unk123C[k]);
            if (j == 0) {
                order[0] = k;
                rank[0] = 0;
                nrank = 1;
            } else {
                for (i = 0; i < nrank; i++) {
                    l = rank[i];
                    if (((D_udyn_B001C4->dot(&veh->unk123C[k], &veh->unk123C[sl]) < 1.0f) ? 1.0f - D_udyn_B001C4->dot(&veh->unk123C[k], &veh->unk123C[sl]) : -(1.0f - D_udyn_B001C4->dot(&veh->unk123C[k], &veh->unk123C[sl]))) < 0.00001f) {
                        for (mm = veh->unk120C; mm > l; mm--) {
                            order[mm + 1] = order[mm];
                        }
                        for (mm = i; mm < nrank; mm++) {
                            rank[mm]++;
                        }
                        order[l + 1] = k;
                        break;
                    }
                    sl = l;
                }
                if (i >= nrank) {
                    order[veh->unk120C] = k;
                    rank[nrank] = nrank;
                    nrank++;
                }
            }
            shape = (DynShape *)veh->unk122C[veh->unk120C];
            endv = veh->unk1224[veh->unk120C];
            seg = veh->unk1214[veh->unk120C];
            src2 = shape->isct->shape->u.segs.src[seg];
            if (endv != 0) {
                pts[veh->unk120C] = &src2->p1;
            } else {
                pts[veh->unk120C] = &src2->p0;
            }
            veh->unk120C++;
        }
    } else if (veh->unk12B6 != 0 && ok != 0) {
        nrank = 1;
    }
    if (nhit == 0) {
        if (found && hit.kind == 4) {
            veh->unk148C = (1.0f - arg5) * hit.t + arg5;
            D_udyn_B001C4->copy(&veh->unk149C, &hit.pos);
            func_udyn_04FE0(veh);
            return 0;
        }
        if (found) {
            if (moved != 0) {
                return 1;
            }
            return 2;
        }
        return 0;
    }
    if (veh->unk12B6 == 0 && nrank >= 3) {
        return 2;
    }
    nhit = 0;
    for (j = 0; j < veh->shapeCount; j++) {
        shape = veh->shapes[j];
        if (((DynHitList *)shape->unk10)->count != 0) {
            for (hi = 0; hi < ((DynHitList *)shape->unk10)->count; hi++) {
                h = &((DynHitList *)shape->unk10)->hits[hi];
                if (h->kind == 4 || valid[hi] == 0) {
                    continue;
                }
                if (veh->unk12B6 != 0 && ((D_udyn_B001C4->dot(&h->normal, &veh->unk12C0) < 1.0f) ? 1.0f - D_udyn_B001C4->dot(&h->normal, &veh->unk12C0) : -(1.0f - D_udyn_B001C4->dot(&h->normal, &veh->unk12C0))) < 0.00001f) {
                    continue;
                }
                seg = ((DynHitList *)shape->unk10)->segs[hi];
                src2 = shape->isct->shape->u.segs.src[seg];
                if (src2->flags & 0x16) {
                    continue;
                }
                mode = shape->isct->shape->u.segs.mode[seg];
                xf = &shape->isct->shape->u.segs.xf[seg];
                e0 = 0;
                if (used[hi] != 0) {
                    num = 1;
                } else {
                    num = D_udyn_D00000[mode];
                }
                if (mode == 1) {
                    e0 = 1;
                }
                for (k = 0; k < num; k++) {
                    endv = used[hi] ? used[hi] - 1 : k + e0 + (s32)src2 * 0;
                    if (endv != 0) {
                        pb = &xf->p1;
                        pa = &src2->p1;
                    } else {
                        pb = &xf->p0;
                        pa = &src2->p0;
                    }
                    D_udyn_B001C4->sub(&tmp, &h->pos, pb);
                    d = D_udyn_B001C4->dot(&tmp, &h->normal);
                    if (d > 0.0f) {
                        d += veh->unk12B0;
                        dot = D_udyn_B001C4->dot(&n, &h->normal);
                        c = func_udyn_00E40(nrank, (dot == 0) ? 1.0f : d / dot, d, pa, &h->normal, ts, dists, as, bs, &nhit);
                        if (c != -1) {
                            if (c < nhit) {
                                for (idx = nhit - 1; idx > c; idx--) {
                                    shapeIdx[idx] = shapeIdx[(u16)(idx - 1)];
                                    hitIdx[idx] = hitIdx[(u16)(idx - 1)];
                                    ends[idx] = ends[(u16)(idx - 1)];
                                }
                            }
                            shapeIdx[c] = j;
                            hitIdx[c] = hi;
                            ends[c] = endv;
                            if (flag == 1 && !(src2->flags & 0x10)) {
                                flag = 0;
                            }
                        }
                    }
                }
            }
        }
    }
    if (nhit == 0) {
        if (found && hit.kind == 4) {
            veh->unk148C = (1.0f - arg5) * hit.t + arg5;
            D_udyn_B001C4->copy(&veh->unk149C, &hit.pos);
            func_udyn_04FE0(veh);
            return 0;
        }
        if (found) {
            return 2;
        }
        return 0;
    }
    c = -1;
    for (j = 0; j < nhit; j++) {
        h = &((DynHitList *)shape->unk10)->hits[hitIdx[j]];
        if (h->kind == 2) {
            x = h->unk0C & 0xFFFFFF;
            if (j == 0) {
                for (k = 0; k < veh->group->vehicleCount; k++) {
                    if (x == veh->group->vehicles[k]->unk28) {
                        c = x;
                        break;
                    }
                }
                if (c == -1) {
                    break;
                }
            } else if (x != c) {
                c = -1;
                break;
            }
        } else {
            c = -1;
            break;
        }
    }
    if (c != -1) {
        flag = 1;
    }
    if (veh->unk12B6 != 0 && ok != 0) {
        ret = func_udyn_01D54(&veh->unk12C0, &veh->mtx, &veh->unk142C, &n, ts, dists, as, bs, nhit, flag);
    } else {
        if (nsel) {
            if (nsel + nhit < 4) {
                for (j = 0; j < nsel; j++) {
                    idx = j + nhit;
                    ts[idx] = 0.0f;
                    dists[idx] = 0.0f;
                    bs[idx] = &veh->unk123C[j];
                    as[idx] = pts[j];
                }
            } else {
                sl = 0;
                i = 0;
                if (nrank != nsel) {
                    D_udyn_B001C4->copy(&centre, as[0]);
                    for (j = 1; j < nhit; j++) {
                        D_udyn_B001C4->add(&centre, &centre, as[j]);
                    }
                    if (nhit >= 2) {
                        D_udyn_B001C4->mul(&centre, &centre, 1.0f / nhit);
                    }
                }
                for (i = 0; i < nrank; i++) {
                    l = rank[i];
                    j = order[sl];
                    if (sl < l) {
                        if (D_udyn_B001C4->dot(&n, &veh->unk123C[j]) < 0.00001f && l - sl >= 3) {
                            axis = j + 1;
                        } else {
                            D_udyn_B001C4->sub(&diff, pts[j], &centre);
                            d = D_udyn_B001C4->lengthSq(&diff);
                            for (mm = sl + 1; mm <= l; mm++) {
                                k = order[mm];
                                D_udyn_B001C4->sub(&diff, pts[k], &centre);
                                len = D_udyn_B001C4->lengthSq(&diff);
                                if (d < len) {
                                    d = len;
                                    j = k;
                                }
                            }
                        }
                    }
                    sl = l;
                    idx = i + nhit;
                    ts[idx] = 0.0f;
                    dists[idx] = 0.0f;
                    bs[idx] = &veh->unk123C[j];
                    as[idx] = pts[j];
                }
            }
        }
        if (!axis) {
            ret = func_udyn_01014(nrank, &veh->mtx, &veh->unk142C, &n, ts, dists, as, bs, nhit, flag);
        } else {
            j = 0;
            D_udyn_B001C4->cross(&n, &veh->unk123C[axis - 1], &n);
            D_udyn_B001C4->cross(&n, &n, &veh->unk123C[axis - 1]);
            D_udyn_B001C4->normal(&n, &n);
            for (; j < nhit; j++) {
                dot = D_udyn_B001C4->dot(&n, bs[j]);
                if (dot == 0) {
                    return 2;
                }
                ts[j] = dists[j] / dot;
            }
            ret = func_udyn_01D54(&veh->unk123C[axis - 1], &veh->mtx, &veh->unk142C, &n, ts, dists, as, bs, nhit, flag);
        }
    }
    veh->unk1274 = 0;
    if (ret) {
        cb = (void (*)(DynEvent *, void *))veh->callbacks[1];
        veh->wheelCount = nhit;
        for (j = 0; j < nhit; j++) {
            shape = veh->shapes[shapeIdx[j]];
            if (hitIdx[j]) {
            }
            h = &((DynHitList *)shape->unk10)->hits[hitIdx[j]];
            seg = ((DynHitList *)shape->unk10)->segs[hitIdx[j]];
            ((DynHitRef *)&veh->wheels[j])->hit = h;
            ((DynHitRef *)&veh->wheels[j])->shape = shape;
            ((DynHitRef *)&veh->wheels[j])->seg = seg;
            ((DynHitRef *)&veh->wheels[j])->end = ends[j];
            if (cb != NULL && veh->unk1210 != 0 && veh->unk120C <= 0) {
                veh->unk122C[veh->unk120C] = (s32)shape;
                veh->unk1214[veh->unk120C] = seg;
                veh->unk1224[veh->unk120C] = ends[j];
                veh->unk126C[veh->unk120C] = 1;
                D_udyn_B001C4->copy(&veh->unk123C[veh->unk120C], &h->normal);
                veh->unk120C++;
            }
            if (veh->unk1274 < 4) {
                veh->unk1290[veh->unk1274] = (s32)shape;
                veh->unk1278[veh->unk1274] = seg;
                veh->unk1288[veh->unk1274] = endv;
                veh->unk12A0[veh->unk1274] = h;
                veh->unk1274++;
            }
        }
        func_udyn_07C04(veh);
        func_udyn_08DC8(veh);
        if (func_udyn_079B8(veh, 1, arg5, &hit) != 0) {
            return 2;
        }
        n2 = 0;
        for (j = 0; j < nhit; j++) {
            ref = (DynHitRef *)&veh->wheels[j];
            func_udyn_10C40(veh->group, ref);
            if (ref->type == 3) {
                n2++;
            }
        }
        if (n2 == nhit) {
            ov = ((DynHitRef *)&veh->wheels[0])->target;
            D_udyn_B001C4->sub(&dir, (Vec3F *)veh->mtx.m[3], (Vec3F *)mtx.m[3]);
            D_udyn_B001C0->rotate(&mtx, &u, &dir);
            D_udyn_B001C4->normal(&v, &dir);
            if ((nhit == 1 || (nhit == 2 && ov == ((DynHitRef *)&veh->wheels[1])->target)) && ov->unk12B4 == 0 &&
                ((veh->unk12B6 == 0 && ov->unk12B6 == 0) || (veh->unk12B6 != 0 && ov->unk12B6 != 0 && D_udyn_B001C4->dot(&veh->unk12C0, &ov->unk12C0) > 0.99f))) {
                D_udyn_B001C4->mul(&dir, &dir, -0.5f);
                D_udyn_B001C4->add((Vec3F *)ov->mtx.m[3], (Vec3F *)ov->mtx.m[3], &dir);
                D_udyn_B001C4->add((Vec3F *)veh->mtx.m[3], (Vec3F *)veh->mtx.m[3], &dir);
                func_udyn_07C04(ov);
                func_udyn_009BC(&ov->deltaMtx, &ov->mtx, &ov->prevMtx);
                func_udyn_094CC(ov);
            }
        }
        func_udyn_07C04(veh);
        func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
        func_udyn_094CC(veh);
        func_udyn_07DF0(veh);
        return 1;
    }
    return 2;
}

s32 func_udyn_07594(DynVehicle *veh, IsctHit *hit) {
    s32 ret = 0;
    Vec3F *n;
    Vec3F *v;
    f32 d;

    if (veh->unk12B6 != 0) {
        if (hit->kind == 2 && !(((ModelHeader *)uvFtGetData('UVMD', D_udyn_B001D4->unk18(hit->unk0C & 0xFFFFFF)))->flags & 4)) {
            ret = 2;
        }
        if (ret == 0) {
            d = D_udyn_B001C4->dot(&hit->normal, &veh->unk12C0);
            if ((hit->normal.z < veh->unk12C0.z && d < veh->unk12B8) || (veh->unk12C0.z <= hit->normal.z && d < veh->unk12BC)) {
                ret = 1;
            }
        }
    }
    if (ret != 0) {
        n = &hit->normal;
        v = &veh->unk12C0;
        D_udyn_B001C4->cross(n, v, n);
        D_udyn_B001C4->cross(n, n, v);
        D_udyn_B001C4->normal(n, n);
    }
    return ret;
}

// flag is an array: IDO keeps a dead store to an array element (the ROM's sw at 0xCC), and len
// holds the dot product directly (no separate dot local).
s32 func_udyn_0771C(DynVehicle *veh, IsctHit *hit) {
    f32 len;
    Vec3F d;
    s32 flag[3];
    Vec3F p;
    Vec3F q;
    IsctHit hit2;
    Vec3F t;
    Vec3F u;
    u16 ok;

    D_udyn_B001CC->unk94(hit, &veh->unk1478, veh->shapes[0]->isct->unk0C);
    D_udyn_B001C4->sub(&d, &hit->pos, &veh->unk146C);
    len = D_udyn_B001C4->dot(&d, &hit->normal);
    if (len > 0.0f) {
        ok = 1;
        flag[0] = 1;
        D_udyn_B001C4->mul(&t, &hit->normal, len);
        D_udyn_B001C4->sub(&u, &d, &t);
        len += 0.0875f * D_udyn_B001C4->length(&u);
        D_udyn_B001C4->mul(&t, &hit->normal, len);
        D_udyn_B001C4->copy(&p, &veh->unk146C);
        D_udyn_B001C4->add(&q, &p, &t);
        if (D_udyn_B001CC->unkA8(&q, hit->kind, veh->shapes[0]->isct->unk0C, veh->unk28, &hit2) != 0) {
            D_udyn_B001C4->mul(&t, &hit->normal, hit2.t * len + 0.1f);
            ok = 0;
        } else {
            D_udyn_B001C4->mul(&t, &hit->normal, 0.1f);
            D_udyn_B001C4->add(&t, &d, &t);
        }
        D_udyn_B001C4->add((Vec3F *)veh->mtx.m[3], (Vec3F *)veh->mtx.m[3], &t);
        D_udyn_B001C4->add(&veh->unk146C, &veh->unk146C, &t);
        if (ok == 0) {
            func_udyn_08DC8(veh);
            return func_udyn_08ACC(veh, hit);
        }
        return 1;
    }
    return 0;
}

// `if (ok)` rather than `if (ok != 0)` on the two tests after the contact block: with `!= 0` the
// optimiser keeps ok in $v1 across the join and forwards the second result through andi; the
// ROM reloads ok from its home at each test.
u8 func_udyn_079B8(DynVehicle *veh, u16 blend, f32 k, IsctHit *hit) {
    u16 ok;
    s32 id;

    id = veh->shapes[0]->isct->unk0C;
    ok = func_udyn_0F78C(veh->group, &veh->unk146C, veh->unk28, hit, veh->unk12D2, veh->unk12DA, veh->unk12D0, veh->unk12D8, 0);
    if (veh->unk4 == -1) {
        if (!ok) {
            ok = D_udyn_B001CC->unk50(&veh->unk146C, 8, veh->unk28, id, hit);
        }
        if (D_udyn_B001CC->unk50(&veh->unk146C, 1, veh->unk28, id, hit) != 0) {
            if (hit->kind == 4 || (hit->kind == 1 && D_udyn_B001CC->unk84(id, hit->unk0C, 4) != 0)) {
                hit->kind = 4;
                if (blend != 0) {
                    veh->unk148C = (1.0f - k) * hit->t + k;
                } else {
                    veh->unk148C = hit->t;
                }
                D_udyn_B001C4->copy(&veh->unk149C, &hit->pos);
                func_udyn_04FE0(veh);
            } else {
                ok = 1;
            }
        }
    }
    if (ok) {
        ok = func_udyn_04F8C(veh, hit);
    }
    if (ok) {
        if (veh->unk12B6 != 0) {
            D_udyn_B001C4->cross(&hit->normal, &veh->unk12C0, &hit->normal);
            D_udyn_B001C4->cross(&hit->normal, &hit->normal, &veh->unk12C0);
            D_udyn_B001C4->normal(&hit->normal, &hit->normal);
        }
    }
    func_udyn_10AEC(veh->group, veh->unk12D0, veh->unk12D8, veh->unk12D2, veh->unk12DA);
    return ok;
}

void func_udyn_07C04(DynVehicle *veh) {
    if (!(veh->unk1488 < 1e-5) || !(veh->unk1488 > -1e-5)) {
        D_udyn_B001C0->localToWorld(&veh->mtx, &veh->unk146C, &veh->unk152C);
    } else {
        D_udyn_B001C4->copy(&veh->unk146C, (Vec3F *)veh->mtx.m[3]);
    }
}

void func_udyn_07C98(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, u8 arg5) {
    f32 len;
    u16 result;

    len = D_udyn_B001C4->length(&veh->unk14BC);
    D_udyn_B001CC->unk80(len);
    result = func_udyn_050EC(veh, m, a, b, arg4, 0.0f, arg5);
    veh->unk12B4 = result;
    D_udyn_B001CC->unk80(-1.0f);
    if (veh->unk12B4 == 2) {
        D_udyn_B001C0->copy(&veh->mtx, &veh->prevMtx);
        func_udyn_07C04(veh);
        D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
        D_udyn_B001C0->transpose(&veh->unk142C, &veh->unk13EC);
        D_udyn_B001C0->identity(&veh->deltaMtx);
        veh->unk12B4 = 3;
        if (veh->callbacks[3] != NULL) {
            veh->callbacks[3](veh, veh->args[3]);
        }
    }
}

void func_udyn_07DF0(DynVehicle *veh) {
    DynGroup *grp;
    u16 n;
    u16 flags[20];
    u16 i;
    u16 j;
    DynHitRef *list[20];
    DynHitRef *c;
    DynVehicle *v;
    f32 d;
    f32 x;
    f32 A[20][20];
    f32 b[20];
    s32 m;
    s32 neg;
    s32 again;
    s32 r;
    s32 k;
    s32 pad;

    D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
    for (i = 0; i < veh->shapeCount; i++) {
        D_udyn_B001CC->unk20(veh->shapes[i]->isct, 3, &veh->mtx);
    }
    grp = veh->group;
    n = 0;
    for (i = 0; i < veh->wheelCount; i++) {
        c = (DynHitRef *)&veh->wheels[i];
        func_udyn_0A188(c, 0, 1.0f);
        grp->cons[i] = c;
        if (c->unk20 <= 0.0f) {
            func_udyn_0E4E8(grp, c, n);
            flags[n] = 0;
            list[n] = c;
            n++;
        }
    }
    grp->consCount = veh->wheelCount;
    m = n;
    for (i = 0; i < n; i++) {
        b[i] = grp->b[i];
        flags[i] = 0;
        for (j = 0; j < n; j++) {
            A[i][j] = grp->A[i][j];
        }
    }
    // The always-true guard preserves the constant reload at the final loop.
    // Its branch disappears during generation.
    if (!(m * 0)) {
        do {
            switch (m) {
            case 1:
                if (!(grp->b[0] < 1e-5 && grp->b[0] > -1e-5)) {
                    grp->b[0] = grp->b[0] / grp->A[0][0];
                }
                break;
            case 2:
                d = grp->A[0][0] * grp->A[1][1] - grp->A[0][1] * grp->A[1][0];
                x = (grp->b[0] * grp->A[1][1] - grp->b[1] * grp->A[0][1]) / d;
                if (x <= 0.0f) {
                    grp->b[0] = 0.0f;
                    grp->b[1] = grp->b[1] / grp->A[1][1];
                } else {
                    grp->b[1] = (grp->b[1] * grp->A[0][0] - grp->b[0] * grp->A[1][0]) / d;
                    if (grp->b[1] <= 0.0f && n == 2) {
                        grp->b[0] = grp->b[0] / grp->A[0][0];
                        grp->b[1] = 0.0f;
                    } else {
                        grp->b[0] = x;
                    }
                }
                break;
            default:
                do {
                    if (func_udyn_02E38(grp->A, m, grp->b) == 0) {
                        func_udyn_0232C(grp->A, m, D_udyn_B00170, &d);
                        func_udyn_02BD4(grp->A, m, D_udyn_B00170, grp->b);
                    }
                    neg = 0;
                    for (i = 0; i < n; i++) {
                        if (list[i]->shape != NULL && grp->b[i] < 0.0f) {
                            neg++;
                            for (j = 0; j < i; j++) {
                                A[i][j] = 0.0f;
                                A[j][i] = 0.0f;
                            }
                            for (j = i + 1; j < m; j++) {
                                A[i][j] = 0.0f;
                                A[j][i] = 0.0f;
                            }
                            b[i] = 0.0f;
                        }
                    }
                    if (neg != 0) {
                        for (i = 0; i < m; i++) {
                            grp->b[i] = b[i];
                            for (j = 0; j < m; j++) {
                                grp->A[i][j] = A[i][j];
                            }
                        }
                    }
                } while (neg != 0);
                break;
            }
            r = func_udyn_0E8E8(grp, 1, n, flags);
            if (m < r) {
                again = 1;
                for (k = 0; k < grp->vehicleCount; k++) {
                    v = grp->vehicles[k];
                    if (v->unk151C) {
                        D_udyn_B001C4->mul(&v->unk1504, &v->unk1504, 0.0f);
                        D_udyn_B001C4->mul(&v->unk1510, &v->unk1510, 0.0f);
                    }
                }
                for (i = 0; i < n; i++) {
                    if (flags[i] == 1) {
                        for (j = 0; j <= i; j++) {
                            A[i][j] = grp->A[i][j];
                        }
                    } else {
                        for (j = 0; j <= i; j++) {
                            grp->A[i][j] = A[i][j];
                        }
                    }
                    for (j = 0; j < i; j++) {
                        if (flags[j] == 1) {
                            A[j][i] = grp->A[j][i];
                        } else {
                            grp->A[j][i] = A[j][i];
                        }
                    }
                    grp->b[i] = b[i];
                }
                for (i = 0; i < n; i++) {
                    if (flags[i] == 1) {
                        flags[i] = 2;
                    }
                }
                for (i = n; i < m; i++) {
                    for (j = 0; j < i; j++) {
                        grp->A[i][j] = A[i][j];
                        grp->A[j][i] = A[j][i];
                    }
                    grp->A[i][i] = A[i][i];
                    grp->b[i] = b[i];
                }
                for (i = m; i < r; i++) {
                    for (j = 0; j < i; j++) {
                        A[i][j] = grp->A[i][j];
                        A[j][i] = grp->A[j][i];
                    }
                    A[i][i] = grp->A[i][i];
                    b[i] = grp->b[i];
                }
                m = r;
            } else {
                again = 0;
            }
        } while (again);
    }
    do {} while (0);
    for (i = 0; i < grp->vehicleCount; i++) {
        v = grp->vehicles[i];
        if (v->unk151E) {
            if (v->unk151E == 1) {
                D_udyn_B001C4->add(&v->unk14BC, &v->unk14BC, &v->unk1504);
                D_udyn_B001C4->add(&v->unk14E0, &v->unk14E0, &v->unk1510);
                D_udyn_B001C4->mul(&v->unk1504, &v->unk1504, 0.0f);
                D_udyn_B001C4->mul(&v->unk1510, &v->unk1510, 0.0f);
                if (v->callbacks[3] != NULL) {
                    v->callbacks[3](v, v->args[3]);
                }
            }
            v->unk151E = 0;
        }
    }
}

void func_udyn_088EC(DynVehicle *veh, DynSphere *s, u8 force) {
    DynGroup *grp = veh->group;

    if (func_udyn_03294(s, &veh->sphere) != 0) {
        if (veh->unk4 == -1) {
            veh->unk12D2 = grp->unkF744;
            veh->unk12DA = func_udyn_10250(veh->group, veh->unk28, &veh->sphere, 1, veh);
            veh->unk12D0 = grp->unkF740;
            veh->unk12D8 = func_udyn_0FC88(veh->group, (Vec3F *)veh->prevMtx.m[3], (Vec3F *)veh->mtx.m[3], veh->unk28, veh->unk14B4, &veh->sphere);
            veh->unk12CC = grp->unkF73C;
            veh->unk12CE = grp->unkF73E;
            veh->unk12D4 = func_udyn_107FC(veh->group, veh->shapes[0]->isct->unk0C, &veh->sphere);
            veh->unk12D6 = grp->unkF73E - veh->unk12CE;
        } else {
            veh->unk12D2 = grp->unkF744;
            if (veh->unk4 != 0) {
                veh->unk12DA = func_udyn_09010(veh);
            } else {
                veh->unk12DA = 0;
            }
            veh->unk12D0 = grp->unkF740;
            veh->unk12D8 = 0;
            veh->unk12CC = grp->unkF73C;
            veh->unk12D4 = 0;
            veh->unk12CE = grp->unkF73E;
            veh->unk12D6 = 0;
        }
    } else {
        func_udyn_10A88(grp, veh->unk12CC, veh->unk12D4);
        if (force != 0) {
            if (veh->unk4 == -1) {
                veh->unk12D2 = grp->unkF744;
                veh->unk12DA = func_udyn_10250(veh->group, veh->unk28, &veh->sphere, 1, veh);
            } else {
                veh->unk12D2 = grp->unkF744;
                if (veh->unk4 != 0) {
                    veh->unk12DA = func_udyn_09010(veh);
                } else {
                    veh->unk12DA = 0;
                }
            }
        }
    }
    func_udyn_10AEC(veh->group, veh->unk12D0, veh->unk12D8, veh->unk12D2, veh->unk12DA);
}

// Sister of func_udyn_079B8 (same `if (ok)` tests). pad1 and pad2 are unused named words: the
// ROM's frame is 8 bytes larger than the named locals need (d at 0x5C, t at 0x50, spills at 0x44).
s32 func_udyn_08ACC(DynVehicle *veh, IsctHit *hit) {
    u16 ok;
    s32 id;
    Vec3F d;
    Vec3F t;
    s32 pad1;
    s32 pad2;

    id = veh->shapes[0]->isct->unk0C;
    ok = func_udyn_0F78C(veh->group, &veh->unk146C, veh->unk28, hit, veh->unk12D2, veh->unk12DA, veh->unk12D0, veh->unk12D8, 0);
    if (veh->unk4 == -1) {
        if (!ok) {
            ok = D_udyn_B001CC->unk50(&veh->unk146C, 8, veh->unk28, id, hit);
        }
        if (D_udyn_B001CC->unk50(&veh->unk146C, 1, veh->unk28, id, hit) != 0) {
            if (hit->kind == 4 || (hit->kind == 1 && D_udyn_B001CC->unk84(id, hit->unk0C, 4) != 0)) {
                hit->kind = 4;
                veh->unk148C = 1.0f;
                D_udyn_B001C4->copy(&veh->unk149C, &hit->pos);
                func_udyn_04FE0(veh);
            } else {
                ok = 1;
            }
        }
    }
    if (ok) {
        ok = func_udyn_04F8C(veh, hit);
    }
    func_udyn_10AEC(veh->group, veh->unk12D0, veh->unk12D8, veh->unk12D2, veh->unk12DA);
    if (ok) {
        D_udyn_B001CC->unk94(hit, &veh->unk1478, id);
        if (veh->unk12B6 != 0) {
            D_udyn_B001C4->cross(&hit->normal, &veh->unk12C0, &hit->normal);
            D_udyn_B001C4->cross(&hit->normal, &hit->normal, &veh->unk12C0);
            D_udyn_B001C4->normal(&hit->normal, &hit->normal);
        }
        D_udyn_B001C4->sub(&d, &hit->pos, &veh->unk146C);
        D_udyn_B001C4->mul(&t, &hit->normal, 0.1f);
        D_udyn_B001C4->add(&t, &d, &t);
        D_udyn_B001C4->add((Vec3F *)veh->mtx.m[3], (Vec3F *)veh->mtx.m[3], &t);
        D_udyn_B001C4->add(&veh->unk146C, &veh->unk146C, &t);
        return 1;
    }
    return 0;
}

s32 func_udyn_08DC8(DynVehicle *veh) {
    Vec3F d;
    Vec3F dir;
    f32 a;
    f32 b;
    f32 c;
    f32 disc;
    f32 r;
    f32 t0;
    f32 t1;
    f32 t;

    D_udyn_B001C4->sub(&d, &veh->unk146C, &veh->sphere.c);
    r = veh->sphere.r - 0.1f;
    if (D_udyn_B001C4->length(&d) < r) {
        return 0;
    }
    D_udyn_B001C4->sub(&dir, &veh->unk146C, &veh->unk1478);
    D_udyn_B001C4->sub(&d, &veh->unk1478, &veh->sphere.c);
    a = D_udyn_B001C4->lengthSq(&dir);
    b = 2.0f * D_udyn_B001C4->dot(&dir, &d);
    c = D_udyn_B001C4->lengthSq(&d) - r * r;
    disc = D_udyn_B001D0->sqrtF(b * b - 4.0f * a * c);
    t1 = ((-b + disc) * 0.5f) / a;
    t0 = ((-b - disc) * 0.5f) / a;
    if (t0 < t1) {
        t = t1;
    } else {
        t = t0;
    }
    if (t > 1.0f || t < 0.0f) {
        *(s32 *)NULL = 0;
    }
    D_udyn_B001C4->mul(&d, &dir, t);
    D_udyn_B001C4->add(&veh->unk146C, &veh->unk1478, &d);
    D_udyn_B001C4->copy((Vec3F *)veh->mtx.m[3], &veh->unk146C);
    func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
    func_udyn_094CC(veh);
    return 1;
}

// sphere = &veh->sphere at the top (not inside the loop, where it is folded into the loads) keeps
// the address in $s3 and so leaves no saved register for the constant 120. The declaration order
// places ids, count and total at the ROM's homes; pad1 and pad2 are unused named words of the
// ROM's frame. total is a memory-resident accumulator that nothing reads (address-taken ghost).
u16 func_udyn_09010(DynVehicle *veh) {
    DynGroup *grp;
    DynVehicle *other;
    s32 *ids;
    s32 unk88;
    s32 unk84;
    s32 n;
    s32 count;
    s32 *dst;
    u16 start;
    DynSphere *sphere;
    u16 total;
    u16 i;
    u16 j;
    u16 k;
    s32 pad1;
    s32 pad2;

    sphere = &veh->sphere;
    grp = veh->group;
    start = grp->unkF744;
    for (i = 0; i < veh->unk4; i++) {
        if (grp->unkF744 == 30) {
            break;
        }
        other = veh->others[i];
        grp->unkBBB4[grp->unkF744] = other->unk28;
        grp->unkBCA4[grp->unkF744].veh = other;
        grp->unkBC68[grp->unkF744] = 3;
        grp->unkF744++;
    }
    count = grp->unkF744 - start;
    D_udyn_B001E4->unk28(0, 1, 1, 0);
    total = 0 + (s32)&total * 0;
    k = start - 1;
    for (j = 0; j < count; j++) {
        k++;
        D_udyn_B001D4->unk04(grp->unkBBB4[k], veh->others[j]->unk10);
        D_udyn_B001E4->unk30(&grp->unkBD1C[grp->unkF746], 120 - grp->unkF746);
        dst = &grp->unkF55C[grp->unkF746];
        n = D_udyn_B001D4->unk50(sphere->c.x, sphere->c.y, sphere->c.z, sphere->r, &ids, &unk84, &unk88);
        if (n != 0) {
            if (120 - grp->unkF746 < n) {
                n = 120 - grp->unkF746;
            }
            _uvMediaCopy(dst, ids, n * 4);
            total += n;
            grp->unkF746 += n;
            if (D_udyn_B00000 < grp->unkF746) {
                D_udyn_B00000 = grp->unkF746;
            }
        }
        grp->unkBC2C[k] = grp->unkF746;
    }
    D_udyn_B001E4->unk30(NULL, 0);
    D_udyn_B001E4->unk28(0, 1, 0, 0);
    D_udyn_B001D4->unk04(-1, -1);
    return count;
}

void func_udyn_09318(DynVehicle *veh, Mtx4F *m, Vec3F *a, Vec3F *b, Vec3F *arg4, f32 arg5) {
    if (veh->shapeCount != 0) {
        D_udyn_B001CC->unk80(D_udyn_B001C4->length(&veh->unk14BC));
        veh->unk12B4 = func_udyn_050EC(veh, m, a, b, arg4, arg5, 1);
        D_udyn_B001CC->unk80(-1.0f);
        switch (veh->unk12B4) {
            case 0:
                break;
            case 1:
                break;
            case 2:
                D_udyn_B001C0->copy(&veh->mtx, m);
                func_udyn_07C04(veh);
                D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
                D_udyn_B001C0->transpose(&veh->unk142C, &veh->unk13EC);
                D_udyn_B001C4->copy(&veh->unk14BC, a);
                D_udyn_B001C4->copy(&veh->unk14E0, b);
                func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
                func_udyn_094CC(veh);
                func_udyn_07C98(veh, m, a, b, arg4, 0);
                break;
        }
    }
    veh->unk151C = 0;
}

void func_udyn_094CC(DynVehicle *veh) {
    Mtx4F m;

    D_udyn_B001C0->copy(&m, &veh->mtx);
    D_udyn_B001C0->scale(&m, veh->unk1490.x, veh->unk1490.y, veh->unk1490.z);
    D_udyn_B001D4->unk24(veh->unk28, 0, &m);
}

void func_udyn_0954C(DynVehicle *veh, f32 alpha, f32 dt) {
    Vec3F t1;
    Vec3F vw;
    Vec3F t0;
    Vec3F vprev;

    veh->unk30 = alpha;
    D_udyn_B001C0->copy(&veh->unk13AC, &veh->mtx);
    D_udyn_B001C4->copy(&veh->unk14D4, &veh->unk14BC);
    D_udyn_B001C4->copy(&veh->unk14F8, &veh->unk14E0);
    D_udyn_B001C4->sub(&t0, &veh->unk14E0, &veh->unk14EC);
    D_udyn_B001C4->mul(&t0, &t0, alpha);
    D_udyn_B001C4->add(&veh->unk14E0, &t0, &veh->unk14EC);
    if (veh->unk154C == 0) {
        D_udyn_B001C4->sub(&t1, &veh->unk14BC, &veh->unk14C8);
        D_udyn_B001C4->mul(&t1, &t1, alpha);
        D_udyn_B001C4->add(&veh->unk14BC, &t1, &veh->unk14C8);
        D_udyn_B001C0->copy(&veh->mtx, &veh->prevMtx);
        D_udyn_B001C0->rotate(&veh->prevMtx, &vprev, &veh->unk14C8);
    } else {
        D_udyn_B001C0->rotate(&veh->prevMtx, &vprev, &veh->unk14C8);
        D_udyn_B001C0->rotate(&veh->mtx, &vw, &veh->unk14BC);
        D_udyn_B001C4->sub(&vw, &vw, &vprev);
        D_udyn_B001C4->mul(&vw, &vw, alpha);
        D_udyn_B001C4->add(&vw, &vw, &vprev);
        D_udyn_B001C0->copy(&veh->mtx, &veh->prevMtx);
    }
    func_udyn_0071C(veh->unk154C, &veh->mtx, &veh->unk142C, &veh->unk14BC, &vw, &veh->unk14E0, &vprev, &veh->unk14EC, dt);
    D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
    func_udyn_07C04(veh);
    func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
    func_udyn_094CC(veh);
}

f32 func_udyn_0981C(DynVehicle *veh, s32 id) {
    u16 i;
    DynGroup *grp;
    IsctHit hit;
    Mtx4F *mtx;
    Mtx4F inv;
    f32 best;

    best = 1.1f;
    grp = veh->group;
    mtx = &veh->mtx;
    D_udyn_B001C0->invertTR(&inv, mtx);
    if (veh->unk14B8 != 0 && veh->unk12D6 != 0) {
        for (i = 0; i < veh->unk12D6; i++) {
            if (D_udyn_B001CC->unkC4(veh->unk14B8, &grp->contacts[veh->unk12CE + i], mtx, &inv, &veh->deltaMtx, &hit) != 0) {
                func_udyn_09960(veh, id, &best, &hit);
            }
        }
    }
    return best;
}

s32 func_udyn_09960(DynVehicle *veh, s32 id, f32 *best, IsctHit *hit) {
    void (*cb)(DynEvent *, void *);
    DynEvent ev;
    s32 ret = 0;

    if (hit->t < *best && hit->t > 0.0f) {
        cb = veh->shapes[0]->callbacks[3];
        if (cb != NULL) {
            ev.unkA = 1;
            ev.unk0 = hit;
            ev.unk4 = -1;
            ev.unk8 = 0;
            cb(&ev, veh->shapes[0]->args[3]);
            if (ev.unkA == 0) {
                return -1;
            }
        }
        *best = hit->t;
        D_udyn_B001CC->unk9C(id, hit);
        return 1;
    }
    return ret;
}

u16 func_udyn_09A40(DynVehicle *veh) {
    return veh->unk12D6;
}

DynContact *func_udyn_09A48(DynVehicle *veh) {
    DynGroup *grp = veh->group;

    return &grp->contacts[veh->unk12CE];
}

void func_udyn_09A68(void) {
    D_udyn_B00110 = 0;
    D_udyn_B00112 = 0;
}

DynShape *func_udyn_09A7C(void) {
    DynShape *shape;

    shape = _uvMemAllocAlign8(sizeof(DynShape));
    uvMemSet(shape, 0, sizeof(DynShape));
    D_udyn_B000C0[D_udyn_B00110] = shape;
    shape->id = D_udyn_B00110;
    D_udyn_B00110++;
    func_udyn_09E18(shape, 0, 1.0f);
    return shape;
}

void func_udyn_09AF0(DynShape *shape) {
    u16 i;
    u16 j;

    func_udyn_09E18(shape, 0, 0.0f);
    for (i = 0; i < D_udyn_B00110; i++) {
        if (shape == D_udyn_B000C0[i]) {
            break;
        }
    }
    if (i != D_udyn_B00110) {
        D_udyn_B00110--;
        for (j = i; j < D_udyn_B00110; j++) {
            D_udyn_B000C0[j] = D_udyn_B000C0[j + 1];
            D_udyn_B000C0[j]->id = j;
        }
    }
}

void func_udyn_09BC0(DynShape *shape) {
    shape->unk23C = 1;
}

DynVehicle *func_udyn_09BCC(DynShape *shape) {
    return shape->owner;
}

void func_udyn_09BD4(DynShape *shape) {
    DynShapeSphere *sp;
    Vec3F *dir;

    func_udyn_09CE4(shape);
    D_udyn_B001CC->unk20(shape->isct, 3, &shape->owner->mtx);
    if (shape->isct->shape->type == 1) {
        sp = &shape->u.sphere;
        D_udyn_B001C4->sub(&sp->dir, &sp->center, &shape->isct->shape->u.sphere.world);
        dir = &sp->dir;
        sp->dist = D_udyn_B001C4->length(dir);
        if (sp->dist > 0.00001f) {
            D_udyn_B001C4->mul(dir, dir, 1.0f / sp->dist);
        }
    }
    if (shape->callbacks[0] != NULL) {
        shape->callbacks[0](shape, shape->args[0]);
    }
}

void func_udyn_09CE4(DynShape *shape) {
    u16 i;
    IsctShape *ishape = shape->isct->shape;
    IsctSegList *segs;

    switch (ishape->type) {
        case 0:
            segs = &ishape->u.segs;
            for (i = 0; i < segs->count; i++) {
                D_udyn_B001C4->copy(&shape->u.segs[i * 2], &segs->xf[i].p0);
                D_udyn_B001C4->copy(&shape->u.segs[i * 2 + 1], &segs->xf[i].p1);
            }
            break;
        case 1:
            D_udyn_B001C4->copy(&shape->u.sphere.center, &ishape->u.sphere.world);
            break;
    }
}

// v is converted once at the top of the case: the optimiser moves the conversion into both arms
// and colours its range after the loop ranges ($t1). The loops test the global count directly.
void func_udyn_09E18(DynShape *shape, s32 which, f32 value) {
    u16 v;
    u16 i;
    u16 j;

    if (shape != NULL) {
        switch (which) {
            case 0:
                v = value;
                if (shape->active == 0 && v == 1) {
                    D_udyn_B000E8[D_udyn_B00112] = shape;
                    D_udyn_B00112++;
                } else if (shape->active == 1 && v == 0) {
                    for (i = 0; i < D_udyn_B00112; i++) {
                        if (shape == D_udyn_B000E8[i]) {
                            break;
                        }
                    }
                    if (i < D_udyn_B00112) {
                        for (j = i; j < D_udyn_B00112 - 1; j++) {
                            D_udyn_B000E8[j] = D_udyn_B000E8[j + 1];
                        }
                        D_udyn_B00112--;
                    }
                }
                shape->active = v;
                break;
            case 1:
                shape->unk14 = value;
                break;
            case 2:
                shape->unk18 = value;
                break;
        }
    }
}

f32 func_udyn_0A05C(DynShape *shape, s32 which) {
    if (shape == NULL) {
        return -1.0f;
    }
    switch (which) {
        case 0:
            return shape->active;
        case 1:
            return shape->unk14;
        case 2:
            return shape->unk18;
        default:
            return -1.0f;
    }
}

void func_udyn_0A0D8(DynShape *shape, IsctObj *isct) {
    DynVehicle *veh;

    if (shape->isct != NULL && isct == shape->isct) {
        return;
    }
    shape->isct = isct;
    if (isct != NULL) {
        shape->unk10 = D_udyn_B001CC->unk34(isct);
        veh = shape->owner;
        if (veh != NULL && veh->unk24 == 0) {
            D_udyn_B001CC->unk38(isct, veh->unk28);
        }
    } else {
        shape->unk10 = 0;
    }
}

IsctObj *func_udyn_0A180(DynShape *shape) {
    return shape->isct;
}

// Fills one contact record. The addresses are written inline: the ROM's words below `hit` are the
// optimiser's spill slots for those address expressions, not named locals. `pad0` and `pad1` are
// unused frame words of the original (round 8).
void func_udyn_0A188(DynHitRef *ref, u16 flag, f32 alpha) {
    s32 pad0;
    Vec3F rel;
    Vec3F orel;
    Vec3F pos;
    Vec3F opos;
    Vec3F vel;
    Vec3F ovel;
    Vec3F angVel;
    Vec3F prevVel;
    DynShape *shape;
    IsctShape *ishape;
    DynBody *body;
    DynVehicle *veh;
    Vec3F *vpos;
    Vec3F *ocenter;
    Vec3F *pt;
    Vec3F *vvel;
    Vec3F *vang;
    Vec3F *vk2;
    Vec3F *vcenter;
    Vec3F *ovelp;
    Vec3F *oangp;
    Vec3F *ok2;
    Vec3F *vk1;
    Vec3F *ok1;
    f32 s;
    Mtx4F m1;
    Mtx4F m2;
    Mtx4F *vmtx;
    Mtx4F *vinv;
    Mtx4F *oinv;
    Mtx4F *omtx;
    IsctHit *hit;
    s32 pad1;

    hit = ref->hit;
    shape = ref->shape;
    veh = shape->owner;
    vcenter = &veh->unk152C;
    vpos = &veh->unk146C;
    vvel = &veh->unk14BC;
    vang = &veh->unk14E0;
    vmtx = &veh->mtx;
    vinv = &veh->unk142C;
    vk1 = &veh->unk1520;
    vk2 = &veh->unk1538;
    if (veh->unk12B6 != 0) {
        s = D_udyn_B001C4->dot(&hit->normal, &veh->unk12C0);
        if ((hit->normal.z < veh->unk12C0.z && s < veh->unk12B8) || (veh->unk12C0.z <= hit->normal.z && s < veh->unk12BC)) {
            D_udyn_B001C4->cross(&hit->normal, &veh->unk12C0, &hit->normal);
            D_udyn_B001C4->cross(&hit->normal, &hit->normal, &veh->unk12C0);
            D_udyn_B001C4->normal(&hit->normal, &hit->normal);
        }
    }
    ishape = shape->isct->shape;
    switch (ishape->type) {
    case 0:
        pt = &hit->pos;
        break;
    case 1:
        D_udyn_B001C4->mul(&pos, &hit->normal, -ishape->u.sphere.radius);
        D_udyn_B001C4->add(&pos, &pos, &ishape->u.sphere.world);
        pt = &pos;
        break;
    }
    switch (ref->type) {
    case 2:
        body = ref->target;
        if (alpha == 1.0f) {
            ocenter = &body->unk118;
            omtx = &body->mtx;
            oinv = &body->unkD8;
            ovelp = &body->localVel;
            oangp = &body->angVel;
        } else if (alpha == 0.0f) {
            ocenter = &body->unk124;
            omtx = &body->prevMtx;
            D_udyn_B001C0->transpose(&m2, &body->prevMtx);
            oinv = &m2;
            ovelp = &body->prevLocalVel;
            oangp = &body->prevAngVel;
        } else {
            D_udyn_B001C4->sub(&vel, &body->localVel, &body->prevLocalVel);
            D_udyn_B001C4->mul(&vel, &vel, alpha);
            D_udyn_B001C4->add(&vel, &vel, &body->prevLocalVel);
            D_udyn_B001C4->sub(&angVel, &body->angVel, &body->prevAngVel);
            D_udyn_B001C4->mul(&angVel, &angVel, alpha);
            D_udyn_B001C4->add(&angVel, &angVel, &body->prevAngVel);
            D_udyn_B001C0->copy(&m1, &body->prevMtx);
            D_udyn_B001C0->rotate(&veh->prevMtx, &prevVel, &body->prevLocalVel);
            func_udyn_0071C(0, &m1, &m2, &vel, &ovel, &angVel, &prevVel, &body->prevAngVel, *D_udyn_B00008 * alpha);
            if (body->unk134 != 0.0f) {
                D_udyn_B001C0->localToWorld(&m1, &opos, &body->unk194);
            } else {
                D_udyn_B001C4->copy(&opos, (Vec3F *)m1.m[3]);
            }
            ocenter = &opos;
            omtx = &m1;
            oinv = &m2;
            ovelp = &vel;
            oangp = &angVel;
        }
        break;
    case 3:
        veh = ref->target;
        ocenter = &veh->unk146C;
        omtx = &veh->mtx;
        oinv = &veh->unk142C;
        ovelp = &veh->unk14BC;
        oangp = &veh->unk14E0;
        ok2 = &veh->unk1538;
        ok1 = &veh->unk1520;
        break;
    case 1:
        if (hit->kind == 1 && D_udyn_B001CC->unk5C(&ref->unk44, shape->isct->unk0C, hit->unk0C, pt) == 4) {
            hit->kind = 4;
        }
        break;
    }
    D_udyn_B001C4->copy(&ref->unk2C, &hit->normal);
    D_udyn_B001C0->rotate(vinv, &ref->unk68, &ref->unk2C);
    if (flag) {
        ref->unk50.x = pt->x - vpos->x;
        ref->unk50.y = pt->y - vpos->y;
        ref->unk50.z = pt->z - vpos->z;
        D_udyn_B001C0->rotate(vinv, &ref->unk50, &ref->unk50);
    } else {
        if (ref->end) {
            D_udyn_B001C4->copy(&ref->unk50, &ref->shape->isct->shape->u.segs.src[ref->seg]->p1);
        } else {
            D_udyn_B001C4->copy(&ref->unk50, &ref->shape->isct->shape->u.segs.src[ref->seg]->p0);
        }
        D_udyn_B001C4->sub(&ref->unk50, &ref->unk50, vcenter);
        D_udyn_B001C0->localToWorld(&veh->mtx, &hit->pos, &ref->unk50);
    }
    D_udyn_B001C4->cross(&ref->unk5C, vang, &ref->unk50);
    D_udyn_B001C4->add(&ref->unk5C, &ref->unk5C, vvel);
    D_udyn_B001C0->rotate(vmtx, &rel, &ref->unk5C);
    ref->unk20 = D_udyn_B001C4->dot(&ref->unk5C, &ref->unk68);
    if (ref->type != 1) {
        D_udyn_B001C0->rotate(oinv, &ref->unkF8, &hit->normal);
        if (!flag) {
            D_udyn_B001C0->localToWorld(vmtx, pt, &ref->unk50);
        }
        D_udyn_B001C4->sub(&ref->unkE0, pt, ocenter);
        D_udyn_B001C0->rotate(oinv, &ref->unkE0, &ref->unkE0);
        D_udyn_B001C4->cross(&ref->unkEC, oangp, &ref->unkE0);
        D_udyn_B001C4->add(&ref->unkEC, &ref->unkEC, ovelp);
        D_udyn_B001C0->rotate(omtx, &orel, &ref->unkEC);
        D_udyn_B001C4->sub(&rel, &rel, &orel);
        ref->unk20 -= D_udyn_B001C4->dot(&ref->unkEC, &ref->unkF8);
    }
    D_udyn_B001C4->cross(&ref->unk38, &rel, &hit->normal);
    D_udyn_B001C4->cross(&ref->unk38, &hit->normal, &ref->unk38);
    D_udyn_B001C4->normal(&ref->unk38, &ref->unk38);
    ref->unk28 = D_udyn_B001C4->dot(&rel, &ref->unk38);
    D_udyn_B001C0->rotate(vinv, &ref->unk80, &ref->unk38);
    D_udyn_B001C4->cross(&ref->unk74, &ref->unk50, &ref->unk68);
    D_udyn_B001C4->cross(&ref->unk8C, &ref->unk50, &ref->unk80);
    if (ref->type != 1) {
        D_udyn_B001C0->rotate(oinv, &ref->unk110, &ref->unk38);
        D_udyn_B001C4->cross(&ref->unk104, &ref->unkE0, &ref->unkF8);
        D_udyn_B001C4->cross(&ref->unk11C, &ref->unkE0, &ref->unk110);
    }
    ref->unk18 = shape->unk18;
    if (flag) {
        ref->unk14 = shape->unk14;
        if (ref->unk20 <= 0.0f) {
            func_udyn_0AFD8(shape, ref);
        }
        if (ref->unk20 > -1.5f) {
            ref->unk14 *= ref->unk20 / -1.5f;
        }
    } else {
        func_udyn_0AFD8(shape, ref);
        ref->unk14 = 0.0f;
        ref->unk18 = 0.0f;
    }
    if (ref->type == 3 && ref->unk20 <= 0.0f) {
        func_udyn_0500C(ref->target, ref);
    }
    if (ref->unk28 >= 0.001f) {
        s = ref->unk18;
    } else if (ref->unk28 > 0.0001f) {
        s = (ref->unk18 * (ref->unk28 - 0.0001f)) / (0.001f - 0.0001f);
    } else {
        s = 0.0f;
    }
    ref->unkB0.x = ref->unk80.x * vk1->x;
    ref->unkB0.y = ref->unk80.y * vk1->y;
    ref->unkB0.z = ref->unk80.z * vk1->z;
    ref->unkA4.x = ref->unk68.x * vk1->x;
    ref->unkA4.y = ref->unk68.y * vk1->y;
    ref->unkA4.z = ref->unk68.z * vk1->z;
    D_udyn_B001C4->mul(&ref->unk98, &ref->unkB0, s);
    D_udyn_B001C4->sub(&ref->unk98, &ref->unkA4, &ref->unk98);
    ref->unkD4.x = ref->unk8C.x * vk2->x;
    ref->unkD4.y = ref->unk8C.y * vk2->y;
    ref->unkD4.z = ref->unk8C.z * vk2->z;
    ref->unkC8.x = ref->unk74.x * vk2->x;
    ref->unkC8.y = ref->unk74.y * vk2->y;
    ref->unkC8.z = ref->unk74.z * vk2->z;
    D_udyn_B001C4->mul(&ref->unkBC, &ref->unkD4, s);
    D_udyn_B001C4->sub(&ref->unkBC, &ref->unkC8, &ref->unkBC);
    if (ref->type == 3 && flag) {
        ref->unk140.x = ref->unk110.x * ok1->x;
        ref->unk140.y = ref->unk110.y * ok1->y;
        ref->unk140.z = ref->unk110.z * ok1->z;
        ref->unk134.x = ref->unkF8.x * ok1->x;
        ref->unk134.y = ref->unkF8.y * ok1->y;
        ref->unk134.z = ref->unkF8.z * ok1->z;
        D_udyn_B001C4->mul(&ref->unk128, &ref->unk140, s);
        D_udyn_B001C4->sub(&ref->unk128, &ref->unk134, &ref->unk128);
        ref->unk164.x = ref->unk11C.x * ok2->x;
        ref->unk164.y = ref->unk11C.y * ok2->y;
        ref->unk164.z = ref->unk11C.z * ok2->z;
        ref->unk158.x = ref->unk104.x * ok2->x;
        ref->unk158.y = ref->unk104.y * ok2->y;
        ref->unk158.z = ref->unk104.z * ok2->z;
        D_udyn_B001C4->mul(&ref->unk14C, &ref->unk164, s);
        D_udyn_B001C4->sub(&ref->unk14C, &ref->unk158, &ref->unk14C);
    } else if (ref->type == 2 || !flag) {
        ref->unk128.x = 0.0f;
        ref->unk134.x = 0.0f;
        ref->unk140.x = 0.0f;
        ref->unk128.y = 0.0f;
        ref->unk134.y = 0.0f;
        ref->unk140.y = 0.0f;
        ref->unk128.z = 0.0f;
        ref->unk134.z = 0.0f;
        ref->unk140.z = 0.0f;
        ref->unk14C.x = 0.0f;
        ref->unk158.x = 0.0f;
        ref->unk164.x = 0.0f;
        ref->unk14C.y = 0.0f;
        ref->unk158.y = 0.0f;
        ref->unk164.y = 0.0f;
        ref->unk14C.z = 0.0f;
        ref->unk158.z = 0.0f;
        ref->unk164.z = 0.0f;
    }
}

void func_udyn_0AFAC(DynShape *shape) {
    if (shape->callbacks[1] != NULL) {
        shape->callbacks[1](shape, shape->args[1]);
    }
}

void func_udyn_0AFD8(DynShape *shape, void *arg1) {
    if (shape->callbacks[2] != NULL) {
        shape->callbacks[2](arg1, shape->args[2], shape);
    }
}

void func_udyn_0B00C(DynShape *shape, u16 i) {
    void (*cb)(DynHit *, void *, DynShape *, u16) = shape->callbacks[5];
    DynHit hit;

    if (cb != NULL) {
        hit.unk0 = shape->isct->unkEE0[i];
        hit.unk4 = shape->isct->unkF08[i];
        cb(&hit, shape->args[5], shape, i);
    }
}

void func_udyn_0B070(DynShape *shape, s32 i, void (*callback)(), void *arg) {
    if (shape != NULL) {
        shape->callbacks[i] = callback;
        shape->args[i] = arg;
    }
}

// Sweeps one segment end of a shape (end selects p0 or p1) against the group's objects and static
// entries; returns the best hit fraction. Matched (round 13): `sv` is assigned once at the top, so
// the optimiser substitutes the full address `&shape->u.segs[seg * 2 + end]` into every use and
// keeps it in one register for both loops (loads at offsets 0, 4 and 8); the interpolations add
// `sv->x` first; the member reads are in the order dobj, grp, x, count, c, d, id with `k = x`
// after them (the stores of c and k land after the loads, as in the ROM); `x` is a u16 that fills
// the half word next to `c`; the starting index is an if/else (a conditional expression swaps two
// instructions the assembler moves into the test block).
f32 func_udyn_0B08C(DynShape *shape, s32 seg, IsctHit *hit, u16 end) {
    DynGroup *grp;
    IsctSegXf *xf;
    u16 k;
    u16 i;
    u16 c;
    u16 x;
    s32 n;
    u16 d;
    s32 flags;
    Vec3F q;
    Vec3F p;
    IsctHit hit2;
    u16 count;
    u16 start;
    u16 j;
    s32 dobj;
    s32 id;
    s32 v;
    f32 best;
    Vec3F *sv;

    best = 1.1f;
    sv = &shape->u.segs[seg * 2 + end];
    xf = &shape->isct->shape->u.segs.xf[seg];
    flags = shape->isct->shape->u.segs.src[seg]->flags + (s32)&flags * 0;
    if (end) {
        D_udyn_B001C4->copy(&p, &xf->p1);
    } else {
        D_udyn_B001C4->copy(&p, &xf->p0);
    }
    dobj = shape->owner->unk28;
    grp = shape->owner->group;
    x = shape->owner->unk12D2;
    count = shape->owner->unk12DA;
    c = shape->owner->unk12D0;
    d = shape->owner->unk12D8;
    id = shape->isct->unk0C;
    k = x;
    if (x == 0) {
        v = 0;
    } else {
        v = grp->unkBC2C[x - 1];
    }
    start = v;
    for (i = 0; i < count; i++) {
        switch (grp->unkBC68[k]) {
            case 3:
                D_udyn_B001C0->localToWorld(&grp->unkBCA4[k].veh->deltaMtx, &q, &shape->u.segs[seg * 2 + end]);
                break;
            case 2:
                D_udyn_B001C0->localToWorld(&((DynBody *)grp->unkBCA4[k].veh)->deltaMtx, &q, &shape->u.segs[seg * 2 + end]);
                break;
            case 0:
            case 1:
                break;
        }
        if (p.x != q.x || p.y != q.y || p.z != q.z) {
            D_udyn_B001CC->unk44(1, start, grp->unkBC2C[k], grp->unkBD1C, grp->unkF55C);
            if (D_udyn_B001CC->unk50(&p, 2, dobj, id, &hit2) != 0 && func_udyn_0B75C(shape, (s32)hit, &best, &hit2, seg, end) == 1) {
                hit->pos.x = sv->x + (p.x - sv->x) * hit->t;
                hit->pos.y = sv->y + (p.y - sv->y) * hit->t;
                hit->pos.z = sv->z + (p.z - sv->z) * hit->t;
                hit->flags |= 0x20;
            }
            start = grp->unkBC2C[k];
            k++;
        }
    }
    do {} while (0);
    k = c;
    v = (c == 0) ? 0 : grp->unk72A8[c - 1];
    start = v;
    for (i = 0; i <= d; i++) {
        D_udyn_B001C4->copy(&q, sv);
        if (p.x != q.x || p.y != q.y || p.z != q.z) {
            if (i < d) {
                D_udyn_B001CC->unk44(1, start, grp->unk72A8[k], grp->unk730C, grp->unkB95C);
                n = D_udyn_B001CC->unk50(&p, 2, dobj, id, &hit2);
                D_udyn_B001CC->unk4C((s32)shape->isct, 2);
                if (n != 0) {
                    switch (func_udyn_0B75C(shape, (s32)hit, &best, &hit2, seg, end)) {
                        case 1:
                            hit->pos.x = sv->x + (p.x - sv->x) * hit->t;
                            hit->pos.y = sv->y + (p.y - sv->y) * hit->t;
                            hit->pos.z = sv->z + (p.z - sv->z) * hit->t;
                            break;
                        case -1:
                            for (j = start; j < grp->unk72A8[k]; j++) {
                                grp->unkB95C[j] = -1;
                            }
                            break;
                        case 0:
                            break;
                    }
                }
                start = grp->unk72A8[k];
                k++;
            } else {
                n = D_udyn_B001CC->unk50(&p, 8, dobj, id, &hit2);
                D_udyn_B001CC->unk4C((s32)shape->isct, 8);
                if (n != 0) {
                    func_udyn_0B75C(shape, (s32)hit, &best, &hit2, seg, end);
                }
                if (D_udyn_B001CC->unk50(&p, 1, dobj, id, &hit2) != 0) {
                    func_udyn_0B75C(shape, (s32)hit, &best, &hit2, seg, end);
                }
            }
        }
    }
    return best;
}

s32 func_udyn_0B75C(DynShape *shape, s32 id, f32 *best, IsctHit *hit, s32 arg4, u16 arg5) {
    void (*cb)(DynEvent *, void *);
    DynEvent ev;
    s32 ret = 0;

    if (hit->t < *best && hit->t > 0.0f) {
        if (arg4 >= 0) {
            cb = shape->callbacks[3];
            if (cb != NULL) {
                ev.unkA = 1;
                ev.unk0 = hit;
                ev.unk4 = arg4;
                ev.unk8 = arg5;
                cb(&ev, shape->args[3]);
                if (ev.unkA == 0) {
                    return -1;
                }
            }
        }
        *best = hit->t;
        D_udyn_B001CC->unk9C(id, hit);
        return 1;
    }
    return ret;
}

// The ROM keeps shape, i, hit and end in their parameter homes (re-read at each use) and keeps
// the dead store `result = 0`: all five are address-taken (folding ghosts on the result line).
// xf is named and computed before the branch, so the segment's base address is shared by both
// arms (p1 = xf + 0xC).
s32 func_udyn_0B838(DynShape *shape, s32 i, IsctHit *hit, f32 *out, u16 end, Vec3F *dir, f32 len) {
    s32 result;
    Vec3F prev;
    Vec3F cur;
    IsctSegXf *xf;
    Vec3F d;
    Vec3F *p;
    s32 dobj;
    s32 id;
    f32 two;

    xf = &shape->isct->shape->u.segs.xf[i];
    if (end != 0) {
        p = &xf->p1;
    } else {
        p = &xf->p0;
    }
    id = shape->isct->unk0C;
    dobj = shape->owner->unk28;
    D_udyn_B001C4->copy(&cur, p);
    D_udyn_B001C4->copy(&prev, &shape->u.segs[i * 2 + end]);
    if (D_udyn_B001CC->unkA8(&cur, shape->isct->flags, id, dobj, hit) != 0) {
        D_udyn_B001C4->sub(&d, &cur, &prev);
        *out = D_udyn_B001C4->dot(&d, &hit->normal) * (1.0f - hit->t);
        return 1;
    }
    two = len * 2.0f;
    D_udyn_B001C4->copy(&prev, p);
    D_udyn_B001C4->mul(&d, dir, -two);
    D_udyn_B001C4->add(&cur, p, &d);
    result = 0 + (s32)&shape * 0 + (s32)&hit * 0 + (s32)&result * 0 + (s32)&i * 0 + (s32)&end * 0;
    if (D_udyn_B001CC->unkA8(&cur, shape->isct->flags, id, dobj, hit) != 0) {
        *out = hit->t * two;
        if (*out < len + 0.00001f) {
            return 1;
        }
        return 0;
    }
    return 0;
}

void func_udyn_0BAA0(void) {
    D_udyn_B00008 = func_udyn_00710();
    D_udyn_B00168 = 0;
    D_udyn_B0016A = 0;
}

DynGroup *func_udyn_0BAD4(void) {
    DynGroup *grp;

    grp = _uvMemAllocAlign8(sizeof(DynGroup));
    uvMemSet(grp, 0, sizeof(DynGroup));
    D_udyn_B00118[D_udyn_B00168] = grp;
    grp->id = D_udyn_B00168;
    D_udyn_B00168++;
    func_udyn_0BD14(grp, 0, 0.0f);
    func_udyn_0BD14(grp, 1, 0.0f);
    return grp;
}

void func_udyn_0BB5C(DynGroup *grp) {
    u16 i;
    u16 j;

    func_udyn_0BD14(grp, 0, 0.0f);
    for (i = 0; i < D_udyn_B00168; i++) {
        if (grp == D_udyn_B00118[i]) {
            break;
        }
    }
    if (i != D_udyn_B00168) {
        _uvMemFree(grp);
        D_udyn_B00168--;
        for (j = i; j < D_udyn_B00168; j++) {
            D_udyn_B00118[j] = D_udyn_B00118[j + 1];
            D_udyn_B00118[j]->id = j;
        }
    }
}

void func_udyn_0BC48(DynGroup *grp) {
    u16 i;

    grp->unkF79C = 0;
    grp->b = _uvMemAllocAlign8(0x50);
    grp->A = _uvMemAllocAlign8(0x50);
    for (i = 0; i < 20; i++) {
        grp->A[i] = _uvMemAllocAlign8(0x50);
        uvMemSet(grp->A[i], 0, 0x50);
    }
    grp->unkF7A0 = 1;
}

void func_udyn_0BCE4(DynGroup *grp) {
    func_udyn_0C2C4(grp);
    func_udyn_0C570(grp);
    func_udyn_0C3B8(grp);
}

// Same shape as func_udyn_09E18 (group list instead of shape list).
void func_udyn_0BD14(DynGroup *grp, s32 which, f32 value) {
    u16 v;
    u16 i;
    u16 j;

    if (grp != NULL) {
        switch (which) {
            case 0:
                v = value;
                if (grp->unk4 == 0 && v == 1) {
                    D_udyn_B00140[D_udyn_B0016A] = grp;
                    D_udyn_B0016A++;
                } else if (grp->unk4 == 1 && v == 0) {
                    for (i = 0; i < D_udyn_B0016A; i++) {
                        if (grp == D_udyn_B00140[i]) {
                            break;
                        }
                    }
                    if (i < D_udyn_B0016A) {
                        for (j = i; j < D_udyn_B0016A - 1; j++) {
                            D_udyn_B00140[j] = D_udyn_B00140[j + 1];
                        }
                        D_udyn_B0016A--;
                    }
                }
                grp->unk4 = v;
                break;
            case 1:
                if (grp->unkF7A0 == 0) {
                    grp->unkF79E = value;
                }
                break;
        }
    }
}

f32 func_udyn_0BFD8(DynGroup *grp, s32 which) {
    if (grp == NULL) {
        return -1.0f;
    }
    switch (which) {
        case 0:
            return grp->unk4;
        case 1:
            return grp->unkF79E;
        default:
            return -1.0f;
    }
}

void func_udyn_0C064(DynGroup *grp, DynVehicle *veh) {
    s32 i;
    s32 pos;

    pos = grp->vehicleCount;
    for (i = 0; i < grp->vehicleCount; i++) {
        if (veh == grp->vehicles[i]) {
            return;
        }
        if (pos == grp->vehicleCount && grp->vehicles[i]->unk4 != -1) {
            pos = i;
        }
    }
    for (i = grp->vehicleCount - 1; i >= pos; i--) {
        grp->vehicles[i + 1] = grp->vehicles[i];
    }
    grp->vehicles[pos] = veh;
    grp->vehicleCount++;
}

void func_udyn_0C100(DynGroup *grp, DynVehicle *veh) {
    u16 i;
    s32 idx = -1;

    for (i = 0; i < grp->vehicleCount; i++) {
        if (veh == grp->vehicles[i]) {
            idx = i;
            break;
        }
    }
    if (idx != -1) {
        for (i = idx; i < grp->vehicleCount - 1; i++) {
            grp->vehicles[i] = grp->vehicles[i + 1];
        }
        grp->vehicleCount--;
    }
}

void func_udyn_0C1A0(DynGroup *grp, DynBody *body) {
    u16 i;

    for (i = 0; i < grp->bodyCount; i++) {
        if (body == grp->bodies[i]) {
            return;
        }
    }
    if (grp->bodyCount != 20) {
        grp->bodies[grp->bodyCount] = body;
        grp->bodyCount++;
    }
}

void func_udyn_0C20C(DynGroup *grp, DynBody *body) {
    u16 i;
    s32 idx = -1;

    for (i = 0; i < grp->bodyCount; i++) {
        if (body == grp->bodies[i]) {
            idx = i;
            break;
        }
    }
    if (idx != -1) {
        for (i = idx; i < grp->bodyCount - 1; i++) {
            grp->bodies[i] = grp->bodies[i + 1];
        }
        grp->bodyCount--;
    }
}

void func_udyn_0C2C4(DynGroup *grp) {
    u16 i;
    DynVehicle *veh;
    DynBody *body;

    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
        func_udyn_094CC(veh);
    }
    for (i = 0; i < grp->bodyCount; i++) {
        body = grp->bodies[i];
        func_udyn_009BC(&body->deltaMtx, &body->mtx, &body->prevMtx);
        func_udyn_118D0(body, *D_udyn_B00008);
    }
}

void func_udyn_0C3B8(DynGroup *grp) {
    u16 i;

    for (i = 0; i < grp->vehicleCount; i++) {
        func_udyn_04DE0(grp->vehicles[i]);
    }
    for (i = 0; i < grp->bodyCount; i++) {
        func_udyn_11954(grp->bodies[i]);
    }
}

void func_udyn_0C464(DynGroup *grp) {
    u16 i;
    DynVehicle *veh;
    DynBody *body;

    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        veh->unk14B4 = veh->unk14B0;
        veh->unk14B0 = veh->unk14AC;
        if (veh->unk14B4 < veh->unk14AC) {
            veh->unk14B4 = veh->unk14AC;
        }
        func_udyn_034C8(&veh->sphere, (Vec3F *)veh->prevMtx.m[3], (Vec3F *)veh->mtx.m[3], veh->unk14B4);
        if (veh->unk4 != -1) {
            veh->unk4 = 0;
        }
    }
    for (i = 0; i < grp->bodyCount; i++) {
        body = grp->bodies[i];
        func_udyn_034C8(&body->sphere, (Vec3F *)body->prevMtx.m[3], (Vec3F *)body->mtx.m[3], body->unk138);
    }
}

/* Matching IDO 5.3: zero-product references control live-range splitting;
 * unsigned wheel indices share the stride constant. Keep the
 * source shape when simplifying. */
void func_udyn_0C570(DynGroup *grp) {
    u16 j;
    u16 i;
    u16 k;
    u16 e;
    s32 s;
    u16 endv;
    u16 n;
    u16 cnt;
    u16 m;
    u16 r;
    u16 again;
    u16 flags[20];
    DynVehicle *veh;
    DynShape *shape;
    f32 d;
    IsctHit *hit;
    IsctHit hit2;
    s32 md;
    DynHitRef *list[20];
    s32 e0;
    s32 total;
    s32 nbest;
    s32 id;
    f32 t;
    f32 dt;
    f32 x;
    u16 neg;
    f32 alpha;
    DynHitRef *c;
    f32 A[20][20];
    f32 b[20];
    DynVehicle *best[10];
    Vec3F vels[10];
    Vec3F v438;
    Vec3F a3c0[10];
    Vec3F a348[10];
    Mtx4F mats[10];
    IsctObj *isct;
    DynHitRef *w;
    DynSphere sphere;

    func_udyn_0C464(grp);
    total = 0;
    grp->unkF73C = 0;
    grp->unkF73E = 0;
    grp->unkF740 = 0;
    grp->unkF742 = 0;
    grp->unkF744 = 0;
    grp->unkF746 = 0;
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        veh->unk1274 = 0;
        veh->unk12B4 = 0;
        if (veh->shapeCount != 0) {
            veh->unk30 = 1.0f;
            veh->unk34 = 0;
            veh->unk1548 = 0;
            if (veh->unk4 == -1) {
                id = veh->shapes[0]->isct->unk0C;
                veh->unk12D2 = grp->unkF744;
                veh->unk12DA = func_udyn_10250(grp, veh->unk28, &veh->sphere, 0, veh);
                veh->unk12D0 = grp->unkF740;
                veh->unk12D8 = func_udyn_0FC88(grp, (Vec3F *)veh->prevMtx.m[3], (Vec3F *)veh->mtx.m[3], veh->unk28, veh->unk14B4, &veh->sphere);
                veh->unk12CC = grp->unkF73C;
                veh->unk12CE = grp->unkF73E;
                veh->unk12D4 = func_udyn_107FC(grp, id, &veh->sphere);
                veh->unk12D6 = grp->unkF73E - veh->unk12CE;
            } else {
                veh->unk12D2 = grp->unkF744;
                if (veh->unk4 != 0) {
                    veh->unk12DA = func_udyn_09010(veh);
                } else {
                    veh->unk12DA = 0;
                }
                veh->unk12D0 = grp->unkF740;
                veh->unk12D8 = 0;
                veh->unk12CC = grp->unkF73C;
                veh->unk12D4 = 0;
                veh->unk12CE = grp->unkF73E;
                veh->unk12D6 = 0;
            }
            func_udyn_10AEC(veh->group, veh->unk12D0, veh->unk12D8, veh->unk12D2, veh->unk12DA);
            func_udyn_04F08(veh);
            D_udyn_B001CC->unk80(D_udyn_B001C4->length(&veh->unk14BC));
            for (j = 0; j < veh->shapeCount; j++) {
                shape = veh->shapes[j];
                shape->isct->unkF12 = 0;
                func_udyn_09BD4(shape);
                if (shape->active == 1 && veh->unk4 != 0) {
                    for (s = 0; s < shape->isct->shape->u.segs.count; s++) {
                        if (!(shape->isct->shape->u.segs.src[s]->flags & 8)) {
                            md = shape->isct->shape->u.segs.mode[s];
                            if (md != 3) {
                                cnt = (D_udyn_D00000 + (s32)veh * 0)[md];
                                if (md == 1) {
                                    e0 = 1;
                                } else {
                                    e0 = 0;
                                }
                                for (e = 0; e < cnt; e++) {
                                    if (veh->unk34 >= 10) {
                                    } else {
                                        hit = &veh->hits[veh->unk34];
                                        if (veh->unk1210 != 0) {
                                            for (k = 0; k < veh->unk120C; k++) {
                                                if (s == veh->unk1214[k] && (u16)(e + e0) == veh->unk1224[k]) {
                                                    break;
                                                }
                                            }
                                        }
                                        if (veh->unk1210 == 0 || k >= veh->unk120C) {
                                            endv = e + e0 + s * 0 + (D_udyn_B00000 + D_udyn_B001E8 + D_udyn_B001EC + D_udyn_B001F0 + D_udyn_B00038 + D_udyn_B000B8 + *(u8 *)&D_udyn_B00038 + *(u32 *)&D_udyn_B00038 + *(u8 *)&D_udyn_B000B8 + *(u32 *)&D_udyn_B000B8) * 0;
                                            t = func_udyn_0B08C(shape, s, hit, endv);
                                            if (!(t > 1.0f)) {
                                                if (t < veh->unk30 - 0.001f) {
                                                    veh->unk30 = t;
                                                    c = (DynHitRef *)veh->wheels;
                                                    if (veh->unk34 > 0) {
                                                        D_udyn_B001CC->unk9C((s32)veh->hits, hit);
                                                    }
                                                    c->hit = veh->hits;
                                                    c->shape = shape;
                                                    c->seg = s;
                                                    c->end = endv;
                                                    veh->unk34 = 1;
                                                } else if (((t > veh->unk30) ? t - veh->unk30 : -(t - veh->unk30)) < 0.001f && veh->unk34 < 10) {
                                                    if (t < veh->unk30) {
                                                        veh->unk30 = t;
                                                    }
                                                    c = (DynHitRef *)&veh->wheels[(u32)(veh->unk34)];
                                                    c->hit = hit;
                                                    c->shape = shape;
                                                    c->seg = s;
                                                    c->end = endv;
                                                    veh->unk34++;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if (j != 0 || veh->unk34 >= 10) {
                    } else {
                        hit = &veh->hits[veh->unk34];
                        t = func_udyn_0981C(veh, (s32)hit);
                        if (t < veh->unk30 - 0.001f) {
                            veh->unk30 = t;
                            c = (DynHitRef *)veh->wheels;
                            if (veh->unk34 > 0) {
                                D_udyn_B001CC->unk9C((s32)veh->hits, hit);
                            }
                            c->hit = veh->hits;
                            c->shape = shape;
                            veh->unk34 = 1;
                        } else if (((t > veh->unk30) ? t - veh->unk30 : -(t - veh->unk30)) < 0.001f && veh->unk34 < 10) {
                            if (t < veh->unk30) {
                                veh->unk30 = t;
                            }
                            c = (DynHitRef *)&veh->wheels[(u32)(veh->unk34)];
                            c->hit = hit;
                            c->shape = shape;
                            veh->unk34++;
                        }
                    }
                }
            }
            total += veh->unk34;
        }
    }
    D_udyn_B001CC->unk80(-1.0f);
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        if (veh->shapeCount != 0 && veh->unk4 != 0) {
            veh->wheelCount = veh->unk34;
            for (j = 0; j < veh->unk34; j++) {
                if (hit->type != 2) {
                    D_udyn_B001CC->unk94(&veh->hits[j], (Vec3F *)veh->prevMtx.m[3], veh->shapes[0]->isct->unk0C);
                }
                func_udyn_10C40(grp, (DynHitRef *)&veh->wheels[j]);
            }
        }
    }
    while (total > 0) {
        alpha = 1.0f;
        nbest = 0;
        for (i = 0; i < grp->vehicleCount; i++) {
            veh = grp->vehicles[i];
            if (veh->shapeCount != 0 && veh->unk34 > 0 && veh->unk1548 == (s32)shape * 0) {
                if (veh->unk30 < alpha) {
                    alpha = veh->unk30;
                    best[0] = veh;
                    nbest = 1;
                } else if (alpha == veh->unk30) {
                    best[nbest] = veh;
                    nbest++;
                }
            }
        }
        n = 0;
        grp->consCount = 0;
        dt = *D_udyn_B00008 * alpha;
        for (i = 0; i < nbest; i++) {
            veh = best[i];
            veh->unk1548 = 1;
            func_udyn_0954C(veh, alpha, dt);
            for (j = 0; j < veh->unk34; j++) {
                if (((DynHitRef *)&veh->wheels[j])->type == 3) {
                    func_udyn_0954C(((DynHitRef *)&veh->wheels[j])->target, alpha, dt);
                }
            }
        }
        for (i = 0; i < nbest; i++) {
            veh = best[i];
            veh->unk12D2 = grp->unkF744;
            if (veh->unk4 == -1) {
                veh->unk12DA = func_udyn_10250(grp, veh->unk28, &veh->sphere, 1, veh);
            } else if (veh->unk4 != 0) {
                veh->unk12DA = func_udyn_09010(veh);
            } else {
                veh->unk12DA = 0;
            }
            if (func_udyn_079B8(veh, 0, 0.0f, &hit2) != 0) {
                if (func_udyn_0771C(veh, &hit2) != 0) {
                    func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
                    func_udyn_094CC(veh);
                }
            }
            if (veh->unk1210) {
                for (k = 0; k < veh->unk120C; k++) {
                    hit = &veh->hits[veh->wheelCount];
                    shape = (DynShape *)veh->unk122C[k];
                    s = veh->unk1214[k];
                    if (shape->isct->shape->type == 0) {
                        e = veh->unk1224[k];
                        if (func_udyn_0B838(shape, s, hit, &d, e, &veh->unk123C[k], veh->unk12B0 + 0.00001f) != 0) {
                            D_udyn_B001CC->unk94(hit, (Vec3F *)veh->prevMtx.m[3], shape->isct->unk0C);
                            if (veh->wheelCount >= 10) {
                            } else {
                                c = (DynHitRef *)&veh->wheels[(u32)(veh->wheelCount)];
                                c->hit = hit;
                                c->shape = (DynShape *)veh->unk122C[k];
                                c->seg = s;
                                c->end = e;
                                veh->wheelCount++;
                            }
                        }
                    }
                }
            }
            for (j = 0; j < veh->wheelCount; j++) {
                if (grp->consCount < 20 + grp->consCount * 0) {
                    grp->cons[grp->consCount] = (DynHitRef *)&veh->wheels[j];
                    grp->consFlags[grp->consCount] = 0;
                    grp->consCount++;
                }
            }
            total -= veh->unk34;
            veh->wheelCount = veh->unk34;
        }
        for (j = 0; j < grp->consCount; j++) {
            c = grp->cons[j];
            if (grp->consFlags[j] == 0) {
                func_udyn_0A188(c, 1, alpha);
            }
            if (c->shape == NULL || c->unk20 <= 0.0f) {
                func_udyn_0E4E8(grp, c, n);
                if (c->type == 3) {
                    ((DynVehicle *)c->target)->unk1548 = 1;
                    total -= ((DynVehicle *)c->target)->unk34;
                    ((DynVehicle *)c->target)->unk34 = 0;
                }
                if (n < 20) {
                    list[n] = c;
                    n++;
                }
            }
        }
        m = n;
        for (j = 0; j < n; j++) {
            b[j] = grp->b[j];
            flags[j] = 0;
            for (e = 0; e < n; e++) {
                A[j][e] = grp->A[j][e];
            }
        }
        do {
            switch (m) {
            case 1:
                if (grp->b[0] != 0.0f) {
                    grp->b[0] = grp->b[0] / grp->A[0][0];
                }
                break;
            case 2:
                d = grp->A[0][0] * grp->A[1][1] - grp->A[0][1] * grp->A[1][0];
                x = (grp->b[0] * grp->A[1][1] - grp->b[1] * grp->A[0][1]) / d;
                if (x <= 0.0f) {
                    grp->b[0] = 0.0f;
                    grp->b[1] = grp->b[1] / grp->A[1][1];
                } else {
                    grp->b[1] = (grp->b[1] * grp->A[0][0] - grp->b[0] * grp->A[1][0]) / d;
                    if (grp->b[1] <= 0.0f && n == 2) {
                        grp->b[0] /= grp->A[0][0];
                        grp->b[1] = 0.0f;
                    } else {
                        grp->b[0] = x;
                    }
                }
                break;
            default:
                do {
                    j = 0;
                    neg = 0;
                    for (; j < m; j++) {
                        if (((grp->A[j][j] > 0) ? grp->A[j][j] : -grp->A[j][j]) < 0.00001f) {
                            for (e = 0; e < j; e++) {
                                grp->A[j][e] = 0.0f;
                                A[j][e] = grp->A[j][e];
                                grp->A[e][j] = 0.0f;
                                A[e][j] = grp->A[e][j];
                            }
                            for (e = j + 1; e < m; e++) {
                                grp->A[j][e] = 0.0f;
                                A[j][e] = grp->A[j][e];
                                grp->A[e][j] = 0.0f;
                                A[e][j] = grp->A[e][j];
                            }
                            grp->b[j] = 0.0f;
                            b[j] = grp->b[j];
                            grp->A[j][j] = 1.0f;
                            A[j][j] = grp->A[j][j];
                        }
                    }
                    if (func_udyn_02E38(grp->A, m, grp->b) == 0) {
                        func_udyn_0232C(grp->A, m, D_udyn_B00170, &d);
                        func_udyn_02BD4(grp->A, m, D_udyn_B00170, grp->b);
                    }
                    for (j = 0; j < n; j++) {
                        if (list[j]->shape != NULL && grp->b[j] < 0.0f) {
                            neg++;
                            for (e = 0; e < j; e++) {
                                A[j][e] = 0.0f;
                                A[e][j] = 0.0f;
                            }
                            for (e = j + 1; e < m; e++) {
                                A[j][e] = 0.0f;
                                A[e][j] = 0.0f;
                            }
                            b[j] = 0.0f;
                        }
                    }
                    if (neg) {
                        for (j = 0; j < m; j++) {
                            grp->b[j] = b[j];
                            for (e = 0; e < m; e++) {
                                grp->A[j][e] = A[j][e];
                            }
                        }
                    }
                } while (neg);
                break;
            }
            r = func_udyn_0E8E8(grp, 0, n, flags);
            if (m < r) {
                again = 1;
                for (i = 0; i < grp->vehicleCount; i++) {
                    veh = grp->vehicles[i];
                    if (veh->unk151C) {
                        D_udyn_B001C4->mul(&veh->unk1504, &veh->unk1504, 0.0f);
                        D_udyn_B001C4->mul(&veh->unk1510, &veh->unk1510, 0.0f);
                    }
                }
                for (j = 0; j < n; j++) {
                    if (flags[j] == 1) {
                        for (e = 0; e <= j; e++) {
                            A[j][e] = grp->A[j][e];
                        }
                    } else {
                        for (e = 0; e <= j; e++) {
                            grp->A[j][e] = A[j][e];
                        }
                    }
                    for (e = 0; e < j; e++) {
                        if (flags[e] == 1) {
                            A[e][j] = grp->A[e][j];
                        } else {
                            grp->A[e][j] = A[e][j];
                        }
                    }
                    grp->b[j] = b[j];
                }
                for (j = 0; j < n; j++) {
                    if (flags[j] == 1) {
                        flags[j] = 2;
                    }
                }
                for (j = n; j < m; j++) {
                    for (e = 0; e < j; e++) {
                        grp->A[j][e] = A[j][e];
                        grp->A[e][j] = A[e][j];
                    }
                    grp->A[j][j] = A[j][j];
                    grp->b[j] = b[j];
                }
                for (j = m; j < (u16)r; j++) {
                    for (e = 0; e < j; e++) {
                        A[j][e] = grp->A[j][e];
                        A[e][j] = grp->A[e][j];
                    }
                    A[j][j] = grp->A[j][j];
                    b[j] = grp->b[j];
                }
                m = r;
            } else {
                again = 0;
            }
        } while (again != 0);
        dt = *D_udyn_B00008 - dt;
        for (i = 0; i < grp->vehicleCount; i++) {
            veh = grp->vehicles[i];
            if (veh->unk151C == 1) {
                if (D_udyn_B001C4->length(&veh->unk1504) < 5000.0f) {
                    D_udyn_B001C4->add(&veh->unk14BC, &veh->unk14BC, &veh->unk1504);
                    D_udyn_B001C4->add(&veh->unk14E0, &veh->unk14E0, &veh->unk1510);
                } else {
                    do {} while (0);
                }
                func_udyn_04F34(veh);
                D_udyn_B001C0->rotate(&veh->mtx, &vels[i], &veh->unk14BC);
                D_udyn_B001C4->mul(&veh->unk1504, &veh->unk1504, 0.0f);
                D_udyn_B001C4->mul(&veh->unk1510, &veh->unk1510, 0.0f);
                D_udyn_B001C0->copy(&mats[i], &veh->mtx);
                D_udyn_B001C4->copy(&a3c0[i], &veh->unk14BC);
                D_udyn_B001C4->copy(&a348[i], &veh->unk14E0);
                func_udyn_0071C(0, &veh->mtx, &veh->unk142C, &veh->unk14BC, &v438, &veh->unk14E0, &vels[i], &veh->unk14E0, dt);
                D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
                func_udyn_07C04(veh);
                func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
                func_udyn_094CC(veh);
            } else if (veh->unk151C != 0) {
                veh->unk30 = 1.0f;
                D_udyn_B001C0->copy(&veh->mtx, &veh->unk13AC);
                D_udyn_B001C4->copy(&veh->unk14BC, &veh->unk14D4);
                D_udyn_B001C4->copy(&veh->unk14E0, &veh->unk14F8);
                D_udyn_B001C0->copyXYZ(&veh->unk13EC, &veh->mtx);
                D_udyn_B001C0->transpose(&veh->unk142C, &veh->mtx);
                func_udyn_07C04(veh);
                func_udyn_009BC(&veh->deltaMtx, &veh->mtx, &veh->prevMtx);
                func_udyn_094CC(veh);
                func_udyn_04F34(veh);
            }
        }
    }
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        for (j = 0; j < veh->shapeCount; j++) {
            shape = veh->shapes[j];
            isct = shape->isct;
            if (isct->unkF12) {
                for (e = 0; e < isct->unkF12; e++) {
                    if (isct->unkEF4[e] < veh->unk30) {
                        func_udyn_0B00C(shape, e);
                    }
                }
            }
        }
        if (veh->shapeCount != 0 && veh->unk1548 == 0 && veh->unk4 != 0) {
            func_udyn_04F34(veh);
        }
    }
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        veh->unk34 = 0;
        veh->wheelCount = 0;
        veh->unk151E = 0;
        func_udyn_034C8(&sphere, (Vec3F *)veh->prevMtx.m[3], (Vec3F *)veh->mtx.m[3], veh->unk14B4);
        func_udyn_088EC(veh, &sphere, 1);
        func_udyn_04F60(veh);
    }
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        if (veh->shapeCount != 0 && veh->unk4 != 0) {
            if (veh->unk1548 == 0 || veh->unk151C != 1) {
                D_udyn_B001C0->rotate(&veh->prevMtx, &vels[i], &veh->unk14C8);
                func_udyn_07C98(veh, &veh->prevMtx, &veh->unk14C8, &veh->unk14EC, &vels[i], 1);
            }
        }
    }
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        if (veh->unk151C == 1 && veh->unk4 > 0) {
            func_udyn_09318(veh, &mats[i], &a3c0[i], &a348[i], &vels[i], alpha);
        }
    }
    for (i = 0; i < grp->vehicleCount; i++) {
        veh = grp->vehicles[i];
        if (veh->unk151C == 1 && veh->unk4 == -1) {
            func_udyn_09318(veh, &mats[i], &a3c0[i], &a348[i], &vels[i], alpha);
        }
        veh->unk151C = 0;
    }
    D_udyn_B001CC->unk44(0, 0, 0, NULL, NULL);
}
void func_udyn_0E4E8(DynGroup *grp, DynHitRef *c, s32 n) {
    s32 i;
    DynHitRef *ci;
    DynVehicle *owner;
    DynVehicle *owneri;

    owner = c->shape->owner;
    if (n > 0) {
        i = 0;
        do {
            ci = grp->cons[i];
            owneri = ci->shape->owner;
            grp->A[n][i] = 0.0f;
            grp->A[i][n] = 0.0f;
            if (owner == owneri) {
                grp->A[n][i] += D_udyn_B001C4->dot(&c->unk68, &ci->unk98) + D_udyn_B001C4->dot(&c->unk74, &ci->unkBC);
                grp->A[i][n] += D_udyn_B001C4->dot(&ci->unk68, &c->unk98) + D_udyn_B001C4->dot(&ci->unk74, &c->unkBC);
            }
            if (c->type == 3 && owneri == c->target) {
                grp->A[n][i] += D_udyn_B001C4->dot(&c->unkF8, &ci->unk128) + D_udyn_B001C4->dot(&c->unk104, &ci->unk14C);
                grp->A[i][n] += D_udyn_B001C4->dot(&ci->unkF8, &c->unk128) + D_udyn_B001C4->dot(&ci->unk104, &c->unk14C);
            }
            i++;
        } while (i != n);
    }
    grp->A[n][n] = D_udyn_B001C4->dot(&c->unk68, &c->unk98) + D_udyn_B001C4->dot(&c->unk74, &c->unkBC);
    if (c->type == 3) {
        grp->A[n][n] += D_udyn_B001C4->dot(&c->unkF8, &c->unk128) + D_udyn_B001C4->dot(&c->unk104, &c->unk14C);
    }
    grp->b[n] = -c->unk20;
    c->unk24 = -c->unk14 * c->unk20;
    if (((c->unk24 > 0) ? c->unk24 : -c->unk24) < 0.01) {
        c->unk24 = 0.0f;
    }
    grp->b[n] += c->unk24;
}
// Applies the solved impulses (mode 1) or, in mode 0, also adds a friction row per separating
// contact. Matched (round 11): the other vehicle in the no-contact branches is read as
// `c->target` at each use (a named `vk` there joined the second loop's `vk` range and took the
// callee-saved register `mode` needs); the dot product is named `d` (its home is the ROM's extra
// frame word and fixes the add.s operand order); `j != k` (not `k != j`) numbers the conversion
// of k first, which gives the two spill slots the ROM's order. `pad` is an unused frame word.
u16 func_udyn_0E8E8(DynGroup *grp, u16 mode, u16 n, u16 *flags) {
    u16 i;
    u16 row;
    u16 j;
    u16 applied;
    u16 nflag;
    u16 k;
    u16 m;
    u16 pad;
    DynHitRef *c;
    DynHitRef *ck;
    DynVehicle *veh;
    DynVehicle *vk;
    Vec3F tmp;
    Vec3F rel;
    f32 d;

    applied = 0;
    j = 0;
    nflag = 0;
    for (i = 0; i < grp->consCount; i++) {
        c = grp->cons[i];
        veh = c->shape->owner;
        if (c->shape == NULL || (c->shape != NULL && c->unk20 <= 0.0f)) {
            if (c->shape == NULL || grp->b[j] > 0.0f) {
                if (mode) {
                    veh->unk151E = 1;
                } else {
                    veh->unk151C = 1;
                }
                if (flags[j]) {
                    D_udyn_B001C4->mul(&tmp, &c->unkA4, grp->b[j]);
                    D_udyn_B001C4->add(&veh->unk1504, &veh->unk1504, &tmp);
                    D_udyn_B001C4->mul(&tmp, &c->unkB0, grp->b[n + nflag]);
                    D_udyn_B001C4->sub(&veh->unk1504, &veh->unk1504, &tmp);
                    D_udyn_B001C4->mul(&tmp, &c->unkC8, grp->b[j]);
                    D_udyn_B001C4->add(&veh->unk1510, &veh->unk1510, &tmp);
                    D_udyn_B001C4->mul(&tmp, &c->unkD4, grp->b[n + nflag]);
                    D_udyn_B001C4->sub(&veh->unk1510, &veh->unk1510, &tmp);
                } else {
                    D_udyn_B001C4->mul(&tmp, &c->unk98, grp->b[j]);
                    D_udyn_B001C4->add(&veh->unk1504, &veh->unk1504, &tmp);
                    D_udyn_B001C4->mul(&tmp, &c->unkBC, grp->b[j]);
                    D_udyn_B001C4->add(&veh->unk1510, &veh->unk1510, &tmp);
                }
                if (c->type == 3) {
                    veh = c->target;
                    if (mode) {
                        veh->unk151E = 1;
                    } else {
                        veh->unk151C = 1;
                    }
                    if (flags[j]) {
                        D_udyn_B001C4->mul(&tmp, &c->unk134, -grp->b[j]);
                        D_udyn_B001C4->add(&veh->unk1504, &veh->unk1504, &tmp);
                        D_udyn_B001C4->mul(&tmp, &c->unk140, -grp->b[n + nflag]);
                        D_udyn_B001C4->sub(&veh->unk1504, &veh->unk1504, &tmp);
                        D_udyn_B001C4->mul(&tmp, &c->unk158, -grp->b[j]);
                        D_udyn_B001C4->add(&veh->unk1510, &veh->unk1510, &tmp);
                        D_udyn_B001C4->mul(&tmp, &c->unk164, -grp->b[n + nflag]);
                        D_udyn_B001C4->sub(&veh->unk1510, &veh->unk1510, &tmp);
                    } else {
                        D_udyn_B001C4->mul(&tmp, &c->unk128, -grp->b[j]);
                        D_udyn_B001C4->add(&veh->unk1504, &veh->unk1504, &tmp);
                        D_udyn_B001C4->mul(&tmp, &c->unk14C, -grp->b[j]);
                        D_udyn_B001C4->add(&veh->unk1510, &veh->unk1510, &tmp);
                    }
                }
                applied++;
            }
            if (flags[j]) {
                nflag++;
            }
            j++;
        } else if (mode) {
            if (veh->unk151E != 1) {
                veh->unk151E = 2;
            }
            if (c->type == 3) {
                if (((DynVehicle *)c->target)->unk151E != 1) {
                    ((DynVehicle *)c->target)->unk151E = 2;
                }
            }
        } else {
            if (veh->unk151C != 1) {
                veh->unk151C = 2;
            }
            if (c->type == 3) {
                if (((DynVehicle *)c->target)->unk151C != 1) {
                    ((DynVehicle *)c->target)->unk151C = 2;
                }
            }
        }
    }
    j = 0;
    row = n + nflag;
    if (mode) {
        return row;
    }
    for (i = 0; i < grp->consCount; i++) {
        c = grp->cons[i];
        if (c->shape == NULL || (c->shape != NULL && c->unk20 <= 0.0f)) {
            if ((c->shape != NULL && grp->b[j] > 0.0f) || c->shape == NULL) {
                if (flags[j] == 0) {
                    veh = c->shape->owner;
                    D_udyn_B001C4->cross(&rel, &veh->unk1510, &c->unk50);
                    D_udyn_B001C4->add(&rel, &rel, &veh->unk1504);
                    d = D_udyn_B001C4->dot(&rel, &c->unk80);
                    if (c->unk28 + d < -0.001f) {
                        flags[j] = 1;
                        m = n;
                        for (k = 0; k < n; k++) {
                            grp->A[j][k] = 0.0f;
                            grp->A[row][k] = 0.0f;
                            grp->A[k][row] = 0.0f;
                            ck = grp->cons[k];
                            vk = ck->shape->owner;
                            if (veh == vk) {
                                grp->A[j][k] += D_udyn_B001C4->dot(&c->unk68, &ck->unkA4) + D_udyn_B001C4->dot(&c->unk74, &ck->unkC8);
                                grp->A[row][k] += D_udyn_B001C4->dot(&c->unk80, &ck->unkA4) + D_udyn_B001C4->dot(&c->unk8C, &ck->unkC8);
                                grp->A[k][row] -= D_udyn_B001C4->dot(&ck->unk80, &c->unkA4) + D_udyn_B001C4->dot(&ck->unk8C, &c->unkC8);
                            }
                            if (c->type == 3 && vk == c->target) {
                                grp->A[j][k] += D_udyn_B001C4->dot(&c->unkF8, &ck->unk134) + D_udyn_B001C4->dot(&c->unk104, &ck->unk158);
                                grp->A[row][k] += D_udyn_B001C4->dot(&c->unk110, &ck->unk134) + D_udyn_B001C4->dot(&c->unk11C, &ck->unk158);
                                grp->A[k][row] -= D_udyn_B001C4->dot(&ck->unk110, &c->unk134) + D_udyn_B001C4->dot(&ck->unk11C, &c->unk158);
                            }
                            if (j != k) {
                                grp->A[k][j] = grp->A[j][k];
                            }
                        }
                        for (k = 0; k < j; k++) {
                            if (flags[k]) {
                                ck = grp->cons[k];
                                vk = ck->shape->owner;
                                grp->A[row][m] = 0.0f;
                                if (veh == vk) {
                                    grp->A[row][m] -= D_udyn_B001C4->dot(&c->unk80, &ck->unkB0) + D_udyn_B001C4->dot(&c->unk8C, &ck->unkD4);
                                }
                                if (c->type == 3 && vk == c->target) {
                                    grp->A[row][m] -= D_udyn_B001C4->dot(&c->unk110, &ck->unk140) + D_udyn_B001C4->dot(&c->unk11C, &ck->unk164);
                                }
                                grp->A[m][row] = grp->A[row][m];
                                m++;
                            }
                        }
                        grp->A[row][row] = -D_udyn_B001C4->dot(&c->unk80, &c->unkB0) - D_udyn_B001C4->dot(&c->unk8C, &c->unkD4);
                        if (c->type == 3) {
                            grp->A[row][row] -= D_udyn_B001C4->dot(&c->unk110, &c->unk140) + D_udyn_B001C4->dot(&c->unk11C, &c->unk164);
                        }
                        grp->b[row] = -c->unk28;
                        row++;
                    }
                }
            }
            j++;
        }
    }
    return row;
}
// v is an s32 carrier for each loop's starting index: assigned straight to the u16 start, the
// conditional expression is coalesced into $s6 and loses the ROM's `andi s6,v0`. The -1 fill of
// unkB95C (a u32 array) is a different constant from the s32 -1 argument, so only the fill keeps
// it in $s2. The interpolations are written product first (the compiler reverses the root).
s32 func_udyn_0F78C(DynGroup *grp, Vec3F *pos, s32 dobj, IsctHit *hit, u16 a, u16 b, u16 c, u16 d, s32 arg8) {
    u16 i;
    u16 k;
    u16 start;
    u16 j;
    IsctHit hit2;
    Vec3F saved;
    f32 best;
    u16 n;
    s32 v;

    best = 1.1f;
    D_udyn_B001C4->copy(&saved, &pos[1]);
    k = a;
    v = (a == 0) ? 0 : grp->unkBC2C[a - 1];
    start = v;
    for (i = 0; i < b; i++) {
        switch (grp->unkBC68[k]) {
            case 3:
                D_udyn_B001C0->localToWorld(&grp->unkBCA4[k].veh->deltaMtx, &pos[1], &saved);
                break;
            case 2:
                D_udyn_B001C0->localToWorld(&((DynBody *)grp->unkBCA4[k].veh)->deltaMtx, &pos[1], &saved);
                break;
            case 0:
            case 1:
                break;
        }
        if (pos[1].x != pos[0].x || pos[1].y != pos[0].y || pos[1].z != pos[0].z) {
            D_udyn_B001CC->unk44(1, start, grp->unkBC2C[k], grp->unkBD1C, grp->unkF55C);
            if (D_udyn_B001CC->unk50(pos, 2, dobj, 0, &hit2) != 0 && func_udyn_0B75C(NULL, (s32)hit, &best, &hit2, -1, 0) != 0) {
                hit->pos.x = (pos[0].x - pos[1].x) * hit->t + pos[1].x;
                hit->pos.y = (pos[0].y - pos[1].y) * hit->t + pos[1].y;
                hit->pos.z = (pos[0].z - pos[1].z) * hit->t + pos[1].z;
                hit->flags |= 0x20;
            }
        }
        start = grp->unkBC2C[k];
        k++;
    }
    k = c;
    v = (c == 0) ? 0 : grp->unk72A8[c - 1];
    start = v;
    D_udyn_B001C4->copy(&pos[1], &saved);
    for (i = 0; i < d; i++) {
        if (pos[1].x != pos[0].x || pos[1].y != pos[0].y || pos[1].z != pos[0].z) {
            D_udyn_B001CC->unk44(1, start, grp->unk72A8[k], grp->unk730C, grp->unkB95C);
            n = D_udyn_B001CC->unk50(pos, 2, dobj, 0, &hit2);
            if (arg8 != 0) {
                D_udyn_B001CC->unk4C(arg8, 2);
            }
            if (n != 0) {
                switch (func_udyn_0B75C(NULL, (s32)hit, &best, &hit2, -1, 0)) {
                    case 1:
                        hit->pos.x = (pos[0].x - pos[1].x) * hit->t + pos[1].x;
                        hit->pos.y = (pos[0].y - pos[1].y) * hit->t + pos[1].y;
                        hit->pos.z = (pos[0].z - pos[1].z) * hit->t + pos[1].z;
                        break;
                    case -1:
                        for (j = start; j < grp->unk72A8[k]; j++) {
                            grp->unkB95C[j] = -1;
                        }
                        break;
                    case 0:
                        break;
                }
            }
            start = grp->unk72A8[k];
            k++;
        }
    }
    if (best <= 1.0f) {
        return 1;
    }
    return 0;
}
// Saves and clears bit 0 of the display-object flags of the caller, the other vehicles and each
// distinct body, runs the segment query and restores the flags. The vehicle loops are guarded
// do-whiles with `continue` (the body loops stay `for` loops with a `continue` on the duplicate
// search only): that loop shape is what lets the constant 0xFFFF keep $fp. count takes the
// query result directly (a copy `count = n` puts the query loop's bound in a spill of n).
// pad1 and pad2 are unused named words of the ROM's frame.
u16 func_udyn_0FC88(DynGroup *grp, Vec3F *from, Vec3F *to, s32 dobj, f32 radius, DynSphere *sphere) {
    u8 flags;
    u8 vehFlags[10];
    u8 bodyFlags[20];
    DynVehicle *veh;
    s32 pad1;
    s32 *ids;
    s32 unk88;
    s32 unk84;
    s32 n;
    s32 count;
    s32 pad2;
    DynBody *body;
    u16 i;
    u16 j;
    u16 k;
    s32 *dst;
    u16 total;
    u16 start;

    if (dobj != 0xFFFF) {
        flags = D_udyn_B001D4->unk34(dobj);
        if (flags & 1) {
            D_udyn_B001D4->unk2C(dobj, flags - 1);
        }
    }
    i = 0;
    if (grp->vehicleCount > 0) {
        do {
            veh = grp->vehicles[i];
            if (veh->unk28 == 0xFFFF || veh->unk28 == dobj) {
                continue;
            }
            vehFlags[i] = D_udyn_B001D4->unk34(veh->unk28);
            if (vehFlags[i] & 1) {
                D_udyn_B001D4->unk2C(veh->unk28, vehFlags[i] - 1);
            }
        } while (++i < grp->vehicleCount);
        i = 0;
    }
    for (i = 0; i < grp->bodyCount; i++) {
        body = grp->bodies[i];
        for (j = 0; j < i; j++) {
            if (body->dobj == grp->bodies[j]->dobj) {
                break;
            }
        }
        if (j < i) {
            continue;
        }
        if (body->dobj != 0xFFFF) {
            bodyFlags[i] = D_udyn_B001D4->unk34(body->dobj);
            if (bodyFlags[i] & 1) {
                D_udyn_B001D4->unk2C(body->dobj, bodyFlags[i] - 1);
            }
        }
    }
    count = D_udyn_B001D4->unk4C(from->x, from->y, from->z, to->x, to->y, to->z, radius, &ids);
    start = grp->unkF740;
    for (j = 0; j < count; j++) {
        if (grp->unkF740 == 50) {
            break;
        }
        grp->unk71E0[grp->unkF740] = ids[j];
        grp->unkF740++;
    }
    D_udyn_B001E4->unk28(0, 1, 1, 0);
    total = 0 + (s32)&total * 0;
    k = start - 1;
    for (j = 0; j < count; j++) {
        k++;
        D_udyn_B001D4->unk04(grp->unk71E0[k], -1);
        D_udyn_B001E4->unk30(&grp->unk730C[grp->unkF742], 150 - grp->unkF742);
        dst = &grp->unkB95C[grp->unkF742];
        n = D_udyn_B001D4->unk50(sphere->c.x, sphere->c.y, sphere->c.z, sphere->r, &ids, &unk84, &unk88);
        if (n != 0) {
            if (grp->unkF742 + n < 150) {
                _uvMediaCopy(dst, ids, n * 4);
                total += n;
                grp->unkF742 += n;
            }
            if (D_udyn_B001E8 < grp->unkF742) {
                D_udyn_B001E8 = grp->unkF742;
            }
        }
        grp->unk72A8[k] = grp->unkF742;
    }
    D_udyn_B001E4->unk30(NULL, 0);
    D_udyn_B001E4->unk28(0, 1, 0, 0);
    D_udyn_B001D4->unk04(-1, -1);
    if (dobj != 0xFFFF) {
        D_udyn_B001D4->unk2C(dobj, flags);
    }
    i = 0;
    if (grp->vehicleCount > 0) {
        do {
            veh = grp->vehicles[i];
            if (veh->unk28 == 0xFFFF || veh->unk28 == dobj) {
                continue;
            }
            D_udyn_B001D4->unk2C(veh->unk28, vehFlags[i]);
        } while (++i < grp->vehicleCount);
        i = 0;
    }
    for (i = 0; i < grp->bodyCount; i++) {
        body = grp->bodies[i];
        for (j = 0; j < i; j++) {
            if (body->dobj == grp->bodies[j]->dobj) {
                break;
            }
        }
        if (j < i) {
            continue;
        }
        if (body->dobj != 0xFFFF) {
            D_udyn_B001D4->unk2C(body->dobj, bodyFlags[i]);
        }
    }
    return count;
}
// Collects the vehicles and bodies of the group whose bounds touch the sphere, then queries the
// display objects of each. pad is an unused named word of the ROM's frame; total is a
// memory-resident accumulator that nothing reads (address-taken ghost), as in func_udyn_09010.
u16 func_udyn_10250(DynGroup *grp, s32 dobj, DynSphere *sphere, u8 prev, DynVehicle *other) {
    u8 flags;
    s32 pad;
    s32 *ids;
    s32 unk88;
    s32 unk84;
    s32 n;
    s32 count;
    DynVehicle *veh;
    DynBody *body;
    s32 *dst;
    Vec3F *c;
    f32 r;
    u16 total;
    u16 start;
    u16 i;
    u16 j;
    u16 k;

    if (dobj != 0xFFFF) {
        flags = D_udyn_B001D4->unk34(dobj);
        if (flags & 1) {
            D_udyn_B001D4->unk2C(dobj, flags - 1);
        }
    }
    start = grp->unkF744;
    for (i = 0; i < grp->vehicleCount; i++) {
        if (grp->unkF744 == 30) {
            break;
        }
        veh = grp->vehicles[i];
        if (dobj == veh->unk28) {
            continue;
        }
        if (prev != 0) {
            c = (Vec3F *)veh->mtx.m[3];
            r = veh->unk14B4;
        } else {
            c = &veh->sphere.c;
            r = veh->sphere.r;
        }
        if (D_udyn_B001DC->unkC(c->x, c->y, c->z, r, sphere->c.x, sphere->c.y, sphere->c.z, sphere->r) != 0) {
            grp->unkBBB4[grp->unkF744] = veh->unk28;
            grp->unkBCA4[grp->unkF744].veh = veh;
            grp->unkBC68[grp->unkF744] = 3;
            grp->unkF744++;
            if (veh->unk4 != -1 && veh->unk4 < 2) {
                for (j = 0; j < veh->unk4; j++) {
                    if (other != NULL && other == veh->others[j]) {
                        break;
                    }
                }
                if (j >= veh->unk4) {
                    veh->others[veh->unk4] = other;
                    veh->unk4++;
                }
            }
        }
    }
    for (i = 0; i < grp->bodyCount; i++) {
        if (grp->unkF744 == 30) {
            break;
        }
        body = grp->bodies[i];
        if (prev != 0) {
            c = (Vec3F *)body->mtx.m[3];
            r = body->unk138;
        } else {
            c = &body->sphere.c;
            r = body->sphere.r;
        }
        if (D_udyn_B001DC->unkC(c->x, c->y, c->z, r, sphere->c.x, sphere->c.y, sphere->c.z, sphere->r) != 0) {
            grp->unkBBB4[grp->unkF744] = body->dobj;
            grp->unkBCA4[grp->unkF744].veh = (DynVehicle *)body;
            grp->unkBC68[grp->unkF744] = 2;
            grp->unkF744++;
        }
    }
    count = grp->unkF744 - start;
    D_udyn_B001E4->unk28(0, 1, 1, 0);
    total = 0 + (s32)&total * 0;
    k = start - 1;
    for (j = 0; j < count; j++) {
        k++;
        if (grp->unkBC68[k] == 3) {
            D_udyn_B001D4->unk04(grp->unkBBB4[k], grp->unkBCA4[k].veh->unk10);
        } else {
            D_udyn_B001D4->unk04(grp->unkBBB4[k], -1);
        }
        D_udyn_B001E4->unk30(&grp->unkBD1C[grp->unkF746], 120 - grp->unkF746);
        dst = &grp->unkF55C[grp->unkF746];
        n = D_udyn_B001D4->unk50(sphere->c.x, sphere->c.y, sphere->c.z, sphere->r, &ids, &unk84, &unk88);
        if (n != 0) {
            if (grp->unkF746 + n < 120) {
                _uvMediaCopy(dst, ids, n * 4);
                total += n;
                grp->unkF746 += n;
            }
            if (D_udyn_B001EC < grp->unkF746) {
                D_udyn_B001EC = grp->unkF746;
            }
        }
        grp->unkBC2C[k] = grp->unkF746;
    }
    D_udyn_B001E4->unk30(NULL, 0);
    D_udyn_B001E4->unk28(0, 1, 0, 0);
    D_udyn_B001D4->unk04(-1, -1);
    if (dobj != 0xFFFF) {
        D_udyn_B001D4->unk2C(dobj, flags);
    }
    return count;
}
// n is one u16 variable: the optimiser keeps its int conversion as a separate common
// subexpression in $s1 and recomputes it (the `or s1,s3` copies) after each definition. `if (n)`
// rather than `if (n != 0)` stops that conversion being hoisted above the test. The empty
// do-while ends the basic block after the D_udyn_B001F0 store: the recomputation at the join
// lands there and grp outranks n for $s2. count is an unused named word of the ROM's frame.
u16 func_udyn_107FC(DynGroup *grp, s32 id, DynSphere *sphere) {
    s32 *srcA;
    s32 *srcB;
    s32 unk74;
    s32 unk70;
    DynContact *contacts;
    DynGroupEntry *entries;
    u16 count;
    s32 *a;
    s32 *b;
    u16 n;

    entries = &grp->unkC0[grp->unkF73C];
    a = &grp->unk67E0[grp->unkF73C];
    b = &grp->unk6B50[grp->unkF73C];
    contacts = &grp->contacts[grp->unkF73E];
    D_udyn_B001E4->unk28(0, 1, 1, 0);
    D_udyn_B001E4->unk30(entries, 220 - grp->unkF73C);
    D_udyn_B001E4->unk34(contacts, 20 - grp->unkF73E);
    n = D_udyn_B001D8->unk44(id, 6, sphere->c.x, sphere->c.y, sphere->c.z, sphere->r, &srcA, &unk70, &unk74, &srcB);
    grp->unkF73E += D_udyn_B001E4->unk40();
    if (n) {
        if (220 - grp->unkF73C < n) {
            n = 220 - grp->unkF73C;
        }
        _uvMediaCopy(a, srcA, n * 4);
        _uvMediaCopy(b, srcB, n * 4);
        grp->unkF73C += n;
    }
    D_udyn_B001F0 = grp->unkF73C;
    do {
    } while (0);
    D_udyn_B001E4->unk30(NULL, 0);
    D_udyn_B001E4->unk34(NULL, 0);
    D_udyn_B001E4->unk28(0, 1, 0, 0);
    if (n == 0) {
        D_udyn_B001CC->unk40(0, NULL, NULL, NULL);
        return 0;
    }
    D_udyn_B001CC->unk40(n, entries, a, b);
    return n;
}

void func_udyn_10A88(DynGroup *grp, u16 i, u16 id) {
    D_udyn_B001CC->unk40(id, &grp->unkC0[i], &grp->unk67E0[i], &grp->unk6B50[i]);
}

// `if (b)` / `if (!b)` / `b ? 2 : 1` keep b in its parameter home (read with lhu at each use);
// `b != 0` narrows it into a register. start and kind are named u16 locals, and `if (d)` lets kind
// take its register before d's value.
void func_udyn_10AEC(DynGroup *grp, u16 a, u16 b, u16 c, u16 d) {
    u16 start;
    u16 kind;

    if (b) {
        start = (a == 0) ? 0 : grp->unk72A8[a - 1];
        D_udyn_B001CC->unk44(1, start, grp->unk72A8[a + b - 1], grp->unk730C, grp->unkB95C);
    }
    if (d) {
        kind = (b) ? 2 : 1;
        start = (c == 0) ? 0 : grp->unkBC2C[c - 1];
        D_udyn_B001CC->unk44(kind, start, grp->unkBC2C[c + d - 1], grp->unkBD1C, grp->unkF55C);
        return;
    }
    if (!b) {
        D_udyn_B001CC->unk44(1, 0, 0, grp->unk730C, grp->unkB95C);
    }
}

void func_udyn_10C40(DynGroup *grp, DynHitRef *ref) {
    IsctHit *hit = ref->hit;
    u32 id;
    u16 i;
    DynBody *body;
    DynVehicle *veh;

    ref->type = 1;
    if (hit->kind == 2 || hit->kind == 8) {
        if (hit->kind == 2) {
            id = hit->unk0C & 0xFFFFFF;
        } else {
            id = hit->unk0C & 0xFFFFFF;
        }
        for (i = 0; i < grp->bodyCount; i++) {
            body = grp->bodies[i];
            if (id == body->dobj && body->part == (hit->unk0C >> 24)) {
                ref->type = 2;
                ref->target = body;
                break;
            }
        }
        if (ref->type == 1) {
            for (i = 0; i < grp->vehicleCount; i++) {
                veh = grp->vehicles[i];
                if (id == veh->unk28) {
                    ref->type = 3;
                    ref->target = veh;
                    return;
                }
            }
        }
    }
}

void func_udyn_10D54(void) {
    D_udyn_B00008 = func_udyn_00710();
    D_udyn_B000B8 = 0;
}

DynBody *func_udyn_10D80(void) {
    DynBody *body;

    body = _uvMemAllocAlign8(sizeof(DynBody));
    uvMemSet(body, 0, sizeof(DynBody));
    D_udyn_B00040[D_udyn_B000B8] = body;
    body->id = D_udyn_B000B8;
    D_udyn_B000B8++;
    D_udyn_B001C0->identity(&body->mtx);
    D_udyn_B001C0->identity(&body->unkD8);
    body->unk134 = 0.0f;
    return body;
}

void func_udyn_10E24(DynBody *body) {
    u16 i;
    u16 j;

    func_udyn_11744(body, NULL);
    for (i = 0; i < D_udyn_B000B8; i++) {
        if (body == D_udyn_B00040[i]) {
            break;
        }
    }
    if (i != D_udyn_B000B8) {
        D_udyn_B000B8--;
        for (j = i; j < D_udyn_B000B8; j++) {
            D_udyn_B00040[j] = D_udyn_B00040[j + 1];
            D_udyn_B00040[j]->id = j;
        }
    }
}

void func_udyn_10EF0(void) {
    u16 i;

    for (i = 0; i < D_udyn_B000B8; i++) {
        func_udyn_10F60(D_udyn_B00040[i]);
    }
}

void func_udyn_10F60(DynBody *body) {
    D_udyn_B001C4->copy(&body->unk124, &body->unk118);
    D_udyn_B001C0->copy(&body->prevMtx, &body->mtx);
    D_udyn_B001C4->copy(&body->prevLocalVel, &body->localVel);
    D_udyn_B001C4->copy(&body->prevVel, &body->vel);
    D_udyn_B001C4->copy(&body->prevAngVel, &body->angVel);
    body->unk1A0 = 1;
}

void func_udyn_11014(DynBody *body, s32 which, f32 value) {
    if (body != NULL) {
        switch (which) {
            case 0:
                body->unkC = value;
                break;
            case 9:
                body->unk4 = value;
                break;
        }
    }
}

f32 func_udyn_110D4(DynBody *body, s32 which) {
    if (body == NULL) {
        return -1.0f;
    }
    switch (which) {
        case 0:
            return body->unkC;
        case 9:
            return body->unk4;
        default:
            return -1.0f;
    }
}

void func_udyn_11148(DynBody *body, s32 which, Vec3F v) {
    if (body != NULL) {
        switch (which) {
            case 2:
                D_udyn_B001C4->copy(&body->unk194, &v);
                body->unk134 = D_udyn_B001C4->length(&body->unk194);
                D_udyn_B001C0->localToWorld(&body->mtx, &body->unk118, &body->unk194);
                break;
            case 3:
                body->mtx.m[3][0] = v.x;
                body->mtx.m[3][1] = v.y;
                body->mtx.m[3][2] = v.z;
                if (!(body->unk134 < 1e-5) || !(body->unk134 > -1e-5)) {
                    D_udyn_B001C0->localToWorld(&body->mtx, &body->unk118, &body->unk194);
                } else {
                    D_udyn_B001C4->copy(&body->unk118, &v);
                }
                break;
            case 7:
                if (body->unk4 == 0) {
                    D_udyn_B001C4->copy(&body->localVel, &v);
                }
                break;
            case 8:
                if (body->unk4 == 0) {
                    D_udyn_B001C4->copy(&body->angVel, &v);
                }
                break;
        }
    }
}

Vec3F *func_udyn_11300(DynBody *body, s32 which) {
    Vec3F *ret;

    if (body == NULL) {
        return NULL;
    }
    switch (which) {
        case 2:
            return NULL;
        case 3:
            ret = (Vec3F *)body->mtx.m[3];
            break;
        case 6:
            ret = &body->vel;
            break;
        case 7:
            if (body->unk4 == 0) {
                ret = &body->localVel;
            }
            break;
        case 8:
            if (body->unk4 == 0) {
                ret = &body->angVel;
            }
            break;
    }
    return ret;
}

void func_udyn_1138C(DynBody *body, s32 which, Vec3F *out) {
    if (body != NULL) {
        switch (which) {
            case 2:
                D_udyn_B001C4->copy(out, &body->unk194);
                break;
            case 3:
                out->x = body->mtx.m[3][0];
                out->y = body->mtx.m[3][1];
                out->z = body->mtx.m[3][2];
                break;
            case 7:
                D_udyn_B001C4->copy(out, &body->localVel);
                break;
            case 8:
                D_udyn_B001C4->copy(out, &body->angVel);
                break;
        }
    }
}

void func_udyn_11454(DynBody *body, s32 which, Mtx4F *m) {
    Mtx4F tmp;

    if (body != NULL) {
        switch (which) {
            case 3:
                D_udyn_B001C0->copy(&body->mtx, m);
                if (!(body->unk134 < 1e-5) || !(body->unk134 > -1e-5)) {
                    D_udyn_B001C0->localToWorld(&body->mtx, &body->unk118, &body->unk194);
                } else {
                    body->unk118.x = body->mtx.m[3][0];
                    body->unk118.y = body->mtx.m[3][1];
                    body->unk118.z = body->mtx.m[3][2];
                }
                D_udyn_B001C0->transpose(&body->unkD8, &body->mtx);
                body->unk1A2 = 1;
                break;
            case 4:
                D_udyn_B001C0->copyXYZ(&body->unkD8, m);
                D_udyn_B001C0->transpose(&tmp, &body->unkD8);
                D_udyn_B001C0->copyXYZ(&body->mtx, &tmp);
                if (!(body->unk134 < 1e-5) || !(body->unk134 > -1e-5)) {
                    D_udyn_B001C0->localToWorld(&body->mtx, &body->unk118, &body->unk194);
                } else {
                    body->unk118.x = body->mtx.m[3][0];
                    body->unk118.y = body->mtx.m[3][1];
                    body->unk118.z = body->mtx.m[3][2];
                }
                body->unk1A2 = 1;
                break;
        }
    }
}

Mtx4F *func_udyn_11644(DynBody *body, s32 which) {
    Mtx4F *ret;

    if (body == NULL) {
        return NULL;
    }
    switch (which) {
        case 3:
            ret = &body->mtx;
            break;
        case 4:
            ret = &body->unkD8;
            break;
        case 5:
            ret = &body->deltaMtx;
            break;
    }
    return ret;
}

void func_udyn_116A0(DynBody *body, s32 which, Mtx4F *out) {
    if (body != NULL) {
        switch (which) {
            case 3:
                D_udyn_B001C0->copy(out, &body->mtx);
                break;
            case 4:
                D_udyn_B001C0->copy(out, &body->unkD8);
                break;
            case 5:
                D_udyn_B001C0->copy(out, &body->deltaMtx);
                break;
        }
    }
}

void func_udyn_11744(DynBody *body, DynGroup *grp) {
    if (grp == NULL || grp->bodyCount != 20) {
        if (body->group != NULL) {
            if (grp == body->group) {
                return;
            }
            func_udyn_0C20C(body->group, body);
        }
        body->group = grp;
        if (grp != NULL) {
            func_udyn_0C1A0(grp, body);
        }
    }
}

DynGroup *func_udyn_117B8(DynBody *body) {
    return body->group;
}

void func_udyn_117C0(DynBody *body, s32 dobj, s32 part) {
    f32 r0;
    f32 r;
    ModelBounds *b;

    body->dobj = dobj;
    body->part = part;
    b = &(**(ModelPart ***)uvFtGetData('UVMD', D_udyn_B001D4->unk18(dobj)))[part].bounds;
    body->unk138 = D_udyn_B001D0->sqrtF(b->min.x * b->min.x + b->min.y * b->min.y + b->min.z * b->min.z);
    r = D_udyn_B001D0->sqrtF(b->max.x * b->max.x + b->max.y * b->max.y + b->max.z * b->max.z);
    if (body->unk138 < r) {
        body->unk138 = r;
    }
}

s32 func_udyn_118C8(DynBody *body) {
    return body->dobj;
}

void func_udyn_118D0(DynBody *body, f32 dt) {
    if (body->unk1A4 == 0) {
        if (body->unk1A2 != 0 && body->unk4 == 1) {
            func_udyn_00A14(&body->mtx, &body->prevMtx, &body->localVel, &body->vel, &body->angVel, &body->prevVel, &body->prevAngVel, dt);
        }
        body->unk1A4 = 1;
    }
}

void func_udyn_11954(DynBody *body) {
    if (body->unk1A2 != 0) {
        D_udyn_B001C4->copy(&body->prevAngVel, &body->angVel);
        D_udyn_B001C4->copy(&body->prevLocalVel, &body->localVel);
        D_udyn_B001C4->copy(&body->prevVel, &body->vel);
        D_udyn_B001C0->copy(&body->prevMtx, &body->mtx);
        D_udyn_B001C4->copy(&body->unk124, &body->unk118);
    }
    body->unk1A2 = 0;
    body->unk1A4 = 0;
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(UdynInterface *);
} D_udyn_D0000C = { 0x17C, 0, func_udyn_00000 };

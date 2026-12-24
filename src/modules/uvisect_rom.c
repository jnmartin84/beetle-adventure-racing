// uvisect_rom.o: engine intersection queries (isct): query objects that test a shape (a list of
// segments or a sphere) placed by a matrix against the terrain (TERR), the display objects (DOBJ)
// and extra spheres, and keep the sorted hits. New in Beetle (Pilotwings 64 has no counterpart;
// the low-level tests live in uvintersect_rom.o).
// Every function is C.
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    f32 m[4][4];
} Mtx4F;

// segment owned by the caller: two end points and surface flags
typedef struct {
    Vec3F p0;  // 0x00
    Vec3F p1;  // 0x0C
    s32 flags; // 0x18
} IsctSeg;

// segment end points moved by the query matrix
typedef struct {
    Vec3F p0;  // 0x00
    Vec3F p1;  // 0x0C
    s32 unk18;
} IsctSegXf; // size 0x1C

typedef struct {
    s32 count;          // 0x008
    IsctSeg *src[20];   // 0x00C
    IsctSegXf xf[20];   // 0x05C
    s32 mode[20];       // 0x28C
} IsctSegList;

typedef struct {
    Vec3F center; // 0x08
    f32 radius;   // 0x14
    Vec3F world;  // 0x18: center moved by the query matrix
} IsctSphere;

typedef struct {
    s32 id;   // 0x000
    s32 type; // 0x004: 0 segment list, 1 sphere
    union {
        IsctSegList segs;
        IsctSphere sphere;
    } u;      // 0x008
    u8 pad2DC[0x6C];
} IsctShape; // size 0x348

// extra collision primitive: a triangle, or a model placed by a matrix
typedef struct {
    Vec3F v[3];    // 0x00: triangle corners
    Vec3F normal;  // 0x24
    Mtx4F mtx;     // 0x30
    s32 flags;     // 0x70: bit 0 triangle
    s32 surface;   // 0x74
} IsctPrim; // size 0x78

// a capsule contact of uvdyn_rom.o (its DynContact), tested through interface slot 0xC4
typedef struct {
    s32 id;      // 0x00
    s32 surface; // 0x04
    Vec3F p0;    // 0x08
    Vec3F p1;    // 0x14
    f32 unk20;   // 0x20: length of p0 - p1
    f32 unk24;   // 0x24
} IsctCapsule; // size 0x28

// an axis-aligned box: minimum corner, then maximum corner
typedef struct {
    f32 x0, y0, z0; // 0x00
    f32 x1, y1, z1; // 0x0C
} IsctBox;

struct IsctResults;

typedef struct {
    void *src;      // 0x00: IsctSeg or IsctSphere
    s32 type;       // 0x04: 0 segment, 1 sphere
    s32 kind;       // 0x08: 1 terrain, 2 display object, 4 ground plane, 8 terrain or extra primitive
    s32 unk0C;      // id of the object hit
    u32 unk10;      // flags (u32: a constant stored here is not shared with an s32 store)
    Vec3F pos;      // 0x14
    Vec3F point;    // 0x20: segment point at t (func_isct_03E94)
    f32 t;          // 0x2C: position along the segment
    f32 unk30;
    Vec3F normal;   // 0x34
    Vec3F unk40;    // 0x40: normal moved by a matrix (func_isct_03E94)
    s16 unk4C;      // set once unk40 is valid
    s16 unk4E;
    s32 surface;    // 0x50
    struct IsctResults *owner; // 0x54
} IsctHit; // size 0x58

typedef struct IsctResults {
    s32 count;             // 0x000
    IsctHit hits[40];      // 0x004
    struct IsctObj *owner; // 0xDC4
    s32 segIdx[40];        // 0xDC8
} IsctResults;

typedef struct IsctObj {
    s32 id;           // 0x000
    s32 unk04;
    s32 dobj;         // 0x008: display object id, 0xFFFF for none
    s32 unk0C;
    u8 flags;         // 0x010
    u8 unk11;
    u16 unk12;
    u16 unk14;
    u16 unk16;
    IsctShape *shape; // 0x018
    IsctResults res;  // 0x01C
    Mtx4F mtx;        // 0xE84
    Vec3F unkEC4;     // 0xEC4
    u8 padED0[0x10];
    s32 unkEE0[5];
    f32 unkEF4[5];
    s16 unkF08[5];
    u16 unkF12;
} IsctObj; // size 0xF14

// the part of a UVMD file (display object model) this module reads
typedef struct {
    u8 pad0[0x20];
    f32 *unk20;
} IsctModelData;

// FMTX module interface (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void *unk00[3];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[14];
    void (*localToWorld)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unk4C[25];
    void (*unkB0)();
} FmtxInterface;

// FVEC module interface (uvfvec_rom.o), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*unk04)(Vec3F *, f32, f32, f32);
    s32 (*normal)(Vec3F *, Vec3F *);
    f32 (*length)(Vec3F *);
    f32 (*unk10)(Vec3F *);
    f32 (*unk14)(Vec3F *, Vec3F *);
    f32 (*dot)(Vec3F *, Vec3F *);
    void (*copy)(Vec3F *, Vec3F *);
    f32 (*scalarProj)(Vec3F *, Vec3F *);
    void (*cross)(Vec3F *, Vec3F *, Vec3F *);
    void (*add)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk2C)(Vec3F *, Vec3F *, Vec3F *);
    void (*unk30)(Vec3F *, Vec3F *, f32, Vec3F *);
    void (*unk34)(Vec3F *, Vec3F *, Vec3F *);
    void (*mul)(Vec3F *, Vec3F *, f32);
} FvecInterface;

// MATH module interface (uvmath_rom.o), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
    f32 (*unk10)(f32);
    f32 (*length2D)(f32, f32);
    f32 (*length3D)(f32, f32, f32);
    f32 (*unk1C)(f32);
    f32 (*unk20)(f32);
    f32 (*atan2F)(f32, f32);
} MathInterface;

// DOBJ module interface (uvdobj_rom.o), as far as this module uses it
typedef struct {
    void *unk00[6];
    u16 (*unk18)(s32);
    void *unk1C[4];
    void (*unk2C)(s32, s32);
    void *unk30;
    s32 (*unk34)(s32);
    void *unk38[6];
    s32 (*unk50)(f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
    s32 (*unk54)(f32, f32, f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
} DobjInterface;

// TERR module interface (uvterra_rom.o), as far as this module uses it
typedef struct {
    void *unk00[5];
    void (*unk14)(s32, s32, f32, f32, f32 *, Vec3F *);
    void (*unk18)(s32, s32, Vec3F *);
    s32 (*unk1C)();
    s32 (*unk20)(s32, f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
    void *unk24;
    s32 (*unk28)(s32, f32, f32, s32 **);
    s32 (*unk2C)(s32, f32, f32, f32, f32, f32, f32, s32 **, f32 **);
    void *unk30;
    s32 (*unk34)();
    void *unk38[19];
    u16 (*unk84)(s32);
    void *unk88[2];
    s32 (*unk90)(s32, f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
    s32 (*unk94)(s32, f32, f32, f32, f32, f32, f32, s32 **, f32 **, Vec3F **);
} TerrInterface;

// TEXT module interface (uvtexture_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    u16 (*unk04)(s32);
    s32 (*unk08)(s32, f32 *, f32 *);
} TextInterface;

// ISCT module interface (uvintersect_rom.o), as far as this module uses it
typedef struct {
    void *unk00[16];
    s32 (*unk40)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32 *, Vec3F *);
} IsctInterface;

// MODL module interface (uvmodel_rom.o), as far as this module uses it
typedef struct {
    void *unk00[12];
    s32 (*unk30)(f32, f32, f32, f32, f32, f32, void *, f32 *, f32 *, s16 *, s16 *);
} ModlInterface;

// QERY module interface (uvquery_rom.o), as far as this module uses it
typedef struct {
    void *unk00[7];
    s32 *(*unk1C)(void);
} QeryInterface;

// interface table this module fills (COMM header size 0x100)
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
} IsctModInterface;

// initialized data (the module descriptor is the last .data object, at the end of the file)
u16 D_isct_D00000[] = { 1, 1, 2 }; // unused
static f32 D_isct_D00008 = -1.0f;
static s32 D_isct_D0000C = 0; // entries in D_isct_B000F4
static s32 D_isct_D00010 = 0;

static IsctShape *D_isct_B00000[20]; // shapes
static u16 D_isct_B00050;            // shape count
static s32 D_isct_B00054;            // unused
static IsctObj *D_isct_B00058[20];   // query objects
static u16 D_isct_B000A8;            // query object count
static s32 D_isct_B000AC;            // excluded terrain texture count
static s32 D_isct_B000B0[5];         // excluded terrain textures
static u16 D_isct_B000C4;
static s32 D_isct_B000C8[6];
static f32 D_isct_B000E0[5];
static s32 *D_isct_B000F4;           // excluded display objects
static u16 D_isct_B000F8;
static u16 D_isct_B000FA;
static IsctPrim *D_isct_B000FC;
static s32 *D_isct_B00100;
static u16 D_isct_B00104;
static u16 D_isct_B00106;
static IsctPrim *D_isct_B00108;
static s32 *D_isct_B0010C;
static s32 D_isct_B00110;            // extra primitive count
static IsctPrim *D_isct_B00114;      // extra primitives
static s32 *D_isct_B00118;
static s32 *D_isct_B0011C;
static s32 D_isct_B00120[96];        // hit ids
static Vec3F D_isct_B002A0[96];      // hit normals
static f32 D_isct_B00720[96];        // hit positions along the segment
static s32 D_isct_B008A0[48];        // hit flags
static s32 D_isct_B00960[48];        // hit surfaces
static FmtxInterface *D_isct_B00A20;
static FvecInterface *D_isct_B00A24;
static MathInterface *D_isct_B00A28;
static DobjInterface *D_isct_B00A2C;
static TerrInterface *D_isct_B00A30;
static TextInterface *D_isct_B00A34;
static IsctInterface *D_isct_B00A38;
static ModlInterface *D_isct_B00A3C;
static QeryInterface *D_isct_B00A40;

void func_isct_00000(IsctModInterface *iface);
void func_isct_003CC(void);
IsctObj *func_isct_00450(void);
void func_isct_004F8(IsctObj *obj);
void func_isct_005D0(IsctObj *obj, s32 which, f32 value);
f32 func_isct_007F0(IsctObj *obj, s32 which);
void func_isct_00898(IsctObj *obj, s32 which, f32 x, f32 y, f32 z);
void func_isct_00920(IsctObj *obj, s32 which, f32 value);
void func_isct_00930(IsctObj *obj, s32 which, Vec3F *v);
void func_isct_009A0(IsctObj *obj, s32 which, Mtx4F *m);
void func_isct_009F0(IsctObj *obj, s32 which, f32 value);
void func_isct_009FC(IsctObj *obj, s32 which, Mtx4F *m);
void func_isct_00A40(IsctObj *obj, IsctShape *shape);
IsctShape *func_isct_00B80(IsctObj *obj);
IsctResults *func_isct_00B88(IsctObj *obj);
void func_isct_00B90(IsctObj *obj, s32 dobj);
s32 func_isct_00B98(IsctObj *obj);
void func_isct_00BA0(s32 count, IsctPrim *prims, s32 *ids, s32 *flags);
void func_isct_00BC4(s32 mode, u16 start, u16 end, IsctPrim *prims, s32 *ids);
void func_isct_00C8C(IsctObj *obj);
void func_isct_00DC0(IsctObj *obj);
s32 func_isct_013B0(IsctSeg *seg, IsctHit *hit, IsctResults *res, s32 idx);
void func_isct_013F0(IsctObj *obj, u16 kind);
s32 func_isct_014FC(IsctSeg *seg, s32 mask, s32 dobj, s32 arg3, IsctHit *hit);
s32 func_isct_01558(Vec3F *p1, Vec3F *p0, s32 flags, s32 mask, s32 dobj, s32 arg5, IsctHit *hit);
s32 func_isct_017D8(Vec3F *p0, Vec3F *p1, s32 mask, s32 dobj, s32 terr, s32 **ids, f32 **ts, Vec3F **normals);
u16 func_isct_01DA4(Vec3F *p1, Vec3F *p0, s32 flags, IsctHit *hit, u16 mode);
u16 func_isct_024AC(Vec3F *p1, Vec3F *p0, s32 flags, s32 terr, IsctHit *hit, u16 mode);
s32 func_isct_02AC8(s32 arg0);
s32 func_isct_02B5C(Vec3F *a, Vec3F *b, s32 flags, s32 terr, IsctHit *hit, u16 mode);
s32 func_isct_03054(Vec3F *a, Vec3F *b, IsctHit *hit);
void func_isct_0318C(IsctHit *hit, s32 kind, s32 arg2, f32 t, Vec3F *pos, Vec3F *normal);
s32 func_isct_03208(IsctHit *hit, Vec3F *c);
s32 func_isct_0344C(IsctHit *hit, Vec3F *c, s32 arg2);
s32 func_isct_036A8(IsctHit *hit, Vec3F *c, s32 arg2);
s32 func_isct_0397C(IsctHit *hit, Vec3F *c);
u16 func_isct_03AB4(Vec3F *out, s32 arg1, s32 arg2, s32 arg3);
void func_isct_03CAC(u16 count, s32 *list);
void func_isct_03CC8(s32 arg0);
void func_isct_03D2C(s32 arg0);
s32 func_isct_03D70(s32 idx);
s32 func_isct_03DA0(void);
s32 func_isct_03DAC(u16 idx, s32 *arg1, f32 *arg2);
u16 func_isct_03E00(void);
f32 func_isct_03E0C(void);
void func_isct_03E18(f32 value);
s32 func_isct_03E24(s32 arg0, s32 arg1, u16 arg2);
void func_isct_03E80(IsctObj *obj, u8 flags);
u8 func_isct_03E8C(IsctObj *obj);
void func_isct_03E94(IsctHit *hit, Mtx4F *m);
s32 func_isct_03F38(IsctHit *hit, Vec3F *from, s32 arg2);
void func_isct_04100(IsctSeg *seg, Vec3F *arg1, Vec3F *arg2, Vec3F *out);
void func_isct_04200(IsctHit *dst, IsctHit *src);
void func_isct_0423C(s32 *surf, f32 *height, Vec3F *normal, Vec3F *p, s32 dobj, s32 arg5, s32 mask, f32 depth);
s32 func_isct_045A8(s32 *surf, f32 *height, Vec3F *normal, s32 arg3, Vec3F *p, s32 arg5);
s32 func_isct_048DC(IsctSeg *seg, s32 mask, s32 arg2, s32 dobj, IsctHit *out);
s32 func_isct_04A34(IsctHit *dst, f32 *best, IsctHit *hit);
s32 func_isct_04A7C(IsctResults *res, f32 s, Vec3F *normal, f32 t);
s32 func_isct_04D74(s32 mask, Vec3F *p0, Vec3F *p1, s32 **ids, f32 **ts, Vec3F **points, s32 **flags, s32 **surfaces);
s32 func_isct_04ED4(Vec3F *p0, Vec3F *p1, s32 **ids, f32 **ts, Vec3F **points, s32 **flags, s32 **surfaces, s32 start);
void func_isct_05124(s32 *count, IsctPrim *prim, Vec3F *p0, Vec3F *p1, s32 *id, s32 *flags);
void func_isct_054F4(IsctPrim *prim, s16 axis, Vec3F *out);
s32 func_isct_05620(Vec3F *box, Vec3F *p);
s32 func_isct_05698(Mtx4F *m, f32 x, f32 y, Vec3F *n);
s32 func_isct_05794(IsctBox *box, IsctCapsule *c, Mtx4F *mtx, Mtx4F *inv, Mtx4F *delta, IsctHit *hit);
s32 func_isct_05C8C(Vec3F *base, f32 a, f32 b, Vec3F *p, Vec3F *q, Vec3F *dir, Vec3F *n, f32 k1, f32 k2, f32 k3, IsctHit *hit);
s32 func_isct_05EDC(IsctBox *box, Vec3F *base, f32 a, f32 b, Vec3F *p, Vec3F *q, Vec3F *dir, Vec3F *n, f32 k1, f32 k2,
                    f32 k3, IsctHit *hit, u32 *face, u16 mode);
void func_isct_071E4(void);
IsctShape *func_isct_071F0(void);
void func_isct_07250(IsctShape *shape);
void func_isct_07328(IsctShape *shape, s32 which, f32 value);
f32 func_isct_07354(IsctShape *shape, s32 which);
void func_isct_07398(IsctShape *shape, IsctSeg *seg, s32 mode);
void func_isct_0740C(IsctShape *shape, IsctSeg *seg);
void func_isct_07468(IsctShape *shape, s32 idx, s32 mode);
IsctSeg *func_isct_074A0(IsctShape *shape, s32 idx);
s32 func_isct_074F0(IsctShape *shape);
IsctSphere *func_isct_07520(IsctShape *shape);
void func_isct_07554(IsctShape *shape, s32 idx, Vec3F *p0, Vec3F *p1);
void func_isct_075E8(IsctShape *shape, s32 idx, s32 which, Vec3F *v);

// IDO's assembler breaks scheduling ties by source line: the 'FMTX' tag load lands in the ROM's
// slot (after the last table address) only when the lookup carries the line of the first table
// store; the second #line restores real numbering.
void func_isct_00000(IsctModInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unkE8 = (void *)func_isct_074F0;
    iface->unkEC = (void *)func_isct_07520;
    iface->unk04 = (void *)func_isct_00450;
    iface->unk08 = (void *)func_isct_004F8;
    iface->unk0C = (void *)func_isct_005D0;
    iface->unk10 = (void *)func_isct_007F0;
    iface->unk14 = (void *)func_isct_00898;
    iface->unk18 = (void *)func_isct_00920;
    iface->unk1C = (void *)func_isct_00930;
    iface->unk20 = (void *)func_isct_009A0;
    iface->unk24 = (void *)func_isct_009F0;
    iface->unk00 = (void *)func_isct_003CC;
    iface->unk50 = (void *)func_isct_014FC;
    iface->unk54 = (void *)func_isct_01558;
    iface->unkA0 = (void *)func_isct_0423C;
    iface->unk58 = (void *)func_isct_017D8;
    iface->unkA4 = (void *)func_isct_045A8;
    iface->unk5C = (void *)func_isct_03AB4;
    iface->unkF0 = (void *)func_isct_07554;
    iface->unkA8 = (void *)func_isct_048DC;
    iface->unk60 = (void *)func_isct_03CAC;
    iface->unkF4 = (void *)func_isct_075E8;
    iface->unkAC = (void *)func_isct_04A34;
    iface->unk64 = (void *)func_isct_03CC8;
    iface->unkB0 = (void *)func_isct_04D74;
    iface->unk68 = (void *)func_isct_03D2C;
    iface->unkB4 = (void *)func_isct_04ED4;
    iface->unk6C = (void *)func_isct_03D70;
    iface->unkB8 = (void *)func_isct_054F4;
    iface->unk70 = (void *)func_isct_03DA0;
    iface->unkBC = (void *)func_isct_05620;
    iface->unk74 = (void *)func_isct_03DAC;
    iface->unkC0 = (void *)func_isct_05698;
    iface->unkC4 = (void *)func_isct_05794;
    iface->unk28 = (void *)func_isct_009FC;
    iface->unk2C = (void *)func_isct_00A40;
    iface->unk30 = (void *)func_isct_00B80;
    iface->unk78 = (void *)func_isct_03E00;
    iface->unk34 = (void *)func_isct_00B88;
    iface->unk7C = (void *)func_isct_03E0C;
    iface->unkC8 = (void *)func_isct_071F0;
    iface->unk38 = (void *)func_isct_00B90;
    iface->unk80 = (void *)func_isct_03E18;
    iface->unkCC = (void *)func_isct_07250;
    iface->unk3C = (void *)func_isct_00B98;
    iface->unk84 = (void *)func_isct_03E24;
    iface->unkD0 = (void *)func_isct_07328;
    iface->unk40 = (void *)func_isct_00BA0;
    iface->unk88 = (void *)func_isct_03E80;
    iface->unkD4 = (void *)func_isct_07354;
    iface->unk44 = (void *)func_isct_00BC4;
    iface->unk8C = (void *)func_isct_03E8C;
    iface->unkD8 = (void *)func_isct_07398;
    iface->unk48 = (void *)func_isct_00DC0;
    iface->unk90 = (void *)func_isct_03E94;
    iface->unkDC = (void *)func_isct_0740C;
    iface->unk4C = (void *)func_isct_013F0;
    iface->unk94 = (void *)func_isct_03F38;
    iface->unkE0 = (void *)func_isct_07468;
    iface->unk98 = (void *)func_isct_04100;
    iface->unkE4 = (void *)func_isct_074A0;
    iface->unk9C = (void *)func_isct_04200;
#line 413
    D_isct_B00A20 = uvModuleGet('FMTX');
#line 478
    D_isct_B00A24 = uvModuleGet('FVEC');
    D_isct_B00A28 = uvModuleGet('MATH');
    D_isct_B00A2C = uvModuleGet('DOBJ');
    D_isct_B00A30 = uvModuleGet('TERR');
    D_isct_B00A34 = uvModuleGet('TEXT');
    D_isct_B00A38 = uvModuleGet('ISCT');
    D_isct_B00A3C = uvModuleGet('MODL');
    D_isct_B00A40 = uvModuleGet('QERY');
    D_isct_B000A8 = 0;
    func_isct_071E4();
}

void func_isct_003CC(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('FVEC');
    uvModuleRelease('MATH');
    uvModuleRelease('DOBJ');
    uvModuleRelease('TERR');
    uvModuleRelease('TEXT');
    uvModuleRelease('ISCT');
    uvModuleRelease('MODL');
    uvModuleRelease('QERY');
}

IsctObj *func_isct_00450(void) {
    u16 i;
    IsctObj *obj;

    obj = _uvMemAllocAlign8(sizeof(IsctObj));
    uvMemSet(obj, 0, sizeof(IsctObj));
    D_isct_B00058[D_isct_B000A8] = obj;
    obj->id = D_isct_B000A8;
    D_isct_B000A8++;
    func_isct_00B90(obj, 0xFFFF);
    obj->res.owner = obj;
    for (i = 0; i < 40; i++) {
        obj->res.hits[i].owner = &obj->res;
    }
    return obj;
}

void func_isct_004F8(IsctObj *obj) {
    u16 i;
    u16 j;

    for (i = 0; i < D_isct_B000A8; i++) {
        if (obj == D_isct_B00058[i]) {
            break;
        }
    }
    if (i != D_isct_B000A8) {
        _uvMemFree(obj);
        D_isct_B000A8--;
        for (j = i; j < D_isct_B000A8; j++) {
            D_isct_B00058[j] = D_isct_B00058[j + 1];
            D_isct_B00058[j]->id = j;
        }
    }
}

void func_isct_005D0(IsctObj *obj, s32 which, f32 value) {
    IsctSegList *segs;
    IsctSeg *seg;
    u16 i;

    if (obj != NULL) {
        switch (which) {
            case 1:
                obj->unk12 = value;
                segs = &obj->shape->u.segs;
                if (obj->unk12 == 0 && obj->shape != NULL) {
                    for (i = 0; i < segs->count; i++) {
                        seg = segs->src[i];
                        D_isct_B00A24->copy(&segs->xf[i].p0, &seg->p0);
                        D_isct_B00A24->copy(&segs->xf[i].p1, &seg->p1);
                    }
                }
                break;
            case 2:
                obj->unk14 = value;
                break;
            case 5:
                obj->unk0C = value;
                break;
        }
    }
}

f32 func_isct_007F0(IsctObj *obj, s32 which) {
    if (obj == NULL) {
        return -1.0f;
    }
    switch (which) {
        case 3:
            return obj->unk12;
        case 2:
            return obj->unk14;
        case 5:
            return obj->unk0C;
    }
    return -1.0f;
}

void func_isct_00898(IsctObj *obj, s32 which, f32 x, f32 y, f32 z) {
    Vec3F *v;

    if (obj != NULL) {
        v = (Vec3F *)&x;
        switch (which) {
            case 3:
                obj->mtx.m[3][0] = v->x;
                obj->mtx.m[3][1] = v->y;
                obj->mtx.m[3][2] = v->z;
                func_isct_00C8C(obj);
                break;
            case 4:
                D_isct_B00A24->copy(&obj->unkEC4, v);
                break;
        }
    }
}

void func_isct_00920(IsctObj *obj, s32 which, f32 value) {
    if (obj != NULL) {
        switch (which) {
            case 3:
                break;
            case 4:
                break;
        }
    }
}

void func_isct_00930(IsctObj *obj, s32 which, Vec3F *v) {
    if (obj != NULL) {
        switch (which) {
            case 3:
                v->x = obj->mtx.m[3][0];
                v->y = obj->mtx.m[3][1];
                v->z = obj->mtx.m[3][2];
                break;
            case 4:
                D_isct_B00A24->copy(v, &obj->unkEC4);
                break;
        }
    }
}

void func_isct_009A0(IsctObj *obj, s32 which, Mtx4F *m) {
    if (obj != NULL && which == 3) {
        D_isct_B00A20->copy(&obj->mtx, m);
        func_isct_00C8C(obj);
    }
}

void func_isct_009F0(IsctObj *obj, s32 which, f32 value) {
    if (obj != NULL && which == 3) {
    }
}

void func_isct_009FC(IsctObj *obj, s32 which, Mtx4F *m) {
    if (obj != NULL && which == 3) {
        D_isct_B00A20->copy(m, &obj->mtx);
    }
}

void func_isct_00A40(IsctObj *obj, IsctShape *shape) {
    IsctSegList *segs;
    IsctSeg *seg;
    u16 i;

    if (obj != NULL) {
        obj->shape = shape;
        if (obj->unk12 == 0 && obj->shape != NULL) {
            switch (shape->type) {
                case 0:
                    segs = &shape->u.segs;
                    for (i = 0; i < segs->count; i++) {
                        seg = segs->src[i];
                        D_isct_B00A24->copy(&segs->xf[i].p0, &seg->p0);
                        D_isct_B00A24->copy(&segs->xf[i].p1, &seg->p1);
                    }
                    break;
                case 1:
                    D_isct_B00A24->copy(&shape->u.sphere.world, &shape->u.sphere.center);
                    break;
            }
        }
        func_isct_00C8C(obj);
    }
}

IsctShape *func_isct_00B80(IsctObj *obj) {
    return obj->shape;
}

IsctResults *func_isct_00B88(IsctObj *obj) {
    return &obj->res;
}

void func_isct_00B90(IsctObj *obj, s32 dobj) {
    obj->dobj = dobj;
}

s32 func_isct_00B98(IsctObj *obj) {
    return obj->dobj;
}

void func_isct_00BA0(s32 count, IsctPrim *prims, s32 *ids, s32 *flags) {
    D_isct_B00110 = count;
    D_isct_B00114 = prims;
    D_isct_B00118 = ids;
    D_isct_B0011C = flags;
}

void func_isct_00BC4(s32 mode, u16 start, u16 end, IsctPrim *prims, s32 *ids) {
    if (mode == 2) {
        if (D_isct_D00010 == 1) {
            D_isct_D00010 = mode;
        } else {
            D_isct_D00010 = 1;
        }
    } else {
        D_isct_D00010 = mode;
    }
    switch (D_isct_D00010) {
        case 0:
            break;
        case 1:
            D_isct_B000F8 = start;
            D_isct_B000FA = end;
            D_isct_B000FC = prims;
            D_isct_B00100 = ids;
            break;
        case 2:
            D_isct_B00104 = start;
            D_isct_B00106 = end;
            D_isct_B00108 = prims;
            D_isct_B0010C = ids;
            break;
    }
}

void func_isct_00C8C(IsctObj *obj) {
    IsctSegList *segs;
    IsctSphere *sphere;
    IsctSeg *seg;
    u16 i;

    if (obj->unk12 == 1 && obj->shape != NULL) {
        switch (obj->shape->type) {
            case 0:
                segs = &obj->shape->u.segs;
                for (i = 0; i < segs->count; i++) {
                    seg = segs->src[i];
                    D_isct_B00A20->localToWorld(&obj->mtx, &segs->xf[i].p0, &seg->p0);
                    D_isct_B00A20->localToWorld(&obj->mtx, &segs->xf[i].p1, &seg->p1);
                }
                break;
            case 1:
                sphere = &obj->shape->u.sphere;
                D_isct_B00A20->localToWorld(&obj->mtx, &sphere->world, &sphere->center);
                break;
        }
    }
}

// Runs one query: its segment list or sphere against the selected targets.
void func_isct_00DC0(IsctObj *obj) {
    u8 state;
    IsctShape *shape;
    IsctSegList *segs;
    IsctSphere *sphere;
    IsctResults *res;
    IsctSeg *seg;
    IsctHit *hit;
    s32 mode;
    u16 found;
    u16 i;

    if (obj->dobj != 0xFFFF) {
        state = D_isct_B00A2C->unk34(obj->dobj);
        if (state & 1) {
            D_isct_B00A2C->unk2C(obj->dobj, state - 1);
        }
    }
    obj->res.count = 0;
    res = &obj->res;
    switch (obj->shape->type) {
        case 0:
            segs = &obj->shape->u.segs;
            for (i = 0; i < segs->count; i++) {
                seg = segs->src[i];
                if (!(seg->flags & 0x16) && segs->mode[i] != 3) {
                    if (segs->mode[i] == 2) {
                        mode = 1;
                    } else {
                        mode = 0;
                    }
                    res = &obj->res;
                    if (obj->unk14 == 0) {
                        found = 0;
                        hit = &res->hits[res->count];
                        hit->type = 0;
                        if (obj->flags & 2) {
                            found = func_isct_01DA4(&segs->xf[i].p1, &segs->xf[i].p0, seg->flags, hit, mode);
                            func_isct_013F0(obj, 2);
                            if (found) {
                                hit->src = seg;
                                res->segIdx[res->count] = i;
                                res->count++;
                            }
                        }
                        if (!found && (obj->flags & 8)) {
                            found = func_isct_024AC(&segs->xf[i].p1, &segs->xf[i].p0, seg->flags, obj->unk0C, hit, mode);
                            func_isct_013F0(obj, 8);
                            if (found) {
                                hit->src = seg;
                                res->segIdx[res->count] = i;
                                res->count++;
                            }
                        }
                        if (!found && (obj->flags & 1) &&
                            func_isct_02B5C(&segs->xf[i].p1, &segs->xf[i].p0, seg->flags, obj->unk0C, hit, mode)) {
                            hit->src = seg;
                            res->segIdx[res->count] = i;
                            res->count++;
                        } else if ((obj->flags & 4) && func_isct_03054(&segs->xf[i].p1, &segs->xf[i].p0, hit)) {
                            hit->src = seg;
                            res->segIdx[res->count] = i;
                            res->count++;
                        }
                    } else {
                        res = &obj->res;
                        if (obj->flags & 2) {
                            hit = &res->hits[res->count];
                            // The (u32) cast makes this argument a conversion of the loaded flags
                            // rather than the load itself, so the flags loaded at the loop top are
                            // kept in $t0 as in the ROM, not in $a2 (round 8).
                            found = func_isct_01DA4(&segs->xf[i].p1, &segs->xf[i].p0, (u32)seg->flags, hit, mode);
                            func_isct_013F0(obj, 2);
                            if (found && !func_isct_013B0(seg, hit, res, i)) {
                                return;
                            }
                        }
                        res = &obj->res;
                        if (obj->flags & 8) {
                            hit = &res->hits[res->count];
                            found = func_isct_024AC(&segs->xf[i].p1, &segs->xf[i].p0, seg->flags, obj->unk0C, hit, mode);
                            func_isct_013F0(obj, 8);
                            if (found && !func_isct_013B0(seg, hit, res, i)) {
                                return;
                            }
                        }
                        res = &obj->res;
                        if (obj->flags & 1) {
                            hit = &res->hits[res->count];
                            if (func_isct_02B5C(&segs->xf[i].p1, &segs->xf[i].p0, seg->flags, obj->unk0C, hit, mode) &&
                                !func_isct_013B0(seg, hit, res, i)) {
                                return;
                            }
                        }
                        res = &obj->res;
                        if (obj->flags & 4) {
                            hit = &res->hits[res->count];
                            if (func_isct_03054(&segs->xf[i].p1, &segs->xf[i].p0, hit) &&
                                !func_isct_013B0(seg, hit, res, i)) {
                                return;
                            }
                        }
                    }
                }
            }
            break;
        case 1:
            sphere = &obj->shape->u.sphere;
            hit = &res->hits[res->count];
            hit->type = 1;
            hit->src = sphere;
            hit->owner = res;
            if (obj->flags & 2) {
                func_isct_03208(hit, &sphere->world);
            }
            if (obj->flags & 8) {
                func_isct_0344C(hit, &sphere->world, obj->unk0C);
            }
            if (obj->flags & 1) {
                func_isct_036A8(hit, &sphere->world, obj->unk0C);
            }
            if (obj->flags & 4) {
                func_isct_0397C(hit, &sphere->world);
            }
            break;
    }
    if (obj->dobj != 0xFFFF) {
        D_isct_B00A2C->unk2C(obj->dobj, state);
    }
}

s32 func_isct_013B0(IsctSeg *seg, IsctHit *hit, IsctResults *res, s32 idx) {
    hit->type = 0;
    hit->src = seg;
    if (res->count < 40) {
        res->segIdx[res->count] = idx;
        res->count++;
        return 1;
    }
    return 0;
}

void func_isct_013F0(IsctObj *obj, u16 kind) {
    u16 i;
    u16 j;

    if (obj->unkF12 < 5 && D_isct_B000C4) {
        for (i = 0; i < D_isct_B000C4; i++) {
            for (j = 0; j < obj->unkF12; j++) {
                if (obj->unkEE0[j] == D_isct_B000C8[i]) {
                    break;
                }
            }
            if (j >= obj->unkF12) {
                obj->unkEE0[obj->unkF12] = D_isct_B000C8[i];
                obj->unkEF4[obj->unkF12] = D_isct_B000E0[i];
                obj->unkF08[obj->unkF12] = kind;
                obj->unkF12++;
            }
        }
    }
}

s32 func_isct_014FC(IsctSeg *seg, s32 mask, s32 dobj, s32 arg3, IsctHit *hit) {
    hit->src = seg;
    hit->type = 0;
    return func_isct_01558(&seg->p1, &seg->p0, seg->flags, mask, dobj, arg3, hit);
}

s32 func_isct_01558(Vec3F *p1, Vec3F *p0, s32 flags, s32 mask, s32 dobj, s32 arg5, IsctHit *hit) {
    u8 state;
    s32 ret;
    s32 unused;
    IsctHit tmp;

    ret = 0;
    tmp.type = hit->type;
    tmp.src = hit->src;
    if (mask & 2) {
        if (dobj != 0xFFFF) {
            state = D_isct_B00A2C->unk34(dobj);
            if (state & 1) {
                D_isct_B00A2C->unk2C(dobj, state - 1);
            }
        }
        ret = func_isct_01DA4(p1, p0, flags, hit, 0);
        if (dobj != 0xFFFF) {
            D_isct_B00A2C->unk2C(dobj, state);
        }
    }
    if (mask & 8) {
        if (ret == 0) {
            ret = func_isct_024AC(p1, p0, flags, arg5, hit, 0);
        } else if (func_isct_024AC(p1, p0, flags, arg5, &tmp, 0) && tmp.t < hit->t) {
            func_isct_04200(hit, &tmp);
        }
    }
    if (mask & 1) {
        if (ret == 0) {
            ret = func_isct_02B5C(p1, p0, flags, arg5, hit, 0);
        } else if (func_isct_02B5C(p1, p0, flags, arg5, &tmp, 0) && tmp.t < hit->t) {
            func_isct_04200(hit, &tmp);
        }
    }
    if (mask & 4) {
        if (ret == 0) {
            ret = func_isct_03054(p1, p0, hit);
        } else if (func_isct_03054(p1, p0, &tmp) && tmp.t < hit->t) {
            func_isct_04200(hit, &tmp);
        }
    }
    return ret;
}

s32 func_isct_017D8(Vec3F *p0, Vec3F *p1, s32 mask, s32 dobj, s32 terr, s32 **ids, f32 **ts, Vec3F **normals) {
    u8 state;
    s32 unused;
    s32 count;
    s32 n;
    s32 *tids;
    f32 *tts;
    Vec3F *tn;
    s32 i;

    count = 0;
    if (mask & 1) {
        n = D_isct_B00A30->unk2C(terr, p0->x, p0->y, p0->z, p1->x, p1->y, p1->z, &tids, &tts);
        for (i = 0; i < n; i++) {
            if (ids != NULL) {
                D_isct_B00120[i] = tids[i];
            }
            if (ts != NULL) {
                D_isct_B00720[i] = tts[i];
            }
            if (normals != NULL) {
                D_isct_B00A30->unk18(terr, D_isct_B00120[i], &D_isct_B002A0[i]);
            }
        }
        count = n;
    }
    if (mask & 8) {
        n = D_isct_B00A30->unk94(terr, p0->x, p0->y, p0->z, p1->x, p1->y, p1->z, &tids, &tts, &tn);
        for (i = 0; i < n; i++) {
            if (ids != NULL) {
                D_isct_B00120[count + i] = tids[i];
            }
            if (normals != NULL) {
                D_isct_B002A0[count + i] = tn[i];
            }
            if (ts != NULL) {
                D_isct_B00720[count + i] = tts[i];
            }
        }
        count += n;
    }
    if (mask & 2) {
        i = 0;
        if (dobj != 0xFFFF) {
            state = D_isct_B00A2C->unk34(dobj);
            if (state & 1) {
                D_isct_B00A2C->unk2C(dobj, state - 1);
            }
        }
        n = D_isct_B00A2C->unk54(p0->x, p0->y, p0->z, p1->x, p1->y, p1->z, &tids, &tts, &tn);
        if (dobj != 0xFFFF) {
            D_isct_B00A2C->unk2C(dobj, state);
        }
        for (i = 0; i < n; i++) {
            if (ids != NULL) {
                D_isct_B00120[count + i] = tids[i];
            }
            if (normals != NULL) {
                D_isct_B002A0[count + i] = tn[i];
            }
            if (ts != NULL) {
                D_isct_B00720[count + i] = tts[i];
            }
        }
        count += n;
    }
    if (ids != NULL) {
        *ids = D_isct_B00120;
    }
    if (normals != NULL) {
        *normals = D_isct_B002A0;
    }
    if (ts != NULL) {
        *ts = D_isct_B00720;
    }
    return count;
}

// Locals declared down to the last one kept in memory keep their frame words; the optimiser's
// temporaries sit below. The model lookup is two statements (the nested call claims one more
// temporary word) and `limit` is declared above `bflags`: together they give the ROM's 0xB0.
u16 func_isct_01DA4(Vec3F *a, Vec3F *b, s32 flags, IsctHit *hit, u16 mode) {
    s32 n;
    s32 *ids;
    f32 *ts;
    Vec3F *normals;
    s32 *hitFlags;
    s32 *surfs;
    s32 bestId;
    f32 best;
    Vec3F pos;
    Vec3F nrm;
    s32 i;
    f32 *limit;
    s32 bflags;
    s32 bsurf;
    s32 ok;
    f32 dir;
    f32 sum;
    u16 left;
    u16 unused;
    u16 bestIdx;

    D_isct_B000C4 = 0;
    switch (D_isct_D00010) {
        case 0:
            n = D_isct_B00A2C->unk54(a->x, a->y, a->z, b->x, b->y, b->z, &ids, &ts, &normals);
            break;
        case 1:
        default:
            n = func_isct_04ED4(a, b, &ids, &ts, &normals, &hitFlags, &surfs, -1);
            break;
        case 2:
            n = func_isct_04ED4(a, b, &ids, &ts, &normals, &hitFlags, &surfs,
                                func_isct_04ED4(a, b, &ids, &ts, &normals, &hitFlags, &surfs, -1));
            break;
    }
    if (n == 0) {
        return 0;
    }
    dir = 1.0f;
    if (mode) {
        sum = ts[0];
        for (i = 1; i < n; i++) {
            sum += ts[i];
        }
        sum /= n;
        if (sum < 0.5f) {
            dir = 0.0f;
        }
    }
    left = n;
    if (left != 0) {
        do {
            for (i = 0, best = dir; i < n; i++) {
                if ((dir == 1.0f && ts[i] <= best) || (dir == 0.0f && best <= ts[i])) {
                    best = ts[i];
                    bestId = ids[i];
                    nrm.x = normals[i].x;
                    nrm.y = normals[i].y;
                    nrm.z = normals[i].z;
                    if (D_isct_D00010 == 0) {
                        bflags = 0;
                        bsurf = 0;
                    } else {
                        bflags = hitFlags[i];
                        bsurf = surfs[i];
                    }
                    bestIdx = i;
                }
            }
            i = D_isct_B00A2C->unk18(bestId & 0xFFFFFF);
            limit = ((IsctModelData *)uvFtGetData('UVMD', i))->unk20;
            if (limit != NULL && (D_isct_D00008 < 0.0f || *limit < D_isct_D00008)) {
                ok = 1;
                if (D_isct_B000C4 < 5) {
                    for (i = 0; i < D_isct_B000C4; i++) {
                        if (bestId == D_isct_B000C8[i]) {
                            break;
                        }
                    }
                    if (i >= D_isct_B000C4) {
                        D_isct_B000C8[D_isct_B000C4] = bestId;
                        D_isct_B000E0[D_isct_B000C4] = best;
                        D_isct_B000C4++;
                    }
                }
                if (dir == 1.0f) {
                    ts[bestIdx] = 1.1f;
                } else {
                    ts[bestIdx] = -0.1f;
                }
                left--;
            } else {
                ok = 0;
            }
        } while (left && ok);
    }
    if (left == 0) {
        return 0;
    }
    pos.x = a->x + (b->x - a->x) * best;
    pos.y = a->y + (b->y - a->y) * best;
    pos.z = a->z + (b->z - a->z) * best;
    func_isct_0318C(hit, 2, bestId, best, &pos, &nrm);
    hit->unk10 = bflags;
    hit->surface = bsurf;
    return left;
}

// The frame words of the optimiser's temporaries sit below the named locals, in creation order:
// the model lookup is two statements so that the spill word of `flags & 1` lands at sp+0x4C.
u16 func_isct_024AC(Vec3F *a, Vec3F *b, s32 flags, s32 terr, IsctHit *hit, u16 mode) {
    s32 n;
    s32 *ids;
    f32 *ts;
    Vec3F *normals;
    s32 *surfs;
    s32 bestId;
    f32 best;
    s32 bsurf;
    Vec3F pos;
    Vec3F nrm;
    s32 i;
    s32 model;
    s32 ok;
    f32 dir;
    f32 sum;
    u16 left;
    u16 unused;
    u16 bestIdx;
    f32 *limit;

    D_isct_B000C4 = 0;
    if (flags & 1) {
        n = func_isct_04D74(2, a, b, &ids, &ts, &normals, NULL, &surfs);
    } else {
        n = D_isct_B00A30->unk94(terr, a->x, a->y, a->z, b->x, b->y, b->z, &ids, &ts, &normals);
    }
    if (n == 0) {
        return 0;
    }
    dir = 1.0f;
    if (mode) {
        sum = ts[0];
        for (i = 1; i < n; i++) {
            sum += ts[i];
        }
        sum /= n;
        if (sum < 0.5f) {
            dir = 0.0f;
        }
    }
    left = n;
    if (left != 0) {
        do {
            for (i = 0, best = dir; i < n; i++) {
                if ((dir == 1.0f && ts[i] <= best) || (dir == 0.0f && best <= ts[i])) {
                    best = ts[i];
                    bestId = ids[i];
                    nrm.x = normals[i].x;
                    nrm.y = normals[i].y;
                    nrm.z = normals[i].z;
                    if (flags & 1) {
                        bsurf = surfs[i];
                    } else {
                        bsurf = 0;
                    }
                    bestIdx = i;
                }
            }
            model = D_isct_B00A30->unk84(bestId & 0xFFFFFF);
            limit = ((IsctModelData *)uvFtGetData('UVMD', model))->unk20;
            if (limit != NULL && (D_isct_D00008 < 0.0f || *limit < D_isct_D00008)) {
                ok = 1;
                if (D_isct_B000C4 < 5) {
                    for (i = 0; i < D_isct_B000C4; i++) {
                        if (bestId == D_isct_B000C8[i]) {
                            break;
                        }
                    }
                    if (i >= D_isct_B000C4) {
                        D_isct_B000C8[D_isct_B000C4] = bestId;
                        D_isct_B000E0[D_isct_B000C4] = best;
                        D_isct_B000C4++;
                    }
                }
                if (dir == 1.0f) {
                    ts[bestIdx] = 1.1f;
                } else {
                    ts[bestIdx] = -0.1f;
                }
                left--;
            } else {
                ok = 0;
            }
        } while (left && ok);
    }
    if (left == 0) {
        return 0;
    }
    pos.x = a->x + (b->x - a->x) * best;
    pos.y = a->y + (b->y - a->y) * best;
    pos.z = a->z + (b->z - a->z) * best;
    func_isct_0318C(hit, 8, bestId, best, &pos, &nrm);
    hit->surface = bsurf;
    return left;
}

s32 func_isct_02AC8(s32 arg0) {
    s32 id;
    s32 i;

    id = D_isct_B00A34->unk04(arg0);
    if (id == 10 || id == 17 || id == 29) {
        return 1;
    }
    for (i = 0; i < D_isct_B000AC; i++) {
        if (arg0 == D_isct_B000B0[i]) {
            return 1;
        }
    }
    return 0;
}

s32 func_isct_02B5C(Vec3F *a, Vec3F *b, s32 flags, s32 terr, IsctHit *hit, u16 mode) {
    s32 n;
    s32 *ids;
    f32 *ts;
    Vec3F *points;
    s32 *surfs;
    s32 id;
    f32 best;
    Vec3F nrm;
    s32 bsurf;
    s32 i;
    f32 sum;
    f32 h;
    Vec3F d;
    f32 dir;
    f32 diff;
    Vec3F pos;
    f32 x;
    f32 y;
    s32 bestIdx;

    D_isct_B000C4 = 0;
    if (flags & 1) {
        n = func_isct_04D74(4, a, b, &ids, &ts, &points, NULL, &surfs);
    } else {
        n = D_isct_B00A30->unk2C(terr, a->x, a->y, a->z, b->x, b->y, b->z, &ids, &ts);
    }
    if (n == 0) {
        return n;
    }
    dir = 1.0f;
    if (mode) {
        sum = ts[0];
        for (i = 1; i < n; i++) {
            sum += ts[i];
        }
        sum /= n;
        if (sum < 0.5f) {
            dir = 0.0f;
        }
    }
    D_isct_B00A24->unk34(&d, b, a);
    bestIdx = -1;
    for (i = 0, best = dir; i < n; i++) {
        if (dir == 1.0f && best + 0.00001f < ts[i]) {
            continue;
        }
        if (dir == 0.0f && ts[i] < best - 0.00001f) {
            continue;
        }
        if (func_isct_02AC8(D_isct_B00A30->unk1C(terr, ids[i]) & 0xFFF)) {
            continue;
        }
        diff = (best < ts[i]) ? ts[i] - best : -(ts[i] - best);
        if (diff < 0.00001f) {
            if (flags & 1) {
                D_isct_B00A24->copy(&nrm, &points[i]);
            } else {
                x = ts[i] * d.x + a->x;
                y = ts[i] * d.y + a->y;
                h = ts[i] * d.z + a->z;
                D_isct_B00A30->unk14(terr, ids[i], x, y, &h, &nrm);
            }
            if (D_isct_B00A24->dot(&d, &nrm) > 0.0f) {
                continue;
            }
        }
        bestIdx = i;
        best = ts[i];
        if (flags & 1) {
            bsurf = surfs[i];
        } else {
            bsurf = 0;
        }
    }
    if (bestIdx == -1) {
        return 0;
    }
    id = ids[bestIdx];
    pos.x = x = a->x + d.x * best;
    pos.y = y = a->y + d.y * best;
    pos.z = h = a->z + d.z * best;
    if (flags & 1) {
        D_isct_B00A24->copy(&nrm, &points[bestIdx]);
    } else {
        D_isct_B00A30->unk14(terr, id, x, y, &h, &nrm);
    }
    func_isct_0318C(hit, 1, id, best, &pos, &nrm);
    hit->surface = bsurf;
    return n;
}

s32 func_isct_03054(Vec3F *a, Vec3F *b, IsctHit *hit) {
    f32 d;
    f32 t;
    Vec3F pos;
    Vec3F normal;
    s32 pad[2];

    D_isct_B000C4 = 0;
    if (b->z * a->z > 0.0f) {
        return 0;
    }
    d = b->z - a->z;
    if (d != 0.0f) {
        if (b->z <= 0.0f) {
            t = -a->z / d;
        }
        if (a->z <= 0.0f) {
            t = 1.0f - b->z / d;
        }
    } else {
        t = 0.0f;
    }
    pos.x = a->x + (b->x - a->x) * t;
    pos.y = a->y + (b->y - a->y) * t;
    pos.z = a->z + (b->z - a->z) * t;
    normal.x = 0.0f;
    normal.y = 0.0f;
    normal.z = 1.0f;
    func_isct_0318C(hit, 4, -1, t, &pos, &normal);
    return 1;
}

void func_isct_0318C(IsctHit *hit, s32 kind, s32 arg2, f32 t, Vec3F *pos, Vec3F *normal) {
    hit->kind = kind;
    hit->unk0C = arg2;
    hit->t = t;
    D_isct_B00A24->copy(&hit->normal, normal);
    D_isct_B00A24->copy(&hit->pos, pos);
    hit->unk4C = 0;
}

s32 func_isct_03208(IsctHit *hit, Vec3F *c) {
    s32 n;
    s32 i;
    s32 *ids;
    s32 *q;
    f32 *ts;
    Vec3F *normals;
    Vec3F pos;
    f32 t;
    f32 s;
    f32 r;
    s32 found;
    IsctSphere *sphere;
    IsctResults *res;

    sphere = hit->src;
    res = hit->owner;
    r = sphere->radius;
    found = 0;
    n = D_isct_B00A2C->unk50(c->x, c->y, c->z, r, &ids, &ts, &normals);
    if (n == 0) {
        return 0;
    }
    q = D_isct_B00A40->unk1C();
    i = 0;
    if (n > 0) {
        do {
            t = ts[i];
            s = D_isct_B00A28->sqrtF(1.0 - t * t);
            if (func_isct_04A7C(res, s, &normals[i], t)) {
                found++;
                D_isct_B00A24->mul(&pos, &normals[i], t * r);
                D_isct_B00A24->add(&pos, c, &pos);
                func_isct_0318C(hit, 2, ids[i], t, &pos, &normals[i]);
                hit->unk10 = q[i];
                hit->unk30 = s;
                res->count++;
                hit = &res->hits[res->count];
                hit->type = 1;
                hit->src = sphere;
                hit->owner = res;
            }
            i++;
        } while (i != n);
    }
    return found;
}

s32 func_isct_0344C(IsctHit *hit, Vec3F *c, s32 arg2) {
    s32 n;
    s32 i;
    s32 *ids;
    s32 *q;
    f32 *ts;
    Vec3F *normals;
    Vec3F pos;
    f32 t;
    f32 s;
    f32 r;
    s32 found;
    IsctSphere *sphere;
    IsctResults *res;

    sphere = hit->src;
    res = hit->owner;
    r = sphere->radius;
    found = 0;
    n = D_isct_B00A30->unk90(arg2, c->x, c->y, c->z, r, &ids, &ts, &normals);
    if (n == 0) {
        return 0;
    }
    q = D_isct_B00A40->unk1C();
    i = 0;
    if (n > 0) {
        do {
            t = ts[i];
            s = D_isct_B00A28->sqrtF(1.0f - t * t);
            if (func_isct_04A7C(res, s, &normals[i], t)) {
                found++;
                D_isct_B00A24->mul(&pos, &normals[i], ts[i] * r);
                D_isct_B00A24->add(&pos, c, &pos);
                func_isct_0318C(hit, 8, ids[i], ts[i], &pos, &normals[i]);
                hit->unk10 = q[i];
                hit->unk30 = s;
                res->count++;
                hit = &res->hits[res->count];
                hit->type = 1;
                hit->src = sphere;
                hit->owner = res;
            }
            i++;
        } while (i != n);
    }
    return found;
}

s32 func_isct_036A8(IsctHit *hit, Vec3F *c, s32 arg2) {
    s32 n;
    s32 i;
    s32 *ids;
    s32 *q;
    f32 *ts;
    Vec3F *normals;
    s32 tex;
    s32 j;
    s32 unused;
    Vec3F pos;
    f32 t;
    f32 s;
    f32 r;
    s32 found;
    IsctSphere *sphere;
    IsctResults *res;

    sphere = hit->src;
    res = hit->owner;
    r = sphere->radius;
    found = 0;
    n = D_isct_B00A30->unk20(arg2, c->x, c->y, c->z, r, &ids, &ts, &normals);
    if (n == 0) {
        return n;
    }
    q = D_isct_B00A40->unk1C();
    i = 0;
    if (n > 0) {
        do {
            if (q[i] & 2) {
                continue;
            }
            tex = D_isct_B00A30->unk1C(arg2, ids[i]) & 0xFFF;
            for (j = 0; j < D_isct_B000AC; j++) {
                if (tex == D_isct_B000B0[j]) {
                    break;
                }
            }
            if (j < D_isct_B000AC) {
                continue;
            }
            t = ts[i];
            s = D_isct_B00A28->sqrtF(1.0f - t * t);
            if (!func_isct_04A7C(res, s, &normals[i], t)) {
                continue;
            }
            found++;
            D_isct_B00A24->mul(&pos, &normals[i], ts[i] * r);
            D_isct_B00A24->add(&pos, c, &pos);
            func_isct_0318C(hit, 1, ids[i], ts[i], &pos, &normals[i]);
            hit->unk10 = q[i];
            hit->unk30 = s;
            res->count++;
            hit = &res->hits[res->count];
            hit->type = 1;
            hit->src = sphere;
            hit->owner = res;
        } while (++i != n);
    }
    return found;
}

s32 func_isct_0397C(IsctHit *hit, Vec3F *c) {
    Vec3F pos;
    Vec3F normal;
    f32 t;
    f32 s;
    IsctResults *res;
    IsctSphere *sphere;

    sphere = hit->src;
    res = hit->owner;
    if (sphere->radius < c->z) {
        return 0;
    }
    t = -c->z / sphere->radius;
    normal.y = 0.0f;
    normal.x = 0.0f;
    normal.z = 1.0f;
    s = D_isct_B00A28->sqrtF(1.0f - t * t);
    if (func_isct_04A7C(res, s, &normal, t)) {
        pos.z = 0.0f;
        pos.y = 0.0f;
        pos.x = 0.0f;
        func_isct_0318C(hit, 4, -1, t, &pos, &normal);
        hit->unk10 = 1;
        hit->unk30 = s;
        res->count++;
        hit = &res->hits[res->count];
        hit->type = 1;
        hit->src = sphere;
        hit->owner = res;
    }
    return 1;
}

u16 func_isct_03AB4(Vec3F *out, s32 arg1, s32 arg2, s32 arg3) {
    u16 tex;
    u16 ret;
    f32 len;
    f32 ang;
    f32 s[2];
    Vec3F dir;
    Vec3F a;
    Vec3F b;
    Vec3F c;
    f32 dx;
    f32 dy;
    Vec3F unused;

    tex = D_isct_B00A30->unk1C(arg1, arg2) & 0xFFF;
    ret = D_isct_B00A34->unk04(tex);
    if (D_isct_B00A34->unk08(tex, &s[0], &s[1])) {
        D_isct_B00A30->unk34(arg1, arg2, &a, &b, &c);
        dx = b.x - a.x;
        dy = b.y - a.y;
        len = D_isct_B00A28->sqrtF(dx * dx + dy * dy);
        if (len == 0.0f) {
            ang = 0.0f;
        } else {
            ang = D_isct_B00A28->atan2F(dy / len, dx / len);
        }
        out->x = s[0] * D_isct_B00A28->cosF(ang) + s[1] * D_isct_B00A28->sinF(ang);
        out->y = s[0] * D_isct_B00A28->sinF(ang) - s[1] * D_isct_B00A28->cosF(ang);
        out->x *= len;
        out->y *= len;
    }
    return ret;
}

void func_isct_03CAC(u16 count, s32 *list) {
    D_isct_D0000C = count;
    D_isct_B000F4 = list;
}

void func_isct_03CC8(s32 arg0) {
    u16 i;

    for (i = 0; i < D_isct_B000AC; i++) {
        if (arg0 == D_isct_B000B0[i]) {
            return;
        }
    }
    D_isct_B000B0[D_isct_B000AC] = arg0;
    D_isct_B000AC++;
}

void func_isct_03D2C(s32 arg0) {
    u16 i;

    for (i = 0; i < D_isct_B000AC; i++) {
        if (arg0 == D_isct_B000B0[i]) {
            break;
        }
    }
}

s32 func_isct_03D70(s32 idx) {
    if (D_isct_B000AC < idx) {
        return 0;
    }
    return D_isct_B000B0[idx];
}

s32 func_isct_03DA0(void) {
    return D_isct_B000AC;
}

s32 func_isct_03DAC(u16 idx, s32 *arg1, f32 *arg2) {
    if (D_isct_B000C4 < idx) {
        return 0;
    }
    *arg1 = D_isct_B000C8[idx];
    *arg2 = D_isct_B000E0[idx];
    return 1;
}

u16 func_isct_03E00(void) {
    return D_isct_B000C4;
}

f32 func_isct_03E0C(void) {
    return D_isct_D00008;
}

void func_isct_03E18(f32 value) {
    D_isct_D00008 = value;
}

s32 func_isct_03E24(s32 arg0, s32 arg1, u16 arg2) {
    if (arg2 == D_isct_B00A34->unk04(D_isct_B00A30->unk1C(arg0, arg1) & 0xFFF)) {
        return 1;
    }
    return 0;
}

void func_isct_03E80(IsctObj *obj, u8 flags) {
    obj->flags = flags;
}

u8 func_isct_03E8C(IsctObj *obj) {
    return obj->flags;
}

void func_isct_03E94(IsctHit *hit, Mtx4F *m) {
    Vec3F *p0;
    Vec3F *p1;
    f32 t;

    p0 = hit->src;
    t = hit->t;
    p1 = &((IsctSeg *)hit->src)->p1;
    hit->point.x = p1->x + (p0->x - p1->x) * t;
    hit->point.y = p1->y + (p0->y - p1->y) * t;
    hit->point.z = p1->z + (p0->z - p1->z) * t;
    D_isct_B00A20->unkB0(m, &hit->unk40, &hit->normal);
    hit->unk4C = 1;
}

s32 func_isct_03F38(IsctHit *hit, Vec3F *from, s32 arg2) {
    s32 surf;
    s32 ret;
    Vec3F d;
    s32 pad[2];

    switch (hit->kind) {
        case 1:
            surf = D_isct_B00A30->unk1C(arg2, hit->unk0C);
            if ((surf & 0x100000) || (surf & 0x80000)) {
                return 0;
            }
            break;
        case 2:
        case 8:
            if (hit->type == 0 && (((IsctSeg *)hit->src)->flags & 1)) {
                if (hit->unk10 & 0x20) {
                    return 0;
                }
                break;
            }
            return 0;
        case 4:
        default:
            return 0;
    }
    d.x = hit->pos.x - from->x;
    d.y = hit->pos.y - from->y;
    d.z = hit->pos.z - from->z;
    if (D_isct_B00A24->length(&d) < 0.02f) {
        return 0;
    }
    if (D_isct_B00A24->dot(&d, &hit->normal) > 0.0f) {
        hit->normal.x = -hit->normal.x;
        hit->normal.y = -hit->normal.y;
        hit->normal.z = -hit->normal.z;
        if (hit->type == 1) {
            hit->t = -hit->t;
        }
        return 1;
    }
    return 0;
}

void func_isct_04100(IsctSeg *seg, Vec3F *pt, Vec3F *n, Vec3F *out) {
    Vec3F dir;
    Vec3F *p;
    f32 d;

    dir.x = seg->p0.x - seg->p1.x;
    dir.y = seg->p0.y - seg->p1.y;
    dir.z = seg->p0.z - seg->p1.z;
    D_isct_B00A24->normal(&dir, &dir);
    d = D_isct_B00A24->dot(&dir, n);
    if (d > 0.0f) {
        p = &seg->p1;
    } else {
        d = -d;
        p = &seg->p0;
    }
    out->x = (pt->x - p->x) * d;
    out->y = (pt->y - p->y) * d;
    out->z = (pt->z - p->z) * d;
}

void func_isct_04200(IsctHit *dst, IsctHit *src) {
    *dst = *src;
}

// Vertical probe below p: display objects of two kinds (masks 2 and 8) through func_isct_014FC
// and the terrain (mask 1) through func_isct_045A8; the nearest hit gives the height, surface and
// normal, otherwise the ground plane. The folded `+ dobj * 0` makes the call result plus zero a
// two-use expression (stored to hC and tested) that the optimiser colours $v1 before the three
// flags, which then take $t0, $t1, $t2 and leave $v1 to p in the hit block, as in the ROM.
void func_isct_0423C(s32 *surf, f32 *height, Vec3F *normal, Vec3F *p, s32 dobj, s32 arg5, s32 mask, f32 depth) {
    IsctSeg seg;
    IsctHit hitB;
    IsctHit hitA;
    IsctHit hitC;
    IsctHit *best;
    s32 hA;
    s32 hB;
    s32 hC;
    f32 t;
    Vec3F pos;

    D_isct_B00A24->copy(&seg.p1, p);
    D_isct_B00A24->copy(&seg.p0, p);
    seg.flags = 0;
    seg.p0.z -= depth;
    hA = hB = hC = 0;
    if (mask & 2) {
        hA = func_isct_014FC(&seg, 2, dobj, arg5, &hitA);
    }
    if (mask & 8) {
        hB = func_isct_014FC(&seg, 8, dobj, arg5, &hitB);
    }
    if ((mask & 1) && (hC = func_isct_045A8(surf, height, normal, 0, p, arg5) + dobj * 0)) {
        if (!hA && !hB) {
            return;
        }
        t = (seg.p1.z - *height) / depth;
        pos.x = p->x;
        pos.y = p->y;
        pos.z = *height;
        func_isct_0318C(&hitC, 1, *surf, t, &pos, normal);
    }
    if (hA && !hB && !hC) {
        best = &hitA;
    } else if (!hA && hB && !hC) {
        best = &hitB;
    } else if (hA && hB) {
        best = (hitA.t < hitB.t) ? &hitA : &hitB;
        if (hC) {
            best = (hitC.t < best->t) ? &hitC : best;
        }
    } else if (hA && !hB && hC) {
        best = (hitA.t < hitC.t) ? &hitA : &hitC;
    } else if (!hA && hB && hC) {
        best = (hitB.t < hitC.t) ? &hitB : &hitC;
    } else {
        best = NULL;
    }
    if (best != NULL) {
        *height = seg.p1.z - best->t * depth;
        *surf = best->unk0C;
        func_isct_03F38(best, p, arg5);
        D_isct_B00A24->copy(normal, &best->normal);
        return;
    }
    *surf = 4;
    *height = 0.0f;
    normal->x = 0.0f;
    normal->y = 0.0f;
    normal->z = 1.0f;
}

// Ground height below or above a point: the nearest terrain triangle under p (mode 0), over p
// (mode 1), or whichever is closer (mode 2), from TERR slots 0x28 and 0x14.
s32 func_isct_045A8(s32 *surf, f32 *height, Vec3F *normal, s32 mode, Vec3F *p, s32 terr) {
    s32 *ids;
    u8 n;
    u8 i;
    f32 h;
    f32 above;
    f32 below;
    Vec3F nrm;
    Vec3F belowN;
    Vec3F aboveN;
    s32 belowId;
    s32 aboveId;
    f32 d1;
    f32 d2;

    // An empty block before the first statement (a compiled-out statement in the original,
    // INFERRED): without it the optimiser keeps `terr` and `normal` in callee-saved registers,
    // where the ROM reloads both from their argument homes.
    do {} while (0);
    n = D_isct_B00A30->unk28(terr, p->x, p->y, &ids);
    if (n == 0) {
        return 0;
    }
    above = 1000000.0f;
    below = -1000000.0f;
    h = -1500000.0f;
    for (i = 0; i < n; i++) {
        D_isct_B00A30->unk14(terr, ids[i], p->x, p->y, &h, &nrm);
        if (h <= p->z && below < h && h != -1500000.0f) {
            below = h;
            belowId = ids[i];
            belowN.x = nrm.x;
            belowN.y = nrm.y;
            belowN.z = nrm.z;
        }
        if (p->z <= h && h < above && h != -1500000.0f) {
            above = h;
            aboveId = ids[i];
            aboveN.x = nrm.x;
            aboveN.y = nrm.y;
            aboveN.z = nrm.z;
        }
    }
    if (mode == 2) {
        d1 = (p->z > below) ? p->z - below : -(p->z - below);
        d2 = (p->z > above) ? p->z - above : -(p->z - above);
        if (d1 < d2) {
            mode = 0;
        } else {
            mode = 1;
        }
    }
    if (mode == 0) {
        if (below == -1000000.0f) {
            normal->y = 0.0f;
            normal->x = 0.0f;
            normal->z = 1.0f;
            *height = 0.0f;
            return 0;
        }
        *surf = belowId;
        *height = below;
        normal->x = belowN.x;
        normal->y = belowN.y;
        normal->z = belowN.z;
        return 1;
    }
    if (mode == 1) {
        if (above == 1000000.0f) {
            return 0;
        }
        *surf = aboveId;
        *height = above;
        normal->x = aboveN.x;
        normal->y = aboveN.y;
        normal->z = aboveN.z;
        return 1;
    }
    return 0;
}

s32 func_isct_048DC(IsctSeg *seg, s32 mask, s32 arg2, s32 dobj, IsctHit *out) {
    f32 best;
    IsctHit hit;

    best = 1.1f;
    if ((mask & 2) && func_isct_014FC(seg, 2, dobj, arg2, &hit)) {
        func_isct_04A34(out, &best, &hit);
    }
    if ((mask & 8) && func_isct_024AC(&seg->p1, &seg->p0, seg->flags, arg2, &hit, 0)) {
        func_isct_04A34(out, &best, &hit);
    }
    if ((mask & 1) && func_isct_02B5C(&seg->p1, &seg->p0, seg->flags, arg2, &hit, 0)) {
        func_isct_04A34(out, &best, &hit);
    }
    if ((mask & 4) && func_isct_03054(&seg->p1, &seg->p0, &hit)) {
        func_isct_04A34(out, &best, &hit);
    }
    if (best <= 1.0f) {
        out->type = 0;
        out->src = seg;
        return 1;
    }
    return 0;
}

s32 func_isct_04A34(IsctHit *dst, f32 *best, IsctHit *hit) {
    if (hit->t < *best) {
        *best = hit->t;
        func_isct_04200(dst, hit);
        return 1;
    }
    return 0;
}

// The ROM stores the dropped hits in drop[] but compacts by idx[], which nothing writes: the
// original reads an uninitialised array. The declaration order places the frame (0x188, drop at
// sp+0x8C, idx at sp+0x130): a local declared before the last one kept in memory keeps its
// frame word even when it lives in a register.
s32 func_isct_04A7C(IsctResults *res, f32 s, Vec3F *normal, f32 t) {
    f32 d;
    f32 c;
    u16 idx[40];
    IsctHit *hit;
    IsctHit *drop[40];
    u16 n;
    u16 i;
    u16 k;

    n = 0;
    if (res->count != 0) {
        for (i = 0; i < res->count; i++) {
            hit = &res->hits[i];
            d = D_isct_B00A24->dot(normal, &hit->normal);
            if (d >= 0.0f) {
                c = D_isct_B00A28->sqrtF(1.0f - d * d);
                if (hit->t - t > 1e-5f) {
                    if (n == 0 && t * d + s * c < hit->t) {
                        return 0;
                    }
                } else if (t - hit->t > 1e-5f) {
                    if (hit->t * d + hit->unk30 * c < t) {
                        drop[n] = hit;
                        n++;
                    }
                } else if (n == 0) {
                    if (((d > 1.0f) ? (d - 1.0f) : -(d - 1.0f)) < 1e-5f) {
                        return 0;
                    }
                }
            }
        }
        if (n) {
            k = 1;
            for (i = idx[0]; i < res->count - n; i++) {
                while (k < n && i + k == idx[k]) {
                    k++;
                }
                func_isct_04200(&res->hits[i], &res->hits[i + k]);
            }
        }
        return 1;
    }
    return 1;
}

s32 func_isct_04D74(s32 mask, Vec3F *p0, Vec3F *p1, s32 **ids, f32 **ts, Vec3F **points, s32 **flags, s32 **surfaces) {
    u16 i;
    IsctPrim *prim;
    s32 *flag;
    s32 *id;
    s32 count;

    prim = D_isct_B00114;
    flag = D_isct_B0011C;
    id = D_isct_B00118;
    count = 0;
    for (i = 0; i < D_isct_B00110; i++) {
        if (*flag & mask) {
            func_isct_05124(&count, prim, p0, p1, id, flag);
        }
        prim++;
        flag++;
        id++;
    }
    if (count != 0) {
        if (ids != NULL) {
            *ids = D_isct_B00120;
        }
        if (points != NULL) {
            *points = D_isct_B002A0;
        }
        if (ts != NULL) {
            *ts = D_isct_B00720;
        }
        if (flags != NULL) {
            *flags = D_isct_B008A0;
        }
        if (surfaces != NULL) {
            *surfaces = D_isct_B00960;
        }
    }
    return count;
}

s32 func_isct_04ED4(Vec3F *p0, Vec3F *p1, s32 **ids, f32 **ts, Vec3F **points, s32 **flags, s32 **surfaces, s32 start) {
    u16 first;
    u16 end;
    u16 i;
    u16 j;
    IsctPrim *prim;
    s32 *id;
    s32 count;
    s32 key;

    if (start == -1) {
        prim = &D_isct_B000FC[D_isct_B000F8];
        id = &D_isct_B00100[D_isct_B000F8];
        first = D_isct_B000F8;
        end = D_isct_B000FA;
        count = 0;
    } else {
        prim = &D_isct_B00108[D_isct_B00104];
        id = &D_isct_B0010C[D_isct_B00104];
        first = D_isct_B00104;
        end = D_isct_B00106;
        count = start;
    }
    for (i = first; i < end; i++, prim++, id++) {
        key = *id & 0xFFFFFF;
        for (j = 0; j < D_isct_D0000C; j++) {
            if (key == D_isct_B000F4[j]) {
                break;
            }
        }
        if (*id != 0xFFFFFFFF && j >= D_isct_D0000C && (D_isct_B00A2C->unk34(key) & 1)) {
            func_isct_05124(&count, prim, p0, p1, id, NULL);
        }
    }
    if (count != 0) {
        if (ids != NULL) {
            *ids = D_isct_B00120;
        }
        if (points != NULL) {
            *points = D_isct_B002A0;
        }
        if (ts != NULL) {
            *ts = D_isct_B00720;
        }
        if (flags != NULL) {
            *flags = D_isct_B008A0;
        }
        if (surfaces != NULL) {
            *surfaces = D_isct_B00960;
        }
    }
    return count;
}

// One extra primitive against a segment: a triangle through ISCT slot 0x40, or a model through
// MODL slot 0x30 (its segment moved into the model's frame first); hits are appended to the
// hit arrays at *count.
void func_isct_05124(s32 *count, IsctPrim *prim, Vec3F *p0, Vec3F *p1, s32 *id, s32 *flags) {
    s32 n;
    s32 fl;
    Vec3F d;
    u8 r;
    s32 unused;
    Vec3F seg[2];
    f32 ts[2];
    s16 i;
    s16 unused2;
    s16 axes[2];
    s32 keep;
    s32 unused3;

    n = *count;
    fl = 0;
    if (flags != NULL) {
        fl = *flags;
    }
    if (prim->flags & 1) {
        if (D_isct_B00A38->unk40(p0->x, p0->y, p0->z, p1->x, p1->y, p1->z, prim->v[0].x, prim->v[0].y,
                                 prim->v[0].z, prim->v[1].x, prim->v[1].y, prim->v[1].z, prim->v[2].x,
                                 prim->v[2].y, prim->v[2].z, &D_isct_B00720[n], &prim->normal)) {
            keep = (prim->surface & 0x180000) == 0;
            D_isct_B00A24->unk34(&d, p1, p0);
            if (D_isct_B00A24->dot(&d, &prim->normal) < 0.0f || (u16)keep) {
                D_isct_B002A0[n] = prim->normal;
                D_isct_B00120[n] = *id;
                fl |= 0x10;
                D_isct_B008A0[n] = fl;
                D_isct_B00960[n] = prim->surface;
                n++;
                *count = n;
            }
        }
    } else {
        D_isct_B00A20->localToWorld(&prim->mtx, &seg[0], p0);
        D_isct_B00A20->localToWorld(&prim->mtx, &seg[1], p1);
        r = ((u8 (*)(f32, f32, f32, f32, f32, f32, void *, f32 *, f32 *, s16 *, s16 *))D_isct_B00A3C->unk30)(seg[0].x, seg[0].y, seg[0].z, seg[1].x, seg[1].y, seg[1].z, prim, &ts[0], &ts[1],
                                 &axes[0], &axes[1]);
        if (r == 1 || r == 2) {
            fl &= ~0x10;
            for (i = 0; i < r; i++) {
                D_isct_B00120[n] = *id;
                D_isct_B00720[n] = ts[i];
                D_isct_B008A0[n] = fl;
                D_isct_B00960[n] = prim->surface;
                func_isct_054F4(prim, axes[i], &D_isct_B002A0[n]);
                n++;
            }
        }
        *count = n;
    }
}

void func_isct_054F4(IsctPrim *prim, s16 axis, Vec3F *out) {
    switch (axis) {
        case -1:
            out->x = -prim->mtx.m[0][0];
            out->y = -prim->mtx.m[1][0];
            out->z = -prim->mtx.m[2][0];
            break;
        case 1:
            out->x = prim->mtx.m[0][0];
            out->y = prim->mtx.m[1][0];
            out->z = prim->mtx.m[2][0];
            break;
        case -2:
            out->x = -prim->mtx.m[0][1];
            out->y = -prim->mtx.m[1][1];
            out->z = -prim->mtx.m[2][1];
            break;
        case 2:
            out->x = prim->mtx.m[0][1];
            out->y = prim->mtx.m[1][1];
            out->z = prim->mtx.m[2][1];
            break;
        case -3:
            out->x = -prim->mtx.m[0][2];
            out->y = -prim->mtx.m[1][2];
            out->z = -prim->mtx.m[2][2];
            break;
        case 3:
            out->x = prim->mtx.m[0][2];
            out->y = prim->mtx.m[1][2];
            out->z = prim->mtx.m[2][2];
            break;
    }
    D_isct_B00A24->normal(out, out);
}

s32 func_isct_05620(Vec3F *box, Vec3F *p) {
    f32 best;
    f32 d;
    s32 side;

    best = box[1].x - p->x;
    side = 1;
    d = box[1].y - p->y;
    if (d < best) {
        best = d;
        side = 2;
    }
    d = p->x - box[0].x;
    if (d < best) {
        best = d;
        side = -1;
    }
    d = p->y - box[0].y;
    if (d < best) {
        side = -2;
    }
    return side;
}

s32 func_isct_05698(Mtx4F *m, f32 x, f32 y, Vec3F *n) {
    Vec3F v;
    Vec3F out;

    v.x = ((x >= 0.0f) ? 1.0f : -1.0f) * -0.7071067811865476;
    v.y = ((y >= 0.0f) ? 1.0f : -1.0f) * -0.7071067811865476;
    v.z = 0.0f;
    D_isct_B00A20->unkB0(m, &out, &v);
    if (D_isct_B00A24->dot(&out, n) > 0.7071067811865476) {
        return 1;
    }
    return 0;
}

s32 func_isct_05794(IsctBox *box, IsctCapsule *c, Mtx4F *mtx, Mtx4F *inv, Mtx4F *delta, IsctHit *hit) {
    u32 face;
    Vec3F v;
    Vec3F n;
    Vec3F p;
    Vec3F q;
    Vec3F d;
    Vec3F dn;
    Vec3F dir;
    Vec3F axis;
    f32 k1;
    f32 k2;
    f32 len;

    hit->t = 1.1f;
    D_isct_B00A24->unk34(&dir, &c->p0, &c->p1);
    D_isct_B00A24->mul(&axis, &dir, 1.0f / c->unk20);
    D_isct_B00A24->mul(&p, &dir, c->unk24);
    D_isct_B00A24->add(&p, &p, &c->p1);
    D_isct_B00A20->localToWorld(delta, &q, &p);
    D_isct_B00A20->localToWorld(inv, &p, &p);
    D_isct_B00A20->localToWorld(inv, &q, &q);
    D_isct_B00A24->unk34(&d, &p, &q);
    len = D_isct_B00A24->length(&d);
    if (len < 0.00001f) {
        return 0;
    }
    D_isct_B00A20->unkB0(delta, &v, &axis);
    D_isct_B00A24->add(&n, &axis, &v);
    D_isct_B00A24->normal(&n, &n);
    D_isct_B00A20->unkB0(inv, &n, &n);
    D_isct_B00A24->mul(&dn, &d, 1.0f / len);
    k2 = -D_isct_B00A24->dot(&dn, &n);
    k1 = 1.0f - k2 * k2;
    if (k1 < 0.00001f) {
        return 0;
    }
    if (!func_isct_05EDC(box, &c->p1, c->unk24, c->unk20, &q, &dir, &n, &d, k1, k2, len, hit, &face, 0)) {
        return 0;
    }
    D_isct_B00A20->unkB0(inv, &axis, &axis);
    hit->unk0C = c->id;
    switch (face) {
        case 1:
        case 2:
        case 4:
        case 8:
            hit->unk40.x = axis.y;
            hit->unk40.y = -axis.x;
            hit->unk40.z = 0.0f;
            break;
        case 16:
        case 32:
        case 64:
        case 128:
            hit->unk40.x = 0.0f;
            hit->unk40.y = axis.z;
            hit->unk40.z = -axis.y;
            break;
        case 256:
        case 512:
        case 1024:
        case 2048:
            hit->unk40.x = -axis.z;
            hit->unk40.y = 0.0f;
            hit->unk40.z = axis.x;
            break;
    }
    D_isct_B00A24->normal(&hit->unk40, &hit->unk40);
    if (D_isct_B00A24->dot(&hit->unk40, &hit->point) > 0.0f) {
        D_isct_B00A24->mul(&hit->unk40, &hit->unk40, -1.0f);
    }
    D_isct_B00A20->unkB0(mtx, &hit->normal, &hit->unk40);
    hit->unk4C = 1;
    hit->src = box;
    hit->type = 2;
    hit->unk30 = c->unk20;
    hit->kind = 0x18;
    hit->surface = c->surface;
    return 1;
}

s32 func_isct_05C8C(Vec3F *base, f32 a, f32 b, Vec3F *p, Vec3F *q, Vec3F *dir, Vec3F *n, f32 k1, f32 k2, f32 k3,
                    IsctHit *hit) {
    Vec3F d;
    f32 len2;
    f32 c;
    f32 x;
    f32 s;
    Vec3F *pos;

    D_isct_B00A24->unk34(&d, p, q);
    len2 = D_isct_B00A24->unk10(&d);
    D_isct_B00A24->mul(&d, &d, 1.0f / D_isct_B00A28->sqrtF(len2));
    c = D_isct_B00A24->dot(&d, n);
    if (c < -1.0f) {
        c = -1.0f;
    } else if (c > 1.0f) {
        c = 1.0f;
    }
    // `+ 0.0f` makes len2 an operator node so it is evaluated (and printed) first
    s = D_isct_B00A28->sqrtF((len2 + 0.0f) * (1.0f - c * c) / k1);
    x = D_isct_B00A28->sqrtF(len2) * c + s * k2;
    if (k2 < -c) {
        x = -x;
    }
    x = x / b + a;
    s = s / k3;
    if (x <= 1.0f && x >= 0.0f && s < hit->t) {
        pos = &hit->pos;
        D_isct_B00A24->mul(pos, dir, x);
        D_isct_B00A24->add(pos, pos, base);
        hit->t = s;
        D_isct_B00A24->copy(&hit->point, p);
        return 1;
    }
    return 0;
}

// A capsule against the faces of a box (called by func_isct_05794 with mode 0): picks the
// candidate faces from the axis direction (or, with mode set, from the normal's signs), then
// tests each candidate corner line. Each face bit of the mode branch is set by its own statement:
// the assembler folds each chain of ORs into a copy (or a constant) and one ori, as in the ROM.
s32 func_isct_05EDC(IsctBox *box, Vec3F *base, f32 a, f32 b, Vec3F *p, Vec3F *q, Vec3F *dir, Vec3F *n, f32 k1,
                    f32 k2, f32 k3, IsctHit *hit, u32 *face, u16 mode) {
    u32 mask;
    f32 d;
    Vec3F nrm;
    Vec3F corner;
    f32 t;

    mask = 0;
    D_isct_B00A24->cross(&nrm, n, dir);
    D_isct_B00A24->normal(&nrm, &nrm);
    d = D_isct_B00A24->dot(&nrm, p);
    if (mode) {
        if (n->x < 0.0f) {
            mask |= 0x100;
            mask |= 0x400;
            mask |= 2;
            mask |= 1;
        } else if (n->x > 0.0f) {
            mask |= 0x200;
            mask |= 0x800;
            mask |= 8;
            mask |= 4;
        }
        if (n->y < 0.0f) {
            mask |= 1;
            mask |= 4;
            mask |= 0x10;
            mask |= 0x20;
        } else if (n->y > 0.0f) {
            mask |= 2;
            mask |= 8;
            mask |= 0x40;
            mask |= 0x80;
        }
        if (n->z < 0.0f) {
            mask |= 0x10;
            mask |= 0x40;
            mask |= 0x100;
            mask |= 0x200;
        } else if (n->z > 0.0f) {
            mask |= 0x20;
            mask |= 0x80;
            mask |= 0x400;
            mask |= 0x800;
        }
    } else if ((dir->x >= 0.0f && dir->y >= 0.0f && dir->z >= 0.0f) ||
               (dir->x <= 0.0f && dir->y <= 0.0f && dir->z <= 0.0f)) {
        if (n->x <= 0.0f || n->y >= 0.0f) {
            mask = 2;
        }
        if (n->x >= 0.0f || n->y <= 0.0f) {
            mask |= 4;
        }
        if (n->y <= 0.0f || n->z >= 0.0f) {
            mask |= 0x20;
        }
        if (n->y >= 0.0f || n->z <= 0.0f) {
            mask |= 0x40;
        }
        if (n->z <= 0.0f || n->x >= 0.0f) {
            mask |= 0x200;
        }
        if (n->z >= 0.0f || n->x <= 0.0f) {
            mask |= 0x400;
        }
    } else if ((dir->x <= 0.0f && dir->y >= 0.0f && dir->z >= 0.0f) ||
               (dir->x >= 0.0f && dir->y <= 0.0f && dir->z <= 0.0f)) {
        if (n->x <= 0.0f || n->y <= 0.0f) {
            mask = 1;
        }
        if (n->x >= 0.0f || n->y >= 0.0f) {
            mask |= 8;
        }
        if (n->y <= 0.0f || n->z >= 0.0f) {
            mask |= 0x20;
        }
        if (n->y >= 0.0f || n->z <= 0.0f) {
            mask |= 0x40;
        }
        if (n->z <= 0.0f || n->x <= 0.0f) {
            mask |= 0x100;
        }
        if (n->z >= 0.0f || n->x >= 0.0f) {
            mask |= 0x800;
        }
    } else if ((dir->x >= 0.0f && dir->y <= 0.0f && dir->z >= 0.0f) ||
               (dir->x <= 0.0f && dir->y >= 0.0f && dir->z <= 0.0f)) {
        if (n->x <= 0.0f || n->y <= 0.0f) {
            mask = 1;
        }
        if (n->x >= 0.0f || n->y >= 0.0f) {
            mask |= 8;
        }
        if (n->y <= 0.0f || n->z <= 0.0f) {
            mask |= 0x10;
        }
        if (n->y >= 0.0f || n->z >= 0.0f) {
            mask |= 0x80;
        }
        if (n->z <= 0.0f || n->x >= 0.0f) {
            mask |= 0x200;
        }
        if (n->z >= 0.0f || n->x <= 0.0f) {
            mask |= 0x400;
        }
    } else if ((dir->x >= 0.0f && dir->y >= 0.0f && dir->z <= 0.0f) ||
               (dir->x <= 0.0f && dir->y <= 0.0f && dir->z >= 0.0f)) {
        if (n->x <= 0.0f || n->y >= 0.0f) {
            mask = 2;
        }
        if (n->x >= 0.0f || n->y <= 0.0f) {
            mask |= 4;
        }
        if (n->y <= 0.0f || n->z <= 0.0f) {
            mask |= 0x10;
        }
        if (n->y >= 0.0f || n->z >= 0.0f) {
            mask |= 0x80;
        }
        if (n->z <= 0.0f || n->x <= 0.0f) {
            mask |= 0x100;
        }
        if (n->z >= 0.0f || n->x >= 0.0f) {
            mask |= 0x800;
        }
    }
    t = (nrm.z > 0.f) ? nrm.z : -nrm.z;
    if (t > 0.00001f) {
        if (mask & 1) {
            corner.x = box->x1;
            corner.y = box->y1;
            corner.z = (d - box->x1 * nrm.x - nrm.y * box->y1) / nrm.z;
            if (corner.z < box->z1 && box->z0 < corner.z) {
                if (mode) {
                    *face |= 1;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 1;
                }
            }
        }
        if (mask & 2) {
            corner.x = box->x1;
            corner.y = box->y0;
            corner.z = (d - box->x1 * nrm.x - nrm.y * box->y0) / nrm.z;
            if (corner.z < box->z1 && box->z0 < corner.z) {
                if (mode) {
                    *face |= 2;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 2;
                }
            }
        }
        if (mask & 8) {
            corner.x = box->x0;
            corner.y = box->y0;
            corner.z = (d - box->x0 * nrm.x - nrm.y * box->y0) / nrm.z;
            if (corner.z < box->z1 && box->z0 < corner.z) {
                if (mode) {
                    *face |= 8;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 8;
                }
            }
        }
        if (mask & 4) {
            corner.x = box->x0;
            corner.y = box->y1;
            corner.z = (d - box->x0 * nrm.x - nrm.y * box->y1) / nrm.z;
            if (corner.z < box->z1 && box->z0 < corner.z) {
                if (mode) {
                    *face |= 4;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 4;
                }
            }
        }
    }
    t = (nrm.x > 0.f) ? nrm.x : -nrm.x;
    if (t > 0.00001f) {
        if (mask & 0x10) {
            corner.y = box->y1;
            corner.z = box->z1;
            corner.x = (d - box->y1 * nrm.y - nrm.z * box->z1) / nrm.x;
            if (corner.x < box->x1 && box->x0 < corner.x) {
                if (mode) {
                    *face |= 0x10;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x10;
                }
            }
        }
        if (mask & 0x20) {
            corner.y = box->y1;
            corner.z = box->z0;
            corner.x = (d - box->y1 * nrm.y - nrm.z * box->z0) / nrm.x;
            if (corner.x < box->x1 && box->x0 < corner.x) {
                if (mode) {
                    *face |= 0x20;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x20;
                }
            }
        }
        if (mask & 0x80) {
            corner.y = box->y0;
            corner.z = box->z0;
            corner.x = (d - box->y0 * nrm.y - nrm.z * box->z0) / nrm.x;
            if (corner.x < box->x1 && box->x0 < corner.x) {
                if (mode) {
                    *face |= 0x80;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x80;
                }
            }
        }
        if (mask & 0x40) {
            corner.y = box->y0;
            corner.z = box->z1;
            corner.x = (d - box->y0 * nrm.y - nrm.z * box->z1) / nrm.x;
            if (corner.x < box->x1 && box->x0 < corner.x) {
                if (mode) {
                    *face |= 0x40;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x40;
                }
            }
        }
    }
    t = (nrm.y > 0.f) ? nrm.y : -nrm.y;
    if (t > 0.00001f) {
        if (mask & 0x100) {
            corner.z = box->z1;
            corner.x = box->x1;
            corner.y = (d - box->z1 * nrm.z - nrm.x * box->x1) / nrm.y;
            if (corner.y < box->y1 && box->y0 < corner.y) {
                if (mode) {
                    *face |= 0x100;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x100;
                }
            }
        }
        if (mask & 0x200) {
            corner.z = box->z1;
            corner.x = box->x0;
            corner.y = (d - box->z1 * nrm.z - nrm.x * box->x0) / nrm.y;
            if (corner.y < box->y1 && box->y0 < corner.y) {
                if (mode) {
                    *face |= 0x200;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x200;
                }
            }
        }
        if (mask & 0x800) {
            corner.z = box->z0;
            corner.x = box->x0;
            corner.y = (d - box->z0 * nrm.z - nrm.x * box->x0) / nrm.y;
            if (corner.y < box->y1 && box->y0 < corner.y) {
                if (mode) {
                    *face |= 0x800;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x800;
                }
            }
        }
        if (mask & 0x400) {
            corner.z = box->z0;
            corner.x = box->x1;
            corner.y = (d - box->z0 * nrm.z - nrm.x * box->x1) / nrm.y;
            if (corner.y < box->y1 && box->y0 < corner.y) {
                if (mode) {
                    *face |= 0x400;
                } else if (func_isct_05C8C(base, a, b, &corner, p, q, dir, k1, k2, k3, hit)) {
                    *face = 0x400;
                }
            }
        }
    }
    if (!mode && hit->t > 1.0f) {
        return 0;
    }
    return 1;
}

void func_isct_071E4(void) {
    D_isct_B00050 = 0;
}

IsctShape *func_isct_071F0(void) {
    IsctShape *shape;

    shape = _uvMemAllocAlign8(sizeof(IsctShape));
    uvMemSet(shape, 0, sizeof(IsctShape));
    D_isct_B00000[D_isct_B00050] = shape;
    shape->id = D_isct_B00050;
    D_isct_B00050++;
    return shape;
}

void func_isct_07250(IsctShape *shape) {
    u16 i;
    u16 j;

    for (i = 0; i < D_isct_B00050; i++) {
        if (shape == D_isct_B00000[i]) {
            break;
        }
    }
    if (i != D_isct_B00050) {
        _uvMemFree(shape);
        D_isct_B00050--;
        for (j = i; j < D_isct_B00050; j++) {
            D_isct_B00000[j] = D_isct_B00000[j + 1];
            D_isct_B00000[j]->id = j;
        }
    }
}

void func_isct_07328(IsctShape *shape, s32 which, f32 value) {
    if (shape != NULL && which == 1) {
        shape->type = value;
    }
}

f32 func_isct_07354(IsctShape *shape, s32 which) {
    if (shape == NULL) {
        return -1.0f;
    }
    if (which == 1) {
        return shape->type;
    }
    return -1.0f;
}

void func_isct_07398(IsctShape *shape, IsctSeg *seg, s32 mode) {
    u16 i;

    if (shape != NULL && shape->type == 0) {
        for (i = 0; i < shape->u.segs.count; i++) {
            if (seg == shape->u.segs.src[i]) {
                return;
            }
        }
        shape->u.segs.src[shape->u.segs.count] = seg;
        shape->u.segs.mode[shape->u.segs.count] = mode;
        shape->u.segs.count++;
    }
}

void func_isct_0740C(IsctShape *shape, IsctSeg *seg) {
    IsctSegList *segs;
    u16 i;

    if (shape != NULL && shape->type == 0) {
        segs = &shape->u.segs;
        for (i = 0; i < segs->count; i++) {
            if (seg == segs->src[i]) {
                break;
            }
        }
    }
}

void func_isct_07468(IsctShape *shape, s32 idx, s32 mode) {
    if (shape != NULL && shape->type == 0 && idx <= shape->u.segs.count) {
        shape->u.segs.mode[idx] = mode;
    }
}

IsctSeg *func_isct_074A0(IsctShape *shape, s32 idx) {
    if (shape == NULL) {
        return NULL;
    }
    if (shape->type != 0) {
        return NULL;
    }
    if (shape->u.segs.count < idx) {
        return NULL;
    }
    return shape->u.segs.src[idx];
}

s32 func_isct_074F0(IsctShape *shape) {
    if (shape == NULL) {
        return 0;
    }
    if (shape->type != 0) {
        return 0;
    }
    return shape->u.segs.count;
}

IsctSphere *func_isct_07520(IsctShape *shape) {
    if (shape == NULL) {
        return NULL;
    }
    if (shape->type != 1) {
        return NULL;
    }
    return &shape->u.sphere;
}

void func_isct_07554(IsctShape *shape, s32 idx, Vec3F *p0, Vec3F *p1) {
    if (shape == NULL) {
        return;
    }
    if (shape->type != 0) {
        return;
    }
    if (shape->u.segs.count < idx) {
        return;
    }
    D_isct_B00A24->copy(p0, &shape->u.segs.xf[idx].p0);
    D_isct_B00A24->copy(p1, &shape->u.segs.xf[idx].p1);
}

void func_isct_075E8(IsctShape *shape, s32 idx, s32 which, Vec3F *v) {
    if (shape != NULL && shape->type == 0 && idx <= shape->u.segs.count) {
        switch (which) {
            case 0:
                D_isct_B00A24->copy(&shape->u.segs.xf[idx].p0, v);
                break;
            case 1:
                D_isct_B00A24->copy(&shape->u.segs.xf[idx].p1, v);
                break;
        }
    }
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(IsctModInterface *);
} D_isct_D00014 = { 0xF8, 0, func_isct_00000 };

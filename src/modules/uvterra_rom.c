// uvterra_rom.o: engine terrain module (TERR): terrain tiles (UVTR), their contours (UVCT) and
// static objects (sobj), drawing and collision queries.
// Several functions are unchanged from Pilotwings 64's src/kernel/terrain.c, code_8170.c,
// code_7150.c and sobj.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md); the Pilotwings 64
// name of each address-named function is given in a comment above it.
#include "common.h"
#include "macros.h"
#include "compiler/ido/stdarg.h"

#define TERR_ABSDIFF(a, b) (((b) < (a)) ? ((a) - (b)) : -((a) - (b)))

typedef struct {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    f32 x, y, z;
} Vec3F;

// interface table of the MATH module (uvmath_rom.o)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
    f32 (*tanF)(f32);
    f32 (*length2D)(f32, f32);
    f32 (*length3D)(f32, f32, f32);
    f32 (*asinF)(f32);
    f32 (*acosF)(f32);
    f32 (*atan2F)(f32, f32);
} MathInterface;

// interface table of the FVEC module (uvfvec_rom.o), as far as this module uses it
typedef struct {
    void* unk00;
    void* unk04;
    s32 (*normal)(Vec3F* dst, Vec3F* src);
    void* unk0C[4];
    void (*copy)(Vec3F* dst, Vec3F* src);
    void* unk20[2];
    void (*add)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void* unk2C[12];
    f32 (*dot2)(Vec3F* a, Vec3F* b);
} FvecInterface;

// interface table of the FMTX module (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void* unk00;
    void* unk04;
    void (*unk08)(Mtx4F* dst, Mtx4F* src);
    void (*copy)(Mtx4F* dst, Mtx4F* src);
    void* unk10;
    void (*copyL2F)(Mtx4F* dst, Mtx src);
    void (*copyF2L)(Mtx* dst, Mtx4F* src);
    void* unk1C;
    void (*mulBA)(Mtx4F* dst, Mtx4F* a, Mtx4F* b);
    void* unk24[3];
    void (*scale)(Mtx4F* m, f32 x, f32 y, f32 z);
    void* unk34[13];
    void (*push)(Mtx4F* m, u16 flags);
    void* unk6C;
    void (*pop)(void);
    void (*unk74)(Mtx4F* m);
} FmtxInterface;

// interface table of the ISCT module (uvintersect_rom.o)
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32*);
    s32 (*unk08)(f32, f32, f32, f32, f32, f32, f32);
    u8 (*unk0C)(f32, f32, f32, f32, f32, f32, f32, f32);
    s32 (*unk10)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32);
    void (*unk14)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, Vec3F*);
    s32 (*surfNorm)(Vtx* vtx, s32 vtxId0, s32 vtxId1, s32 vtxId2, Vec3F* normal, f32 scale);
    s32 (*unk1C)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, Vec3F*, f32*);
    s32 (*unk20)(f32, f32, f32, f32, f32, f32, f32, f32, f32);
    s32 (*unk24)(f32, f32, f32, f32, f32, f32, f32, f32, f32);
    s32 (*unk28)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32);
    s32 (*unk2C)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32*, Vec3F*);
    s32 (*unk30)(f32, f32, f32, f32, f32, f32, f32, f32);
    void (*unk34)(f32*, f32*, f32*, f32*, f32, f32, f32, f32);
    void (*unk38)(f32*, f32*, f32*, f32*, f32*, f32*, f32, f32, f32, f32);
    void (*unk3C)(Mtx4F*, s16, Vec3F*);
    s32 (*unk40)(f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32, f32*, Vec3F*);
} IsctInterface;

// interface table of the SORT module (uvsort_rom.o)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(u8);
    void (*unk08)(s32);
    void (*enable)(s32);
    void (*add)(s32, void (*)(s32, void*), void*, f32);
    void (*set)(s32, ...);
} SortInterface;

// interface table of the QERY module (uvquery_rom.o), as far as this module uses it
typedef struct {
    void* unk00;
    f32* (*unk04)(void);
    s32* (*unk08)(void);
    Vec3F* (*unk0C)(void);
    s32 (*unk10)(void);
    s32* (*unk14)(void);
    s32* (*unk18)(void);
    s32* (*unk1C)(void);
    void (*unk20)(void);
    void* (*unk24)(void);
    void* unk28;
    void (*unk2C)(s32, s32, s32*, s32);
    void* unk30[2];
    void* (*unk38)(void);
    s32* (*unk3C)(void);
} QeryInterface;

// interface table the loader allocates in front of this module (COMM header size 0xBC)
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
    void* unk40;
    void* unk44;
    void* unk48;
    void* unk4C;
    void* unk50;
    void* unk54;
    void* unk58;
    void* unk5C;
    void* unk60;
    void* unk64;
    void* unk68;
    void* unk6C;
    void* unk70;
    void* unk74;
    void* unk78;
    void* unk7C;
    void* unk80;
    void* unk84;
    void* unk88;
    void* unk8C;
    void* unk90;
    void* unk94;
    void* unk98;
    void* unk9C;
    void* unkA0;
    void* unkA4;
    void* unkA8;
    void* unkAC;
    s32* unkB0;
    s32* unkB4;
    s32* unkB8;
} TerrInterface;

// interface table of the IMTX module (uvimtx_rom.o), as far as this module uses it
typedef struct {
    void* unk00[8];
    void (*pushV)(Mtx m, s32 flags);
    void (*push)(Mtx* m, s32 flags);
} ImtxInterface;

// a fixed-point matrix seen as its integer and fraction halves
typedef struct {
    s16 i[4][4];
    u16 f[4][4];
} TerrMtxS16;

// interface table of the CHAN module (uvchannel_rom.o), as far as this module uses it
typedef struct {
    void* unk00;
    void (*getProps)(s32 chan, ...);
    void* unk08[2];
    void (*unk10)(s32 chan, s32, s32, s32, f32, f32, f32);
    void* unk14[6];
    s32 (*isVisible)(s32 chan, f32 x, f32 y, f32 z, f32 r);
} ChanInterface;

// interface table of the STAT module (uvgfxstate_rom.o), as far as this module uses it
typedef struct {
    void* unk00;
    void* unk04;
    void (*lookAt)(Mtx4F* m, s32 arg1);
    void* unk0C[11];
    void (*draw)(void* state);
    void (*unk3C)(void);
    void* unk40;
    void (*unk44)(f32, f32);
} StatInterface;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void* unk00[25];
    void (*unk64)(void);
} GmgrInterface;

// interface table of the CBCK module (uvcback_rom.o), as far as this module uses it
typedef struct {
    void* unk00[4];
    void (*add)(s32 chan, void (*func)(s32), s32 arg, s32 priority);
} CbckInterface;

struct TerrTile;

// a static object (sobj) of a contour
typedef struct {
    u16 modelId;           // 0x00
    Mtx* mtxs;             // 0x04: one matrix per model part
    Vec3F pos;             // 0x08
    f32 radius;            // 0x14
    u16 mask;              // 0x18
    u8 pad1A[0x1C - 0x1A];
    s32 unk1C;             // 0x1C
    f32 dx;                // 0x20: position relative to the eye, x
    f32 dy;                // 0x24: position relative to the eye, y
    Mtx4F* wmtx;           // 0x28
    u8 lod;                // 0x2C
    u8 pad2D[0x30 - 0x2D];
    f32 scaleXY;           // 0x30
    f32 scaleZ;            // 0x34
    u8 pad38[0x3C - 0x38];
    f32 unk3C;             // 0x3C
    s32 unk40;             // 0x40
    struct TerrTile* tile; // 0x44
    u8* visData;           // 0x48
} TerrSobj; // size 0x4C

// a graphics state block of a model part, drawn by the STAT module
typedef struct {
    u8 pad0[0x18];
} TerrState; // size 0x18

// a part of a UVMD model level of detail
typedef struct {
    TerrState* states; // 0x00
    u8 stateCount;     // 0x04
    u8 mtxIdx;         // 0x05
    u8 depth;          // 0x06
    u8 flags;          // 0x07
    u8 pad8[0x20 - 0x8];
    u8 lighting;       // 0x20
    u8 pad21[0x2C - 0x21];
} TerrPart; // size 0x2C

// a level of detail of a UVMD model
typedef struct {
    TerrPart* parts; // 0x00
    u8 pad4[4];
    u8 partCount;    // 0x08
    u8 billboard;    // 0x09
    u8 padA[2];
} TerrLod; // size 0xC

// UVMD model, as far as this module reads it
typedef struct TerrModel {
    TerrLod* lods; // 0x00
    u8 pad4[0x5 - 0x4];
    u8 flags;  // 0x05
    u8 pad6;
    u8 lodCount; // 0x07
    u8 pad8[0x10 - 0x8];
    f32 scale; // 0x10
    u8 pad14[0x20 - 0x14];
    s32 unk20; // 0x20
} TerrModel;

// interface table of the MODL module (uvmodel_rom.o), as far as this module uses it
typedef struct {
    void* unk00[7];
    u32 (*getLod)(struct TerrModel* mdl, f32 dist);
    s32 (*sphereTest)(f32 x, f32 y, f32 z, f32 r, s32 mtx, TerrPart* part, struct TerrModel* mdl);
    s32 (*segTest)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 mtx, TerrPart* part, struct TerrModel* mdl);
    s32 (*test)(f32 x, f32 y, f32 z, s32 mtx, TerrPart* part);
    void* unk2C[2];
    void (*begin)(void);
    s32 (*top)(void);
    void (*push)(Mtx4F* m);
    void (*pop)(void);
} ModlInterface;

// a triangle of a contour surface group
typedef struct {
    u16 v0, v1, v2;
    u16 flags;
} TerrTri; // size 8

// a surface group of a contour
typedef struct {
    s32 unk0;
    s32 state;     // 0x04
    u8 pad8[0x18 - 0x8];
    TerrTri* tris; // 0x18
    u16 triCount;  // 0x1C
    u16 mask;      // 0x1E
    u8 pad20[0x24 - 0x20];
    Vec3F center;  // 0x24
    f32 radius;    // 0x30
    f32 unk34;     // 0x34
    u8* visData;   // 0x38

} TerrGroup; // size 0x3C

// UVCT contour, as far as this module reads it
typedef struct {
    Vtx* vtx;          // 0x00
    u16 vtxCount;      // 0x04
    TerrGroup* groups; // 0x08
    u16 groupCount;    // 0x0C
    TerrSobj* sobjs;   // 0x10
    u16 sobjCount;     // 0x14
    u8 pad16[0x18 - 0x16];
    Vec3F center;      // 0x18
    f32 radius;        // 0x24
    f32 unk28;         // 0x28
    f32 unk2C;         // 0x2C
    f32 unk30;         // 0x30
} TerrUVCT;

// a terrain tile
typedef struct TerrTile {
    Mtx4F mtx;      // 0x00
    TerrUVCT* uvct; // 0x40
    u16 unk44;      // 0x44
    u8 pad46[0x48 - 0x46];
    f32 unk48;      // 0x48
    Mtx4F mtx2;     // 0x4C
} TerrTile; // size 0x8C

typedef struct {
    f32 minX, minY, minZ;
    f32 maxX, maxY, maxZ;
} TerrBox;

// the view polygon of a channel on the ground and its bounding box
typedef struct {
    Vec3F pts[6]; // 0x00
    u8 count;     // 0x48
    TerrBox box;  // 0x4C
} TerrChanView; // size 0x64

// a tile queued for drawing (Pilotwings 64 Unk802C5BC0)
typedef struct {
    TerrTile* tile; // 0x00
    u8 edgeMask;    // 0x04
    u16 mask;       // 0x06
    f32 dist;       // 0x08
    u8 index;       // 0x0C
} TerrDrawTile; // size 0x10

// UVTR terrain, as far as this module reads it
typedef struct {
    TerrBox box;     // 0x00
    u8 countX;       // 0x18
    u8 countY;       // 0x19
    f32 tileW;       // 0x1C
    f32 tileH;       // 0x20
    f32 unk24;       // 0x24
    TerrTile* tiles; // 0x28
    u16 visMap;      // 0x2C
} TerrUVTR;

// UVTX texture, as far as this module reads it (ParsedUVTX in uvtextureld_rom.c)
typedef struct {
    u8 pad0[0xC];
    void* img;    // 0x0C
    u8 pad10[0x1C - 0x10];
    u16 width;    // 0x1C
    u16 height;   // 0x1E
    u8 pad20;
    u8 fmt;       // 0x21
    u8 pad22[0x25 - 0x22];
    u8 wrapS;     // 0x25
    u8 wrapT;     // 0x26
    u8 pad27;
} TerrUVTX; // size 0x28

// one entry of the QERY module's hit list
typedef struct {
    Vec3F v[3];     // 0x00: the triangle in world space
    Vec3F normal;   // 0x24
    Mtx4F mtx;      // 0x30
    s32 flags;      // 0x70
    s32 state;      // 0x74
} TerrQueryHit;     // size 0x78

// one entry of the QERY module's box hit list
typedef struct {
    u8 pad0[8];
    Vec3F p0;     // 0x08
    Vec3F p1;     // 0x14
    u8 pad20[8];
} TerrQueryBox;   // size 0x28

// the smaller and the larger of two values, as the terrain queries write them
#define TERR_MIN(a, b) ((a) < (b) ? (a) : (b))
#define TERR_MAX(a, b) ((b) < (a) ? (a) : (b))

extern void uvFtSetCurrent(void* data);
extern void* uvFtGetData(s32 tag, s32 idx);
extern void* uvModuleGet(s32 tag);
extern s32 uvTimerAlloc(char* name);
extern void uvTimerStart(s32 id);
extern void uvTimerStop(s32 id);
extern s32* uvParamGet(s32 id);
extern void* _uvMemAllocAlign8(s32 size);
extern void uvMemSet(void* vAddr, u8 value, u32 nbytes);
extern void uvModuleRelease(s32 tag);
extern void _uvDebugPrintf(char* fmt, ...);
extern void* D_8002D198;
extern void* D_8002D1A0;
extern s32 D_8002D19C;

f32 D_TERR_D00000 = -1.0f;
// D_TERR_D00004: function-local static of func_TERR_08300

static s32 D_TERR_B00000;
static FmtxInterface* D_TERR_B00004;
static FvecInterface* D_TERR_B00008;
static ImtxInterface* D_TERR_B0000C;
static StatInterface* D_TERR_B00010;
static GmgrInterface* D_TERR_B00014;
static ModlInterface* D_TERR_B00018;
static MathInterface* D_TERR_B0001C;
static ChanInterface* D_TERR_B00020;
static CbckInterface* D_TERR_B00024;
static IsctInterface* D_TERR_B00028;
static QeryInterface* D_TERR_B0002C;
static SortInterface* D_TERR_B00030;
static TerrChanView* D_TERR_B00034;
static s32 D_TERR_B00038;
static s32* D_TERR_B0003C;
static f32* D_TERR_B00040;
static s32* D_TERR_B00044;
static Vec3F* D_TERR_B00048;
static s32* D_TERR_B0004C;
static s32* D_TERR_B00050;
static s32* D_TERR_B00054;
static s32* D_TERR_B00058;
static s32 D_TERR_B0005C;
static u8 D_TERR_B00060[0x401];
static f32* D_TERR_B00464;
static f32 D_TERR_B00468;
static s32 D_TERR_B0046C;
static s32 D_TERR_B00470;
static s32 D_TERR_B00474;
static f32 D_TERR_B00478;
static f32 D_TERR_B0047C;
static f32 D_TERR_B00480;
static s32 D_TERR_B00484;
static s32 D_TERR_B00488;
static s32 D_TERR_B0048C;
static s32 D_TERR_B00490;
static s32 D_TERR_B00494;
static s32 D_TERR_B00498;
static s32 D_TERR_B0049C;
static s32 D_TERR_B004A0;
static s32 D_TERR_B004A4;
static TerrDrawTile* D_TERR_B004A8;
static s32 D_TERR_B004AC;
static s32 D_TERR_B004B0;
static s32 D_TERR_B004B4;
static s32 D_TERR_B004B8;
static s32 D_TERR_B004BC;
static s32 D_TERR_B004C0;
static s32 D_TERR_B004C4;
static s32 D_TERR_B004C8[0x80];

void func_TERR_00000(TerrInterface* iface);
void func_TERR_005A4(void);
void func_TERR_00640(s32 chan);
void func_TERR_006E0(s32 idx, s32 terraId);
s32 func_TERR_00774(s32 idx);
void func_TERR_0078C(s32 chan);
void func_TERR_00E70(s32 terraId, u32 surfaceId, f32 x, f32 y, f32* height, Vec3F* normal);
void func_TERR_010B4(s32 terraId, u32 surfaceId, Vec3F* normal);
s32 func_TERR_011A4(s32 terraId, u32 surfaceId);
s32 func_TERR_01284(s32 terraId, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals);
void* func_TERR_01E28(s32 terraId);
u32 func_TERR_01E64(s32 terraId, f32 x, f32 y, s32** surfaceIds);
s32 func_TERR_02244(s32 terraId, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists);
void func_TERR_03270(s32 terraId, u32 surfaceId, u8* r, u8* g, u8* b);
void func_TERR_03464(s32 terraId, u32 surfaceId, Vec3F* p0, Vec3F* p1, Vec3F* p2);
s32 func_TERR_03630(s32 terraId, f32 x, f32 y, f32* cx, f32* cy);
s32 func_TERR_037B8(s32 terraId, u32 surfaceId, f32* x, f32* y);
s32 func_TERR_0385C(s32 terraId, s32 flags, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists, Vec3F** normals, s32** hitFlags);
s32 func_TERR_04E14(s32 terraId, s32 flags, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals, s32** hitFlags);
s32 func_TERR_060A4(s32 terraId, u32 surfaceId);
s32 func_TERR_06160(s32 terraId, s32 state, s32** out);
s32 func_TERR_06324(Vtx* v0, Vtx* v1, Vtx* v2, f32* w0, f32* w1, f32* w2, f32 x, f32 y);
void func_TERR_06648(s32 terraId, u32 surfaceId, f32 px, f32 py, u8* r, u8* g, u8* b, u8* a);
void func_TERR_06C60(s32 terraId, u32 surfaceId, f32 px, f32 py, u8* r, u8* g, u8* b, u8* a);
s32 func_TERR_071A4(s32 terraId, f32 x, f32 y, f32* heights);
void func_TERR_072BC(s32 arg0);
s32 func_TERR_072C8(void);
void func_TERR_072D4(s32 arg0);
s32 func_TERR_072E0(void);
void func_TERR_072EC(s32 chan, u16 mask, TerrTile* tile, TerrGroup* groups, u16 groupCount);
s32 func_TERR_074EC(s32 terraId, s32 modelId, s32** out);
void func_TERR_07680(s32 idx, f32 scale);
void func_TERR_076A8(s32 chan, TerrTile* tile, u16 mask, u16 edgeMask, TerrSobj* sobjs, u16 sobjCount);
s32 func_TERR_07A80(s32 arg0, s32 arg1, s32 arg2);
void func_TERR_07A94(s32 arg0, TerrSobj* item);
void func_TERR_07B0C(s32 arg0, TerrSobj* item);
void func_TERR_07E5C(s32 arg0, TerrSobj* item);
void func_TERR_07ED4(s32 arg0, TerrSobj* item);
void func_TERR_08300(u32 soid, s32 part, Mtx4F* src);
void func_TERR_08534(u32 soid, ...);
void func_TERR_08614(u32 soid, s32 part, Mtx4F* dst);
u16 func_TERR_087D8(u32 soid);
void func_TERR_0880C(u32 soid, s32 modelId);
s32 func_TERR_0888C(s32 terraId, f32 x, f32 y, f32 z);
s32 func_TERR_08AD8(s32 terraId, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals);
s32 func_TERR_09394(s32 terraId, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists, Vec3F** normals);
s16 func_TERR_0A08C(f32 x, f32 y, f32 z, f32 r, TerrSobj* sobj);
s32 func_TERR_0A43C(f32 x, f32 y, f32 z, TerrSobj* sobj);
s32 func_TERR_0A79C(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, TerrSobj* sobj);
void func_TERR_0AB14(u32 soid, ...);
void func_TERR_0ABB4(u32 soid, s32 arg1);
s32 func_TERR_0ABE0(u32 soid);
TerrSobj* func_TERR_0AC14(u32 soid);
u8 func_TERR_0AC8C(s32 idx);
void func_TERR_0AC9C(s32 chan);
void func_TERR_0AE4C(s32 chan);
void func_TERR_0AFD8(s32 chan, TerrTile* tile, u16 mask, u16 edgeMask);
s32 func_TERR_0B0C4(s16 arg1, s16 arg2, u8 arg3);
void func_TERR_0B26C(s16* arg0, s16* arg1, u16* arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9, u8 arg10, f32 arg11, f32 arg12);
s32 func_TERR_0B8C0(TerrUVTR* uvtr, f32 x, f32 y, f32 z, f32* ox, f32* oy, f32* oz, u16* tileIdx, u16* mask, u8 flag);
u16 func_TERR_0BBC0(f32 x, f32 y, f32 r, f32 minX, f32 maxX, f32 minY, f32 maxY);
u16 func_TERR_0BD38(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9, f32 arg10, f32 arg11, TerrTile* arg12);
u16 func_TERR_0BF74(f32 arg0, f32 arg1, TerrTile* arg2, f32 arg3, f32 arg4);
void func_TERR_0C08C(void);
TerrBox* func_TERR_0C0F8(s32 chan);
void func_TERR_0C218(s32 chan);
u16 func_TERR_0C490(Vec3F* arg0, Vec3F* arg1, Vec3F* arg2, Vec3F* arg3);
void func_TERR_0C50C(TerrUVTR* arg0, Vec3F* arg1, Vec3F* arg2, Vec3F* arg3, Vec3F* arg4, Vec3F* arg5);
void func_TERR_0C998(Vec3F* arg0, f32 arg1, Vec3F* arg2);
void func_TERR_0CA64(Vec3F** arg0, u8* arg1);
s32 func_TERR_0CEA8(u8* buf, f32 x, f32 y, f32 z);
s32 func_TERR_0CF98(u8* buf, s32 idx);
void func_TERR_0D050(void);
void func_TERR_0D128(s32 chan, s32 transparent, f32 x, f32 y, void (*fn)(s32, void*), void* arg, f32 dist);

void func_TERR_00000(TerrInterface* iface) {
    s32* cfg;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unk04 = (void*)func_TERR_00640;
    iface->unk08 = (void*)func_TERR_006E0;
    iface->unk0C = (void*)func_TERR_00774;
    iface->unk10 = (void*)func_TERR_0078C;
    iface->unk14 = (void*)func_TERR_00E70;
    iface->unk18 = (void*)func_TERR_010B4;
    iface->unk1C = (void*)func_TERR_011A4;
    iface->unk20 = (void*)func_TERR_01284;
    iface->unk24 = (void*)func_TERR_01E28;
    iface->unk00 = (void*)func_TERR_005A4;
    iface->unk50 = (void*)func_TERR_06648;
    iface->unk54 = (void*)func_TERR_06C60;
    iface->unkA0 = (void*)func_TERR_0ABE0;
    iface->unk58 = (void*)func_TERR_071A4;
    iface->unkA4 = (void*)func_TERR_0AC14;
    iface->unk5C = (void*)func_TERR_072BC;
    iface->unkA8 = (void*)func_TERR_0AC8C;
    iface->unk60 = (void*)func_TERR_072C8;
    iface->unkAC = (void*)func_TERR_0D128;
    iface->unk64 = (void*)func_TERR_072D4;
    iface->unk68 = (void*)func_TERR_072E0;
    iface->unk6C = (void*)func_TERR_074EC;
    iface->unk70 = (void*)func_TERR_07680;
    iface->unk74 = (void*)func_TERR_07A80;
    iface->unk28 = (void*)func_TERR_01E64;
    iface->unk2C = (void*)func_TERR_02244;
    iface->unk30 = (void*)func_TERR_03270;
    iface->unk78 = (void*)func_TERR_08300;
    iface->unk34 = (void*)func_TERR_03464;
    iface->unk7C = (void*)func_TERR_08534;
    iface->unk38 = (void*)func_TERR_03630;
    iface->unk80 = (void*)func_TERR_08614;
    iface->unk3C = (void*)func_TERR_037B8;
    iface->unk84 = (void*)func_TERR_087D8;
    iface->unk40 = (void*)func_TERR_0385C;
    iface->unk88 = (void*)func_TERR_0880C;
    iface->unk44 = (void*)func_TERR_04E14;
    iface->unk8C = (void*)func_TERR_0888C;
    iface->unk48 = (void*)func_TERR_060A4;
    iface->unk90 = (void*)func_TERR_08AD8;
    iface->unk4C = (void*)func_TERR_06160;
    iface->unk94 = (void*)func_TERR_09394;
    iface->unk98 = (void*)func_TERR_0AB14;
    iface->unk9C = (void*)func_TERR_0ABB4;
    iface->unkB0 = &D_TERR_B00498;
    iface->unkB4 = &D_TERR_B0049C;
    iface->unkB8 = &D_TERR_B004A0;
#line 498
    D_TERR_B004B8 = uvTimerAlloc("TERRAGETSPHALL");
#line 548
    D_TERR_B004BC = uvTimerAlloc("TERRAGETSPHTOBJ");
    D_TERR_B004C0 = uvTimerAlloc("TERRAGETSPHSOBJ");
    D_TERR_B004C4 = uvTimerAlloc("AOI");
    D_TERR_B00020 = uvModuleGet('CHAN');
    D_TERR_B00030 = uvModuleGet('SORT');
    func_TERR_0D050();
    D_TERR_B0000C = uvModuleGet('IMTX');
    D_TERR_B00004 = uvModuleGet('FMTX');
    D_TERR_B00008 = uvModuleGet('FVEC');
    D_TERR_B00010 = uvModuleGet('STAT');
    D_TERR_B00014 = uvModuleGet('GMGR');
    D_TERR_B0001C = uvModuleGet('MATH');
    D_TERR_B00018 = uvModuleGet('MODL');
    D_TERR_B00024 = uvModuleGet('CBCK');
    D_TERR_B00028 = uvModuleGet('ISCT');
    D_TERR_B0002C = uvModuleGet('QERY');
    cfg = uvParamGet(0x11);
    if (cfg == NULL) {
        D_TERR_B004A4 = 64;
        D_TERR_B004AC = 0;
    } else {
        if (cfg[0] != 0) {
            D_TERR_B004A4 = cfg[0];
        } else {
            D_TERR_B004A4 = 64;
        }
        if (cfg[1] != 0) {
            D_TERR_B004AC = cfg[1];
        } else {
            D_TERR_B004AC = 0;
        }
    }
    D_TERR_B00020->getProps(0, 0xD, &D_TERR_B00038, 0);
    D_TERR_B004A8 = _uvMemAllocAlign8(D_TERR_B004A4 * 16);
    D_TERR_B0003C = _uvMemAllocAlign8(D_TERR_B00038 * 4);
    D_TERR_B00464 = _uvMemAllocAlign8(D_TERR_B00038 * 4);
    for (i = 0; i < D_TERR_B00038; i++) {
        D_TERR_B0003C[i] = 0xFFFF;
        D_TERR_B00464[i] = 1.0f;
    }
    D_TERR_B00040 = D_TERR_B0002C->unk04();
    D_TERR_B00044 = D_TERR_B0002C->unk08();
    D_TERR_B00048 = D_TERR_B0002C->unk0C();
    D_TERR_B00050 = D_TERR_B0002C->unk14();
    D_TERR_B0004C = D_TERR_B0002C->unk18();
    D_TERR_B00054 = D_TERR_B0002C->unk1C();
    D_TERR_B00058 = D_TERR_B0002C->unk3C();
    func_TERR_0C08C();
}

void func_TERR_005A4(void) {
    uvModuleRelease('IMTX');
    uvModuleRelease('FMTX');
    uvModuleRelease('FVEC');
    uvModuleRelease('STAT');
    uvModuleRelease('GMGR');
    uvModuleRelease('MATH');
    uvModuleRelease('MODL');
    uvModuleRelease('CHAN');
    uvModuleRelease('CBCK');
    uvModuleRelease('ISCT');
    uvModuleRelease('SORT');
}

void func_TERR_00640(s32 chan) {
    s32 cbChan;

    D_TERR_B00020->getProps(chan, 6, &cbChan, 0);
    D_TERR_B00024->add(cbChan, func_TERR_0078C, 0, 0x28);
    D_TERR_B00024->add(cbChan, func_TERR_0AC9C, 0, 0x2D);
    D_TERR_B00024->add(cbChan, func_TERR_0AE4C, 0, 0x64);
}

void func_TERR_006E0(s32 idx, s32 terraId) {
    if (terraId == 0xFFFF || terraId == -1) {
        D_TERR_B0003C[idx] = 0xFFFF;
    } else if (uvFtGetData('UVTR', terraId) == NULL) {
        D_TERR_B0003C[idx] = 0xFFFF;
    } else {
        D_TERR_B0003C[idx] = terraId;
    }
}

s32 func_TERR_00774(s32 idx) {
    return D_TERR_B0003C[idx];
}

// Pilotwings 64 _uvTerraDraw: queue the tiles of a channel's view polygon for drawing.
// Names follow Pilotwings 64's declaration list, whose order places every home slot; the
// variable reuses (uvct for the box, temp_fa0/temp_fa1 for a tile's centre and distance) and
// the explicit mask in one arm are what the ROM's registers need (see the dossier).
void func_TERR_0078C(s32 chan) {
    s32 i;
    s32 sp1A8;
    s32 sp1A4;
    TerrTile* tile;
    s32 sp19C;
    s32 var_a2;
    s32 var_a3;
    s32 sp190;
    s32 sp18C;
    f32 sp188;
    f32 sp184;
    TerrUVCT* uvct;
    TerrDrawTile* entry;
    f32 temp_fa0;
    f32 temp_ft3;
    f32 temp_fa1;
    f32 temp_fs0;
    f32 temp_fs1;
    f32 temp_fs2;
    Vec3F eye;
    Vec3F dir;
    f32 temp_fv1_2;
    f32 var_ft4;
    f32 var_fv0;
    u32 temp_v0_5;
    f32 temp_fs2_2;
    f32 temp_fs3;
    f32 temp_fs4_2;
    f32 temp_fs5;
    s32 tx;
    s32 ty;
    f32 sp110[5];
    f32 spFC[5];
    f32 spE8[5];
    u8 spE0[5];
    u16 spDE;
    f32 temp_fs4;
    f32 temp_ft4;
    f32 temp_ft5;
    s16 spCE;
    s16 spCC;
    TerrUVTR* spC8;
    u16 temp_s0_2;
    u16 var_s6;
    u16 temp_v0;
    TerrChanView* spBC;

    spBC = &D_TERR_B00034[chan];
    D_TERR_B00000 = 0;
    if (D_TERR_B0003C[chan] == 0xFFFF) {
        return;
    }
    spC8 = uvFtGetData('UVTR', D_TERR_B0003C[chan]);
    if (spC8 == NULL) {
        return;
    }
    func_TERR_0C218(chan);
    uvct = (TerrUVCT*)func_TERR_0C0F8(chan);

    sp188 = spC8->tileW;
    sp184 = spC8->tileH;

    var_a2 = ((((TerrBox*)uvct)->minX - spC8->box.minX) / sp188);
    var_a3 = ((((TerrBox*)uvct)->maxX - spC8->box.minX) / sp188);
    sp190 = ((((TerrBox*)uvct)->minY - spC8->box.minY) / sp184);
    sp18C = ((((TerrBox*)uvct)->maxY - spC8->box.minY) / sp184);
    if (var_a2 < 0) {
        var_a2 = 0;
    }
    if (var_a3 > spC8->countX - 1) {
        var_a3 = spC8->countX - 1;
    }
    if (sp190 < 0) {
        sp190 = 0;
    }
    if (sp18C > spC8->countY - 1) {
        sp18C = spC8->countY - 1;
    }

    for (i = 0; i < spBC->count; i++) {
        temp_fv1_2 = spBC->pts[i].x;
        temp_fa1 = spBC->pts[i].y;
        if (i < (spBC->count - 1)) {
            var_fv0 = spBC->pts[i + 1].x;
            var_ft4 = spBC->pts[i + 1].y;
        } else {
            var_fv0 = spBC->pts[0].x;
            var_ft4 = spBC->pts[0].y;
        }

        temp_fa0 = var_fv0 - temp_fv1_2;
        temp_ft3 = var_ft4 - temp_fa1;
        if (temp_fa0 == 0.0f) {
            sp110[i] = 2.1401436e9f;
            spE8[i] = 0.0f;
            spFC[i] = temp_fv1_2;
            if (temp_ft3 > 0.0f) {
                spE0[i] = 1;
            } else {
                spE0[i] = 0;
            }
        } else {
            if (temp_fa0 > 0.0f) {
                spE0[i] = 1;
            } else {
                spE0[i] = 0;
            }
            sp110[i] = (temp_ft3 / temp_fa0);
            spE8[i] = 1.0f / (temp_ft3 / temp_fa0);
            spFC[i] = temp_fa1 - ((temp_ft3 / temp_fa0) * temp_fv1_2);
        }
    }

    D_TERR_B00020->getProps(chan, 7, &eye, 0);
    D_TERR_B00020->getProps(chan, 8, &dir, 0);
    for (sp1A8 = var_a2; sp1A8 <= var_a3; sp1A8++) {
        for (sp1A4 = sp190; sp1A4 <= sp18C; sp1A4++) {
            // draw order reversed along an axis when D_TERR_B004AC asks for it
            if (D_TERR_B004AC != 0 && ((dir.x > 0.0f) ^ (D_TERR_B004AC == 2))) {
                tx = (var_a3 - sp1A8) + var_a2;
            } else {
                tx = sp1A8;
            }
            if (D_TERR_B004AC != 0 && ((dir.y > 0.0f) ^ (D_TERR_B004AC == 2))) {
                ty = (sp18C - sp1A4) + sp190;
            } else {
                ty = sp1A4;
            }
            sp19C = (spC8->countX * ty) + tx;
            tile = &spC8->tiles[sp19C];
            if (tile == NULL) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }
            temp_fs4 = tile->mtx.m[3][0] + uvct->center.x;
            temp_ft4 = tile->mtx.m[3][1] + uvct->center.y;
            temp_fa0 = tile->mtx.m[3][2] + uvct->center.z;
            if (!D_TERR_B00020->isVisible(chan, temp_fs4 - eye.x, temp_ft4 - eye.y, temp_fa0 - eye.z, uvct->radius)) {
                continue;
            }

            temp_fs0 = 15.0f / sp188;
            temp_fs1 = 15.0f / sp184;
            temp_fs2_2 = tile->mtx.m[3][0] - (0.5f * sp188);
            temp_fs3 = tile->mtx.m[3][0] + (0.5f * sp188);
            temp_fs4_2 = tile->mtx.m[3][1] + (0.5f * sp184);
            temp_fs5 = tile->mtx.m[3][1] - (0.5f * sp184);

            var_s6 = 0;
            spDE = 0xFFFF;
            for (i = 0; i < spBC->count; i++) {
                func_TERR_0B26C(&spCE, &spCC, &spDE, temp_fs2_2, temp_fs3, temp_fs4_2, temp_fs5, spFC[i], sp110[i], spE8[i], spE0[i], temp_fs0, temp_fs1);
                if (spCE >= 0) {
                    temp_s0_2 = func_TERR_0B0C4(spCE, spCC, 0);
                    temp_v0_5 = func_TERR_0B0C4(spCE, spCC, 1);
                    var_s6 |= temp_s0_2 & temp_v0_5;
                    if (spE0[i] != 0) {
                        spDE = (spDE & temp_v0_5) & 0xFFFF;
                    } else {
                        spDE &= temp_s0_2;
                    }
                }
                if (spDE == 0) {
                    break;
                }
            }

            temp_v0 = spDE & ~var_s6;

            if (spDE) {
                entry = &D_TERR_B004A8[D_TERR_B00000];
                entry->tile = tile;
                entry->mask = spDE;
                entry->edgeMask = temp_v0;
                entry->index = sp19C;
                temp_fs4 = eye.z - tile->mtx.m[3][2];
                temp_ft4 = eye.x - tile->mtx.m[3][0];
                temp_fa1 = eye.y - tile->mtx.m[3][1];
                entry->dist = D_TERR_B0001C->sqrtF(SQ(temp_fs4) + (SQ(temp_ft4) + SQ(temp_fa1)));
                D_TERR_B00000++;
            }
        }
    }
}

void func_TERR_00E70(s32 terraId, u32 surfaceId, f32 px, f32 py, f32* height, Vec3F* normal) {
    TerrGroup* group;
    TerrTile* tile;
    TerrUVTR* uvtr;
    TerrTri* tri;
    Vtx* vtx;
    f32 sp50;
    f32 sp4C;
    f32 sp48;
    u16 sp46;
    u16 sp44;
    f32 x0;
    f32 y0;
    f32 z0;
    f32 scale;

    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    group = &tile->uvct->groups[(surfaceId >> 12) & 0x3FF];
    tri = &group->tris[surfaceId & 0xFFF];
    vtx = tile->uvct->vtx;
    func_TERR_0B8C0(uvtr, px, py, 0.0f, &sp50, &sp4C, &sp48, &sp46, &sp44, 0);
    sp50 *= tile->uvct->unk2C;
    sp4C *= tile->uvct->unk2C;
    sp48 *= tile->uvct->unk30;
    scale = tile->uvct->unk2C / tile->uvct->unk30;
    if (D_TERR_B00028->surfNorm(vtx, tri->v0, tri->v1, tri->v2, normal, scale) == 0) {
        normal->x = 0.0f;
        normal->y = 0.0f;
        normal->z = 1.0f;
    }

    x0 = vtx[tri->v0].v.ob[0];
    y0 = vtx[tri->v0].v.ob[1];
    z0 = vtx[tri->v0].v.ob[2];
    if (normal->z != 0.0f) {
        *height = (((normal->x * (x0 - sp50)) + (normal->y * (y0 - sp4C))) / (normal->z * scale)) + z0;
        *height /= tile->uvct->unk30;
        *height += tile->mtx.m[3][2];
    }
}

void func_TERR_010B4(s32 terraId, u32 surfaceId, Vec3F* normal) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrTri* tri;

    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    uvct = tile->uvct;
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    tri = &group->tris[surfaceId & 0xFFF];
    if (D_TERR_B00028->surfNorm(uvct->vtx, tri->v0, tri->v1, tri->v2, normal, uvct->unk2C / uvct->unk30) == 0) {
        normal->x = 0.0f;
        normal->y = 0.0f;
        normal->z = 0.0f;
    }
}

// Pilotwings 64 uvTerraGetState
s32 func_TERR_011A4(s32 terraId, u32 surfaceId) {
    TerrUVCT* uvct;
    TerrUVTR* uvtr;
    s32 tileIdx;
    TerrTile* tile;
    TerrGroup* group;

    if (surfaceId == -1) {
        return 0xFFF;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0xFFF;
    }
    tileIdx = (surfaceId >> 22) & 0x3FF;
    if (tileIdx >= uvtr->countX * uvtr->countY) {
        return 0xFFF;
    }
    tile = &uvtr->tiles[tileIdx];
    if (tile == NULL) {
        return 0xFFF;
    }
    uvct = tile->uvct;
    if (uvct == NULL) {
        return 0xFFF;
    }
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    return group->state;
}

#define TERR_SPH_REJECT(i, p, s)                                                   \
    if (TERR_MIN(TERR_MIN(va->v.ob[i], vb->v.ob[i]), vc->v.ob[i]) - (p) > (s)) { \
        continue;                                                                  \
    }                                                                              \
    if ((p) - TERR_MAX(TERR_MAX(va->v.ob[i], vb->v.ob[i]), vc->v.ob[i]) > (s)) { \
        continue;                                                                  \
    }

// terrain triangles touched by the sphere (x, y, z) radius r
s32 func_TERR_01284(s32 terraId, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals) {
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 count;
    s32 i0;
    s32 i1;
    s32 j0;
    s32 j1;
    s32 tileIdx;
    s32 res;
    s32 haveQ;
    u16 mask;
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrTri* tri;
    Vtx* va;
    Vtx* vb;
    Vtx* vc;
    TerrQueryHit* q;
    f32 tx0;
    f32 tx1;
    f32 ty1;
    f32 ty0;
    f32 isx;
    f32 lx;
    f32 ly;
    f32 lz;
    f32 sr;
    f32 srz;
    f32 px;
    f32 py;
    f32 pz;
    f32 ratio;
    f32 isz;
    f32 zmin;

    haveQ = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0;
    }
    if (x + r < uvtr->box.minX) {
        return 0;
    }
    if (uvtr->box.maxX < x - r) {
        return 0;
    }
    if (y + r < uvtr->box.minY) {
        return 0;
    }
    if (uvtr->box.maxY < y - r) {
        return 0;
    }
    i0 = (s32)(((x - r) - uvtr->box.minX) / uvtr->tileW);
    i1 = (s32)(((x + r) - uvtr->box.minX) / uvtr->tileW);
    j0 = (s32)(((y - r) - uvtr->box.minY) / uvtr->tileH);
    j1 = (s32)(((y + r) - uvtr->box.minY) / uvtr->tileH);
    if (i0 < 0) {
        i0 = 0;
    }
    if (i1 > uvtr->countX - 1) {
        i1 = uvtr->countX - 1;
    }
    if (j0 < 0) {
        j0 = 0;
    }
    if (j1 > uvtr->countY - 1) {
        j1 = uvtr->countY - 1;
    }
    tx0 = uvtr->box.minX;
    count = 0;
    tx1 = uvtr->tileW + tx0;
    for (i = i0; i <= i1; i++) {
        ty0 = uvtr->box.minY;
        ty1 = uvtr->tileH + ty0;
        for (j = j0; j <= j1; j++) {
            tileIdx = uvtr->countX * j + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }
            zmin = z - r;
            if (tile->unk48 < zmin) {
                continue;
            }
            sr = uvct->unk2C * r;
            srz = uvct->unk30 * r;
            lx = x - tile->mtx.m[3][0];
            ly = y - tile->mtx.m[3][1];
            lz = z - tile->mtx.m[3][2];
            mask = func_TERR_0BBC0(lx, ly, r, tx0, tx1, ty0, ty1);
            px = uvct->unk2C * lx;
            py = uvct->unk2C * ly;
            pz = uvct->unk30 * lz;
            ratio = uvct->unk2C / uvct->unk30;
            for (k = 0; k < uvct->groupCount; k++) {
                group = &uvct->groups[k];
                if (!(group->mask & mask)) {
                    continue;
                }
                if (tile->mtx.m[3][2] + group->unk34 < zmin) {
                    continue;
                }
                if (!((lx - group->center.x) * (lx - group->center.x) + (ly - group->center.y) * (ly - group->center.y) + (lz - group->center.z) * (lz - group->center.z) <= (group->radius + r) * (group->radius + r))) {
                    continue;
                }
                for (l = 0; l < group->triCount; l++) {
                    tri = &group->tris[l];
                    if (!(tri->flags & mask)) {
                        continue;
                    }
                    va = &uvct->vtx[tri->v0];
                    vb = &uvct->vtx[tri->v1];
                    vc = &uvct->vtx[tri->v2];
                    TERR_SPH_REJECT(0, px, sr) TERR_SPH_REJECT(1, py, sr) TERR_SPH_REJECT(2, pz, srz)
                    if (count >= D_TERR_B0002C->unk10()) {
                        break;
                    }
                    res = D_TERR_B00028->unk1C(px, py, pz, sr, ratio, va->v.ob[0], va->v.ob[1], va->v.ob[2], vb->v.ob[0], vb->v.ob[1], vb->v.ob[2], vc->v.ob[0], vc->v.ob[1], vc->v.ob[2], &D_TERR_B00048[count], &D_TERR_B00040[count]);
                    if (res == 0) {
                        continue;
                    }
                    if (res == 1) {
                        D_TERR_B00054[count] |= 1;
                    } else {
                        D_TERR_B00054[count] &= ~1;
                    }
                    if (haveQ == 0) {
                        D_TERR_B0002C->unk2C(0, 1, &haveQ, 0);
                    }
                    if (haveQ != 0) {
                        isx = 1.0f / uvct->unk2C;
                        isz = 1.0f / uvct->unk30;
                        q = (TerrQueryHit*)D_TERR_B0002C->unk24() + count;
                        q->v[0].x = isx * va->v.ob[0] + tile->mtx.m[3][0];
                        q->v[0].y = isx * va->v.ob[1] + tile->mtx.m[3][1];
                        q->v[0].z = isz * va->v.ob[2] + tile->mtx.m[3][2];
                        q->v[1].x = isx * vb->v.ob[0] + tile->mtx.m[3][0];
                        q->v[1].y = isx * vb->v.ob[1] + tile->mtx.m[3][1];
                        q->v[1].z = isz * vb->v.ob[2] + tile->mtx.m[3][2];
                        q->v[2].x = isx * vc->v.ob[0] + tile->mtx.m[3][0];
                        q->v[2].y = isx * vc->v.ob[1] + tile->mtx.m[3][1];
                        q->v[2].z = isz * vc->v.ob[2] + tile->mtx.m[3][2];
                        q->normal = D_TERR_B00048[count];
                        q->flags |= 1;
                        q->state = group->state;
                    }
                    D_TERR_B00040[count] /= -r * uvct->unk2C;
                    D_TERR_B00044[count] = ((tileIdx & 0x3FF) << 22) + ((k & 0x3FF) << 12) + (l & 0xFFF);
                    count++;
                }
            }
            if (j <= j1) {
                ty0 += uvtr->tileH;
                ty1 += uvtr->tileH;
            }
        }
        if (i <= i1) {
            tx0 += uvtr->tileW;
            tx1 += uvtr->tileH;
        }
    }
    *surfaceIds = D_TERR_B00044;
    *dists = D_TERR_B00040;
    *normals = D_TERR_B00048;
    return count;
}
// Pilotwings 64 uvTerraGetBox
void* func_TERR_01E28(s32 terraId) {
    void* uvtr;

    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return NULL;
    }
    return uvtr;
}

// Pilotwings 64 uvTerraGetPt
u32 func_TERR_01E64(s32 terraId, f32 x, f32 y, s32** surfaceIds) {
    f32 px;
    f32 py;
    f32 pz;
    TerrUVTR* uvtr;
    u16 i;
    TerrTile* tile;
    u16 j;
    TerrUVCT* uvct;
    u16 mask;
    u32 count;
    u16 tileIdx;
    TerrGroup* group;
    TerrTri* tri;
    f32 x0;
    f32 x1;
    f32 x2;
    f32 y0;
    f32 y1;
    f32 y2;

    count = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (func_TERR_0B8C0(uvtr, x, y, 0.0f, &px, &py, &pz, &tileIdx, &mask, 0) == 0) {
        *surfaceIds = NULL;
        return 0;
    }
    tile = &uvtr->tiles[tileIdx];
    uvct = tile->uvct;
    if (uvct == NULL) {
        *surfaceIds = NULL;
        return 0;
    }

    px *= uvct->unk2C;
    py *= uvct->unk2C;
    pz *= uvct->unk30;
    for (i = 0; i < uvct->groupCount; i++) {
        group = &uvct->groups[i];
        if (!(group->mask & mask)) {
            continue;
        }

        for (j = 0; j < group->triCount; j++) {
            tri = &group->tris[j];
            if (!(tri->flags & mask)) {
                continue;
            }
            x0 = uvct->vtx[tri->v0].v.ob[0];
            x1 = uvct->vtx[tri->v1].v.ob[0];
            x2 = uvct->vtx[tri->v2].v.ob[0];
            if (x0 < px && x1 < px && x2 < px) {
                continue;
            }
            if (px < x0 && px < x1 && px < x2) {
                continue;
            }
            y0 = uvct->vtx[tri->v0].v.ob[1];
            y1 = uvct->vtx[tri->v1].v.ob[1];
            y2 = uvct->vtx[tri->v2].v.ob[1];
            if (y0 < py && y1 < py && y2 < py) {
                continue;
            }
            if (py < y0 && py < y1 && py < y2) {
                continue;
            }
            if (D_TERR_B00028->unk20(px, py, x0, y0, x1, y1, x2, y2, 1.0f) == 0) {
                continue;
            }
            D_TERR_B00044[count] = ((tileIdx & 0x3FF) << 22) + ((i & 0x3FF) << 12) + (j & 0xFFF);
            count++;
            if (count >= D_TERR_B0002C->unk10()) {
                break;
            }
        }
    }
    *surfaceIds = D_TERR_B00044;
    return count;
}

// reject the triangle when its box and the segment's box do not overlap along axis i; the
// three axes must share one source line (the scheduler breaks load ties by line)
#define TERR_BOX_REJECT(i, p, q)                                                           \
    if (TERR_MIN(TERR_MIN(va->v.ob[i], vb->v.ob[i]), vc->v.ob[i]) > TERR_MAX(p, q)) {     \
        continue;                                                                          \
    }                                                                                      \
    if (TERR_MAX(TERR_MAX(va->v.ob[i], vb->v.ob[i]), vc->v.ob[i]) < TERR_MIN(p, q)) {     \
        continue;                                                                          \
    }

// Pilotwings 64 uvTerraGetSeg: terrain triangles hit by the segment (x0, y0, z0)-(x1, y1, z1)
s32 func_TERR_02244(s32 terraId, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrTri* tri;
    Vtx* va;
    Vtx* vb;
    Vtx* vc;
    Vec3F normal;
    f32 p0x;
    f32 p0y;
    f32 p0z;
    f32 p1x;
    f32 p1y;
    f32 p1z;
    u16 tile0;
    u16 tile1;
    u16 mask0;
    u16 mask1;
    u16 flags;
    u8 count;
    f32 minX;
    f32 maxX;
    f32 minY;
    s32 j0;
    s32 j1;
    s32 tileIdx;
    s32 i1;
    s32 i0;
    s32 pad17C;
    f32 tileW;
    f32 tileH;
    f32 t;
    f32 bx0;
    f32 bx1;
    f32 by0;
    f32 by1;
    f32 sx0;
    f32 sx1;
    f32 sy0;
    f32 sy1;
    f32 ox0;
    f32 oy0;
    f32 ox1;
    f32 oy1;
    f32 sz0;
    f32 sz1;
    f32 ddx;
    f32 ddy;
    f32 ddz;
    f32 dz;
    f32 dx;
    f32 dy;
    f32 zmin;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    f32 fv0;
    f32 fv1;
    u8 sameTile;
    u8 sameMask;
    u8 ok0;
    u8 ok1;

    count = 0;
    if ((x0 == x1) && (y0 == y1) && (z0 == z1)) {
        *surfaceIds = NULL;
        *dists = NULL;
        return 0;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0;
    }

    tileW = uvtr->tileW;
    tileH = uvtr->tileH;
    ox0 = x0;
    oy0 = y0;
    ox1 = x1;
    oy1 = y1;
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    D_TERR_B00028->unk34(&x0, &y0, &x1, &y1, uvtr->box.minX, uvtr->box.maxX, uvtr->box.minY, uvtr->box.maxY);
    if (x0 == uvtr->box.maxX) {
        x0 -= 0.0001f * tileW;
    }
    if (x1 == uvtr->box.maxX) {
        x1 -= 0.0001f * tileW;
    }
    if (y0 == uvtr->box.maxY) {
        y0 -= 0.0001f * tileH;
    }
    if (y1 == uvtr->box.maxY) {
        y1 -= 0.0001f * tileH;
    }

    if ((ox0 != x0) && (dx != 0.0f)) {
        z0 += dz * ((x0 - ox0) / dx);
    } else if ((oy0 != y0) && (dy != 0.0f)) {
        z0 += dz * ((y0 - oy0) / dy);
    }
    if ((ox1 != x1) && (dx != 0.0f)) {
        z1 += dz * ((x1 - ox1) / dx);
    } else if ((oy1 != y1) && (dy != 0.0f)) {
        z1 += dz * ((y1 - oy1) / dy);
    }
    ddx = x1 - x0;
    ddy = y1 - y0;
    ddz = z1 - z0;
    if ((ddx == 0.0f) && (ddy == 0.0f) && (ddz == 0.0f)) {
        *surfaceIds = NULL;
        *dists = NULL;
        return 0;
    }
    ok0 = func_TERR_0B8C0(uvtr, x0, y0, z0, &p0x, &p0y, &p0z, &tile0, &mask0, 0);
    ok1 = func_TERR_0B8C0(uvtr, x1, y1, z1, &p1x, &p1y, &p1z, &tile1, &mask1, 0);
    if ((ok0 == 0) && (ok1 == 0)) {
        *surfaceIds = NULL;
        *dists = NULL;
        return 0;
    }
    sameTile = FALSE;
    sameMask = FALSE;
    if (tile0 == tile1) {
        sameTile = TRUE;
        if (mask0 == mask1) {
            sameMask = TRUE;
        }
    }
    if (sameTile) {
        i0 = i1 = (s32)((x0 - uvtr->box.minX) / tileW);
        j0 = j1 = (s32)((y0 - uvtr->box.minY) / tileH);
    } else {
        if (x1 < x0) {
            minX = x1;
            maxX = x0;
        } else {
            minX = x0;
            maxX = x1;
        }
        if (y1 < y0) {
            minY = y1;
            fv0 = y0;
        } else {
            fv0 = y1;
            minY = y0;
        }
        i0 = (s32)((minX - uvtr->box.minX) / tileW);
        i1 = (s32)((maxX - uvtr->box.minX) / tileW);
        j0 = (s32)((minY - uvtr->box.minY) / tileH);
        j1 = (s32)((fv0 - uvtr->box.minY) / tileH);
        if (i0 < 0) {
            i0 = 0;
        }
        if (i1 >= uvtr->countX) {
            i1 = uvtr->countX - 1;
        }
        if (j0 < 0) {
            j0 = 0;
        }
        if (j1 >= uvtr->countY) {
            j1 = uvtr->countY - 1;
        }
    }
    if (z0 < z1) {
        zmin = z0;
    } else {
        zmin = z1;
    }

    for (i = i0; i <= i1; i++) {
        for (j = j0; j <= j1; j++) {
            tileIdx = (uvtr->countX * j) + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            if (tile->unk48 < zmin) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }

            sx0 = x0;
            sy0 = y0;
            sx1 = x1;
            sy1 = y1;
            sz0 = z0 - tile->mtx.m[3][2];
            sz1 = z1 - tile->mtx.m[3][2];

            bx0 = tile->mtx.m[3][0] - (0.5f * tileW);
            bx1 = tile->mtx.m[3][0] + (0.5f * tileW);
            by1 = tile->mtx.m[3][1] + (0.5f * tileH);
            by0 = tile->mtx.m[3][1] - (0.5f * tileH);
            if (D_TERR_B00028->unk30(x0, y0, x1, y1, bx0, bx1, by0, by1) == 0) {
                continue;
            }
            if (!sameTile) {
                D_TERR_B00028->unk38(&sx0, &sy0, &sz0, &sx1, &sy1, &sz1, bx0, bx1, by0, by1);
                if ((sx0 == sx1) && (sy0 == sy1) && (sz0 == sz1)) {
                    continue;
                }
                flags = 0;
                if (sx0 == bx1) {
                    flags |= 1;
                }
                if (sy0 == by1) {
                    flags |= 2;
                }
                func_TERR_0B8C0(uvtr, sx0, sy0, sz0, &p0x, &p0y, &p0z, &tile0, &mask0, flags);
                flags = 0;
                if (sx1 == bx1) {
                    flags |= 1;
                }
                if (sy1 == by1) {
                    flags |= 2;
                }
                func_TERR_0B8C0(uvtr, sx1, sy1, sz1, &p1x, &p1y, &p1z, &tile1, &mask1, flags);
                if (mask0 != mask1) {
                    mask1 = func_TERR_0BD38(sx0, sy0, sx1, sy1, p0x, p0y, p1x, p1y, bx0, bx1, by1, by0, tile);
                }
            }
            if (!sameMask) {
                mask1 = func_TERR_0BD38(sx0, sy0, sx1, sy1, p0x, p0y, p1x, p1y, bx0, bx1, by1, by0, tile);
            }
            if (mask1 == 0) {
                continue;
            }

            p0x *= uvct->unk2C;
            p1x *= uvct->unk2C;
            p0y *= uvct->unk2C;
            p1y *= uvct->unk2C;
            p0z *= uvct->unk30;
            p1z *= uvct->unk30;
            for (k = 0; k < uvct->groupCount; k++) {
                group = &uvct->groups[k];
                if (!(group->mask & mask1)) {
                    continue;
                }
                if (tile->mtx.m[3][2] + group->unk34 < zmin) {
                    continue;
                }
                for (l = 0; l < group->triCount; l++) {
                    tri = &group->tris[l];
                    if (!(tri->flags & mask1)) {
                        continue;
                    }
                    va = &uvct->vtx[tri->v0];
                    vb = &uvct->vtx[tri->v1];
                    vc = &uvct->vtx[tri->v2];
                    TERR_BOX_REJECT(0, p0x, p1x) TERR_BOX_REJECT(1, p0y, p1y) TERR_BOX_REJECT(2, p0z, p1z)
                    if (D_TERR_B00028->unk2C(p0x, p0y, p0z, p1x, p1y, p1z, va->v.ob[0], va->v.ob[1], va->v.ob[2], vb->v.ob[0], vb->v.ob[1], vb->v.ob[2], vc->v.ob[0], vc->v.ob[1], vc->v.ob[2], 1.0f, 1.0f, &t, &normal) == 0) {
                        continue;
                    }
                    if (flags != 0) {
                        if (dx != 0.0f) {
                            t = (((sx1 - sx0) / dx) * t) + ((sx0 - ox0) / dx);
                        } else if (dy != 0.0f) {
                            t = (((sy1 - sy0) / dy) * t) + ((sy0 - oy0) / dy);
                        }
                    }
                    if (t < 0.0f) {
                        t = 0.0f;
                    } else if (t > 1.0f) {
                        t = 1.0f;
                    }
                    if (count >= D_TERR_B0002C->unk10()) {
                        break;
                    }
                    D_TERR_B00044[count] = ((tileIdx & 0x3FF) << 22) + ((k & 0x3FF) << 12) + (l & 0xFFF);
                    D_TERR_B00040[count] = t;
                    D_TERR_B00008->copy(&D_TERR_B00048[count], &normal);
                    count++;
                }
            }
        }
    }
    *surfaceIds = D_TERR_B00044;
    *dists = D_TERR_B00040;
    return count;
}
// Pilotwings 64 uvTerraGetColor
void func_TERR_03270(s32 terraId, u32 surfaceId, u8* r, u8* g, u8* b) {
    TerrUVCT* uvct;
    TerrUVTR* uvtr;
    TerrGroup* group;
    TerrTri* tri;
    Vtx* vtx;
    TerrTile* tile;

    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    if (tile == NULL) {
        return;
    }
    uvct = tile->uvct;
    if (uvct == NULL) {
        return;
    }
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    tri = &group->tris[surfaceId & 0xFFF];
    vtx = uvct->vtx;
    *r = (vtx[tri->v0].v.cn[0] + vtx[tri->v1].v.cn[0] + vtx[tri->v2].v.cn[0]) / 3;
    *g = (vtx[tri->v0].v.cn[1] + vtx[tri->v1].v.cn[1] + vtx[tri->v2].v.cn[1]) / 3;
    *b = (vtx[tri->v0].v.cn[2] + vtx[tri->v1].v.cn[2] + vtx[tri->v2].v.cn[2]) / 3;
}

// the three vertex positions of a surface triangle
void func_TERR_03464(s32 terraId, u32 surfaceId, Vec3F* p0, Vec3F* p1, Vec3F* p2) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrTri* tri;
    Vtx* vtx;
    u32 id;

    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    // a copy: its reads are free for the optimiser's 20-reference block cut (see the dossier)
    id = surfaceId;
    tile = &uvtr->tiles[(id >> 22) & 0x3FF];
    uvct = tile->uvct;
    group = &uvct->groups[(id >> 12) & 0x3FF];
    tri = &group->tris[id & 0xFFF];
    vtx = uvct->vtx;
    p0->x = vtx[tri->v0].v.ob[0];
    p0->y = vtx[tri->v0].v.ob[1];
    p0->z = vtx[tri->v0].v.ob[2];
    p1->x = vtx[tri->v1].v.ob[0];
    p1->y = vtx[tri->v1].v.ob[1];
    p1->z = vtx[tri->v1].v.ob[2];
    p2->x = vtx[tri->v2].v.ob[0];
    p2->y = vtx[tri->v2].v.ob[1];
    p2->z = vtx[tri->v2].v.ob[2];
}

s32 func_TERR_03630(s32 terraId, f32 x, f32 y, f32* cx, f32* cy) {
    TerrUVTR* uvtr;
    s32 ix;
    s32 iy;
    s32 idx;

    *cx = x;
    *cy = y;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0;
    }
    ix = (s32)(x - uvtr->box.minX) / (s32)uvtr->tileW;
    iy = (s32)(y - uvtr->box.minY) / (s32)uvtr->tileH;
    if (ix >= uvtr->countX || ix < 0 || iy >= uvtr->countY || iy < 0) {
        *cx = x;
        *cy = y;
        return 0;
    }
    idx = uvtr->countX * iy + ix;
    *cx = uvtr->tiles[idx].mtx.m[3][0];
    *cy = uvtr->tiles[idx].mtx.m[3][1];
    return 1;
}

s32 func_TERR_037B8(s32 terraId, u32 surfaceId, f32* x, f32* y) {
    TerrUVTR* uvtr;

    *x = 0.0f;
    *y = 0.0f;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0;
    }
    *x = uvtr->tiles[(surfaceId >> 22) & 0x3FF].mtx.m[3][0];
    *y = uvtr->tiles[(surfaceId >> 22) & 0x3FF].mtx.m[3][1];
    return 1;
}

// static objects (flags & 2) and terrain triangles (flags & 4) hit by the segment
// (x0, y0, z0)-(x1, y1, z1): 02244's terrain part and 09394's object part under one tile loop.
// The second degenerate test through ddx/ddy/ddz as in 02244 (the x difference folds into a
// direct compare, the y and z ones keep their subtractions) and the else arms of the min/max
// tests assigning fv0/fv1 decided the prologue's register allocation.
s32 func_TERR_0385C(s32 terraId, s32 flags, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists, Vec3F** normals, s32** hitFlags) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrTri* tri;
    Vtx* va;
    Vtx* vb;
    Vtx* vc;
    TerrSobj* sobj;
    TerrModel* uvmd;
    Vec3F normal;
    f32 p0x;
    f32 p0y;
    f32 p0z;
    f32 p1x;
    f32 p1y;
    f32 p1z;
    u16 tile0;
    u16 tile1;
    u16 mask0;
    u16 mask1;
    u16 edge;
    u16 pad1B0;
    f32 minX;
    f32 minY;
    s32 j0;
    s32 j1;
    s32 i1;
    s32 i0;
    s32 id;
    s32 pad178;
    f32 tileW;
    f32 tileH;
    f32 t;
    f32 bx0;
    f32 bx1;
    f32 by0;
    f32 by1;
    f32 sx0;
    f32 sx1;
    f32 sy0;
    f32 sy1;
    f32 ox0;
    f32 oy0;
    f32 ox1;
    f32 oy1;
    f32 sz0;
    f32 sz1;
    f32 ddx;
    f32 ddy;
    f32 ddz;
    f32 dz;
    f32 dx;
    f32 dy;
    f32 zmin;
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 g;
    s32 tileIdx;
    f32 fv0;
    f32 fv1;
    u8 sameTile;
    u8 sameMask;
    u8 ok0;
    u8 ok1;
    f32 px;
    f32 py;
    f32 pz;
    f32 r;

    *D_TERR_B00050 = 0;
    if ((x0 == x1) && (y0 == y1) && (z0 == z1)) {
        if (flags & 2) {
            if (z1 != 0.0f) {
                z1 *= 1.0001f;
            } else {
                z1 += 0.0001f;
            }
        } else {
            return 0;
        }
    }
    uvtr = uvFtGetData('UVTR', terraId);

    tileW = uvtr->tileW;
    tileH = uvtr->tileH;
    ox0 = x0;
    oy0 = y0;
    ox1 = x1;
    oy1 = y1;
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    D_TERR_B00028->unk34(&x0, &y0, &x1, &y1, uvtr->box.minX, uvtr->box.maxX, uvtr->box.minY, uvtr->box.maxY);
    if (x0 == uvtr->box.maxX) {
        x0 -= 0.0001f * tileW;
    }
    if (x1 == uvtr->box.maxX) {
        x1 -= 0.0001f * tileW;
    }
    if (y0 == uvtr->box.maxY) {
        y0 -= 0.0001f * tileH;
    }
    if (y1 == uvtr->box.maxY) {
        y1 -= 0.0001f * tileH;
    }

    if ((ox0 != x0) && (dx != 0.0f)) {
        z0 += dz * ((x0 - ox0) / dx);
    } else if ((oy0 != y0) && (dy != 0.0f)) {
        z0 += dz * ((y0 - oy0) / dy);
    }
    if ((ox1 != x1) && (dx != 0.0f)) {
        z1 += dz * ((x1 - ox1) / dx);
    } else if ((oy1 != y1) && (dy != 0.0f)) {
        z1 += dz * ((y1 - oy1) / dy);
    }
    ddx = x1 - x0;
    ddy = y1 - y0;
    ddz = z1 - z0;
    if ((ddx == 0.0f) && (ddy == 0.0f) && (ddz == 0.0f)) {
        if (flags & 2) {
            id = func_TERR_0888C(terraId, x0, y0, z0);
            if (id == -1) {
                return 0;
            }
            D_TERR_B00044[0] = id;
            D_TERR_B00040[0] = 0.0f;
            D_TERR_B00054[0] |= 2;
            D_TERR_B00054[0] &= ~4;
            D_TERR_B00048[0].x = 0.0f;
            D_TERR_B00048[0].y = 0.0f;
            D_TERR_B00048[0].z = 1.0f;
            *surfaceIds = D_TERR_B00044;
            *dists = D_TERR_B00040;
            *normals = D_TERR_B00048;
            *hitFlags = D_TERR_B00054;
            return 1;
        }
        return 0;
    }
    ok0 = func_TERR_0B8C0(uvtr, x0, y0, z0, &p0x, &p0y, &p0z, &tile0, &mask0, 0);
    ok1 = func_TERR_0B8C0(uvtr, x1, y1, z1, &p1x, &p1y, &p1z, &tile1, &mask1, 0);
    if ((ok0 == 0) && (ok1 == 0)) {
        return 0;
    }
    if (tile0 == tile1) {
        sameTile = TRUE;
        if (mask0 == mask1) {
            sameMask = TRUE;
        } else {
            sameMask = FALSE;
        }
    } else {
        sameTile = FALSE;
        sameMask = FALSE;
    }
    if (sameTile) {
        i0 = i1 = (s32)((x0 - uvtr->box.minX) / tileW);
        j0 = j1 = (s32)((y0 - uvtr->box.minY) / tileH);
    } else {
        if (x1 < x0) {
            minX = x1;
            fv0 = x0;
        } else {
            minX = x0;
            fv0 = x1;
        }
        if (y1 < y0) {
            minY = y1;
            fv1 = y0;
        } else {
            minY = y0;
            fv1 = y1;
        }
        i0 = (s32)((minX - uvtr->box.minX) / tileW);
        i1 = (s32)((fv0 - uvtr->box.minX) / tileW);
        j0 = (s32)((minY - uvtr->box.minY) / tileH);
        j1 = (s32)((fv1 - uvtr->box.minY) / tileH);
        if (i0 < 0) {
            i0 = 0;
        }
        if (i1 >= uvtr->countX) {
            i1 = uvtr->countX - 1;
        }
        if (j0 < 0) {
            j0 = 0;
        }
        if (j1 >= uvtr->countY) {
            j1 = uvtr->countY - 1;
        }
    }
    if (z0 < z1) {
        zmin = z0;
    } else {
        zmin = z1;
    }

    for (i = i0; i <= i1; i++) {
        for (j = j0; j <= j1; j++) {
            tileIdx = (uvtr->countX * j) + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            if (tile->unk48 < zmin) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }

            sx0 = x0;
            sy0 = y0;
            sx1 = x1;
            sy1 = y1;
            sz0 = z0 - tile->mtx.m[3][2];
            sz1 = z1 - tile->mtx.m[3][2];

            bx0 = tile->mtx.m[3][0] - (0.5f * tileW);
            bx1 = tile->mtx.m[3][0] + (0.5f * tileW);
            by1 = tile->mtx.m[3][1] + (0.5f * tileH);
            by0 = tile->mtx.m[3][1] - (0.5f * tileH);
            if (D_TERR_B00028->unk30(x0, y0, x1, y1, bx0, bx1, by0, by1) == 0) {
                continue;
            }
            if (!sameTile) {
                D_TERR_B00028->unk38(&sx0, &sy0, &sz0, &sx1, &sy1, &sz1, bx0, bx1, by0, by1);
                if ((sx0 == sx1) && (sy0 == sy1) && (sz0 == sz1)) {
                    continue;
                }
                edge = 0;
                if (sx0 == bx1) {
                    edge |= 1;
                }
                if (sy0 == by1) {
                    edge |= 2;
                }
                func_TERR_0B8C0(uvtr, sx0, sy0, sz0, &p0x, &p0y, &p0z, &tile0, &mask0, edge);
                edge = 0;
                if (sx1 == bx1) {
                    edge |= 1;
                }
                if (sy1 == by1) {
                    edge |= 2;
                }
                func_TERR_0B8C0(uvtr, sx1, sy1, sz1, &p1x, &p1y, &p1z, &tile1, &mask1, edge);
                if (mask0 != mask1) {
                    mask1 = func_TERR_0BD38(sx0, sy0, sx1, sy1, p0x, p0y, p1x, p1y, bx0, bx1, by1, by0, tile);
                }
            }
            if (!sameMask) {
                mask1 = func_TERR_0BD38(sx0, sy0, sx1, sy1, p0x, p0y, p1x, p1y, bx0, bx1, by1, by0, tile);
            }
            if (mask1 == 0) {
                continue;
            }

            p0x *= uvct->unk2C;
            p1x *= uvct->unk2C;
            p0y *= uvct->unk2C;
            p1y *= uvct->unk2C;
            p0z *= uvct->unk30;
            p1z *= uvct->unk30;
            if (flags & 2) {
                for (k = 0; k < tile->uvct->sobjCount; k++) {
                    sobj = &tile->uvct->sobjs[k];
                    if (!(mask1 & sobj->mask)) {
                        continue;
                    }
                    if (tile->mtx.m[3][2] + sobj->unk3C < zmin) {
                        continue;
                    }
                    px = sobj->pos.x;
                    py = sobj->pos.y;
                    pz = sobj->pos.z;
                    r = sobj->radius;
                    if (r + px < TERR_MIN(p0x, p1x)) {
                        continue;
                    }
                    if (TERR_MAX(p0x, p1x) < r - px) {
                        continue;
                    }
                    if (r + py < TERR_MIN(p0y, p1y)) {
                        continue;
                    }
                    if (TERR_MAX(p0y, p1y) < r - py) {
                        continue;
                    }
                    if (r + pz < TERR_MIN(p0z, p1z)) {
                        continue;
                    }
                    if (TERR_MAX(p0z, p1z) < r - pz) {
                        continue;
                    }
                    if (D_TERR_B00028->unk04(p0x, p0y, p0z, p1x, p1y, p1z, px, py, pz, r, &t) != 0) {
                        uvmd = uvFtGetData('UVMD', sobj->modelId);
                        if (uvmd == NULL) {
                            continue;
                        }
                        *D_TERR_B0004C = (tile->unk44 << 12) | k;
                        if (!(uvmd->flags & 6)) {
                            if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                                break;
                            }
                            D_TERR_B00044[*D_TERR_B00050] = *D_TERR_B0004C;
                            D_TERR_B00040[*D_TERR_B00050] = t;
                            D_TERR_B00028->unk14(x0, y0, z0, x1, y1, z1, t, tile->mtx.m[3][0] + sobj->pos.x,
                                                 tile->mtx.m[3][1] + sobj->pos.y, tile->mtx.m[3][2] + sobj->pos.z,
                                                 &D_TERR_B00048[*D_TERR_B00050]);
                            (*D_TERR_B00050)++;
                        } else {
                            func_TERR_0A79C(p0x, p0y, p0z, p1x, p1y, p1z, sobj);
                        }
                    }
                }
            }
            for (k = 0; k < *D_TERR_B00050; k++) {
                D_TERR_B00054[k] |= 2;
                D_TERR_B00054[k] &= ~4;
            }
            if (flags & 4) {
                for (g = 0; g < uvct->groupCount; g++) {
                    group = &uvct->groups[g];
                    if (!(group->mask & mask1)) {
                        continue;
                    }
                    if (tile->mtx.m[3][2] + group->unk34 < zmin) {
                        continue;
                    }
                    for (l = 0; l < group->triCount; l++) {
                        tri = &group->tris[l];
                        if (!(tri->flags & mask1)) {
                            continue;
                        }
                        va = &uvct->vtx[tri->v0];
                        vb = &uvct->vtx[tri->v1];
                        vc = &uvct->vtx[tri->v2];
                        TERR_BOX_REJECT(0, p0x, p1x) TERR_BOX_REJECT(1, p0y, p1y) TERR_BOX_REJECT(2, p0z, p1z)
                        if (D_TERR_B00028->unk2C(p0x, p0y, p0z, p1x, p1y, p1z, va->v.ob[0], va->v.ob[1], va->v.ob[2], vb->v.ob[0], vb->v.ob[1], vb->v.ob[2], vc->v.ob[0], vc->v.ob[1], vc->v.ob[2], 1.0f, 1.0f, &t, &normal) == 0) {
                            continue;
                        }
                        if (edge != 0) {
                            if (dx != 0.0f) {
                                t = (((sx1 - sx0) / dx) * t) + ((sx0 - ox0) / dx);
                            } else if (dy != 0.0f) {
                                t = (((sy1 - sy0) / dy) * t) + ((sy0 - oy0) / dy);
                            }
                        }
                        if (t < 0.0f) {
                            t = 0.0f;
                        } else if (t > 1.0f) {
                            t = 1.0f;
                        }
                        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                            break;
                        }
                        k = *D_TERR_B00050;
                        D_TERR_B00044[k] = ((tileIdx & 0x3FF) << 22) + ((g & 0x3FF) << 12) + (l & 0xFFF);
                        D_TERR_B00040[k] = t;
                        D_TERR_B00054[k] |= 4;
                        D_TERR_B00054[k] &= ~2;
                        D_TERR_B00008->copy(&D_TERR_B00048[k], &normal);
                        (*D_TERR_B00050)++;
                    }
                }
            }
        }
    }
    if (*D_TERR_B00050 != 0) {
        *surfaceIds = D_TERR_B00044;
        *dists = D_TERR_B00040;
        *hitFlags = D_TERR_B00054;
        *normals = D_TERR_B00048;
    }
    return *D_TERR_B00050;
}

// static objects (flags & 2) and terrain triangles (flags & 4) touched by the sphere (x, y, z)
// radius r
s32 func_TERR_04E14(s32 terraId, s32 flags, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals, s32** hitFlags) {
    s32 i;
    s32 j;
    s32 k;
    s32 l;
    s32 n;
    s32 i0;
    s32 i1;
    s32 j0;
    s32 j1;
    s32 tileIdx;
    s32 m;
    s32 haveQ;
    u16 mask;
    f32 lx;
    f32 ly;
    f32 lz;
    f32 sr;
    f32 srz;
    f32 ratio;
    f32 tx0;
    f32 tx1;
    f32 ty1;
    f32 ty0;
    f32 px;
    f32 py;
    f32 pz;
    s32 res;
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrGroup* group;
    TerrSobj* sobj;
    TerrModel* uvmd;
    TerrTri* tri;
    Vtx* va;
    Vtx* vb;
    Vtx* vc;
    TerrQueryHit* q;
    Vec3F* nrm;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 ssr;
    f32 d;
    Mtx4F tmp;
    TerrQueryBox* bx;
    f32 isx;
    f32 isz;

    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0;
    }
    if (x + r < uvtr->box.minX) {
        return 0;
    }
    if (uvtr->box.maxX < x - r) {
        return 0;
    }
    if (y + r < uvtr->box.minY) {
        return 0;
    }
    if (uvtr->box.maxY < y - r) {
        return 0;
    }
    uvTimerStart(D_TERR_B004B8);
    i0 = (s32)(((x - r) - uvtr->box.minX) / uvtr->tileW);
    i1 = (s32)(((x + r) - uvtr->box.minX) / uvtr->tileW);
    j0 = (s32)(((y - r) - uvtr->box.minY) / uvtr->tileH);
    j1 = (s32)(((y + r) - uvtr->box.minY) / uvtr->tileH);
    if (i0 < 0) {
        i0 = 0;
    }
    if (i1 > uvtr->countX - 1) {
        i1 = uvtr->countX - 1;
    }
    if (j0 < 0) {
        j0 = 0;
    }
    if (j1 > uvtr->countY - 1) {
        j1 = uvtr->countY - 1;
    }
    *D_TERR_B00050 = 0;
    *D_TERR_B00058 = 0;
    tx0 = uvtr->box.minX;
    tx1 = uvtr->tileW + tx0;
    D_TERR_B0002C->unk2C(0, 1, &haveQ, 0);
    for (i = i0; i <= i1; i++) {
        ty0 = uvtr->box.minY;
        ty1 = uvtr->tileH + ty0;
        for (j = j0; j <= j1; j++) {
            tileIdx = uvtr->countX * j + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }
            sr = uvct->unk2C * r;
            srz = uvct->unk30 * r;
            lx = x - tile->mtx.m[3][0];
            ly = y - tile->mtx.m[3][1];
            lz = z - tile->mtx.m[3][2];
            px = uvct->unk2C * lx;
            py = uvct->unk2C * ly;
            pz = uvct->unk30 * lz;
            ratio = uvct->unk2C / uvct->unk30;
            mask = func_TERR_0BBC0(lx, ly, r, tx0, tx1, ty0, ty1);
            uvTimerStart(D_TERR_B004C0);
            if (flags & 2) {
                for (k = 0; k < uvct->sobjCount; k++) {
                    sobj = &uvct->sobjs[k];
                    if (!(sobj->unk40 & 1)) {
                        continue;
                    }
                    if (sobj->modelId == 0xFFFF) {
                        continue;
                    }
                    if (!(sobj->mask & mask)) {
                        continue;
                    }
                    ssr = sobj->radius;
                    sx = sobj->pos.x;
                    sy = sobj->pos.y;
                    sz = sobj->pos.z;
                    if (lx + ssr + r < sx) {
                        continue;
                    }
                    if (sx < (lx - ssr) - r) {
                        continue;
                    }
                    if (ly + ssr + r < sy) {
                        continue;
                    }
                    if (sy < (ly - ssr) - r) {
                        continue;
                    }
                    if (lz + ssr + r < sz) {
                        continue;
                    }
                    if (sz < (lz - ssr) - r) {
                        continue;
                    }
                    if (D_TERR_B00028->unk0C(lx, ly, lz, r, sx, sy, sz, ssr) == 0) {
                        continue;
                    }
                    uvmd = uvFtGetData('UVMD', sobj->modelId);
                    if (uvmd == NULL) {
                        continue;
                    }
                    *D_TERR_B0004C = (tile->unk44 << 12) | k;
                    if (uvmd->flags & 0x76) {
                        m = *D_TERR_B00058;
                        n = *D_TERR_B00050;
                        func_TERR_0A08C(lx, ly, lz, r, sobj);
                        q = (TerrQueryHit*)D_TERR_B0002C->unk24() + n;
                        for (; n < *D_TERR_B00050; n++) {
                            if (haveQ) {
                                if (q->flags & 1) {
                                    q->v[0].x += tile->mtx.m[3][0];
                                    q->v[0].y += tile->mtx.m[3][1];
                                    q->v[0].z += tile->mtx.m[3][2];
                                    q->v[1].x += tile->mtx.m[3][0];
                                    q->v[1].y += tile->mtx.m[3][1];
                                    q->v[1].z += tile->mtx.m[3][2];
                                    q->v[2].x += tile->mtx.m[3][0];
                                    q->v[2].y += tile->mtx.m[3][1];
                                    q->v[2].z += tile->mtx.m[3][2];
                                } else {
                                    D_TERR_B00004->mulBA(&tmp, &q->mtx, &tile->mtx2);
                                    D_TERR_B00004->copy(&q->mtx, &tmp);
                                }
                                q++;
                            }
                            D_TERR_B00054[n] |= 2;
                            D_TERR_B00054[n] &= ~4;
                        }
                        if (D_TERR_B0002C->unk38() != NULL) {
                            bx = (TerrQueryBox*)D_TERR_B0002C->unk38() + m;
                            for (; m < *D_TERR_B00058; m++) {
                                D_TERR_B00008->add(&bx->p1, &bx->p1, (Vec3F*)&tile->mtx.m[3][0]);
                                D_TERR_B00008->add(&bx->p0, &bx->p0, (Vec3F*)&tile->mtx.m[3][0]);
                                bx++;
                            }
                        }
                        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                            j = j1 + 1;
                            i = i1 + 1;
                            break;
                        }
                    } else {
                        D_TERR_B00044[*D_TERR_B00050] = *D_TERR_B0004C;
                        nrm = &D_TERR_B00048[*D_TERR_B00050];
                        nrm->x = lx - sx;
                        nrm->y = ly - sy;
                        nrm->z = lz - sz;
                        d = (r - (D_TERR_B0001C->sqrtF(nrm->x * nrm->x + nrm->y * nrm->y + nrm->z * nrm->z) - ssr)) / r;
                        if (d < 0.0f) {
                            D_TERR_B00040[*D_TERR_B00050] = d;
                        } else {
                            D_TERR_B00040[*D_TERR_B00050] = 0.0f;
                        }
                        D_TERR_B00054[*D_TERR_B00050] |= 1;
                        D_TERR_B00008->normal(nrm, nrm);
                        (*D_TERR_B00050)++;
                        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                            j = j1 + 1;
                            i = i1 + 1;
                            break;
                        }
                    }
                }
            }
            uvTimerStop(D_TERR_B004C0);
            uvTimerStart(D_TERR_B004BC);
            if ((flags & 4) && (*D_TERR_B00050 < D_TERR_B0002C->unk10())) {
                for (k = 0; k < uvct->groupCount; k++) {
                    group = &uvct->groups[k];
                    if (!(group->mask & mask)) {
                        continue;
                    }
                    res = (lx - group->center.x) * (lx - group->center.x) + (ly - group->center.y) * (ly - group->center.y) + (lz - group->center.z) * (lz - group->center.z) <= (group->radius + r) * (group->radius + r);
                    if (!res) {
                        continue;
                    }
                    for (l = 0; l < group->triCount; l++) {
                        tri = &group->tris[l];
                        if (!(tri->flags & mask)) {
                            continue;
                        }
                        va = &uvct->vtx[tri->v0];
                        vb = &uvct->vtx[tri->v1];
                        vc = &uvct->vtx[tri->v2];
                        TERR_SPH_REJECT(0, px, sr) TERR_SPH_REJECT(1, py, sr) TERR_SPH_REJECT(2, pz, srz)
                        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                            break;
                        }
                        res = D_TERR_B00028->unk1C(px, py, pz, sr, ratio, va->v.ob[0], va->v.ob[1], va->v.ob[2], vb->v.ob[0], vb->v.ob[1], vb->v.ob[2], vc->v.ob[0], vc->v.ob[1], vc->v.ob[2], &D_TERR_B00048[*D_TERR_B00050], &D_TERR_B00040[*D_TERR_B00050]);
                        if (res == 0) {
                            continue;
                        }
                        if (res == 1) {
                            D_TERR_B00054[*D_TERR_B00050] |= 1;
                        } else {
                            D_TERR_B00054[*D_TERR_B00050] &= ~1;
                        }
                        D_TERR_B00054[*D_TERR_B00050] |= 4;
                        D_TERR_B00054[*D_TERR_B00050] &= ~2;
                        if (haveQ) {
                            isx = 1.0f / uvct->unk2C;
                            isz = 1.0f / uvct->unk30;
                            q = (TerrQueryHit*)D_TERR_B0002C->unk24() + *D_TERR_B00050;
                            q->v[0].x = isx * va->v.ob[0] + tile->mtx.m[3][0];
                            q->v[0].y = isx * va->v.ob[1] + tile->mtx.m[3][1];
                            q->v[0].z = isz * va->v.ob[2] + tile->mtx.m[3][2];
                            q->v[1].x = isx * vb->v.ob[0] + tile->mtx.m[3][0];
                            q->v[1].y = isx * vb->v.ob[1] + tile->mtx.m[3][1];
                            q->v[1].z = isz * vb->v.ob[2] + tile->mtx.m[3][2];
                            q->v[2].x = isx * vc->v.ob[0] + tile->mtx.m[3][0];
                            q->v[2].y = isx * vc->v.ob[1] + tile->mtx.m[3][1];
                            q->v[2].z = isz * vc->v.ob[2] + tile->mtx.m[3][2];
                            q->normal = D_TERR_B00048[*D_TERR_B00050];
                            q->flags |= 1;
                            q->state = group->state;
                        }
                        D_TERR_B00040[*D_TERR_B00050] /= -r * uvct->unk2C;
                        D_TERR_B00044[*D_TERR_B00050] = ((tileIdx & 0x3FF) << 22) + ((k & 0x3FF) << 12) + (l & 0xFFF);
                        (*D_TERR_B00050)++;
                    }
                }
            }
            uvTimerStop(D_TERR_B004BC);
            if (j <= j1) {
                ty0 += uvtr->tileH;
                ty1 += uvtr->tileH;
            }
        }
        if (i <= i1) {
            tx0 += uvtr->tileW;
            tx1 += uvtr->tileH;
        }
    }
    *surfaceIds = D_TERR_B00044;
    *dists = D_TERR_B00040;
    *normals = D_TERR_B00048;
    *hitFlags = D_TERR_B00054;
    uvTimerStop(D_TERR_B004B8);
    return *D_TERR_B00050;
}
s32 func_TERR_060A4(s32 terraId, u32 surfaceId) {
    TerrUVCT* uvct;
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrGroup* group;
    s32 state;

    if (surfaceId == -1) {
        return 0xFFF;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return 0xFFF;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    if (tile == NULL) {
        return 0xFFF;
    }
    uvct = tile->uvct;
    if (uvct == NULL) {
        return 0xFFF;
    }
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    state = group->state;
    return state & 0xFFF;
}

// the surface ids of every triangle whose group state is `state`
s32 func_TERR_06160(s32 terraId, s32 state, s32** out) {
    s32* buf;
    TerrUVTR* uvtr;
    s32 st;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 groupCount;
    s32 triCount;
    TerrTile* tile;
    TerrGroup* group;
    s32 count;
    s32 id;

    buf = D_TERR_B00044;
    count = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        *out = NULL;
        return 0;
    }
    n = uvtr->countX * uvtr->countY;
    for (i = 0; i < n; i++) {
        tile = &uvtr->tiles[i];
        if (tile == NULL) {
            continue;
        }
        // one variable holds the contour first, then each group (the ROM colours both a0)
        group = (TerrGroup*)tile->uvct;
        if (group == NULL) {
            continue;
        }
        groupCount = ((TerrUVCT*)group)->groupCount;
        for (j = 0; j < groupCount; j++) {
            group = &tile->uvct->groups[j];
            triCount = group->triCount;
            if (triCount == 0) {
                continue;
            }
            st = group->state & 0xFFF;
            if (st == state) {
                for (k = 0; k < triCount; k++) {
                    id = ((i & 0x3FF) << 22) + ((j & 0x3FF) << 12) + (k & 0xFFF);
                    buf[count] = id;
                    count++;
                }
            }
        }
    }
    *out = buf;
    return count;
}

s32 func_TERR_06324(Vtx* v0, Vtx* v1, Vtx* v2, f32* w0, f32* w1, f32* w2, f32 x, f32 y) {
    s32 i;
    s32 count;
    Vtx* v[3];
    Vtx* tv;
    f32* w[3];
    f32* tw;
    f32 x1;
    f32 x2;
    f32 f;

    *w0 = *w1 = *w2 = 0.333f;
    v[0] = v0;
    v[1] = v1;
    v[2] = v2;
    w[0] = w0;
    w[1] = w1;
    w[2] = w2;
    count = 0;
    for (i = 0; i < 3; i++) {
        if (v[i]->v.ob[1] < y) {
            count++;
        }
    }
    if (count == 3 || count == 0) {
        return 0;
    }
    if (count == 1) {
        for (i = 1; i < 3; i++) {
            if (v[i]->v.ob[1] < y) {
                tv = v[i];
                tw = w[i];
                v[i] = v[0];
                w[i] = w[0];
                v[0] = tv;
                w[0] = tw;
                break;
            }
        }
    } else {
        for (i = 1; i < 3; i++) {
            if (y < v[i]->v.ob[1]) {
                tv = v[i];
                tw = w[i];
                v[i] = v[0];
                w[i] = w[0];
                v[0] = tv;
                w[0] = tw;
                break;
            }
        }
    }
    if ((f32)(v[1]->v.ob[1] - v[0]->v.ob[1]) == 0.0f || (f32)(v[2]->v.ob[1] - v[0]->v.ob[1]) == 0.0f) {
        return 0;
    }
    *w[1] = (y - v[0]->v.ob[1]) / (f32)(v[1]->v.ob[1] - v[0]->v.ob[1]);
    *w[2] = (y - v[0]->v.ob[1]) / (f32)(v[2]->v.ob[1] - v[0]->v.ob[1]);
    x1 = *w[1] * (v[1]->v.ob[0] - v[0]->v.ob[0]) + v[0]->v.ob[0];
    x2 = *w[2] * (v[2]->v.ob[0] - v[0]->v.ob[0]) + v[0]->v.ob[0];
    if (x2 != x1) {
        f = (x - x1) / (x2 - x1);
    } else {
        f = 0.0f;
    }
    if (f < 0.0f || f > 1.0f) {
        return 0;
    }
    *w[1] = *w[1] * (1.0f - f);
    *w[2] *= f;
    *w[0] = 1.0f - *w[1] - *w[2];
    return 1;
}
void func_TERR_06648(s32 terraId, u32 surfaceId, f32 px, f32 py, u8* r, u8* g, u8* b, u8* a) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    Vtx* vtx;
    TerrTri* tri;
    f32 sp50;
    f32 sp4C;
    f32 w0;
    f32 w1;
    f32 w2;
    f32 sp3C;
    u16 sp3A;
    u16 sp38;
    TerrGroup* group;

    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    if (tile == NULL) {
        return;
    }
    uvct = tile->uvct;
    if (uvct == NULL) {
        return;
    }
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    tri = &group->tris[surfaceId & 0xFFF];
    vtx = uvct->vtx;
    func_TERR_0B8C0(uvtr, px, py, 0.0f, &sp50, &sp4C, &sp3C, &sp3A, &sp38, 0);
    sp50 *= tile->uvct->unk2C;
    sp4C *= tile->uvct->unk2C;
    func_TERR_06324(&vtx[tri->v0], &vtx[tri->v1], &vtx[tri->v2], &w0, &w1, &w2, sp50, sp4C);
    *r = vtx[tri->v0].v.cn[0] * w0 + vtx[tri->v1].v.cn[0] * w1 + vtx[tri->v2].v.cn[0] * w2;
    *g = vtx[tri->v0].v.cn[1] * w0 + vtx[tri->v1].v.cn[1] * w1 + vtx[tri->v2].v.cn[1] * w2;
    *b = vtx[tri->v0].v.cn[2] * w0 + vtx[tri->v1].v.cn[2] * w1 + vtx[tri->v2].v.cn[2] * w2;
    *a = vtx[tri->v0].v.cn[3] * w0 + vtx[tri->v1].v.cn[3] * w1 + vtx[tri->v2].v.cn[3] * w2;
}

// texture colour under a surface point: the UVTX texel at the interpolated texture coordinates
// (16-bit RGBA5551 or 8-bit 4-bit intensity/alpha)
void func_TERR_06C60(s32 terraId, u32 surfaceId, f32 px, f32 py, u8* r, u8* g, u8* b, u8* a) {
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrUVTX* tex;
    Vtx* vtx;
    TerrTri* tri;
    TerrGroup* group;
    f32 sp68;
    f32 sp64;
    f32 u;
    f32 v;
    f32 w0;
    f32 w1;
    f32 w2;
    s32 texel;
    f32 sp48;
    u16 sp46;
    u16 sp44;
    f32 fw;
    f32 fh;

    *r = 0xFF;
    *g = 0xFF;
    *b = 0xFF;
    *a = 0xFF;
    if (surfaceId == -1) {
        return;
    }
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        return;
    }
    tile = &uvtr->tiles[(surfaceId >> 22) & 0x3FF];
    if (tile == NULL) {
        return;
    }
    uvct = tile->uvct;
    if (uvct == NULL) {
        return;
    }
    group = &uvct->groups[(surfaceId >> 12) & 0x3FF];
    tri = &group->tris[surfaceId & 0xFFF];
    if ((group->state & 0xFFF) == 0xFFF) {
        return;
    }
    tex = uvFtGetData('UVTX', group->state & 0xFFF);
    vtx = tile->uvct->vtx;
    func_TERR_0B8C0(uvtr, px, py, 0.0f, &sp68, &sp64, &sp48, &sp46, &sp44, 0);
    sp68 *= tile->uvct->unk2C;
    sp64 *= tile->uvct->unk2C;
    func_TERR_06324(&vtx[tri->v0], &vtx[tri->v1], &vtx[tri->v2], &w0, &w1, &w2, sp68, sp64);
    u = vtx[tri->v0].v.tc[0] * w0 + vtx[tri->v1].v.tc[0] * w1 + vtx[tri->v2].v.tc[0] * w2;
    v = vtx[tri->v0].v.tc[1] * w0 + vtx[tri->v1].v.tc[1] * w1 + vtx[tri->v2].v.tc[1] * w2;
    u *= 0.03125f;
    v *= 0.03125f;
    fw = tex->width;
    if (fw < u) {
        u -= 2.0f * fw * (s32)(u / fw);
    }
    if (u < -tex->width) {
        u += 2.0f * fw * (s32)(-u / fw);
    }
    fh = tex->height;
    if (fh < v) {
        v -= 2.0f * fh * (s32)(v / fh);
    }
    if (v < -tex->height) {
        v += 2.0f * fh * (s32)(-v / fh);
    }
    if (tex->wrapS == 2) {
        if (!(u > 0.0f)) {
            u = -u;
        }
    } else if (u < 0.0f) {
        u += fw;
    }
    if (tex->wrapT == 2) {
        if (!(v > 0.0f)) {
            v = -v;
        }
    } else if (v < 0.0f) {
        v += fh;
    }
    switch (tex->fmt) {
        case 4:
            texel = ((s16*)tex->img)[(s32)u + (s32)v * tex->width];
            *r = ((texel >> 11) & 0x1F) << 3;
            *g = ((texel >> 6) & 0x1F) << 3;
            *b = ((texel >> 1) & 0x1F) << 3;
            *a = (texel & 1) << 7;
            break;
        case 2:
            texel = ((u8*)tex->img)[(s32)u + (s32)v * tex->width];
            *r = (texel >> 4) & 0xF;
            *g = (texel >> 4) & 0xF;
            *b = (texel >> 4) & 0xF;
            *a = texel & 0xF;
            break;
    }
}
s32 func_TERR_071A4(s32 terraId, f32 x, f32 y, f32* heights) {
    s32 i;
    s32* surfaceIds;
    Vec3F normal;
    s32 count;
    s16 n;

    count = 0;
    n = func_TERR_01E64(terraId, x, y, &surfaceIds);
    for (i = 0; i < n; i++) {
        func_TERR_00E70(terraId, surfaceIds[i], x, y, heights, &normal);
        if (normal.z >= 0.34f) {
            count++;
            heights++;
            if (count >= 10) {
                return count;
            }
        }
    }
    return count;
}

void func_TERR_072BC(s32 arg0) {
    D_TERR_B004B0 = arg0;
}

s32 func_TERR_072C8(void) {
    return D_TERR_B004B0;
}

void func_TERR_072D4(s32 arg0) {
    D_TERR_B004B4 = arg0;
}

s32 func_TERR_072E0(void) {
    return D_TERR_B004B4;
}

void func_TERR_072EC(s32 chan, u16 mask, TerrTile* tile, TerrGroup* groups, u16 groupCount) {
    u32 i;
    TerrGroup* group;
    f32 dx;
    f32 dy;
    f32 dz;
    Vec3F eye;
    f32 cx;
    f32 cy;
    f32 cz;
    f32 dist;
    TerrUVTR* uvtr;

    D_TERR_B00020->getProps(chan, 7, &eye, 0);
    uvtr = uvFtGetData('UVTR', D_TERR_B0003C[chan]);
    for (i = 0; i < groupCount; i++) {
        group = &groups[i];
        if (!(mask & group->mask)) {
            continue;
        }
        dx = eye.x - tile->mtx.m[3][0];
        dy = eye.y - tile->mtx.m[3][1];
        dz = eye.z - tile->mtx.m[3][2];
        cx = group->center.x - dx;
        cy = group->center.y - dy;
        cz = group->center.z - dz;
        if (D_TERR_B00020->isVisible(chan, cx, cy, cz, group->radius) == 0) {
            continue;
        }
        if (uvtr->visMap != 0 && D_TERR_B004B0 != 0) {
            dist = D_TERR_B0001C->sqrtF(cx * cx + cy * cy);
            if (func_TERR_0CEA8(group->visData, cx, cy, dist) == 0) {
                continue;
            }
        }
        D_8002D19C = (group == D_8002D198) ? 1 : 2;
        D_TERR_B00010->draw(group);
    }
}

s32 func_TERR_074EC(s32 terraId, s32 modelId, s32** out) {
    TerrUVTR* uvtr;
    TerrSobj* sobj;
    TerrTile* tile;
    s32 i;
    s32 j;
    s32 count;

    count = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        if (0) {
            _uvDebugPrintf("sobjgetids\n");
        }
        return 0;
    }
    *out = D_TERR_B004C8;
    for (i = 0; i < uvtr->countX * uvtr->countY; i++) {
        tile = &uvtr->tiles[i];
        if (tile == NULL) {
            continue;
        }
        if (tile->uvct == NULL) {
            continue;
        }
        for (j = 0; j < tile->uvct->sobjCount; j++) {
            sobj = &tile->uvct->sobjs[j];
            if (modelId != sobj->modelId) {
                continue;
            }
            D_TERR_B004C8[count] = ((tile->unk44 & 0xFFF) << 12) | (j & 0xFFF);
            count++;
            if (count >= 0x80) {
                return 0x80;
            }
        }
    }
    return count;
}

void func_TERR_07680(s32 idx, f32 scale) {
    D_TERR_B00464[idx] = 1.0f / scale;
}

// Pilotwings 64 uvSobjsDraw: the static objects of a tile, distance-sorted through
// func_TERR_0D128 when transparent or at a low level of detail
void func_TERR_076A8(s32 chan, TerrTile* tile, u16 mask, u16 edgeMask, TerrSobj* sobjs, u16 sobjCount) {
    TerrSobj* sobj;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    f32 lodDist;
    u32 lodId;
    u8 lod;
    TerrModel* uvmd;
    Vec3F eye;
    s32 i;
    s32 pad; // a named local of unknown use (the ROM's temporaries sit one word lower)

    if (0) {
        _uvDebugPrintf("sobjsdraw\n");
    }
    D_TERR_B00020->getProps(chan, 7, &eye, 0);
    eye.x -= tile->mtx.m[3][0];
    eye.y -= tile->mtx.m[3][1];
    eye.z -= tile->mtx.m[3][2];
    for (i = 0; i < sobjCount; i++) {
        sobj = &sobjs[i];
        if (0) {
            _uvDebugPrintf("check model %d\n", sobj->modelId);
        }
        if (sobj->modelId == 0xFFFF) {
            continue;
        }
        if (!(sobj->mask & mask)) {
            continue;
        }
        if (0) {
            _uvDebugPrintf("check model aoi pass %d\n", sobj->modelId);
        }
        dx = sobj->pos.x - eye.x;
        dy = sobj->pos.y - eye.y;
        dz = sobj->pos.z - eye.z;
        if (!(sobj->mask & edgeMask)) {
            if (0) {
                // taking edgeMask's address keeps the optimiser from holding it in a register
                _uvDebugPrintf(" check cull sphere\n", &edgeMask);
            }
            if ((u8)D_TERR_B00020->isVisible(chan, dx, dy, dz, sobj->radius) == 0) {
                continue;
            }
            if (0) {
                _uvDebugPrintf(" cull sphere pass\n");
            }
        }
        if (((TerrUVTR*)uvFtGetData('UVTR', D_TERR_B0003C[chan]))->visMap != 0 && D_TERR_B004B0 != 0) {
            if (func_TERR_0CEA8(sobj->visData, dx, dy, D_TERR_B0001C->sqrtF(dx * dx + dy * dy)) == 0) {
                continue;
            }
            if (0) {
                _uvDebugPrintf("Vmask pass\n");
            }
        }
        if (func_TERR_072E0() != 0 && sobj != D_8002D1A0) {
            continue;
        }
        D_8002D19C = (sobj == D_8002D1A0) ? 1 : 2;
        uvmd = uvFtGetData('UVMD', sobj->modelId);
        if (uvmd == NULL) {
            continue;
        }
        if (0) {
            _uvDebugPrintf("draw model %d\n", sobj->modelId);
        }
        if (uvmd->unk20 != 0 && D_TERR_B004A0 != 0) {
            continue;
        }
        dist = dx * dx + dy * dy + dz * dz;
        if (D_TERR_B00464[chan] == 1.0f) {
            lodDist = dist;
        } else {
            lodDist = dist * D_TERR_B00464[chan] * D_TERR_B00464[chan];
        }
        lod = lodId = D_TERR_B00018->getLod(uvmd, lodDist);
        if (lodId == 0xFF) {
            continue;
        }
        if (0) {
            _uvDebugPrintf("draw lod %d %f\n", lod, dist);
        }
        sobj->lod = lod;
        sobj->dx = dx;
        sobj->dy = dy;
        sobj->wmtx = &tile->mtx;
        if ((uvmd->flags & 1) || (sobj->lod < uvmd->lodCount)) {
            if (0) {
                _uvDebugPrintf("draw sorted\n");
            }
            if (uvmd->lods[lod].billboard) {
                func_TERR_0D128(chan, 1, tile->mtx.m[3][0], tile->mtx.m[3][1], func_TERR_07E5C, sobj, dist);
            } else {
                func_TERR_0D128(chan, 1, tile->mtx.m[3][0], tile->mtx.m[3][1], func_TERR_07A94, sobj, dist);
            }
        } else {
            if (0) {
                _uvDebugPrintf("draw\n");
            }
            if (uvmd->lods[lod].billboard) {
                func_TERR_07ED4(chan, sobj);
            } else {
                func_TERR_07B0C(chan, sobj);
            }
        }
    }
}
s32 func_TERR_07A80(s32 arg0, s32 arg1, s32 arg2) {
    return 0;
}

void func_TERR_07A94(s32 arg0, TerrSobj* item) {
    s32 pad[2];
    Mtx4F mtx;

    if (0) {
        _uvDebugPrintf("_sobjdrawsorted\n");
    }
    D_TERR_B00004->unk08(&mtx, item->wmtx);
    D_TERR_B00004->push(&mtx, 3);
    func_TERR_07B0C(arg0, item);
    D_TERR_B00004->pop();
}

// Pilotwings 64 uvSobj_8022C8D0
void func_TERR_07B0C(s32 chan, TerrSobj* sobj) {
    TerrModel* uvmd;
    u8 lodIdx;
    TerrLod* lod;
    TerrPart* part;
    s32 i;
    s32 j;
    s32 n;
    s32 depth;
    s32 visible;
    Mtx4F mtx;
    s32 count;
    s32 pad[2];
    Mtx4F* wmtx;
    Mtx4F mtx2;

    if (0) {
        _uvDebugPrintf("_sobjdraw\n");
    }
    uvmd = uvFtGetData('UVMD', sobj->modelId);
    lodIdx = sobj->lod;
    wmtx = sobj->wmtx;
    if (sobj == D_8002D1A0) {
        D_8002D19C = 1;
    } else {
        D_8002D19C = 2;
    }
    lod = &uvmd->lods[lodIdx];
    depth = 0;
    for (i = 0; i < lod->partCount; i++) {
        part = &lod->parts[i];
        visible = ((sobj->unk1C & (1 << i)) || (part->flags & 1)) ? FALSE : TRUE;
        if (!visible && (part->flags & 2)) {
            n = lod->parts[i].depth - lod->parts[i + 1].depth;
            if (n > 0) {
                j = 0;
                do {
                    D_TERR_B00004->pop();
                    j++;
                    depth--;
                } while (j != n);
            }
            continue;
        }
        depth++;
        D_TERR_B0000C->push(&sobj->mtxs[i], 1);
        if (visible) {
            if (part->lighting) {
                D_TERR_B00004->copyL2F(&mtx, *sobj->mtxs);
                mtx.m[3][0] += wmtx->m[3][0];
                mtx.m[3][1] += wmtx->m[3][1];
                mtx.m[3][2] += wmtx->m[3][2];
                D_TERR_B00004->unk08(&mtx2, &mtx);
                D_TERR_B00010->lookAt(&mtx2, 1);
            }
            count = part->stateCount;
            j = 0;
            if (count > 0) {
                do {
                    D_TERR_B00010->draw(&part->states[j]);
                    j++;
                } while (j != count);
            }
            if (i == lod->partCount - 1) {
                break;
            }
            n = lod->parts[i].depth - lod->parts[i + 1].depth;
            for (j = 0; j <= n; j++) {
                depth--;
                D_TERR_B00004->pop();
            }
        }
    }
    for (i = 0; i < depth; i++) {
        D_TERR_B00004->pop();
    }
}

void func_TERR_07E5C(s32 arg0, TerrSobj* item) {
    s32 pad;
    Mtx4F mtx;

    D_TERR_B00004->unk08(&mtx, item->wmtx);
    D_TERR_B00004->push(&mtx, 3);
    func_TERR_07ED4(arg0, item);
    D_TERR_B00004->pop();
}

// Pilotwings 64 uvSobj_8022CC28: a billboard sobj, its rotation turned towards the eye
void func_TERR_07ED4(s32 chan, TerrSobj* sobj) {
    TerrModel* uvmd;
    TerrLod* lod;
    TerrPart* part;
    TerrMtxS16* m;
    Mtx saved;
    s32 i;
    s32 j;
    s32 n;
    s32 depth;
    s32 visible;
    s32 count;
    u8 lodIdx;
    s32 fix;
    s32 pad2;
    f32 scale;
    f32 sxy;
    f32 dx;
    f32 dy;
    f32 dist;

    ("_sobjbilldraw\n");
    uvmd = uvFtGetData('UVMD', sobj->modelId);
    scale = uvmd->scale;
    lodIdx = sobj->lod;
    dx = sobj->dx;
    dy = sobj->dy;
    if (sobj == D_8002D1A0) {
        D_8002D19C = 1;
    } else {
        D_8002D19C = 2;
    }
    lod = &uvmd->lods[lodIdx];
    m = (TerrMtxS16*)sobj->mtxs;
    saved.m[0][0] = ((Mtx*)m)->m[0][0];
    saved.m[0][2] = ((Mtx*)m)->m[0][2];
    saved.m[2][0] = ((Mtx*)m)->m[2][0];
    saved.m[2][2] = ((Mtx*)m)->m[2][2];
    dist = D_TERR_B0001C->sqrtF(dx * dx + dy * dy);
    if (dist != 0.0f) {
        dx /= dist;
        dy /= dist;
    }
    sxy = sobj->scaleXY;
    fix = (s32)((((-dy * sxy) / scale) * 65536.0f) + 0.5f);
    m->i[0][0] = fix >> 16;
    m->i[1][1] = fix >> 16;
    m->f[0][0] = fix & 0xFFFF;
    m->f[1][1] = fix & 0xFFFF;
    fix = (s32)((((dx * sxy) / scale) * 65536.0f) + 0.5f);
    m->i[0][1] = fix >> 16;
    m->f[0][1] = fix & 0xFFFF;
    fix = (s32)((((-dx * sxy) / scale) * 65536.0f) + 0.5f);
    m->i[1][0] = fix >> 16;
    m->f[1][0] = fix & 0xFFFF;
    depth = 0;
    for (i = 0; i < lod->partCount; i++) {
        part = &lod->parts[i];
        visible = ((sobj->unk1C & (1 << i)) || (part->flags & 1)) ? FALSE : TRUE;
        if (!visible && (part->flags & 2)) {
            n = lod->parts[i].depth - lod->parts[i + 1].depth;
            for (j = 0; j < n; j++) {
                D_TERR_B00004->pop();
                depth--;
            }
            continue;
        }
        depth++;
        D_TERR_B0000C->pushV(sobj->mtxs[i], 1);
        if (visible) {
            count = part->stateCount;
            j = 0;
            if (count > 0) {
                do {
                    D_TERR_B00010->draw(&part->states[j]);
                    j++;
                } while (j != count);
            }
        }
        if (i == lod->partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; j++) {
            D_TERR_B00004->pop();
            depth--;
        }
    }
    for (i = 0; i < depth; i++) {
        D_TERR_B00004->pop();
    }
    ((Mtx*)m)->m[0][0] = saved.m[0][0];
    ((Mtx*)m)->m[0][2] = saved.m[0][2];
    ((Mtx*)m)->m[2][0] = saved.m[2][0];
    ((Mtx*)m)->m[2][2] = saved.m[2][2];
}
// Pilotwings 64 uvSobjPosm
void func_TERR_08300(u32 soid, s32 part, Mtx4F* src) {
    static s32 D_TERR_D00004 = 0;
    TerrSobj* sobj;
    s32 pad;
    Mtx4F mtx;
    TerrModel* uvmd;
    f32 sx;
    f32 sy;
    f32 scale;
    s32 pad2;
    f32 scaleZ;
    f32 pad3[1];

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjposm\n");
        }
        return;
    }
    if (sobj->modelId == 0xFFFF) {
        return;
    }
    D_TERR_B00004->mulBA(&mtx, &sobj->tile->mtx2, src);
    if (part == 0) {
        if (TERR_ABSDIFF(mtx.m[3][0], sobj->pos.x) > 0.01f || TERR_ABSDIFF(mtx.m[3][1], sobj->pos.y) > 0.01f ||
            TERR_ABSDIFF(mtx.m[3][2], sobj->pos.z) > 0.01f) {
            if (D_TERR_D00004 == 0) {
                D_TERR_D00004++;
            }
        }
    }
    uvmd = uvFtGetData('UVMD', sobj->modelId);
    if (uvmd == NULL) {
        return;
    }
    if (part == 0) {
        sx = sobj->scaleXY / uvmd->scale;
        sy = sobj->scaleZ / uvmd->scale;
        scale = sobj->scaleXY;
        scaleZ = sobj->scaleZ;
        if (sx != 1.0f && sy != 1.0f) {
            D_TERR_B00004->scale(&mtx, sx, sx, sy);
        }
    } else {
        scale = uvmd->scale;
        scaleZ = uvmd->scale;
    }
    mtx.m[3][0] *= scale;
    mtx.m[3][1] *= scale;
    mtx.m[3][2] *= scaleZ;
    D_TERR_B00004->copyF2L(&sobj->mtxs[part], &mtx);
}

void func_TERR_08534(u32 soid, ...) {
    TerrSobj* sobj;
    va_list args;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjprops\n");
        }
        return;
    }
    va_start(args, soid);
    while (TRUE) {
        switch (va_arg(args, s32)) {
            case 0:
                return;
            case 2:
                sobj->unk1C &= ~(1 << va_arg(args, s32));
                break;
            case 3:
                sobj->unk1C |= 1 << va_arg(args, s32);
                break;
            case 1:
                sobj->unk1C = va_arg(args, s32);
                break;
        }
    }
}

// Pilotwings 64 uvSobj_8022D168
void func_TERR_08614(u32 soid, s32 part, Mtx4F* dst) {
    f32 inv;
    f32 sx;
    f32 invz;
    f32 sy;
    TerrModel* uvmd;
    TerrSobj* sobj;
    TerrTile* tile;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjgetposm\n");
        }
        return;
    }
    if (sobj->modelId == 0xFFFF) {
        return;
    }
    tile = sobj->tile;
    D_TERR_B00004->copyL2F(dst, sobj->mtxs[part]);
    uvmd = uvFtGetData('UVMD', sobj->modelId);
    if (uvmd == NULL) {
        return;
    }
    if (part == 0) {
        sx = uvmd->scale / sobj->scaleXY;
        sy = uvmd->scale / sobj->scaleZ;
        inv = 1.0f / sobj->scaleXY;
        invz = 1.0f / sobj->scaleZ;
        if (sx != 1.0f || sx != 1.0f) {
            D_TERR_B00004->scale(dst, sx, sx, sy);
        }
    } else {
        inv = 1.0f / uvmd->scale;
        invz = 1.0f / uvmd->scale;
    }
    dst->m[3][0] *= inv;
    dst->m[3][1] *= inv;
    dst->m[3][2] *= invz;
    dst->m[3][0] += tile->mtx.m[3][0];
    dst->m[3][1] += tile->mtx.m[3][1];
    dst->m[3][2] += tile->mtx.m[3][2];
}

// Pilotwings 64 uvSobj_8022D1E4
u16 func_TERR_087D8(u32 soid) {
    TerrSobj* sobj;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjgetmodel\n");
        }
        return 0xFFFF;
    }
    return sobj->modelId;
}

// Pilotwings 64 uvSobjModel
void func_TERR_0880C(u32 soid, s32 modelId) {
    void* uvmd;
    void* old;
    TerrSobj* sobj;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjmodel\n");
        }
        return;
    }
    if (modelId == 0xFFFF) {
        sobj->modelId = 0xFFFF;
        return;
    }
    uvmd = uvFtGetData('UVMD', modelId);
    if (uvmd == NULL) {
        return;
    }
    old = uvFtGetData('UVMD', sobj->modelId);
    if (uvmd == NULL) {
        return;
    }
    sobj->modelId = modelId;
}

// Pilotwings 64 uvSobjGetPt
// Pilotwings 64 uvSobjGetPt
s32 func_TERR_0888C(s32 terraId, f32 x, f32 y, f32 z) {
    u16 mask;
    u16 tileIdx;
    f32 px;
    f32 py;
    f32 pz;
    TerrUVCT* uvct;
    TerrModel* uvmd;
    TerrUVTR* uvtr;
    u32 i;
    TerrTile* tile;
    TerrSobj* sobj;

    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        if (0) {
            _uvDebugPrintf("sobjgetpt\n");
        }
        return -1;
    }
    if (func_TERR_0B8C0(uvtr, x, y, z, &px, &py, &pz, &tileIdx, &mask, 0) == 0) {
        return -1;
    }
    tile = &uvtr->tiles[tileIdx];
    uvct = tile->uvct;
    if (uvct == NULL) {
        return -1;
    }

    for (i = 0; i < tile->uvct->sobjCount; i++) {
        sobj = &tile->uvct->sobjs[i];
        if (!(sobj->unk40 & 1)) {
            continue;
        }
        if (sobj->modelId == 0xFFFF) {
            continue;
        }
        if (!(mask & sobj->mask)) {
            continue;
        }
        if (D_TERR_B00028->unk08(px, py, pz, sobj->pos.x, sobj->pos.y, sobj->pos.z, sobj->radius) != 0) {
            uvmd = uvFtGetData('UVMD', sobj->modelId);
            if (uvmd == NULL) {
                continue;
            }
            *D_TERR_B0004C = (tile->unk44 << 12) | i;
            if (uvmd->flags & 2) {
                if (func_TERR_0A43C(px, py, pz, sobj) >= 0) {
                    return ((tile->unk44 & 0xFFF) << 12) | (i & 0xFFF);
                }
            } else {
                return ((tile->unk44 & 0xFFF) << 12) | (i & 0xFFF);
            }
        }
    }

    return -1;
}

// static objects touched by the sphere (x, y, z) radius r; its debug prints were compiled out
// with the print function defined to nothing, which leaves each argument list as a statement
// (only the strings survive, in the read-only data)
s32 func_TERR_08AD8(s32 terraId, f32 x, f32 y, f32 z, f32 r, s32** surfaceIds, f32** dists, Vec3F** normals) {
    s32 i;
    s32 j;
    s32 k;
    s32 i0;
    s32 i1;
    s32 j0;
    s32 j1;
    s32 n;
    s32 tileIdx;
    s32 haveQ;
    f32 lx;
    f32 ly;
    f32 lz;
    f32 zmin;
    f32 tx1;
    f32 tx0;
    f32 ty1;
    f32 ty0;
    u16 mask;
    TerrUVTR* uvtr;
    TerrTile* tile;
    TerrUVCT* uvct;
    TerrSobj* sobj;
    TerrModel* uvmd;
    TerrQueryHit* q;
    Vec3F* nrm;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 sr;
    f32 d;

    haveQ = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        ("sobjgetsph\n");
        return 0;
    }
    if (x + r < uvtr->box.minX) {
        return 0;
    }
    if (uvtr->box.maxX < x - r) {
        return 0;
    }
    if (y + r < uvtr->box.minY) {
        return 0;
    }
    if (uvtr->box.maxY < y - r) {
        return 0;
    }
    i0 = (s32)(((x - r) - uvtr->box.minX) / uvtr->tileW);
    i1 = (s32)(((x + r) - uvtr->box.minX) / uvtr->tileW);
    j0 = (s32)(((y - r) - uvtr->box.minY) / uvtr->tileH);
    j1 = (s32)(((y + r) - uvtr->box.minY) / uvtr->tileH);
    if (i0 < 0) {
        i0 = 0;
    }
    if (i1 > uvtr->countX - 1) {
        i1 = uvtr->countX - 1;
    }
    if (j0 < 0) {
        j0 = 0;
    }
    if (j1 > uvtr->countY - 1) {
        j1 = uvtr->countY - 1;
    }
    *D_TERR_B00050 = 0;
    tx0 = uvtr->box.minX;
    tx1 = uvtr->tileW + tx0;
    for (i = i0; i <= i1; i++) {
        ty0 = uvtr->box.minY;
        ty1 = uvtr->tileH + ty0;
        for (j = j0; j <= j1; j++) {
            tileIdx = uvtr->countX * j + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            uvct = tile->uvct;
            if (uvct == NULL) {
                continue;
            }
            zmin = z - r;
            if (tile->unk48 < zmin) {
                continue;
            }
            ("checking tile %d,%d\n", i, j);
            lx = x - tile->mtx.m[3][0];
            ly = y - tile->mtx.m[3][1];
            lz = z - tile->mtx.m[3][2];
            mask = func_TERR_0BBC0(lx, ly, r, tx0, tx1, ty0, ty1);
            ("  aoi = 0x%x\n", mask);
            for (k = 0; k < uvct->sobjCount; k++) {
                sobj = &uvct->sobjs[k];
                if (!(sobj->unk40 & 1)) {
                    continue;
                }
                if (sobj->modelId == 0xFFFF) {
                    continue;
                }
                ("  sobj %d\n", k);
                if (!(sobj->mask & mask)) {
                    continue;
                }
                ("     passed aoi\n");
                if (sobj->unk3C < lz - r) {
                    continue;
                }
                sr = sobj->radius;
                sx = sobj->pos.x;
                sy = sobj->pos.y;
                sz = sobj->pos.z;
                if ((x + r) + sr < sx) {
                    continue;
                }
                if (sx < (x - r) - sr) {
                    continue;
                }
                if ((y + r) + sr < sy) {
                    continue;
                }
                if (sy < (y - r) - sr) {
                    continue;
                }
                if (z + r + sr < sz) {
                    continue;
                }
                if (sz < (z - r) - sr) {
                    continue;
                }
                ("     passed box\n");
                ("     checking sphere %.1f %.1f %.1f %f  with %.1f %.1f %.1f %.1f\n", lx, ly, lz, r, sx, sy, sz, sr);
                if (D_TERR_B00028->unk0C(lx, ly, lz, r, sx, sy, sz, sr) == 0) {
                    continue;
                }
                ("     passed sphere\n");
                uvmd = uvFtGetData('UVMD', sobj->modelId);
                if (uvmd == NULL) {
                    continue;
                }
                *D_TERR_B0004C = (tile->unk44 << 12) | k;
                if (!haveQ) {
                    D_TERR_B0002C->unk2C(0, 1, &haveQ, 0);
                }
                if (uvmd->flags & 6) {
                    ("     has bboxs/surfs\n");
                    n = *D_TERR_B00050;
                    func_TERR_0A08C(lx, ly, lz, r, sobj);
                    q = (TerrQueryHit*)D_TERR_B0002C->unk24() + n;
                    for (; n < *D_TERR_B00050; n++) {
                        if (haveQ) {
                            q->v[0].x += tile->mtx.m[3][0];
                            q->v[0].y += tile->mtx.m[3][1];
                            q->v[0].z += tile->mtx.m[3][2];
                            q->v[1].y += tile->mtx.m[3][0];
                            q->v[1].x += tile->mtx.m[3][1];
                            q->v[1].z += tile->mtx.m[3][2];
                            q->v[2].x += tile->mtx.m[3][0];
                            q->v[2].y += tile->mtx.m[3][1];
                            q->v[2].z += tile->mtx.m[3][2];
                            q++;
                        }
                    }
                    if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                        j = j1 + 1;
                        i = i1 + 1;
                        break;
                    }
                } else {
                    ("     has no surfaces/boxs\n");
                    D_TERR_B00044[*D_TERR_B00050] = *D_TERR_B0004C;
                    nrm = &D_TERR_B00048[*D_TERR_B00050];
                    nrm->x = lx - sx;
                    nrm->y = ly - sy;
                    nrm->z = lz - sz;
                    d = (r - (D_TERR_B0001C->sqrtF(nrm->x * nrm->x + nrm->y * nrm->y + nrm->z * nrm->z) - sr)) / r;
                    if (d < 0.0f) {
                        D_TERR_B00040[*D_TERR_B00050] = d;
                    } else {
                        D_TERR_B00040[*D_TERR_B00050] = 0.0f;
                    }
                    D_TERR_B00054[*D_TERR_B00050] |= 1;
                    D_TERR_B00008->normal(nrm, nrm);
                    (*D_TERR_B00050)++;
                    if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                        j = j1 + 1;
                        i = i1 + 1;
                        break;
                    }
                }
            }
            if (j <= j1) {
                ty0 += uvtr->tileH;
                ty1 += uvtr->tileH;
            }
        }
        if (i <= i1) {
            tx0 += uvtr->tileW;
            tx1 += uvtr->tileH;
        }
    }
    *surfaceIds = D_TERR_B00044;
    *dists = D_TERR_B00040;
    *normals = D_TERR_B00048;
    return *D_TERR_B00050;
}
// Pilotwings 64 uvSobjGetSeg: static objects hit by the segment (x0, y0, z0)-(x1, y1, z1); the
// debug prints are compiled out as in func_TERR_08AD8
s32 func_TERR_09394(s32 terraId, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32** surfaceIds, f32** dists, Vec3F** normals) {
    u16 i;
    u16 j;
    u16 k;
    TerrUVTR* uvtr;
    TerrModel* uvmd;
    TerrSobj* sobj;
    TerrTile* tile;
    f32 p0x;
    f32 p0y;
    f32 p0z;
    f32 p1x;
    f32 p1y;
    f32 p1z;
    u16 tile0;
    u16 tile1;
    u16 mask0;
    u16 mask1;
    s32 id;
    s32 i0;
    s32 i1;
    s32 j0;
    s32 j1;
    f32 maxx;
    f32 minx;
    f32 maxy;
    f32 miny;
    f32 tileW;
    f32 tileH;
    f32 t;
    f32 minX;
    f32 maxX;
    f32 minY;
    f32 maxY;
    f32 sx0;
    f32 sx1;
    f32 sy0;
    f32 sy1;
    f32 sz0;
    f32 sz1;
    f32 ax0;
    f32 ax1;
    f32 ay0;
    f32 ay1;
    f32 ox0;
    f32 oy0;
    f32 ox1;
    f32 oy1;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 zmin;
    u8 sameTile;
    u8 sameMask;
    u8 ok0;
    u8 ok1;
    u16 tileIdx;
    f32 px;
    f32 py;
    f32 pz;
    f32 r;

    *D_TERR_B00050 = 0;
    uvtr = uvFtGetData('UVTR', terraId);
    if (uvtr == NULL) {
        ("sobjgetseg\n");
        return 0;
    }
    if ((x0 == x1) && (y0 == y1) && (z0 == z1)) {
        if (z1 != 0.0f) {
            z1 *= 1.0001f;
        } else {
            z1 += 0.0001f;
        }
    }
    tileW = uvtr->tileW;
    tileH = uvtr->tileH;
    ox0 = x0;
    oy0 = y0;
    ox1 = x1;
    oy1 = y1;
    dx = x1 - x0;
    dy = y1 - y0;
    dz = z1 - z0;
    D_TERR_B00028->unk34(&x0, &y0, &x1, &y1, uvtr->box.minX, uvtr->box.maxX, uvtr->box.minY, uvtr->box.maxY);
    if (x0 == uvtr->box.maxX) {
        x0 -= 0.0001f * tileW;
    }
    if (x1 == uvtr->box.maxX) {
        x1 -= 0.0001f * tileW;
    }
    if (y0 == uvtr->box.maxY) {
        y0 -= 0.0001f * tileH;
    }
    if (y1 == uvtr->box.maxY) {
        y1 -= 0.0001f * tileH;
    }
    if ((ox0 != x0) && (dx != 0.0f)) {
        z0 += dz * ((x0 - ox0) / dx);
    } else if ((oy0 != y0) && (dy != 0.0f)) {
        z0 += dz * ((y0 - oy0) / dy);
    }
    if ((ox1 != x1) && (dx != 0.0f)) {
        z1 += dz * ((x1 - ox1) / dx);
    } else if ((oy1 != y1) && (dy != 0.0f)) {
        z1 += dz * ((y1 - oy1) / dy);
    }
    if ((x0 == x1) && (y0 == y1) && (z0 == z1)) {
        id = func_TERR_0888C(terraId, x0, y0, z0);
        if (id == -1) {
            *surfaceIds = NULL;
            *dists = NULL;
            *normals = NULL;
            return 0;
        }
        D_TERR_B00044[0] = id;
        D_TERR_B00040[0] = 0.0f;
        D_TERR_B00048[0].x = 0.0f;
        D_TERR_B00048[0].y = 0.0f;
        D_TERR_B00048[0].z = 1.0f;
        *surfaceIds = D_TERR_B00044;
        *dists = D_TERR_B00040;
        *normals = D_TERR_B00048;
    }

    ok0 = func_TERR_0B8C0(uvtr, x0, y0, z0, &p0x, &p0y, &p0z, &tile0, &mask0, 0);
    ok1 = func_TERR_0B8C0(uvtr, x1, y1, z1, &p1x, &p1y, &p1z, &tile1, &mask1, 0);
    if ((ok0 == 0) && (ok1 == 0)) {
        *surfaceIds = NULL;
        *dists = NULL;
        return 0;
    }
    if (tile0 == tile1) {
        sameTile = TRUE;
        if (mask0 == mask1) {
            sameMask = TRUE;
        } else {
            sameMask = FALSE;
        }
    } else {
        sameTile = FALSE;
        sameMask = FALSE;
    }
    if (sameTile) {
        i0 = i1 = (s32)((x0 - uvtr->box.minX) / tileW);
        j0 = j1 = (s32)((y0 - uvtr->box.minY) / tileH);
    } else {
        maxx = x0;
        minx = x0;
        maxy = y0;
        miny = y0;
        if (x1 < x0) {
            minx = x1;
        } else {
            maxx = x1;
        }
        if (y1 < y0) {
            miny = y1;
        } else {
            maxy = y1;
        }
        i0 = (s32)((minx - uvtr->box.minX) / tileW);
        i1 = (s32)((maxx - uvtr->box.minX) / tileW);
        j0 = (s32)((miny - uvtr->box.minY) / tileH);
        j1 = (s32)((maxy - uvtr->box.minY) / tileH);
        if (i0 < 0) {
            i0 = 0;
        }
        if (i1 > uvtr->countX - 1) {
            i1 = uvtr->countX - 1;
        }
        if (j0 < 0) {
            j0 = 0;
        }
        if (j1 > uvtr->countY - 1) {
            j1 = uvtr->countY - 1;
        }
    }
    ("Tile box i:(%d %d) j:(%d %d)\n", i0, i1, j0, j1);
    if (z0 < z1) {
        zmin = z0;
    } else {
        zmin = z1;
    }

    for (i = i0; i <= i1; i++) {
        for (j = j0; j <= j1; j++) {
            tileIdx = (j * uvtr->countX) + i;
            tile = &uvtr->tiles[tileIdx];
            if (tile == NULL) {
                continue;
            }
            if (tile->uvct == NULL) {
                continue;
            }
            if (tile->unk48 < zmin) {
                continue;
            }
            sx0 = x0; sy0 = y0; sz0 = z0;
            sx1 = x1; sy1 = y1; sz1 = z1;
            minX = tile->mtx.m[3][0] - (0.5f * tileW);
            maxX = tile->mtx.m[3][0] + (0.5f * tileW);
            maxY = tile->mtx.m[3][1] + (0.5f * tileH);
            minY = tile->mtx.m[3][1] - (0.5f * tileH);
            if (!sameTile) {
                D_TERR_B00028->unk38(&sx0, &sy0, &sz0, &sx1, &sy1, &sz1, minX, maxX, minY, maxY);
            }
            ax0 = sx0 - tile->mtx.m[3][0];
            ax1 = sx1 - tile->mtx.m[3][0];
            ay0 = sy0 - tile->mtx.m[3][1];
            ay1 = sy1 - tile->mtx.m[3][1];
            if ((sx0 == sx1) && (sy0 == sy1) && (sz0 == sz1)) {
                continue;
            }
            if (!sameMask) {
                mask1 = func_TERR_0BD38(sx0, sy0, sx1, sy1, p0x, p0y, p1x, p1y, minX, maxX, maxY, minY, tile);
            }
            for (k = 0; k < tile->uvct->sobjCount; k++) {
                sobj = &tile->uvct->sobjs[k];
                if (!(sobj->unk40 & 1)) {
                    continue;
                }
                if (sobj->modelId == 0xFFFF) {
                    continue;
                }
                if (!(mask1 & sobj->mask)) {
                    continue;
                }
                ("   checking sobj %d\n", k);
                if (tile->mtx.m[3][2] + sobj->unk3C < zmin) {
                    continue;
                }
                px = sobj->pos.x;
                py = sobj->pos.y;
                pz = sobj->pos.z;
                r = sobj->radius;
                if (px + r < ((ax0 < ax1) ? ax0 : ax1)) {
                    continue;
                }
                if (((ax1 < ax0) ? ax0 : ax1) < px - r) {
                    continue;
                }
                if (py + r < ((ay0 < ay1) ? ay0 : ay1)) {
                    continue;
                }
                if (((ay1 < ay0) ? ay0 : ay1) < py - r) {
                    continue;
                }
                if (pz + r < ((sz0 < sz1) ? sz0 : sz1)) {
                    continue;
                }
                if (((sz1 < sz0) ? sz0 : sz1) < pz - r) {
                    continue;
                }
                if (D_TERR_B00028->unk04(ax0, ay0, sz0, ax1, ay1, sz1, px, py, pz, r, &t) != 0) {
                    ("        passed sphere check\n");
                    uvmd = uvFtGetData('UVMD', sobj->modelId);
                    if (uvmd == NULL) {
                        continue;
                    }
                    if (uvmd->flags & 0x70) {
                        ("           no surfs or boxs\n");
                        continue;
                    }
                    *D_TERR_B0004C = (tile->unk44 << 12) | k;
                    if (!(uvmd->flags & 6)) {
                        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
                            break;
                        }
                        D_TERR_B00044[*D_TERR_B00050] = *D_TERR_B0004C;
                        D_TERR_B00040[*D_TERR_B00050] = t;
                        D_TERR_B00028->unk14(x0, y0, z0, x1, y1, z1, t, tile->mtx.m[3][0] + sobj->pos.x,
                                             tile->mtx.m[3][1] + sobj->pos.y, tile->mtx.m[3][2] + sobj->pos.z,
                                             &D_TERR_B00048[*D_TERR_B00050]);
                        (*D_TERR_B00050)++;
                    } else {
                        func_TERR_0A79C(ax0, ay0, sz0, ax1, ay1, sz1, sobj);
                    }
                }
            }
        }
    }
    *surfaceIds = D_TERR_B00044;
    *dists = D_TERR_B00040;
    *normals = D_TERR_B00048;
    D_TERR_B0002C->unk20();
    return *D_TERR_B00050;
}
s16 func_TERR_0A08C(f32 x, f32 y, f32 z, f32 r, TerrSobj* sobj) {
    s16 count;
    s16 partCount;
    s16 n;
    s16 i;
    s16 j;
    s16 depth;
    TerrLod* lod;
    TerrPart* part;
    TerrModel* uvmd;
    s32 visible;
    Mtx4F mtx;
    f32 sx;
    f32 sz;

    if (0) {
        _uvDebugPrintf("_seginsobjmboxs\n");
    }
    uvmd = uvFtGetData('UVMD', sobj->modelId);
    lod = uvmd->lods;
    partCount = lod->partCount;
    count = -1;
    D_TERR_B00018->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        if (*D_TERR_B00050 >= D_TERR_B0002C->unk10()) {
            return D_TERR_B0002C->unk10();
        }
        part = &lod->parts[i];
        visible = ((sobj->unk1C & (1 << i)) || (part->flags & 1)) ? FALSE : TRUE;
        if (!visible && (part->flags & 2)) {
            continue;
        }
        D_TERR_B00004->copyL2F(&mtx, sobj->mtxs[i]);
        if (i == 0) {
            sx = 1.0f / sobj->scaleXY;
            sz = 1.0f / sobj->scaleZ;
            D_TERR_B00004->scale(&mtx, sx, sx, sz);
            mtx.m[3][0] *= sx;
            mtx.m[3][1] *= sx;
            mtx.m[3][2] *= sz;
        }
        D_TERR_B00018->push(&mtx);
        depth++;
        if (visible) {
            if (0) {
                _uvDebugPrintf("           checking box for part %d\n", i);
            }
            if (0) {
                _uvDebugPrintf("           passed visible check\n");
            }
            *D_TERR_B0004C = (*D_TERR_B0004C & 0xFFFFFF) | (i << 24);
            count += D_TERR_B00018->sphereTest(x, y, z, r, D_TERR_B00018->top(), &lod->parts[i], uvmd);
        }
        if (i == partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; depth--, j++) {
            D_TERR_B00018->pop();
        }
    }
    for (i = 0; i < depth; i++) {
        D_TERR_B00018->pop();
    }
    return count;
}

// Pilotwings 64 func_802134F8
s32 func_TERR_0A43C(f32 x, f32 y, f32 z, TerrSobj* sobj) {
    s16 partCount;
    s16 result;
    TerrModel* uvmd;
    TerrLod* lod;
    s16 i;
    s16 j;
    s16 depth;
    s16 n;
    s32 visible;
    TerrPart* part;
    Mtx4F mtx;
    f32 sx;
    f32 sz;

    uvmd = uvFtGetData('UVMD', sobj->modelId);
    lod = uvmd->lods;
    partCount = lod->partCount;
    D_TERR_B00018->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        part = &lod->parts[i];
        visible = ((sobj->unk1C & (1 << i)) || (part->flags & 1)) ? FALSE : TRUE;
        if (!visible && (part->flags & 2)) {
            continue;
        }
        D_TERR_B00004->copyL2F(&mtx, sobj->mtxs[i]);
        if (i == 0) {
            sx = 1.0f / sobj->scaleXY;
            sz = 1.0f / sobj->scaleZ;
            D_TERR_B00004->scale(&mtx, sx, sx, sz);
            mtx.m[3][0] *= sx;
            mtx.m[3][1] *= sx;
            mtx.m[3][2] *= sz;
        }
        D_TERR_B00018->push(&mtx);
        depth++;
        if (visible) {
            *D_TERR_B0004C = (*D_TERR_B0004C & 0xFFFFFF) | (i << 24);
            result = D_TERR_B00018->test(x, y, z, D_TERR_B00018->top(), &lod->parts[i]);
        }
        if (result >= 0) {
            return result;
        }
        if (i == partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; depth--, j++) {
            D_TERR_B00018->pop();
        }
    }
    for (i = 0; i < depth; i++) {
        D_TERR_B00018->pop();
    }
    return -1;
}

// Pilotwings 64 func_80213C24
s32 func_TERR_0A79C(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, TerrSobj* sobj) {
    s16 partCount;
    s16 n;
    s16 i;
    s16 j;
    s16 depth;
    TerrLod* lod;
    TerrModel* uvmd;
    s32 visible;
    Mtx4F mtx;
    TerrPart* part;
    f32 sx;
    f32 sz;

    uvmd = uvFtGetData('UVMD', sobj->modelId);
    lod = uvmd->lods;
    partCount = lod->partCount;
    D_TERR_B00018->begin();
    depth = 0;
    for (i = 0; i < partCount; i++) {
        part = &lod->parts[i];
        visible = ((sobj->unk1C & (1 << i)) || (part->flags & 1)) ? FALSE : TRUE;
        if (!visible && (part->flags & 2)) {
            continue;
        }
        D_TERR_B00004->copyL2F(&mtx, sobj->mtxs[i]);
        if (i == 0) {
            sx = 1.0f / sobj->scaleXY;
            sz = 1.0f / sobj->scaleZ;
            D_TERR_B00004->scale(&mtx, sx, sx, sz);
            mtx.m[3][0] *= sx;
            mtx.m[3][1] *= sx;
            mtx.m[3][2] *= sz;
        }
        D_TERR_B00018->push(&mtx);
        depth++;
        if (visible) {
            *D_TERR_B0004C = (*D_TERR_B0004C & 0xFFFFFF) | (i << 24);
            D_TERR_B00018->segTest(x0, y0, z0, x1, y1, z1, D_TERR_B00018->top(), &lod->parts[i], uvmd);
        }
        if (i == partCount - 1) {
            break;
        }
        n = lod->parts[i].depth - lod->parts[i + 1].depth;
        for (j = 0; j <= n; depth--, j++) {
            D_TERR_B00018->pop();
        }
    }
    for (i = 0; i < depth; i++) {
        D_TERR_B00018->pop();
    }
    return -1;
}

void func_TERR_0AB14(u32 soid, ...) {
    TerrSobj* sobj;
    va_list args;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        if (0) {
            _uvDebugPrintf("sobjgetprops\n");
        }
        return;
    }
    va_start(args, soid);
    while (TRUE) {
        switch (va_arg(args, s32)) {
            case 0:
                return;
            case 1:
                *va_arg(args, s32*) = sobj->unk1C;
                break;
            case 4:
                *va_arg(args, s32*) = sobj->modelId;
                break;
            default:
                return;
        }
    }
}

void func_TERR_0ABB4(u32 soid, s32 arg1) {
    TerrSobj* sobj;

    sobj = func_TERR_0AC14(soid);
    if (sobj != NULL) {
        sobj->unk40 = arg1;
    }
}

s32 func_TERR_0ABE0(u32 soid) {
    TerrSobj* sobj;

    sobj = func_TERR_0AC14(soid);
    if (sobj == NULL) {
        return 0;
    }
    return sobj->unk40;
}

// Pilotwings 64 uvSobjLoadTerra
TerrSobj* func_TERR_0AC14(u32 soid) {
    TerrUVCT* uvct;
    TerrSobj* sobj;

    uvct = uvFtGetData('UVCT', (soid & 0xFFF000) >> 12);
    if (uvct == NULL) {
        if (0) {
            _uvDebugPrintf("_sobjvalid\n");
        }
        return NULL;
    }
    sobj = &uvct->sobjs[soid & 0xFFF];
    if (sobj == NULL) {
        return NULL;
    }
    return sobj;
}

u8 func_TERR_0AC8C(s32 idx) {
    return D_TERR_B00060[idx];
}

// Pilotwings 64 uvTerra_8022EE90
void func_TERR_0AC9C(s32 chan) {
    TerrUVTR* uvtr;
    s32 i;
    TerrDrawTile* entry;

    if (D_TERR_B0003C[chan] == 0xFFFF) {
        return;
    }
    uvtr = uvFtGetData('UVTR', D_TERR_B0003C[chan]);
    // two empty statements (INFERRED: compiled-out debug code) that end the optimiser's basic
    // blocks around the store; see the dossier
    do {
    } while (0);
    D_TERR_B00468 = 0.0f;
    do {
    } while (0);
    for (i = 0; i < D_TERR_B00000; i++) {
        entry = &D_TERR_B004A8[i];
        if (entry->dist < D_TERR_B00468) {
            D_TERR_B00060[entry->tile - uvtr->tiles] = 0;
            continue;
        }
        func_TERR_0AFD8(chan, entry->tile, entry->mask, entry->edgeMask);
        D_TERR_B00060[entry->tile - uvtr->tiles] = 1;
    }
    D_TERR_D00000 = D_TERR_B00468 - uvtr->unk24;
}

// Pilotwings 64 uvTerra_8022EFB4
void func_TERR_0AE4C(s32 chan) {
    s32 i;
    TerrDrawTile* entry;
    Mtx4F mtx;

    if (D_TERR_B00484 != 0) {
        D_TERR_B00010->unk44(0.0f, 0.0f);
        D_TERR_B00010->unk3C();
        D_TERR_B00014->unk64();
        D_TERR_B00020->unk10(chan, D_TERR_B0046C, D_TERR_B00470, D_TERR_B00474, D_TERR_B00478, D_TERR_B0047C, D_TERR_B00480);
        D_TERR_B00020->getProps(chan, 1, &mtx, 0);
        D_TERR_B00004->unk74(&mtx);
        D_TERR_B00484 = 0;
    }
    for (i = 0; i < D_TERR_B00000; i++) {
        entry = &D_TERR_B004A8[i];
        if (entry->dist >= D_TERR_B00468) {
            continue;
        }
        func_TERR_0AFD8(chan, entry->tile, entry->mask, entry->edgeMask);
    }
}

void func_TERR_0AFD8(s32 chan, TerrTile* tile, u16 mask, u16 edgeMask) {
    Mtx4F mtx;

    if (tile->uvct == NULL) {
        return;
    }
    D_TERR_B00004->unk08(&mtx, &tile->mtx);
    D_TERR_B00004->push(&mtx, 1);
    if (D_TERR_B0049C == 0) {
        func_TERR_072EC(chan, mask, tile, tile->uvct->groups, tile->uvct->groupCount);
    }
    if (D_TERR_B00498 == 0) {
        func_TERR_076A8(chan, tile, mask, edgeMask, tile->uvct->sobjs, tile->uvct->sobjCount);
    }
    D_TERR_B00004->pop();
}

// Pilotwings 64 D_80249250 (identical)
static u16 D_TERR_D00008[][64] = {
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF,
        0xCEEF, 0xCCEF, 0x8CEF, 0x8CEF, 0x8CEE, 0x8CEE, 0x8CCE, 0x8CCE, 0x8CCC, 0x88CC, 0x88CC, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x8888, 0x8888, 0x8888, 0x8888, 0x8880, 0x8880, 0x8880, 0x8880, 0x8800, 0x8800, 0x8800, 0x8800, 0x8000, 0x8000, 0x8000, 0x8000,
    },
    {
        0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF,
        0xCEEF, 0xCEEF, 0xCCEF, 0xCCEF, 0xCCEE, 0x8CEE, 0x8CCE, 0x8CCE, 0x8CCC, 0x8CCC, 0x88CC, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x8888, 0x8888, 0x8888, 0x8888, 0x8880, 0x8880, 0x8880, 0x8880, 0x8800, 0x8800, 0x8800, 0x8800, 0x8000, 0x8000, 0x8000, 0x8000,
    },
    {
        0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF,
        0xCEFF, 0xCEEF, 0xCEEF, 0xCCEF, 0xCCEE, 0xCCEE, 0xCCCE, 0xCCCE, 0x8CCC, 0x8CCC, 0x8CCC, 0x88CC, 0x8888, 0x8888, 0x8888, 0x8888,
        0x8888, 0x8888, 0x8888, 0x8888, 0x8880, 0x8880, 0x8880, 0x8880, 0x8800, 0x8800, 0x8800, 0x8800, 0x8000, 0x8000, 0x8000, 0x8000,
    },
    {
        0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF,
        0xCEFF, 0xCEEF, 0xCEEF, 0xCEEF, 0xCCEE, 0xCCEE, 0xCCEE, 0xCCCE, 0xCCCC, 0xCCCC, 0xCCCC, 0x8CCC, 0x8888, 0x8888, 0x8888, 0x8888,
        0x8888, 0x8888, 0x8888, 0x8888, 0x8880, 0x8880, 0x8880, 0x8880, 0x8800, 0x8800, 0x8800, 0x8800, 0x8000, 0x8000, 0x8000, 0x8000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEEFF, 0xCEFF, 0xCEFF, 0xCEFF,
        0xCEFF, 0xCEFF, 0xCEEF, 0xCEEF, 0xCEEE, 0xCCEE, 0xCCEE, 0xCCCE, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCC8, 0xCC88, 0xC888, 0xC888,
        0xC888, 0xC888, 0xC888, 0xC888, 0xC880, 0xC880, 0xC880, 0xC880, 0xC800, 0xC800, 0xC800, 0xC800, 0xC000, 0xC000, 0xC000, 0xC000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEEFF, 0xEEFF, 0xEEFF,
        0xEEFF, 0xCEFF, 0xCEEF, 0xCEEF, 0xCEEE, 0xCEEE, 0xCCEE, 0xCCCE, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCC8, 0xCC88, 0xCC88,
        0xCC88, 0xC888, 0xC888, 0xC888, 0xC880, 0xC880, 0xC880, 0xC880, 0xC800, 0xC800, 0xC800, 0xC800, 0xC000, 0xC000, 0xC000, 0xC000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEEFF, 0xEEFF,
        0xEEFF, 0xEEFF, 0xEEEF, 0xEEEF, 0xCEEE, 0xCEEE, 0xCEEE, 0xCCEE, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCC8, 0xCCC8, 0xCC88,
        0xCC88, 0xCC88, 0xCC88, 0xCC88, 0xCC80, 0xCC80, 0xC880, 0xC880, 0xC800, 0xC800, 0xC800, 0xC800, 0xC000, 0xC000, 0xC000, 0xC000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEEFF,
        0xEEFF, 0xEEFF, 0xEEFF, 0xEEEF, 0xEEEE, 0xEEEE, 0xEEEE, 0xCEEE, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCCC, 0xCCC8, 0xCCC8, 0xCCC8,
        0xCC88, 0xCC88, 0xCC88, 0xCC88, 0xCC80, 0xCC80, 0xCC80, 0xC880, 0xC800, 0xC800, 0xC800, 0xC800, 0xC000, 0xC000, 0xC000, 0xC000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF,
        0xEEFF, 0xEEFF, 0xEEFF, 0xEEEF, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEC, 0xEECC, 0xECCC, 0xECCC, 0xECCC, 0xECCC, 0xECC8, 0xECC8,
        0xECC8, 0xEC88, 0xEC88, 0xEC88, 0xEC80, 0xEC80, 0xEC80, 0xEC80, 0xE800, 0xE800, 0xE800, 0xE800, 0xE000, 0xE000, 0xE000, 0xE000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xEFFF,
        0xEFFF, 0xEEFF, 0xEEFF, 0xEEEF, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEC, 0xEECC, 0xEECC, 0xEECC, 0xECCC, 0xECC8, 0xECC8,
        0xECC8, 0xECC8, 0xEC88, 0xEC88, 0xEC80, 0xEC80, 0xEC80, 0xEC80, 0xEC00, 0xE800, 0xE800, 0xE800, 0xE000, 0xE000, 0xE000, 0xE000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF,
        0xEFFF, 0xEFFF, 0xEFFF, 0xEEFF, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEC, 0xEEEC, 0xEECC, 0xEECC, 0xEECC, 0xEEC8, 0xEEC8,
        0xECC8, 0xECC8, 0xECC8, 0xEC88, 0xEC80, 0xEC80, 0xEC80, 0xEC80, 0xEC00, 0xEC00, 0xE800, 0xE800, 0xE000, 0xE000, 0xE000, 0xE000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEE, 0xEEEC, 0xEEEC, 0xEEEC, 0xEECC, 0xEECC, 0xEECC, 0xEEC8,
        0xEEC8, 0xEEC8, 0xEEC8, 0xECC8, 0xEC80, 0xEC80, 0xEC80, 0xEC80, 0xEC00, 0xEC00, 0xE800, 0xE800, 0xE000, 0xE000, 0xE000, 0xE000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFEE, 0xFEEE, 0xFEEE, 0xFEEE, 0xFEEE, 0xFEEC, 0xFEEC, 0xFEEC, 0xFECC, 0xFECC, 0xFEC8,
        0xFEC8, 0xFEC8, 0xFEC8, 0xFEC8, 0xFE80, 0xFC80, 0xFC80, 0xFC80, 0xFC00, 0xFC00, 0xF800, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFEE, 0xFFEE, 0xFFEE, 0xFEEE, 0xFEEC, 0xFEEC, 0xFEEC, 0xFEEC, 0xFECC, 0xFEC8,
        0xFEC8, 0xFEC8, 0xFEC8, 0xFEC8, 0xFEC0, 0xFE80, 0xFC80, 0xFC80, 0xFC00, 0xFC00, 0xF800, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFEEC, 0xFEEC, 0xFEEC, 0xFECC,
        0xFEC8, 0xFEC8, 0xFEC8, 0xFEC8, 0xFEC0, 0xFE80, 0xFE80, 0xFC80, 0xFC00, 0xFC00, 0xF800, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC, 0xFEEC,
        0xFEC8, 0xFEC8, 0xFEC8, 0xFEC8, 0xFEC0, 0xFE80, 0xFE80, 0xFE80, 0xFC00, 0xFC00, 0xFC00, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0xF000, 0xF000, 0xF000, 0xF000, 0x7000, 0x7000, 0x7000, 0x7000, 0x3000, 0x3000, 0x3000, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC,
        0xFFE8, 0xFFC8, 0xFEC8, 0xFEC8, 0xFEC0, 0xFEC0, 0xFE80, 0xFE80, 0xFE00, 0xFC00, 0xFC00, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0xF000, 0xF000, 0xF000, 0xF000, 0x7000, 0x7000, 0x7000, 0x7000, 0x3000, 0x3000, 0x3000, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC,
        0xFFEC, 0xFFE8, 0xFFC8, 0xFFC8, 0xFFC0, 0xFEC0, 0xFE80, 0xFE80, 0xFE00, 0xFE00, 0xFC00, 0xF800, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0xF000, 0xF000, 0xF000, 0xF000, 0x7000, 0x7000, 0x7000, 0x7000, 0x3000, 0x3000, 0x3000, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC,
        0xFFEC, 0xFFE8, 0xFFE8, 0xFFC8, 0xFFC0, 0xFFC0, 0xFF80, 0xFF80, 0xFE00, 0xFE00, 0xFE00, 0xFC00, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0xF000, 0xF000, 0xF000, 0xF000, 0x7000, 0x7000, 0x7000, 0x7000, 0x3000, 0x3000, 0x3000, 0x3000, 0x1000, 0x1000, 0x1000, 0x1000,
        0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFEE, 0xFFEC, 0xFFEC, 0xFFEC, 0xFFEC,
        0xFFEC, 0xFFE8, 0xFFE8, 0xFFE8, 0xFFC0, 0xFFC0, 0xFFC0, 0xFF80, 0xFF00, 0xFF00, 0xFF00, 0xFE00, 0xF000, 0xF000, 0xF000, 0xF000,
    },
    {
        0xF100, 0xF100, 0xF100, 0xF100, 0x7100, 0x7100, 0x7100, 0x7100, 0x3100, 0x3100, 0x3100, 0x3100, 0x1100, 0x1100, 0x1100, 0x1100,
        0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFC, 0xFFEC, 0xFFEC, 0xFFEC,
        0xFFEC, 0xFFEC, 0xFFE8, 0xFFE8, 0xFFE0, 0xFFC0, 0xFFC0, 0xFF80, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xF700, 0xF300, 0xF100, 0xF100,
    },
    {
        0xF300, 0xF100, 0xF100, 0xF100, 0x7100, 0x7100, 0x7100, 0x7100, 0x3100, 0x3100, 0x3100, 0x3100, 0x1100, 0x1100, 0x1100, 0x1100,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFC, 0xFFFC, 0xFFFC,
        0xFFFC, 0xFFEC, 0xFFE8, 0xFFE8, 0xFFE0, 0xFFE0, 0xFFC0, 0xFF80, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xF700, 0xF300, 0xF300,
    },
    {
        0xF300, 0xF300, 0xF300, 0xF300, 0x7300, 0x7300, 0x7100, 0x7100, 0x3100, 0x3100, 0x3100, 0x3100, 0x1100, 0x1100, 0x1100, 0x1100,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFC, 0xFFFC,
        0xFFFC, 0xFFFC, 0xFFF8, 0xFFF8, 0xFFE0, 0xFFE0, 0xFFE0, 0xFFC0, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xF700, 0xF700, 0xF300,
    },
    {
        0xF300, 0xF300, 0xF300, 0xF300, 0x7300, 0x7300, 0x7300, 0x7100, 0x3100, 0x3100, 0x3100, 0x3100, 0x1100, 0x1100, 0x1100, 0x1100,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFC,
        0xFFFC, 0xFFFC, 0xFFFC, 0xFFF8, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFE0, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xFF00, 0xF700, 0xF700, 0xF700,
    },
    {
        0xF710, 0xF310, 0xF310, 0xF310, 0x7310, 0x7310, 0x7310, 0x7310, 0x3110, 0x3110, 0x3110, 0x3110, 0x1110, 0x1110, 0x1110, 0x1110,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE,
        0xFFFE, 0xFFFC, 0xFFFC, 0xFFF8, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFF70, 0xFF30, 0xFF10, 0xFF10, 0xFF10, 0xFF10, 0xF710, 0xF710,
    },
    {
        0xF710, 0xF710, 0xF310, 0xF310, 0x7310, 0x7310, 0x7310, 0x7310, 0x3310, 0x3110, 0x3110, 0x3110, 0x1110, 0x1110, 0x1110, 0x1110,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE,
        0xFFFE, 0xFFFE, 0xFFFC, 0xFFF8, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFF70, 0xFF30, 0xFF30, 0xFF30, 0xFF10, 0xF710, 0xF710,
    },
    {
        0xF710, 0xF710, 0xF710, 0xF310, 0x7310, 0x7310, 0x7310, 0x7310, 0x3310, 0x3310, 0x3110, 0x3110, 0x1110, 0x1110, 0x1110, 0x1110,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE,
        0xFFFE, 0xFFFE, 0xFFFE, 0xFFFC, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFF70, 0xFF70, 0xFF30, 0xFF30, 0xFF30, 0xF730, 0xF730,
    },
    {
        0xF730, 0xF730, 0xF730, 0xF710, 0x7310, 0x7310, 0x7310, 0x7310, 0x3310, 0x3310, 0x3110, 0x3110, 0x1110, 0x1110, 0x1110, 0x1110,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFE, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFFF0, 0xFF70, 0xFF70, 0xFF70, 0xFF30, 0xFF30, 0xFF30, 0xF730,
    },
    {
        0xF731, 0xF731, 0xF731, 0xF731, 0x7331, 0x7311, 0x7311, 0x7311, 0x3311, 0x3311, 0x3111, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF3, 0xFFF1, 0xFFF1, 0xFFF1, 0xFFF1, 0xFF71, 0xFF71, 0xFF71, 0xFF31, 0xFF31, 0xF731,
    },
    {
        0xF731, 0xF731, 0xF731, 0xF731, 0x7731, 0x7331, 0x7311, 0x7311, 0x3311, 0x3311, 0x3111, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF3, 0xFFF3, 0xFFF3, 0xFFF1, 0xFF71, 0xFF71, 0xFF71, 0xFF71, 0xFF31, 0xF731,
    },
    {
        0xF731, 0xF731, 0xF731, 0xF731, 0x7731, 0x7331, 0x7331, 0x7311, 0x3311, 0x3311, 0x3111, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF3, 0xFFF3, 0xFFF3, 0xFF73, 0xFF73, 0xFF71, 0xFF71, 0xFF71, 0xFF31,
    },
    {
        0xF731, 0xF731, 0xF731, 0xF731, 0x7731, 0x7331, 0x7331, 0x7331, 0x3311, 0x3311, 0x3311, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF3, 0xFFF3, 0xFFF3, 0xFF73, 0xFF73, 0xFF73, 0xFF73, 0xFF71,
    },
    {
        0xF733, 0xF733, 0xF731, 0xF731, 0x7731, 0x7331, 0x7331, 0x7331, 0x3331, 0x3311, 0x3311, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x1111, 0x1111, 0x1111, 0x1111, 0x0111, 0x0111, 0x0111, 0x0111, 0x0011, 0x0011, 0x0011, 0x0011, 0x0001, 0x0001, 0x0001, 0x0001,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF3, 0xFFF3, 0xFFF3, 0xFF73, 0xFF73, 0xFF73, 0xFF73, 0xFF73,
    },
    {
        0xF773, 0xF733, 0xF733, 0xF733, 0x7733, 0x7731, 0x7331, 0x7331, 0x3331, 0x3331, 0x3311, 0x3111, 0x1111, 0x1111, 0x1111, 0x1111,
        0x1111, 0x1111, 0x1111, 0x1111, 0x0111, 0x0111, 0x0111, 0x0111, 0x0011, 0x0011, 0x0011, 0x0011, 0x0001, 0x0001, 0x0001, 0x0001,
        0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF3, 0xFFF3, 0xFF73, 0xFF73, 0xFF73, 0xFF73, 0xFF73,
    },
    {
        0xFF73, 0xF773, 0xF773, 0xF733, 0x7733, 0x7733, 0x7333, 0x7333, 0x3331, 0x3331, 0x3331, 0x3311, 0x1111, 0x1111, 0x1111, 0x1111,
        0x1111, 0x1111, 0x1111, 0x1111, 0x0111, 0x0111, 0x0111, 0x0111, 0x0011, 0x0011, 0x0011, 0x0011, 0x0001, 0x0001, 0x0001, 0x0001,
        0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF3, 0xFF73, 0xFF73, 0xFF73, 0xFF73, 0xFF73,
    },
    {
        0xFF73, 0xF773, 0xF773, 0xF733, 0x7733, 0x7733, 0x7333, 0x7333, 0x3333, 0x3333, 0x3333, 0x3331, 0x1111, 0x1111, 0x1111, 0x1111,
        0x1111, 0x1111, 0x1111, 0x1111, 0x0111, 0x0111, 0x0111, 0x0111, 0x0011, 0x0011, 0x0011, 0x0011, 0x0001, 0x0001, 0x0001, 0x0001,
        0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF3, 0xFF73, 0xFF73, 0xFF73, 0xFF73,
    },
    {
        0xFF73, 0xFF73, 0xF773, 0xF773, 0x7773, 0x7733, 0x7733, 0x7333, 0x3333, 0x3333, 0x3333, 0x3333, 0x1333, 0x1133, 0x1113, 0x1113,
        0x1113, 0x1113, 0x1113, 0x1113, 0x0113, 0x0113, 0x0113, 0x0113, 0x0013, 0x0013, 0x0013, 0x0013, 0x0003, 0x0003, 0x0003, 0x0003,
        0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFF77, 0xFF73, 0xFF73, 0xFF73,
    },
    {
        0xFF73, 0xFF73, 0xF773, 0xF773, 0x7773, 0x7733, 0x7733, 0x7333, 0x3333, 0x3333, 0x3333, 0x3333, 0x3333, 0x1333, 0x1133, 0x1133,
        0x1133, 0x1113, 0x1113, 0x1113, 0x0113, 0x0113, 0x0113, 0x0113, 0x0013, 0x0013, 0x0013, 0x0013, 0x0003, 0x0003, 0x0003, 0x0003,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFF77, 0xFF77, 0xFF77,
    },
    {
        0xFF77, 0xFF77, 0xF777, 0xF777, 0x7773, 0x7773, 0x7773, 0x7733, 0x3333, 0x3333, 0x3333, 0x3333, 0x3333, 0x1333, 0x1333, 0x1133,
        0x1133, 0x1133, 0x1133, 0x1133, 0x0133, 0x0133, 0x0113, 0x0113, 0x0013, 0x0013, 0x0013, 0x0013, 0x0003, 0x0003, 0x0003, 0x0003,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFF77, 0xFF77,
    },
    {
        0xFF77, 0xFF77, 0xF777, 0xF777, 0x7777, 0x7777, 0x7777, 0x7773, 0x3333, 0x3333, 0x3333, 0x3333, 0x3333, 0x1333, 0x1333, 0x1333,
        0x1133, 0x1133, 0x1133, 0x1133, 0x0133, 0x0133, 0x0133, 0x0113, 0x0013, 0x0013, 0x0013, 0x0013, 0x0003, 0x0003, 0x0003, 0x0003,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFF77,
    },
    {
        0xFF77, 0xFF77, 0xFF77, 0xF777, 0x7777, 0x7777, 0x7777, 0x7777, 0x3777, 0x3377, 0x3337, 0x3337, 0x3337, 0x3337, 0x1337, 0x1337,
        0x1337, 0x1137, 0x1137, 0x1137, 0x0137, 0x0137, 0x0137, 0x0137, 0x0017, 0x0017, 0x0017, 0x0017, 0x0007, 0x0007, 0x0007, 0x0007,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7,
    },
    {
        0xFFF7, 0xFF77, 0xFF77, 0xF777, 0x7777, 0x7777, 0x7777, 0x7777, 0x7777, 0x3777, 0x3377, 0x3377, 0x3337, 0x3337, 0x1337, 0x1337,
        0x1337, 0x1337, 0x1137, 0x1137, 0x0137, 0x0137, 0x0137, 0x0137, 0x0037, 0x0017, 0x0017, 0x0017, 0x0007, 0x0007, 0x0007, 0x0007,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7, 0xFFF7,
    },
    {
        0xFFF7, 0xFFF7, 0xFFF7, 0xFF77, 0x7777, 0x7777, 0x7777, 0x7777, 0x7777, 0x3777, 0x3777, 0x3377, 0x3377, 0x3377, 0x1377, 0x1377,
        0x1337, 0x1337, 0x1337, 0x1137, 0x0137, 0x0137, 0x0137, 0x0137, 0x0037, 0x0037, 0x0017, 0x0017, 0x0007, 0x0007, 0x0007, 0x0007,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFF7, 0x7777, 0x7777, 0x7777, 0x7777, 0x7777, 0x3777, 0x3777, 0x3777, 0x3377, 0x3377, 0x3377, 0x1377,
        0x1377, 0x1377, 0x1377, 0x1337, 0x0137, 0x0137, 0x0137, 0x0137, 0x0037, 0x0037, 0x0017, 0x0017, 0x0007, 0x0007, 0x0007, 0x0007,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x77FF, 0x777F, 0x777F, 0x777F, 0x777F, 0x377F, 0x377F, 0x377F, 0x337F, 0x337F, 0x137F,
        0x137F, 0x137F, 0x137F, 0x137F, 0x017F, 0x013F, 0x013F, 0x013F, 0x003F, 0x003F, 0x001F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x77FF, 0x77FF, 0x777F, 0x777F, 0x377F, 0x377F, 0x377F, 0x377F, 0x337F, 0x137F,
        0x137F, 0x137F, 0x137F, 0x137F, 0x037F, 0x017F, 0x013F, 0x013F, 0x003F, 0x003F, 0x001F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x77FF, 0x77FF, 0x77FF, 0x37FF, 0x37FF, 0x377F, 0x377F, 0x377F, 0x337F,
        0x137F, 0x137F, 0x137F, 0x137F, 0x037F, 0x017F, 0x017F, 0x013F, 0x003F, 0x003F, 0x001F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x77FF, 0x77FF, 0x77FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF, 0x377F,
        0x137F, 0x137F, 0x137F, 0x137F, 0x037F, 0x017F, 0x017F, 0x017F, 0x003F, 0x003F, 0x003F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x77FF, 0x77FF, 0x77FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF,
        0x17FF, 0x13FF, 0x137F, 0x137F, 0x037F, 0x037F, 0x017F, 0x017F, 0x007F, 0x003F, 0x003F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x000F, 0x000F, 0x000F, 0x000F, 0x000E, 0x000E, 0x000E, 0x000E, 0x000C, 0x000C, 0x000C, 0x000C, 0x0008, 0x0008, 0x0008, 0x0008,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x77FF, 0x77FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF,
        0x37FF, 0x17FF, 0x13FF, 0x13FF, 0x03FF, 0x037F, 0x017F, 0x017F, 0x007F, 0x007F, 0x003F, 0x001F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x000F, 0x000F, 0x000F, 0x000F, 0x000E, 0x000E, 0x000E, 0x000E, 0x000C, 0x000C, 0x000C, 0x000C, 0x0008, 0x0008, 0x0008, 0x0008,
        0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x77FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF,
        0x37FF, 0x17FF, 0x17FF, 0x13FF, 0x03FF, 0x03FF, 0x01FF, 0x01FF, 0x007F, 0x007F, 0x007F, 0x003F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x000F, 0x000F, 0x000F, 0x000F, 0x000E, 0x000E, 0x000E, 0x000E, 0x000C, 0x000C, 0x000C, 0x000C, 0x0008, 0x0008, 0x0008, 0x0008,
        0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x77FF, 0x37FF, 0x37FF, 0x37FF, 0x37FF,
        0x37FF, 0x17FF, 0x17FF, 0x17FF, 0x03FF, 0x03FF, 0x03FF, 0x01FF, 0x00FF, 0x00FF, 0x00FF, 0x007F, 0x000F, 0x000F, 0x000F, 0x000F,
        0x000F, 0x000F, 0x000F, 0x000F, 0x000E, 0x000E, 0x000E, 0x000E, 0x000C, 0x000C, 0x000C, 0x000C, 0x0008, 0x0008, 0x0008, 0x0008,
        0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x3FFF, 0x37FF, 0x37FF, 0x37FF,
        0x37FF, 0x37FF, 0x17FF, 0x17FF, 0x07FF, 0x03FF, 0x03FF, 0x01FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00EF, 0x00CF, 0x008F, 0x008F,
        0x008F, 0x008F, 0x008F, 0x008F, 0x008E, 0x008E, 0x008E, 0x008E, 0x008C, 0x008C, 0x008C, 0x008C, 0x0088, 0x0088, 0x0088, 0x0088,
        0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x3FFF, 0x3FFF, 0x3FFF,
        0x3FFF, 0x37FF, 0x17FF, 0x17FF, 0x07FF, 0x07FF, 0x03FF, 0x01FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00EF, 0x00CF, 0x00CF,
        0x00CF, 0x008F, 0x008F, 0x008F, 0x008E, 0x008E, 0x008E, 0x008E, 0x008C, 0x008C, 0x008C, 0x008C, 0x0088, 0x0088, 0x0088, 0x0088,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x3FFF, 0x3FFF,
        0x3FFF, 0x3FFF, 0x1FFF, 0x1FFF, 0x07FF, 0x07FF, 0x07FF, 0x03FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00EF, 0x00EF, 0x00CF,
        0x00CF, 0x00CF, 0x00CF, 0x00CF, 0x00CE, 0x00CE, 0x008E, 0x008E, 0x008C, 0x008C, 0x008C, 0x008C, 0x0088, 0x0088, 0x0088, 0x0088,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x3FFF,
        0x3FFF, 0x3FFF, 0x3FFF, 0x1FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x07FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00FF, 0x00EF, 0x00EF, 0x00EF,
        0x00CF, 0x00CF, 0x00CF, 0x00CF, 0x00CE, 0x00CE, 0x00CE, 0x008E, 0x008C, 0x008C, 0x008C, 0x008C, 0x0088, 0x0088, 0x0088, 0x0088,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF,
        0x7FFF, 0x3FFF, 0x3FFF, 0x1FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0EFF, 0x0CFF, 0x08FF, 0x08FF, 0x08FF, 0x08FF, 0x08EF, 0x08EF,
        0x08EF, 0x08CF, 0x08CF, 0x08CF, 0x08CE, 0x08CE, 0x08CE, 0x08CE, 0x088C, 0x088C, 0x088C, 0x088C, 0x0888, 0x0888, 0x0888, 0x0888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF,
        0x7FFF, 0x7FFF, 0x3FFF, 0x1FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0EFF, 0x0CFF, 0x0CFF, 0x0CFF, 0x08FF, 0x08EF, 0x08EF,
        0x08EF, 0x08EF, 0x08CF, 0x08CF, 0x08CE, 0x08CE, 0x08CE, 0x08CE, 0x08CC, 0x088C, 0x088C, 0x088C, 0x0888, 0x0888, 0x0888, 0x0888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF,
        0x7FFF, 0x7FFF, 0x7FFF, 0x3FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0EFF, 0x0EFF, 0x0CFF, 0x0CFF, 0x0CFF, 0x0CEF, 0x0CEF,
        0x08EF, 0x08EF, 0x08EF, 0x08CF, 0x08CE, 0x08CE, 0x08CE, 0x08CE, 0x08CC, 0x08CC, 0x088C, 0x088C, 0x0888, 0x0888, 0x0888, 0x0888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0x7FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0FFF, 0x0EFF, 0x0EFF, 0x0EFF, 0x0CFF, 0x0CFF, 0x0CFF, 0x0CEF,
        0x0CEF, 0x0CEF, 0x0CEF, 0x08EF, 0x08CE, 0x08CE, 0x08CE, 0x08CE, 0x08CC, 0x08CC, 0x088C, 0x088C, 0x0888, 0x0888, 0x0888, 0x0888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xCFFF, 0x8FFF, 0x8FFF, 0x8FFF, 0x8FFF, 0x8EFF, 0x8EFF, 0x8EFF, 0x8CFF, 0x8CFF, 0x8CEF,
        0x8CEF, 0x8CEF, 0x8CEF, 0x8CEF, 0x8CCE, 0x88CE, 0x88CE, 0x88CE, 0x88CC, 0x88CC, 0x888C, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xCFFF, 0xCFFF, 0xCFFF, 0x8FFF, 0x8EFF, 0x8EFF, 0x8EFF, 0x8EFF, 0x8CFF, 0x8CEF,
        0x8CEF, 0x8CEF, 0x8CEF, 0x8CEF, 0x8CEE, 0x8CCE, 0x88CE, 0x88CE, 0x88CC, 0x88CC, 0x888C, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0x8EFF, 0x8EFF, 0x8EFF, 0x8CFF,
        0x8CEF, 0x8CEF, 0x8CEF, 0x8CEF, 0x8CEE, 0x8CCE, 0x8CCE, 0x88CE, 0x88CC, 0x88CC, 0x888C, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF, 0xFFFF,
    },
    {
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF,
        0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xEFFF, 0xEFFF, 0xEFFF, 0xCFFF, 0xCFFF, 0xCFFF, 0xCEFF, 0xCEFF, 0xCEFF, 0xCEFF, 0x8EFF,
        0x8CEF, 0x8CEF, 0x8CEF, 0x8CEF, 0x8CEE, 0x8CCE, 0x8CCE, 0x8CCE, 0x88CC, 0x88CC, 0x88CC, 0x888C, 0x8888, 0x8888, 0x8888, 0x8888,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0xFFFF,
    },
};

// Pilotwings 64 uvTerra_8022F62C, without the tile base argument
s32 func_TERR_0B0C4(s16 arg1, s16 arg2, u8 arg3) {
    s16 temp_v0_2;

    if (arg3) {
        temp_v0_2 = arg2 - arg1;
        if ((temp_v0_2 == 1) || (temp_v0_2 == 0) || (temp_v0_2 == -63)) {
            return 0xFFFF;
        }
        arg1++;
        arg2--;
        if (arg1 >= 64) {
            arg1 -= 64;
        } else if (arg1 < 0) {
            arg1 += 64;
        }
        if (arg2 >= 64) {
            arg2 -= 64;
        } else if (arg2 < 0) {
            arg2 += 64;
        }
        return D_TERR_D00008[arg1][arg2];
    } else {
        temp_v0_2 = arg2 - arg1;
        if ((temp_v0_2 == -1) || (temp_v0_2 == 0) || (temp_v0_2 == 63)) {
            return 0xFFFF;
        }
        arg1--;
        arg2++;
        if (arg1 >= 64) {
            arg1 = arg1 - 64;
        } else if (arg1 < 0) {
            arg1 += 64;
        }
        if (arg2 >= 64) {
            arg2 -= 64;
        } else if (arg2 < 0) {
            arg2 += 64;
        }
        return D_TERR_D00008[arg2][arg1];
    }
}

#define UV_COMPUTE_LINE_MACRO(cond, arg2, arg0) \
    if ((cond)) {                               \
        *(arg2) = 0;                            \
    }                                           \
    *(arg0) = -1;

// Pilotwings 64 uvComputeLineEndP
void func_TERR_0B26C(s16* arg0, s16* arg1, u16* arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9, u8 arg10, f32 arg11, f32 arg12) {
    f32 temp_fa0;
    f32 temp_fv1;

    if (arg8 == 2.1401436e9f) {
        if (arg7 <= arg3) {
            UV_COMPUTE_LINE_MACRO(arg10, arg2, arg0);
        } else if (arg4 <= arg7) {
            UV_COMPUTE_LINE_MACRO(!arg10, arg2, arg0);
        } else {
            *arg0 = ROUNDF((arg7 - arg3) * arg11);
            *arg1 = 47 - *arg0;
        }
    } else if (arg8 == 0.0f) {
        temp_fa0 = (arg8 * arg3) + arg7;
        if (temp_fa0 <= arg6) {
            UV_COMPUTE_LINE_MACRO(!arg10, arg2, arg0);
        } else if (arg5 <= temp_fa0) {
            UV_COMPUTE_LINE_MACRO(arg10, arg2, arg0);
        } else {
            *arg0 = ROUNDF(63.0f - (temp_fa0 - arg6) * arg12);
            // FAKE
            if (1) { }
            *arg1 = ROUNDF((temp_fa0 - arg6) * arg12 + 16.0f);
        }
    } else {
        temp_fa0 = (arg8 * arg3) + arg7;
        if (temp_fa0 < arg6) {
            temp_fv1 = (arg8 * arg4) + arg7;
            if (temp_fv1 <= arg6) {
                UV_COMPUTE_LINE_MACRO(!arg10, arg2, arg0);
            } else {
                *arg0 = ROUNDF((arg6 - temp_fa0) * arg9 * arg11);
                if (temp_fv1 <= arg5) {
                    *arg1 = ROUNDF((temp_fv1 - arg6) * arg12) + 16;
                } else if (arg5 < temp_fv1) {
                    *arg1 = 47 - ROUNDF((arg5 - temp_fa0) * arg9 * arg11);
                }
            }

        } else if ((arg6 <= temp_fa0) && (temp_fa0 <= arg5)) {
            *arg0 = 63 - ROUNDF((temp_fa0 - arg6) * arg12);
            temp_fv1 = (arg8 * arg4) + arg7;
            if (temp_fv1 < arg6) {
                *arg1 = ROUNDF((arg6 - temp_fa0) * arg9 * arg11);
            } else if (temp_fv1 <= arg5) {
                *arg1 = ROUNDF((temp_fv1 - arg6) * arg12) + 16;
            } else if (arg5 < temp_fv1) {
                *arg1 = 47 - ROUNDF((arg5 - temp_fa0) * arg9 * arg11);
            }
        } else if (arg5 <= temp_fa0) {
            temp_fv1 = (arg8 * arg4) + arg7;
            if (arg5 <= temp_fv1) {
                UV_COMPUTE_LINE_MACRO(arg10, arg2, arg0);
            } else {
                *arg0 = 47 - ROUNDF((arg5 - temp_fa0) * arg9 * arg11);
                if (arg6 <= temp_fv1) {
                    *arg1 = ROUNDF((temp_fv1 - arg6) * arg12) + 16;
                } else if (temp_fv1 < arg6) {
                    *arg1 = ROUNDF((arg6 - temp_fa0) * arg9 * arg11);
                }
            }
        }
    }
}

// Pilotwings 64 func_80212FF4, without the tile rotation
s32 func_TERR_0B8C0(TerrUVTR* uvtr, f32 arg1, f32 arg2, f32 arg3, f32* arg4, f32* arg5, f32* arg6, u16* arg7, u16* arg8, u8 arg9) {
    f32 sp44;
    f32 sp40;
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_ft4;
    f32 temp_fv0;
    u16 var_a2;
    u16 var_v0;
    u16 var_v0_3;
    u16 var_v1;
    u8 var_v0_2;

    *arg4 = arg1;
    *arg5 = arg2;
    *arg6 = arg3;
    sp44 = uvtr->tileW;
    sp40 = uvtr->tileH;
    temp_fa0 = sp44 * 0.5f;
    temp_fa1 = sp40 * 0.5f;
    temp_ft4 = uvtr->box.minX;
    var_a2 = (s32)(arg1 - temp_ft4) / (s32)sp44;

    if (arg9 & 1) {
        var_a2 -= 1;
    }
    temp_fv0 = uvtr->box.minY;
    var_v0 = (s32)(arg2 - temp_fv0) / (s32)sp40;
    if (arg9 & 2) {
        var_v0 -= 1;
    }

    if ((var_a2 >= uvtr->countX) || (var_v0 >= uvtr->countY)) {
        return 0;
    }

    *arg7 = var_a2 + (var_v0 * uvtr->countX);

    *arg4 = ((arg1 - (var_a2 * sp44)) - temp_ft4) - temp_fa0;

    *arg5 = ((arg2 - (var_v0 * sp40)) - temp_fv0) - temp_fa1;

    if (*arg4 < -temp_fa0) {
        var_v0_2 = 1;
    } else if (temp_fa0 <= *arg4) {
        var_v0_2 = 1;
    } else if (*arg5 < -temp_fa1) {
        var_v0_2 = 1;
    } else if (temp_fa1 <= *arg5) {
        var_v0_2 = 1;
    } else {
        var_v0_2 = 0;
    }

    if (var_v0_2) {
        *arg8 = 0;
    } else {
        var_v0_3 = (s32)(((*arg4 + temp_fa0) * 4.0f) / sp44);
        var_v1 = (s32)(((*arg5 + temp_fa1) * 4.0f) / sp40);
        if (var_v0_3 == 4) {
            var_v0_3 = 3;
        }

        if (var_v1 == 4) {
            var_v1 = 3;
        }
        *arg8 = 0x8000 >> ((var_v1 * 4) + (var_v0_3 % 4));
    }
    return 1;
}

// the first half of Pilotwings 64 func_80214900, for a square of half-size r around (x, y).
// The named `left`, assigned between temp_fa1 and sp40, is what places the two stored loop
// starts at the ROM's stack slots (one more home word, and the optimiser meets `x - r` before
// `-temp_fa1`, so the second loop's start takes the lower temporary slot).
u16 func_TERR_0BBC0(f32 x, f32 y, f32 r, f32 minX, f32 maxX, f32 minY, f32 maxY) {
    f32 left;
    f32 sp40;
    f32 sp38;
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_fv0;
    f32 var_ft4;
    s32 i;
    u16 sp5A;
    u16 sp58;

    sp5A = 0;
    sp58 = 0;

    temp_fa0 = (maxX - minX) * 0.25f;
    var_ft4 = 2.0f * temp_fa0;
    sp38 = -temp_fa0;

    temp_fa1 = (maxY - minY) * 0.25f;
    left = x - r;
    sp40 = -temp_fa1;

    for (i = 0; (sp38 <= var_ft4) && (i < 4); i++) {
        if ((left <= sp38) && ((sp38 - temp_fa0) <= (x + r))) {
            sp58 |= 0x8888 >> i;
        }
        sp38 += temp_fa0;
    }
    temp_fv0 = 2.0f * temp_fa1;

    for (i = 0; (sp40 <= temp_fv0) && (i < 4); i++) {
        if (((y - r) <= sp40) && ((sp40 - temp_fa1) <= (y + r))) {
            sp5A |= 0xF000 >> (i * 4);
        }
        sp40 += temp_fa1;
    }
    return sp5A & sp58;
}

// Pilotwings 64 func_80214900
u16 func_TERR_0BD38(f32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9, f32 arg10, f32 arg11,
                    TerrTile* arg12) {
    f32 sp50;
    f32 sp4C;
    f32 sp40;
    f32 sp38;
    f32 temp_fa0;
    f32 temp_fa1;
    f32 temp_fv0;
    f32 var_fs0;
    f32 var_fs1;
    f32 var_fs2;
    f32 var_ft4;
    f32 var_ft5;
    s32 i;
    u16 sp5A;
    u16 sp58;
    u16 temp_v0;
    u16 temp_t4;

    sp5A = 0;
    sp58 = 0;
    sp50 = arg9 - arg8;
    sp4C = arg10 - arg11;

    if (arg4 < arg6) {
        var_ft5 = arg4;
        var_fs0 = arg6;
    } else {
        var_ft5 = arg6;
        var_fs0 = arg4;
    }

    if (arg5 < arg7) {
        var_fs1 = arg5;
        var_fs2 = arg7;
    } else {
        var_fs1 = arg7;
        var_fs2 = arg5;
    }

    temp_fa0 = 0.25f * sp50;
    var_ft4 = 2.0f * temp_fa0;
    sp38 = -temp_fa0;

    temp_fa1 = 0.25f * sp4C;
    sp40 = -temp_fa1;

    for (i = 0; (sp38 <= var_ft4) && (i < 4); i++) {
        if ((var_ft5 <= sp38) && ((sp38 - temp_fa0) <= var_fs0)) {
            sp58 |= 0x8888 >> i;
        }
        sp38 += temp_fa0;
    }
    temp_fv0 = 2.0f * temp_fa1;

    for (i = 0; (sp40 <= temp_fv0) && (i < 4); i++) {
        if ((var_fs1 <= sp40) && ((sp40 - temp_fa1) <= var_fs2)) {
            sp5A |= 0xF000 >> (i * 4);
        }
        sp40 += temp_fa1;
    }
    if (arg2 != arg0) {
        sp40 = (arg3 - arg1) / (arg2 - arg0);
        var_ft4 = arg3 - (sp40 * arg2);
    } else {
        sp40 = 2140143600.0f;
        var_ft4 = arg2;
    }

    temp_t4 = sp5A & sp58;
    temp_v0 = func_TERR_0BF74(sp50, sp4C, arg12, sp40, var_ft4);

    return temp_t4 & temp_v0;
}

// Pilotwings 64 func_80214B3C
u16 func_TERR_0BF74(f32 arg0, f32 arg1, TerrTile* arg2, f32 arg3, f32 arg4) {
    s32 pad[2];
    f32 sp64;
    f32 sp60;
    f32 sp5C;
    f32 sp58;
    s32 pad2;
    u16 sp52;
    s16 sp50;
    s16 sp4E;

    sp52 = -1;

    sp64 = arg2->mtx.m[3][0] - (0.5f * arg0);
    sp60 = arg2->mtx.m[3][0] + (0.5f * arg0);
    sp5C = arg2->mtx.m[3][1] + (0.5f * arg1);
    sp58 = arg2->mtx.m[3][1] - (0.5f * arg1);
    func_TERR_0B26C(&sp50, &sp4E, &sp52, sp64, sp60, sp5C, sp58, arg4, arg3, 1.0f / arg3, 0, 15.0f / arg0, 15.0f / arg1);
    if (sp50 >= 0) {
        sp52 &= func_TERR_0B0C4(sp50, sp4E, 0);
        sp52 &= func_TERR_0B0C4(sp50, sp4E, 1);
    }
    return sp52;
}

void func_TERR_0C08C(void) {
    D_TERR_B00034 = _uvMemAllocAlign8(D_TERR_B00038 * 100);
    uvMemSet(D_TERR_B00034, 0, D_TERR_B00038 * 100);
}

// Pilotwings 64 func_802070B8
TerrBox* func_TERR_0C0F8(s32 chan) {
    TerrChanView* view;
    TerrBox* box;
    Vec3F* pts;
    f32 x;
    f32 y;
    f32 z;
    u16 i;
    u8 count;

    view = &D_TERR_B00034[chan];
    box = &D_TERR_B00034[chan].box;
    pts = view->pts;
    count = view->count;
    i = 0;
    box->minX = box->minY = box->minZ = 1e10f;
    box->maxX = box->maxY = box->maxZ = -1e10f;
    while (i < count) {
        x = pts[i].x;
        y = pts[i].y;
        z = pts[i].z;
        if (box->minX > x) {
            box->minX = x;
        }
        if (box->maxX < x) {
            box->maxX = x;
        }
        if (box->minY > y) {
            box->minY = y;
        }
        if (box->maxY < y) {
            box->maxY = y;
        }
        if (box->minZ > z) {
            box->minZ = z;
        }
        if (box->maxZ < z) {
            box->maxZ = z;
        }
        i++;
    }
    return box;
}

// Pilotwings 64 func_80206318
void func_TERR_0C218(s32 chan) {
    Vec3F* pts;
    s32 side;
    Vec3F* sp8C[5];
    u8 i;
    u8 count;
    TerrChanView* view;
    Mtx4F mtx;
    TerrUVTR* uvtr;

    view = &D_TERR_B00034[chan];
    D_TERR_B00020->getProps(chan, 10, &pts, 0);
    if (D_TERR_B0003C[chan] == 0xFFFF) {
        return;
    }
    uvtr = uvFtGetData('UVTR', D_TERR_B0003C[chan]);
    if (uvtr == NULL) {
        return;
    }
    D_TERR_B00020->getProps(chan, 2, &mtx, 0);
    if (FABS(mtx.m[1][2]) <= 0.0001f) {
        side = func_TERR_0C490(&pts[0], &pts[1], &pts[2], &pts[3]);
        switch (side) {
            case 0:
                sp8C[0] = &pts[5]; sp8C[1] = &pts[1]; sp8C[2] = &pts[3];
                break;
            case 1:
                sp8C[0] = &pts[5]; sp8C[1] = &pts[2]; sp8C[2] = &pts[0];
                break;
            case 2:
                sp8C[0] = &pts[5]; sp8C[1] = &pts[3]; sp8C[2] = &pts[1];
                break;
            case 3:
                sp8C[0] = &pts[5]; sp8C[1] = &pts[0]; sp8C[2] = &pts[2];
                break;
        }
        count = 3;
    } else {
        sp8C[0] = &pts[0];
        sp8C[1] = &pts[1];
        sp8C[2] = &pts[2];
        sp8C[3] = &pts[3];
        sp8C[4] = &pts[5];
        count = 5;
        func_TERR_0C50C(uvtr, &pts[5], &pts[0], &pts[1], &pts[2], &pts[3]);
        func_TERR_0CA64(sp8C, &count);
    }

    for (i = 0; i < count; i++) {
        view->pts[i].x = sp8C[i]->x;
        view->pts[i].y = sp8C[i]->y;
    }
    view->count = count;
}

// Pilotwings 64 func_80206594
u16 func_TERR_0C490(Vec3F* arg0, Vec3F* arg1, Vec3F* arg2, Vec3F* arg3) {
    f32 var_fv1;
    f32 var_fv0;
    u16 var_v1;

    var_fv0 = 1000000.0f;
    var_v1 = 0;

    var_fv1 = arg0->z;
    if (var_fv1 < var_fv0) {
        var_fv0 = var_fv1;
    }

    var_fv1 = arg1->z;
    if (var_fv1 < var_fv0) {
        var_fv0 = var_fv1;
        var_v1 = 1;
    }

    var_fv1 = arg2->z;
    if (var_fv1 < var_fv0) {
        var_fv0 = var_fv1;
        var_v1 = 2;
    }
    var_fv1 = arg3->z;
    if (var_fv1 < var_fv0) {
        var_v1 = 3;
    }
    return var_v1;
}

// Pilotwings 64 func_80206610
void func_TERR_0C50C(TerrUVTR* arg0, Vec3F* arg1, Vec3F* arg2, Vec3F* arg3, Vec3F* arg4, Vec3F* arg5) {
    s32 var_v0;
    s32 var_v1;
    f32 var_fv0;
    f32 var_fv1;

    var_fv0 = arg0->box.maxZ;
    var_fv1 = arg0->box.minZ;
    var_v0 = 0;
    var_v1 = 0;
    if (var_fv0 <= arg2->z) {
        var_v1++;
    } else if (arg2->z <= var_fv1) {
        var_v0++;
    }
    if (var_fv0 <= arg3->z) {
        var_v1++;
    } else if (arg3->z <= var_fv1) {
        var_v0++;
    }
    if (var_fv0 <= arg4->z) {
        var_v1++;
    } else if (arg4->z <= var_fv1) {
        var_v0++;
    }
    if (var_fv0 <= arg5->z) {
        var_v1++;
    } else if (arg5->z <= var_fv1) {
        var_v0++;
    }

    if (var_fv0 < arg1->z) {
        if (!((var_fv0 <= arg2->z) && (var_fv0 <= arg3->z) && (var_fv0 <= arg4->z) && (var_fv0 <= arg5->z)) && (var_v0 == 4)) {
            if (arg2->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg2);
            }
            if (arg3->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg3);
            }
            if (arg4->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg4);
            }
            if (arg5->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg5);
            }
        }
    } else if (arg1->z < var_fv1) {
        if (!((arg2->z <= var_fv1) && (arg3->z <= var_fv1) && (arg4->z <= var_fv1) && (arg5->z <= var_fv1)) && (var_v1 == 4)) {
            if (var_fv0 <= arg2->z) {
                func_TERR_0C998(arg1, var_fv0, arg2);
            }
            if (var_fv0 <= arg3->z) {
                func_TERR_0C998(arg1, var_fv0, arg3);
            }
            if (var_fv0 <= arg4->z) {
                func_TERR_0C998(arg1, var_fv0, arg4);
            }
            if (var_fv0 <= arg5->z) {
                func_TERR_0C998(arg1, var_fv0, arg5);
            }
        }
    } else if ((var_v1 == 0) || (var_v0 == 0)) {
        if (var_v1 == 4) {
            if (var_fv0 <= arg2->z) {
                func_TERR_0C998(arg1, var_fv0, arg2);
            }
            if (var_fv0 <= arg3->z) {
                func_TERR_0C998(arg1, var_fv0, arg3);
            }
            if (var_fv0 <= arg4->z) {
                func_TERR_0C998(arg1, var_fv0, arg4);
            }
            if (var_fv0 <= arg5->z) {
                func_TERR_0C998(arg1, var_fv0, arg5);
            }
        } else if (var_v0 == 4) {
            if (arg2->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg2);
            }
            if (arg3->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg3);
            }
            if (arg4->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg4);
            }
            if (arg5->z <= var_fv1) {
                func_TERR_0C998(arg1, var_fv1, arg5);
            }
        }
    }
}

// Pilotwings 64 func_80206A9C
void func_TERR_0C998(Vec3F* arg0, f32 arg1, Vec3F* arg2) {
    f32 temp_fv0;
    Vec3F sp18;

    sp18.x = arg2->x - arg0->x;
    sp18.y = arg2->y - arg0->y;
    sp18.z = arg2->z - arg0->z;
    D_TERR_B00008->normal(&sp18, &sp18);
    temp_fv0 = (arg1 - arg0->z) / sp18.z;
    arg2->x = arg0->x + (sp18.x * temp_fv0);
    arg2->y = arg0->y + (sp18.y * temp_fv0);
    arg2->z = arg0->z + (sp18.z * temp_fv0);
}

// Pilotwings 64 func_80206B58
void func_TERR_0CA64(Vec3F** arg0, u8* arg1) {
    Vec3F* sp104[5] = { NULL, NULL, NULL, NULL, NULL };
    Vec3F* temp_v0;
    Vec3F* var_s4;
    Vec3F spC0[5];
    Vec3F spB4;
    Vec3F spA8 = { 0 };
    s32 spA4;
    s32 var_s1;
    s32 var_fp;
    u8 sp9B;
    u8 temp_v1;
    f32 var_fs0;
    f32 temp_fv0;
    s32 sp7C[5];
    Vec3F* temp_v1_2;

    var_fp = 0;
    var_fs0 = 1000000.0f;
    temp_v1 = *arg1;
    // FAKE should chain assign all 5
    sp7C[0] = sp7C[1] = sp7C[2] = sp7C[3] = 0;
    sp7C[4] = 0;

    for (spA4 = 0; spA4 < temp_v1; spA4++) {
        var_s4 = arg0[spA4];
        if (var_s4->x < var_fs0) {
            var_fs0 = var_s4->x;
            var_fp = spA4;
        }
    }

    var_s4 = arg0[var_fp];
    sp104[0] = var_s4;
    spB4.x = 0.0f;
    spB4.y = 1.0f;
    spB4.z = 0.0f;

    sp9B = 1;
    for (spA4 = 1; spA4 < temp_v1; spA4++) {
        var_fs0 = 1000000.0f;

        for (var_s1 = 0; var_s1 < temp_v1; var_s1++) {
            if (sp7C[var_s1] != 0) {
                continue;
            }
            temp_v0 = arg0[var_s1];
            spA8.x = temp_v0->x - var_s4->x;
            spA8.y = temp_v0->y - var_s4->y;
            spA8.z = 0.0f;
            if (D_TERR_B00008->normal(&spC0[var_s1], &spA8) != 0) {
                temp_fv0 = D_TERR_B00008->dot2(&spB4, &spC0[var_s1]);
                if (temp_fv0 < var_fs0) {
                    var_fs0 = temp_fv0;
                    var_fp = var_s1;
                }
            }
        }

        temp_v1_2 = arg0[var_fp];
        if (temp_v1_2 == sp104[0]) {
            break;
        }

        var_s4 = sp104[spA4] = temp_v1_2;
        sp7C[var_fp] = 1;

        spB4.x = -spC0[var_fp].x;
        spB4.y = -spC0[var_fp].y;
        spB4.z = 0.0f;
        sp9B++;
    }

    for (spA4 = 0; spA4 < sp9B; spA4++) {
        arg0[spA4] = sp104[spA4];
    }

    *arg1 = sp9B;
}

s32 func_TERR_0CEA8(u8* buf, f32 x, f32 y, f32 z) {
    s16 idx;
    s16 h;
    s32 v;
    s32 visible;

    visible = FALSE;
    if (buf == NULL) {
        return TRUE;
    }
    idx = ((D_TERR_B0001C->atan2F(y / z, x / z) + 3.1415927f) * 57.29578f) / 5.625f;
    v = func_TERR_0CF98(buf, idx);
    h = z / 15.625f;
    if (h >= 32) {
        if (v == 31) {
            visible = TRUE;
        }
    } else {
        visible = v >= h;
    }
    return visible;
}

// read the 5-bit value number idx of a packed bit array
s32 func_TERR_0CF98(u8* buf, s32 idx) {
    s32 bit;
    s32 off;
    s32 left;
    s32 result;
    s32 m;

    bit = idx * 5;
    off = bit % 8;
    if (off >= 4) {
        left = 8 - off;
        m = 5 - left;
        result = ((&buf[0] + bit / 8)[0] & ((1 << left) - 1)) << m;
        result |= (&buf[0] + bit / 8)[1] >> (8 - m);
    } else {
        result = ((&buf[0] + bit / 8)[0] & ((1 << (8 - off)) - 1)) >> ((8 - off) - 5);
    }
    return result;
}

void func_TERR_0D050(void) {
    D_TERR_B0048C = D_TERR_B00030->create(0x50);
    D_TERR_B00488 = D_TERR_B00030->create(0x55);
    D_TERR_B00494 = D_TERR_B00030->create(0x6E);
    D_TERR_B00490 = D_TERR_B00030->create(0x73);
    D_TERR_B00030->set(D_TERR_B0048C, 1, 1);
    D_TERR_B00030->set(D_TERR_B00494, 1, 1);
}

void func_TERR_0D128(s32 chan, s32 transparent, f32 x, f32 y, void (*fn)(s32, void*), void* arg, f32 dist) {
    TerrUVTR* uvtr;
    s32 terraId;
    s32 tileIdx;
    s32 ix;
    s32 iy;
    s32 near;
    s32 bucket;

    terraId = func_TERR_00774(chan);
    if (terraId != 0xFFFF) {
        uvtr = uvFtGetData('UVTR', terraId);
    } else {
        uvtr = NULL;
    }
    if (uvtr != NULL) {
        if (x < uvtr->box.minX || uvtr->box.maxX <= x || y < uvtr->box.minY || uvtr->box.maxY <= y) {
            tileIdx = 0xFFFF;
        } else {
            ix = (s32)(x - uvtr->box.minX) / (s32)uvtr->tileW;
            iy = (s32)(y - uvtr->box.minY) / (s32)uvtr->tileH;
            tileIdx = uvtr->countX * iy + ix;
        }
    } else {
        tileIdx = 0xFFFF;
    }
    if (tileIdx == 0xFFFF) {
        near = D_TERR_D00000 < dist;
    } else {
        near = (D_TERR_D00000 != -1.0f) ? D_TERR_B00060[tileIdx] : FALSE;
    }
    if (near) {
        if (transparent) {
            bucket = D_TERR_B00488;
        } else {
            bucket = D_TERR_B0048C;
        }
    } else if (transparent) {
        bucket = D_TERR_B00490;
    } else {
        bucket = D_TERR_B00494;
    }
    D_TERR_B00030->add(bucket, fn, arg, dist);
}



// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TerrInterface*);
} D_TERR_D02028 = { 0xBC, 0, func_TERR_00000 };

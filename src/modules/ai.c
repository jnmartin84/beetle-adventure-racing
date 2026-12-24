// ai.o: computer-driven opponents: racing-line following, avoidance and passing of the other cars,
// the per-car dynamics set-up and the debug tuning panel (aimd)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// a caller's handle on a voice slot (snd.o)
typedef struct {
    /* 0x00 */ f32 stamp;
    /* 0x04 */ u8 slot;
} SoundHandle; // size = 0x8

// a point of the centre line: segment number and point index within it, passed by value
typedef struct {
    s16 seg;
    s16 idx;
} TrackId;

typedef struct {
    /* 0x00 */ TrackId id;
    /* 0x04 */ f32 dist; // distance along the track
    /* 0x08 */ f32 lat;  // lateral offset, -1 to 1 across the width
    /* 0x0C */ u16 frac; // fraction of the point's length, 0 to 65535
} TrackPos; // size = 0x10

typedef struct {
    /* 0x00 */ Vec3F up;
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ Vec3F fwd;
    /* 0x24 */ Vec3F side;
    /* 0x30 */ f32 len;
    /* 0x34 */ f32 width;
} TrackPoint; // size = 0x38

struct AiCar;

struct Car;

typedef struct {
    /* 0x00 */ struct Car *car;
    /* 0x04 */ u8 pad4[0x1D - 0x4];
    /* 0x1D */ u8 unk1D;
} CarOwner;

// a car, fields used here
typedef struct Car {
    /* 0x000 */ CarOwner *owner;
    /* 0x004 */ u8 pad4[0xC - 0x4];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ u8 pad10[0x100 - 0x10];
    /* 0x100 */ TrackPos tpos;
    /* 0x110 */ u8 pad110[0x240 - 0x110];
    /* 0x240 */ u8 unk240;
    /* 0x241 */ u8 pad241[0x244 - 0x241];
    /* 0x244 */ u8 unk244;
    /* 0x245 */ u8 unk245;
    /* 0x246 */ u8 pad246[0x328 - 0x246];
    /* 0x328 */ Vec3F unk328;
    /* 0x334 */ u8 pad334[0x348 - 0x334];
    /* 0x348 */ Vec3F worldPos;
    /* 0x354 */ u8 pad354[0x398 - 0x354];
    /* 0x398 */ f32 *unk398;
    /* 0x39C */ u8 pad39C[0x3A8 - 0x39C];
    /* 0x3A8 */ f32 unk3A8;
    /* 0x3AC */ Vec3F unk3AC;
    /* 0x3B8 */ Vec3F unk3B8;
    /* 0x3C4 */ u8 pad3C4[0x3D0 - 0x3C4];
    /* 0x3D0 */ f32 unk3D0;
    /* 0x3D4 */ f32 unk3D4;
    /* 0x3D8 */ f32 unk3D8;
    /* 0x3DC */ Vec3F unk3DC;
    /* 0x3E8 */ f32 unk3E8;
    /* 0x3EC */ u8 pad3EC[0x3F2 - 0x3EC];
    /* 0x3F2 */ s16 unk3F2;
    /* 0x3F4 */ s16 unk3F4;
    /* 0x3F6 */ u8 pad3F6[0x404 - 0x3F6];
    /* 0x404 */ s32 unk404;
    /* 0x408 */ s32 unk408;
} Car;

// one entry of the running order, sorted by distance along the track from the head
// (D_aimd_B00E80, last place) to the tail (D_aimd_B00E84, the leader); tdata.o and the minimap
// walk it from the leader through `prev` (slot 0x48)
typedef struct AiNode {
    /* 0x00 */ f32 speed;
    /* 0x04 */ TrackPos *pos;
    /* 0x08 */ struct AiCar *ai;
    /* 0x0C */ struct AiNode *prev;
    /* 0x10 */ struct AiNode *next;
    /* 0x14 */ Car *car;
    /* 0x18 */ f32 unk18;
} AiNode; // size = 0x1C

// one row of the standings table filled by func_aimd_0617C
typedef struct {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s16 unk8;
    /* 0x0C */ s32 unkC;
} AiRank; // size = 0x10

// a collision probe segment of the car's intersection shape (uvisect_rom.o)
typedef struct {
    /* 0x00 */ Vec3F p;
    /* 0x0C */ Vec3F d;
    /* 0x18 */ s32 flag;
} AiSeg; // size = 0x1C

// a computer-driven car
typedef struct AiCar {
    /* 0x000 */ Mtx4F mtx;
    /* 0x040 */ Mtx4F prev;
    /* 0x080 */ f32 unk80;
    /* 0x084 */ f32 unk84;
    /* 0x088 */ f32 unk88;
    /* 0x08C */ f32 unk8C;
    /* 0x090 */ f32 unk90;
    /* 0x094 */ f32 unk94;
    /* 0x098 */ f32 unk98;
    /* 0x09C */ s32 dobj;
    /* 0x0A0 */ f32 unkA0;
    /* 0x0A4 */ f32 unkA4;
    /* 0x0A8 */ s16 index;
    /* 0x0AA */ s16 unkAA;
    /* 0x0AC */ u8 padAC[0xB0 - 0xAC];
    /* 0x0B0 */ f32 unkB0;
    /* 0x0B4 */ s16 active;
    /* 0x0B6 */ s16 unkB6;
    /* 0x0B8 */ s16 unkB8;
    /* 0x0BA */ s16 unkBA;
    /* 0x0BC */ s16 unkBC;
    /* 0x0BE */ s16 unkBE;
    /* 0x0C0 */ s16 unkC0;
    /* 0x0C2 */ u8 unkC2;
    /* 0x0C3 */ u8 unkC3;
    /* 0x0C4 */ u8 unkC4;
    /* 0x0C5 */ u8 unkC5;
    /* 0x0C6 */ u8 unkC6;
    /* 0x0C7 */ u8 padC7;
    /* 0x0C8 */ TrackPos tpos;
    /* 0x0D8 */ f32 unkD8;
    /* 0x0DC */ f32 unkDC;
    /* 0x0E0 */ f32 unkE0;
    /* 0x0E4 */ f32 unkE4;
    /* 0x0E8 */ Vec3F unkE8;
    /* 0x0F4 */ Vec3F unkF4;
    /* 0x100 */ Vec3F vel;
    /* 0x10C */ Vec3F unk10C;
    /* 0x118 */ Vec3F unk118;
    /* 0x124 */ Vec3F unk124;
    /* 0x130 */ Vec3F unk130;
    /* 0x13C */ Vec3F target;
    /* 0x148 */ f32 unk148;
    /* 0x14C */ f32 unk14C;
    /* 0x150 */ f32 unk150; // steering
    /* 0x154 */ f32 unk154[4];
    /* 0x164 */ f32 unk164;
    /* 0x168 */ AiSeg seg[4];
    /* 0x1D8 */ void *veh;
    /* 0x1DC */ Car *car;
    /* 0x1E0 */ AiNode *node;
    /* 0x1E4 */ f32 *weights;
} AiCar; // size = 0x1E8

// an entry of the driver table: personality weights of one opponent
typedef struct {
    /* 0x00 */ f32 speed;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 weights[4];
} AiDriver; // size = 0x24

// a tuning record: per track and difficulty (D_aimd_D00388) and per opponent count (D_aimd_D002E8)
typedef struct {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
} AiTune; // size = 0x14

typedef struct {
    f32 x;
    f32 y;
} GraphPoint;

// a piecewise-linear curve (uvgrph_rom.o)
typedef struct {
    s32 count;
    GraphPoint pts[20];
} Graph; // size = 0xA4

// the module's interface table (tag 'aimd', held in D_80025CAC)
typedef struct {
    void (*unk00)();
    void (*unk04)();
    void (*unk08)();
    void (*unk0C)();
    void (*unk10)();
    void (*unk14)();
    void (*unk18)();
    void (*unk1C)();
    void (*unk20)();
    void (*unk24)();
    void (*unk28)();
    void (*unk2C)();
    void (*unk30)();
    void (*unk34)();
    void (*unk38)();
    void (*unk3C)();
    void (*unk40)();
    void (*unk44)();
    void (*unk48)();
    void (*unk4C)();
    void (*unk50)();
    void (*unk54)();
} AiInterface; // size = 0x58

// a factor for a behaviour, weighting a steering target (0 racing line, 1 avoiding, 2 passing,
// 3 blocking)
typedef f32 (*AiBehaviour)(AiNode *node, AiNode *other, f32 speed, f32 lat, f32 unused, f32 *weight);

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 id, s32 model);
    void *unk18;
    void (*unk1C)(s32 id, s32 kind, void *callback, void *arg, s32);
    void *unk20;
    void (*unk24)(s32 id, s32 part, Mtx4F *src);
    void *unk28;
    void (*unk2C)(s32 id, s32 state);
    void (*unk30)(s32 id, s32 flags);
    s32 (*unk34)(s32 id);
    void (*unk38)(s32 id, s32 flags);
    s32 (*unk3C)(void);
    void *unk40[(0x54 - 0x40) / 4];
    s32 (*unk54)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 **ids, f32 **dists, Vec3F **dirs);
} DobjInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(TrackPos *pos, f32 dist, Vec3F *p);
    TrackId (*unk0C)(TrackPos *pos, Vec3F *p, Vec3F *up);
    void (*unk10)(TrackPos *pos);
    void *unk14[(0x34 - 0x14) / 4];
    TrackPoint *(*unk34)(TrackPos *pos, Mtx4F *m);
    void *unk38[(0x48 - 0x38) / 4];
    f32 (*unk48)(TrackId id);
    void *unk4C[(0x54 - 0x4C) / 4];
    TrackId (*unk54)(TrackId id);
    void *unk58;
    TrackPoint *(*unk5C)(TrackId id);
} TdtaInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00;
    void (*set)(Vec3F *v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    f32 (*length)(Vec3F *v);
    f32 (*unk10)(Vec3F *v);
    void *unk14;
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *vd, Vec3F *va);
    f32 (*scalarProj)(Vec3F *a, Vec3F *b);
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*add)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk2C;
    void (*addScaled)(Vec3F *vd, Vec3F *va, f32 s, Vec3F *vb);
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*scale)(Vec3F *vd, Vec3F *va, f32 s);
} FvecInterface;

// a player record of plyr.o (only the fields ai.o touches)
typedef struct {
    /* 0x000 */ u8 pad0[0x6FA];
    /* 0x6FA */ u16 unk6FA;
    /* 0x6FC */ u8 pad6FC[0x70C - 0x6FC];
    /* 0x70C */ u16 unk70C;
} AiPlayer;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00[0x18 / 4];
    AiPlayer **(*unk18)(s32 idx);
    s32 (*unk1C)(s32 obj);
} PlyrInterface;

// a contact record returned by the dynamics interface (only the field ai.o touches)
typedef struct {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ s32 unkC;
} DynContact;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00;
    Car *(*unk04)(s32 arg0, s32 dobj, s32 arg2);
    void (*unk08)(void *car);
    void (*unk0C)(void *car);
    void (*unk10)(void *car);
    void (*unk14)(void *car, s32 prop, ...);
    void (*unk18)(void *car, Vec3F *pos);
    void (*unk1C)(Car *car, s32 skid);
    void *unk20[(0x38 - 0x20) / 4];
    s32 (*unk38)(s32 id, struct AiNode *node);
    void *unk3C[(0x48 - 0x3C) / 4];
    void (*unk48)(s32 piece, Car *car);
} CaraInterface;

// interface table of piece.o (piec)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 obj, s32 model, Vec3F *pos, f32 a, f32 b, s32 c);
} PiecInterface;

// interface table of smack.o (smak)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 surf, Vec3F *v, s32 arg2);
    s32 (*unk10)(s32 id);
    s32 (*unk14)(s32 id);
} SmakInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x94 / 4];
    s32 (*unk94)(s32 scene, f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 **ids, f32 **dists, Vec3F **dirs);
} TerrInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s32 kind, f32 vol);
    void (*unk20)(SoundHandle *h, s32 kind, struct AiCar *ai, f32 vol);
    void (*unk24)(SoundHandle *h, struct AiCar *ai, f32 vol);
    void (*unk28)(SoundHandle *h);
    f32 (*unk2C)(s32 arg0, struct AiCar *ai, Vec3F *v, f32 s);
} CaudInterface;

// interface table of uvemitter_rom.o (emit)
typedef struct {
    void *unk00[0x50 / 4];
    void (*unk50)(u8 id, s32 a, s32 b, s32 c);
} EmitInterface;

typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ s32 unk28; // opponents
    /* 0x002C */ f32 unk2C; // player lead
    /* 0x0030 */ u8 pad30[0x38 - 0x30];
    /* 0x0038 */ s32 unk38;
    /* 0x003C */ u8 pad3C[0x44 - 0x3C];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x80 - 0x48];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x90 - 0x84];
    /* 0x0090 */ s32 unk90; // dynamics group
    /* 0x0094 */ u8 pad94[0xE4 - 0x94];
    /* 0x00E4 */ f32 unkE4; // race time
    /* 0x00E8 */ f32 unkE8; // leader's distance
    /* 0x00EC */ f32 unkEC; // finish distance
    /* 0x00F0 */ u8 padF0[0x180 - 0xF0];
    /* 0x0180 */ s32 unk180; // difficulty
    /* 0x0184 */ u8 pad184[0x6F74 - 0x184];
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6FA7 - 0x6F78];
    /* 0x6FA7 */ u8 unk6FA7;
} GameState;

// a camera, fields used here (cam.o)
typedef struct {
    /* 0x000 */ u8 pad0[0x1B8];
    /* 0x1B8 */ Vec3F unk1B8; // view direction
    /* 0x1C4 */ u8 pad1C4[0x1D8 - 0x1C4];
    /* 0x1D8 */ Vec3F unk1D8; // position
} Camera;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0x20 / 4];
    void (*unk20)(Camera *cam, s32 prop, ...);
} CammInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void (*unk10)(Mtx4F *dst, Mtx4F *src);
    void *unk14[(0x1C - 0x14) / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[(0x28 - 0x20) / 4];
    void (*unk28)(Mtx4F *m, f32 angle, char axis);
    void (*unk2C)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk30[(0x38 - 0x30) / 4];
    void (*invert)(Mtx4F *dst, Mtx4F *src);
    void *unk3C;
    void (*unk40)(Mtx4F *dst, Mtx4F *src);
    void *unk44;
    void (*xform)(Mtx4F *m, Vec3F *src, Vec3F *dst);
    void *unk4C[(0x60 - 0x4C) / 4];
    void (*unk60)(Mtx4F *m, f32 x, f32 y, f32 z, f32 w);
    void *unk64[(0xB0 - 0x64) / 4];
    void (*unkB0)(Mtx4F *m, Vec3F *a, Vec3F *b);
    void *unkB4[(0xBC - 0xB4) / 4];
    void (*unkBC)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
} FmtxInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0x3C / 4];
    void *(*unk3C)(void);
    void *unk40;
    void (*unk44)(void *veh);
    void (*unk48)(void *veh, s32 which, f32 value);
    f32 (*unk4C)(void *veh, s32 which);
    void (*unk50)(void *veh, s32 which, Vec3F v);
    void *unk54;
    void (*unk58)(void *veh, s32 which, Vec3F *out);
    void (*unk5C)(void *veh, s32 which, Mtx4F *m);
    void *unk60;
    void (*unk64)(void *veh, s32 which, Mtx4F *out);
    void *unk68[(0x70 - 0x68) / 4];
    void (*unk70)(void *veh, s32 grp);
    void *unk74;
    void (*unk78)(void *veh, s32 grp);
    void *unk7C[(0x88 - 0x7C) / 4];
    DynContact **(*unk88)(void *veh, s32 which);
    s32 (*unk8C)(void *veh);
    void (*unk90)(void *veh, s32 dobj);
    void *unk94[(0xA0 - 0x94) / 4];
    void (*unkA0)(void *veh, s32 kind, void *callback, void *arg);
    void *unkA4[(0xB0 - 0xA4) / 4];
    void (*unkB0)(void *veh, Vec3F *v, f32 a, f32 b);
    void *unkB4[(0xEC - 0xB4) / 4];
    s32 (*unkEC)(void);
    void *unkF0;
    void (*unkF4)(s32 grp);
    void *unkF8;
    void (*unkFC)(s32 grp, s32 which, f32 value);
    void *unk100;
    void (*unk104)(s32 grp, s32 obj);
    void *unk108[(0x110 - 0x108) / 4];
    void (*unk110)(s32 grp, s32 kind, void *callback, void *arg);
} UdynInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void *unk08;
    void (*unk0C)(s32 obj, s32 which, f32 value);
    void *unk10[(0x2C - 0x10) / 4];
    void (*unk2C)(s32 obj, s32 shape);
    void *unk30[(0x88 - 0x30) / 4];
    void (*unk88)(s32 obj, u8 flags);
    void *unk8C[(0xC8 - 0x8C) / 4];
    s32 (*unkC8)(void);
    void *unkCC[(0xD8 - 0xCC) / 4];
    void (*unkD8)(s32 shape, AiSeg *seg, s32 mode);
} IsctInterface;

// a starting-grid slot of the track's scene (scene.o)
typedef struct {
    /* 0x00 */ f32 lat;
    /* 0x04 */ f32 dist;
    /* 0x08 */ u8 pad8[0x10 - 0x8];
} AiGrid; // size = 0x10

typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ s8 unk8;
    /* 0x09 */ u8 pad9[0x24 - 0x9];
    /* 0x24 */ AiGrid *unk24;
} SceneInfo;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneInfo *unk2C;
} ScenInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00[0x38 / 4];
    s32 (*unk38)(Vec3F *d, Vec3F *v, f32 a, f32 b);
    void *unk3C[(0x50 - 0x3C) / 4];
    f32 (*unk50)(f32 speed, s32 arg1);
} MotnInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*unkC)(f32 target, f32 cur, f32 rate);
    void *unk10[(0x18 - 0x10) / 4];
    void (*unk18)(Vec3F *dir, Mtx4F *m);
    void (*unk1C)(Vec3F v, f32 *rho, f32 *theta, f32 *phi);
    void *unk20[(0x64 - 0x20) / 4];
    f32 (*unk64)(f32 rad);
    f32 (*unk68)(f32 y, f32 x);
    void *unk6C[(0x114 - 0x6C) / 4];
    f32 (*unk114)(f32 x);
} MiscInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*unk4)(Graph *g, f32 x);
} GrphInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00;
    void (*unk04)(SoundHandle *h, s32 sound, s32 arg2, f32 vol, f32 pitch, f32 pan, Mtx4F *m);
    void (*unk08)(SoundHandle *h, s32 sound, s32 arg2, f32 vol, f32 pitch);
    void *unk0C[(0x48 - 0xC) / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x64 - 0x4C) / 4];
    s32 (*unk64)(SoundHandle *h, s32 sound, s32 arg2, f32 vol, f32 a, f32 b, Vec3F *pos);
    void *unk68[(0xCC - 0x68) / 4];
    void (*unkCC)(SoundHandle *h);
} SndmInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*unk14)(Camera **cams);
} ScrnInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
} GmgrInterface;

extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern SmakInterface *D_80025CA4; // smack.o
extern PiecInterface *D_80025CA8; // piece.o
extern UdynInterface *D_80025C54; // uvdyn_rom.o
extern GrphInterface *D_80025C68; // uvgrph_rom.o
extern IsctInterface *D_80025C6C; // uvisect_rom.o
// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32 x);
    f32 (*unk08)(f32 x);
    f32 (*unk0C)(f32 x);
} MathInterface;

extern MathInterface *D_80025C2C; // uvmath_rom.o
extern SndmInterface *D_80025C78; // snd.o
extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern CaudInterface *D_80025CC4; // caraudio.o
extern TdtaInterface *D_80025CB0; // tdata.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern GameState D_80025CF0;

// IDO lays .bss out by symbol number modulo 256 (lower number first within a bucket).
// func_aimd_057C0's static D_aimd_B00010 is numbered where that function declares it and must land
// in D_aimd_B00008's bucket (number 5 here); the dead references in func_aimd_021D8 number symbols
// early to put it there (MEASURED: 261 with five of them; eight since func_aimd_02C2C became C,
// ten since func_aimd_02858 did and fifteen since func_aimd_02028 did and the module became
// entirely C, MEASURED by the static's .bss offset). Turning an assembly function above
// func_aimd_057C0 into C changed that number (asm-processor's placeholder consumes a different
// count of symbol numbers), so the count of dead references moved with it; the module now has no
// assembly left.
static SoundHandle D_aimd_B00000;
static SoundHandle D_aimd_B00008;
static SoundHandle D_aimd_B00018;
static AiTune *D_aimd_B00020;
static AiTune *D_aimd_B00024;
static s32 D_aimd_B00028;
static AiGrid *D_aimd_B0002C;
static f32 D_aimd_B00030;
static AiNode *D_aimd_B00034;
static s32 D_aimd_B00038;
static s32 D_aimd_B0003C;
static s32 D_aimd_B00040;
static AiCar D_aimd_B00048[7];
static AiNode D_aimd_B00DA0[8];
static AiNode *D_aimd_B00E80;
static AiNode *D_aimd_B00E84;
static s32 D_aimd_B00E88;
static s32 D_aimd_B00E8C;
static s32 D_aimd_B00E90;
static PlyrInterface *D_aimd_B00E94;
static CaraInterface *D_aimd_B00E98;
static MotnInterface *D_aimd_B00E9C;
static s32 D_aimd_B00EA0;
static f32 D_aimd_B00EA8[4];
static s32 D_aimd_B00EB8;
static s32 D_aimd_B00EBC;
static s32 D_aimd_B00EC0;
static s32 D_aimd_B00EC4;
static s32 D_aimd_B00EC8;
static s32 D_aimd_B00ECC;
static SoundHandle D_aimd_B00ED0[2];

Graph D_aimd_D00000 = {
    20,
    {
        { -22.352f, 40.387276f }, { -16.469894f, 40.264385f },
        { -10.58779f, 40.505634f }, { -4.705685f, 40.49262f },
        { 0.0f, 20.570482f }, { 4.058525f, 10.270964f },
        { 12.94063f, 10.245668f }, { 18.822737f, 14.136098f },
        { 24.70484f, 11.636056f }, { 30.586943f, 8.371076f },
        { 36.469048f, 6.321387f }, { 42.35116f, 4.774912f },
        { 48.23326f, 3.206932f }, { 54.115364f, 2.378458f },
        { 59.997475f, 1.007414f }, { 65.87958f, 0.027888f },
        { 71.76168f, 0.019173f }, { 77.64378f, 0.009708f },
        { 83.52589f, 0.005268f }, { 89.408f, 0.0f },
    },
};
Graph D_aimd_D000A4 = {
    20,
    {
        { -22.352f, 9.164937f }, { -16.469894f, 9.182302f },
        { -10.58779f, 9.030561f }, { -4.705685f, 8.18293f },
        { 0.0f, 15.037074f }, { 7.058525f, 15.409247f },
        { 12.94063f, 15.984124f }, { 18.822737f, 16.125975f },
        { 24.70484f, 16.303007f }, { 30.586943f, 16.526913f },
        { 36.469048f, 16.80058f }, { 42.35116f, 17.152822f },
        { 48.23326f, 17.532312f }, { 54.115364f, 17.941814f },
        { 59.997475f, 18.268452f }, { 65.87958f, 16.877884f },
        { 71.76168f, 11.826061f }, { 77.64378f, 5.789191f },
        { 83.52589f, 2.521836f }, { 89.408f, 2.5f },
    },
};
Graph D_aimd_D00148 = {
    20,
    {
        { -22.352f, 130.1753f }, { -16.469894f, 150.75377f },
        { -10.58779f, 219.38159f }, { -4.705685f, 208.25227f },
        { 0.0f, 400.6718f }, { 7.058525f, 200.04189f },
        { 12.94063f, 170.4422f }, { 18.822737f, 44.27818f },
        { 24.70484f, 22.73605f }, { 30.586943f, 15.25222f },
        { 36.469048f, 10.741713f }, { 42.35116f, 8.774346f },
        { 48.23326f, 6.63919f }, { 54.115364f, 4.819297f },
        { 59.997475f, 4.444159f }, { 65.87958f, 3.795348f },
        { 71.76168f, 3.080275f }, { 77.64378f, 2.4f },
        { 83.52589f, 2.0f }, { 89.408f, 1.4f },
    },
};
AiDriver D_aimd_D001EC[7] = {
    { 1.0f, 1.0f, 1.0f, 1.15f, 1.0f, { 1.0f, 0.3f, 1.0f, 0.5f } },
    { 1.0f, 1.2f, 1.9f, 1.0f, 0.9f, { 0.5f, 5.0f, 1.0f, 0.0f } },
    { 1.05f, 1.0f, 1.2f, 1.05f, 1.1f, { 1.0f, 1.0f, 1.0f, 0.7f } },
    { 1.1f, 1.2f, 1.2f, 0.95f, 1.05f, { 1.0f, 1.0f, 1.0f, 1.0f } },
    { 0.9f, 1.2f, 2.0f, 1.05f, 0.95f, { 1.0f, 1.0f, 1.0f, 1.0f } },
    { 1.1f, 1.1f, 1.7f, 0.9f, 1.1f, { 1.0f, 0.5f, 1.0f, 0.0f } },
    { 1.0f, 1.2f, 1.6f, 1.1f, 0.9f, { 1.0f, 0.0f, 1.0f, 0.0f } },
};
AiTune D_aimd_D002E8[8] = {
    { 1.05f, 1.05f, 1.05f, 1.0f, 1.0f },
    { 1.03f, 1.03f, 1.03f, 1.0f, 1.0f },
    { 1.01f, 1.01f, 1.01f, 1.0f, 1.0f },
    { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 0.98f, 0.98f, 0.98f, 1.0f },
    { 1.0f, 0.97f, 0.97f, 0.97f, 1.0f },
    { 1.0f, 0.95f, 0.95f, 0.95f, 1.0f },
    { 1.0f, 0.9f, 0.9f, 0.9f, 1.0f },
};


AiTune D_aimd_D00388[6][4] = {
    {
        { 1.0f, 1.0f, 1.0f, 0.95f, 0.8f },
        { 1.0f, 1.15f, 1.15f, 1.05f, 0.9f },
        { 1.0f, 1.35f, 1.25f, 1.35f, 0.95f },
        { 1.0f, 1.4f, 1.4f, 1.4f, 1.0f },
    },
    {
        { 1.0f, 1.05f, 1.05f, 0.95f, 0.8f },
        { 1.0f, 1.15f, 1.15f, 1.1f, 0.9f },
        { 1.0f, 1.25f, 1.25f, 1.3f, 0.95f },
        { 1.0f, 1.35f, 1.4f, 1.35f, 1.0f },
    },
    {
        { 1.0f, 1.0f, 1.0f, 1.0f, 0.8f },
        { 1.0f, 1.1f, 1.1f, 1.1f, 0.9f },
        { 1.0f, 1.2f, 1.2f, 1.2f, 0.95f },
        { 1.0f, 1.35f, 1.35f, 1.35f, 1.0f },
    },
    {
        { 1.0f, 1.15f, 1.15f, 1.05f, 0.8f },
        { 1.0f, 1.15f, 1.15f, 1.1f, 0.9f },
        { 1.0f, 1.3f, 1.25f, 1.25f, 0.95f },
        { 1.0f, 1.4f, 1.4f, 1.3f, 1.0f },
    },
    {
        { 1.0f, 1.2f, 1.2f, 1.1f, 0.8f },
        { 1.0f, 1.15f, 1.15f, 1.1f, 0.9f },
        { 1.0f, 1.3f, 1.2f, 1.25f, 0.95f },
        { 1.0f, 1.4f, 1.4f, 1.35f, 1.0f },
    },
    {
        { 1.0f, 1.2f, 1.2f, 1.1f, 0.8f },
        { 1.0f, 1.1f, 1.1f, 1.05f, 0.9f },
        { 1.0f, 1.2f, 1.2f, 1.2f, 0.95f },
        { 1.0f, 1.25f, 1.25f, 1.2f, 1.0f },
    },
};
f32 D_aimd_D00568 = 3.0f;
f32 D_aimd_D0056C = 0.8f;
f32 D_aimd_D00570[2] = { 0.3f, 0.5f };
f32 D_aimd_D00578 = 4.0f;
f32 D_aimd_D0057C = 50.0f;
f32 D_aimd_D00580 = 150.0f;
f32 D_aimd_D00584 = 40.0f;
f32 D_aimd_D00588 = 30.0f;
f32 D_aimd_D0058C = 30.0f;
f32 D_aimd_D00590 = 0.6f;

f32 D_aimd_D00594 = 10.0f;
f32 D_aimd_D00598 = 20.0f;
f32 D_aimd_D0059C = 0.2f;
f32 D_aimd_D005A0 = 0.9f;
AiCar *D_aimd_D005A4 = NULL;
f32 D_aimd_D005A8 = 0.3f;
f32 D_aimd_D005AC = 95.0f;
f32 D_aimd_D005B0 = 0.0f;
f32 D_aimd_D005B4 = 0.6f;
f32 D_aimd_D005B8 = 70.0f;
f32 D_aimd_D005BC = 30.0f;

// the debug panel's selected car (-1: none) and the names of the behaviour weights
struct {
    s32 sel;
    char *names[4];
} D_aimd_D005C0 = { -1, { "raceline", "avoiding", "passing", "blocking" } };
f32 D_aimd_D005D4 = 1.0f;
f32 D_aimd_D005D8 = 0.96f;
f32 D_aimd_D005DC = 45.0f;
f32 D_aimd_D005E0 = 245.0f;
f32 D_aimd_D005E4 = 45.0f;


#define ABS_DIFF(a, b) ((a) > (b) ? (a) - (b) : -((a) - (b)))
#define FABS(x) ((x) > 0.0f ? (x) : -(x))
#define SQ(x) ((x) * (x))

void func_aimd_00000(Mtx4F *m);
void func_aimd_0019C(AiCar *ai);
void func_aimd_0089C(AiCar *ai);
void func_aimd_00A24(void *veh, AiCar *ai);
void func_aimd_00BBC(AiInterface *iface);
void func_aimd_00E38(void);
void func_aimd_00E40(Mtx4F *m, Vec3F *up);
void func_aimd_00F18(Mtx4F *m, Vec3F *dir);
void func_aimd_00FF0(Vec3F *out, f32 lead, f32 speed);
void func_aimd_0179C(void);
void func_aimd_017A4(AiCar *ai);
void func_aimd_019EC(AiCar *ai);
void func_aimd_01C84(AiCar *ai);
void func_aimd_01EF0(AiBehaviour fn, s32 idx, AiNode *node, AiNode *other, f32 speed, f32 lat, f32 c, f32 *sum,
                     f32 *wsum);
// func_aimd_02028 takes the speed and the lateral position as one structure passed by value (the
// same registers $a2 and $a3 as two floats): see the comment above its definition
typedef struct {
    f32 speed;
    f32 lat;
} AiSteer;
f32 func_aimd_02028(AiNode *node, AiNode *other, AiSteer in, f32 unused, f32 *weight);
void func_aimd_021D8(void);
f32 func_aimd_021E0(AiNode *node, AiNode *other, f32 speed, f32 lat, f32 unused, f32 *weight);
s32 func_aimd_022A4(Vec3F *out, AiNode *node, f32 look, AiNode *prev, AiNode *next);
void func_aimd_02858(AiCar *ai);
void func_aimd_02974(AiCar *ai);
s32 func_aimd_02A10(AiCar *ai);
s32 func_aimd_02AE0(AiCar *ai);
void func_aimd_02C2C(AiCar *ai);
void func_aimd_02E4C(AiCar *ai);
void func_aimd_030BC(AiCar *ai);
void func_aimd_03288(AiCar *ai);
void func_aimd_03448(AiCar *ai);
void func_aimd_037B4(AiCar *ai);
void func_aimd_03994(AiCar *ai);
void func_aimd_03C80(void);
void func_aimd_03F44(void);
void func_aimd_03F4C(s32 arg0);
void func_aimd_03F54(Car *player, Camera *cam);
s32 func_aimd_04064(s32 accel, s32 brake, s32 reverse, f32 steer);
void func_aimd_04150(f32 *speed, f32 *arg1);
void func_aimd_04194(AiCar *ai, AiCar *other, f32 impact);
void func_aimd_0428C(AiCar *ai);
void func_aimd_042A4(void);
s32 func_aimd_044F0(AiCar *ai);
s32 func_aimd_0462C(AiCar *a, AiCar *b);
s32 func_aimd_048BC(AiCar *a, AiCar *b);
void func_aimd_04904(void);
void func_aimd_0490C(AiCar *a, AiCar *b);
void func_aimd_04DE8(void);
void func_aimd_04DF0(s16 *contact, s32 arg1);
void func_aimd_04E10(s32 arg0, AiCar *ai);
void func_aimd_051A4(void);
void func_aimd_05324(void);
void func_aimd_053A8(AiCar *ai);
void func_aimd_05754(AiCar *ai);
void func_aimd_057C0(s32 arg0);
AiNode *func_aimd_05AC4(f32 speed, TrackPos *pos, Car *car);
void func_aimd_05B4C(AiNode *node, f32 speed, TrackPos *pos);
void func_aimd_05C8C(AiNode *node);
void func_aimd_05D18(AiNode *node, AiNode *prev, AiNode *next);
void func_aimd_05D50(s32 id);
s32 func_aimd_05E88(s32 dobj);
void func_aimd_05EF4(void);
s32 func_aimd_06120(AiNode *node);
s32 func_aimd_0617C(AiRank *out);
s32 func_aimd_063B4(void);
void func_aimd_06400(AiCar *ai);
void func_aimd_068A8(AiCar *ai);
void func_aimd_069CC(AiCar *ai);
void func_aimd_06D84(AiCar *ai);
void func_aimd_07054(AiCar *ai);
AiNode *func_aimd_07564(void);
void func_aimd_07570(s32 arg0);
s32 func_aimd_0757C(AiNode *node);
f32 func_aimd_075B8(AiCar *ai, f32 speed);
void func_aimd_07718(s32 arg0);
s32 func_aimd_07724(u16 i);

void func_aimd_00000(Mtx4F *m) {
    s32 i;
    Mtx4F c;
    f32 d;

    for (i = 0; i < 3; i++) {
        if (ABS_DIFF(D_80025C04->length((Vec3F *)m->m[i]), 1.0f) > 0.0001f) {
            *(s32 *)0 = 0;
        }
    }
    D_80025C04->cross((Vec3F *)c.m[0], (Vec3F *)m->m[1], (Vec3F *)m->m[2]);
    D_80025C04->cross((Vec3F *)c.m[2], (Vec3F *)m->m[0], (Vec3F *)m->m[1]);
    D_80025C04->cross((Vec3F *)c.m[1], (Vec3F *)m->m[2], (Vec3F *)m->m[0]);
    for (i = 0; i < 3; i++) {
        d = D_80025C04->dot((Vec3F *)c.m[i], (Vec3F *)m->m[i]);
        if (ABS_DIFF(d, 1.0f) > 0.0001f) {
            *(s32 *)0 = 0;
        }
    }
}

void func_aimd_0019C(AiCar *ai) {
    s32 obj;
    s32 shape;
    void *veh;
    s32 grp;
    Vec3F damp;
    Vec3F inertia;
    Vec3F zero = { 0.0f, 0.0f, 0.0f };
    Vec3F front = { 0.98f, 1.825f, 0.35f };
    Vec3F rear = { 0.98f, -1.931f, 0.35f };

    obj = D_80025C6C->unk04();
    shape = D_80025C6C->unkC8();
    D_80025C6C->unk2C(obj, shape);
    D_80025C6C->unk0C(obj, 1, 1.0f);
    D_80025C6C->unk0C(obj, 2, 0);
    D_80025C6C->unk88(obj, 2);
    D_80025C6C->unk0C(obj, 5, D_80025C84->unk2C->unk8);
    grp = D_80025C54->unkEC();
    D_80025C54->unk104(grp, obj);
    D_80025C54->unkF4(grp);
    veh = D_80025C54->unk3C();
    D_80025C54->unk48(veh, 0xA, 0.08f);
    D_80025C54->unk48(veh, 0xC, 0.0f);
    D_80025C54->unk48(veh, 0xE, 1.0f);
    D_80025C54->unk70(veh, D_80025CF0.unk90);
    D_80025C54->unk78(veh, grp);
    damp.x = 0.000125f;
    damp.y = 0.000125f;
    damp.z = 0.000125f;
    D_80025C54->unk50(veh, 2, damp);
    D_80025C54->unkA0(veh, 2, func_aimd_00A24, ai);
    D_80025C54->unkA0(veh, 6, func_aimd_04E10, ai);
    D_80025C54->unkA0(veh, 3, func_aimd_00A24, ai);
    D_80025C54->unkA0(veh, 7, func_aimd_04DF0, ai);
    D_80025C54->unk110(grp, 3, func_aimd_04DF0, ai);
    D_80025C54->unk110(grp, 4, func_aimd_04DF0, ai);
    inertia.x = 1.1848341e-05f;
    inertia.y = 9.469697e-06f;
    inertia.z = 9.615384e-06f;
    D_80025C54->unk50(veh, 5, inertia);
    D_80025C54->unk90(veh, ai->dobj);
    D_80025C54->unk48(veh, 9, 3.0f);
    D_80025C54->unk48(veh, 0xB, 1.0f);
    D_80025C54->unk48(veh, 0xD, 0);
    ai->veh = veh;
    D_80025C04->copy(&ai->seg[0].p, &front);
    D_80025C04->set(&ai->seg[0].d, 0.0f, 0.0f, 0.0f);
    ai->seg[0].flag = 1;
    D_80025C6C->unkD8(shape, &ai->seg[0], 0);
    D_80025C04->copy(&ai->seg[2].p, &rear);
    D_80025C04->set(&ai->seg[2].d, 0.0f, 0.0f, 0.0f);
    ai->seg[2].flag = 1;
    D_80025C6C->unkD8(shape, &ai->seg[2], 0);
    D_80025C04->copy(&ai->seg[1].p, &front);
    ai->seg[1].p.x *= -1.0f;
    D_80025C04->set(&ai->seg[1].d, 0.0f, 0.0f, 0.0f);
    ai->seg[1].flag = 1;
    D_80025C6C->unkD8(shape, &ai->seg[1], 0);
    D_80025C04->copy(&ai->seg[3].p, &rear);
    ai->seg[3].p.x *= -1.0f;
    D_80025C04->set(&ai->seg[3].d, 0.0f, 0.0f, 0.0f);
    ai->seg[3].flag = 1;
    D_80025C6C->unkD8(shape, &ai->seg[3], 0);
    D_80025C54->unkFC(grp, 1, 0.0f);
    D_80025C54->unkFC(grp, 2, 0.3f);
    D_80025C54->unk5C(ai->veh, 6, &ai->mtx);
    D_80025C54->unk50(ai->veh, 0x11, ai->vel);
    D_80025C54->unk50(ai->veh, 0x12, zero);
    D_80025C54->unk44(ai->veh);
}

u8 D_aimd_D0060C[8] = { 0, 5, 1, 3, 2, 4, 0, 0 };
f32 D_aimd_D00614[4] = { 1.0f, 0.85f, 0.7f, 0.5f };
Vec3F D_aimd_D00624 = { 0.0f, 0.0f, 0.0f };

void func_aimd_0089C(AiCar *ai) {
    f32 t;

    t = 3.0f * D_80025CF0.unk80;
    if (ai->unkE4 < t || ai->unkE0 < t) {
        D_80025C54->unkB0(ai->veh, (Vec3F *)ai->mtx.m[2], 1.0f, 1.0f);
    }
    D_80025C54->unk5C(ai->veh, 6, &ai->mtx);
    D_80025C54->unk50(ai->veh, 0x14, ai->unk10C);
    D_80025C54->unk50(ai->veh, 0x11, ai->vel);
    D_80025C54->unk50(ai->veh, 0x15, ai->unk124);
    D_80025C54->unk50(ai->veh, 0x12, ai->unk118);
}

void func_aimd_00A24(void *veh, AiCar *ai) {
    f32 t;
    Vec3F vel;
    Vec3F w;
    Vec3F d;

    D_80025C54->unk58(veh, 0x11, &vel);
    D_80025C54->unk58(veh, 0x12, &w);
    D_80025C04->sub(&d, &w, &ai->unk118);
    if (D_aimd_B00E9C->unk38(&d, &ai->unk118, 1.0f, 4.0f) != 0) {
        D_80025C04->add(&w, &ai->unk118, &d);
    }
    t = 3.0f * D_80025CF0.unk80;
    if (ai->unkE4 < t || ai->unkE0 < t) {
        vel.z = ai->vel.z;
        w.x = ai->unk118.x;
        w.y = ai->unk118.y;
    }
    D_80025C54->unk50(veh, 0x11, vel);
    D_80025C54->unk50(veh, 0x12, w);
}

void func_aimd_00BBC(AiInterface *iface) {
    s32 n;

    uvFtSetCurrent(iface);
    iface->unk04 = func_aimd_00FF0;
    iface->unk08 = func_aimd_0179C;
    iface->unk0C = func_aimd_03C80;
    iface->unk10 = func_aimd_03F44;
    iface->unk14 = func_aimd_03F4C;
    iface->unk18 = func_aimd_03F54;
    iface->unk1C = func_aimd_04064;
    iface->unk20 = func_aimd_04150;
    iface->unk24 = func_aimd_051A4;
    iface->unk00 = func_aimd_00E38;
    iface->unk28 = func_aimd_05324;
    iface->unk50 = func_aimd_07718;
    iface->unk2C = func_aimd_057C0;
    iface->unk54 = func_aimd_07724;
    iface->unk30 = func_aimd_05AC4;
    iface->unk34 = func_aimd_05B4C;
    iface->unk38 = func_aimd_05E88;
    iface->unk3C = func_aimd_05EF4;
    iface->unk40 = func_aimd_06120;
    iface->unk44 = func_aimd_0617C;
    iface->unk48 = func_aimd_07564;
    iface->unk4C = func_aimd_07570;
    D_aimd_B00E90 = D_80025CF0.unk24;
    n = 8 - D_aimd_B00E90;
    if (D_80025CF0.unk28 < n) {
        D_aimd_B00E8C = D_80025CF0.unk28;
    } else {
        D_aimd_B00E8C = n;
    }
    D_aimd_B00EB8 = D_80025CF0.unk38;
    n = D_aimd_D0060C[D_80025CF0.unk44 - 5];
    D_aimd_B00024 = &D_aimd_D00388[n][D_80025CF0.unk180];
    D_aimd_D00568 *= D_aimd_D00614[D_80025CF0.unk180];
    D_aimd_B00E94 = uvModuleGet('plyr');
    D_aimd_B00E98 = uvModuleGet('cara');
    D_aimd_B00E9C = uvModuleGet('motn');
    D_aimd_B00EBC = uvTimerAlloc("AI UPDATE");
    D_aimd_B00EC0 = uvTimerAlloc("AI MOVE");
    D_aimd_B00EC4 = uvTimerAlloc("AI HTSEG");
    D_aimd_B00EC8 = uvTimerAlloc("AI CARANIMPROP");
    D_aimd_B00ECC = uvTimerAlloc("AI CARANIMUPD");
}
void func_aimd_00E38(void) {
}

void func_aimd_00E40(Mtx4F *m, Vec3F *up) {
    D_80025C04->copy((Vec3F *)m->m[0], up);
    D_80025C04->cross((Vec3F *)m->m[2], up, (Vec3F *)m->m[1]);
    D_80025C04->cross((Vec3F *)m->m[1], (Vec3F *)m->m[2], up);
    D_80025C04->normal((Vec3F *)m->m[0], (Vec3F *)m->m[0]);
    D_80025C04->normal((Vec3F *)m->m[1], (Vec3F *)m->m[1]);
    D_80025C04->normal((Vec3F *)m->m[2], (Vec3F *)m->m[2]);
}

void func_aimd_00F18(Mtx4F *m, Vec3F *dir) {
    D_80025C04->copy((Vec3F *)m->m[1], dir);
    D_80025C04->cross((Vec3F *)m->m[0], dir, (Vec3F *)m->m[2]);
    D_80025C04->cross((Vec3F *)m->m[2], (Vec3F *)m->m[0], dir);
    D_80025C04->normal((Vec3F *)m->m[0], (Vec3F *)m->m[0]);
    D_80025C04->normal((Vec3F *)m->m[1], (Vec3F *)m->m[1]);
    D_80025C04->normal((Vec3F *)m->m[2], (Vec3F *)m->m[2]);
}

void func_aimd_00FF0(Vec3F *out, f32 lead, f32 speed) {
    s32 i;
    s32 diff;
    s32 slot;
    AiCar *ai;
    AiGrid *grid;
    TrackPoint *pt;
    AiDriver *drv;
    Mtx4F m;
    f32 dist;

    D_aimd_B0002C = D_80025C84->unk2C->unk24;
    lead += D_80025CF0.unk2C;
    if (D_80025CB0 != NULL && D_aimd_B00E8C != 0) {
        uvModuleGet('UVTX');
        uvModuleGet('UVMD');
        uvFtAcquire('UVMD', 0x59);
        uvModuleRelease('UVMD');
        uvModuleRelease('UVTX');
        if (D_80025CF0.unk180 >= 3) {
            diff = 2;
        } else {
            diff = D_80025CF0.unk180;
        }
        slot = diff * 7 - D_aimd_B00E8C + 6;
        for (i = 0; i < D_aimd_B00E8C; i++) {
            ai = &D_aimd_B00048[i];
            uvMemSet(ai, 0, sizeof(AiCar));
            grid = &D_aimd_B0002C[i];
            grid += D_aimd_B00E90;
            D_80025BFC->identity(&ai->mtx);
            dist = grid->dist + lead;
            D_80025CB0->unk10(&ai->tpos);
            D_80025CB0->unk08(&ai->tpos, dist, NULL);
            ai->tpos.lat = grid->lat;
            ai->unk14C = 0.0f;
            ai->unkBA = 0;
            ai->unkB0 = 0.0f;
            ai->unkC0 = 0;
            ai->unkC6 = 1;
            ai->unkAA = 3;
            D_80025C78->unkCC(&D_aimd_B00ED0[0]);
            D_80025CB0->unk0C(&ai->tpos, (Vec3F *)ai->mtx.m[3], (Vec3F *)ai->mtx.m[2]);
            pt = D_80025CB0->unk5C(ai->tpos.id);
            ai->unk148 = ai->tpos.lat * (pt->width * 0.5f);
            func_aimd_00F18(&ai->mtx, &pt->fwd);
            D_80025BFC->copy(&ai->prev, &ai->mtx);
            D_80025C04->copy(&ai->unk118, &D_aimd_D00624);
            D_80025C04->copy(&ai->unk124, &D_aimd_D00624);
            if (speed > 0.0f) {
                D_80025C04->copy(&ai->vel, &D_aimd_D00624);
                ai->vel.y = speed;
                D_80025C04->copy(&ai->unk10C, &ai->vel);
                D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
                D_80025C04->copy(&ai->unkF4, &ai->unkE8);
            } else {
                D_80025C04->copy(&ai->unkE8, &D_aimd_D00624);
                D_80025C04->copy(&ai->unkF4, &D_aimd_D00624);
                D_80025C04->copy(&ai->vel, &D_aimd_D00624);
                D_80025C04->copy(&ai->unk10C, &D_aimd_D00624);
            }
            ai->unkBC = 0;
            ai->unkBE = 0;
            ai->active = 1;
            ai->index = i;
            ai->unkE4 = 0.0f;
            ai->unkE0 = 0.0f;
            ai->dobj = D_80025BEC->unk3C();
            D_80025BEC->unk14(ai->dobj, 0x59);
            D_80025BEC->unk24(ai->dobj, 0, &ai->mtx);
            ai->car = D_aimd_B00E98->unk04(0, ai->dobj, 0);
            D_aimd_B00E98->unk14(ai->car, 5, 1, 7, 1, 3, 1, 0x18, 1, 0x19, 0, 4, 1, 0);
            slot++;
            ai->car->unk404 = slot;
            drv = &D_aimd_D001EC[slot % 7];
            ai->car->unk408 = 0xC;
            ai->unk98 = drv->unk4;
            ai->unk90 = drv->unk8;
            ai->unk8C = drv->unkC;
            ai->unk94 = drv->unk10;
            ai->weights = drv->weights;
            ai->unk80 = drv->speed * D_aimd_B00024->unk8 * 58.1152f;
            ai->unk84 = ai->unk80 * D_aimd_B00024->unk8;
            ai->unk88 = 1.0f;
            func_aimd_0019C(ai);
            if (i == 0 && out != NULL) {
                out->x = ai->mtx.m[3][0];
                out->y = ai->mtx.m[3][1];
                out->z = ai->mtx.m[3][2] + 10.0f;
            }
            ai->node = func_aimd_05AC4(ai->vel.y, &ai->tpos, ai->car);
            ai->node->ai = ai;
            func_aimd_053A8(ai);
        }
        if (D_aimd_B00EB8 != 0) {
            uvFtAcquire('UVMD', 0x34);
            D_aimd_B00EA0 = D_80025BEC->unk3C();
            D_80025BFC->identity(&m);
            D_80025BEC->unk14(D_aimd_B00EA0, 0x34);
            D_80025BEC->unk1C(D_aimd_B00EA0, 4, func_aimd_05D50, 0, 0);
            D_80025BEC->unk30(D_aimd_B00EA0, 2);
            D_80025BEC->unk38(D_aimd_B00EA0, 1);
            D_80025BEC->unk24(D_aimd_B00EA0, 0, &m);
        }
    }
}

void func_aimd_0179C(void) {
}

void func_aimd_017A4(AiCar *ai) {
    Vec3F tgt;
    Vec3F dir;
    Vec3F c;
    f32 lim;
    Mtx4F m;

    tgt = ai->target;
    if (D_aimd_B00EB8 != 0 && D_aimd_D005C0.sel == ai->index) {
        D_80025BFC->identity(&m);
        *(Vec3F *)m.m[3] = tgt;
        D_80025BEC->unk24(D_aimd_B00EA0, 0, &m);
    }
    dir.x = tgt.x - ai->mtx.m[3][0];
    dir.y = tgt.y - ai->mtx.m[3][1];
    dir.z = tgt.z - ai->mtx.m[3][2];
    D_80025C04->normal(&dir, &dir);
    D_80025C04->cross(&c, &dir, (Vec3F *)ai->mtx.m[1]);
    ai->unk150 = D_80025C04->dot(&c, (Vec3F *)ai->mtx.m[2]);
    ai->unk150 = D_80025C80->unk114(ai->unk150);
    if (ai->vel.y < 0.0f) {
        ai->unk150 += 1.5707963f;
    }
    ai->unk150 = D_80025C80->unk64(ai->unk150);
    lim = D_aimd_B00E9C->unk50(ai->vel.y, 0);
    if (ai->unk150 < -lim) {
        ai->unk150 = -lim;
    } else if (lim < ai->unk150) {
        ai->unk150 = lim;
    }
    ai->unk150 *= D_aimd_D005A0;
    if (ai->unkBA != 0 && ai->unkB0 != 0.0f) {
        ai->unk150 = ai->unkB0 * 0.7853982f;
    }
    func_aimd_07054(ai);
}

void func_aimd_019EC(AiCar *ai) {
    AiNode *next;
    f32 halfw;
    f32 w;
    f32 lat;
    f32 nlat;
    f32 gap;

    if (D_80025CB0 != NULL) {
        if (ai->unkBA == 0) {
            ai->unk84 = ai->unk80 * ai->unk88;
            if (ai->unkD8 > 0.0f) {
                ai->unk84 *= 0.7f;
            }
        }
        if (D_aimd_B00040 != 0) {
            ai->unk84 = 8.9408f;
        }
        next = ai->node->next;
        if (next != NULL) {
            halfw = D_80025CB0->unk5C(next->pos->id)->width * 0.5f;
            w = D_80025CB0->unk5C(ai->tpos.id)->width * 0.5f;
            lat = ai->tpos.lat * w;
            nlat = next->pos->lat * halfw;
            gap = ai->node->speed - next->speed;
            if (ABS_DIFF(lat, nlat) < 2.0f && gap > 0.0f) {
                lat = next->pos->dist - ai->tpos.dist - 9.0f;
                w = gap / (ai->unk90 * 14.0f * D_aimd_B00020->unk0 * D_aimd_B00024->unk0);
                w += D_80025CF0.unk80;
                if (lat < w * gap * 0.5f && next->speed > 8.9408f) {
                    ai->unk84 = MIN(ai->unk84, next->speed);
                }
            }
        }
        if ((w = ai->vel.y) > 26.8224f) {
            lat = ai->vel.x / w;
            nlat = ai->tpos.lat;
            if (lat * nlat > 0.02f) {
                ai->unk84 = w * 0.5f;
            }
        }
    }
}
void func_aimd_01C84(AiCar *ai) {
    f32 accel;
    s32 braking;
    s32 skid; // unused, but its frame slot is in the ROM
    f32 speed;
    f32 ax;

    speed = ai->vel.y;
    ax = 0.0f;
    if (speed < ai->unk84 && ai->unkC0 == 0) {
        accel = func_aimd_075B8(ai, speed);
        braking = 0;
    } else {
        accel = D_80025C68->unk4(&D_aimd_D000A4, speed) * (-ai->unk90 * D_aimd_B00020->unk0 * D_aimd_B00024->unk0);
        braking = 1;
    }
    // literal 0.f: a zero separate from the 0.0f held across the function
    if ((speed > 0.f ? speed : -speed) < 1.0f && braking != 0) {
        ai->vel.y = 0.0f;
    } else {
        ax += 7.8f * ai->mtx.m[0][2];
        accel -= 3.9f * ai->mtx.m[1][2];
        ai->vel.x += ax * D_80025CF0.unk80;
        ai->vel.y += accel * D_80025CF0.unk80;
    }
    if (braking != 0) {
        if (ai->vel.y < ai->unk84 && ai->unkC0 == 0) {
            ai->vel.y = ai->unk84;
            braking = 0;
        }
    } else if (ai->unk84 < ai->vel.y) {
        ai->vel.y = ai->unk84;
    }
    if (ai->unk84 == 0.0f) {
        braking = 1;
    }
    if (braking != 0) {
        ai->unk164 = 0.4f;
    } else if (ai->unk164 > 0.0f) {
        ai->unk164 -= D_80025CF0.unk80;
    }
    D_aimd_B00E98->unk1C(ai->car, ai->unk164 > 0.0f);
    ai->unk14C = (ai->vel.y - speed) / D_80025CF0.unk80;
}
void func_aimd_01EF0(AiBehaviour fn, s32 idx, AiNode *node, AiNode *other, f32 speed, f32 lat, f32 c, f32 *sum,
                     f32 *wsum) {
    f32 v;
    f32 w;

    w = 0.0f;
    if (other != NULL) {
        v = fn(node, other, speed, lat, c, &w);
        if (w != 0.0f) {
            w *= node->ai->weights[idx];
            if (D_aimd_B00040 != 0 || node->ai->unkD8 > 0.0f) {
                if (idx == 1) {
                    w = 10.0f;
                } else {
                    w = 0.0f;
                }
            }
            if (D_aimd_D005C0.sel == node->ai->index) {
                D_aimd_B00EA8[idx] = w;
            }
            *sum += v * w;
            *wsum += w;
        }
    }
}

// Steering behaviour: aim beside the other car when close behind it. Each choice below is
// MEASURED (round 10):
// - `in` is a structure: its two members are homed by the entry stores and loaded at each use, as
//   in the ROM (plain float parameters are moved to the floating-point unit with `mtc1`).
// - `a` and `b` are reused: the distance gap and the speed gap, then the lateral difference and
//   the absolute values. The comma forms in the condition keep each absolute value in `b` or `a`
//   (an assignment inside the comparison gives an optimiser temporary that is spilled).
// - `a = in.lat - target;` before the test is sunk into the path that reads it and compared with
//   zero after the subtraction, as in the ROM (written inside the test, the comparison becomes
//   `target < lat` with the subtraction repeated in each arm).
// - The empty block after the first statement takes the speed member out of `b`'s interference
//   (block granularity), which leaves `b` unconstrained, so `a` and `b` get $f16 and $f18 in bit
//   order after gap, ret, target and the zero ($f0, $f2, $f12, $f14 by priority).
// - `g[0]` reread in the first sign test is one extra scratch draw in the code generator (the
//   assembler turns the second load into a copy and deletes it), which puts every later float
//   scratch register one step on, as in the ROM.
// - `ret = 0` and `gap = 0.f` are zero constants separate from the 0.0f held in $f14.
f32 func_aimd_02028(AiNode *node, AiNode *other, AiSteer in, f32 unused, f32 *weight) {
    f32 target;
    f32 ret;
    f32 a;
    f32 b;
    f32 gap;
    s32 s1;
    s32 s2;
    s32 pad1;
    s32 pad2;
    s32 pad3;
    s32 pad4;
    f32 g[1];

    target = other->pos->lat * in.speed;
    do {
    } while (0);
    ret = 0;
    a = node->pos->dist - other->pos->dist;
    b = node->speed - other->speed;
    g[0] = b + a;
    gap = g[0];
    s1 = (g[0] >= 0.0f) ? 1 : -1;
    s2 = (a >= 0.0f) ? 1 : -1;
    if (s2 != s1) {
        gap = 0.f;
    }
    a = in.lat - target;
    if (D_aimd_B00040 != 0 || ((b = FABS(a), b < 5.0f) && (a = FABS(gap), a < 20.0f))) {
        ret = 4.5f;
        a = in.lat - target;
        if (D_aimd_B00040 != 0) {
            ret = 9.0f;
        }
        if (in.lat < target) {
            ret = -ret;
        }
        ret += target;
        b = FABS(gap);
        *weight = (20.0f - b) * 0.05f;
        b = FABS(a);
        *weight *= 5.0f - b;
    }
    return ret;
}

extern Vec3F D_aimd_D006A8[4];
// More boot interface globals with no other reference in this file; they keep func_aimd_057C0's
// static in its bucket. With func_aimd_02C2C in C three were needed (MEASURED: two gave .bss offset
// 8, three 0x10 as in the ROM, four 0x18); with func_aimd_02858 in C two more (MEASURED: three gave
// offset 0, four 8, five 0x10 as in the ROM); with func_aimd_02028 in C (no assembly left, so no
// placeholder symbols) five more (MEASURED: zero to four more left 04E10 and 057C0 differing, with
// two more the static at offset 0; five more text identical; six or more move other statics).
extern void *D_80025C10; // uvmodel_rom.o
extern void *D_80025C14; // uvsprt_rom.o
extern void *D_80025C20; // uvtexture_rom.o
extern void *D_80025C18; // uvstring_rom.o
extern void *D_80025C24; // uvjanim_rom.o
extern void *D_80025C34; // uvgeom_rom.o
extern void *D_80025C38; // uvdgeom_rom.o
extern void *D_80025C3C; // uvtseq_rom.o
extern void *D_80025C40; // uvfx_rom.o
extern void *D_80025C44; // uvgfxstate_rom.o
void func_aimd_021D8(void) {
    // dead references: they only give these symbols earlier numbers (see the static declarations)
    if (0) {
        (void)&D_80025BF4;
        (void)&D_80025C08;
        (void)&D_80025C2C;
        (void)&D_aimd_D006A8;
        (void)func_aimd_05C8C;
        (void)&D_80025C10;
        (void)&D_80025C14;
        (void)&D_80025C20;
        (void)&D_80025C18;
        (void)&D_80025C24;
        (void)&D_80025C34;
        (void)&D_80025C38;
        (void)&D_80025C3C;
        (void)&D_80025C40;
        (void)&D_80025C44;
    }
}

f32 func_aimd_021E0(AiNode *node, AiNode *other, f32 speed, f32 lat, f32 unused, f32 *weight) {
    f32 target;
    f32 gap;
    f32 ret;
    f32 ds;
    f32 dd;
    TrackPos *np;
    TrackPos *op;

    np = node->pos;
    op = other->pos;
    ds = node->speed - other->speed;
    target = op->lat * speed;
    ret = 0.0f;
    dd = np->dist - op->dist;
    // one physical line: as1 orders the reload of lat before the 20.0f constant by source line
    if (ABS_DIFF(lat, target) > 1.0f) { gap = ds + dd; if (gap > 20.0f && gap < 70.0f) {
            ret = target;
            *weight = (70.0f - gap) * (0.7f / 50.0f);
        }
    }
    return ret;
}
s32 func_aimd_022A4(Vec3F *out, AiNode *node, f32 look, AiNode *prev, AiNode *next) {
    TrackId id;
    TrackId id2;
    TrackPoint *p0;
    TrackPoint *p1;
    TrackPos tp;
    f32 x84;
    f32 t;
    f32 sum;
    f32 half;
    f32 w;
    f32 x70;
    f32 w0;
    f32 lat;
    f32 wsum;
    f32 pad1; // unused; its frame word is in the ROM
    f32 pad2; // unused; its frame word is in the ROM
    Vec3F side;
    TrackPos *np;
    TrackPos *pp;
    TrackPos *xp;
    f32 u;
    AiNode *other;
    s32 i; // also the return value

    np = (node != NULL) ? node->pos : NULL;
    pp = (prev != NULL) ? prev->pos : NULL;
    xp = (next != NULL) ? next->pos : NULL;
    tp = *np;
    D_80025CB0->unk08(&tp, look, NULL);
    id = tp.id;
    p0 = D_80025CB0->unk5C(id);
    id2 = D_80025CB0->unk54(id);
    p1 = D_80025CB0->unk5C(id2);
    if (p1 != NULL) {
        w0 = D_80025CB0->unk48(id);
        x70 = D_80025CB0->unk48(id2);
        t = (u32)tp.frac / 65535.0f;
        u = 1.0f - t;
        half = (p0->width * u + p1->width * t) * 0.5;
        w = w0 * u + x70 * t;
        out->x = p0->pos.x * u + p1->pos.x * t;
        out->y = p0->pos.y * u + p1->pos.y * t;
        out->z = p0->pos.z * u + p1->pos.z * t;
        side.x = p0->side.x * u + p1->side.x * t;
        side.y = p0->side.y * u + p1->side.y * t;
        side.z = p0->side.z * u + p1->side.z * t;
        lat = np->lat * half;
        sum = 0.0f;
        if (xp != NULL && pp != NULL) {
            if (np->dist - pp->dist < xp->dist - np->dist) {
                other = prev;
            } else {
                other = next;
            }
        } else if (xp != NULL) {
            other = next;
        } else {
            other = prev;
        }
        if (D_aimd_B00040 != 0) {
            other = D_aimd_B00034;
        }
        if (D_aimd_D005C0.sel == node->ai->index) {
            for (i = 0; i < 4; i++) {
                D_aimd_B00EA8[i] = 0.0f;
            }
            D_aimd_B00EA8[0] = 1.0f;
        }
        sum = w;
        wsum = 1.0f;
        func_aimd_01EF0((AiBehaviour)func_aimd_02028, 1, node, other, half, lat, w, &sum, &wsum);
        func_aimd_01EF0(func_aimd_021E0, 3, node, prev, half, lat, w, &sum, &wsum);
        if (wsum != 0) {
            sum /= wsum;
        }
        if (D_aimd_D005BC > 0.0f) {
            x84 = D_aimd_D005BC / 30.0f;
            sum = lat * x84 + sum * (1.0f - x84);
        }
        half -= 0.9f;
        if (D_aimd_D00578 != 0.0f) {
            sum = D_80025C80->unkC(sum, node->ai->unk148, D_aimd_D00578);
        }
        if (half < sum) {
            sum = half;
        }
        if (sum < -half) {
            sum = -half;
        }
        i = 0;
        node->ai->unk148 = sum;
        out->x += sum * side.x;
        out->y += sum * side.y;
        out->z += sum * side.z;
    } else {
        i = 1;
        node->ai->unk148 = 0.0f;
        out->x = p0->pos.x;
        out->y = p0->pos.y;
        out->z = p0->pos.z;
    }
    return i;
}
// Sets the target speed from the gap to the neighbouring node, clamped to [max / 2, max].
// The sum is stored to `target[0]` and the unk84 store reuses the code generator's cached value
// (no optimiser range for the sum; the comparison reloads it). `x` is a range with no code: it is
// loaded from unk80 in a statement whose folded address carries `max * 0.5f`, so the product is
// computed before the sum (the ROM's draws 0.5 $f4, sub $f6, add $f8), and its folded read in the
// then-arm keeps it alive across the join, so it takes $f16 and pushes the product to $f18; the
// assembler then deletes the dead load into $f16.
void func_aimd_02858(AiCar *ai) {
    AiNode *node;
    f32 dist;
    AiNode *o;
    f32 gap;
    f32 margin;
    f32 ospeed;
    f32 max;
    s32 pad1;
    s32 pad2;
    s32 pad3;
    f32 target[1];
    f32 x;

    node = ai->node;
    dist = node->pos->dist;
    if (D_80025CB0 != NULL && ai->unkBA == 0) {
        ospeed = D_aimd_B00034->pos->dist;
        if (ospeed < dist) {
            o = node->prev;
            ospeed = o->speed;
            gap = dist - o->pos->dist;
            if (o->ai != NULL) {
                margin = D_aimd_D005E4;
            } else {
                margin = 20.0f;
            }
        } else {
            o = node->next;
            ospeed = o->speed;
            gap = dist - o->pos->dist;
            if (o->ai != NULL) {
                margin = -D_aimd_D005E4;
            } else {
                margin = 20.0f;
            }
        }
        max = ai->unk80 * ai->unk88;
        x = ((AiCar *)((s32)ai + (s32)(max * 0.5f) * 0))->unk80;
        target[0] = (margin - gap) + ospeed;
        ai->unk84 = target[0];
        if (target[0] < max * 0.5f) {
            ((AiCar *)((s32)ai + (s32)x * 0))->unk84 = max * 0.5f;
            return;
        }
        if (max < ai->unk84) {
            ai->unk84 = max;
        }
    }
}

void func_aimd_02974(AiCar *ai) {
    AiNode *next;
    AiNode *prev;
    AiNode *node;
    f32 look;
    f32 speed;

    speed = ai->vel.y;
    if (D_80025CB0 != NULL) {
        node = ai->node;
        next = node->next;
        prev = node->prev;
        if (speed < 4.4704f) {
            look = ai->unk98 * 4.4704f;
        } else {
            look = ai->unk98 * speed;
        }
        if (func_aimd_022A4(&ai->target, node, look, prev, next) != 0) {
            speed = 0.0f;
            ai->unk84 = 0.0f;
        }
        ai->vel.y = speed;
    }
}

s32 func_aimd_02A10(AiCar *ai) {
    Car *car;
    f32 dx;
    f32 dy;
    f32 dz;

    if (D_aimd_B00034 == NULL) {
        ai->unkA4 = 0;
        return 1;
    }
    car = D_aimd_B00034->car;
    dx = car->worldPos.x - ai->mtx.m[3][0];
    dy = car->worldPos.y - ai->mtx.m[3][1];
    dz = car->worldPos.z - ai->mtx.m[3][2];
    ai->unkA4 = FABS(dx) + FABS(dy) + FABS(dz);
    if (ai->unkA4 > 105.0f) {
        return 0;
    }
    return 1;
}

s32 func_aimd_02AE0(AiCar *ai) {
    s32 n;
    s32 i;
    f32 dist;
    Vec3F *cpos;
    Vec3F d;
    Camera *cams[5];

    n = D_80025C88->unk14(cams);
    for (i = 0; i < n; i++) {
        cpos = &cams[i]->unk1D8;
        D_80025C04->sub(&d, (Vec3F *)ai->mtx.m[3], cpos);
        dist = d.x * d.x + d.y * d.y + d.z * d.z;
        ai->unkA0 = dist;
        if (dist > 5625.0f) {
            continue;
        }
        if (D_80025C04->dot(&d, &cams[i]->unk1B8) > 0.0f) {
            return 1;
        }
    }
    return 0;
}
void func_aimd_02C2C(AiCar *ai) {
    s32 surf;
    Vec3F *p;
    s32 hit;
    s32 state;
    s32 *ids;
    f32 *dists;
    Vec3F *dirs;
    Vec3F *q;
    s32 pad1;

    p = (Vec3F *)ai->prev.m[3];
    q = (Vec3F *)ai->mtx.m[3];
    if (p->x != 0.0f || p->z != 0.0f || p->y != 0.0f) {
        state = D_80025BEC->unk34(ai->dobj);
        D_80025BEC->unk2C(ai->dobj, 0);
        hit = D_80025BEC->unk54(p->x, p->y, p->z, q->x, q->y, q->z, &ids, &dists, &dirs);
        D_80025BEC->unk2C(ai->dobj, state);
        if (hit + (hit & 1) * 0 != 0) {
            surf = D_80025CA4->unk10(*ids & 0xFFFFFF);
        } else {
            hit = D_80025C1C->unk94(D_80025C84->unk2C->unk8, p->x, p->y, p->z, q->x, q->y, q->z, &ids, &dists, &dirs);
            if (hit != 0) {
                surf = D_80025CA4->unk14(*ids & 0xFFFFFF);
            }
        }
        if (hit != 0 && surf != 0) {
            D_80025CA4->unk0C(surf, &ai->unkE8, 0);
        }
    }
}
void func_aimd_02E4C(AiCar *ai) {
    f32 d;
    AiNode *cur;
    f32 dist;
    s32 clear;

    cur = D_aimd_B00E84;
    dist = ai->tpos.dist;
    if (ai->unkBC == 1) {
        D_80025C54->unk70(ai->veh, 0);
        D_80025BEC->unk38(ai->dobj, 1);
        D_aimd_B00E98->unk14(ai->car, 0x1B, 0, 0);
        ai->unkBC = -1;
    }
    clear = 1;
    while (cur != NULL) {
        d = ABS_DIFF(cur->pos->dist, dist);
        if (cur->ai == NULL) {
            if (d < 150.0f) {
                clear = 0;
                break;
            }
        } else if (ai != cur->ai && d < 30.0f && cur->ai->unkBC == 0) {
            clear = 0;
            break;
        }
        cur = cur->prev;
    }
    if (clear) {
        D_80025C54->unk70(ai->veh, D_80025CF0.unk90);
        D_80025BEC->unk30(ai->dobj, 1);
        D_aimd_B00E98->unk14(ai->car, 0x1B, 1, 0);
        ai->vel.z = 0.0f;
        ai->vel.x = 0.0f;
        ai->vel.y = 17.8816f;
        ai->tpos.lat = 0.0f;
        D_80025CB0->unk34(&ai->tpos, &ai->mtx);
        D_80025BFC->copy(&ai->prev, &ai->mtx);
        D_80025C04->copy(&ai->unk10C, &ai->vel);
        D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
        ai->unkBC = 0;
        func_aimd_0089C(ai);
        D_80025C54->unk44(ai->veh);
    }
}

void func_aimd_030BC(AiCar *ai) {
    static SoundHandle D_aimd_B00EE0;

    if (ai->unkBE > 0) {
        D_80025C78->unkCC(&D_aimd_B00EE0);
        ai->unkE8.z += 2.0f;
        D_aimd_B00E98->unk48(D_80025CA8->unk08(ai->dobj, 0x63, &ai->unkE8, 8.0f, 2.0f, -1), ai->car);
        D_80025C78->unk04(&D_aimd_B00EE0, 0x3E, 0x7FFF, D_80025C78->unk48(), 1.0f, 0.0f, &ai->mtx);
        D_aimd_B00E98->unk14(ai->car, 0x1B, 0, 0);
        D_80025BEC->unk38(ai->dobj, 1);
        ai->unkBE = -1;
        ai->unkC3 = 0;
        ai->unkDC = 2.0f;
        ai->unkE4 = 0.0f;
        ai->unkE0 = 0.0f;
        ai->mtx.m[3][2] = -1000.0f;
    }
    if (ai->unkBE == -1) {
        ai->unkDC -= D_80025CF0.unk80;
        if (!(ai->unkDC > 0.0f)) {
            D_80025BEC->unk30(ai->dobj, 1);
            ai->unkBE = 0;
            ai->unkBC = 1;
        }
    }
}

void func_aimd_03288(AiCar *ai) {
    if (D_80025CB0 != NULL) {
        D_80025BFC->copy(&ai->prev, &ai->mtx);
        D_80025C04->copy(&ai->unkF4, &ai->unkE8);
        D_80025C04->copy(&ai->unk10C, &ai->vel);
        D_80025C04->copy(&ai->unk124, &ai->unk118);
        ai->unkB6 = func_aimd_02AE0(ai);
        ai->unkB8 = func_aimd_02A10(ai);
        if (ai->unkD8 > 0.0f) {
            ai->unkD8 -= D_80025CF0.unk80;
        }
        ai->unkC3 = 0;
        ai->unk130.x = ai->unk130.y = ai->unk130.z = 0.0f;
        if (D_80025CF0.unkEC <= ai->tpos.dist && D_80025CF0.unkEC <= ai->tpos.dist - func_aimd_0757C(ai->node) * 3.0f) {
            func_aimd_0428C(ai);
        }
        if (ai->unkBE == 0) {
            if (ai->unkC2 != 0) {
                ai->unk84 = 0.0f;
            } else if (ai->unkBC == 0) {
                if (ai->unkB8 == 0 && ai->unkBA == 0) {
                    func_aimd_02858(ai);
                } else {
                    func_aimd_02974(ai);
                    func_aimd_019EC(ai);
                }
            }
        }
    }
}

void func_aimd_03448(AiCar *ai) {
    s32 side;
    f32 room;
    TrackPoint *pt;
    f32 b;
    f32 a;
    f32 along;
    f32 over;
    Mtx4F m;

    ai->unkC5 = 1;
    side = (ai->tpos.lat >= 0.0f) ? 1 : -1;
    pt = D_80025CB0->unk5C(ai->tpos.id);
    if (pt == NULL) {
        ai->unkBC = 1;
        return;
    }
    room = (1.0f - FABS(ai->tpos.lat)) * (pt->width * 0.5f);
    a = FABS(D_80025C04->dot((Vec3F *)ai->mtx.m[0], &pt->side));
    b = FABS(D_80025C04->dot((Vec3F *)ai->mtx.m[1], &pt->side));
    over = 0.9f * a + 2 * b;
    if (room < over) {
        along = D_80025C04->dot(&ai->unkE8, &pt->side) * side;
        D_80025C04->addScaled((Vec3F *)ai->mtx.m[3], (Vec3F *)ai->mtx.m[3], -side * (over - room), &pt->side);
        if (D_aimd_D005AC * 0.44704f < along) {
            if (ai->unkBE == 0) {
                ai->unkBE = 1;
            }
        } else if (along > 0.0f) {
            D_80025C04->addScaled(&ai->unkE8, &ai->unkE8, -side * along, &pt->side);
            D_80025C04->scale(&ai->unk130, &pt->side, -side);
            ai->unk130.z = 0.0f;
            D_80025C04->normal(&ai->unk130, &ai->unk130);
            D_80025BFC->unk40(&m, &ai->mtx);
            D_80025BFC->unkB0(&m, &ai->vel, &ai->unkE8);
        }
    }
}

void func_aimd_037B4(AiCar *ai) {
    f32 diff;
    Vec3F fwd;
    f32 rate;
    f32 accel;

    ai->vel.x = 0.0f;
    ai->vel.z = 0.0f;
    ai->unk118.x = 0.0f;
    ai->unk118.y = 0.0f;
    ai->unk118.z = 0.0f;
    accel = ai->unk94 * D_aimd_B00020->unkC * D_aimd_B00024->unkC * D_aimd_D005D4;
    diff = ai->unk84 - ai->vel.y;
    rate = func_aimd_075B8(ai, ai->vel.y);
    ai->vel.y += ((diff >= 0.0f) ? 1 : -1) * D_80025CF0.unk80 * rate * accel;
    if (((diff >= 0.0f) ? 1 : -1) != ((ai->vel.y <= ai->unk84) ? 1 : -1)) {
        ai->vel.y = ai->unk84;
    }
    fwd = *(Vec3F *)ai->mtx.m[1];
    D_80025CB0->unk08(&ai->tpos, ai->vel.y * D_80025CF0.unk80, NULL);
    D_80025CB0->unk34(&ai->tpos, &ai->mtx);
    ai->vel.y *= D_80025C04->dot(&fwd, (Vec3F *)ai->mtx.m[1]);
    D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
}

void func_aimd_03994(AiCar *ai) {
    TrackId id;
    f32 speed;
    f32 drag;
    f32 step;
    s32 pad;

    id = ai->tpos.id;
    ai->unkC5 = 0;
    if (ai->unkBE != 0) {
        func_aimd_030BC(ai);
        func_aimd_0089C(ai);
        return;
    }
    if (ai->unkBC != 0) {
        func_aimd_02E4C(ai);
        func_aimd_0089C(ai);
        return;
    }
    if (ai->unkB8 == 0 && ai->unkBA == 0) {
        func_aimd_037B4(ai);
        func_aimd_0089C(ai);
        return;
    }
    if (ai->unkE4 < 3.0f * D_80025CF0.unk80 || ai->unkE0 < 3.0f * D_80025CF0.unk80) {
        func_aimd_017A4(ai);
        func_aimd_01C84(ai);
    }
    D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
    speed = D_80025C04->length(&ai->vel);
    ai->unkE8.z -= D_80025CF0.unk80 * (15.0f + 0.0014f * speed * speed);
    if (3.0f * D_80025CF0.unk80 < ai->unkE4 && 3.0f * D_80025CF0.unk80 < ai->unkE0) {
        drag = FABS(0.0006f * speed);
        step = drag * D_80025CF0.unk80;
        D_80025C04->addScaled(&ai->unkE8, &ai->unkE8, -step, &ai->unkE8);
        if (ai->unkC4 == 0) {
            ai->unk118.x = D_aimd_D00570[0] * (-0.5f - ai->mtx.m[1][2]);
            if (ai->unk118.x > 0) {
                ai->unk118.x = 0;
            }
            ai->unk118.y = 0;
        }
    } else if (ai->unkC4 != 0) {
        ai->unkC4 = 0;
    }
    ai->mtx.m[3][0] += ai->unkE8.x * D_80025CF0.unk80;
    ai->mtx.m[3][1] += ai->unkE8.y * D_80025CF0.unk80;
    ai->mtx.m[3][2] += ai->unkE8.z * D_80025CF0.unk80;
    func_aimd_069CC(ai);
    func_aimd_068A8(ai);
    func_aimd_06D84(ai);
    func_aimd_0089C(ai);
    if (ai->unkB8 != 0) {
        func_aimd_02C2C(ai);
    }
}

void func_aimd_03C80(void) {
    static s32 D_aimd_D00630 = 3;
    static f32 D_aimd_B00EE8;
    s32 place;
    s32 i;
    f32 t;

    // The static is the variable itself: the optimiser keeps it in $v1 from one load after the
    // call to one store after the read of D_aimd_B00034, which is also the ROM's relocation order
    // (MEASURED: a local copy `n` gives a second register and a copy; reading it through
    // D_aimd_D00624 + 0xC gives the right code but the relocation entries of the first load and
    // of the store in the wrong order, which only shows once the module is entirely C).
    place = func_aimd_063B4();
    D_aimd_B00EE8 += D_80025CF0.unk80;
    if (place < D_aimd_D00630) {
        D_aimd_D00630 = place;
    }
    if (D_aimd_B00EE8 > 2.0f && place < D_aimd_D00630) {
        D_aimd_D00630--;
        D_aimd_B00EE8 = 0.0f;
    }
    D_aimd_B00020 = &D_aimd_D002E8[D_aimd_D00630 - 1];
    D_aimd_D005BC -= D_80025CF0.unk80;
    if (D_aimd_B00034 != NULL) {
        t = D_aimd_B00034->pos->dist / D_80025CF0.unkEC;
        D_aimd_D005D4 = (1.0f - D_aimd_D005D8) * (1.0f - t) + D_aimd_D005D8;
        D_aimd_D005E4 = (D_aimd_D005E0 - D_aimd_D005DC) * t + D_aimd_D005DC;
    }
    if (D_aimd_D005B0 > 0.0f) {
        D_aimd_D005B0 -= D_80025CF0.unk80;
    }
    uvTimerStart(D_aimd_B00EBC);
    for (i = 0; i < D_aimd_B00E8C; i++) {
        if (D_aimd_B00048[i].active != 0) {
            func_aimd_03288(&D_aimd_B00048[i]);
        }
    }
    if (D_aimd_B00E8C > 0) {
        D_aimd_D005A4 = &D_aimd_B00048[0];
        for (i = 1; i < D_aimd_B00E8C; i++) {
            if (D_aimd_B00048[i].unkA4 < D_aimd_D005A4->unkA4) {
                D_aimd_D005A4 = &D_aimd_B00048[i];
            }
        }
    }
    uvTimerStop(D_aimd_B00EBC);
    uvTimerStart(D_aimd_B00EC0);
    for (i = 0; i < D_aimd_B00E8C; i++) {
        if (D_aimd_B00048[i].active != 0) {
            func_aimd_03994(&D_aimd_B00048[i]);
        }
    }
    uvTimerStop(D_aimd_B00EC0);
    D_aimd_B00028 = 0;
    if (D_aimd_B00030 > 0.0f) {
        D_aimd_B00030 -= D_80025CF0.unk80;
    }
}

Vec3F D_aimd_D00634[9] = {
    { -0.9f, -2.0f, 0.0f }, { -0.9f, 2.0f, 0.0f }, { 0.9f, -2.0f, 0.0f }, { 0.9f, 2.0f, 0.0f },
    { -0.9f, -2.0f, 1.5f }, { -0.9f, 2.0f, 1.5f }, { 0.9f, -2.0f, 1.5f }, { 0.9f, 2.0f, 1.5f },
    { 0.0f, 0.0f, 0.75f },
};

void func_aimd_03F44(void) {
}

void func_aimd_03F4C(s32 arg0) {
}

void func_aimd_03F54(Car *player, Camera *cam) {
    static AiNode *D_aimd_B00EEC;
    Car *tgt;
    TrackPos *pos;
    AiNode *node;
    AiCar *ai;

    if (D_aimd_B00EEC != NULL) {
        D_aimd_B00EEC = D_aimd_B00EEC->next;
    }
    if (D_aimd_B00EEC == NULL) {
        D_aimd_B00EEC = D_aimd_B00E80;
    }
    node = D_aimd_B00EEC;
    ai = node->ai;
    if (ai != NULL) {
        tgt = ai->car;
        pos = &ai->tpos;
        D_aimd_D005C0.sel = ai->index;
    } else {
        tgt = player;
        pos = &player->owner->car->tpos;
        D_aimd_D005C0.sel = -1;
    }
    if (D_aimd_D005C0.sel >= 0) {
        D_80025C7C->unk20(cam, 0x11, 0, 0);
    } else {
        D_80025C7C->unk20(cam, 0x11, 1, 0);
    }
    D_80025C7C->unk20(cam, 0xB, tgt, 0x13, pos, 0);
}

s32 func_aimd_04064(s32 accel, s32 brake, s32 reverse, f32 steer) {
    AiCar *ai;

    if (D_aimd_D005C0.sel == -1) {
        return 0;
    }
    ai = &D_aimd_B00048[D_aimd_D005C0.sel];
    ai->unkBA = 1;
    ai->unkB0 = steer;
    if (accel) {
        if (brake) {
            ai->unk84 = ai->unk80 * 0.5f;
        } else {
            ai->unk84 = ai->unk80;
        }
    } else if (brake) {
        ai->unk84 = 0.0f;
    } else {
        ai->unk84 = ai->vel.y;
        if (steer == 0.0f) {
            ai->unkBA = 0;
        }
    }
    if (reverse) {
        ai->unk84 = -FABS(ai->unk84);
    }
    return 1;
}

void func_aimd_04150(f32 *speed, f32 *arg1) {
    if (D_aimd_D005C0.sel != -1) {
        *speed = D_aimd_B00048[D_aimd_D005C0.sel].vel.y;
        *arg1 = 0.0f;
    }
}

void func_aimd_04194(AiCar *ai, AiCar *other, f32 impact) {
    struct {
        Vec3F mid;
        Car *car;
    } s;

    s.car = ai->car;
    if (ai->unkA4 < 25.0f) {
        s.mid.x = (ai->mtx.m[3][0] + other->mtx.m[3][0]) * 0.5f;
        s.mid.y = (ai->mtx.m[3][1] + other->mtx.m[3][1]) * 0.5f;
        s.mid.z = (ai->mtx.m[3][2] + other->mtx.m[3][2]) * 0.5f;
        s.mid.z += 0.5f;
        D_aimd_B00E98->unk18(s.car, &s.mid);
        if (D_aimd_B00030 < 0.0f && D_80025CC4->unk1C(2, impact) != 0) {
            D_aimd_B00030 = 1.0f;
        }
    }
}

void func_aimd_0428C(AiCar *ai) {
    ai->unkC2 = 1;
    ai->unk84 = 0.0f;
    ai->unkB0 = 0.0f;
}

void func_aimd_042A4(void) {
    s32 i;
    s32 j;
    AiCar *a;
    AiCar *b;
    f32 d;
    f32 w;
    f32 l;

    for (i = 0; i < D_aimd_B00E8C; i++) {
        a = &D_aimd_B00048[i];
        if (a->unkBE != 0) {
            continue;
        }
        if (a->unkB8 == 0 && a->unkBA == 0) {
            continue;
        }
        for (j = i + 1; j < D_aimd_B00E8C; j++) {
            b = &D_aimd_B00048[j];
            if (b->unkBE != 0) {
                continue;
            }
            if (b->unkB8 == 0 && b->unkBA == 0) {
                continue;
            }
            d = b->tpos.dist - a->tpos.dist;
            if (FABS(d) < 5.0f) {
                w = D_80025CB0->unk5C(a->tpos.id)->width * 0.5f;
                l = (b->tpos.lat - a->tpos.lat) * w;
                if (FABS(l) < 5.0f && func_aimd_048BC(a, b) != 0) {
                    func_aimd_0490C(a, b);
                }
            }
        }
    }
}

s32 func_aimd_044F0(AiCar *ai) {
    Vec3F d;
    f32 facing;
    f32 dist;
    s32 flag;

    flag = D_80025CF0.unk6FA7 == 2;
    if (D_80025CF0.unk6F74 == 2) {
        flag = 0;
    }
    facing = D_80025C04->dot((Vec3F *)ai->mtx.m[1], &D_aimd_B00034->car->unk328);
    D_80025C04->sub(&d, &D_aimd_B00034->car->unk3DC, &ai->unkE8);
    dist = D_80025C04->unk10(&d);
    if (flag || SQ(D_aimd_D005AC * 0.44704f) < dist) {
        ai->unkE8.x = D_aimd_B00034->car->unk3DC.x;
        ai->unkE8.y = D_aimd_B00034->car->unk3DC.y;
        ai->unkE8.z = D_aimd_B00034->car->unk3DC.z;
        if (ai->unkBE == 0) {
            ai->unkBE = 1;
        }
        return 1;
    }
    return 0;
}

s32 func_aimd_0462C(AiCar *a, AiCar *b) {
    s32 i;
    Mtx4F inv;
    Vec3F pts[9];

    _uvMediaCopy(pts, D_aimd_D00634, sizeof(pts));
    for (i = 0; i < 9; i++) {
        D_80025BFC->xform(&b->mtx, &pts[i], &pts[i]);
    }
    D_80025BFC->invert(&inv, &a->mtx);
    for (i = 0; i < 9; i++) {
        D_80025BFC->xform(&inv, &pts[i], &pts[i]);
    }
    for (i = 0; i < 9; i++) {
        if (pts[i].x > -1.0f && pts[i].x < 1.0f && pts[i].y > -2.1f && pts[i].y < 2.1f && pts[i].z > -0.1f &&
            pts[i].z < 1.6f) {
            return 1;
        }
    }
    return 0;
}

s32 func_aimd_048BC(AiCar *a, AiCar *b) {
    if (func_aimd_0462C(a, b) || func_aimd_0462C(b, a)) {
        return 1;
    }
    return 0;
}

void func_aimd_04904(void) {
}

void func_aimd_0490C(AiCar *a, AiCar *b) {
    Vec3F bvel;
    Vec3F bpos;
    Vec3F avel;
    Vec3F apos;
    Vec3F n;
    Vec3F rel;
    Mtx4F m;
    f32 dv;
    f32 wa;
    f32 wb;
    f32 t;
    s32 pad1;
    Vec3F c;
    s32 pad2;

    bpos = *(Vec3F *)b->mtx.m[3];
    bvel = b->unkE8;
    apos = *(Vec3F *)a->mtx.m[3];
    avel = a->unkE8;
    D_80025C04->sub(&n, &bpos, &apos);
    D_80025C04->normal(&n, &n);
    D_80025C04->sub(&rel, &bvel, &avel);
    dv = D_80025C04->dot(&rel, &n);
    // distinct literal texts: the ROM loads the two halves separately, and the zero of these tests
    // (integer literal) is a different constant from the 0.0f inside FABS
    wa = 0.5f;
    wb = 0.50f;
    if (a->unk130.x != 0 || a->unk130.y != 0) {
        t = D_80025C04->dot(&a->unk130, &n);
        wa = (1.0f - FABS(t)) * 0.5f;
        wb = 1.0f - wa;
    }
    if (b->unk130.x != 0 || b->unk130.y != 0) {
        t = D_80025C04->dot(&b->unk130, &n);
        wb = (1.0f - FABS(t)) * 0.5f;
        wa = 1.0f - wb;
    }
    D_80025C04->addScaled(&b->unkE8, &b->unkE8, (-dv + D_aimd_D005B8 * D_80025CF0.unk80) * wb, &n);
    D_80025C04->addScaled(&a->unkE8, &a->unkE8, (dv - D_aimd_D005B8 * D_80025CF0.unk80) * wa, &n);
    D_80025C04->cross(&c, &rel, &n);
    t = D_80025C04->dot(&c, (Vec3F *)a->mtx.m[2]);
    a->unk118.z = -t * D_aimd_D005A8;
    b->unk118.z = t * D_aimd_D005A8;
    a->unkC3 = 1;
    b->unkC3 = 1;
    if (3.0f * D_80025CF0.unk80 < a->unkE0 && 3.0f * D_80025CF0.unk80 < a->unkE4) {
        a->unkC4 = 1;
    }
    if (3.0f * D_80025CF0.unk80 < b->unkE0 && 3.0f * D_80025CF0.unk80 < b->unkE4) {
        b->unkC4 = 1;
    }
    D_80025BFC->invert(&m, &a->mtx);
    D_80025BFC->unkB0(&m, &a->vel, &a->unkE8);
    D_80025BFC->invert(&m, &b->mtx);
    D_80025BFC->unkB0(&m, &b->vel, &b->unkE8);
    D_80025C54->unk50(a->veh, 0x11, a->vel);
    D_80025C54->unk50(b->veh, 0x11, b->vel);
    func_aimd_04194(a, b, FABS(dv));
}
void func_aimd_04DE8(void) {
}

void func_aimd_04DF0(s16 *contact, s32 arg1) {
    if (D_aimd_B0003C != 0) {
        contact[5] = 0;
    }
}

void func_aimd_04E10(s32 arg0, AiCar *ai) {
    f32 k;
    Mtx4F m;
    Vec3F v;
    f32 max;
    s32 i;
    AiCar *a;

    if (D_aimd_B0003C == 0 && (u16)D_80025C54->unk4C(ai->veh, 0x17)) {
        k = ai->vel.y / 44.704f * 1.5;
        if (k < 0.5) {
            k = 0.5f;
        } else if (k > 1.5) {
            k = 1.5f;
        }
        max = D_aimd_D00568 * k;
        ai->unkD8 = MAX(max, ai->unkD8);
        ai->unkC3 = 1;
        if (3.0f * D_80025CF0.unk80 < ai->unkE0 && 3.0f * D_80025CF0.unk80 < ai->unkE4) {
            ai->unkC4 = 1;
        }
        if (func_aimd_044F0(ai) == 0 && D_aimd_D005B0 <= 0.0f) {
            D_80025C78->unkCC(&D_aimd_B00008);
            D_80025C78->unk08(&D_aimd_B00008, 0xB, 0x7FFF, D_80025C78->unk48() * 0.8f, 1.0f);
            D_aimd_D005B0 = 10.0f;
        }
        D_80025BFC->copy(&m, &ai->mtx);
        v = ai->vel;
        D_80025C54->unk58(ai->veh, 0x11, &ai->vel);
        D_80025C54->unk58(ai->veh, 0x12, &ai->unk118);
        D_80025C54->unk64(ai->veh, 6, &ai->mtx);
    }
    if (D_aimd_B00E8C == ++D_aimd_B00028) {
        func_aimd_042A4();
        for (i = 0; i < D_aimd_B00E8C; i++) {
            a = &D_aimd_B00048[i];
            if (a->unkC3 != 0 && a->unkBC == 0 && a->unkBE == 0) {
                func_aimd_068A8(a);
            }
            func_aimd_0089C(a);
        }
    }
}

void func_aimd_051A4(void) {
    s32 i;
    AiCar *ai;

    for (i = 0; i < D_aimd_B00E8C; i++) {
        ai = &D_aimd_B00048[i];
        if (ai->active != 0) {
            D_80025C54->unk58(ai->veh, 0x11, &ai->vel);
            D_80025C54->unk58(ai->veh, 0x12, &ai->unk118);
            D_80025C54->unk64(ai->veh, 6, &ai->mtx);
            D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
            func_aimd_053A8(ai);
            func_aimd_05754(ai);
        }
    }
    for (i = 0; i < D_aimd_B00E8C; i++) {
        ai = &D_aimd_B00048[i];
        func_aimd_05B4C(ai->node, ai->vel.y, &ai->tpos);
    }
    D_80025CF0.unkE8 = D_aimd_B00E84->pos->dist;
}

void func_aimd_05324(void) {
    s32 i;
    AiCar *ai;

    for (i = 0; i < D_aimd_B00E8C; i++) {
        ai = &D_aimd_B00048[i];
        if (ai->active != 0) {
            D_aimd_B00E98->unk08(ai->car);
        }
    }
}

void func_aimd_053A8(AiCar *ai) {
    f32 ratio;
    f32 theta;
    f32 phi;
    Vec3F v;
    s32 state;
    s32 near;
    s32 far;
    f32 t;
    Car *car;
    Mtx4F m;

    car = ai->car;
    D_80025BFC->copy(&m, &ai->mtx);
    D_80025C80->unk1C(*(Vec3F *)m.m[1], &ratio, &theta, &phi);
    v.x = 0.0f;
    v.y = ai->unk14C;
    v.z = 0;
    if (FABS(ai->unk118.z) > 0.0) {
        if (ai->vel.y > 3.0f) {
            ratio = ai->vel.y / ai->unk118.z;
            t = FABS(ratio);
            if (t < 400.0f && t > 0) {
                v.x = ((ratio >= 0.0f) ? 1 : -1) * ((-ai->vel.y * ai->vel.y) / t);
            }
        }
    }
    near = ai->unkA4 < D_aimd_D0057C;
    far = ai->unkA4 < D_aimd_D00580;
    if ((3.0f * D_80025CF0.unk80 < ai->unkE0 && 3.0f * D_80025CF0.unk80 < ai->unkE4) || ai->unkBE != 0) {
        state = 2;
    } else {
        state = 1;
    }
    if (state == 1 && ai->unkC6 == 2) {
        ai->unkC6 = 3;
    } else {
        ai->unkC6 = state;
    }
    uvTimerStart(D_aimd_B00EC8);
    D_aimd_B00E98->unk14(ai->car, 7, near, 1, near, 3, far, 0xF, &m, 0);
    car->unk3F4 = ai->unkC3;
    car->unk3AC = v;
    car->unk3B8 = ai->vel;
    car->unk3DC = ai->unkE8;
    car->unk3E8 = ai->unk150 * 57.29578f;
    car->unk3D0 = theta - 1.5707963f;
    car->unk3D4 = phi;
    car->unk3D8 = 0.0;
    car->unk3A8 = ai->vel.y;
    car->unk398 = ai->unk154;
    car->unk3F2 = state;
    car->unk244 = near;
    car->unk245 = near;
    car->unk240 = near;
    uvTimerStop(D_aimd_B00EC8);
    uvTimerStart(D_aimd_B00ECC);
    D_aimd_B00E98->unk0C(ai->car);
    uvTimerStop(D_aimd_B00ECC);
}

void func_aimd_05754(AiCar *ai) {
    D_aimd_B00E98->unk14(ai->car, 0x11, &ai->vel, 0xE, ai->vel.y, 0);
    D_aimd_B00E98->unk10(ai->car);
}

void func_aimd_057C0(s32 arg0) {
    static f32 D_aimd_D006A0 = 100.0f;
    static s32 D_aimd_D006A4 = -1;
    static f32 D_aimd_B00010;
    AiCar *ai;
    f32 vol;
    f32 best;
    s16 idx;
    s32 i;

    best = 10000.0f;
    D_aimd_D006A0 += D_80025CF0.unk80;
    idx = -1;
    if (D_aimd_B00010 > 0.0f) {
        D_aimd_B00010 -= D_80025CF0.unk80;
    }
    if (D_aimd_D006A0 > 1.0f) {
        for (i = 0; i < D_aimd_B00E8C; i++) {
            if (D_aimd_B00048[i].active != 0 && D_aimd_B00048[i].unkA4 < best) {
                idx = i;
                best = D_aimd_B00048[i].unkA4;
            }
        }
    }
    if (idx != -1) {
        if (idx != D_aimd_D006A4) {
            D_aimd_D006A0 = 0.0f;
        }
        if (arg0 != 0) {
            vol = D_80025CC4->unk2C(arg0, &D_aimd_B00048[idx], &D_aimd_B00048[idx].unkE8, 2.0f);
        } else {
            vol = 1.0f;
        }
        ai = &D_aimd_B00048[idx];
        if (ai->unkC6 == 3 && D_aimd_B00010 <= 0.0f) {
            D_80025C78->unkCC(&D_aimd_B00018);
            D_aimd_B00010 = 1.0f;
            D_80025BF4->unk50(D_80025C78->unk64(&D_aimd_B00018, 0x9D, 0xFA0, D_80025C78->unk48(), 20.0f, 80.0f,
                                                (Vec3F *)ai->mtx.m[3]),
                              5, 0x38, 0);
        }
        if (D_aimd_D006A0 != 0.0f) {
            D_80025CC4->unk24(&D_aimd_B00ED0[0], ai, vol);
        } else {
            D_80025CC4->unk28(&D_aimd_B00ED0[0]);
            D_80025C78->unkCC(&D_aimd_B00ED0[0]);
            D_80025CC4->unk20(&D_aimd_B00ED0[0], ai->unkAA, ai, vol);
        }
        D_aimd_D006A4 = idx;
    }
}

Vec3F D_aimd_D006A8[4] = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f },
    { 0.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, 0.0f },
};
AiNode *func_aimd_05AC4(f32 speed, TrackPos *pos, Car *car) {
    AiNode *node;

    if (D_aimd_B00E88 >= 8) {
        return NULL;
    }
    node = &D_aimd_B00DA0[D_aimd_B00E88];
    D_aimd_B00E88 = D_aimd_B00E88 + 1;
    node->prev = NULL;
    node->next = NULL;
    node->ai = NULL;
    node->car = car;
    node->unk18 = 0.0f;
    func_aimd_05B4C(node, speed, pos);
    return node;
}

void func_aimd_05B4C(AiNode *node, f32 speed, TrackPos *pos) {
    f32 dist;
    f32 over;
    AiNode *prev;
    AiNode *cur;

    dist = pos->dist;
    if (node->unk18 == 0.0f && D_80025CF0.unkEC < dist) {
        node->unk18 = D_80025CF0.unkE4;
        over = dist - D_80025CF0.unkEC;
        if (node->speed > 5.0f) {
            node->unk18 -= over / node->speed;
        }
    }
    node->speed = speed;
    node->pos = pos;
    func_aimd_05C8C(node);
    if (D_aimd_B00E80 == NULL) {
        D_aimd_B00E80 = node;
        D_aimd_B00E84 = node;
        return;
    }
    if (dist <= D_aimd_B00E80->pos->dist) {
        func_aimd_05D18(node, NULL, D_aimd_B00E80);
        return;
    }
    prev = D_aimd_B00E80;
    for (cur = prev->next; cur != NULL; cur = cur->next) {
        if (dist < cur->pos->dist) {
            func_aimd_05D18(node, prev, cur);
            return;
        }
        prev = cur;
    }
    func_aimd_05D18(node, D_aimd_B00E84, NULL);
}

void func_aimd_05C8C(AiNode *node) {
    if (node->next != NULL || node->prev != NULL || node == D_aimd_B00E80) {
        if (node->prev != NULL) {
            node->prev->next = node->next;
        }
        if (node->next != NULL) {
            node->next->prev = node->prev;
        }
        if (node->prev == NULL) {
            D_aimd_B00E80 = node->next;
        }
        if (node->next == NULL) {
            D_aimd_B00E84 = node->prev;
        }
        node->next = NULL;
        node->prev = NULL;
    }
}

void func_aimd_05D18(AiNode *node, AiNode *prev, AiNode *next) {
    node->next = next;
    node->prev = prev;
    if (prev == NULL) {
        D_aimd_B00E80 = node;
    } else {
        prev->next = node;
    }
    if (next == NULL) {
        D_aimd_B00E84 = node;
    } else {
        next->prev = node;
    }
}

void func_aimd_05D50(s32 id) {
    s32 i;
    f32 sum;
    f32 r;
    f32 g;
    f32 b;

    sum = 0.0f;
    g = 0.0f;
    r = 0.0f;
    b = 0.0f;
    for (i = 0; i < 4; i++) {
        r += D_aimd_D006A8[i].x * D_aimd_B00EA8[i];
        g += D_aimd_D006A8[i].y * D_aimd_B00EA8[i];
        b += D_aimd_D006A8[i].z * D_aimd_B00EA8[i];
        sum += D_aimd_B00EA8[i];
    }
    if (sum != 0) {
        r /= sum;
        g /= sum;
        b /= sum;
    }
    D_80025C08->unk3C(r, g, b, 1.0f);
}

s32 func_aimd_05E88(s32 dobj) {
    u16 i;
    AiCar *ai;

    for (i = 0; i < D_aimd_B00E8C; i++) {
        ai = &D_aimd_B00048[i];
        if (ai->active != 0 && dobj == ai->dobj) {
            return i;
        }
    }
    return -1;
}

void func_aimd_05EF4(void) {
    u16 i;
    AiCar *ai;
    Mtx4F m;
    u16 kind;
    s16 id;
    s16 n;
    AiPlayer *p;
    AiPlayer *q;
    DynContact **c;
    s32 pad[2];

    for (i = 0; i < D_aimd_B00E8C; i++) {
        ai = &D_aimd_B00048[i];
        if (ai->active != 0) {
            kind = D_80025C54->unk8C(ai->veh);
            if (kind == 1) {
                n = D_aimd_B00E94->unk1C((*D_80025C54->unk88(ai->veh, 0))->unkC & 0xFFFFFF);
                if (n != -1) {
                    p = *D_aimd_B00E94->unk18(n);
                    D_80025C54->unk64(ai->veh, 6, &m);
                    if (p->unk70C == 1) {
                        p->unk6FA = 1;
                    }
                }
            } else if (kind == 2) {
                id = D_aimd_B00E94->unk1C((*D_80025C54->unk88(ai->veh, 0))->unkC & 0xFFFFFF);
                c = D_80025C54->unk88(ai->veh, 1);
                if (id != -1 && D_aimd_B00E94->unk1C((*c)->unkC & 0xFFFFFF) == id) {
                    q = *D_aimd_B00E94->unk18(id);
                    if (q->unk70C == 1) {
                        q->unk6FA = 1;
                    }
                }
            }
        }
    }
}

s32 func_aimd_06120(AiNode *node) {
    AiNode *cur;
    s32 place;
    CarOwner *owner;

    place = 1;
    for (cur = D_aimd_B00E84; cur != NULL; cur = cur->prev) {
        if (cur == node) {
            break;
        }
        owner = cur->car->owner;
        if (owner == NULL || owner->unk1D == 0) {
            place++;
        }
    }
    if (cur == NULL) {
        place = 0;
    }
    return place;
}

s32 func_aimd_0617C(AiRank *out) {
    AiNode *cur;
    AiNode *best;
    AiNode *n;
    AiRank *r;
    s32 count;

    count = 0;
    // Thirteen empty statements that only add basic blocks (MEASURED: 13 or more match, 12 do not).
    // uopt prices a first callee-saved register at 0.25 per basic block; with the ROM's block count
    // the second loop's pointer, live across the call, takes a1 and is saved around the call
    // instead of taking s0. The original source probably had compiled-out debug statements here.
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    do {} while (0);
    r = out;
    for (cur = D_aimd_B00E84; cur->prev != NULL; cur = cur->prev) {
        best = cur;
        if (cur->prev->unk18 == 0.0f) {
            break;
        }
        for (n = cur->prev; n != NULL && n->unk18 != 0.0f; n = n->prev) {
            if (n->unk18 < best->unk18) {
                best = n;
            }
        }
        if (best != cur) {
            AiNode *bp;
            AiNode *bn;
            AiNode *ap;
            AiNode *an;

            bp = best->prev;
            bn = best->next;
            ap = cur->prev;
            an = cur->next;
            if (bp == cur) {
                bp = best;
            }
            if (bn == cur) {
                bn = best;
            }
            if (ap == best) {
                ap = cur;
            }
            if (an == best) {
                an = cur;
            }
            cur->prev = bp;
            cur->next = bn;
            best->prev = ap;
            best->next = an;
            if (bp != NULL) {
                bp->next = cur;
            } else {
                D_aimd_B00E80 = cur;
            }
            if (bn != NULL) {
                bn->prev = cur;
            } else {
                D_aimd_B00E84 = cur;
            }
            if (ap != NULL) {
                ap->next = best;
            } else {
                D_aimd_B00E80 = best;
            }
            if (an != NULL) {
                an->prev = best;
            } else {
                D_aimd_B00E84 = best;
            }
            cur = best;
        }
    }
    for (cur = D_aimd_B00E84; cur != NULL; cur = cur->prev) {
        if (cur->unk18 > 0.0f) {
            count++;
        }
        r->unk0 = cur->unk18;
        if (cur->ai != NULL) {
            r->unkC = D_aimd_B00E98->unk38(cur->ai->car->unk404, cur);
            if (r->unk0 == 0.0f) {
                r->unk4 = cur->ai->tpos.dist;
            } else {
                r->unk4 = 0.0f;
            }
        } else {
            r->unkC = 0;
            r->unk4 = 0.0f;
        }
        r->unk8 = cur->car->unkC;
        r++;
    }
    return count;
}
s32 func_aimd_063B4(void) {
    AiNode *cur;
    s32 place;

    cur = D_aimd_B00E84;
    for (place = 1; cur != NULL; cur = cur->prev) {
        if (cur->ai == NULL) {
            break;
        }
        place++;
    }
    if (cur == NULL) {
        place = 1;
    }
    D_aimd_B00034 = cur;
    return place;
}

void func_aimd_06400(AiCar *ai) {
    Vec3F ptC;
    Vec3F ptA;
    Vec3F ptB;
    Vec3F nA;
    Vec3F nB;
    Vec3F n;
    Vec3F d;
    Vec3F pos;
    TrackPos tp;
    f32 e0;
    f32 dv;
    f32 pad; // unused; its frame word is in the ROM
    Mtx4F m;

    tp = ai->tpos;
    pos = *(Vec3F *)ai->mtx.m[3];
    D_80025BFC->unk2C(&ai->mtx, 0.0f, 1.4f, 0.0f);
    D_80025CB0->unk08(&tp, 0.0f, (Vec3F *)ai->mtx.m[3]);
    D_80025CB0->unk0C(&tp, &ptA, &nA);
    ai->unkE4 = ai->mtx.m[3][2] - ptA.z;
    D_80025BFC->unk2C(&ai->mtx, 0.0f, -2.8f, 0.0f);
    D_80025CB0->unk08(&tp, 0.0f, (Vec3F *)ai->mtx.m[3]);
    D_80025CB0->unk0C(&tp, &ptB, &nB);
    ai->unkE0 = ai->mtx.m[3][2] - ptB.z;
    *(Vec3F *)ai->mtx.m[3] = pos;
    D_80025CB0->unk0C(&tp, &ptC, &n);
    if (ai->mtx.m[2][2] < 0.0f && (ai->unkE0 < 2.0f || ai->unkE0 < 2.0f)) {
        if (ai->unkBE == 0) {
            ai->unkBE = 3;
        }
        ai->unkE0 = 0.0f;
        ai->unkE4 = 0.0f;
        return;
    }
    if (ai->unkE0 < 0.0f || ai->unkE4 < 0.0f) {
        D_80025C04->sub(&d, &ptA, &ptB);
        if (ai->unkE0 < -3.0f || ai->unkE4 < -3.0f) {
            if (ai->unkBE == 0) {
                ai->unkBE = 2;
            }
            ai->unkE0 = 0.0f;
            ai->unkE4 = 0.0f;
            return;
        }
        if (ai->unkE4 < 0.0f) {
            D_80025C04->add(&n, &nA, &nB);
            D_80025C04->normal(&n, &n);
            ai->mtx.m[3][2] = (ptB.z + ptA.z) * 0.5f;
            ai->unkE0 = 0.0f;
            ai->unkE4 = 0.0f;
            ai->unk118.x = 0;
            D_80025C80->unk18(&n, &ai->mtx);
        } else {
            n = nB;
            e0 = ai->unkE0;
            ai->unk118.x += e0 * D_aimd_D005B4;
            ai->unkE0 = 0.0f;
            ai->mtx.m[3][2] -= e0;
            ai->unkE4 -= e0;
        }
        dv = D_80025C04->dot(&n, (Vec3F *)ai->mtx.m[0]);
        D_80025C04->addScaled((Vec3F *)ai->mtx.m[0], (Vec3F *)ai->mtx.m[0], -dv, &n);
        func_aimd_00E40(&ai->mtx, (Vec3F *)ai->mtx.m[0]);
        // integer zeros from here: a zero constant separate from the 0.0f held above
        ai->unk118.y = 0;
        if (ai->unkE0 <= 0) {
            dv = D_80025C04->dot(&ai->unkE8, &n);
            if (dv < 0) {
                D_80025C04->addScaled(&ai->unkE8, &ai->unkE8, dv * -0.9, &n);
            }
        }
        D_80025BFC->unk40(&m, &ai->mtx);
        D_80025BFC->unkB0(&m, &ai->vel, &ai->unkE8);
    }
}
void func_aimd_068A8(AiCar *ai) {
    Mtx4F m;
    TrackPoint *pt;
    f32 half;

    D_80025BFC->unk40(&m, &ai->mtx);
    D_80025BFC->unkB0(&m, &ai->vel, &ai->unkE8);
    D_80025CB0->unk08(&ai->tpos, 0.0f, (Vec3F *)ai->mtx.m[3]);
    pt = D_80025CB0->unk5C(ai->tpos.id);
    half = pt->width * 0.5f;
    if ((1.0f - FABS(ai->tpos.lat)) * half < 2.0f) {
        func_aimd_03448(ai);
        func_aimd_06400(ai);
    } else {
        func_aimd_06400(ai);
    }
}

void func_aimd_069CC(AiCar *ai) {
    f32 len;
    f32 s;
    f32 c;
    Vec3F axis;
    Mtx4F m;
    Mtx4F rot;

    if (ai->unkC2 != 0) {
        ai->unk118.x = 0;
        ai->unk118.y = 0;
        ai->unk118.z = 0;
        return;
    }
    if (ai->vel.y > 8.9408f || ai->unkE0 != 0.0f || ai->unkE4 != 0.0f) {
        len = D_80025C04->length(&ai->unk118);
        if (len < 1e-5 && len > -1e-5) {
            return;
        }
        D_80025C04->scale(&axis, &ai->unk118, 1.0f / len);
        len *= 0.5f * D_80025CF0.unk80;
        c = D_80025C2C->unk0C(len);
        s = D_80025C2C->unk08(len);
        D_80025BFC->unk60(&rot, s * axis.x, s * axis.y, s * axis.z, c);
        D_80025BFC->unk40(&m, &rot);
        D_80025BFC->unkBC(&m, &ai->mtx, &m);
        D_80025C04->normal((Vec3F *)m.m[0], (Vec3F *)m.m[0]);
        D_80025C04->normal((Vec3F *)m.m[1], (Vec3F *)m.m[1]);
        D_80025C04->normal((Vec3F *)m.m[2], (Vec3F *)m.m[2]);
        D_80025BFC->unk10(&ai->mtx, &m);
        D_80025BFC->unk40(&m, &m);
        D_80025BFC->unkB0(&m, &ai->vel, &ai->unkE8);
    } else if (ai->vel.y > 2.2352f || ai->unk84 != 0.0f || ai->unkBA == 0) {
        ai->unk118.x = 0.0f;
        ai->unk118.y = 0.0f;
        D_80025BFC->unk28(&ai->mtx, ai->unk118.z * D_80025CF0.unk80, 'z');
        D_80025C04->normal((Vec3F *)ai->mtx.m[0], (Vec3F *)ai->mtx.m[0]);
        D_80025C04->normal((Vec3F *)ai->mtx.m[1], (Vec3F *)ai->mtx.m[1]);
        D_80025C04->normal((Vec3F *)ai->mtx.m[2], (Vec3F *)ai->mtx.m[2]);
        D_80025BFC->unk10(&m, &ai->mtx);
        D_80025BFC->unk40(&m, &m);
        D_80025BFC->unkB0(&m, &ai->vel, &ai->unkE8);
    }
}

void func_aimd_06D84(AiCar *ai) {
    f32 pad; // unused: its home keeps t, hi and lo at 0xC, 8 and 4 as in the ROM
    f32 o;
    f32 w0;
    f32 w1;
    f32 w2;
    f32 w3;
    f32 t;
    f32 hi;
    f32 lo;
    s32 i;

    w1 = FABS(ai->vel.x);
    o = ai->vel.x * D_aimd_D0059C;
    w3 = w1;
    w2 = w1;
    w0 = w1 + o;
    w1 -= o;
    w2 += o;
    w3 -= o;
    lo = D_aimd_D00594;
    if (w0 <= lo) {
        w0 = 0;
    } else {
        hi = D_aimd_D00598;
        if (hi <= w0) { t = 1.0f; } else { t = (w0 - lo) / (hi - lo); }
        w0 = t;
    }
    if (w1 <= lo) {
        w1 = 0;
    } else {
        hi = D_aimd_D00598;
        if (hi <= w1) {
            t = 1.0f;
        } else {
            t = (w1 - lo) / (hi - lo);
        }
        w1 = t;
    }
    if (w2 <= lo) {
        w2 = 0;
    } else {
        hi = D_aimd_D00598;
        if (hi <= w2) {
            t = 1.0f;
        } else {
            t = (w2 - lo) / (hi - lo);
        }
        w2 = t;
    }
    if (w3 <= lo) {
        w3 = 0;
    } else {
        hi = D_aimd_D00598;
        if (hi <= w3) {
            t = 1.0f;
        } else {
            t = (w3 - lo) / (hi - lo);
        }
        w3 = t;
    }
    ai->unk154[0] = 1.0f - w0;
    ai->unk154[1] = 1.0f - w1;
    ai->unk154[2] = 1.0f - w2;
    ai->unk154[3] = 1.0f - w3;
    for (i = 0; i < 4; i++) {
        if (ai->unk154[i] < 0) {
            ai->unk154[i] = 0;
        } else if (ai->unk154[i] > 1.0f) {
            ai->unk154[i] = 1.0f;
        }
    }
}
void func_aimd_07054(AiCar *ai) {
    f32 c;
    f32 s;
    f32 ll;
    f32 lr;
    f32 fl;
    f32 fr;
    f32 k;
    f32 a;
    f32 d;
    f32 st1;
    f32 st0;
    f32 sgn;
    f32 turn;
    f32 h;
    f32 w;
    f32 b;
    f32 accel;
    s32 n;
    s32 pad1; // unused; its frame word is in the ROM

    c = D_80025C2C->unk0C(ai->unk150);
    s = -D_80025C2C->unk08(ai->unk150);
    k = ai->unk118.z * 1.4f;
    fl = ai->vel.x + k;
    fr = ai->vel.x - k;
    ll = D_80025C2C->sqrtF(fl * fl + ai->vel.y * ai->vel.y);
    lr = D_80025C2C->sqrtF(fr * fr + ai->vel.y * ai->vel.y);
    if (ll == 0.0f) {
        a = 0.0f;
    } else {
        a = -D_80025C80->unk68(fl / ll, ai->vel.y / ll);
    }
    a -= ai->unk150;
    if (lr == 0.0f) {
        b = 0.0f;
    } else {
        b = -fr / lr;
    }
    d = D_80025C2C->unk08(a);
    accel = ai->unk94 * D_aimd_B00020->unkC * D_aimd_B00024->unkC * D_aimd_D005D4;
    // three zero literal texts (0.0f, 0, 0.f): three separate constants, none held in a register
    if (ai->vel.y > 8.9408f && ai->unkD8 <= 0.0f) {
        sgn = (ai->vel.y >= 0) ? 1.0f : -1.0f;
        ai->vel.y -= (sgn * D_aimd_D00588 * FABS(s) * D_80025CF0.unk80) / (D_aimd_B00024->unk10 * D_aimd_B00020->unk10);
        if (sgn != ((ai->vel.y >= 0.f) ? 1 : -1)) {
            ai->vel.y = 0.0f;
        }
    }
    turn = (ai->vel.y * s) / c;
    if (ai->vel.y < 4.4704f && FABS(ai->vel.x) < 1.34112f) {
        ai->vel.x = -0.5f * turn;
        ai->unk118.z = ((2.2352f * s) / c + turn) / 2.8f;
        D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
        return;
    }
    st0 = (-d * 0.5f + b * 0.5f) * 1.4f;
    w = D_aimd_D00590;
    st1 = -(d * 0.5f + b * 0.5f);
    if (ai->unkD8 > 0.0f) {
        n = ai->unkD8 * D_aimd_D0056C;
        if (n < 0.4f) {
            n = 0;
        } else if (D_aimd_D0056C < n) {
            n = D_aimd_D0056C;
        }
        h = 1.0f - n;
        st1 = -(d * 0.5f + b * 0.5f) * (0.25 * h);
        w = 1.0f;
        st0 *= h;
    }
    ai->unk118.z = ai->unk118.z * w - st0 * D_aimd_D0058C * D_80025CF0.unk80 * accel;
    ai->vel.x = ai->vel.x * w - st1 * D_aimd_D00584 * D_80025CF0.unk80 * accel;
    D_80025BFC->unkB0(&ai->mtx, &ai->unkE8, &ai->vel);
}
AiNode *func_aimd_07564(void) {
    return D_aimd_B00E84;
}

void func_aimd_07570(s32 arg0) {
    D_aimd_B0003C = arg0;
}

s32 func_aimd_0757C(AiNode *node) {
    D_aimd_B00E88 = 0;
    while (node->prev != NULL) {
        D_aimd_B00E88++;
        node = node->prev;
    }
    return D_aimd_B00E88;
}

f32 func_aimd_075B8(AiCar *ai, f32 speed) {
    f32 v;
    f32 scale;
    f32 t;

    scale = ai->unk8C * D_aimd_D005D4 * D_aimd_B00020->unk4 * D_aimd_B00024->unk4;
    speed /= D_aimd_D005D4 * D_aimd_B00020->unk8 * D_aimd_B00024->unk8;
    v = D_80025C68->unk4(&D_aimd_D00000, speed) * scale;
    if (D_aimd_D005BC > 0.0f) {
        t = (ai->unkA4 - 20.0f) / 100.0f;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        t *= D_aimd_D005BC / 30.0f;
        if (t < 0.0f) {
            t = 0.0f;
        } else if (t > 1.0f) {
            t = 1.0f;
        }
        v *= 1.0f + t * 3.0f;
    }
    return v;
}

void func_aimd_07718(s32 arg0) {
    D_aimd_B00040 = arg0;
}

s32 func_aimd_07724(u16 i) {
    if (i < D_aimd_B00E8C) {
        if (D_aimd_B00048[i].active != 0) {
            return D_aimd_B00048[i].dobj;
        }
    }
    return -1;
}


struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(AiInterface *iface);
} D_aimd_D006D8 = { 0x58, 0, func_aimd_00BBC };

// motion.o: the car motion model (motn): per-car physics state, wheels and suspension, engine and
// gears, collisions and the car's dynamics-system object
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// a piecewise-linear curve of the graph module (tag grph)
typedef struct {
    f32 x;
    f32 y;
} GraphPoint;

typedef struct {
    s32 count;
    GraphPoint pts[20];
} Graph;

// a point of the track centre line, returned by value
typedef struct {
    s16 seg;
    s16 idx;
} TrackId;

// a track position of the track data module (tag tdta)
typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ f32 dist;
    /* 0x08 */ f32 lat;
    /* 0x0C */ u16 frac;
} TrackPos; // size = 0x10

// a segment of the intersection module (tag isct)
typedef struct {
    Vec3F p0;
    Vec3F p1;
    s32 flags;
} IsctSeg;

typedef struct {
    /* 0x00 */ void *src;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u32 unk10;
    /* 0x14 */ Vec3F pos;
    /* 0x20 */ Vec3F point;
    /* 0x2C */ f32 t;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ Vec3F normal;
    /* 0x40 */ Vec3F unk40;
    /* 0x4C */ u16 unk4C;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s32 surface;
    /* 0x54 */ void *owner;
} IsctHit; // size = 0x58

// a collision of the car with an intersection hit (func_motn_07FC0)
typedef struct {
    /* 0x00 */ IsctHit *hit;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u16 unk8;
    /* 0x0A */ u16 unkA;
} CollRef;

// the car's tuning parameters
typedef struct CarParams {
    /* 0x000 */ f32 unk0;
    /* 0x004 */ f32 unk4;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ f32 unkC;
    /* 0x010 */ f32 unk10;
    /* 0x014 */ f32 unk14;
    /* 0x018 */ f32 unk18;
    /* 0x01C */ Vec3F unk1C;
    /* 0x028 */ f32 unk28;
    /* 0x02C */ f32 unk2C;
    /* 0x030 */ f32 unk30;
    /* 0x034 */ f32 unk34;
    /* 0x038 */ f32 unk38;
    /* 0x03C */ f32 unk3C;
    /* 0x040 */ f32 unk40;
    /* 0x044 */ f32 unk44;
    /* 0x048 */ f32 unk48;
    /* 0x04C */ f32 unk4C;
    /* 0x050 */ f32 unk50;
    /* 0x054 */ f32 unk54;
    /* 0x058 */ f32 unk58;
    /* 0x05C */ f32 unk5C;
    /* 0x060 */ f32 unk60;
    /* 0x064 */ f32 unk64;
    /* 0x068 */ f32 unk68;
    /* 0x06C */ f32 unk6C;
    /* 0x070 */ f32 unk70;
    /* 0x074 */ f32 unk74;
    /* 0x078 */ f32 unk78;
    /* 0x07C */ f32 unk7C;
    /* 0x080 */ f32 unk80;
    /* 0x084 */ f32 unk84;
    /* 0x088 */ f32 unk88;
    /* 0x08C */ f32 unk8C;
    /* 0x090 */ f32 unk90;
    /* 0x094 */ f32 unk94;
    /* 0x098 */ f32 unk98;
    /* 0x09C */ f32 unk9C;
    /* 0x0A0 */ f32 unkA0;
    /* 0x0A4 */ Vec3F unkA4;
    /* 0x0B0 */ Vec3F unkB0;
    /* 0x0BC */ Vec3F unkBC;
    /* 0x0C8 */ Vec3F unkC8;
    /* 0x0D4 */ Vec3F unkD4;
    /* 0x0E0 */ f32 unkE0;
    /* 0x0E4 */ f32 unkE4;
    /* 0x0E8 */ f32 unkE8;
    /* 0x0EC */ f32 unkEC;
    /* 0x0F0 */ f32 unkF0;
    /* 0x0F4 */ f32 unkF4;
    /* 0x0F8 */ f32 unkF8;
    /* 0x0FC */ f32 unkFC;
    /* 0x100 */ f32 unk100;
    /* 0x104 */ f32 unk104;
    /* 0x108 */ f32 unk108;
    /* 0x10C */ f32 unk10C;
    /* 0x110 */ f32 unk110;
    /* 0x114 */ f32 unk114;
    /* 0x118 */ f32 unk118;
    /* 0x11C */ f32 unk11C;
    /* 0x120 */ f32 unk120;
    /* 0x124 */ f32 unk124;
    /* 0x128 */ f32 unk128;
    /* 0x12C */ f32 unk12C;
    /* 0x130 */ f32 unk130;
    /* 0x134 */ f32 unk134;
    /* 0x138 */ f32 unk138;
    /* 0x13C */ f32 unk13C;
    /* 0x140 */ f32 unk140[4];
    /* 0x150 */ f32 unk150;
    /* 0x154 */ f32 unk154;
    /* 0x158 */ f32 unk158;
    /* 0x15C */ f32 unk15C;
    /* 0x160 */ f32 unk160;
    /* 0x164 */ f32 unk164;
    /* 0x168 */ s32 unk168;
    /* 0x16C */ f32 unk16C[2];
    /* 0x174 */ f32 unk174[5];
    /* 0x188 */ f32 unk188;
    /* 0x18C */ f32 unk18C;
    /* 0x190 */ f32 unk190;
    /* 0x194 */ f32 unk194;
    /* 0x198 */ f32 unk198;
    /* 0x19C */ f32 unk19C;
    /* 0x1A0 */ f32 unk1A0;
    /* 0x1A4 */ f32 unk1A4;
    /* 0x1A8 */ f32 unk1A8;
    /* 0x1AC */ f32 unk1AC;
} CarParams; // size = 0x1B0

// a position history entry (func_motn_038C8)
typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 speed;
    /* 0x14 */ f32 time;
} CarHist; // size = 0x18

typedef struct {
    /* 0x00 */ Vec3F a;
    /* 0x0C */ Vec3F b;
    /* 0x18 */ s32 unk18;
} CarPoint; // size = 0x1C

typedef struct {
    /* 0x00 */ s16 type;
    /* 0x02 */ u16 unk2;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ Vec3F normal;
    /* 0x14 */ u8 pad14[0x20 - 0x14];
    /* 0x20 */ u16 unk20;
    /* 0x22 */ s16 unk22;
    /* 0x24 */ f32 unk24;
} CarColl; // size = 0x28

// an object of the dynamics module (uvdyn_rom.o) touched by a collision (func_motn_08FD4)
typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ u8 pad10[0x14 - 0x10];
    /* 0x14 */ u8 unk14[0x3C - 0x14];
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8 pad40[0x50 - 0x40];
    /* 0x50 */ s32 surface;
} DynCollObj;

// a collision record of the dynamics module passed to the car's collision callback
typedef struct {
    /* 0x00 */ DynCollObj *obj;
    /* 0x04 */ u8 pad4[0x8 - 0x4];
    /* 0x08 */ s32 unk8;
    /* 0x0C */ u16 unkC;
    /* 0x0E */ u8 padE[0x14 - 0xE];
    /* 0x14 */ f32 unk14;
    /* 0x18 */ u8 pad18[0x20 - 0x18];
    /* 0x20 */ f32 unk20;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
    /* 0x2C */ Vec3F unk2C;
    /* 0x38 */ u8 pad38[0x6C - 0x38];
    /* 0x6C */ f32 unk6C;
} DynColl;

typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ Vec3F pos;
} CarContact; // size = 0x10

// a wheel touching something (func_motn_057E4, func_motn_0C7DC)
typedef struct {
    /* 0x00 */ s32 wheel;
    /* 0x04 */ Vec3F normal;
} CarWheelRef; // size = 0x10

// a ground contact (func_motn_0B4EC, func_motn_12B14)
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ u8 pad6[2];
    /* 0x08 */ Vec3F unk8;
    /* 0x14 */ u16 unk14;
    /* 0x16 */ s16 unk16;
} CarGround; // size = 0x18

typedef CarContact Hit2;

typedef struct {
    /* 0x00 */ s32 id;
    /* 0x04 */ u16 type;
} Hit;


struct Car;

// the car's animation state of caranim.o (cara), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0xC];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ u8 pad10[0x20 - 0x10];
    /* 0x020 */ s32 unk20;
    /* 0x024 */ u8 pad24[0x246 - 0x24];
    /* 0x246 */ u8 unk246;
    /* 0x247 */ u8 pad247[0x3FC - 0x247];
    /* 0x3FC */ f32 unk3FC;
    /* 0x400 */ f32 unk400;
    /* 0x404 */ u8 pad404[0x424 - 0x404];
    /* 0x424 */ f32 unk424;
    /* 0x428 */ f32 unk428;
    /* 0x42C */ f32 unk42C;
    /* 0x430 */ u8 pad430[0x454 - 0x430];
    /* 0x454 */ f32 unk454;
    /* 0x458 */ f32 unk458;
} CarAnim;

// a surface type of caranim.o (cara slot 0x2C)
typedef struct {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ u8 pad8[0xC - 0x8];
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 padE[0x12 - 0xE];
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
} Surface;

// a camera of cam.o, fields used here
typedef struct {
    /* 0x000 */ s16 chan;
    /* 0x002 */ u8 pad2[0x15C - 0x2];
    /* 0x15C */ f32 unk15C;
} Camera;

// an object a car hit (func_motn_09734)
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s32 shape;
    /* 0x08 */ u8 pad8[0x20 - 0x8];
    /* 0x20 */ f32 speed;
    /* 0x24 */ u8 pad24[0xE0 - 0x24];
    /* 0xE0 */ Vec3F unkE0;
    /* 0xEC */ u8 padEC[0xF8 - 0xEC];
    /* 0xF8 */ Vec3F unkF8;
} CarHitObj;

// a player of plyr.o (the car object is the first field)
typedef struct {
    /* 0x00 */ struct Car *car;
    /* 0x04 */ CarAnim *anim;
    /* 0x08 */ void *snd;
    /* 0x0C */ Camera *cam;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 idx;
    /* 0x18 */ s32 dobj;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 pad1E[0x38 - 0x1E];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ u16 unk3C;
    /* 0x3E */ u8 pad3E[0x44 - 0x3E];
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ u8 pad4C[0x58 - 0x4C];
    /* 0x58 */ s32 unk58;
    /* 0x5C */ u8 pad5C[0x64 - 0x5C];
    /* 0x64 */ s32 unk64;
} Player;

// the object a car is linked to (car field 0x710)
typedef struct {
    /* 0x00 */ u8 pad0[0x70];
    /* 0x70 */ f64 unk70;
    /* 0x78 */ u8 pad78[0x84 - 0x78];
    /* 0x84 */ s32 unk84;
} CarLink;

// a model object of uvmodel_rom.o (MODL)
typedef struct {
    /* 0x00 */ u8 pad0[0x30];
    /* 0x30 */ Mtx4F mtx;
} ModelObj;

typedef struct {
    s32 unk0;
    u8 voice;
    u8 pad5[3];
} SoundHandle;

typedef struct DynGroupEntry DynGroupEntry;

// a bounding sphere of the dynamics module (uvdyn_rom.o slot 0xD4)
typedef struct {
    Vec3F c;
    f32 r;
} DynSphere;

typedef struct {
    s32 unk0;
} DynWord;

typedef struct Wheel {
    /* 0x000 */ u16 unk0;
    /* 0x002 */ u16 unk2;
    /* 0x004 */ u16 unk4;
    /* 0x006 */ u16 unk6;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec3F unkC;
    /* 0x018 */ f32 unk18;
    /* 0x01C */ f32 unk1C;
    /* 0x020 */ f32 unk20;
    /* 0x024 */ f32 unk24;
    /* 0x028 */ f32 unk28;
    /* 0x02C */ f32 unk2C;
    /* 0x030 */ Vec3F pos;
    /* 0x03C */ Vec3F unk3C;
    /* 0x048 */ f32 unk48;
    /* 0x04C */ Vec3F unk4C;
    /* 0x058 */ f32 m1[3][3];
    /* 0x07C */ Vec3F unk7C;
    /* 0x088 */ Vec3F unk88;
    /* 0x094 */ f32 m2[3][3];
    /* 0x0B8 */ IsctSeg seg; // ground probe segment (func_motn_0FE84; flags set by func_motn_05D7C)
    /* 0x0D4 */ IsctHit hit;
    /* 0x12C */ u16 unk12C;
    /* 0x12E */ u8 pad12E[0x130 - 0x12E];
} Wheel; // size = 0x130

// the car object (func_motn_01B74 copies 0x1294 bytes)
typedef struct Car {
    /* 0x0000 */ CarHist hist[10];
    /* 0x00F0 */ f32 histTimer;
    /* 0x00F4 */ s32 histIdx;
    /* 0x00F8 */ s32 unkF8;
    /* 0x00FC */ u8 padFC[0x100 - 0xFC];
    /* 0x0100 */ TrackPos trackPos;
    /* 0x0110 */ u8 unk110;
    /* 0x0111 */ u8 unk111;
    /* 0x0112 */ u8 pad112[0x114 - 0x112];
    /* 0x0114 */ f32 unk114;
    /* 0x0118 */ s32 unk118;
    /* 0x011C */ s16 unk11C;
    /* 0x011E */ u8 pad11E[0x120 - 0x11E];
    /* 0x0120 */ f32 unk120;
    /* 0x0124 */ f32 unk124;
    /* 0x0128 */ Wheel wheels[4];
    /* 0x05E8 */ Mtx4F mtx;
    /* 0x0628 */ u8 pad628[0x62C - 0x628];
    /* 0x062C */ Mtx4F unk62C;
    /* 0x066C */ f32 unk66C;
    /* 0x0670 */ f32 unk670;
    /* 0x0674 */ f32 unk674;
    /* 0x0678 */ f32 unk678;
    /* 0x067C */ f32 unk67C;
    /* 0x0680 */ f32 unk680;
    /* 0x0684 */ f32 unk684;
    /* 0x0688 */ s32 unk688;
    /* 0x068C */ f32 unk68C;
    /* 0x0690 */ f32 unk690;
    /* 0x0694 */ f32 unk694;
    /* 0x0698 */ f32 unk698;
    /* 0x069C */ f32 unk69C;
    /* 0x06A0 */ f32 unk6A0;
    /* 0x06A4 */ f32 unk6A4;
    /* 0x06A8 */ u8 pad6A8[0x6AC - 0x6A8];
    /* 0x06AC */ f32 unk6AC;
    /* 0x06B0 */ f32 unk6B0;
    /* 0x06B4 */ f32 unk6B4;
    /* 0x06B8 */ f32 unk6B8;
    /* 0x06BC */ u16 unk6BC;
    /* 0x06BE */ u16 unk6BE;
    /* 0x06C0 */ u16 unk6C0;
    /* 0x06C2 */ u8 pad6C2[0x6C4 - 0x6C2];
    /* 0x06C4 */ f32 unk6C4;
    /* 0x06C8 */ f32 unk6C8;
    /* 0x06CC */ f32 unk6CC;
    /* 0x06D0 */ u8 pad6D0[0x6D4 - 0x6D0];
    /* 0x06D4 */ f32 unk6D4;
    /* 0x06D8 */ s32 unk6D8;
    /* 0x06DC */ f32 unk6DC;
    /* 0x06E0 */ f32 unk6E0;
    /* 0x06E4 */ f32 unk6E4;
    /* 0x06E8 */ f32 unk6E8;
    /* 0x06EC */ f32 unk6EC;
    /* 0x06F0 */ f32 unk6F0;
    /* 0x06F4 */ f32 unk6F4;
    /* 0x06F8 */ u16 unk6F8;
    /* 0x06FA */ u16 unk6FA;
    /* 0x06FC */ f32 unk6FC;
    /* 0x0700 */ f32 unk700;
    /* 0x0704 */ f32 unk704;
    /* 0x0708 */ CarParams *params;
    /* 0x070C */ u16 unk70C;
    /* 0x070E */ u8 unk70E;
    /* 0x070F */ u8 pad70F[0x710 - 0x70F];
    /* 0x0710 */ CarLink *unk710;
    /* 0x0714 */ f32 unk714;
    /* 0x0718 */ f32 unk718;
    /* 0x071C */ CarPoint unk71C[13];
    /* 0x0888 */ s16 unk888[13];
    /* 0x08A2 */ u8 pad8A2[0x8A4 - 0x8A2];
    /* 0x08A4 */ f32 unk8A4[6];
    /* 0x08BC */ f32 unk8BC;
    /* 0x08C0 */ f32 unk8C0;
    /* 0x08C4 */ f32 unk8C4;
    /* 0x08C8 */ f32 unk8C8;
    /* 0x08CC */ f32 unk8CC;
    /* 0x08D0 */ f32 unk8D0;
    /* 0x08D4 */ u16 unk8D4;
    /* 0x08D6 */ u8 pad8D6[0x8D8 - 0x8D6];
    /* 0x08D8 */ Vec3F unk8D8;
    /* 0x08E4 */ f32 unk8E4;
    /* 0x08E8 */ Vec3F unk8E8;
    /* 0x08F4 */ f32 unk8F4;
    /* 0x08F8 */ Vec3F unk8F8;
    /* 0x0904 */ f32 unk904;
    /* 0x0908 */ s32 unk908;
    /* 0x090C */ s32 unk90C;
    /* 0x0910 */ s32 unk910;
    /* 0x0914 */ s32 unk914;
    /* 0x0918 */ s32 unk918;
    /* 0x091C */ f32 unk91C;
    /* 0x0920 */ Vec3F unk920;
    /* 0x092C */ Vec3F unk92C;
    /* 0x0938 */ Vec3F unk938;
    /* 0x0944 */ Mtx4F unk944;
    /* 0x0984 */ Vec3F vel;
    /* 0x0990 */ Vec3F unk990;
    /* 0x099C */ Vec3F unk99C;
    /* 0x09A8 */ Vec3F unk9A8;
    /* 0x09B4 */ u8 pad9B4[0x9C0 - 0x9B4];
    /* 0x09C0 */ Vec3F unk9C0;
    /* 0x09CC */ Vec3F unk9CC;
    /* 0x09D8 */ Vec3F unk9D8;
    /* 0x09E4 */ Vec3F unk9E4;
    /* 0x09F0 */ Vec3F unk9F0;
    /* 0x09FC */ Vec3F unk9FC;
    /* 0x0A08 */ f32 unkA08;
    /* 0x0A0C */ Vec3F unkA0C[4];
    /* 0x0A3C */ s16 unkA3C;
    /* 0x0A3E */ s16 unkA3E;
    /* 0x0A40 */ CarColl unkA40[26];
    /* 0x0E50 */ s16 unkE50;
    /* 0x0E52 */ s16 unkE52;
    /* 0x0E54 */ CarGround unkE54[26];
    /* 0x10C4 */ u16 unk10C4;
    /* 0x10C6 */ u8 pad10C6[0x10C8 - 0x10C6];
    /* 0x10C8 */ Vec3F unk10C8;
    /* 0x10D4 */ Vec3F unk10D4;
    /* 0x10E0 */ u16 unk10E0;
    /* 0x10E2 */ u16 unk10E2;
    /* 0x10E4 */ u16 unk10E4[4];
    /* 0x10EC */ CarContact unk10EC[4];
    /* 0x112C */ u16 unk112C;
    /* 0x112E */ u16 unk112E;
    /* 0x1130 */ u16 unk1130;
    /* 0x1132 */ u8 pad1132[0x1134 - 0x1132];
    /* 0x1134 */ CarWheelRef unk1134[4];
    /* 0x1174 */ u8 pad1174[0x1248 - 0x1174];
    /* 0x1248 */ Vec3F unk1248;
    /* 0x1254 */ f32 unk1254;
    /* 0x1258 */ f32 unk1258;
    /* 0x125C */ u16 unk125C;
    /* 0x125E */ u8 pad125E[0x1260 - 0x125E];
    /* 0x1260 */ f32 unk1260;
    /* 0x1264 */ f32 unk1264;
    /* 0x1268 */ f32 unk1268;
    /* 0x126C */ Player *player;
    /* 0x1270 */ Vec3F unk1270;
    /* 0x127C */ s32 unk127C;
    /* 0x1280 */ f32 unk1280;
    /* 0x1284 */ u16 unk1284;
    /* 0x1286 */ u16 unk1286;
    /* 0x1288 */ s16 unk1288;
    /* 0x128A */ u8 pad128A[0x128C - 0x128A];
    /* 0x128C */ f32 unk128C;
    /* 0x1290 */ u16 unk1290;
    /* 0x1292 */ u8 pad1292[0x1294 - 0x1292];
} Car; // size = 0x1294

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x20];
    /* 0x0020 */ s32 unk20;
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ u8 pad28[0x40 - 0x28];
    /* 0x0040 */ s32 unk40;
    /* 0x0044 */ s32 unk44;
    /* 0x0048 */ u8 pad48[0x7C - 0x48];
    /* 0x007C */ f32 unk7C;
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x88 - 0x84];
    /* 0x0088 */ s16 unk88;
    /* 0x008A */ u8 pad8A[0x90 - 0x8A];
    /* 0x0090 */ s32 unk90; // dynamics group
    /* 0x0094 */ u8 pad94[0xA4 - 0x94];
    /* 0x00A4 */ s32 unkA4; // game mode
    /* 0x00A8 */ u8 padA8[0xB0 - 0xA8];
    /* 0x00B0 */ s32 unkB0;
    /* 0x00B4 */ u8 padB4[0x6F74 - 0xB4];
    /* 0x6F74 */ s32 unk6F74;
    /* 0x6F78 */ u8 pad6F78[0x6FAD - 0x6F78];
    /* 0x6FAD */ u8 unk6FAD;
} GameState;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x30 / 4];
    void (*unk30)(s32 id, s32 flags);
    void *unk34;
    void (*unk38)(s32 id, s32 flags);
} DobjInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x5C / 4];
    void (*unk5C)(u8 id);
} EmitInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Mtx4F *dst, Mtx4F *src);
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void (*unk10)(Mtx4F *dst, Mtx4F *src);
    void *unk14[(0x1C - 0x14) / 4];
    void (*identity)(Mtx4F *m);
    void (*unk20)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
    void *unk24;
    void (*rotate)(Mtx4F *m, f32 angle, char axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34;
    void (*unk38)(Mtx4F *dst, Mtx4F *src);
    void *unk3C;
    void (*unk40)(Mtx4F *dst, Mtx4F *src);
    void *unk44;
    void (*unk48)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unk4C[(0x64 - 0x4C) / 4];
    void (*unk64)(Mtx4F *m, Vec3F *axis, f32 s, f32 c);
    void (*push)(Mtx4F *m, u16 flags);
    void *unk6C;
    void (*pop)(void);
    void *unk74[(0xB0 - 0x74) / 4];
    void (*unkB0)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unkB4[(0xBC - 0xB4) / 4];
    void (*unkBC)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
} FmtxInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00;
    void (*unk04)(s32 fontId);
    void *unk08;
    void (*unk0C)(u8 r, u8 g, u8 b, u8 a);
} FontInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
    void (*unk10)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    s16 (*vtx)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*beginPoly)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*endPoly)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 flags);
    void *unk14[(0x3C - 0x14) / 4];
    void (*unk3C)(void);
    void *unk40[(0x50 - 0x40) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00;
    void (*set)(Vec3F *v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F *dst, Vec3F *src);
    f32 (*length)(Vec3F *v);
    void *unk10[(0x18 - 0x10) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *dst, Vec3F *src);
    void *unk20;
    void (*cross)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*add)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void *unk2C[(0x34 - 0x2C) / 4];
    void (*sub)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*mul)(Vec3F *dst, Vec3F *a, f32 s);
} FvecInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32 x);
    f32 (*sinF)(f32 x);
    f32 (*cosF)(f32 x);
    void *unk10[(0x24 - 0x10) / 4];
    f32 (*atan2F)(f32 y, f32 x);
    void *unk28[(0x34 - 0x28) / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 mode, Mtx4F *m, Mtx4F *inv, Vec3F *vel, Vec3F *av, Vec3F *rot, Vec3F *av0, Vec3F *rot0,
                  f32 dt);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(f32 **a, s32 n, s32 *indx, f32 *d);
    void (*unk28)(f32 **a, s32 n, s32 *indx, f32 *b);
    void *unk2C[(0x3C - 0x2C) / 4];
    s32 (*unk3C)(void);
    void *unk40;
    void (*unk44)(s32 veh);
    void (*unk48)(s32 veh, s32 which, f32 value);
    f32 (*unk4C)(s32 veh, s32 which);
    void (*unk50)(s32 veh, s32 which, Vec3F v);
    void *unk54;
    void (*unk58)(s32 veh, s32 which, Vec3F *out);
    void (*unk5C)(s32 veh, s32 which, Mtx4F *m);
    void *unk60;
    void (*unk64)(s32 veh, s32 which, Mtx4F *out);
    void (*unk68)(s32 veh, f32 *box);
    void *unk6C;
    void (*unk70)(s32 veh, s32 grp);
    void *unk74;
    void (*unk78)(s32 veh, s32 shape);
    void *unk7C[(0xA0 - 0x7C) / 4];
    void (*unkA0)(s32 veh, s32 which, void *cb, void *arg);
    void *unkA4[(0xB4 - 0xA4) / 4];
    u16 (*unkB4)(s32 veh, Vec3F *v, f32 *a, f32 *b);
    void *unkB8;
    s32 (*unkBC)(s32 veh);
    void (*unkC0)(s32 veh, u16 i, s32 *arg2, s32 *arg3, u16 *arg4, Vec3F *arg5, s32 *arg6, s32 *arg7);
    u16 (*unkC4)(s32 veh);
    s32 (*unkC8)(s32 veh, u16 i, s32 *id, u16 *type, DynWord *w);
    void *unkCC;
    DynGroupEntry *(*unkD0)(s32 veh, u16 i, u16 j);
    void (*unkD4)(s32 veh, DynSphere *s, u8 force);
    s32 (*unkD8)(s32 veh, IsctHit *hit);
    s32 (*unkDC)(s32 veh);
    void *unkE0[(0xEC - 0xE0) / 4];
    s32 (*unkEC)(void);
    void *unkF0;
    void (*unkF4)(s32 shape);
    s32 (*unkF8)(s32 shape);
    void (*unkFC)(s32 shape, s32 which, f32 value);
    void *unk100;
    void (*unk104)(s32 shape, s32 isct);
    void *unk108[(0x110 - 0x108) / 4];
    void (*unk110)(s32 shape, s32 which, void *cb, void *arg);
} UdynInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 idx, s32 terraId);
    void *unk0C[(0x1C - 0xC) / 4];
    s32 (*unk1C)(s32 terraId, u32 surfaceId);
    void *unk20[(0x48 - 0x20) / 4];
    s32 (*unk48)(s32 terraId, s32 surface);
    void *unk4C[(0x78 - 0x4C) / 4];
    void (*unk78)(u32 soid, s32 part, Mtx4F *src);
    void (*unk7C)(u32 soid, ...);
    void (*unk80)(u32 soid, s32 part, Mtx4F *dst);
    void *unk84[(0x98 - 0x84) / 4];
    void (*unk98)(u32 soid, ...);
    void (*unk9C)(u32 soid, s32 flags);
    s32 (*unkA0)(u32 soid);
} TerrInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*eval)(Graph *g, f32 x);
} GrphInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void *unk08;
    void (*unk0C)(s32 obj, s32 which, f32 value);
    void *unk10[(0x2C - 0x10) / 4];
    void (*unk2C)(s32 obj, s32 shape);
    void *unk30;
    s32 (*unk34)(s32 obj);
    void *unk38[(0x44 - 0x38) / 4];
    void (*unk44)(s32 mode, u16 start, u16 end, void *prims, s32 *ids);
    void *unk48[(0x50 - 0x48) / 4];
    s32 (*unk50)(IsctSeg *seg, s32 mask, s32 dobj, s32 arg3, IsctHit *hit);
    s32 (*unk54)(Vec3F *from, Vec3F *to, s32 arg2, s32 mask, s32 dobj, s32 arg5, IsctHit *hit);
    void *unk58[(0x60 - 0x58) / 4];
    void (*unk60)(u16 count, s32 *list);
    void *unk64[(0x84 - 0x64) / 4];
    s32 (*unk84)(s32 arg0, s32 arg1, u16 arg2);
    void (*unk88)(s32 obj, u8 flags);
    void *unk8C;
    void (*unk90)(IsctHit *hit, Mtx4F *m);
    void *unk94[(0xA0 - 0x94) / 4];
    s32 (*unkA0)(s32 *surface, f32 *height, Vec3F *normal, Vec3F *pos, s32 dobj, s32 terraId, s32 mask,
                 f32 top);
    s32 (*unkA4)(s32 *surface, f32 *height, Vec3F *normal, s32 mask, Vec3F *pos, s32 terraId);
    s32 (*unkA8)(Vec3F *pos, s32 mask, s32 terraId, s32 dobj, IsctHit *hit);
    void *unkAC[(0xBC - 0xAC) / 4];
    s32 (*unkBC)(Vec3F *box, Vec3F *p);
    s32 (*unkC0)(Mtx4F *m, f32 x, f32 y, Vec3F *n);
    void *unkC4;
    s32 (*unkC8)(void);
    void *unkCC[(0xD8 - 0xCC) / 4];
    void (*unkD8)(s32 shape, CarPoint *seg, s32 mode);
} IsctInterface;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00;
    u8 (*unk04)(s32 textureId);
} TextInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    s16 (*unk08)(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 pitch);
    u8 (*unk0C)(s16 sound, s32 arg1, f32 vol, s32 arg3);
    void *unk10[(0x44 - 0x10) / 4];
    void (*unk44)(s32 level);
    f32 (*unk48)(void);
    f32 (*unk4C)(void);
    void *unk50[(0xCC - 0x50) / 4];
    void (*unkCC)(SoundHandle *h);
    void *unkD0[(0xE4 - 0xD0) / 4];
    void (*unkE4)(s32 sound);
    void *unkE8;
    void (*unkEC)(s32 sound);
} SndInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(Camera *cam, s32 mode);
    void (*unk14)(Camera *cam);
    void *unk18[(0x20 - 0x18) / 4];
    void (*unk20)(Camera *cam, ...);
} CamInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x8 / 4];
    f32 (*unk08)(f32 target, f32 cur, f32 rate);
    void *unk0C[(0x18 - 0xC) / 4];
    void (*unk18)(Vec3F *up, Mtx4F *m);
    void *unk1C[(0x38 - 0x1C) / 4];
    void (*unk38)(Mtx4F *m, f32 a, f32 b, f32 c);
    void (*unk3C)(Mtx4F *m, f32 *tx, f32 *ty, f32 *tz, f32 *rz, f32 *rx, f32 *ry);
    void *unk40[(0x54 - 0x40) / 4];
    f32 (*unk54)(f32 x, f32 max, f32 min);
    f32 (*unk58)(f32 deg);
    void *unk5C[(0x68 - 0x5C) / 4];
    f32 (*unk68)(f32 y, f32 x);
    void *unk6C[(0xDC - 0x6C) / 4];
    f32 (*unkDC)(f32 x);
    void *unkE0[(0x110 - 0xE0) / 4];
    f32 (*unk110)(Vec3F *a, Vec3F *b);
    void *unk114[(0x120 - 0x114) / 4];
    f32 (*unk120)(void);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    s8 pad0[8];
    s8 unk8;
} Scene;

typedef struct {
    void *unk00[0x2C / 4];
    Scene *cur;
} ScenInterface;

// interface table of smack.o (smak)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unk0C)(s32 obj, Vec3F *v, Player *pl);
    s32 (*unk10)(s32 id);
    s32 (*unk14)(s32 id);
} SmakInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00[0x38 / 4];
    s32 (*unk38)(s32 id);
    void (*unk3C)(void);
    void *unk40[(0x4C - 0x40) / 4];
    void (*unk4C)(s32);
} AimdInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(TrackPos *pos, f32 dist, Vec3F *p);
    TrackId (*unk0C)(TrackPos *pos, Vec3F *p, Vec3F *up);
    void (*unk10)(TrackPos *pos);
    void *unk14[(0x44 - 0x14) / 4];
    void (*unk44)(TrackPos *pos, f32 *heading, f32 *slope);
    void *unk48[(0x68 - 0x48) / 4];
    void (*unk68)(TrackPos *pos);
    void *unk6C[(0x74 - 0x6C) / 4];
    void (*unk74)(Mtx4F *m, TrackPos *pos);
} TdtaInterface;

// interface table of splash.o (spla)
typedef struct {
    void *unk00;
    CarLink *(*unk04)(Mtx4F *mtx, f32 scale, s32 ripples);
} SplaInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s16 kind, f32 speed);
    void *unk20[(0x34 - 0x20) / 4];
    void (*unk34)(void *cs, s32 idx);
    void (*unk38)(s32 idx);
} CaudInterface;

// interface table of expl.o (expl)
typedef struct {
    void *unk00;
    void (*unk04)(Vec3F *pos, f32 radius);
} ExplInterface;

// interface table of piece.o (piec)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 dobj, s32, Vec3F *v, f32, f32, s32);
} PiecInterface;

// interface table of battle.o (batl)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(Player *pl);
} BatlInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(CarAnim *anim);
    void *unk10;
    void (*unk14)(CarAnim *anim, ...);
    void (*unk18)(CarAnim *anim, void *arg);
    void *unk1C[(0x2C - 0x1C) / 4];
    Surface *(*unk2C)(u16 id);
    void *unk30[(0x48 - 0x30) / 4];
    void (*unk48)(s32, CarAnim *anim);
} CaraInterface;

// interface table of rumble.o (rumb)
typedef struct {
    void *unk00;
    void (*unk04)(s32 port, f32 level, f32 strength, f32 duration);
} RumbInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x2C / 4];
    s32 (*unk2C)(f32 x, f32 y, f32 z, ModelObj *obj);
    u8 (*unk30)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, ModelObj *box, f32 *t0, f32 *t1, s16 *face0,
                s16 *face1);
} ModlInterface;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00[0x18 / 4];
    Player *(*unk18)(s32 idx);
    s32 (*unk1C)(s32 port);
} PlyrInterface;

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern ModlInterface *D_80025C10; // uvmodel_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern TextInterface *D_80025C20; // uvtexture_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern DgeoInterface *D_80025C38; // uvdgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern UdynInterface *D_80025C54; // uvdyn_rom.o
extern GrphInterface *D_80025C68; // uvgrph_rom.o
extern IsctInterface *D_80025C6C; // uvisect_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern CamInterface *D_80025C7C;  // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern SmakInterface *D_80025CA4; // smack.o
extern PiecInterface *D_80025CA8; // piece.o
extern AimdInterface *D_80025CAC; // ai.o
extern TdtaInterface *D_80025CB0; // tdata.o
extern SplaInterface *D_80025CC0; // splash.o
extern CaudInterface *D_80025CC4; // caraudio.o
extern ExplInterface *D_80025CD0; // expl.o
extern BatlInterface *D_80025CD8; // battle.o
extern RumbInterface *D_80025CE8; // rumble.o
extern GameState D_80025CF0;
extern u8 D_8002CC98;

// .data, in definition order (= ROM order). The local aggregate initialisers of func_motn_066E4,
// 08254, 11C64 and 12F38 become anonymous .data objects at their function's place, the two zero
// values of func_motn_0FE84 are defined just above it, and the module descriptor is defined last.
f32 D_motn_D00000 = 100.0f;
f32 D_motn_D00004 = 60.0f;
f32 D_motn_D00008 = 0.7f;
f32 D_motn_D0000C = 2000.0f;
f32 D_motn_D00010 = 3.0f;
f32 D_motn_D00014 = 0.07f;
f32 D_motn_D00018 = 5.0f;
f32 D_motn_D0001C = 15.0f;
s32 D_motn_D00020 = 1;
s32 D_motn_D00024 = 1;
u8 D_motn_D00028 = 0;
u16 D_motn_D0002C = 0;
// the default car parameters, copied into each new car (func_motn_002EC)
CarParams D_motn_D00030 = {
    0.68f, 0.68f, 1.282f, 1.388f, 0.35f, 0.33f, 1690.0f, { 0.27f, 1.6f, 2.5f },
    4.0f, 20.0f, 20.0f, 20.0f, 10.0f, 0.07f, 0.2f, 0.5f,
    2.3f, -2.2f, -0.2f, 0.9f,
    400.0f, 1.0f, 30.0f, 50000.0f, 3500.0f, 0.3f, 0.3f, 300.0f, 600.0f, 30000.0f, 2200.0f, 8000.0f,
    0.55f, 3.2f, 3.0f, 0.0f, 0.3f, 30.0f, 0.02f,
    { 0.98f, 1.828f, 0.0f }, { 0.517f, 0.419f, 1.05f }, { 0.98f, -1.928f, 0.0f },
    { 0.469f, -0.824f, 1.056f }, { 0.0f, 0.003f, -0.35f },
    1.15f, 1.15f, 7.0f, 2.0f, 0.1f, 1.5f, 3.0f, 1.0f, 1.0f, 1.0f, 0.3f,
    4.5f, 1.0f, 0.65f, 0.22f,
    20.0f, 2000.0f, 0.008f, 3500.0f, 2500.0f, 500.0f, 8250.0f, 7000.0f, 7500.0f,
    { 7000.0f, 7000.0f, 7000.0f, 7000.0f },
    1.0f, 3.0f, 1.0f, 1.0f, 0.5f, 1.0f, 5, { -3.0f, 0.0f }, { 5.0f, 2.8f, 2.2f, 1.8f, 1.4f },
    2.0f,
};
// response curves evaluated with the graph module
Graph D_motn_D001E0 = { 4, { { 0.0f, 50.0f }, { 20.0f, 10.0f }, { 40.0f, 10.0f }, { 60.0f, 4.0f } } };
Graph D_motn_D00284 = { 6, { { 0.0f, 20.0f }, { 10.0f, 25.0f }, { 20.0f, 30.0f }, { 30.0f, 32.5f },
                             { 35.0f, 33.0f }, { 90.0f, 35.0f } } };
Graph D_motn_D00328 = { 7, { { 1.0f, 35.0f }, { 10.0f, 21.0f }, { 20.0f, 12.0f }, { 40.0f, 5.5f },
                             { 60.0f, 3.5f }, { 80.0f, 2.0f }, { 100.0f, 1.5f } } };
Graph D_motn_D003CC = { 7, { { 1.0f, 35.0f }, { 10.0f, 35.0f }, { 20.0f, 30.0f }, { 40.0f, 10.0f },
                             { 60.0f, 6.0f }, { 80.0f, 4.0f }, { 100.0f, 2.0f } } };
Graph D_motn_D00470 = { 5, { { 0.0f, 0.0f }, { 0.7f, 0.25f }, { 0.8f, 0.8f }, { 0.9f, 1.2f },
                             { 1.0f, 1.0f } } };
Graph D_motn_D00514 = { 3, { { 0.0f, 1.25f }, { 10.0f, 2.25f }, { 100.0f, 2.25f } } };
Graph D_motn_D005B8 = { 3, { { 0.0f, 1.75f }, { 10.0f, 2.75f }, { 100.0f, 2.75f } } };
Graph D_motn_D0065C = { 9, { { -1.0f, -1.0f }, { -0.75f, -0.63f }, { -0.5f, -0.33f }, { -0.25f, -0.13f },
                             { 0.0f, 0.0f }, { 0.25f, 0.13f }, { 0.5f, 0.33f }, { 0.75f, 0.63f },
                             { 1.0f, 1.0f } } };
Graph D_motn_D00700 = { 8, { { 0.0f, 0.22f }, { 2.0f, 0.44f }, { 4.0f, 0.63f }, { 6.0f, 0.77f },
                             { 8.0f, 0.86f }, { 10.0f, 0.91f }, { 12.0f, 0.97f }, { 16.0f, 1.0f } } };
Graph D_motn_D007A4 = { 10, { { 1000.0f, 550.0f }, { 2000.0f, 560.0f }, { 3000.0f, 565.0f },
                              { 4000.0f, 580.0f }, { 5000.0f, 595.0f }, { 5500.0f, 600.0f },
                              { 6000.0f, 595.0f }, { 7000.0f, 570.0f }, { 7500.0f, 500.0f },
                              { 8000.0f, 0.0f } } };
Graph D_motn_D00848 = { 10, { { 500.0f, 0.0f }, { 1000.0f, -20.0f }, { 2000.0f, -42.5f },
                              { 3000.0f, -51.5f }, { 4000.0f, -62.5f }, { 5000.0f, -87.5f },
                              { 6000.0f, -127.5f }, { 7000.0f, -183.5f }, { 8000.0f, -256.5f },
                              { 10000.0f, -256.5f } } };
Graph D_motn_D008EC = { 3, { { 0.0f, 1.0f }, { 20.0f, 1.0f }, { 70.0f, 0.5f } } };
u16 D_motn_D00990 = 1;
u16 D_motn_D00994 = 1;

// .bss, in ROM order (statics are placed in the order of their first declaration)
static s32 D_motn_B00000; // never referenced
static CaraInterface *D_motn_B00004;
static PlyrInterface *D_motn_B00008;
static SoundHandle D_motn_B00010;
static SoundHandle D_motn_B00018;
static SoundHandle D_motn_B00020;
static SoundHandle D_motn_B00028;
static SoundHandle D_motn_B00030;
static s32 D_motn_B00038;
static Vec3F D_motn_B00040[2];
static Vec3F D_motn_B00058[2];
static u8 D_motn_B00070;
static u8 D_motn_B00071;
static s32 D_motn_B00078[4];
static f32 **D_motn_B00088;
static f32 *D_motn_B0008C;
static Car *D_motn_B00090;
static u32 D_motn_B00098[8];
static f32 D_motn_B000B8[8];
static f32 D_motn_B000D8[8];
static f32 D_motn_B000F8[4][4];
static f32 D_motn_B00138[4][4];

void func_motn_00F54(Car *car, Vec3F *pos, f32 heading, f32 speed);
void func_motn_013B0(Car *car);
void func_motn_017E4(Car *car);
void func_motn_00748(Car *car, s32 type);
void func_motn_05D7C(Car *car, Wheel *w, u16 idx);
void func_motn_06C30(Car *car);
void func_motn_12748(Car *car);
void func_motn_0C7DC(Car *car);
void func_motn_039BC(Car *car);
void func_motn_03DA4(Car *car, CollRef *ref, s32 id);
void func_motn_098B8(Car *car, IsctHit *hit);
void func_motn_08EF8(Car *car, Vec3F *out, CollRef *c);
void func_motn_09AD4(Car *car, IsctHit *hit);
void func_motn_09B3C(Car *car);
void func_motn_12E44(Car *car);
void func_motn_0424C(Car *car);
void func_motn_055BC(Wheel *w);
void func_motn_05EBC(f32 len, f32 width, s16 r, s16 g, s16 b);
void func_motn_061FC(f32 load, f32 fx, f32 fy, f32 fz, f32 x, f32 y);
void func_motn_056A0(Car *car, Wheel *w, Vec3F *out);
void func_motn_066E4(Car *car);
void func_motn_06A58(Car *car);
void func_motn_11C64(Car *car, u16 mode, Mtx4F *m, f32 *h);
s32 func_motn_0BBE0(Vec3F *v, Vec3F *d, f32 maxH, f32 maxV);
void func_motn_130E4(Car *car, Vec3F *pos, u16 explode);
void func_motn_14BB0(Car *car, IsctHit *hit);
void func_motn_154B8(Car *car, u32 soid, Vec3F *point);
void func_motn_15954(void);
f32 func_motn_15828(f32 x, s32 which);
void func_motn_15878(void);

// the interface table of this module (motn), filled by the entry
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
} MotnInterface;

void func_motn_00278(void);
Car *func_motn_002EC(Player *pl, Mtx4F *m, u16 arg2, f32 dist);
void func_motn_00D74(Car *car, f32 speed);
void func_motn_0130C(Car *car, f32 speed);
void func_motn_01B74(Car *dst, Car *src);
void func_motn_01B94(Car *car, s32 gas, u32 brake, s32 hand, f32 steer, s32 shift, s32 reverse);
void func_motn_04BF0(Car *car, Mtx4F *m);
void func_motn_05540(Car *car);
void func_motn_05720(Car *car, Wheel *w, Vec3F *out);
void func_motn_05E5C(s32 arg0);
void func_motn_05E64(void);
void func_motn_14774(Car *car);
void func_motn_14A68(s32 arg0);
void func_motn_14A70(Car *car);
void func_motn_151CC(void);
u16 func_motn_15870(Car *car);

void func_motn_00000(MotnInterface *iface) {
    u16 i;

    uvFtSetCurrent(iface);
    iface->unk04 = (void *)func_motn_002EC;
    iface->unk08 = (void *)func_motn_00748;
    iface->unk0C = (void *)func_motn_00D74;
    iface->unk10 = (void *)func_motn_00F54;
    iface->unk14 = (void *)func_motn_0130C;
    iface->unk18 = (void *)func_motn_01B74;
    iface->unk1C = (void *)func_motn_01B94;
    iface->unk20 = (void *)func_motn_04BF0;
    iface->unk24 = (void *)func_motn_05540;
    iface->unk00 = (void *)func_motn_00278;
    iface->unk28 = (void *)func_motn_056A0;
    iface->unk50 = (void *)func_motn_15828;
    iface->unk2C = (void *)func_motn_05720;
    iface->unk54 = (void *)func_motn_15870;
    iface->unk30 = (void *)func_motn_05E5C;
    iface->unk34 = (void *)func_motn_05E64;
    iface->unk38 = (void *)func_motn_0BBE0;
    iface->unk3C = (void *)func_motn_130E4;
    iface->unk40 = (void *)func_motn_14774;
    iface->unk44 = (void *)func_motn_14A68;
    iface->unk48 = (void *)func_motn_14A70;
    iface->unk4C = (void *)func_motn_151CC;
// IDO's assembler breaks scheduling ties by source line: the allocation size (li a0, 0x10) issues
// before the last ten table stores only when its statement carries a line no later than the
// twelfth store's (MEASURED: any line from uvFtSetCurrent's to the unk50 store's matches; the
// unk2C store's line and later lines leave 2 to 11 words). The first #line gives it the line of
// uvFtSetCurrent; the second restores the physical numbering. Both numbers move when lines are
// added above them.
#line 1133
    D_motn_B0008C = _uvMemAllocAlign8(0x10);
#line 1165
    uvMemSet(D_motn_B0008C, 0, 0x10);
    D_motn_B00088 = _uvMemAllocAlign8(0x10);
    for (i = 0; i < 4; i++) {
        D_motn_B00088[i] = _uvMemAllocAlign8(0x10);
        uvMemSet(D_motn_B00088[i], 0, 0x10);
    }
    uvFtAcquire(TAG_UVFT, 3);
    uvFtAcquire(0x55564D44, 0x63);
    D_motn_B00040[1].x = D_motn_D00030.unkA4.x;
    D_motn_B00040[1].y = D_motn_D00030.unkA4.y;
    D_motn_B00040[1].z = 0.4f;
    D_motn_B00040[0].x = -D_motn_D00030.unkA4.x;
    D_motn_B00040[0].y = D_motn_D00030.unkBC.y;
    D_motn_B00040[0].z = -0.3f;
    D_motn_B00058[1].x = D_motn_B00040[1].x - D_motn_D00030.unkD4.x;
    D_motn_B00058[1].y = D_motn_B00040[1].y - D_motn_D00030.unkD4.y;
    D_motn_B00058[1].z = D_motn_B00040[1].z - D_motn_D00030.unkD4.z;
    D_motn_B00058[0].x = D_motn_B00040[0].x - D_motn_D00030.unkD4.x;
    D_motn_B00058[0].y = D_motn_B00040[0].y - D_motn_D00030.unkD4.y;
    D_motn_B00058[0].z = D_motn_B00040[0].z - D_motn_D00030.unkD4.z;
}
//@ func_motn_00278
void func_motn_00278(void) {
    uvModuleRelease('trck');
    uvModuleRelease('plyr');
    D_80025BF4->unk5C(D_motn_B00070);
    if (D_motn_B00071 != 0xFF) {
        D_80025BF4->unk5C(D_motn_B00071);
    }
}
//@ func_motn_002EC
Car *func_motn_002EC(Player *pl, Mtx4F *m, u16 arg2, f32 dist) {
    Car *car;
    f32 k;
    f32 s;

    car = _uvMemAllocAlign8(sizeof(Car));
    uvMemSet(car, 0, sizeof(Car));
    car->unk111 = 0;
    car->unk114 = 0.0f;
    car->params = _uvMemAllocAlign8(sizeof(CarParams));
    _uvMediaCopy(car->params, &D_motn_D00030, sizeof(CarParams));
    D_80025BFC->copy(&car->mtx, m);
    car->unk6C0 = 0;
    car->unk670 = 0.0f;
    car->unk680 = 0.0f;
    car->unk674 = 0.0f;
    car->unk678 = 0.0f;
    car->unk120 = 0.0f;
    car->unk124 = 0.0f;
    car->unk11C = 1;
    car->unk6AC = 0.0f;
    car->unk684 = 0.0f;
    car->unk688 = 0;
    car->unk6E0 = 0.0f;
    car->unk66C = 0.0f;
    car->unk118 = 1;
    car->unk6E4 = 30.0f;
    car->unk6B8 = 1.0f;
    car->unk8C4 = D_80025C2C->cosF(car->unk6E4 * 0.01745329f);
    s = D_80025C2C->sinF(car->unk6E4 * 0.01745329f);
    car->unk8C8 = s / D_80025C2C->cosF(car->unk6E4 * 0.01745329f);
    car->unk8CC = car->unk8C4 / D_80025C2C->sqrtF(2.0f);
    car->unk6E8 = 80.0f;
    car->unk8D0 = D_80025C2C->cosF(car->unk6E8 * 0.01745329f);
    car->unk6BE = 0;
    car->unk690 = 0.0f;
    car->unk6DC = 1.0f;
    car->player = pl;
    car->unk700 = 0.005f;
    car->unk6FC = 0.005f;
    car->unk6EC = 114.97853f;
    car->unk6F0 = 114.97853f;
    car->unk6F4 = 22.369364f;
    car->unk1280 = 0.0f;
    car->unk6C8 = 0.0f;
    car->unk6CC = 0.0f;
    car->unk1284 = 0;
    car->unk704 = 1.0f;
    car->unk91C = 1.0f / car->params->unk18;
    car->unk92C.x = car->params->unk18 * car->params->unk1C.x;
    car->unk92C.y = car->params->unk18 * car->params->unk1C.y;
    car->unk92C.z = car->params->unk18 * car->params->unk1C.z;
    car->unk938.x = 1.0f / car->unk92C.x;
    car->unk938.y = 1.0f / car->unk92C.y;
    car->unk938.z = 1.0f / car->unk92C.z;
    car->unk1258 = car->params->unk10 + car->params->unk70 + 0.5f;
    func_motn_05D7C(car, &car->wheels[0], 0);
    func_motn_05D7C(car, &car->wheels[1], 1);
    func_motn_05D7C(car, &car->wheels[2], 2);
    func_motn_05D7C(car, &car->wheels[3], 3);
    k = car->params->unk64 * 4.0f / car->params->unk18;
    car->unk1260 = D_80025C2C->sqrtF(k);
    car->unk1268 = 2.0f * car->params->unk68 / car->params->unk18;
    car->unk1264 = D_80025C2C->sqrtF(k - car->unk1268 * car->unk1268);
    if (D_80025CF0.unk90 != 0) {
        func_motn_06C30(car);
    }
    car->params->unk140[0] = car->params->unk138 * car->params->unk174[1] / car->params->unk174[0] - 1000.0f;
    car->params->unk140[1] = car->params->unk138 * car->params->unk174[2] / car->params->unk174[1] - 1000.0f;
    car->params->unk140[2] = car->params->unk138 * car->params->unk174[3] / car->params->unk174[2] - 1000.0f;
    car->params->unk140[3] = car->params->unk138 * car->params->unk174[4] / car->params->unk174[3] - 1000.0f;
    if (D_motn_B00090 == NULL) {
        D_motn_B00090 = car;
    }
    car->unk6D8 = 0;
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk10(&car->trackPos);
        D_80025CB0->unk08(&car->trackPos, dist, (Vec3F *)&m->m[3][0]);
    }
    func_motn_00748(car, arg2);
    return car;
}
//@ func_motn_00748
void func_motn_00748(Car *car, s32 type) {
    CarParams *p;

    p = car->params;
    if (D_80025CF0.unkA4 == 2) {
        car->unk6F0 = 89.477455f;
    }
    switch (type) {
    case 0:
    default:
        p->unk188 = 3.4f;
        p->unkE0 = 1.12f;
        p->unkE4 = 1.12f;
        p->unk128 = 3200.0f;
        p->unk12C = 3200.0f;
        p->unk104 = 1.0f;
        p->unk100 = 1.0f;
        p->unk158 = 1.7f;
        p->unk3C = 0.07f;
        p->unk40 = 0.2f;
        p->unk44 = 0.4f;
        break;
    case 1:
        p->unk188 = 3.0f;
        p->unkE0 = 1.15f;
        p->unkE4 = 1.05f;
        p->unk128 = 3500.0f;
        p->unk12C = 3500.0f;
        p->unk104 = 0.8f;
        p->unk100 = 0.8f;
        p->unk158 = 1.55f;
        p->unk3C = 0.07f;
        p->unk40 = 0.2f;
        p->unk44 = 0.35f;
        break;
    case 2:
        p->unk188 = 3.6f;
        p->unkE0 = 1.2f;
        p->unkE4 = 1.2f;
        p->unk128 = 3200.0f;
        p->unk12C = 3200.0f;
        p->unk104 = 1.02f;
        p->unk100 = 1.02f;
        p->unk158 = 1.5f;
        p->unk3C = 0.1f;
        p->unk40 = 0.12f;
        p->unk44 = 0.45f;
        break;
    case 3:
        p->unk188 = 3.15f;
        p->unkE0 = 1.17f;
        p->unkE4 = 1.17f;
        p->unk128 = 4200.0f;
        p->unk12C = 4200.0f;
        p->unk104 = 1.02f;
        p->unk100 = 1.02f;
        p->unk158 = 2.0f;
        p->unk3C = 0.07f;
        p->unk40 = 0.2f;
        p->unk44 = 0.35f;
        break;
    case 4:
        p->unk188 = 2.9f;
        p->unkE0 = 1.2f;
        p->unkE4 = 1.1f;
        p->unk128 = 4500.0f;
        p->unk12C = 4500.0f;
        p->unk104 = 0.85f;
        p->unk100 = 0.85f;
        p->unk158 = 1.7f;
        p->unk3C = 0.09f;
        p->unk40 = 0.16f;
        p->unk44 = 0.3f;
        break;
    case 5:
        p->unk188 = 3.25f;
        p->unkE0 = 1.25f;
        p->unkE4 = 1.25f;
        p->unk128 = 4200.0f;
        p->unk12C = 4200.0f;
        p->unk100 = 1.04f;
        p->unk104 = 1.04f;
        p->unk158 = 1.6f;
        p->unk3C = 0.12f;
        p->unk40 = 0.16f;
        p->unk44 = 0.4f;
        break;
    case 6:
        p->unk188 = 3.0f;
        p->unkE0 = 1.25f;
        p->unkE4 = 1.25f;
        p->unk128 = 5200.0f;
        p->unk12C = 5200.0f;
        p->unk100 = 1.07f;
        p->unk104 = 1.07f;
        p->unk158 = 2.5f;
        p->unk3C = 0.11f;
        p->unk40 = 0.14f;
        p->unk44 = 0.25f;
        break;
    case 7:
        p->unk188 = 2.7f;
        p->unkE0 = 1.25f;
        p->unkE4 = 1.15f;
        p->unk128 = 6000.0f;
        p->unk12C = 6000.0f;
        p->unk104 = 0.9f;
        p->unk100 = 0.9f;
        p->unk158 = 1.9f;
        p->unk3C = 0.12f;
        p->unk40 = 0.18f;
        p->unk44 = 0.2f;
        break;
    case 8:
        p->unk188 = 3.1f;
        p->unkE0 = 1.35f;
        p->unkE4 = 1.35f;
        p->unk128 = 5200.0f;
        p->unk12C = 5200.0f;
        p->unk104 = 1.06f;
        p->unk100 = 1.06f;
        p->unk158 = 1.8f;
        p->unk3C = 0.12f;
        p->unk40 = 0.11f;
        p->unk44 = 0.3f;
        break;
    case 10:
        p->unk188 = 2.8f;
        p->unkE0 = 1.7f;
        p->unkE4 = 1.6f;
        p->unk128 = 6000.0f;
        p->unk12C = 6000.0f;
        p->unk104 = 0.93f;
        p->unk100 = 0.93f;
        p->unk158 = 2.6f;
        p->unk3C = 0.39f;
        p->unk40 = -0.05f;
        p->unk44 = 0.0f;
        break;
    case 9:
        p->unk188 = 2.7f;
        p->unkE0 = 1.6f;
        p->unkE4 = 1.6f;
        p->unk128 = 6000.0f;
        p->unk12C = 6000.0f;
        p->unk104 = 0.98f;
        p->unk100 = 0.98f;
        p->unk158 = 2.6f;
        p->unk3C = 0.15f;
        p->unk40 = 0.24f;
        p->unk44 = 0.2f;
        break;
    case 11:
        p->unk188 = 2.2f;
        p->unkE0 = 1.4f;
        p->unkE4 = 1.4f;
        p->unk12C = 5000.0f;
        p->unk104 = 1.4f;
        p->unk100 = 1.4f;
        p->unk158 = 2.4f;
        p->unk44 = 0;
        p->unk3C = 0.3f;
        p->unk40 = 0;
        break;
    case 12:
        p->unk188 = 0.3f;
        p->unkE0 = 4.0f;
        p->unkE4 = 4.0f;
        p->unk12C = 20000.0f;
        p->unk104 = 2.0f;
        p->unk100 = 2.0f;
        p->unk158 = 30.0f;
        p->unk3C = 0.9f;
        p->unk44 = 0;
        p->unk40 = 0;
        break;
    }
    p->unk18C = p->unk188;
    p->unk190 = p->unkE0;
    p->unk194 = p->unkE4;
    p->unk198 = p->unk12C;
    p->unk19C = p->unk100;
    p->unk1A0 = p->unk158;
    p->unk1A4 = p->unk44;
    p->unk1A8 = p->unk3C;
    p->unk1AC = p->unk40;
}
//@ func_motn_00D74
void func_motn_00D74(Car *car, f32 speed) {
    CarParams *p;
    f32 maxr;
    f32 r;
    f32 v[5];

    p = car->params;
    if (D_8002CC98 == 4) {
        return;
    }
    switch (D_8002CC98) {
        case 0:
            v[4] = D_motn_D0001C;
            break;
        case 2:
            v[4] = D_motn_D0001C * 0.25f;
            break;
        case 1:
            v[4] = D_motn_D0001C * 4.0f;
            break;
    }
    v[0] = p->unk18C;
    r = maxr = 2.6f / v[0];
    if (D_8002CC98 == 3) {
        r = maxr;
    } else {
        r = maxr * speed / v[4];
    }
    if (r < 0.0f) {
        r = 0.0f;
    } else if (maxr < r) {
        r = maxr;
    }
    maxr = 1.0f - r;
    speed = r;
    p->unk188 = v[0] * maxr + 2.5f * speed;
    p->unkE0 = p->unk190 * maxr + 1.7f * speed;
    p->unkE4 = p->unkE0;
    p->unk12C = p->unk198 * maxr + 6000.0f * speed;
    p->unk128 = p->unk12C;
    p->unk100 = p->unk19C * maxr + 0.93f * speed;
    p->unk104 = p->unk100;
    p->unk158 = p->unk1A0 * maxr + 2.9f * speed;
    p->unk3C = p->unk1A8 * maxr + 0.39f * speed;
    p->unk40 = p->unk1AC * maxr + -0.05f * speed;
    p->unk44 = p->unk1A4 * maxr;
}
//@ func_motn_00F54
void func_motn_00F54(Car *car, Vec3F *pos, f32 heading, f32 speed) {
    CarHist *h;
    Player *pl;
    s32 i;
    s32 j;

    pl = car->player;
    car->unk70E = 0;
    car->unk120 = 0.0f;
    car->unk124 = 0.0f;
    if (speed > 13.4112f) {
        car->unk11C = 3;
    } else {
        car->unk11C = 1;
    }
    car->unk6AC = 0.0f;
    car->unk684 = 0.0f;
    car->unk688 = 0;
    car->unk6B0 = 0.0f;
    car->unk670 = heading;
    car->unk680 = 0.0f;
    car->unk674 = 0.0f;
    car->unk678 = 0.0f;
    car->unk6E0 = 0.0f;
    car->unk6C4 = speed;
    car->unk8D4 = 0;
    car->unk125C = 0;
    car->unk690 = 0;
    car->unk6DC = 1.0f;
    car->unk6F8 = 0;
    car->unk1288 = 0;
    car->unk1290 = 0;
    D_80025C80->unk38(&car->mtx, heading, 0.0f, 0.0f);
    D_80025C04->copy((Vec3F *)&car->mtx.m[3][0], pos);
    for (i = 0; i < 10; i++) {
        h = &car->hist[i];
        D_80025C04->copy(&car->hist[i].pos, pos);
        h->unkC = heading;
        h->speed = speed;
        h->time = D_80025CF0.unk7C;
    }
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk08(&car->trackPos, 0.0f, (Vec3F *)&car->mtx.m[3][0]);
    }
    for (i = 0; i < 4; i++) {
        car->wheels[i].unkC.x = car->wheels[i].unkC.y = 0.0f;
    }
    D_80025BFC->identity(&car->unk944);
    D_80025BFC->unk40(&car->unk944, &car->mtx);
    car->vel.y = speed;
    car->vel.x = 0.0f;
    car->vel.z = 0.0f;
    car->unk99C.x = 0.0f;
    car->unk99C.y = 0.0f;
    car->unk99C.z = 0.0f;
    car->unk990.x = 0.0f;
    car->unk990.y = 0.0f;
    car->unk990.z = 0.0f;
    car->unk9C0.x = 0.0f;
    car->unk9C0.y = 0.0f;
    car->unk9C0.z = 0.0f;
    if (D_80025C84->cur->unk8 != pl->unk64) {
        pl->unk64 = D_80025C84->cur->unk8;
        D_80025C1C->unk08(pl->cam->chan, pl->unk64);
        D_80025C6C->unk0C(pl->car->unk910, 5, pl->unk64);
    }
    if (D_80025CB0 != NULL && D_80025CF0.unkB0 == 0) {
        func_motn_013B0(car);
    } else {
        func_motn_017E4(car);
    }
    D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
    if (car->unk918 != 0) {
        D_80025C54->unk5C(car->unk918, 6, &car->mtx);
        D_80025C54->unk50(car->unk918, 0x11, car->vel);
        D_80025C54->unk50(car->unk918, 0x12, car->unk990);
        D_80025C54->unk44(car->unk918);
    }
}
//@ func_motn_0130C
void func_motn_0130C(Car *car, f32 speed) {
    car->unk6C4 = speed;
    car->vel.y = speed;
    car->vel.x = 0.0f;
    car->vel.z = 0.0f;
    D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
    if (car->unk918 != 0) {
        D_80025C54->unk50(car->unk918, 0x11, car->vel);
    }
}
//@ func_motn_013B0
void func_motn_013B0(Car *car) {
    Player *pl;
    s32 id;
    f32 h;
    Vec3F n;
    s32 arr[3];
    Vec3F p2;
    Vec3F p1;
    IsctHit *hit;
    Wheel *w;
    u16 i;
    CarWheelRef *ref;

    pl = car->player;
    D_80025C6C->unkA4(&id, &h, &n, 2, (Vec3F *)&car->mtx.m[3][0], pl->unk64);
    car->mtx.m[3][2] = car->params->unk10 + h;
    D_80025C6C->unkA0(&id, &h, &n, (Vec3F *)&car->mtx.m[3][0], pl->dobj, pl->unk64, 9, car->unk1258);
    D_80025C80->unk18(&n, &car->mtx);
    car->unk1130 = 0;
    arr[0] = 0;
    for (i = 0; i < 4; i++) {
        car->wheels[i].unk2 = 1;
        car->wheels[i].unk6 = 0;
        car->wheels[i].unk12C = 0;
        D_80025C04->copy(&p1, &car->unk71C[i].b);
        p1.z -= car->unk1258;
        D_80025BFC->unk48(&car->mtx, &p2, &car->unk71C[i].b);
        D_80025BFC->unk48(&car->mtx, &p1, &p1);
        hit = &car->wheels[i].hit;
        w = &car->wheels[i];
        if (D_80025C6C->unkA8(&p1, 0xFF, pl->unk64, pl->dobj, hit) != 0) {
            if (hit->kind == 1) {
                w->unk12C = D_80025C20->unk04(D_80025C1C->unk1C(pl->unk64, hit->unk0C) & 0xFFF);
                if (w->unk12C == 4) {
                    hit->kind = 4;
                }
            }
            if (hit->kind != 4) {
                w->unk8 = car->unk1258 * hit->t;
                if (w->unk8 < car->params->unk10 + car->params->unk70 + car->unk6FC) {
                    ref = &car->unk1134[car->unk1130];
                    ref->wheel = i;
                    D_80025C04->copy(&ref->normal, &hit->normal);
                    car->unk1130++;
                    w->pos.z = -car->params->unk10;
                    w->unk2 = 0;
                    w->unk6 = 0;
                } else {
                    w->unk4 = 0;
                }
            } else {
                w->unk4 = 0;
            }
        } else {
            w->unk4 = 5;
            w->pos.z = -car->params->unk10 - car->params->unk70;
        }
    }
    if (car->unk1130 == 4) {
        func_motn_12748(car);
        car->unk70C = 1;
        car->unk10E2 = car->unk10E0 = 4;
        D_80025BFC->identity(&car->unk62C);
        for (i = 0; i < 4; i++) {
            car->unk10E4[i] = i;
            if (car->wheels[i].pos.z + car->params->unk10 > 0.0f) {
                car->wheels[i].unk48 = (car->wheels[i].pos.z + car->params->unk10) * pl->anim->unk454 - car->params->unk10;
            } else {
                car->wheels[i].unk48 = (car->wheels[i].pos.z + car->params->unk10) * pl->anim->unk458 - car->params->unk10;
            }
        }
        func_motn_11C64(car, 0, &car->unk62C, 0);
    } else {
        func_motn_017E4(car);
    }
}
//@ func_motn_017E4
// Drop the car onto the ground. `0xFE + cnt * 0` is a zero-cost reference that raises the hit
// counter's colouring priority so it takes s5 as in the ROM (MEASURED).
void func_motn_017E4(Car *car) {
    s32 found;
    s32 id;
    f32 h;
    f32 maxH;
    f32 minN;
    Vec3F n;
    Vec3F saved;
    Vec3F pos;
    Vec3F pos2;
    Player *pl;
    u16 type;
    u16 i;
    u16 cnt;

    minN = 1.0f;
    cnt = 0;
    pl = car->player;
    for (i = 0; i < 4; i++) {
        car->wheels[i].unk2 = 1;
        car->wheels[i].unk6 = 1;
        car->wheels[i].unk4 = 0;
        pos.x = car->mtx.m[3][0] + car->wheels[i].pos.x;
        pos.y = car->mtx.m[3][1] + car->wheels[i].pos.y;
        pos.z = car->mtx.m[3][2];
        pos2 = pos;
        pos2.z += 200.0f;
        found = D_80025C6C->unkA4(&id, &h, &n, 2, &pos, pl->unk64);
        if (found != 0) {
            type = D_80025C20->unk04(D_80025C1C->unk48(pl->unk64, id));
        }
        if (found == 0 || type == 4) {
            D_80025C6C->unkA0(&id, &h, &n, &pos, pl->dobj, pl->unk64, 0xFE + cnt * 0, pos.z);
            if (id == 4) {
                D_80025C6C->unkA0(&id, &h, &n, &pos2, pl->dobj, pl->unk64, 0xFE, 300.0f);
            }
        }
        cnt++;
        if (cnt == 1) {
            maxH = h;
            minN = n.z;
            D_80025C04->copy(&saved, &n);
        } else {
            if (maxH < h) {
                maxH = h;
            }
            if (n.z < minN) {
                minN = n.z;
                D_80025C04->copy(&saved, &n);
            }
        }
    }
    car->unk1130 = 0;
    car->mtx.m[3][2] = car->params->unk10 + maxH + car->params->unk70 + 2.0f * car->unk6FC;
    D_80025C80->unk18(&saved, &car->mtx);
    for (i = 0; i < 4; i++) {
        car->wheels[i].pos.z = -car->params->unk10 - car->params->unk70;
    }
    car->unk70C = 2;
    car->unk10E2 = car->unk10E0 = 0;
    D_80025BFC->identity(&car->unk62C);
}
//@ func_motn_01B74
void func_motn_01B74(Car *dst, Car *src) {
    _uvMediaCopy(dst, src, sizeof(Car));
}
//@ func_motn_01B94
// The car control update (plyr.c's motion slot 0x1C). Several statements exist only to steer the
// optimiser (MEASURED, round 13): the dead stores at the top and before the
// func_motn_057E4 call give the optimiser's temporaries their item numbers in the ROM's order (the
// temporary homes depend on it), `n++` is written last in its block (the code generator's scratch
// register order), and the two empty loops lower the priority of &car->unk9CC so that &car->unk9A8
// keeps s5. `ok = (u32)car * 0;` is a zero-cost reference that raises car's colouring priority.
typedef struct {
    u16 x;
    u16 y;
} U16Pair;
extern f32 D_80025D20;
extern s16 D_80025D78;
extern s32 D_80025DA0;
void func_motn_03880(Car *car);
void func_motn_038C8(Car *car);
void func_motn_03C04(Car *car);
void func_motn_03E74(Car *car, f32 steer, s32 active, f32 dt);
void func_motn_0441C(Car *car, s32 accel, f32 dt);
void func_motn_0456C(Car *car, s32 steering, s32 braking, f32 steer, s32 airborne);
void func_motn_04868(Car *car, s32 gas, u32 brake, f32 steer);
void func_motn_04C24(Car *car, s32 accel, s32 brake, s32 hand, s32 shift, s32 reverse);
void func_motn_057E4(Car *car, s32 hand);
void func_motn_05B44(Car *car, Wheel *w, u16 mode);
void func_motn_0BFE0(Car *car, u16 keep, u16 air);
void func_motn_0C8A0(Car *car, f32 steer);
void func_motn_0F170(Car *car, Wheel *w);
void func_motn_0F3A4(Car *car);
void func_motn_0F424(Car *car);
void func_motn_0F534(Car *car, s32 active, f32 steer);
void func_motn_0F694(Car *car);
void func_motn_12770(Car *car);
void func_motn_12CF0(Car *car);
void func_motn_12F38(Car *car);
void func_motn_13284(Car *car);
void func_motn_13568(Car *car, f32 steer, Vec3F *force, Vec3F *torque, Vec3F *out, Vec3F *unused, Vec3F *w);
void func_motn_14430(Car *car, f32 throttle);
void func_motn_15A3C(Car *car);
void func_motn_01B94(Car *car, s32 gas, u32 brake, s32 hand, f32 steer, s32 shift, s32 reverse) {
    Vec3F vel1;
    Vec3F vel0;
    Vec3F av1;
    Vec3F rot1;
    Vec3F rot0;
    Vec3F dv;
    Vec3F dw;
    f32 flip;
    f32 slip;
    GameState *gs;
    Player *pl;
    CarParams *p;
    IsctHit hit;
    Vec3F acc;
    u16 list[10];
    s32 type;
    U16Pair done[4];
    u16 ok;
    u16 i;
    u16 cnt;
    u16 n;
    Vec3F res[4];
    Vec3F vel2;
    Vec3F rot2;
    f32 t;
    f32 f;
    f32 left;
    Wheel *w;
    Vec3F d;
    u16 k;

    w = (Wheel *)&car->vel;
    k = (u32)&car->unk990;
    n = car->unkA3C;
    gs = (GameState *)&car->unk944;
    i = (u32)&car->mtx;
    ok = (u32)&car->unk9D8;
    cnt = (u32)&car->unk9C0;
    pl = car->player;
    flip = 0;
    p = car->params;
    if (car->unk110 != 0 && car->unk70C != 2) {
        brake = 1;
    }
    if (hand != 0) {
        gas = 0;
    }
    D_motn_B00008 = uvModuleGetLoaded('plyr');
    D_motn_B00004 = uvModuleGetLoaded('cara');
    func_motn_03C04(car);
    if (car->unk128C > 0.0f) {
        car->unk128C -= D_80025CF0.unk80;
    }
    if (car->unk128C < 0.0f) {
        car->unk128C = 0.0f;
    } else if (car->unk128C > 1.0f) {
        car->unk128C = 1.0f;
    }
    car->unk127C = 0;
    D_80025C04->copy(&vel0, &car->vel);
    D_80025C04->copy(&rot0, &car->unk990);
    if (D_motn_D00028 != 0) {
        D_motn_D00028--;
    }
    if ((car->unk70C == 1 || car->unk70C == 3 || car->unk70C == 4) && car->unkA3C == 0) {
        D_80025C78->unkEC(0x46);
    }
    for (i = 0; i < car->unkA3C; i++) {
        if (car->unkA40[i].type >= 4) {
            car->unkA3E++;
        }
    }
    if (car->unk6C4 < 2.0f && gas == 0 && car->unk1130 >= 2 && car->unkA3C != 0 && car->unkA40[0].unk24 < 10.0f &&
        ((car->unk674 > 0) ? car->unk674 : -car->unk674) < 0.9f &&
        ((car->unk678 > 0) ? car->unk678 : -car->unk678) < 0.9f && pl->unk3C < 3 && pl->unk38 == 0.0f &&
        car->unk70C != 5 && car->unk70C != 7 && car->unk70C != 6 && D_80025D78 == 0) {
        func_motn_03880(car);
    }
    if (car->unk70C == 0) {
        if (gas != 0 || car->unk690 > 0.0f || car->unk1130 < 2 || pl->unk38 > 0.0f || pl->unk3C >= 3 ||
            (((car->mtx.m[0][2] > 0) ? car->mtx.m[0][2] : -car->mtx.m[0][2]) > 0.025f && car->unkA3E == 0)) {
            car->unk70C = 1;
            car->unk1284 = 0;
        } else if (((car->mtx.m[1][2] > 0) ? car->mtx.m[1][2] : -car->mtx.m[1][2]) > 0.025f && car->unkA3E == 0) {
            flip = 1.0f;
            car->unk70C = 1;
            car->unk1284 = 0;
        }
    }
    if (car->unk70C == 0) {
        if (pl->unk1C != 0) {
            car->unk1284 = 1;
        }
        func_motn_04C24(car, gas, brake, hand, shift, reverse);
        func_motn_03E74(car, steer, gas, D_80025CF0.unk80);
        if (D_motn_D00018 < car->unk6C4) {
            pl->unk48 = 0.0f;
        } else if (D_80025CF0.unk7C > 10.0f && car->unk1284 == 0 && gas != 0) {
            pl->unk48 += D_80025CF0.unk80;
        }
        car->unkA3C = 0;
        car->unkE52 = -1;
        car->unkE50 = 0;
        car->unk10C4 = 0;
        car->unk6FA = 0;
        car->unk1286 = 0;
        car->unk1290 = 0;
        return;
    }
    car->unk68C = car->unk99C.y;
    car->unk99C.x = car->unk99C.z = car->unk99C.y = 0.0f;
    car->unk9C0.x = car->unk9C0.y = car->unk9C0.z = 0.0f;
    car->unk112C = 0;
    i = 0;
    if (car->unk70C != 7 && car->unk70C != 5 && car->unk70C != 6) {
        if (car->unk1130 >= 3) {
            car->unk70C = 1;
        } else if (car->unk1130 > 0) {
            car->unk70C = 3;
        } else if (car->unk10E0 != 0) {
            car->unk70C = 4;
            car->unk1290 = 0;
        } else {
            car->unk70C = 2;
            if (car->unkA08 > 8.0f) {
                car->unk1290 = 1;
            }
        }
        if (car->unk1130 != 0) {
            if (car->unk1290 > 0 && car->unk1290 < 5) {
                car->unk1290++;
            } else {
                car->unk1290 = 0;
            }
        }
        if (car->unk70C != 1 && car->params->unk10 + car->unk6FC + 0.75f < car->unkA08) {
            car->unk8D4 = 0;
        }
    } else {
        car->unk8D4 = 0;
        car->unk1290 = 0;
    }
    if (car->unk70C == 3) {
        if (car->unk10E0 > 0) {
            if (car->unk1288 < 8 && car->unk1288 >= 0 && car->unk1290 == 0) {
                car->unk1288++;
            }
        } else {
            car->unk1288 = -1;
        }
    } else {
        car->unk1288 = 0;
    }
    car->unk10E2 = car->unk10E0;
    for (; i < car->unk10E0; i++) {
        car->unk10E4[i] = car->unk10EC[i].id;
    }
    car->unk10E0 = 0;
    D_80025BFC->unk40(&car->unk944, &car->mtx);
    if (car->mtx.m[3][2] < -1.0f) {
        D_80025C04->copy(&hit.pos, (Vec3F *)&car->mtx.m[3][0]);
        hit.pos.z = -1.0f;
        hit.surface = 0;
        func_motn_098B8(car, &hit);
    }
    switch (car->unk70C) {
    case 5:
        func_motn_12CF0(car);
        func_motn_0F3A4(car);
        func_motn_0F424(car);
        func_motn_0F694(car);
        func_motn_04C24(car, gas, 1, 0, shift, reverse);
        break;
    case 7:
        switch (car->unk6F8) {
        case 0:
            return;
        case 1:
            func_motn_12F38(car);
            car->unk6F8 = 2;
            func_motn_130E4(car, NULL, 0);
            return;
        case 2:
            func_motn_130E4(car, NULL, 0);
            return;
        case 3:
            func_motn_12E44(car);
            func_motn_039BC(car);
            car->unk6F8 = 0;
            return;
        }
        return;
    case 6:
        func_motn_039BC(car);
        return;
    case 2:
    case 4:
        func_motn_0F3A4(car);
        func_motn_0F424(car);
        func_motn_0F694(car);
        func_motn_03E74(car, steer, gas, D_80025CF0.unk80);
        func_motn_04C24(car, gas, brake, hand, shift, reverse);
        break;
    default:
        func_motn_0F3A4(car);
        func_motn_12770(car);
        func_motn_0F424(car);
        if (car->unk6C4 > 3.0) {
            func_motn_0F694(car);
        }
        func_motn_03E74(car, steer, gas, D_80025CF0.unk80);
        func_motn_04868(car, gas, brake, steer);
        func_motn_0441C(car, brake, D_80025CF0.unk80);
        func_motn_0456C(car, hand, gas, steer, reverse);
        func_motn_05540(car);
        func_motn_04C24(car, gas, brake, hand, shift, reverse);
        func_motn_057E4(car, hand);
        func_motn_0C8A0(car, steer);
        func_motn_0F534(car, gas, steer);
        break;
    }
    if (car->unk70C == 4) {
        car->unk70C = 2;
        car->unk990.x = 0.0f;
        if (hand != 0) {
            car->unk990.z *= p->unkF4;
            if (car->unk990.z < -10.0f) {
                car->unk990.z = -10.0f;
            } else if (car->unk990.z > 10.0f) {
                car->unk990.z = 10.0f;
            }
            if (D_80025CF0.unkA4 == 6 || D_80025CF0.unkA4 == 2) {
                car->unk990.z *= 2.0f;
            }
            if (D_80025CF0.unk6F74 != 2) {
                if (D_80025CF0.unk6FAD == 1) {
                    car->unk990.z *= 1.5f;
                }
                if (D_80025CF0.unk6FAD == 2) {
                    car->unk990.z *= 3.0f;
                }
            }
        }
    }
    D_80025C04->copy(&vel1, &car->vel);
    D_80025C04->copy(&av1, &car->unk9D8);
    D_80025C04->copy(&rot1, &car->unk990);
    D_80025C04->copy(&car->unk1270, (Vec3F *)&car->mtx.m[3][0]);
    if (flip != 0) {
        car->vel.y -= car->mtx.m[1][2];
    }
    if (car->unk10E0 != 0) {
        acc.x = car->unk99C.x + car->vel.y * car->unk990.z - car->vel.z * car->unk990.y;
        acc.y = car->unk99C.y + car->vel.z * car->unk990.x - car->vel.x * car->unk990.z;
        acc.z = car->unk99C.z + car->vel.x * car->unk990.y - car->vel.y * car->unk990.x;
        D_80025C04->mul(&dv, &acc, D_80025CF0.unk80);
        car->vel.x += dv.x;
        car->vel.y += dv.y;
        car->vel.z += dv.z;
        D_80025C04->mul(&dw, &car->unk9C0, D_80025CF0.unk80);
        func_motn_0BBE0(&dw, &car->unk990, 1.0f, 4.0f);
        car->unk990.x += dw.x;
        car->unk990.y += dw.y;
        car->unk990.z += dw.z;
        if (gas != 0 && (((steer > 0) ? steer : -steer) < 0.1f ||
                         ((steer >= 0) ? 1 : -1) == ((car->vel.x >= 0) ? 1 : -1))) {
            if (car->unk6DC > 0.1f) {
                car->unk6DC *= 0.5f;
            }
        } else if (car->unk6DC < 1000.0f) {
            car->unk6DC *= 1.333f;
        }
        if (car->unk11C == 0) {
            slip = 0.0f;
        } else if (car->unk688 != 0) {
            slip = car->unk688 * 10.0f;
        } else if (brake == 0 && gas == 0 && ((car->unk680 > 0) ? car->unk680 : -car->unk680) < 0.01 &&
                   ((car->wheels[2].unk1C > 0) ? car->wheels[2].unk1C : -car->wheels[2].unk1C) < 40.0f) {
            slip = 0.1f;
        } else {
            slip = car->unk6DC;
        }
        if (car->unkA3C != 0 || car->unk10E0 < 3) {
            if (car->unkA3C == 1) {
                if (car->unkA40[0].type == 4) {
                    car->unk6BE = 1;
                    if ((car->unk70C == 1 || car->unkA08 <= car->params->unk10 + car->unk6FC + 0.75f) &&
                        D_80025C04->dot(&car->unkA40[0].normal, &car->unk9E4) < car->unk8C4 && car->vel.y > 20.0f &&
                        brake == 0) {
                        car->unk8D4 = 1;
                        D_80025C04->copy(&car->unk8D8, &car->unkA40[0].normal);
                    }
                } else if (car->unkA40[0].type == 6) {
                    car->unk6BE = 2;
                } else if (car->unkA40[0].type == 5) {
                    car->unk6BE = 3;
                    if ((car->unk70C == 1 || car->unkA08 <= car->params->unk10 + car->unk6FC + 0.75f) &&
                        D_80025C04->dot(&car->unkA40[0].normal, &car->unk9E4) < car->unk8C4 && car->vel.y > 20.0f &&
                        brake == 0) {
                        car->unk8D4 = 2;
                        D_80025C04->copy(&car->unk8D8, &car->unkA40[0].normal);
                    }
                } else if (car->unkA40[0].type == 7) {
                    car->unk6BE = 4;
                } else {
                    car->unk6BE = 5;
                }
            } else {
                car->unk6BE = 5;
            }
        }
        if (car->unk10E0) {
            left = D_80025CF0.unk80;
            for (i = 0; i < car->unk10E0; i++) {
                done[i].x = 0;
                done[i].y = 0;
            }
            D_80025C04->copy(&vel2, &vel1);
            D_80025C04->copy(&rot2, &rot1);
            do {
                ok = 1;
                t = 1.0f;
                cnt = 0;
                n = 0;
                for (i = 0; i < car->unk10E0; i++) {
                    w = &car->wheels[car->unk10EC[i].id];
                    if (car->unk10E0 >= 3) {
                        func_motn_056A0(car, w, &res[i]);
                    } else {
                        func_motn_05720(car, w, &res[i]);
                    }
                    if (res[i].x * w->unk3C.x < 0.0f && w->unk28 != 0.0f) {
                        f = w->unk3C.x / (w->unk3C.x - res[i].x);
                        if (f < t) {
                            t = f;
                            list[0] = i;
                            cnt = 1;
                        } else if (f == t) {
                            list[cnt] = i;
                            cnt++;
                        }
                    }
                    if (res[i].y * w->unk3C.y < 0.0f) {
                        f = w->unk3C.y / (w->unk3C.y - res[i].y);
                        if (f < t) {
                            t = f;
                            cnt = 1;
                            list[0] = car->unk10E0 + i;
                        } else if (f == t) {
                            list[cnt] = car->unk10E0 + i;
                            cnt++;
                        }
                        n++;
                    }
                    if (cnt != 0 && ((res[i].x > 0) ? res[i].x : -res[i].x) > 5.0f) {
                        ok = (u32)car * 0;
                    }
                }
                if (cnt) {
                    car->unk112C = 1;
                    if (ok != 0 && n == 4 && car->mtx.m[2][2] > 0.754f &&
                        (brake != 0 || car->mtx.m[1][2] * vel1.y >= 0.0f)) {
                        func_motn_03880(car);
                        cnt = 0;
                    } else {
                        for (i = 0; i < cnt; i++) {
                            k = list[i];
                            if (k < car->unk10E0) {
                                done[k].x = 1;
                                car->wheels[car->unk10EC[k].id].unk3C.x = 0.0f;
                            } else {
                                k -= car->unk10E0;
                                done[k].y = 1;
                                car->wheels[car->unk10EC[k].id].unk3C.y = 0.0f;
                            }
                        }
                        for (i = 0; i < car->unk10E0; i++) {
                            w = &car->wheels[car->unk10EC[i].id];
                            if (done[i].x == 0) {
                                w->unk3C.x += t * (res[i].x - w->unk3C.x);
                            }
                            if (done[i].y == 0) {
                                w->unk3C.y += t * (res[i].y - w->unk3C.y);
                            }
                            func_motn_055BC(w);
                        }
                        w = (Wheel *)&car->unk99C;
                        gs = (GameState *)&car->unk9CC;
                        func_motn_057E4(car, hand);
                        D_80025C04->copy(&car->unk99C, &car->unk9A8);
                        do {
                        } while (0);
                        do {
                        } while (0);
                        D_80025C04->copy(&car->unk9C0, &car->unk9CC);
                        for (i = 0; i < car->unk10E0; i++) {
                            w = &car->wheels[car->unk10EC[i].id];
                            w->unk24 -= ((((w->unk3C.y > 0) ? w->unk3C.y : -w->unk3C.y) > 0.00001f)
                                             ? ((w->unk3C.y > 0.0f) ? 1.0f : -1.0f)
                                             : 0.0f) *
                                        p->unk124 * w->unkC.z;
                            func_motn_05B44(car, w, car->unk10E0);
                            func_motn_0F170(car, w);
                        }
                        func_motn_0BFE0(car, 1, 0);
                        D_80025C04->mul(&dv, &dv, t);
                        D_80025C04->add(&car->vel, &vel2, &dv);
                        D_80025C04->mul(&dw, &dw, t);
                        D_80025C04->add(&car->unk990, &rot2, &dw);
                        D_80025C04->copy(&vel2, &car->vel);
                        D_80025C04->copy(&rot2, &car->unk990);
                        acc.x = car->unk99C.x + car->vel.y * car->unk990.z - car->vel.z * car->unk990.y;
                        acc.y = car->unk99C.y + car->vel.z * car->unk990.x - car->vel.x * car->unk990.z;
                        acc.z = car->unk99C.z + car->vel.x * car->unk990.y - car->vel.y * car->unk990.x;
                        left *= 1.0f - t;
                        D_80025C04->mul(&dv, &acc, left);
                        car->vel.x += dv.x;
                        car->vel.y += dv.y;
                        car->vel.z += dv.z;
                        D_80025C04->mul(&dw, &car->unk9C0, left);
                        func_motn_0BBE0(&dw, &car->unk990, 1.0f, 4.0f);
                        car->unk990.x += dw.x;
                        car->unk990.y += dw.y;
                        car->unk990.z += dw.z;
                    }
                }
            } while (cnt);
        }
        func_motn_13568(car, steer, &vel1, &rot1, &av1, &vel0, &rot0);
        func_motn_14430(car, steer);
        if (car->unk8D4 != 0) {
            func_motn_13284(car);
        }
        if (D_80025D20 * 0.44704f < car->vel.y) {
            car->vel.y = D_80025D20 * 0.44704f;
        }
        if (!(car->vel.y < 1e-5 && car->vel.y > -1e-5) && slip < 1000.0f &&
            ((car->vel.y >= 0) ? 1 : -1) == ((vel0.y >= 0) ? 1 : -1)) {
            if (car->unk6BE != 0) {
                if (car->unk10E0 >= 3 &&
                    (((car->vel.x / car->vel.y > 0) ? car->vel.x / car->vel.y : -(car->vel.x / car->vel.y)) <= slip ||
                     (((type = car->unk6BE) == 1 || type == 2) && car->vel.x > 0.0f) ||
                     ((type == 3 || type == 4) && car->vel.x < 0.0f))) {
                    car->unk6BE = 0;
                }
            } else if (slip < ((car->vel.x / car->vel.y > 0) ? car->vel.x / car->vel.y : -(car->vel.x / car->vel.y))) {
                car->vel.x = ((car->vel.x != 0.0f) ? ((car->vel.x >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * car->vel.y * slip;
            }
        }
        D_80025C54->unk48(car->unk918, 0xB, 0);
        D_80025C54->unk14(0, &car->mtx, &car->unk944, &car->vel, &car->unk9D8, &car->unk990, &av1, &rot1, D_80025CF0.unk80);
    } else {
        gs = &D_80025CF0;
        D_80025BFC->unkB0(&car->mtx, &d, &car->unk99C);
        car->unk9D8.x += gs->unk80 * d.x;
        car->unk9D8.y += gs->unk80 * d.y;
        car->unk9D8.z += gs->unk80 * d.z;
        D_80025C04->mul(&dw, &car->unk9C0, D_80025CF0.unk80);
        func_motn_0BBE0(&dw, &car->unk990, 1.0f, 4.0f);
        car->unk990.x += dw.x;
        car->unk990.y += dw.y;
        car->unk990.z += dw.z;
        func_motn_15A3C(car);
        D_80025C54->unk48(car->unk918, 0xB, 1.0f);
        D_80025C54->unk14(1, &car->mtx, &car->unk944, &car->vel, &car->unk9D8, &car->unk990, &av1, &rot1, D_80025CF0.unk80);
    }
    car->unkA3C = 0;
    car->unkA3E = 0;
    car->unkE52 = -1;
    car->unkE50 = 0;
    car->unk10C4 = 0;
    D_motn_D00990 = D_motn_D00994 = 1;
    car->unk6FA = 0;
    car->unk1286 = 0;
    D_80025BFC->unk38(&car->unk62C, &car->unk62C);
    if (D_motn_D00018 < car->unk6C4) {
        pl->unk48 = 0.0f;
    } else if (D_80025CF0.unk7C > 10.0f && gas != 0) {
        pl->unk48 += D_80025CF0.unk80;
    }
    if (D_80025DA0 < 2) {
        func_motn_038C8(car);
    }
}
//@ func_motn_03880
void func_motn_03880(Car *car) {
    car->unk70C = 0;
    car->vel.x = car->vel.y = car->vel.z = 0.0f;
    car->unk9D8.x = car->unk9D8.y = car->unk9D8.z = 0.0f;
    car->unk990.x = car->unk990.y = car->unk990.z = 0.0f;
    car->unk99C.x = car->unk99C.y = car->unk99C.z = 0.0f;
    car->unk9C0.x = car->unk9C0.y = car->unk9C0.z = 0.0f;
}
//@ func_motn_038C8
void func_motn_038C8(Car *car) {
    s32 i;
    CarHist *h;

    car->histTimer -= D_80025CF0.unk80;
    if (car->histTimer < 0.0f) {
        i = ++car->histIdx;
        car->histTimer += 1.0f;
        if (i >= 10) {
            car->histIdx = 0;
            i = 0;
        }
        h = &car->hist[i];
        h->pos = *(Vec3F *)&car->mtx.m[3][0];
        h->unkC = car->unk670;
        h->speed = car->unk6C4;
        h->time = D_80025CF0.unk7C;
        if (car->unkF8 == car->histIdx) {
            car->unkF8 = -1;
        }
    }
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk08(&car->trackPos, 100.0f, (Vec3F *)&car->mtx.m[3][0]);
    }
}
//@ func_motn_039BC
void func_motn_039BC(Car *car) {
    Player *pl;
    Vec3F pos;
    f32 heading;
    f32 slope;
    s32 i;

    pl = car->player;
    if (D_80025CB0 != NULL && D_80025CF0.unkB0 == 0) {
        if (D_80025CF0.unk24 >= 2) {
            if (pl->idx != 0) {
                car->trackPos.lat = 0.25f;
            } else {
                car->trackPos.lat = -0.25f;
            }
        } else {
            car->trackPos.lat = 0.0f;
        }
        D_80025CB0->unk68(&car->trackPos);
        D_80025CB0->unk74(&car->mtx, &car->trackPos);
        D_80025CB0->unk0C(&car->trackPos, &pos, NULL);
        D_80025CB0->unk44(&car->trackPos, &heading, &slope);
        func_motn_00F54(car, &pos, heading, 17.8816f);
    } else {
        car->histTimer = 1.0f;
        if (car->unkF8 == -1) {
            i = ++car->histIdx;
            if (i >= 10) {
                car->histIdx = 0;
                i = 0;
            }
            car->unkF8 = i;
        } else {
            car->histIdx = car->unkF8;
            i = car->unkF8;
        }
        func_motn_00F54(car, &car->hist[i].pos, car->hist[i].unkC, 17.8816f);
    }
    D_motn_B00004->unk14(pl->anim, 0xA, 0, 0);
    car->unk111 = 1;
    car->unk114 = 3.0f;
    if (D_80025CAC != NULL) {
        D_80025CAC->unk4C(1);
    }
    func_motn_09B3C(car);
    func_motn_12E44(car);
    D_80025C7C->unk10(pl->cam, -1);
    D_80025C7C->unk14(pl->cam);
    car->unk714 = 17.8816f;
}
//@ func_motn_03C04
void func_motn_03C04(Car *car) {
    Player *pl;
    s32 flash;
    s32 ms;

    pl = car->player;
    if (car->unk714 > 0.0f) {
        car->vel.y = car->unk714;
        car->vel.x = car->vel.z = 0.0f;
        car->unk990.x = car->unk990.y = car->unk990.z = 0.0f;
        car->unk714 = -10.0f;
    }
    if (car->unk111 != 0) {
        if (car->unk70C == 5 || car->unk70C == 7) {
            car->unk114 = 0.0f;
            car->unk111 = 0;
            if (D_80025CAC != NULL) {
                D_80025CAC->unk4C(0);
            }
        } else if (car->unk114 > 0.0f || car->unk111 == 2) {
            ms = car->unk114 * 1000.0f;
            flash = (ms % 160U > 80) ? 1 : 0;
            car->unk114 -= D_80025CF0.unk80;
            car->unk111 = 1;
            D_motn_B00004->unk14(pl->anim, 0x1B, flash, 0);
        } else {
            car->unk114 = 0.0f;
            car->unk111 = 0;
            if (D_80025CAC != NULL) {
                D_80025CAC->unk4C(0);
            }
            D_motn_B00004->unk14(pl->anim, 0x1B, 1, 0);
        }
    }
}
//@ func_motn_03DA4
void func_motn_03DA4(Car *car, CollRef *ref, s32 port) {
    s32 ai;
    s32 idx;

    idx = D_motn_B00008->unk1C(port);
    if (D_80025CAC != NULL) {
        ai = D_80025CAC->unk38(port);
    } else {
        ai = -1;
    }
    if (car->unk111 != 0 && (idx >= 0 || ai >= 0)) {
        ref->unkA = 0;
    } else if (idx >= 0 && D_motn_B00008->unk18(idx)->car->unk111 != 0) {
        ref->unkA = 0;
    }
}
//@ func_motn_03E74
void func_motn_03E74(Car *car, f32 steer, s32 active, f32 dt) {
    f32 k;
    f32 grip;
    f32 prev;
    f32 avg;
    f32 diff;
    CarParams *p;
    s32 i;
    s32 which;

    p = car->params;
    which = 0;
    if (active != 0 && car->unkA3C == 0) {
        which = 1;
    }
    k = func_motn_15828(car->unk6C4, which);
    grip = D_80025C68->eval(&D_motn_D00284, car->unk6C4) * p->unk104;
    func_motn_0424C(car);
    if (D_80025CF0.unk40 != 0) {
        avg = 0.0f;
        for (i = 0; i < 4; i++) {
            avg += car->wheels[i].unk18;
        }
        avg = avg * 0.25;
        if (((car->unk6D4 > 0) ? car->unk6D4 : -car->unk6D4) <= ((steer > 0) ? steer : -steer)) {
            if (((car->unk6D4 >= 0.0f) ? 1.0f : -1.0f) == ((steer >= 0.0f) ? 1.0f : -1.0f)) {
                if (p->unk160 < ((car->unk6D4 > 0) ? car->unk6D4 : -car->unk6D4)) {
                    steer = (p->unk164 * (avg - 0.9f) + 1) * car->unk6D4;
                }
            }
        }
    }
    car->unk6D4 = steer;
    steer = D_80025C68->eval(&D_motn_D0065C, steer) * k * car->params->unk100;
    prev = car->unk694;
    grip *= (diff = steer - car->unk694);
    if (car->unk694 * steer < 0.0f || steer == 0.0f ||
        (car->unk694 * steer > 0.0f && ((car->unk694 > 0) ? car->unk694 : -car->unk694) > ((steer > 0.f) ? steer : -steer))) {
        grip *= car->params->unk108;
    }
    if (car->unk698 * grip < 0.0f) {
        grip = 0.0f;
    }
    car->unk698 = grip;
    car->unk694 += grip * dt;
    if ((steer - car->unk694) * diff < 0.0f) {
        car->unk694 = steer;
    }
    if (car->unk694 < -89.9f) {
        car->unk694 = -89.9f;
    } else if (car->unk694 > 89.9f) {
        car->unk694 = 89.9f;
    }
    car->unk69C = car->unk694 - prev;
    car->unk6A0 = D_80025C2C->cosF(car->unk694 * 0.0174533f);
    car->unk6A4 = D_80025C2C->sinF(car->unk694 * 0.0174533f);
}
//@ func_motn_0424C
void func_motn_0424C(Car *car) {
    f32 front;
    Surface *s;
    f32 grip;
    s32 i;
    f32 rear;

    grip = 1.0f;
    s = D_motn_B00004->unk2C(car->wheels[2].unk12C);
    if (D_80025CF0.unkA4 != 6 && s != NULL) {
        grip = s->unk0;
    }
    car->unk704 = grip;
    front = D_80025C68->eval(&D_motn_D00514, car->unk6C4);
    rear = D_80025C68->eval(&D_motn_D005B8, car->unk6C4);
    for (i = 0; i < 4; i++) {
        switch (i) {
            case 0:
            case 1:
                car->wheels[i].unk20 = grip * front * car->params->unkE0;
                break;
            case 2:
            case 3:
                car->wheels[i].unk20 = grip * rear * car->params->unkE4;
                break;
        }
    }
}
//@ func_motn_0441C
void func_motn_0441C(Car *car, s32 accel, f32 dt) {
    CarParams *p;
    Player *pl;
    s32 boost;
    Surface *gear;
    f32 ratio;

    pl = car->player;
    p = car->params;
    boost = pl->unk58 != 0 || pl->unk1D != 0;
    if (accel != 0) {
        if (boost) {
            car->unk6AC += 10.0f * p->unk128 * dt;
            car->unk6AC = D_80025C80->unk54(car->unk6AC, 2.0f * p->unk12C, 0.0f);
        } else {
            car->unk6AC += p->unk128 * dt;
            car->unk6AC = D_80025C80->unk54(car->unk6AC, p->unk12C, 0.0f);
        }
    } else {
        ratio = p->unk11C / p->unk120;
        gear = D_motn_B00004->unk2C(car->wheels[2].unk12C);
        if (gear != NULL) {
            car->unk6AC = ((1.0f + ratio) - gear->unk4) * p->unk120;
        } else {
            car->unk6AC = p->unk120 * ratio;
        }
    }
}
//@ func_motn_0456C
void func_motn_0456C(Car *car, s32 steering, s32 braking, f32 steer, s32 airborne) {
    CarParams *p;
    f32 sign;
    f32 target;
    f32 lim;

    p = car->params;
    if (steering != 0) {
        if (car->unk688 < 100 && ((steer > 0.0f) ? steer : -steer) == 1.0f) {
            car->unk688 = 100;
            car->unk684 = steer * 0.1f;
            car->unk6AC = p->unk12C * 0.25;
            return;
        }
        if (car->unk688 != 0 && car->unk6C4 > 3.0f && airborne == 0) {
            target = D_80025C80->unk54(car->unk6C4 - 3.0f, 25.0f, 0) * (steer * p->unkF0);
            sign = (car->unk684 >= 0.0f) ? 1.0f : -1.0f;
            car->unk684 += ((f32)((car->vel.y >= 0.0f) ? 1 : -1) * target - car->unk684) * 0.1f;
            lim = sign * 0.033f;
            if (lim < 0 && lim < car->unk684) {
                car->unk684 = lim;
            } else if (sign > 0 && car->unk684 < lim) {
                car->unk684 = lim;
            }
            if (D_80025CF0.unkA4 == 6) {
                if (sign != (f32)((steer >= 0.0f) ? 1 : -1)) {
                    car->unk684 = -lim;
                }
            }
            car->unk990.z -= car->unk684;
            if (((car->wheels[2].unk1C > 0.0f) ? car->wheels[2].unk1C : -car->wheels[2].unk1C) < 15.0f) {
                car->unk6AC = p->unk12C;
            } else {
                car->unk6AC = p->unk12C * 0.25;
            }
            return;
        }
        if (braking != 0) {
            car->unk6AC = 0;
        } else {
            car->unk6AC = p->unk12C;
        }
    } else if (car->unk70C != 2) {
        if (car->unk688 > 0) {
            car->unk688--;
        }
        car->unk684 = 0;
    }
}
//@ func_motn_04868
// Counter-steer assistance. The sign is a float variable assigned from an int conditional and the
// difference is named (`d`): with variables as operands the optimiser keeps the constants as
// the first operands of the products, as in the ROM (MEASURED).
void func_motn_04868(Car *car, s32 assist, u32 turbo, f32 steer) {
    f32 x;
    f32 s;
    f32 d;

    if (car->unk6C4 < 20.0f) {
        car->unk680 *= car->unk6C4 * 0.05f;
    } else if (car->unkA3C != 0) {
        car->unk680 = 0.0f;
    } else if (((steer > 0) ? steer : -steer) < 0.01f) {
        car->unk680 *= 0.95f;
    } else {
        x = car->unk680;
        if (((x >= 0) ? 1 : -1) == ((steer >= 0) ? 1 : -1) && ((x > 0) ? x : -x) > 0.01f) {
            car->unk680 = x * 0.75f;
        } else if (((x >= 0) ? 1 : -1) != ((car->wheels[2].unk1C >= 0) ? 1 : -1) && ((x > 0) ? x : -x) > 0.01f) {
            car->unk680 = x * 0.75f;
        } else if (((steer > 0) ? steer : -steer) > 0.95f && turbo != 0) {
            s = (s32)((steer >= 0) ? 1 : -1);
            d = steer - 0.5f * s;
            car->unk680 = x - 0.03f * d;
        } else if (((x > 0) ? x : -x) > 0.01f && assist != 0) {
            s = (s32)((steer >= 0) ? 1 : -1);
            d = steer - 0.5f * s;
            car->unk680 = x - 0.01f * d;
        } else if (((x > 0) ? x : -x) < 0.01f) {
            car->unk680 = 0.0f;
        } else {
            car->unk680 = x * 0.98f;
        }
    }
    car->unk680 = D_80025C80->unk54(car->unk680, 1.1f, -1.1f);
    if (((car->unk680 > 0) ? car->unk680 : -car->unk680) > 1.0f) {
        car->unk990.z += car->unk680 * 1.1f;
    }
}
//@ func_motn_04BF0
void func_motn_04BF0(Car *car, Mtx4F *m) {
    D_80025BFC->copy(m, &car->mtx);
}
//@ func_motn_04C24
void func_motn_04C24(Car *car, s32 accel, s32 brake, s32 hand, s32 shift, s32 reverse) {
    f32 rpm;
    f32 x;
    f32 lo;
    f32 hi;
    f32 k;
    f32 step;
    f32 a;
    CarParams *p;
    Player *pl;
    CarAnim *anim;
    s32 dir;

    pl = car->player;
    p = car->params;
    anim = pl->anim;
    if (car->unk690 > 0) {
        car->unk690 -= D_80025CF0.unk80;
    }
    if (accel != 0) {
        car->unk6B0 += p->unk150 * D_80025CF0.unk80;
        if (car->unk6B0 < 0.25f) {
            car->unk6B0 = 0.25f;
        } else if (car->unk6B0 > 1.0f) {
            car->unk6B0 = 1.0f;
        }
    } else {
        car->unk6B0 -= p->unk154 * D_80025CF0.unk80;
        if (car->unk6B0 < 0.f) {
            car->unk6B0 = 0;
        } else if (car->unk6B0 > 1.0f) {
            car->unk6B0 = 1.0f;
        }
    }
    rpm = (car->vel.y * 60.0f) / (6.2831855f * p->unk14);
    car->unk6B4 = p->unk174[car->unk11C - 2] * p->unk188;
    x = car->unk6B4 * rpm;
    anim->unk20 = 0;
    if (D_80025CF0.unk88 == 3) {
        if (accel != 0) {
            x = p->unk134;
        } else {
            x = p->unk130;
        }
    } else {
        if (car->unk118 == 1) {
            if (car->unk70C == 2) {
                if (accel != 0) {
                    x = p->unk134;
                } else {
                    x = p->unk130;
                }
            } else {
                if (car->unk11C == 1) {
                    car->unk11C = 2;
                }
                if (p->unk138 < x && p->unk168 >= car->unk11C && car->unk11C > 0) {
                    car->unk11C++;
                    anim->unk20 = 1;
                } else if (car->unk11C >= 3 && x < p->unk140[car->unk11C - 3]) {
                    car->unk11C--;
                    anim->unk20 = -1;
                }
                if (reverse != 0 && car->unk11C >= 2) {
                    car->unk11C = 0;
                    anim->unk20 = -1;
                } else if (reverse == 0 && car->unk11C == 0) {
                    car->unk11C = 2;
                    anim->unk20 = 1;
                }
            }
        } else {
            if (p->unk168 >= car->unk11C && shift == 1) {
                car->unk11C++;
                anim->unk20 = shift;
            } else if (car->unk11C > 0 && shift == -1) {
                car->unk11C--;
                anim->unk20 = shift;
            }
            reverse = car->unk11C == 0;
            if (car->unk11C == 1 || car->unk70C == 2) {
                if (accel != 0) {
                    x = p->unk134;
                } else {
                    x = p->unk130;
                }
            }
        }
        if (anim->unk20 != 0) {
            car->unk6E0 = 0.3f;
            car->unk6B4 = p->unk174[car->unk11C - 2] * p->unk188;
            if (car->unk70C != 2) {
                x = car->unk6B4 * rpm;
            }
        }
    }
    if (accel != 0 && car->unk11C != 1 && car->unk70C != 2) {
        dir = (car->vel.y >= 0.0f) ? 1 : -1;
        if (D_80025C80->unk120() > 0.98f) {
            car->unk6B8 = -car->unk6B8;
        } else {
            k = (car->unk6B8 > 0.0f) ? car->unk6B8 : -car->unk6B8;
            if (k < 0.85f) {
                car->unk6B8 = 0.85f;
            } else if (car->unk6B8 > 1.15f) {
                car->unk6B8 = -1.15f;
            }
        }
        if (car->unk6B8 > 0.0f) {
            car->unk6B8 *= 1.005f;
        } else {
            car->unk6B8 *= 0.998f;
        }
        if ((dir > 0 && reverse != 0) || (dir < 0 && reverse == 0)) {
            if (x < ((car->unk6B8 > 0.0f) ? car->unk6B8 : -car->unk6B8) * 4500.0f / car->unk704) {
                x = ((car->unk6B8 > 0.0f) ? car->unk6B8 : -car->unk6B8) * 4500.0f / car->unk704;
            }
            car->unk6AC = p->unk12C * 10.0f;
        } else if (hand != 0 || brake != 0 || ((car->vel.y > 0.0f) ? car->vel.y : -car->vel.y) < 3.0f) {
            if (x < ((car->unk6B8 > 0.0f) ? car->unk6B8 : -car->unk6B8) * 4500.f / car->unk704) {
                x = ((car->unk6B8 > 0.0f) ? car->unk6B8 : -car->unk6B8) * 4500.f / car->unk704;
            }
        }
    }
    step = p->unk13C * D_80025CF0.unk80;
    car->unk120 += D_80025C80->unk54(x - car->unk120, step, -0.5f * step);
    if (car->unk120 < p->unk130) {
        car->unk120 = p->unk130;
    } else if (car->unk120 > p->unk134) {
        car->unk120 = p->unk134;
    }
    if (car->unk70C == 2) {
        if (car->unk11C != 1) {
            car->unk6C8 = car->unk120 / car->unk6B4;
            car->unk6CC = car->unk6C8;
        }
        if (brake != 0) {
            car->unk6C8 = 0.f;
            car->unk6CC = 0;
        }
    } else {
        car->unk6C8 = rpm;
        car->unk6CC = rpm;
    }
    if (hand != 0) {
        car->unk6CC = 0;
    }
    car->unk110 = (x - car->unk120 > 50.0f);
    lo = D_80025C68->eval(&D_motn_D00848, x);
    hi = D_80025C68->eval(&D_motn_D007A4, car->unk120);
    if (reverse != 0) {
        hi *= 100.0f;
    }
    a = (car->unk690 > 0.f) ? D_motn_D0000C : 0.f;
    car->unk124 = car->unk6B0 * ((a + hi) - lo) + lo;
    k = D_80025C68->eval(&D_motn_D008EC, car->unk6C4) * (p->unk158 + car->unk1280);
    if (p->unk134 < x) {
        car->unk124 = lo;
    } else if (accel != 0) {
        car->unk124 *= k;
    } else if (brake != 0 || hand != 0) {
        car->unk124 = 0.f;
    } else {
        car->unk124 *= p->unk15C;
    }
    if (car->unk11C == 1) {
        car->unk110 = 0;
        car->unk124 = 0.f;
    }
    if (((car->unk6C4 > 0.0f) ? car->unk6C4 : -car->unk6C4) < 8.9408f) {
        car->unk110 = 0;
    }
}
//@ func_motn_05540
void func_motn_05540(Car *car) {
    u16 i;

    for (i = 0; i < 4; i++) {
        func_motn_056A0(car, &car->wheels[i], &car->wheels[i].unk3C);
        func_motn_055BC(&car->wheels[i]);
    }
}
//@ func_motn_055BC
void func_motn_055BC(Wheel *w) {
    f32 speed;

    speed = (w->unk3C.y > 0.0f) ? w->unk3C.y : -w->unk3C.y;
    if (speed < 0.001f) {
        w->unk1C = 0.0f;
    } else {
        w->unk1C = D_80025C80->unk58(D_80025C80->unk68(w->unk3C.x, w->unk3C.y) * 57.29578f);
        if (speed < 0.01f) {
            w->unk1C *= (speed - 0.001f) / 0.009f;
        }
    }
}
//@ func_motn_056A0
void func_motn_056A0(Car *car, Wheel *w, Vec3F *out) {
    f32 vx = car->vel.x - car->unk990.z * w->pos.y;
    f32 vy = car->vel.y + car->unk990.z * w->pos.x;

    if (w->unk0 < 2) {
        out->x = car->unk6A0 * vx - car->unk6A4 * vy;
        out->y = car->unk6A4 * vx + car->unk6A0 * vy;
    } else {
        out->x = vx;
        out->y = vy;
    }
    out->z = 0.0f;
}
//@ func_motn_05720
void func_motn_05720(Car *car, Wheel *w, Vec3F *out) {
    Vec3F v;

    D_80025C04->cross(&v, &car->unk990, &w->pos);
    D_80025C04->add(&v, &v, &car->vel);
    out->x = D_80025C04->dot(&v, &w->unk7C);
    out->y = D_80025C04->dot(&v, &w->unk88);
    out->z = 0.0f;
}
void func_motn_057E4(Car *car, s32 braking) {
    f32 zero;
    f32 x;
    f32 torque;
    f32 slip;
    f32 a;
    Wheel *w;
    u16 i;
    u16 idx;
    CarParams *p;
    f32 k;
    f32 sign;

    zero = 0.0f;
    p = car[(s32)zero * 0].params;
    torque = car->unk6AC / p->unk14;
    // The discarded sum consumes two floating-point scratch registers. The
    // empty test gives the following double comparison its own allocation block.
    k = car->unk6B4 + car->unk6C4;
    if (braking) {}
    if (!(car->unk684 < 0.00001 && car->unk684 > -0.00001)) {
        car->wheels[0].unk1C = car->wheels[2].unk1C;
        car->wheels[1].unk1C = car->wheels[3].unk1C;
    }
    for (i = 0; i < car->unk1130; i++) {
        idx = car->unk1134[i].wheel;
        w = &car->wheels[idx];
        sign = (w->unk3C.y > 0) ? w->unk3C.y : -w->unk3C.y;
        x = (sign > 0.00001f) ? ((w->unk3C.y > zero) ? 1.0f : -1.0f) : zero;
        w->unk24 = -x * torque;
        if (braking == 0 && idx >= 2) {
            // This dead read preserves the initial sum through redundant-store
            // removal; the assembler removes both after register assignment.
            a = k;
            k = car->unk124 * 0.5f * car->unk6B4 / p->unk14;
            w->unk24 += k;
        }
        slip = (w->unk1C > zero) ? w->unk1C : -w->unk1C;
        a = D_80025C80->unk58(w->unk1C - 57.29578f * car->unk680);
        if (slip < 0.01f || car->unk1130 < 3 + (s32)slip * 0) {
            w->unk28 = zero;
        } else {
            sign = (a != zero) ? ((a >= zero) ? 1.0f : -1.0f) : zero;
            x = (a > zero) ? a : -a;
            w->unk28 = D_80025C68->eval(&D_motn_D00700, x) * -sign;
        }
        if (car->unk6C4 < 1.0f) {
            w->unk18 = 1.0f;
        } else if (braking != 0) {
            w->unk18 = zero;
        } else if (slip < 5.0f) {
            w->unk18 = 1.0f;
        } else if (slip > 30.0f) {
            w->unk18 = zero;
        } else {
            w->unk18 = 1.167f - slip / 30.0f;
        }
    }
}
//@ func_motn_05B44
void func_motn_05B44(Car *car, Wheel *w, u16 mode) {
    f32 lenSq;
    f32 max;
    f32 k;

    max = w->unk20 * w->unkC.z;
    if (mode >= 3) {
        w->unk28 *= max;
    } else {
        w->unk28 = ((((w->unk3C.x > 0) ? w->unk3C.x : -w->unk3C.x) > 0.00001f) ? ((w->unk3C.x > 0.0f) ? 1.0f : -1.0f) : 0.0f) * (-0.3f * w->unkC.z);
    }
    if (w->unkC.z > 0.0f) {
        lenSq = w->unk28 * w->unk28 + w->unk24 * w->unk24;
        if (max * max < lenSq) {
            k = max / D_80025C2C->sqrtF(lenSq);
            if (D_80025CF0.unkA4 != 6) {
                k = D_80025C68->eval(&D_motn_D00470, k);
            }
            w->unk28 *= k;
            w->unk24 *= k;
            w->unk18 *= k;
        }
        if (w->unk0 == 0 || w->unk0 == 1) {
            w->unkC.x = w->unk28 * car->unk6A0 + w->unk24 * car->unk6A4;
            w->unkC.y = w->unk24 * car->unk6A0 - w->unk28 * car->unk6A4;
        } else {
            w->unkC.x = w->unk28;
            w->unkC.y = w->unk24;
        }
    } else {
        w->unkC.x = 0.0f;
        w->unkC.y = 0.0f;
        w->unk28 = 0.0f;
        w->unk24 = 0.0f;
    }
}
//@ func_motn_05D7C
void func_motn_05D7C(Car *car, Wheel *w, u16 idx) {
    CarParams *p = car->params;

    w->unk0 = idx;
    w->unk18 = 1.0f;
    switch (idx) {
        case 0:
            w->pos.x = p->unk0;
            w->pos.y = p->unk8;
            w->unk20 = p->unkE0;
            break;
        case 1:
            w->pos.x = -p->unk0;
            w->pos.y = p->unk8;
            w->unk20 = p->unkE0;
            break;
        case 2:
            w->pos.x = p->unk4;
            w->pos.y = -p->unkC;
            w->unk20 = p->unkE4;
            break;
        case 3:
            w->pos.x = -p->unk4;
            w->pos.y = -p->unkC;
            w->unk20 = p->unkE4;
            break;
    }
    w->pos.z = -p->unk10 - p->unk70;
    w->seg.flags = 1;
}
//@ func_motn_05E5C
void func_motn_05E5C(s32 arg0) {
}
//@ func_motn_05E64
void func_motn_05E64(void) {
    if (D_motn_B00090 != NULL) {
        if (D_motn_B00090->unk6D8 != 0) {
            func_motn_06A58(D_motn_B00090);
        }
        if (D_motn_B00038 != 0) {
            func_motn_066E4(D_motn_B00090);
        }
    }
}
//@ func_motn_05EBC
void func_motn_05EBC(f32 len, f32 width, s16 r, s16 g, s16 b) {
    f32 head;
    s16 tip;
    s16 hw;
    f32 w;

    head = width;
    if (((len > 0.0f) ? len : -len) < width) {
        head = (len > 0.0f) ? len : -len;
    }
    if (len > 0.0f) {
        tip = (len - head) * 100.0f;
    } else {
        tip = (len + head) * 100.0f;
    }
    D_80025C38->beginPoly();
    w = width * 100.0f;
    hw = w / 2;
    D_80025C38->vtx(-hw, 0, 0, 0, 0, r, g, b, 255);
    D_80025C38->vtx(-hw, tip, 0, 0, 0, r, g, b, 255);
    D_80025C38->vtx(hw, tip, 0, 0, 0, r, g, b, 255);
    D_80025C38->vtx(hw, 0, 0, 0, 0, r, g, b, 255);
    D_80025C38->endPoly();
    D_80025C38->beginPoly();
    hw = w;
    D_80025C38->vtx(-hw, tip, 0, 0, 0, r, g, b, 255);
    D_80025C38->vtx(0, (s16)(len * 100.0f), 0, 0, 0, r, g, b, 255);
    D_80025C38->vtx(hw, tip, 0, 0, 0, r, g, b, 255);
    D_80025C38->endPoly();
}
//@ func_motn_061FC
void func_motn_061FC(f32 load, f32 fx, f32 fy, f32 fz, f32 x, f32 y) {
    Mtx4F m;
    f32 c;
    s16 red;
    s16 green;

    D_80025C00->unk04(3);
    D_80025C00->unk0C(0xFF, 0, 0, 0xFF);
    D_80025BFC->identity(&m);
    D_80025BFC->translate(&m, x, y, 0.0f);
    D_80025BFC->rotate(&m, 1.570797f, 'x');
    D_80025BFC->push(&m, 1);
    c = 255.0f * load;
    red = 255.0f - c;
    green = c;
    func_motn_05EBC(fz * 0.0002f, 0.1f, red, green, 0);
    D_80025BFC->pop();
    D_80025BFC->identity(&m);
    D_80025BFC->translate(&m, x, y, 0.0f);
    D_80025BFC->rotate(&m, -1.570797f, 'z');
    D_80025BFC->push(&m, 1);
    func_motn_05EBC(fx * 0.0002f, 0.1f, red, green, 0);
    D_80025BFC->pop();
    D_80025BFC->identity(&m);
    D_80025BFC->translate(&m, x, y, 0.0f);
    D_80025BFC->push(&m, 1);
    func_motn_05EBC(fy * 0.0002f, 0.1f, red, green, 0);
    D_80025BFC->pop();
}
//@ func_motn_06478
void func_motn_06478(IsctHit *hit) {
    Mtx4F scale;
    Mtx4F m;
    Mtx4F m2;

    D_80025BFC->identity(&m);
    *(Vec3F *)m.m[3] = hit->pos;
    *(Vec3F *)m.m[1] = hit->normal;
    if (((m.m[1][2] > 0.0f) ? m.m[1][2] : -m.m[1][2]) < 0.2) {
        D_80025C04->cross((Vec3F *)m.m[0], (Vec3F *)m.m[1], (Vec3F *)m.m[2]);
        D_80025C04->cross((Vec3F *)m.m[2], (Vec3F *)m.m[0], (Vec3F *)m.m[1]);
    } else {
        D_80025C04->cross((Vec3F *)m.m[2], (Vec3F *)m.m[0], (Vec3F *)m.m[1]);
        D_80025C04->cross((Vec3F *)m.m[0], (Vec3F *)m.m[1], (Vec3F *)m.m[2]);
    }
    D_80025C04->normal((Vec3F *)m.m[0], (Vec3F *)m.m[0]);
    D_80025C04->normal((Vec3F *)m.m[1], (Vec3F *)m.m[1]);
    D_80025C04->normal((Vec3F *)m.m[2], (Vec3F *)m.m[2]);
    D_80025BFC->unk08(&m2, &m);
    D_80025BFC->push(&m2, 3);
    D_80025BFC->identity(&scale);
    D_80025BFC->scale(&scale, 0.01f, 0.01f, 0.01f);
    D_80025BFC->push(&scale, 1);
    func_motn_05EBC(3.0f, 0.8f, 0, 0, 0xFF);
    D_80025BFC->pop();
    D_80025BFC->pop();
}
// debug display of the ground probe. Two register-choice levers (MEASURED): g is passed as a
// hidden second argument to the identity call, which gives its range the a1 hint; the push
// call's return value, read and folded into `r = ... * 0`, puts v0 in that block's used registers,
// so r takes v1 as in the ROM (both cost no instruction).
void func_motn_066E4(Car *car) {
    Mtx4F m4;
    IsctHit hit;
    Mtx4F m1;
    Mtx4F m2;
    s32 res;
    f32 len;
    f32 ang;
    Vec3F dir = { 0.0f, 3.0f, 0.0f };
    Vec3F up = { 0.0f, 1.0f, 0.0f };
    Vec3F norm;
    Mtx4F m3;
    Mtx4F m5;
    s16 r;
    s16 g;

    D_80025BFC->copy(&m1, &car->mtx);
    D_80025BFC->translate(&m1, 0, 2.0f, 0.35f);
    D_80025BFC->copy(&m2, &m1);
    D_80025BFC->translate(&m2, dir.x, dir.y, dir.z);
    len = D_80025C04->length(&dir);
    norm.x = dir.x / len;
    norm.y = dir.y / len;
    norm.z = dir.z / len;
    ang = D_80025C80->unk110(&norm, &up);
    res = D_80025C6C->unk54((Vec3F *)&m1.m[3][0], (Vec3F *)&m2.m[3][0], 0, 0xFF, car->player->dobj,
                            D_80025C84->cur->unk8, &hit);
    D_80025C44->unk50();
    D_80025C44->unk3C();
    D_80025C44->unk10(0x300000);
    D_80025BFC->unk08(&m3, &m1);
    D_80025BFC->push(&m3, 3);
    D_80025BFC->identity(&m4);
    D_80025BFC->scale(&m4, 0.01f, 0.01f, 0.01f);
    r = ((s32 (*)(Mtx4F *, s32))D_80025BFC->push)(&m4, 1) * 0;
    g = 0;
    if (res > 0) {
        r = 255;
    } else {
        g = 255;
    }
    ((void (*)(Mtx4F *, s32))D_80025BFC->identity)(&m5, g);
    D_80025BFC->translate(&m5, 0.0f, len, 0.0f);
    D_80025BFC->rotate(&m5, ang * 0.0174533f, 'x');
    D_80025BFC->push(&m5, 1);
    func_motn_05EBC(len, 0.8f, r, g, 0);
    D_80025BFC->pop();
    if (res != 0) {
        func_motn_06478(&hit);
    }
    D_80025BFC->pop();
    D_80025BFC->pop();
    D_80025C44->unk54();
}
//@ func_motn_06A58
void func_motn_06A58(Car *car) {
    Mtx4F m1;
    Mtx4F m0;

    D_80025C44->unk50();
    D_80025C44->unk3C();
    D_80025C44->unk10(0x300000);
    D_80025BFC->unk08(&m0, &car->mtx);
    D_80025BFC->push(&m0, 3);
    D_80025BFC->identity(&m1);
    D_80025BFC->scale(&m1, 0.01f, 0.01f, 0.01f);
    D_80025BFC->push(&m1, 1);
    func_motn_061FC(car->wheels[0].unk18, car->wheels[0].unkC.x, car->wheels[0].unkC.y, car->wheels[0].unkC.z, 70.0f, 180.0f);
    func_motn_061FC(car->wheels[1].unk18, car->wheels[1].unkC.x, car->wheels[1].unkC.y, car->wheels[1].unkC.z, -70.0f, 180.0f);
    func_motn_061FC(car->wheels[2].unk18, car->wheels[2].unkC.x, car->wheels[2].unkC.y, car->wheels[2].unkC.z, 90.0f, -150.0f);
    func_motn_061FC(car->wheels[3].unk18, car->wheels[3].unkC.x, car->wheels[3].unkC.y, car->wheels[3].unkC.z, -90.0f, -150.0f);
    D_80025BFC->pop();
    D_80025BFC->pop();
    D_80025C44->unk54();
}
extern s32 D_80025D80;
void func_motn_077A8();
void func_motn_07B44();
void func_motn_07C10();
void func_motn_07FC0();
void func_motn_08254();
void func_motn_08A84();
void func_motn_08FD4();
void func_motn_09734();
void func_motn_09C68();
void func_motn_0A3CC();
void func_motn_0B4EC();
//@ func_motn_06C30
void func_motn_06C30(Car *car) {
    Vec3F *pa;
    Vec3F *pb;
    Vec3F d;
    Vec3F inertia;
    Player *pl;
    f32 len;
    CarParams *p;
    u16 i;

    p = car->params;
    pl = car->player;
    car->unk910 = D_80025C6C->unk04();
    car->unk908 = D_80025C6C->unkC8();
    car->unk90C = D_80025C6C->unk34(car->unk910);
    D_80025C6C->unk2C(car->unk910, car->unk908);
    D_80025C6C->unk0C(car->unk910, 1, 1.0f);
    D_80025C6C->unk0C(car->unk910, 2, 0);
    D_80025C6C->unk88(car->unk910, 0xFB);
    D_80025C6C->unk0C(car->unk910, 5, pl->unk64);
    car->unk914 = D_80025C54->unkEC();
    D_80025C54->unk104(car->unk914, car->unk910);
    D_80025C54->unkF4(car->unk914);
    D_80025C54->unk110(car->unk914, 2, func_motn_08FD4, car);
    D_80025C54->unk110(car->unk914, 3, func_motn_077A8, car);
    D_80025C54->unk110(car->unk914, 4, func_motn_07C10, car);
    D_80025C54->unk110(car->unk914, 5, func_motn_07B44, car);
    car->unk918 = D_80025C54->unk3C();
    D_80025C54->unk48(car->unk918, 0xA, car->unk700);
    D_80025C54->unk48(car->unk918, 0xC, 0.0f);
    D_80025C54->unk48(car->unk918, 0xE, 1.0f);
    D_80025C54->unk70(car->unk918, D_80025D80);
    D_80025C54->unk78(car->unk918, car->unk914);
    D_80025C54->unkA0(car->unk918, 1, func_motn_09C68, car);
    D_80025C54->unkA0(car->unk918, 2, func_motn_0A3CC, car);
    D_80025C54->unkA0(car->unk918, 3, func_motn_0B4EC, car);
    D_80025C54->unkA0(car->unk918, 7, func_motn_07FC0, car);
    D_80025C54->unkA0(car->unk918, 9, func_motn_08254, car);
    D_80025C54->unkA0(car->unk918, 6, func_motn_08A84, car);
    D_80025C54->unkA0(car->unk918, 8, func_motn_09734, car);
    car->unk920.x = car->unk920.y = car->unk920.z = 0.0f;
    D_80025C54->unk48(car->unk918, 2, 1.f / p->unk84);
    inertia.x = 1.f / (p->unk84 * p->unk88);
    inertia.y = 1.f / (p->unk84 * p->unk8C);
    inertia.z = 1.f / (p->unk84 * p->unk90);
    D_80025C54->unk50(car->unk918, 3, car->unk920);
    D_80025C54->unk50(car->unk918, 4, p->unkD4);
    D_80025C54->unk50(car->unk918, 5, inertia);
    for (i = 0; i < 4; i++) {
        pa = &car->unk71C[i].a;
        pb = &car->unk71C[i].b;
        D_80025C04->copy(pa, &car->wheels[i].pos);
        pa->z = -car->unk1258;
        pb->x = pa->x;
        pb->y = pa->y;
        pb->z = 0.0f;
        car->unk888[i] = 0;
    }
    D_80025C04->copy(&car->unk71C[4].a, &p->unkA4);
    D_80025C04->set(&car->unk71C[4].b, 0.0f, 0.0f, 0.0f);
    car->unk888[4] = 0;
    D_80025C04->copy(&car->unk71C[5].a, &p->unkA4);
    car->unk71C[5].a.x *= -1.0f;
    D_80025C04->set(&car->unk71C[5].b, 0.0f, 0.0f, 0.0f);
    car->unk888[5] = 0;
    D_80025C04->copy(&car->unk71C[6].a, &p->unkBC);
    D_80025C04->set(&car->unk71C[6].b, 0.0f, 0.0f, 0.0f);
    car->unk888[6] = 0;
    D_80025C04->copy(&car->unk71C[7].a, &p->unkBC);
    car->unk71C[7].a.x *= -1.0f;
    D_80025C04->set(&car->unk71C[7].b, 0.0f, 0.0f, 0.0f);
    car->unk888[7] = 0;
    D_80025C04->copy(&car->unk71C[8].a, &p->unkB0);
    D_80025C04->set(&car->unk71C[8].b, 0.0f, 0.0f, 0.0f);
    car->unk888[8] = 0;
    D_80025C04->copy(&car->unk71C[9].a, &p->unkB0);
    car->unk71C[9].a.x *= -1.0f;
    D_80025C04->set(&car->unk71C[9].b, 0.0f, 0.0f, 0.0f);
    car->unk888[9] = 0;
    D_80025C04->copy(&car->unk71C[10].a, &p->unkC8);
    D_80025C04->set(&car->unk71C[10].b, 0.0f, 0.0f, 0.0f);
    car->unk888[10] = 0;
    D_80025C04->copy(&car->unk71C[11].a, &p->unkC8);
    car->unk71C[11].a.x *= -1.0f;
    D_80025C04->set(&car->unk71C[11].b, 0.0f, 0.0f, 0.0f);
    car->unk888[11] = 0;
    car->unk71C[12].b.x = car->unk71C[12].b.y = car->unk71C[12].b.z = 0.0f;
    D_80025C04->copy(&car->unk71C[12].a, &car->unk71C[12].b);
    car->unk71C[12].a.z = p->unk6C - p->unk10;
    if (car->unk71C[12].a.z > -0.05f) {
        car->unk71C[12].a.z = -0.05f;
    }
    car->unk888[12] = 0;
    car->unk8BC = -1000000.0f;
    for (i = 0; i < 13; i++) {
        car->unk71C[i].unk18 = 1;
        D_80025C6C->unkD8(car->unk908, &car->unk71C[i], car->unk888[i]);
        switch (car->unk888[i]) {
        case 0:
            len = D_80025C04->length(&car->unk71C[i].a);
            if (car->unk8BC < len) {
                car->unk8BC = len;
            }
            break;
        case 1:
            len = D_80025C04->length(&car->unk71C[i].b);
            if (car->unk8BC < len) {
                car->unk8BC = len;
            }
            break;
        case 2:
            len = D_80025C04->length(&car->unk71C[i].b);
            if (car->unk8BC < len) {
                car->unk8BC = len;
            }
            len = D_80025C04->length(&car->unk71C[i].a);
            if (car->unk8BC < len) {
                car->unk8BC = len;
            }
            break;
        }
    }
    car->unk8A4[0] = -p->unkBC.x;
    car->unk8A4[1] = p->unkBC.y;
    car->unk8A4[2] = car->unk71C[12].a.z;
    car->unk8A4[3] = p->unkA4.x;
    car->unk8A4[4] = p->unkA4.y;
    car->unk8A4[5] = p->unkA4.z + 0.25f;
    D_80025C54->unk68(car->unk918, car->unk8A4);
    D_80025C54->unkFC(car->unk914, 1, p->unk94);
    D_80025C54->unkFC(car->unk914, 2, p->unk98);
    car->unk8C0 = p->unk9C * 0.44704f;
    for (i = 0; i < 4; i++) {
        D_80025C04->sub(&car->unkA0C[i], &car->unk71C[i].a, &car->unk920);
    }
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            D_80025C04->copy(&car->unk1248, &car->unk71C[i].b);
        } else {
            D_80025C04->add(&car->unk1248, &car->unk1248, &car->unk71C[i].b);
        }
        D_80025C04->add(&car->unk1248, &car->unk1248, &car->unk71C[i].a);
        car->unk71C[i].a.z = car->wheels[i].pos.z;
    }
    D_80025C04->mul(&car->unk1248, &car->unk1248, 0.125f);
    D_80025C04->sub(&d, &car->unk1248, &car->unk71C[0].b);
    car->unk1254 = D_80025C04->length(&d);
}
//@ func_motn_077A8
void func_motn_077A8(CollRef *ref, Car *car) {
    IsctHit *hit;
    s32 obj;
    u32 id;
    Vec3F v;
    Player *pl;
    u16 type;
    s32 surf;
    s32 w;

    obj = 0;
    pl = car->player;
    hit = ref->hit;
    switch (hit->kind) {
        case 8:
            if (car->unk127C == hit->unk0C) {
                ref->unkA = 0;
                return;
            }
            obj = D_80025CA4->unk14(hit->unk0C & 0xFFFFFF);
            if (D_80025C20->unk04(hit->surface & 0xFFF) == 0x13) {
                if (hit->unk4C != 1) {
                    D_80025C6C->unk90(hit, &car->unk944);
                }
                D_80025CE8->unk04(pl->idx, 0.5f, 0.3f, 0.0f);
                func_motn_154B8(car, hit->unk0C, &hit->point);
                ref->unkA = 0;
            }
            break;
        case 24:
            if (D_80025C20->unk04(hit->surface & 0xFFF) == 0x13) {
                D_80025CE8->unk04(pl->idx, 0.5f, 0.3f, 0.0f);
                func_motn_14BB0(car, hit);
                ref->unkA = 0;
            }
            break;
        case 2:
            id = hit->unk0C & 0xFFFFFF;
            func_motn_03DA4(car, ref, id);
            if (car->unk70C == 0) {
                car->unk70C = 1;
                return;
            }
            obj = D_80025CA4->unk10(id);
            break;
        case 1:
            surf = D_80025C1C->unk1C(pl->unk64, hit->unk0C);
            type = D_80025C20->unk04(surf & 0xFFF);
            if (type == 0x14) {
                func_motn_09AD4(car, hit);
                ref->unkA = 0;
            } else if (type == 0x1A || type == 0x1D) {
                ref->unkA = 0;
            } else if (type == 4) {
                func_motn_098B8(car, hit);
                ref->unkA = 0;
            }
            break;
        case 4:
            func_motn_098B8(car, hit);
            ref->unkA = 0;
            break;
    }
    if (obj != 0) {
        func_motn_08EF8(car, &v, ref);
        if (D_80025CA4->unk0C(obj, &v, car->player) != 0) {
            car->unk127C = hit->unk0C;
            ref->unkA = 0;
            return;
        }
    }
    w = ref->unk4;
    if ((w >= 0 && w < 4 && car->wheels[w].unk4 != 5) ||
        (car->unk10E2 >= 3 && car->unk10E0 < 3 && car->unk8C4 < D_80025C04->dot(&hit->normal, &car->unk9E4))) {
        ref->unkA = 0;
    }
}
//@ func_motn_07B44
void func_motn_07B44(Hit *hit, Car *car) {
    s32 obj = 0;

    switch (hit->type) {
        case 8:
            obj = D_80025CA4->unk14(hit->id & 0xFFFFFF);
            break;
        case 2:
            obj = D_80025CA4->unk10(hit->id & 0xFFFFFF);
            break;
    }
    if (obj != 0 && D_80025CA4->unk0C(obj, &car->unk9D8, car->player) != 0) {
        car->unk127C = hit->id;
    }
}
//@ func_motn_07C10
// Wheel collision. The four zero-cost terms on car in `obj`'s initialisation raise car's colouring
// priority (car s0, ref s1 as in the ROM); the declaration order places pl and hit at the ROM's
// homes (sp+0x34, sp+0x30) (MEASURED).
void func_motn_07C10(CollRef *ref, Car *car) {
    s32 surf;
    s32 obj;
    u32 id;
    Vec3F v;
    Player *pl;
    IsctHit *hit;
    u16 type;

    obj = (u32)car * 0 + (u32)car * 2 * 0 + ((u32)car >> 1) * 0 + ((u32)car >> 4) * 0;
    pl = car->player;
    hit = ref->hit;
    switch (hit->kind) {
        case 2:
            id = hit->unk0C & 0xFFFFFF;
            func_motn_03DA4(car, ref, id);
            obj = D_80025CA4->unk10(id);
            break;
        case 8:
            if (car->unk127C == hit->unk0C) {
                ref->unkA = 0;
                return;
            }
            obj = D_80025CA4->unk14(hit->unk0C & 0xFFFFFF);
            if (D_80025C20->unk04(hit->surface & 0xFFF) == 0x13) {
                if (hit->unk4C != 1) {
                    D_80025C6C->unk90(hit, &car->unk944);
                }
                D_80025CE8->unk04(pl->idx, 0.5f, 0.3f, 0.0f);
                func_motn_154B8(car, hit->unk0C, &hit->point);
                ref->unkA = 0;
            }
            break;
        case 1:
            surf = D_80025C1C->unk1C(pl->unk64, hit->unk0C);
            type = D_80025C20->unk04(surf & 0xFFF);
            if (type == 0x14) {
                func_motn_09AD4(car, hit);
                ref->unkA = 0;
            } else if (type == 0x1A || type == 0x1D) {
                ref->unkA = 0;
            } else if (type == 4) {
                func_motn_098B8(car, hit);
                ref->unkA = 0;
            }
            break;
        case 4:
            func_motn_098B8(car, hit);
            ref->unkA = 0;
            break;
    }
    if (obj != 0) {
        switch (car->unk888[ref->unk4]) {
            case 0:
                ref->unk8 = 0;
                break;
            case 1:
                ref->unk8 = 1;
                break;
            case 2:
                if (hit->t < 0.5f) {
                    ref->unk8 = 1;
                } else {
                    ref->unk8 = 0;
                }
                break;
        }
        func_motn_08EF8(car, &v, ref);
        if (D_80025CA4->unk0C(obj, &v, car->player) != 0) {
            ref->unkA = 0;
            car->unk127C = hit->unk0C;
        }
    }
    if (ref->unk4 < 4) {
        ref->unkA = 0;
        if (D_80025CF0.unk44 == 8 && ((car->trackPos.dist > 4660.0f && car->trackPos.dist < 4960.0f) ||
                                      (car->trackPos.dist > 12683.0f && car->trackPos.dist < 12983.0f) ||
                                      (car->trackPos.dist > 20706.0f && car->trackPos.dist < 21006.0f))) {
            ref->unkA = 1;
        }
    }
}
//@ func_motn_07FC0
void func_motn_07FC0(CollRef *ref, Car *car) {
    IsctHit *hit;
    s32 obj;
    u32 id;
    Vec3F v;
    Player *pl;
    u16 type;
    s32 surf;

    obj = 0;
    hit = ref->hit;
    pl = car->player;
    switch (hit->kind) {
        case 2:
            id = hit->unk0C & 0xFFFFFF;
            func_motn_03DA4(car, ref, id);
            obj = D_80025CA4->unk10(id);
            break;
        case 8:
            if (car->unk127C == hit->unk0C) {
                ref->unkA = 0;
                return;
            }
            obj = D_80025CA4->unk14(hit->unk0C & 0xFFFFFF);
            if (D_80025C20->unk04(hit->surface & 0xFFF) == 0x13) {
                if (hit->unk4C != 1) {
                    D_80025C6C->unk90(hit, &car->unk944);
                }
                D_80025CE8->unk04(pl->idx, 0.5f, 0.3f, 0.0f);
                func_motn_154B8(car, hit->unk0C, &hit->point);
                ref->unkA = 0;
            }
            break;
        case 1:
            surf = D_80025C1C->unk1C(pl->unk64, hit->unk0C);
            type = D_80025C20->unk04(surf & 0xFFF);
            if (type == 0x14) {
                func_motn_09AD4(car, hit);
                ref->unkA = 0;
            } else if (type == 0x1A || type == 0x1D) {
                ref->unkA = 0;
            } else if (type == 4) {
                func_motn_098B8(car, hit);
                ref->unkA = 0;
            }
            break;
        case 4:
            func_motn_098B8(car, hit);
            ref->unkA = 0;
            break;
    }
    if (obj != 0) {
        D_80025BFC->unkB0(&car->mtx, &v, &car->vel);
        if (D_80025CA4->unk0C(obj, &v, car->player) != 0) {
            ref->unkA = 0;
            car->unk127C = hit->unk0C;
        }
    }
}
typedef struct { u16 v[4]; } U16x4;
u16 func_motn_087DC(Car *car, s32 *ids, DynGroupEntry **entries);
void func_motn_08254(s32 obj, Car *car) {
    Player *pl = car->player;
    Wheel *w;
    s32 any;
    U16x4 arr = { 0, 0, 0, 0 };
    s32 flag[1];
    Vec3F p;
    Vec3F q;
    Vec3F v;
    Vec3F off;
    u16 i;
    f32 base;
    f32 d;
    IsctHit hit;
    s32 ids[8];
    Mtx4F m2;

    any = 0;
    if (car->unk70C != 1) {
        return;
    }
    flag[0] = 1;
    func_motn_087DC(car, ids, NULL);
    for (i = 0; i < 4; i++) {
        D_80025C04->copy(&p, &car->wheels[i].unk4C);
        v.x = car->wheels[i].pos.x;
        v.y = car->wheels[i].pos.y;
        // The zero-valued index references the wheel base, keeping that optimiser temporary
        // live here: the temporary for &car->mtx then takes the ROM's spill slot (sp+0x5C).
        v.z = -car->params[(s32)&car->wheels[i] * 0].unk10;
        D_80025BFC->unk48(&car->mtx, &q, &v);
        if (D_80025C6C->unkA8(&q, 0xFF, pl->unk64, pl->dobj, &hit) != 0) {
            if (hit.kind == 1 && D_80025C20->unk04(D_80025C1C->unk1C(pl->unk64, hit.unk0C) & 0xFFF) == 4) {
                hit.kind = 4;
            }
            if (hit.kind != 4) {
                if (D_80025C04->dot(&car->unk9E4, &hit.normal) < car->unk8C4) {
                    any = 0;
                    break;
                }
                any = 1;
                arr.v[i] = 1;
            }
        }
    }
    if (any == 0) {
        D_80025C6C->unk60(0, NULL);
        return;
    }
    D_80025C04->sub(&v, (Vec3F *)&car->mtx.m[3][0], &car->unk1270);
    d = D_80025C04->length(&v) * car->unk8C8 + car->params->unk6C + car->params->unk70;
    if (d < car->params->unk10 + car->params->unk70) {
        d = car->params->unk10 + car->params->unk70;
    }
    D_80025C04->mul(&off, (Vec3F *)&car->mtx.m[2][0], d);
    base = d - car->params->unk10 - car->params->unk70;
    car->unk1130 = 0;
    for (i = 0; i < 4; i++) {
        w = &car->wheels[i];
        car->wheels[i].unk2 = 1;
        v.x = car->wheels[i].pos.x;
        v.y = car->wheels[i].pos.y;
        v.z = -car->params->unk10 - car->params->unk70;
        D_80025BFC->unk48(&car->mtx, &q, &v);
        D_80025C04->add(&p, &q, &off);
        if (D_80025C6C->unkA8(&q, 0xFF, pl->unk64, pl->dobj, &w->hit) != 0) {
            if (w->hit.kind == 1 && D_80025C20->unk04(D_80025C1C->unk1C(pl->unk64, w->hit.unk0C) & 0xFFF) == 4) {
                w->hit.kind = 4;
            }
            if (w->hit.kind != 4) {
                car->unk1134[car->unk1130].wheel = i;
                D_80025C04->copy(&car->unk1134[car->unk1130].normal, &w->hit.normal);
                w->unk8 = w->hit.t * d - base;
                if (arr.v[i] != 0) {
                    w->pos.z = -w->unk8;
                    if (w->pos.z < -car->params->unk10 - car->params->unk70) {
                        w->pos.z = -car->params->unk10 - car->params->unk70;
                    } else if (-car->params->unk10 < w->pos.z) {
                        w->pos.z = -car->params->unk10;
                    }
                }
                w->unk2 = 0;
                car->unk1130++;
            }
        }
    }
    if (car->unk1130 != 0) {
        D_80025BFC->identity(&m2);
        func_motn_11C64(car, 1, &m2, 0);
        D_80025BFC->unk20(&car->mtx, &car->mtx, &m2);
        D_80025BFC->unk20(&car->unk62C, &car->unk62C, &m2);
        D_80025C54->unk5C(car->unk918, 6, &car->mtx);
    }
    D_80025C6C->unk60(0, NULL);
}
//@ func_motn_087DC
u16 func_motn_087DC(Car *car, s32 *ids, DynGroupEntry **entries) {
    u16 i;
    u16 n;
    u16 count;
    u16 type;
    s32 id;
    DynWord w;

    count = D_80025C54->unkC4(car->unk918);
    n = 0;
    for (i = 0; i < count; i++) {
        D_80025C54->unkC8(car->unk918, i, &id, &type, &w);
        if (type == 3) {
            if (ids != NULL) {
                ids[n] = id;
            }
            if (entries != NULL) {
                entries[n] = D_80025C54->unkD0(car->unk918, i, 0);
            }
            n++;
        }
    }
    if (n != 0 && entries == NULL) {
        D_80025C6C->unk60(n, ids);
    }
    return n;
}
//@ func_motn_08940
u16 func_motn_08940(Vec3F *pos, u16 count, s32 *ids, ModelObj **objs, s32 *out) {
    u16 i;
    u16 n;
    Vec3F p;

    n = 0;
    for (i = 0; i < count; i++) {
        if (objs[i] == NULL) {
            continue;
        }
        D_80025BFC->unk48(&objs[i]->mtx, &p, pos);
        if (D_80025C10->unk2C(p.x, p.y, p.z, objs[i]) != 0) {
            out[n++] = ids[i];
        }
    }
    if (n != 0) {
        D_80025C6C->unk60(n, out);
    }
    return n;
}
//@ func_motn_08A84
// Landing after a jump. Steering the optimiser (MEASURED): the empty
// loop before the last call splits a and b as in the ROM; the four zero-cost terms on car in
// the hit-kind test raise car above the wheel base (car s1); the surface id is carried in the
// dead copy `c` instead of a nested call (a nested call claims a frame temporary).
void func_motn_08A84(s32 obj, Car *car) {
    Player *pl;
    Wheel *w;
    Car *c;
    Mtx4F m;
    s32 flag[1];
    Vec3F p;
    Vec3F q;
    Vec3F dn;
    Vec3F up;
    f32 a;
    f32 b;
    s32 ids[9];
    Mtx4F m2;
    u16 i;

    c = car;
    pl = car->player;
    if (car->unk70C != 1) {
        return;
    }
    if (car->unkA3C == 0) {
        return;
    }
    for (i = 0; i < c->unkA3C; i++) {
        if (D_80025C04->dot(&car->unk9E4, &car->unkA40[i].normal) < car->unk8C4) {
            return;
        }
    }
    i = 0;
    func_motn_087DC(car, ids, NULL);
    D_80025C54->unk64(car->unk918, 6, &m);
    flag[0] = 1;
    a = car->params->unk10 * 5.0f + car->params->unk70;
    D_80025C04->mul(&dn, (Vec3F *)&m.m[2][0], -a);
    b = 2.0f * car->params->unk10;
    D_80025C04->mul(&up, (Vec3F *)&m.m[2][0], b);
    car->unk1130 = 0;
    for (i = 0; i < 4; i++) {
        w = &car->wheels[i];
        car->wheels[i].unk2 = 1;
        D_80025BFC->unk48(&m, &p, &car->unk71C[i].b);
        D_80025C04->add(&p, &p, &up);
        D_80025C04->add(&q, &p, &dn);
        if (D_80025C6C->unkA8(&q, 0xFF, pl->unk64, pl->dobj, &w->hit) != 0) {
            if (w->hit.kind == 1 + ((u32)car * 0 + (u32)car * 2 * 0 + ((u32)car >> 1) * 0 + ((u32)car >> 4) * 0)) {
                c = (Car *)D_80025C1C->unk1C(pl->unk64, w->hit.unk0C);
                if (D_80025C20->unk04((u32)c & 0xFFF) == 4) {
                    w->hit.kind = 4;
                }
            }
            if (w->hit.kind != 4 && w->hit.t < 1.0f) {
                car->unk1134[car->unk1130].wheel = i;
                D_80025C04->copy(&car->unk1134[car->unk1130].normal, &w->hit.normal);
                w->pos.z = -(w->unk8 = w->hit.t * a - b);
                if (w->pos.z < -car->params->unk10 - car->params->unk70) {
                    w->pos.z = -car->params->unk10 - car->params->unk70;
                } else if (-car->params->unk10 < w->pos.z) {
                    w->pos.z = -car->params->unk10;
                }
                w->unk2 = 0;
                car->unk1130++;
            }
        }
    }
    if (car->unk1130 != 0) {
        D_80025BFC->identity(&m2);
        D_80025BFC->copy(&car->mtx, &m);
        func_motn_11C64(car, 1, &m2, 0);
        D_80025BFC->unk20(&car->mtx, &car->mtx, &m2);
        D_80025BFC->unk20(&car->unk62C, &car->unk62C, &m2);
        D_80025C54->unk5C(car->unk918, 6, &car->mtx);
    }
    do {
    } while (0);
    D_80025C6C->unk60(0, NULL);
}
//@ func_motn_08EF8
void func_motn_08EF8(Car *car, Vec3F *out, CollRef *c) {
    Vec3F v;

    if (c->unk8 != 0) {
        D_80025C04->cross(&v, &car->unk990, &car->unk71C[c->unk4].b);
    } else {
        D_80025C04->cross(&v, &car->unk990, &car->unk71C[c->unk4].a);
    }
    D_80025C04->add(&v, &v, &car->vel);
    D_80025BFC->unkB0(&car->mtx, out, &v);
}
//@ func_motn_08FD4
void func_motn_08FD4(DynColl *c, Car *car) {
    Car *c2;
    Player *pl;
    s32 out;
    s32 id;
    DynCollObj *obj;
    CarColl *cc;
    u16 idx;
    u16 surf;
    Surface *s;
    u16 i;
    Vec3F *pos;
    Mtx4F m;
    f32 lim;

    pl = car->player;
    surf = 0;
    c2 = car;
    idx = car->unkA3C;
    obj = c->obj;
    if (car->unkE52 == 0) {
        for (i = 0; i < c2->unkA3C; i++) {
            if (c->unk8 == car->unkA40[i].type && c->unkC == car->unkA40[i].unk2) {
                idx = i;
                break;
            }
        }
    }
    car->unkA40[idx].type = c->unk8;
    car->unkA40[idx].unk2 = c->unkC;
    car->unkA40[idx].unk4 = obj->type;
    car->unkA40[idx].unk20 = 0;
    car->unkA40[idx].unk22 = 0;
    car->unkA40[idx].unk24 = c->unk20;
    D_80025C04->copy(&car->unkA40[idx].normal, &c->unk2C);
    if (idx == car->unkA3C) {
        car->unkA3C++;
    }
    cc = &car->unkA40[idx];
    switch (obj->type) {
    case 4:
        c->unk14 = -0.5f;
        return;
    case 8:
        D_80025C1C->unk98(obj->id & 0xFFFFFF, 4, &out, 0);
        surf = D_80025C20->unk04(obj->surface & 0xFFF);
        break;
    case 2:
        surf = D_80025C20->unk04(obj->surface & 0xFFF);
        id = obj->id & 0xFFFFFF;
        cc->unk22 = D_motn_B00008->unk1C(id);
        if (cc->unk22 != -1) {
            cc->unk20 = 1;
        } else {
            cc->unk20 = 3;
            if (D_80025CAC != NULL) {
                cc->unk22 = D_80025CAC->unk38(id);
                if (cc->unk22 != -1) {
                    cc->unk20 = 2;
                }
            }
        }
        if (cc->unk20 == 1 || cc->unk20 == 2) {
            c->unk14 = 0.0f;
        }
        if (car->unk70C == 0) {
            car->unk70C = 1;
        }
        break;
    case 1:
        surf = D_80025C20->unk04(D_80025C1C->unk1C(pl->unk64, obj->id) & 0xFFF);
        break;
    default:
        if (c->unk20 < -car->unk8C0) {
            c->unk14 *= -car->unk8C0 / c->unk20;
        }
        break;
    }
    s = D_motn_B00004->unk2C(surf);
    switch (cc->type) {
    case 0:
    case 1:
    case 2:
    case 3:
        if (car->wheels[cc->type].unk2 != 0) {
            if (D_motn_D00028 == 0 && D_80025CC4->unk1C(s->unk12, -c->unk20 * 2) != 0) {
                D_motn_D00028 = 20;
            }
            D_80025CE8->unk04(pl->idx, c->unk20 / 40.0f, 0.5f, 0);
        }
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        D_80025C7C->unk20(pl->cam, 0x12, 1, c->unk20, 0);
        if (s->unkC != 0) {
            D_motn_B00004->unk18(pl->anim, obj->unk14);
            D_80025CE8->unk04(pl->idx, 0.4f, 0.5f, 0);
        }
        if (D_motn_D00028 == 0) {
            if (D_80025CC4->unk1C(s->unk12, -c->unk20) != 0) {
                D_80025CE8->unk04(pl->idx, ((c->unk20 > 0.0f) ? c->unk20 : -c->unk20) * 0.025f, 0.25f, 0);
                D_motn_D00028 = 20;
            }
        }
        if (car->unkE50 != -1 && c->unk20 < -(car->unk6EC * 0.44704f)) {
            lim = D_80025C2C->sqrtF(1.0f - c->unk6C * c->unk6C) * (car->unk6F4 * 0.44704f) + car->unk6F0 * 0.44704f;
            if (cc->unk20 == 1 || cc->unk20 == 2) {
                D_80025C54->unk64(car->unk918, 6, &m);
                if (car->unk112E == 2 && c->unk20 < -lim && D_80025CF0.unkA4 != 6) {
                    pos = (Vec3F *)&m.m[3][0];
                    func_motn_130E4(car, pos, 0);
                    func_motn_15954();
                    return;
                }
                car->unkE50 = 1;
                return;
            }
            if (c->unk20 < -lim && obj->unk3C < 0.754f && s->unk15 == 0 && D_80025CF0.unkA4 != 6) {
                D_80025C54->unk64(car->unk918, 6, &m);
                pos = (Vec3F *)&m.m[3][0];
                func_motn_130E4(car, pos, 0);
                func_motn_15954();
                return;
            }
            car->unkE50 = 1;
            c->unk14 = 0.0f;
        }
        break;
    }
}
//@ func_motn_09734
void func_motn_09734(CarHitObj *obj, Car *car) {
    s32 veh;
    Player *pl;
    Vec3F *pos;
    Mtx4F m;

    pl = car->player;
    veh = D_80025C54->unkF8(obj->shape);
    if (veh != 0) {
        D_80025C7C->unk20(pl->cam, 0x12, 1, obj->speed, 0);
        D_80025C04->copy(&car->unk10C8, &obj->unkF8);
        D_80025C04->copy(&car->unk10D4, &obj->unkE0);
        car->unk10C4 = 1;
        if (car->unkE50 != -1 && obj->speed < -(car->unk6EC * 0.44704f)) {
            D_80025C54->unk64(car->unk918, 6, &m);
            if (car->unk112E == 2 && obj->speed < -(car->unk6F0 * 0.44704f) && D_80025CF0.unkA4 != 6) {
                pos = (Vec3F *)&m.m[3][0];
                func_motn_130E4(car, pos, 0);
                func_motn_15954();
                return;
            }
            car->unkE50 = 1;
        }
    }
}
//@ func_motn_098B8
void func_motn_098B8(Car *car, IsctHit *hit) {
    u16 deep;
    Player *pl;

    pl = car->player;
    D_80025C78->unkCC(&D_motn_B00010);
    if (car->unk70E == 0) {
        if ((hit->surface & 0x800000) || !(hit->surface & 0x200000)) {
            deep = 0;
        } else {
            deep = 1;
        }
        D_80025C04->copy((Vec3F *)&car->mtx.m[3][0], &hit->pos);
        car->unk710 = D_80025CC0->unk04(&car->mtx, 3.0f, 1);
        D_80025CE8->unk04(pl->idx, 0.5f, 0.3f, 0.0f);
        if (car->unk710 != NULL) {
            car->unk70E = deep + 1;
            D_80025C54->unkFC(car->unk914, 0, 0.0f);
            D_motn_B00004->unk14(pl->anim, 0x1B, deep, 0xA, 0, 0);
            D_80025C7C->unk20(pl->cam, 0xE, 1, 0);
            D_80025CC4->unk34(pl->snd, pl->idx);
            D_80025C78->unk08(&D_motn_B00010, 0xA, 0x7FFF, D_80025C78->unk48(), 1.0f);
            if (D_80025CF0.unkA4 == 6) {
                D_80025CD8->unk0C(pl);
            }
        } else {
            car->unk70E = 0;
            D_80025CC4->unk38(pl->idx);
        }
        car->unk70C = 5;
    }
}
//@ func_motn_09AD4
void func_motn_09AD4(Car *car, IsctHit *hit) {
    if (D_80025CF0.unkA4 == 6) {
        D_80025CD8->unk0C(car->player);
    }
    func_motn_130E4(car, (Vec3F *)&car->mtx.m[3][0], 1);
    func_motn_15878();
}
//@ func_motn_09B3C
void func_motn_09B3C(Car *car) {
    Player *pl;
    CarAnim *anim;

    pl = car->player;
    anim = pl->anim;
    D_motn_B00004->unk14(anim, 0x19, car->unkA3C, 0xF, &car->mtx, 0x11, &car->vel, 0x10, &car->unk99C, 0x13,
                         car->unk670, 0x14, car->unk674, 0x15, car->unk678, 0x16, car->unk694, 0x18, car->unk70C,
                         0x1A, car->unk6D4, 0);
    anim->unk246 = 1;
    anim->unk3FC = car->unk6C8;
    anim->unk400 = car->unk6CC;
    D_motn_B00004->unk0C(pl->anim);
}
void func_motn_0B7B8(Car *car);
void func_motn_0FE84(Car *car);
s32 func_motn_15724(Car *car, f32 angle);
//@ func_motn_09C68
// The car's post-dynamics update: pitch and roll of the body matrix car->unk62C, wheel heights,
// the airborne flag unk6C0, wheel contact points. What decided the match (each step measured):
// loop 2's condition on the h address, `&h[i] < &h[4]` (the loop tests the h pointer and keeps no
// separate byte-offset induction variable); `cr` and `sr` computed before the atan2F call, so
// their long ranges are split and sr's last piece (after the last trig call) takes f12; `w` set to
// the car at the top and the first three matrix addresses spelled through it, and the dead stores
// `w = (Wheel *)&car->mtx;` after loop 2 and `t = h[i] + p->unk10;` at the top of loop 1: they set
// the item numbers that decide the optimiser's temporary slots (&mtx 0x40, &unk62C 0x3C, the last
// loop's spills 0x54, 0x50, 0x48); `(t + 0.0f)` puts t first in the loop-2 products.
void func_motn_09C68(s32 obj, Car *car) {
    Car *c2;
    s32 i;
    f32 dummy;
    Wheel *w;
    f32 z;
    f32 sp;
    f32 cp;
    f32 sr;
    f32 cr;
    f32 pitch;
    f32 roll;
    f32 tp;
    f32 tr;
    f32 h[4];
    f32 prev;
    CarParams *p;
    Vec3F v;
    Player *pl;
    f32 t;
    Mtx4F m;

    c2 = car;
    w = (Wheel *)car;
    prev = car->unk674;
    p = car->params;
    pl = car->player;
    func_motn_0B7B8(car);
    func_motn_0FE84(car);
    D_80025C54->unk58(car->unk918, 0x11, &car->vel);
    D_80025C80->unk3C(&((Car *)w)->mtx, &dummy, &dummy, &dummy, &car->unk670, &car->unk674, &car->unk678);
    D_80025BFC->unk38(&((Car *)w)->unk62C, &((Car *)w)->unk62C);
    z = car->unk62C.m[3][2];
    sp = car->unk62C.m[1][2];
    cp = D_80025C2C->sqrtF(car->unk62C.m[1][0] * car->unk62C.m[1][0] + car->unk62C.m[1][1] * car->unk62C.m[1][1]);
    if (((cp > 0) ? cp : -cp) < 0.001f) {
        if (sp < 0.0f) {
            pitch = -1.5707963f;
        } else {
            pitch = 1.5707963f;
        }
        roll = 0.0f;
    } else {
        pitch = D_80025C2C->atan2F(sp, cp);
        cr = car->unk62C.m[2][2] / cp;
        sr = -car->unk62C.m[0][2] / cp;
        roll = D_80025C2C->atan2F(sr, cr);
    }
    pitch = D_80025C80->unk08(0.0f, pitch, pl->anim->unk424);
    roll = D_80025C80->unk08(0.0f, roll, pl->anim->unk428);
    D_80025BFC->identity(&((Car *)w)->unk62C);
    if (!(pitch < 0.00001 && pitch > -0.00001 && roll < 0.00001 && roll > -0.00001)) {
        sp = D_80025C2C->sinF(pitch);
        cp = D_80025C2C->cosF(pitch);
        sr = D_80025C2C->sinF(roll);
        cr = D_80025C2C->cosF(roll);
        car->unk62C.m[1][1] = cp;
        car->unk62C.m[0][0] = cr;
        car->unk62C.m[0][1] = sr * sp;
        car->unk62C.m[1][0] = 0.0f;
        car->unk62C.m[0][2] = -sr * cp;
        car->unk62C.m[2][0] = sr;
        car->unk62C.m[1][2] = sp;
        car->unk62C.m[2][1] = -cr * sp;
        tp = sp / cp;
        car->unk62C.m[2][2] = cr * cp;
        tr = sr / cr;
    } else {
        tr = 0.0f;
        tp = 0.0f;
    }
    car->unk62C.m[3][2] = D_80025C80->unk08(0.0f, z, pl->anim->unk42C);
    for (i = 0; i < 4; i++) {
        t = h[i] + p->unk10;
        h[i] = car->wheels[i].pos.x * tr + (car->wheels[i].pos.z - car->unk62C.m[3][2] - car->wheels[i].pos.y * tp);
    }
    for (i = 0; &h[i] < &h[4]; i++) {
        w = &car->wheels[i];
        t = h[i] + p->unk10;
        if (car->wheels[i].unk6 != 0 && w->unk2 == 0) {
            if (-p->unk10 < h[i]) {
                w->unk6 = 0;
            } else {
                w->unk48 = h[i];
                continue;
            }
        }
        if (t > 0.0f) {
            w->unk48 = (t + 0.0f) * pl->anim->unk454 - p->unk10;
        } else {
            w->unk48 = (t + 0.0f) * pl->anim->unk458 - p->unk10;
        }
        if (w->unk2 != 0) {
            w->unk6 = 1;
        }
    }
    w = (Wheel *)&car->mtx;
    if (car->unk1130 != 0) {
        D_80025BFC->identity(&m);
        func_motn_11C64(car, 0, &m, h);
        D_80025BFC->unkBC(&car->unk62C, &car->unk62C, &m);
        car->unk62C.m[3][2] += m.m[3][2];
    }
    if (car->unk6C0 != 0) {
        if (car->unk1130 == 4) {
            car->unk6C0 = 0;
        } else {
            for (i = 0; i < c2->unk1130; i++) {
                if (car->wheels[car->unk1134[i].wheel].unk8 < p->unk10 - p->unk6C) {
                    car->unk6C0 = 0;
                    break;
                }
            }
        }
    } else if (car->unk1290 == 0 && func_motn_15724(car, prev) != 0) {
        car->unk6C0 = 1;
    }
    if (car->unk6C0 != 0) {
        for (i = 0; i < car->unk1130; i++) {
            w = &car->wheels[car->unk1134[i].wheel];
            w->unk2 = 1;
            w->unk4 = 0;
        }
        car->unk1130 = 0;
    }
    for (i = 0; i < 4; i++) {
        if (car->wheels[i].unk2 != 0) {
            if (car->unk6C0 != 0) {
                car->unk71C[i].a.z = car->params->unk6C - car->params->unk10;
            } else {
                car->unk71C[i].a.z = car->wheels[i].pos.z;
            }
        }
    }
    for (i = 0; i < c2->unk10E0; i++) {
        w = &car->wheels[car->unk10EC[i].id];
        if (w->unk2 != 0) {
            w->unkC.x = w->unkC.y = w->unkC.z = 0.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        v.x = car->wheels[i].pos.x;
        v.y = car->wheels[i].pos.y;
        v.z = p->unk6C - p->unk10;
        D_80025BFC->unk48(&car->mtx, &car->wheels[i].unk4C, &v);
    }
    func_motn_09B3C(car);
}

//@ func_motn_0A3CC
// The dynamics vehicle's velocity callback: wheel contacts solved with the two-by-two system in
// D_motn_B00088/B0008C. Spellings that decided the match (round 12): `other =
// car;` in an earlier block and `&other->unk990` for the four uses before the contact solve (the
// address temporary then takes the last temporary slot, sp+0x50); the zero-cost terms on `pl` in
// the wheel loop and on `car` in the test after the switch (live-range priorities); the case-2
// negation loop counted with `i`.
void func_motn_0A3CC(s32 obj, Car *car) {
    Wheel *wh;
    u16 i;
    Vec3F v;
    Vec3F w;
    Vec3F nl;
    f32 det;
    f32 x0;
    f32 vn[2];
    f32 h;
    f32 spd;
    f32 cosang;
    Vec3F tmp;
    Vec3F tmp2;
    Vec3F nl2[4];
    Vec3F r[4];
    Vec3F c[2];
    Vec3F l[2];
    Vec3F a[2];
    Mtx4F m;
    Mtx4F inv;
    Vec3F dw;
    Player *pl;
    Car *other;
    Car *under;
    CarColl *cc;
    u16 type;
    u16 idx[4];
    IsctHit hit;
    IsctSeg seg;
    Vec3F pts[4];
    Vec3F nrm[4];
    Vec3F off;
    Vec3F lp;
    s32 ids[12];
    DynGroupEntry *ents[8];
    s32 out[8];
    u16 n;
    u16 cnt;
    u16 j;
    u16 k;
    Vec3F ax;

    pl = car->player;
    if (D_motn_D00990 != 0) {
        D_motn_D00990 = 0;
        for (i = 0; i < D_80025CF0.unk24; i++) {
            other = D_motn_B00008->unk18(i)->car;
            if (other->unk70C == 1 && other->unkA3C == 1) {
                cc = &other->unkA40[0];
                D_80025C54->unk64(other->unk918, 6, &m);
                type = cc->unk20;
                if (type == 1 || type == 2) {
                    other->unk6FA = 1;
                    if (cc->unk20 == 1) {
                        under = D_motn_B00008->unk18(cc->unk22)->car;
                        if (under->unk70C == 1) {
                            under->unk6FA = 1;
                        }
                    }
                }
            }
        }
        if (D_80025CAC != NULL) {
            D_80025CAC->unk3C();
        }
    }
    car->unkE52 = 0;
    other = car;
    if (car->unkA3C == 0 && car->unk10C4 == 0) {
        return;
    }
    D_80025C54->unk64(car->unk918, 6, &m);
    D_80025C54->unk58(car->unk918, 0x12, &w);
    D_80025C54->unk58(car->unk918, 0x11, &v);
    if (pl->unk3C >= 3) {
        w.y = car->unk990.y;
        v.z = car->vel.z;
        car->vel.x = v.x;
        car->vel.y = v.y;
        car->unk990.x = w.x;
        car->unk990.z = w.z;
        D_80025C54->unk50(car->unk918, 0x11, v);
        D_80025C54->unk50(car->unk918, 0x12, w);
        return;
    }
    D_80025C04->sub(&dw, &w, &other->unk990);
    if (car->unk6FA != 0) {
        dw.z = 0.0f;
        dw.y = 0.0f;
        dw.x = 0.0f;
    }
    if (car->unk6FA != 0 || func_motn_0BBE0(&dw, &other->unk990, 1.0f, 4.0f) != 0) {
        D_80025C04->add(&w, &other->unk990, &dw);
        D_80025C54->unk50(car->unk918, 0x12, w);
        D_80025C04->copy(&other->unk990, &w);
    }
    if (car->unk112E == 0) {
        return;
    }
    pl = car->player;
    n = 0;
    D_80025BFC->unk40(&inv, &m);
    seg.flags = 1;
    h = car->params->unk10 + car->params->unk70;
    D_80025C04->mul(&off, (Vec3F *)&m.m[2][0], -h);
    if (car->unk70C == 1) {
        cnt = func_motn_087DC(car, ids, NULL);
    } else {
        cnt = func_motn_087DC(car, ids, ents);
    }
    for (i = 0; i < 4; i++) {
        lp.x = car->wheels[i].pos.x;
        lp.y = car->wheels[i].pos.z;
        lp.z = 0.0f;
        D_80025BFC->unk48(&m, &seg.p1, &lp);
        if (car->unk70C != 1) {
            func_motn_08940(&seg.p1, cnt, ids, (ModelObj **)ents, out);
        }
        D_80025C04->add(&seg.p0, &seg.p1, &off);
        if (D_80025C6C->unkA8(&seg.p0, 0xFF, pl->unk64, pl->dobj, &hit) != 0) {
            if (hit.kind == 1 + ((u32)pl * 0 + (u32)pl * 2 * 0) && D_80025C20->unk04(D_80025C1C->unk1C(pl->unk64, hit.unk0C) & 0xFFF) == 4) {
                hit.kind = 4;
            }
            if (hit.kind != 4) {
                wh = &car->wheels[i];
                if (hit.t < 1.0f) {
                    pts[n].x = wh->pos.x;
                    pts[n].y = wh->pos.z;
                    pts[n].z = h * hit.t + lp.z;
                    D_80025C04->copy(&nrm[n], &hit.normal);
                    D_80025BFC->unkB0(&inv, &nl2[n], &nrm[n]);
                    idx[n] = i;
                    n++;
                }
            }
        }
    }
    D_80025C6C->unk60(0, 0);
    if (n) {
        spd = D_80025C2C->sqrtF(v.x * v.x + v.y * v.y);
        D_80025C04->cross(&ax, (Vec3F *)&m.m[2][0], &car->unk9E4);
        D_80025C04->normal(&ax, &ax);
        cosang = D_80025C04->dot((Vec3F *)&m.m[2][0], &car->unk9E4);
        if (n < 3 && car->unk10E0 < 3 &&
            (car->unk1288 <= 0 || car->unk1288 >= 8 || spd < car->params->unk60 || cosang < 0.97f)) {
            for (i = 0; i < n; i++) {
                D_80025C04->cross(&r[i], &w, &pts[i]);
                D_80025C04->add(&tmp2, &r[i], &v);
                vn[i] = D_80025C04->dot(&tmp2, &nl2[i]);
                if (vn[i] < -10.0f) {
                    vn[i] = -10.0f;
                }
                D_80025C04->cross(&c[i], &pts[i], &nl2[i]);
                D_80025C04->mul(&l[i], &nl2[i], car->unk91C);
                a[i].x = c[i].x * car->unk938.x;
                a[i].y = c[i].y * car->unk938.y;
                a[i].z = c[i].z * car->unk938.z;
                for (j = 0; j < i; j++) {
                    D_motn_B00088[i][j] = D_80025C04->dot(&nl2[i], &l[j]) + D_80025C04->dot(&c[i], &a[j]);
                    D_motn_B00088[j][i] = D_80025C04->dot(&nl2[j], &l[i]) + D_80025C04->dot(&c[j], &a[i]);
                }
                D_motn_B00088[i][i] = D_80025C04->dot(&c[i], &a[i]) + car->unk91C;
            }
            switch (n) {
                case 0:
                    break;
                case 1:
                    if (vn[0] < 0.0f) {
                        D_motn_B0008C[0] = -vn[0] / D_motn_B00088[0][0];
                        D_80025C04->mul(&tmp, &l[0], D_motn_B0008C[0]);
                        D_80025C04->add(&v, &v, &tmp);
                        D_80025C04->mul(&tmp, &a[0], D_motn_B0008C[0]);
                        D_80025C04->add(&w, &w, &tmp);
                    }
                    break;
                case 2:
                    if (vn[0] < 0.0f || vn[1] < 0.0f) {
                        if (vn[0] < 0.0f && vn[1] < 0.0f) {
                            for (i = 0; i < n; i++) {
                                D_motn_B0008C[i] = -vn[i];
                            }
                            det = D_motn_B00088[0][0] * D_motn_B00088[1][1] - D_motn_B00088[0][1] * D_motn_B00088[1][0];
                            if (((det > 0.0f) ? det : -det) < 0.00001f) {
                                break;
                            }
                            x0 = (D_motn_B0008C[0] * D_motn_B00088[1][1] - D_motn_B0008C[1] * D_motn_B00088[0][1]) / det;
                            D_motn_B0008C[1] = (D_motn_B0008C[1] * D_motn_B00088[0][0] - D_motn_B0008C[0] * D_motn_B00088[1][0]) / det;
                            D_motn_B0008C[0] = x0;
                            for (i = 0; i < n; i++) {
                                D_80025C04->mul(&tmp, &l[i], D_motn_B0008C[i]);
                                D_80025C04->add(&v, &v, &tmp);
                                D_80025C04->mul(&tmp, &a[i], D_motn_B0008C[i]);
                                D_80025C04->add(&w, &w, &tmp);
                            }
                        }
                    } else {
                        if (vn[0] < 0.0f) {
                            i = 0;
                        } else {
                            i = 1;
                        }
                        D_motn_B0008C[i] = -vn[i] / D_motn_B00088[i][i];
                        D_80025C04->mul(&tmp, &l[i], D_motn_B0008C[i]);
                        D_80025C04->add(&v, &v, &tmp);
                        D_80025C04->mul(&tmp, &a[i], D_motn_B0008C[i]);
                        D_80025C04->add(&w, &w, &tmp);
                    }
                    break;
            }
        } else {
            D_80025BFC->unkB0(&inv, &nl, &car->unk9E4);
            D_80025C04->mul(&tmp2, &nl, -D_80025C04->dot(&v, &nl));
            D_80025C04->add(&v, &v, &tmp2);
            if (n < 3 && car->unk10E0 >= 3) {
                w.y = 0.0f;
                w.x = 0.0f;
            } else {
                D_80025C04->mul(&w, &nl, D_80025C04->dot(&w, &nl));
            }
        }
    }
    if (car->unkA3C == 1 + ((u32)car >> 4) * 0 && car->unk10E0 >= 3 &&
        D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)&m.m[1][0]) > -0.985f && car->unkA40[0].normal.z < 0.754f) {
        if (car->unkA40[0].type == 4 && w.z < 0.0f) {
            w.z = 0.0f;
        } else if (car->unkA40[0].type == 5 && w.z > 0.0f) {
            w.z = 0.0f;
        }
    }
    if (car->unk8E4 > 0.0f || car->unk8F4 > 0.0f) {
        w.z = car->unk990.z;
    }
    D_80025C54->unk50(car->unk918, 0x11, v);
    D_80025C54->unk50(car->unk918, 0x12, w);
    D_80025C04->copy(&car->unk990, &w);
    D_80025C04->copy(&car->vel, &v);
}
//@ func_motn_0B4EC
// Ground contacts from the dynamics vehicle. `soid` is an s32 (the plyr and object interfaces take
// s32: a u32 needed a conversion that kept the masked value out of a0); the five zero-cost terms
// on `car` in the mask expression raise the car pointer's live-range priority so that it is
// coloured s1, before the index (round 12).
void func_motn_0B4EC(s32 arg0, Car *car) {
    Car *c = car;
    s32 a;
    CarGround *g;
    s32 soid;
    u16 i;
    u16 n;
    s32 kind;
    u16 mode;
    s32 id;
    Player *pl;

    pl = car->player;
    n = 0;
    car->unkE52 = D_80025C54->unkBC(car->unk918);
    for (i = 0; i < c->unkE52; i++) {
        g = &car->unkE54[i];
        D_80025C54->unkC0(car->unk918, i, &a, &g->unk0, &g->unk4, &g->unk8, &kind, &id);
        if (kind == 2) {
            soid = (id + (u32)car * 0 + ((u32)car >> 4) * 0 + (u32)car * 2 * 0 + ((u32)car >> 1) * 0 + (u16)(u32)car * 0) & 0xFFFFFF;
            g->unk16 = D_motn_B00008->unk1C(soid);
            if (g->unk16 != -1) {
                g->unk14 = 1;
                n++;
            } else {
                g->unk14 = 3;
                if (D_80025CAC == NULL) {
                    continue;
                }
                g->unk16 = D_80025CAC->unk38(soid);
                if (g->unk16 == -1) {
                    continue;
                }
                g->unk14 = 2;
                n++;
            }
        } else {
            g->unk14 = 0;
        }
    }
    mode = D_80025C54->unk4C(car->unk918, 0x1A);
    if (car->unkE52 != 0 && car->unkE52 == n && mode == 3) {
        mode = 2;
    }
    if (car->unk70C != 6 && mode == 3) {
        pl->unk44 += D_80025CF0.unk80;
    } else {
        pl->unk44 = 0.0f;
    }
}
//@ func_motn_0B7B8
void func_motn_0B7B8(Car *car) {
    Vec3F dv;
    Vec3F ang;
    Vec3F vel;
    Mtx4F m;
    Player *pl;
    u16 i;
    u16 type;
    Car *other;
    Car *under;
    CarGround *g;

    pl = car->player;
    if (D_motn_D00994 != 0) {
        D_motn_D00994 = 0;
        for (i = 0; i < D_80025CF0.unk24; i++) {
            other = D_motn_B00008->unk18(i)->car;
            other->unk6FA = 0;
        }
        for (i = 0; i < D_80025CF0.unk24; i++) {
            other = D_motn_B00008->unk18(i)->car;
            if (other->unk70C == 1 && other->unkE52 != 0) {
                if (other->unkE52 == 1) {
                    g = other->unkE54;
                    D_80025C54->unk64(other->unk918, 6, &m);
                    type = g->unk14;
                    if (type == 1 || type == 2) {
                        other->unk6FA = 1;
                        if (g->unk14 == 1) {
                            under = D_motn_B00008->unk18(g->unk16)->car;
                            if (under->unk70C == 1) {
                                under->unk6FA = 1;
                            }
                        }
                    }
                } else {
                    other->unk6FA = 1;
                }
            }
        }
        if (D_80025CAC != NULL) {
            D_80025CAC->unk3C();
        }
    }
    D_80025C54->unk64(car->unk918, 6, &m);
    D_80025C54->unk58(car->unk918, 0x12, &ang);
    D_80025C54->unk58(car->unk918, 0x11, &vel);
    if (pl->unk3C >= 3) {
        ang.y = car->unk990.y;
        vel.z = car->vel.z;
        car->vel.x = vel.x;
        car->vel.y = vel.y;
        car->unk990.x = ang.x;
        car->unk990.z = ang.z;
        D_80025C54->unk50(car->unk918, 0x11, vel);
        D_80025C54->unk50(car->unk918, 0x12, ang);
        return;
    }
    D_80025C04->sub(&dv, &ang, &car->unk990);
    if (car->unk6FA != 0) {
        dv.z = 0.0f;
        dv.y = 0.0f;
        dv.x = 0.0f;
    }
    if (car->unk6FA != 0 || func_motn_0BBE0(&dv, &car->unk990, 1.0f, 4.0f) != 0) {
        D_80025C04->add(&ang, &car->unk990, &dv);
        D_80025C54->unk50(car->unk918, 0x12, ang);
    }
    if (car->unk8E4 > 0.0f || car->unk8F4 > 0.0f) {
        ang.z = car->unk990.z;
        D_80025C54->unk50(car->unk918, 0x12, ang);
    }
}
//@ func_motn_0BBE0
s32 func_motn_0BBE0(Vec3F *v, Vec3F *d, f32 maxH, f32 maxV) {
    f32 len;
    f32 s;

    len = D_80025C04->length(v);
    if ((((v->z > 0) ? v->z : -v->z) < ((v->x > 0) ? v->x : -v->x) ||
         ((v->z > 0) ? v->z : -v->z) < ((v->y > 0) ? v->y : -v->y)) &&
        maxH < len) {
        if (((v->x > 0) ? v->x : -v->x) >= ((v->y > 0) ? v->y : -v->y) && v->x * d->x < 0.0f) {
            s = v->x + d->x;
            if (d->x * s < 0.0f && maxH < ((s > 0) ? s : -s)) {
                D_80025C04->mul(v, v, (((s != 0.0f) ? ((s >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * maxH - d->x) / v->x);
                return 1;
            }
        } else if (((v->y > 0) ? v->y : -v->y) > ((v->x > 0) ? v->x : -v->x) && v->y * d->y < 0.0f) {
            s = v->y + d->y;
            if (d->y * s < 0.0f && maxH < ((s > 0) ? s : -s)) {
                D_80025C04->mul(v, v, (((s != 0.0f) ? ((s >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * maxH - d->y) / v->y);
                return 1;
            }
        } else {
            D_80025C04->mul(v, v, maxH / len);
            return 1;
        }
    } else if (maxV < len) {
        D_80025C04->mul(v, v, maxV / len);
        return 1;
    }
    return 0;
}
//@ func_motn_0BFE0
void func_motn_0BFE0(Car *car, u16 keep, u16 air) {
    f32 d[3];
    Vec3F t;
    Vec3F u;
    Vec3F *p;
    Wheel *w;
    f32 s;
    f32 x;
    f32 len;
    u16 i;
    Vec3F c;
    Vec3F ax;

    if (car->unk1130 < 3) {
        if (car->unk10E2 >= 3 || air != 0 || D_80025C04->length(&car->unk990) > 8.0f) {
            if (car->unk10E2 < 3 && air == 0 && keep == 0) {
                func_motn_0C7DC(car);
            }
            D_80025C04->mul(&t, &car->unk9F0, -D_80025C04->dot(&car->unk99C, &car->unk9F0));
            D_80025C04->add(&car->unk99C, &car->unk99C, &t);
            car->unk9C0.y = 0.0f;
            car->unk9C0.x = 0.0f;
            if ((car->unk10E2 >= 3 || air != 0) && keep == 0) {
                func_motn_0C7DC(car);
            }
        } else {
            if (keep == 0) {
                func_motn_0C7DC(car);
            }
            for (i = 0; i < car->unk1130; i++) {
                w = &car->wheels[car->unk1134[i].wheel];
                p = &w->pos;
                D_80025C04->cross(&t, &car->unk990, p);
                D_80025C04->cross(&u, &car->unk990, &t);
                D_80025C04->cross(&t, &car->unk9C0, p);
                D_80025C04->add(&t, &t, &u);
                D_80025C04->add(&t, &t, &car->unk99C);
                d[i] = D_80025C04->dot(&t, &car->unk9F0);
            }
            if (car->unk1130 == 1) {
                w = &car->wheels[car->unk1134[0].wheel];
                D_80025C04->mul(&u, &car->unk9F0, d[0]);
                D_80025C04->sub(&car->unk99C, &car->unk99C, &u);
                D_80025C04->mul(&u, (Vec3F *)w->m2[2], d[0]);
                D_80025C04->sub(&car->unk9C0, &car->unk9C0, &u);
                return;
            }
            s = d[0] + d[1];
            if (((s > 0) ? s : -s) > 0.00001f) {
                D_80025C04->mul(&u, &car->unk9F0, s);
                D_80025C04->sub(&car->unk99C, &car->unk99C, &u);
                D_80025C04->sub(&t, &car->wheels[car->unk1134[1].wheel].pos, &car->wheels[car->unk1134[0].wheel].pos);
                D_80025C04->mul(&t, &t, d[1] / s);
                D_80025C04->add(&t, &t, &car->wheels[car->unk1134[0].wheel].pos);
                D_80025C04->cross(&t, &t, &car->unk9F0);
                D_80025C04->mul(&u, &t, s);
                D_80025C04->sub(&car->unk9C0, &car->unk9C0, &u);
            }
        }
        return;
    }
    D_80025C04->mul(&t, &car->unk9F0, -D_80025C04->dot(&car->unk99C, &car->unk9F0));
    D_80025C04->add(&car->unk99C, &car->unk99C, &t);
    D_80025C04->mul(&car->unk9C0, &car->unk9F0, D_80025C04->dot(&car->unk9C0, &car->unk9F0));
    if (car->unk1130 != 4) {
        len = D_80025C2C->sqrtF(car->unk9F0.y * car->unk9F0.y + car->unk9F0.z * car->unk9F0.z);
        if (len > 0.00001f) {
            ax.x = 0.0f;
            ax.y = car->unk9F0.z / len;
            ax.z = -car->unk9F0.y / len;
            D_80025C04->cross(&c, &ax, &car->unk9F0);
            D_80025C04->normal(&c, &c);
            x = D_80025C04->dot(&car->unk99C, &c);
            if (((x > 0) ? x : -x) > 40.0f) {
                D_80025C04->mul(&t, &c, ((x != 0.0f) ? ((x >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * 40.0f - x);
                D_80025C04->add(&car->unk99C, &car->unk99C, &t);
            }
            len = D_80025C04->dot(&car->unk99C, &ax);
            if (((len > 0) ? len : -len) > 40.0f) {
                D_80025C04->mul(&t, &ax, ((len != 0.0f) ? ((len >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * 40.0f - len);
                D_80025C04->add(&car->unk99C, &car->unk99C, &t);
            }
        }
    }
}
//@ func_motn_0C7DC
void func_motn_0C7DC(Car *car) {
    if (car->unk1130 == 2) {
        D_80025C04->add(&car->unk9E4, &car->unk1134[0].normal, &car->unk1134[1].normal);
        D_80025C04->normal(&car->unk9E4, &car->unk9E4);
    } else {
        car->unk1130 = 1;
        if (car->unk1130 != 0) {
            D_80025C04->copy(&car->unk9E4, &car->unk1134[0].normal);
        }
    }
    D_80025BFC->unkB0(&car->unk944, &car->unk9F0, &car->unk9E4);
}
u16 func_motn_0E7BC(Car *car);
void func_motn_0F2EC(Car *car, Wheel *w, Hit2 *c);
void func_motn_0F170(Car *car, Wheel *w);
//@ func_motn_0C8A0
// Wheel contacts against the ground: builds the contact frames and the coupling matrices
// D_motn_B00088 (normal), D_motn_B000F8 and D_motn_B00138 (normal against the two friction
// directions), resolves the normal impulses for one or two contacts (or sets the body flat for three
// or four), then runs the force solver func_motn_0E7BC. What decided the match:
// the float variables are reused the way the source reused them (`t` for the roll, the sign and an
// absolute value; `pitch` also holds the two-by-two determinant; `a` and `b` for both halves of the
// four-contact block); each first dot product is held in `dot1` by a statement written on the same
// line as the sum that uses it; `!car->unk1130` and `!changed`; `det`, `roll`, `sign` and `pad` are
// declared and unused, which places every home and optimiser temporary as in the ROM.
void func_motn_0C8A0(Car *car, f32 steer) {
    u16 i;
    u16 j;
    u16 cnt;
    u16 closing;
    u16 changed;
    Wheel *w;
    Wheel *w2;
    CarWheelRef *c;
    f32 vn[4];
    f32 vt[4];
    f32 dot1;
    f32 x0;
    f32 det;
    f32 d;
    Vec3F u;
    Vec3F v;
    Vec3F C[4];
    Vec3F A[4];
    Vec3F B[4];
    Vec3F D[4];
    Vec3F E[4];
    Vec3F F[4];
    Vec3F G[4];
    u16 flat;
    f32 speed;
    f32 t;
    Vec3F side;
    f32 sr;
    f32 cr;
    f32 roll;
    f32 pitch;
    f32 sp;
    f32 cp;
    f32 a;
    f32 b;
    f32 sign;
    f32 y;
    f32 sum;
    Vec3F e1;
    Vec3F e2;
    struct {
        f32 x;
        f32 y;
    } tq;
    s32 pad;

    cnt = 0;
    closing = 0;
    changed = 0;
    flat = 0;
    for (i = 0; i < car->unk1130; i++) {
        w = &car->wheels[car->unk1134[i].wheel];
        D_80025BFC->unkB0(&car->unk944, (Vec3F *)w->m1[2], &car->unk1134[i].normal);
        d = D_80025C2C->sqrtF(w->m1[2][2] * w->m1[2][2] + w->m1[2][1] * w->m1[2][1]);
        w->m1[1][0] = 0.0f;
        w->m1[1][1] = w->m1[2][2] / d;
        w->m1[1][2] = -w->m1[2][1] / d;
        D_80025C04->cross((Vec3F *)w->m1[0], (Vec3F *)w->m1[1], (Vec3F *)w->m1[2]);
        D_80025C04->normal((Vec3F *)w->m1[0], (Vec3F *)w->m1[0]);
        D_80025C04->cross((Vec3F *)w->m2[2], &w->pos, (Vec3F *)w->m1[2]);
        D_80025C04->mul(&A[i], (Vec3F *)w->m1[2], car->unk91C);
        B[i].x = w->m2[2][0] * car->unk938.x;
        B[i].y = w->m2[2][1] * car->unk938.y;
        B[i].z = w->m2[2][2] * car->unk938.z;
        for (j = 0; j < i; j++) {
            w2 = &car->wheels[car->unk1134[j].wheel];
            dot1 = D_80025C04->dot((Vec3F *)w->m1[2], &A[j]); D_motn_B00088[i][j] = D_80025C04->dot((Vec3F *)w->m2[2], &B[j]) + dot1;
            dot1 = D_80025C04->dot((Vec3F *)w2->m1[2], &A[i]); D_motn_B00088[j][i] = D_80025C04->dot((Vec3F *)w2->m2[2], &B[i]) + dot1;
        }
        D_motn_B00088[i][i] = D_80025C04->dot((Vec3F *)w->m2[2], &B[i]) + car->unk91C;
        D_80025C04->cross(&C[i], &car->unk990, &w->pos);
        D_80025C04->add(&v, &C[i], &car->vel);
        vn[i] = D_80025C04->dot(&v, (Vec3F *)w->m1[2]);
        if (vn[i] < 0.0f) {
            closing = 1;
        }
        if (vn[i] < -10.0f) {
            vn[i] = -10.0f;
        }
    }
    if (!car->unk1130 && car->unk10E2 >= 3) {
        car->unk70C = 4;
        return;
    }
    if (car->unk1130 < 3) {
        y = car->vel.y;
        speed = D_80025C2C->sqrtF(car->vel.x * car->vel.x + y * y);
        D_80025C04->cross(&side, (Vec3F *)car->mtx.m[2], &car->unk9E4);
        D_80025C04->normal(&side, &side);
        d = D_80025C04->dot((Vec3F *)car->mtx.m[2], &car->unk9E4);
        if (car->unk1288 > 0 && car->unk1288 < 8 && car->params->unk60 < speed && d > 0.97f) {
            flat = 1;
        }
    }
    if (car->unk1130 >= 3 || car->unk10E2 >= 3 || flat != 0) {
        if (car->unk1130 >= 3) {
            if (car->unk1130 == 4) {
                sum = car->params->unk8 + car->params->unkC;
                a = (car->wheels[1].pos.z - car->wheels[0].pos.z) * 0.5f / car->params->unk0;
                b = (car->wheels[3].pos.z - car->wheels[2].pos.z) * 0.5f / car->params->unk4;
                t = (a - b) * car->params->unkC / sum + b;
                cr = D_80025C2C->sqrtF(1.0f / (t * t + 1.0f));
                sr = cr * t;
                b = (car->wheels[1].pos.z + car->wheels[0].pos.z) * 0.5f;
                a = (car->wheels[3].pos.z + car->wheels[2].pos.z) * 0.5f;
                pitch = (b - a) / sum;
                cp = D_80025C2C->sqrtF(1.0f / (pitch * pitch + 1.0f));
                sp = cp * pitch;
                car->unk9F0.x = sr;
                car->unk9F0.y = -cr * sp;
                car->unk9F0.z = cr * cp;
            } else {
                D_80025C04->sub(&e1, &car->wheels[car->unk1134[1].wheel].pos, &car->wheels[car->unk1134[0].wheel].pos);
                D_80025C04->sub(&e2, &car->wheels[car->unk1134[2].wheel].pos, &car->wheels[car->unk1134[1].wheel].pos);
                D_80025C04->cross(&car->unk9F0, &e1, &e2);
                D_80025C04->normal(&car->unk9F0, &car->unk9F0);
                if (car->unk9F0.z < 0.0f) {
                    D_80025C04->mul(&car->unk9F0, &car->unk9F0, -1.0f);
                }
            }
            D_80025BFC->unkB0(&car->mtx, &car->unk9E4, &car->unk9F0);
        }
        d = D_80025C04->dot(&car->vel, &car->unk9F0);
        if ((car->unk1130 >= 3 && car->unk112E != 3) || d < 0.0f || closing != 0) {
            D_80025C04->mul(&v, &car->unk9F0, -d);
            D_80025C04->add(&car->vel, &car->vel, &v);
            D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
            if (car->unk1130 < 3 && car->unk10E2 >= 3) {
                car->unk990.y = 0.0f;
                car->unk990.x = 0.0f;
            } else {
                D_80025C04->mul(&car->unk990, &car->unk9F0, D_80025C04->dot(&car->unk990, &car->unk9F0));
            }
            D_80025C54->unk50(car->unk918, 0x14, car->vel);
            D_80025C54->unk50(car->unk918, 0x15, car->unk990);
        }
        D_80025C04->cross(&car->unk9FC, &car->unk9D8, &car->unk9E4);
        D_80025C04->cross(&car->unk9FC, &car->unk9E4, &car->unk9FC);
        D_80025C04->normal(&car->unk9FC, &car->unk9FC);
    } else if (car->unk1130 == 1) {
        if (vn[0] < 0.0f) {
            D_motn_B0008C[0] = -vn[0] / D_motn_B00088[0][0];
            D_80025C04->mul(&u, &A[0], D_motn_B0008C[0]);
            D_80025C04->add(&car->vel, &car->vel, &u);
            D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
            D_80025C04->mul(&u, &B[0], D_motn_B0008C[0]);
            D_80025C04->add(&car->unk990, &car->unk990, &u);
            D_80025C54->unk50(car->unk918, 0x14, car->vel);
            D_80025C54->unk50(car->unk918, 0x15, car->unk990);
        }
    } else if (vn[0] < 0.0f || vn[1] < 0.0f) {
        if (vn[0] < 0.0f && vn[1] < 0.0f) {
            for (i = 0; i < car->unk1130; i++) {
                D_motn_B0008C[i] = -vn[i];
            }
            pitch = D_motn_B00088[0][0] * D_motn_B00088[1][1] - D_motn_B00088[0][1] * D_motn_B00088[1][0];
            x0 = (D_motn_B0008C[0] * D_motn_B00088[1][1] - D_motn_B0008C[1] * D_motn_B00088[0][1]) / pitch;
            D_motn_B0008C[1] = (D_motn_B0008C[1] * D_motn_B00088[0][0] - D_motn_B0008C[0] * D_motn_B00088[1][0]) / pitch;
            D_motn_B0008C[0] = x0;
            for (i = 0; i < car->unk1130; i++) {
                D_80025C04->mul(&u, &A[i], D_motn_B0008C[i]);
                D_80025C04->add(&car->vel, &car->vel, &u);
                D_80025C04->mul(&u, &B[i], D_motn_B0008C[i]);
                if (i == 0) {
                    D_80025C04->copy(&v, &u);
                } else {
                    D_80025C04->add(&v, &v, &u);
                }
            }
            D_80025C04->add(&car->unk990, &car->unk990, &v);
        } else {
            if (vn[0] < 0.0f) {
                i = 0;
            } else {
                i = 1;
            }
            D_motn_B0008C[i] = -vn[i] / D_motn_B00088[i][i];
            D_80025C04->mul(&u, &A[i], D_motn_B0008C[i]);
            D_80025C04->add(&car->vel, &car->vel, &u);
            D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
            D_80025C04->mul(&u, &B[i], D_motn_B0008C[i]);
            D_80025C04->add(&car->unk990, &car->unk990, &u);
        }
        D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->vel);
        D_80025C54->unk50(car->unk918, 0x14, car->vel);
        D_80025C54->unk50(car->unk918, 0x15, car->unk990);
    }
    if (car->unk1130 < 3 && (car->unk10E2 >= 3 || flat != 0)) {
        i = 0;
        func_motn_0BFE0(car, 0, 1);
        for (; i < car->unk1130; i++) {
            func_motn_0F2EC(car, &car->wheels[car->unk1134[i].wheel], (Hit2 *)&car->unk1134[i]);
        }
        return;
    }
    for (i = 0; i < car->unk1130; i++) {
        w = &car->wheels[car->unk1134[i].wheel];
        D_80025C04->cross(&C[i], &car->unk990, &w->pos);
        D_80025C04->cross(&u, &car->unk990, &C[i]);
        D_80025C04->cross(&v, &car->unk9C0, &w->pos);
        D_80025C04->add(&v, &v, &u);
        D_80025C04->add(&v, &v, &car->unk99C);
        vt[i] = D_80025C04->dot(&v, (Vec3F *)w->m1[2]);
        if (car->unk1130 < 3) {
            D_80025C04->add(&v, &C[i], &car->vel);
            if (w->unk0 < 2) {
                w->unk88.x = w->m1[2][2] * car->unk6A4;
                w->unk88.y = w->m1[2][2] * car->unk6A0;
                w->unk88.z = -w->m1[2][0] * car->unk6A4 - w->m1[2][1] * car->unk6A0;
                D_80025C04->normal(&w->unk88, &w->unk88);
                D_80025C04->cross(&w->unk7C, &w->unk88, (Vec3F *)w->m1[2]);
                D_80025C04->normal(&w->unk7C, &w->unk7C);
            } else {
                D_80025C04->copy(&w->unk7C, (Vec3F *)w->m1[0]);
                D_80025C04->copy(&w->unk88, (Vec3F *)w->m1[1]);
            }
            w->unk3C.x = D_80025C04->dot(&v, &w->unk7C);
            w->unk3C.y = D_80025C04->dot(&v, &w->unk88);
        }
    }
    for (i = 0; i < car->unk1130; i++) {
        w = &car->wheels[car->unk1134[i].wheel];
        D_80025C04->cross((Vec3F *)w->m2[0], &w->pos, (Vec3F *)w->m1[0]);
        D_80025C04->cross((Vec3F *)w->m2[1], &w->pos, (Vec3F *)w->m1[1]);
        D_80025C04->mul(&D[i], (Vec3F *)w->m1[0], car->unk91C);
        E[i].x = w->m2[0][0] * car->unk938.x;
        E[i].y = w->m2[0][1] * car->unk938.y;
        E[i].z = w->m2[0][2] * car->unk938.z;
        D_80025C04->mul(&F[i], (Vec3F *)w->m1[1], car->unk91C);
        G[i].x = w->m2[1][0] * car->unk938.x;
        G[i].y = w->m2[1][1] * car->unk938.y;
        G[i].z = w->m2[1][2] * car->unk938.z;
        for (j = 0; j < i; j++) {
            w2 = &car->wheels[car->unk1134[j].wheel];
            dot1 = D_80025C04->dot((Vec3F *)w->m1[2], &D[j]); D_motn_B000F8[i][j] = D_80025C04->dot((Vec3F *)w->m2[2], &E[j]) + dot1;
            dot1 = D_80025C04->dot((Vec3F *)w2->m1[2], &D[i]); D_motn_B000F8[j][i] = D_80025C04->dot((Vec3F *)w2->m2[2], &E[i]) + dot1;
            dot1 = D_80025C04->dot((Vec3F *)w->m1[2], &F[j]); D_motn_B00138[i][j] = D_80025C04->dot((Vec3F *)w->m2[2], &G[j]) + dot1;
            dot1 = D_80025C04->dot((Vec3F *)w2->m1[2], &F[i]); D_motn_B00138[j][i] = D_80025C04->dot((Vec3F *)w2->m2[2], &G[i]) + dot1;
        }
        D_motn_B000F8[i][i] = D_80025C04->dot((Vec3F *)w->m2[2], &E[i]);
        D_motn_B00138[i][i] = D_80025C04->dot((Vec3F *)w->m2[2], &G[i]);
    }
    if (car->unk1130 != car->unk10E2) {
        changed = 1;
    } else {
        for (i = 0; i < car->unk1130; i++) {
            if (car->unk1134[i].wheel != car->unk10E4[i]) {
                changed = 1;
                break;
            }
        }
    }
    if (changed != 0 || car->unk112C != 0 || car->unkA3C != 0 || car->unkE52 != 0 || car->unk904 > 0.0f) {
        for (i = 0; i < car->unk1130; i++) {
            D_motn_B0008C[i] = -vt[i];
            if (!changed) {
                for (j = 0; j < car->unk1130; j++) {
                    w = &car->wheels[car->unk1134[j].wheel];
                    D_motn_B0008C[i] -= w->unkC.x * D_motn_B000F8[i][j] + w->unkC.y * D_motn_B00138[i][j];
                }
            }
        }
        func_motn_0E7BC(car);
        for (i = 0; i < car->unk1130; i++) {
            car->wheels[car->unk1134[i].wheel].unkC.z = D_motn_B0008C[i];
        }
    }
    for (i = 0; i < car->unk1130; i++) {
        w = &car->wheels[car->unk1134[i].wheel];
        y = w->unk3C.y;
        t = (((y > 0) ? y : -y) > 0.00001f) ? ((y > 0.0f) ? 1.0f : -1.0f) : 0.0f;
        w->unk24 -= t * car->params->unk124 * w->unkC.z;
        func_motn_05B44(car, w, car->unk1130);
        if (w->unk28 != 0.0f) {
            cnt++;
        }
    }
    car->unk6BC = 0;
    if (cnt == 4) {
        y = car->vel.y;
        t = (y > 0) ? y : -y;
        if (t > 0.001f) {
            tq.y = (((car->wheels[2].unkC.x + car->wheels[3].unkC.x) * car->params->unkC +
                     (car->wheels[2].unkC.y - car->wheels[3].unkC.y) * car->params->unk4) -
                    (car->wheels[0].unk24 + car->wheels[1].unk24) * car->params->unk8 * car->unk6A4) +
                   (car->wheels[0].unk24 - car->wheels[1].unk24) * car->params->unk0 * car->unk6A0;
            tq.x = -(car->wheels[0].unk28 + car->wheels[1].unk28) * car->params->unk8 * car->unk6A0 -
                   (car->wheels[0].unk28 - car->wheels[1].unk28) * car->params->unk0 * car->unk6A4;
            d = tq.y + tq.x;
            if (car->unk69C != 0.0f && car->unk69C * d > 0.0f) {
                car->unk6BC = 1;
            } else if (car->unk6D4 == 0.0f && car->unk990.z * car->unk694 > 0.0f) {
                car->unk6BC = 2;
            }
        }
    }
    for (i = 0; i < car->unk1130; i++) {
        D_motn_B0008C[i] = -vt[i];
        for (j = 0; j < car->unk1130; j++) {
            w = &car->wheels[car->unk1134[j].wheel];
            D_motn_B0008C[i] -= w->unkC.x * D_motn_B000F8[i][j] + w->unkC.y * D_motn_B00138[i][j];
        }
    }
    func_motn_0E7BC(car);
    D_80025C04->copy(&car->unk9A8, &car->unk99C);
    D_80025C04->copy(&car->unk9CC, &car->unk9C0);
    for (i = 0; i < car->unk1130; i++) {
        c = &car->unk1134[i];
        if (D_motn_B0008C[i] > 0.0f) {
            car->unk10EC[car->unk10E0].id = c->wheel;
            D_80025C04->copy(&car->unk10EC[car->unk10E0].pos, &c->normal);
            car->unk10E0++;
            w = &car->wheels[c->wheel];
            w->unkC.z = D_motn_B0008C[i];
            func_motn_0F170(car, w);
        } else {
            func_motn_0F2EC(car, &car->wheels[c->wheel], (Hit2 *)c);
        }
    }
    func_motn_0BFE0(car, 0, 0);
}
//@ func_motn_0E7BC
// The wheel contact force solver: up to four contacts, then a complementarity loop over the
// dynamics module's LU decomposition (slots 0x24 and 0x28). One count variable `ret` serves all
// the cases and the loops: the optimiser splits its live range, so the stores to its home after
// the four-contact arm and the reload before the loop are spill code placed at the range's
// boundaries (the assembler copies the stores into the delay slots of the two branches that skip
// the restore loop). `pos` keeps an unused home word. Case 2 uses its own variable `t`, and the
// sum `s` is assigned before `r`; both are declared last (no frame word while in registers). The
// two empty loops in the four-contact arm cut it into the ROM's three blocks.
u16 func_motn_0E7BC(Car *car) {
    u16 i;
    u16 j;
    u16 ret;
    f32 det;
    u16 pos;
    u16 neg;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    Wheel *w;
    f32 r;
    f32 x0;
    f32 x1;
    f32 aSave[4][4];
    f32 bSave[4];
    f32 s;
    f32 t;

    neg = 1;
    switch (car->unk1130) {
    case 0:
        ret = 0;
        break;
    case 1:
        ret = 0;
        D_motn_B0008C[0] /= D_motn_B00088[0][0];
        if (D_motn_B0008C[0] > 0.0f) {
            ret = 1;
        } else {
            D_motn_B0008C[0] = 0.0f;
        }
        break;
    case 2:
        det = D_motn_B00088[0][0] * D_motn_B00088[1][1] - D_motn_B00088[0][1] * D_motn_B00088[1][0];
        t = (D_motn_B0008C[0] * D_motn_B00088[1][1] - D_motn_B0008C[1] * D_motn_B00088[0][1]) / det;
        if (t <= 0.0f) {
            D_motn_B0008C[0] = 0.0f;
            w = &car->wheels[car->unk1134[0].wheel];
            ret = 1;
            D_motn_B0008C[1] = (D_motn_B0008C[1] + w->unkC.x * D_motn_B000F8[1][0] + w->unkC.y * D_motn_B00138[1][0]) / D_motn_B00088[1][1];
        } else {
            D_motn_B0008C[1] = (D_motn_B0008C[1] * D_motn_B00088[0][0] - D_motn_B0008C[0] * D_motn_B00088[1][0]) / det;
            if (D_motn_B0008C[1] <= 0.0f) {
                w = &car->wheels[car->unk1134[1].wheel];
                ret = 1;
                D_motn_B0008C[0] = (D_motn_B0008C[0] + w->unkC.x * D_motn_B000F8[0][1] + w->unkC.y * D_motn_B00138[0][1]) / D_motn_B00088[0][0];
                D_motn_B0008C[1] = 0.0f;
            } else {
                D_motn_B0008C[0] = t;
                ret = 2;
            }
        }
        break;
    case 3:
    case 4:
        if (car->unk1130 == 4) {
            for (i = 0; i < car->unk1130; i++) {
                bSave[i] = D_motn_B0008C[i];
            }
            i = 0;
            a = D_motn_B00088[0][0] + D_motn_B00088[0][1];
            b = D_motn_B00088[0][2] + D_motn_B00088[0][3];
            c = D_motn_B00088[2][0] + D_motn_B00088[2][1];
            d = D_motn_B00088[2][2] + D_motn_B00088[2][3];
            det = a * d - b * c;
            if (((det > 0) ? det : -det) < 0.00001) {
                for (i = 0; i < car->unk1130; i++) {
                    bSave[i] = D_motn_B0008C[i];
                    for (j = 0; j < car->unk1130; j++) {
                        aSave[i][j] = D_motn_B00088[i][j];
                    }
                }
            } else {
                neg = 0;
                ret = 0;
                s = D_motn_B0008C[0] + D_motn_B0008C[1];
                r = D_motn_B0008C[2] + D_motn_B0008C[3];
                do {
                } while (0);
                x0 = (d * s - b * r) / det;
                x1 = (a * r - c * s) / det;
                D_motn_B0008C[3] = ((D_motn_B00088[0][0] * x0 + D_motn_B00088[0][2] * x1) - D_motn_B0008C[0]) /
                                   ((D_motn_B00088[0][0] - D_motn_B00088[0][1]) * x0 / x1 + D_motn_B00088[0][2] - D_motn_B00088[0][3]);
                do {
                } while (0);
                D_motn_B0008C[1] = D_motn_B0008C[3] * x0 / x1;
                D_motn_B0008C[2] = x1 - D_motn_B0008C[3];
                D_motn_B0008C[0] = x0 - D_motn_B0008C[1];
                for (i = 0; i < car->unk1130; i++) {
                    if (D_motn_B0008C[i] < 0.0f) {
                        neg++;
                        for (j = 0; j < i; j++) {
                            D_motn_B00088[i][j] = 0.0f;
                            D_motn_B00088[j][i] = 0.0f;
                        }
                        for (j = i + 1; j < car->unk1130; j++) {
                            D_motn_B00088[i][j] = 0.0f;
                            D_motn_B00088[j][i] = 0.0f;
                        }
                        bSave[i] = 0.0f;
                    } else if (D_motn_B0008C[i] > 0.0f) {
                        ret++;
                    }
                }
                if (neg != 0) {
                    for (i = 0; i < car->unk1130; i++) {
                        D_motn_B0008C[i] = bSave[i];
                        for (j = 0; j < car->unk1130; j++) {
                            aSave[i][j] = D_motn_B00088[i][j];
                        }
                    }
                }
            }
        } else {
            for (i = 0; i < car->unk1130; i++) {
                bSave[i] = D_motn_B0008C[i];
                for (j = 0; j < car->unk1130; j++) {
                    aSave[i][j] = D_motn_B00088[i][j];
                }
            }
        }
        while (neg) {
            D_80025C54->unk24(D_motn_B00088, car->unk1130, D_motn_B00078, &det);
            ret = 0;
            i = 0;
            neg = 0;
            D_80025C54->unk28(D_motn_B00088, car->unk1130, D_motn_B00078, D_motn_B0008C);
            for (i = 0; i < car->unk1130; i++) {
                if (D_motn_B0008C[i] < 0.0f) {
                    neg++;
                    for (j = 0; j < i; j++) {
                        aSave[i][j] = 0.0f;
                        aSave[j][i] = 0.0f;
                    }
                    for (j = i + 1; j < car->unk1130; j++) {
                        aSave[i][j] = 0.0f;
                        aSave[j][i] = 0.0f;
                    }
                    bSave[i] = 0.0f;
                } else if (D_motn_B0008C[i] > 0.0f) {
                    ret++;
                }
            }
            if (neg) {
                for (i = 0; i < car->unk1130; i++) {
                    D_motn_B0008C[i] = bSave[i];
                    for (j = 0; j < car->unk1130; j++) {
                        D_motn_B00088[i][j] = aSave[i][j];
                    }
                }
            }
        }
        break;
    }
    return ret;
}
//@ func_motn_0F170
void func_motn_0F170(Car *car, Wheel *w) {
    car->unk99C.x += car->unk91C * (w->unkC.z * w->m1[2][0] + w->unkC.x * w->m1[0][0] + w->unkC.y * w->m1[1][0]);
    car->unk99C.y += car->unk91C * (w->unkC.z * w->m1[2][1] + w->unkC.x * w->m1[0][1] + w->unkC.y * w->m1[1][1]);
    car->unk99C.z += car->unk91C * (w->unkC.z * w->m1[2][2] + w->unkC.x * w->m1[0][2] + w->unkC.y * w->m1[1][2]);
    car->unk9C0.x += (w->unkC.z * w->m2[2][0] + w->unkC.x * w->m2[0][0] + w->unkC.y * w->m2[1][0]) * car->unk938.x;
    car->unk9C0.y += (w->unkC.z * w->m2[2][1] + w->unkC.x * w->m2[0][1] + w->unkC.y * w->m2[1][1]) * car->unk938.y;
    car->unk9C0.z += (w->unkC.z * w->m2[2][2] + w->unkC.x * w->m2[0][2] + w->unkC.y * w->m2[1][2]) * car->unk938.z;
}
//@ func_motn_0F2EC
void func_motn_0F2EC(Car *car, Wheel *w, Hit2 *c) {
    if (w->pos.z + car->params->unk10 + car->params->unk70 > -0.00001f) {
        car->unk10EC[car->unk10E0].id = c->id;
        D_80025C04->copy(&car->unk10EC[car->unk10E0].pos, &c->pos);
        w->unkC.z = 0.0f;
        w->unkC.x = 0.0f;
        w->unkC.y = 0.0f;
        car->unk10E0++;
        car->unk112C = 1;
    }
}
//@ func_motn_0F3A4
void func_motn_0F3A4(Car *car) {
    f32 d;

    if (D_motn_D00010 - D_motn_D00008 < car->unk690) {
        d = D_motn_D00004 - car->vel.y;
        if (d > 0.0f && D_motn_D00004 > 0.0f) {
            car->unk99C.y += D_motn_D00000 * (d / D_motn_D00004);
        }
    }
}
//@ func_motn_0F424
void func_motn_0F424(Car *car) {
    Vec3F g;
    Vec3F accel;

    g.x = g.y = 0.0f;
    if (car->unk70C == 2) {
        g.z = -14.715f;
    } else {
        g.z = -9.81f;
    }
    D_80025BFC->unkB0(&car->unk944, &accel, &g);
    if (car->unk70C == 1) {
        if (car->unk674 < 0.0f) {
            accel.y *= 0.5;
        } else if (car->unk674 > 0.0f) {
            accel.y *= 0.5;
        }
    }
    D_80025C04->add(&car->unk99C, &car->unk99C, &accel);
}
//@ func_motn_0F534
void func_motn_0F534(Car *car, s32 active, f32 steer) {
    f32 k;

    if (active == 0) {
        return;
    }
    if (((steer > 0.0f) ? steer : -steer) < 0.5f) {
        return;
    }
    if (((car->unk6C4 > 0.0f) ? car->unk6C4 : -car->unk6C4) > 5.0f) {
        return;
    }
    if (car->unk11C == 0 || car->unk11C == 2) {
        k = (car->unk6C4 * 0.2f + 1.0f) * -15.0f;
        if (k < -3.0f) {
            k = -3.0f;
        }
        if (car->unk11C == 0) {
            k = -k;
        }
        car->unk990.z += 5.0f * (k * steer - car->unk990.z) * D_80025CF0.unk80;
        if (car->vel.y < 2.0f && car->unk11C == 2) {
            car->vel.y = 2.0f;
        }
        if (car->vel.y > -2.0f && car->unk11C == 0) {
            car->vel.y = -2.0f;
        }
    }
}
void func_motn_0F694(Car *car) {
    CarParams *p;
    f32 k;
    f32 inv;
    f32 tz;
    f32 ty;
    f32 ang;
    f32 deg;
    f32 f;
    f32 t;
    Vec3F drag;
    f32 a;
    f32 b;
    f32 lim;
    s32 st;
    s32 sy;
    f32 v;
    f32 c6; /* unused: its home word gives the ROM's frame */

    p = car->params;
    drag.x =-((car->vel.x != 0.0f) ? ((car->vel.x >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * car->vel.x * car->vel.x * p->unk38;
    drag.y = -((car->vel.y != 0.0f) ? ((car->vel.y >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * car->vel.y * car->vel.y * p->unk28;
    if (car->vel.z > 0.0f) {
        drag.z = -((car->vel.z != 0.0f) ? ((car->vel.z >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * car->vel.z * car->vel.z * p->unk34;
    } else {
        drag.z = -((car->vel.z != 0.0f) ? ((car->vel.z >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * car->vel.z * car->vel.z * p->unk30;
    }
    t = p->unk44;
    D_80025C04->mul(&drag, &drag, 0.6f * t);
    a = p->unk3C;
    b = p->unk40;
    if (D_80025CF0.unkA4 == 2) {
        b = -0.2f;
    }
    if (car->unkA08 > 5.0f) {
        a += b;
    } else if (car->unkA08 > 4.0f) {
        a += (car->unkA08 - 4.0f) * b;
    }
    k = car->unk6C4 * 0.6f * car->unk6C4;
    if (((car->vel.z > 0) ? car->vel.z : -car->vel.z) < 0.001f) {
        ty = 1.0f;
        ang = 0.0f;
        tz = 0.0f;
    } else {
        if (car->unk6C4 < 1e-5 && car->unk6C4 > -1e-5) {
            inv = 1.0f;
        } else {
            inv = 1.0f / car->unk6C4;
        }
        // v is a register variable (f12, the call's first argument); the copy into the memory
        // variable tz after ty's product is scheduled among the call's register saves.
        v = car->vel.z * inv;
        ty = car->vel.y * inv;
        tz = v;
        ang = D_80025C2C->atan2F(v, ty);
    }
    deg = ang * 57.29578f;
    if (((deg > 0) ? deg : -deg) > 60.0f) {
        f = 0.0f;
    } else {
        f = -a * k * p->unk2C;
        if (((deg > 0) ? deg : -deg) > 45.0f) {
            f *= 1.0f - (((deg > 0) ? deg : -deg) - 45.0f) / 15.0f;
        }
    }
    drag.y = drag.y - f * tz;
    drag.z += f * ty;
    car->unk99C.x += drag.x * car->unk91C;
    car->unk99C.y += drag.y * car->unk91C;
    car->unk99C.z += drag.z * car->unk91C;
    if (car->unk70C == 2) {
        if (((car->vel.x > 0) ? car->vel.x : -car->vel.x) < car->vel.y) {
            t = D_80025C80->unk54(ang - car->unk674, 0.0f, -1.5707963f);
            st = (t >= 0) ? 1 : -1;
            sy = (car->vel.y >= 0) ? 1 : -1;
            car->unk9C0.x = (f32)sy * ((f32)st * t * t * p->unk5C);
        } else {
            car->unk9C0.x = 0.0f;
        }
        car->unk9C0.x -= ((car->unk990.x != 0.0f) ? ((car->unk990.x >= 0.0f) ? 1.0f : -1.0f) : 0.0f) *
                         (p->unk78 * car->unk990.x * car->unk990.x) * car->unk938.x;
        if (((car->unk678 > 0) ? car->unk678 : -car->unk678) > 0.3f) {
            lim = p->unk74;
        } else {
            lim = p->unk74 * 10.0f;
        }
        car->unk9C0.y -= ((car->unk990.y != 0.0f) ? ((car->unk990.y >= 0.0f) ? 1.0f : -1.0f) : 0.0f) *
                         (lim * car->unk990.y * car->unk990.y) * car->unk938.y;
        if (car->unk688 != 0) {
            lim = p->unk58;
        } else {
            lim = p->unk7C;
        }
        car->unk9C0.z -= ((car->unk990.z != 0.0f) ? ((car->unk990.z >= 0.0f) ? 1.0f : -1.0f) : 0.0f) *
                         (lim * car->unk990.z * car->unk990.z) * car->unk938.z;
        return;
    }
    if (car->wheels[2].unk18 > 0.0f) {
        lim = p->unk80;
    } else {
        lim = p->unk80 * 10.0f;
    }
    car->unk9C0.z -= ((car->unk990.z != 0.0f) ? ((car->unk990.z >= 0.0f) ? 1.0f : -1.0f) : 0.0f) *
                     (lim * car->unk990.z * car->unk990.z) * car->unk938.z;
}
// func_motn_0FE84: car against car and dynamics objects, then the four ground probes of the
// wheels.
// What decides the wheel loop's counter i (all spellings below produce no code of their own):
// - `next:` with `if ((u32)i * 0U) { i = 0; }` before `i++`: a never-executed store that is a
//   store-first unit, so the optimiser's live-range splitter carves the increment block out of
//   i's range early; it gets v0 as in the ROM.
// - `if ((u32)w * 0U) { i++; if (i) { } break; }` before the surface call: a never-executed,
//   frequency-1 definition that keeps i's remaining range "holding a store", so its exit-store
//   costs hold its priority down until after the eleven single-use loop constants are processed.
// - `((TextInterface **)&D_80025C1C)[1]` for D_80025C20: one two-use address constant instead of
//   two single-use ones, processed earlier, one neighbour fewer when the surface piece is split.
// - the steep-surface arm ends in `goto next` and `lim += i; if (i) { }` follow it: the surface
//   piece starts in the else part (code generator order puts lim after the steep arm, which gives
//   the ROM's scratch registers; the assembler hoists it above the branch), excludes the steep arm,
//   reaches both contact entries (`or s3, v1`) and stops at the contact call.
// Earlier rounds: `lim = limit;` at the top of the skip block and `lim[i]` in the clamp test keep
// lim a real variable in s6; the zero-product reset before the E52 loop fixes the join store; the
// `continue` (`goto next`) in the unk4 == 1 arm gives p its own piece (v0); `*(s8 *)&D_motn_D00028`
// merges the two 0x14 constants. Needs the motion.c retypes of round 11 (DynSphere, Wheel.seg,
// CarAnim.unkC, UdynInterface unkB4, unkD4, unkD8, unkDC, IsctInterface unk44, unkBC, unkC0,
// ModlInterface unk30).
typedef struct {
    s16 a;
    s16 b;
} FacePair;
typedef struct {
    f32 a;
    f32 b;
} ParamPair;
// The zero values that func_motn_0FE84 copies into face and t at the top of each pass of its
// object loop. Named objects, defined here so that they follow func_motn_08254's anonymous
// initialiser in .data: block-scope initialisers in the loop body would move face and t to the
// bottom of the frame (MEASURED: 161 words differ).
FacePair D_motn_D009B8 = { 0, 0 };
ParamPair D_motn_D009BC = { 0.0f, 0.0f };
extern f32 D_80025D70;
u16 func_motn_12B14(Car *car, Vec3F *dir);
u16 func_motn_11BB4(IsctSeg *seg);
//@ func_motn_0FE84
void func_motn_0FE84(Car *car) {
    Wheel *w;
    Player *pl;
    u16 i;
    u16 j;
    IsctHit *hit;
    f32 limit[4];
    Surface *surf;
    f32 *lim;
    f32 best;
    f32 ofs;
    CarParams *p;
    f32 f;
    DynSphere sphere;
    f32 d;
    Mtx4F inv;
    u16 nobj;
    u16 type;
    s32 id;
    s32 ids[8];
    DynWord word;
    s32 vehs[8];
    ModelObj *objs[8];
    Mtx4F m960;
    Mtx4F m920;
    Mtx4F mA[8];
    Mtx4F mB[8];
    Mtx4F mC[8];
    Mtx4F inv2;
    s32 pad7;
    s32 pad8;
    FacePair face;
    ParamPair t;
    u16 k;
    Vec3F pt;
    Vec3F s;
    Vec3F q;
    Vec3F r;
    Vec3F n;
    Vec3F mv;
    Vec3F proj;
    Vec3F P[5];
    Vec3F Q[5];
    Vec3F cv;
    Vec3F e;
    f32 ca;
    f32 cb;
    u16 ok;
    u16 hits;
    u16 cnt;
    ModelObj *box;
    Car *other;
    u16 ok2;
    u16 skip;
    IsctSeg *ws;
    Vec3F push;
    u8 res;
    Vec3F n2;
    IsctSeg seg;
    IsctSeg seg2;
    Vec3F v164;
    s32 out[8];
    CarWheelRef *ref;
    Vec3F v134;
    s32 b;
    Vec3F v124;
    u16 idx;
    u16 num;
    u16 a;
    s32 pad6;
    IsctHit hit2;

    pl = car->player;
    p = car->params;
    D_80025C54->unk64(car->unk918, 6, &car->mtx);
    D_80025BFC->unk48(&car->mtx, &sphere.c, &car->unk1248);
    sphere.r = car->unk1254;
    D_80025C54->unkD4(car->unk918, &sphere, 1);
    D_80025BFC->unk38(&inv, &car->mtx);
    num = D_80025C54->unkC4(car->unk918);
    nobj = 0;
    for (i = 0; i < num; i++) {
        D_80025C54->unkC8(car->unk918, i, &id, &type, &word);
        if (type == 3) {
            ids[nobj] = id;
            vehs[nobj] = word.unk0;
            objs[nobj] = (ModelObj *)D_80025C54->unkD0(car->unk918, i, 0);
            nobj++;
        }
    }
    if (nobj) {
        D_80025C54->unk64(car->unk918, 0x16, &m960);
        D_80025C54->unk64(car->unk918, 0x19, &m920);
        for (i = 0; i < nobj; i++) {
            face = D_motn_D009B8;
            t = D_motn_D009BC;
            other = NULL;
            hits = 0;
            cnt = 0;
            best = 0.0f;
            if ((s32)D_80025C54->unk4C(vehs[i], 0xD) == -1) {
                idx = (u32)D_80025C54->unk4C(vehs[i], 0x1B);
                if (idx < pl->anim->unkC) {
                    continue;
                }
                box = (ModelObj *)D_motn_B00040;
                other = D_motn_B00008->unk18(idx)->car;
                ofs = 0.0f;
            } else {
                box = (ModelObj *)D_motn_B00058;
                ofs = 0.35f;
            }
            D_80025C54->unk64(vehs[i], 0x19, &mA[i]);
            D_80025C54->unk64(vehs[i], 6, &mB[i]);
            D_80025C54->unk64(vehs[i], 0x16, &mC[i]);
            D_80025BFC->unk38(&inv2, &mB[i]);
            for (k = 0; k < 5; k++) {
                if (k < 4) {
                    D_80025C04->copy(&pt, &car->unk71C[k + 4].a);
                    D_80025BFC->unk48(&car->mtx, &q, &pt);
                } else {
                    pt.x = 0.0f;
                    pt.y = 0.0f;
                    pt.z = 0.0f;
                    D_80025C04->copy(&q, (Vec3F *)car->mtx.m[3]);
                }
                D_80025BFC->unk48(&inv2, &P[k], &q);
                if (D_80025C10->unk2C(P[k].x, P[k].y, P[k].z, box) != 0) {
                    D_80025BFC->unk48(&m960, &r, &pt);
                    D_80025BFC->unk48(&mA[i], &s, &r);
                    D_80025BFC->unk48(&inv2, &e, &s);
                    res = D_80025C10->unk30(e.x, e.y, e.z, P[k].x, P[k].y, P[k].z, box, &t.a, &t.b, &face.a, &face.b);
                    if (res != 2) {
                        if (k < 4 || res == 1) {
                            if (res == 3) {
                                face.a = D_80025C6C->unkBC((Vec3F *)box, &e);
                            }
                            D_80025C04->copy(&r, (Vec3F *)mB[i].m[((face.a > 0) ? face.a : -face.a) - 1]);
                            if (face.a < 0) {
                                D_80025C04->mul(&r, &r, -1.0f);
                            }
                            if (k == 4 || D_80025C6C->unkC0(&car->mtx, pt.x, pt.y, &r) != 0) {
                                if (cnt == 0) {
                                    D_80025C04->copy(&n, &r);
                                } else {
                                    D_80025C04->add(&n, &n, &r);
                                }
                                cnt++;
                            }
                        }
                        hits++;
                    }
                }
            }
            for (k = 0; k < 5; k++) {
                if (k < 4) {
                    D_80025C04->copy(&pt, &car->unk71C[k + 4].a);
                    pt.z += ofs;
                } else {
                    pt.x = 0.0f;
                    pt.y = 0.0f;
                    pt.z = ofs;
                }
                D_80025BFC->unk48(&mB[i], &q, &pt);
                D_80025BFC->unk48(&inv, &Q[k], &q);
                if (D_80025C10->unk2C(Q[k].x, Q[k].y, Q[k].z, (ModelObj *)D_motn_B00040) != 0) {
                    D_80025BFC->unk48(&mC[i], &r, &pt);
                    D_80025BFC->unk48(&m920, &s, &r);
                    D_80025BFC->unk48(&inv, &e, &s);
                    res = D_80025C10->unk30(e.x, e.y, e.z, Q[k].x, Q[k].y, Q[k].z, (ModelObj *)D_motn_B00040, &t.a,
                                            &t.b, &face.a, &face.b);
                    if (res != 2) {
                        if (k < 4 || res == 1) {
                            if (res == 3) {
                                face.a = D_80025C6C->unkBC(D_motn_B00040, &e);
                            }
                            D_80025C04->copy(&r, (Vec3F *)car->mtx.m[((face.a > 0) ? face.a : -face.a) - 1]);
                            if (face.a < 0) {
                                D_80025C04->mul(&r, &r, -1.0f);
                            }
                            if (k == 4 || D_80025C6C->unkC0(&mB[i], pt.x, pt.y, &r) != 0) {
                                D_80025C04->mul(&r, &r, -1.0f);
                                if (cnt == 0) {
                                    D_80025C04->copy(&n, &r);
                                } else {
                                    D_80025C04->add(&n, &n, &r);
                                }
                                cnt++;
                            }
                        }
                        hits++;
                    }
                }
            }
            if (hits != 0) {
                ok2 = 0;
                if (car->unk111 == 1) {
                    car->unk111 = 2;
                } else if (car->unk1286 == 0 || other == NULL || other->unk1286 == 0) {
                    if (cnt == 0) {
                        pt.x = 0.0f;
                        pt.y = 0.0f;
                        pt.z = ofs;
                        D_80025BFC->unk48(&mB[i], &q, &pt);
                        D_80025C04->sub(&n, (Vec3F *)car->mtx.m[3], &q);
                    }
                    D_80025C04->normal(&n, &n);
                    D_80025C04->mul(&push, &n, 10.0f);
                    if (car->unk1286 == 0) {
                        ok = func_motn_12B14(car, &n);
                    } else {
                        ok = 1;
                    }
                    if (other != NULL) {
                        if (other->unk1286 == 0) {
                            D_80025C04->mul(&n2, &n, -1.0f);
                            ok2 = func_motn_12B14(other, &n2);
                        } else {
                            ok2 = 1;
                        }
                    }
                    if (!ok || !ok2) {
                        D_80025BFC->unkB0(&inv2, &r, &push);
                        for (k = 0; k < 4; k++) {
                            D_80025C04->add(&e, &P[k], &r);
                            res = D_80025C10->unk30(e.x, e.y, e.z, P[k].x, P[k].y, P[k].z, box, &t.a, &t.b, &face.a,
                                                    &face.b);
                            if (res == 1 || res == 2) {
                                if (res == 2 && t.b < t.a) {
                                    f = 1.0f - t.b;
                                } else {
                                    f = 1.0f - t.a;
                                }
                                if (best < f) {
                                    best = f;
                                }
                            }
                        }
                        D_80025BFC->unkB0(&inv, &r, &push);
                        for (k = 0; k < 4; k++) {
                            D_80025C04->sub(&e, &Q[k], &r);
                            res = D_80025C10->unk30(e.x, e.y, e.z, Q[k].x, Q[k].y, Q[k].z, (ModelObj *)D_motn_B00040,
                                                    &t.a, &t.b, &face.a, &face.b);
                            if (res == 1 || res == 2) {
                                if (res == 2 && t.b < t.a) {
                                    f = 1.0f - t.b;
                                } else {
                                    f = 1.0f - t.a;
                                }
                                if (best < f) {
                                    best = f;
                                }
                            }
                        }
                        D_80025C04->mul(&mv, &n, 10.0f * best);
                        if (!ok && !ok2) {
                            D_80025C04->mul(&mv, &mv, 0.5f);
                        }
                        if (!ok) {
                            seg.flags = 1;
                            D_80025C04->copy(&seg.p1, (Vec3F *)car->mtx.m[3]);
                            D_80025C04->add(&seg.p0, &seg.p1, &mv);
                            if (func_motn_11BB4(&seg) != 0) {
                                ok = 1;
                                if (car->unk70C == 0) {
                                    car->unk70C = 1;
                                }
                                if (!ok2) {
                                    D_80025C04->mul(&mv, &mv, 2.0f);
                                }
                            }
                        }
                        if (other != NULL && !ok2) {
                            D_80025C04->mul(&v164, &mv, -1.0f);
                            D_80025BFC->unk48(&mB[i], &sphere.c, &other->unk1248);
                            sphere.r = other->unk1254;
                            D_80025C54->unkD4(other->unk918, &sphere, 0);
                            seg2.flags = 1;
                            D_80025C04->copy(&seg2.p1, (Vec3F *)mB[i].m[3]);
                            D_80025C04->add(&seg2.p0, &seg2.p1, &v164);
                            if (func_motn_11BB4(&seg2) != 0) {
                                ok2 = 1;
                                if (other->unk70C == 0) {
                                    other->unk70C = 1;
                                }
                                if (!ok) {
                                    D_80025C04->mul(&mv, &mv, 2.0f);
                                }
                            }
                            D_80025BFC->unk48(&car->mtx, &sphere.c, &car->unk1248);
                            sphere.r = car->unk1254;
                            D_80025C54->unkD4(car->unk918, &sphere, 0);
                        }
                        if (!ok) {
                            if (car->unk112E == 2) {
                                D_80025C04->mul(&proj, (Vec3F *)car->mtx.m[2],
                                                D_80025C04->dot((Vec3F *)car->mtx.m[2], &n));
                                D_80025C04->sub(&proj, &n, &proj);
                                D_80025C04->normal(&proj, &proj);
                                D_80025C04->mul(&proj, &proj, D_80025C04->dot(&proj, &mv));
                                D_80025C04->add((Vec3F *)car->mtx.m[3], (Vec3F *)car->mtx.m[3], &proj);
                                car->unk1286 = 1;
                            } else {
                                D_80025C04->add((Vec3F *)car->mtx.m[3], (Vec3F *)car->mtx.m[3], &mv);
                                car->unk1286 = 1;
                            }
                            if (car->unk70C == 0) {
                                car->unk70C = 1;
                            }
                        }
                        if (!ok2) {
                            D_80025C04->mul(&n, &n, -1.0f);
                            D_80025C04->mul(&mv, &mv, -1.0f);
                            if (D_80025C54->unkB4(vehs[i], &cv, &ca, &cb) != 0) {
                                D_80025C04->mul(&proj, (Vec3F *)mB[i].m[2],
                                                D_80025C04->dot((Vec3F *)mB[i].m[2], &n));
                                D_80025C04->sub(&proj, &n, &proj);
                                D_80025C04->normal(&proj, &proj);
                                D_80025C04->mul(&proj, &proj, D_80025C04->dot(&proj, &mv));
                                D_80025C04->add((Vec3F *)mB[i].m[3], (Vec3F *)mB[i].m[3], &proj);
                            } else {
                                D_80025C04->add((Vec3F *)mB[i].m[3], (Vec3F *)mB[i].m[3], &mv);
                            }
                            D_80025C54->unk5C(vehs[i], 6, &mB[i]);
                            if (other != NULL) {
                                other->unk1286 = 1;
                                if (other->unk70C == 0) {
                                    other->unk70C = 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        limit[i] = p->unk10 + p->unk70 + car->unk6FC;
    }
    for (i = 0; i < car->unk10E0; i++) {
        j = car->unk10EC[i].id;
        car->wheels[j].unk4 = 1;
    }
    i = i * 0;
    for (i = 0; i < car->unkE52; i++) {
        j = car->unkE54[i].unk0;
        if (j < 4 && car->wheels[j].unk4 != 1) {
            car->wheels[j].unk4 = 4;
        }
    }
    for (i = 0; i < car->unkA3C; i++) {
        j = car->unkA40[i].type;
        if (j < 4 && car->wheels[j].unk4 != 1 && car->wheels[j].unk4 != 4) {
            car->wheels[j].unk4 = 3;
        }
    }
    if (car->unk70C == 1 && nobj != 0) {
        D_80025C6C->unk60(nobj, ids);
    }
    car->unk1130 = 0;
    for (i = 0; i < 4;) {
        car->wheels[i].unk2 = 1;
        car->wheels[i].unk12C = 0;
        ws = &car->wheels[i].seg;
        D_80025C04->copy(&ws->p0, &car->unk71C[i].b);
        ws->p0.z -= car->unk1258;
        D_80025BFC->unk48(&car->mtx, &ws->p1, &car->unk71C[i].b);
        if (car->unk70C != 1) {
            func_motn_08940(&ws->p1, nobj, ids, objs, out);
        }
        D_80025BFC->unk48(&car->mtx, &ws->p0, &ws->p0);
        hit = &car->wheels[i].hit;
        w = &car->wheels[i];
        if (D_80025C6C->unkA8(&ws->p0, 0xFF, pl->unk64, pl->dobj, hit) != 0) {
            skip = 0;
            if (hit->kind == 1) {
                w->unk12C = ((TextInterface **)&D_80025C1C)[1]->unk04(D_80025C1C->unk1C(pl->unk64, hit->unk0C) & 0xFFF);
                if (w->unk12C == 4) {
                    hit->kind = 4;
                    skip = 1;
                } else if (w->unk12C == 0x14 || w->unk12C == 0x1D || w->unk12C == 0x1A) {
                    skip = 1;
                }
            } else if (hit->kind == 4) {
                skip = 1;
            }
            if (skip == 0) {
                lim = limit;
                w->unk8 = car->unk1258 * hit->t;
                if (hit->normal.z < car->unk9E4.z &&
                    D_80025C04->dot(&car->unk9E4, &hit->normal) < car->unk8C4 && w->unk8 < lim[i] &&
                    -w->pos.z < w->unk8) {
                    w->unk8 = lim[i];
                    hit->t = w->unk8 / car->unk1258;
                    D_80025C04->sub(&v134, &ws->p0, &ws->p1);
                    D_80025C04->mul(&v134, &v134, hit->t);
                    D_80025C04->add(&hit->pos, &ws->p1, &v134);
                }
                if ((u32)w * 0U) {
                    i++;
                    if (i) {
                    }
                    break;
                }
                surf = D_motn_B00004->unk2C(w->unk12C);
                if (hit->normal.z < 0.754f && surf->unk15 == 0) {
                    w->unk4 = 5;
                    w->pos.z = -p->unk10;
                    if (car->unk128C < 1.0f) {
                        car->unk128C += 2.0f * D_80025D70;
                    }
                    goto next;
                }
                lim += i;
                if (i) {
                }
                if (*lim < w->unk8) {
                    if (w->unk4 == 1) {
                        w->pos.z = -p->unk10 - p->unk70;
                        w->unk4 = 0;
                        goto next;
                    }
                    if (w->unk4 == 0 || w->unk4 == 5) {
                        goto next;
                    }
                } else if (w->unk4 == 3 || w->unk4 == 0 || w->unk4 == 5) {
                    if (w->unk4 != 3) {
                        D_80025C04->cross(&v124, &car->unk990, &w->pos);
                        D_80025C04->add(&v124, &v124, &car->vel);
                        D_80025BFC->unkB0(&car->mtx, &v124, &v124);
                        d = D_80025C04->dot(&v124, &hit->normal);
                        if (D_motn_D00028 == 0 && D_80025CC4->unk1C(surf->unk12, -d * 2) != 0) {
                            *(s8 *)&D_motn_D00028 = 0x14;
                        }
                    }
                    w->unk4 = 4;
                }
                ref = &car->unk1134[car->unk1130];
                ref->wheel = i;
                D_80025C04->copy(&ref->normal, &hit->normal);
                if (w->unk8 <= *lim) {
                    w->pos.z = car->unk6FC - w->unk8;
                }
                car->unk1130++;
                w->unk2 = 0;
            } else {
                w->unk4 = 0;
            }
        } else {
            w->unk4 = 5;
            w->pos.z = -p->unk10 - p->unk70;
        }
next:
        if ((u32)i * 0U) {
            i = 0;
        }
        i++;
    }
    D_80025C6C->unk60(0, NULL);
    if (car->unk70C == 0 && car->unk1284 != 0) {
        if (car->unk1130 == 0) {
            for (i = 0; i < 4; i++) {
                car->wheels[i].unk2 = 0;
                car->wheels[i].unk4 = 1;
                car->unk1134[car->unk1130].wheel = i;
                car->unk1134[car->unk1130].normal.y = 0.0f;
                car->unk1134[car->unk1130].normal.x = car->unk1134[car->unk1130].normal.y;
                car->unk1134[car->unk1130].normal.z = 1.0f;
                car->unk1130++;
            }
        }
        func_motn_11C64(car, 1, &car->mtx, 0);
    }
    D_80025C04->normal((Vec3F *)car->mtx.m[0], (Vec3F *)car->mtx.m[0]);
    D_80025C04->normal((Vec3F *)car->mtx.m[1], (Vec3F *)car->mtx.m[1]);
    D_80025C04->normal((Vec3F *)car->mtx.m[2], (Vec3F *)car->mtx.m[2]);
    d = D_80025C04->dot((Vec3F *)car->mtx.m[2], (Vec3F *)car->mtx.m[1]);
    if (!(d < 1e-5 && d > -1e-5)) {
        D_80025C04->cross((Vec3F *)car->mtx.m[1], (Vec3F *)car->mtx.m[2], (Vec3F *)car->mtx.m[0]);
        D_80025C04->normal((Vec3F *)car->mtx.m[1], (Vec3F *)car->mtx.m[1]);
    }
    d = D_80025C04->dot((Vec3F *)car->mtx.m[2], (Vec3F *)car->mtx.m[0]);
    if (!(d < 1e-5 && d > -1e-5)) {
        D_80025C04->cross((Vec3F *)car->mtx.m[0], (Vec3F *)car->mtx.m[1], (Vec3F *)car->mtx.m[2]);
        D_80025C04->normal((Vec3F *)car->mtx.m[0], (Vec3F *)car->mtx.m[0]);
    }
    D_80025C54->unk5C(car->unk918, 6, &car->mtx);
    a = D_80025C54->unkDC(car->unk918);
    b = D_80025C54->unkD8(car->unk918, &hit2);
    if (a != 0 || b != 0) {
        D_80025C54->unk64(car->unk918, 6, &car->mtx);
    }
    D_80025C6C->unk44(0, 0, 0, 0, 0);
}
//@ func_motn_11BB4
u16 func_motn_11BB4(IsctSeg *seg) {
    IsctHit hit;
    u16 ret;

    ret = 0;
    if (D_80025C6C->unk50(seg, 9, 0, D_80025C84->cur->unk8, &hit) != 0) {
        if (hit.kind == 1 && D_80025C6C->unk84(D_80025C84->cur->unk8, hit.unk0C, 4) != 0) {
            hit.kind = 4;
        }
        if (hit.kind != 4) {
            ret = 1;
        }
    }
    return ret;
}
typedef struct {
    f32 v[4];
} F32x4;
//@ func_motn_11C64
// The term `((s32 *)car)[k] * 0` in the two assignments of w is a load times zero that is folded
// away; it keeps w a variable (not substituted into its uses), so w is formed with its own add
// and the wheel reads go through it as in the ROM. The sums and products written with their
// operands in the reverse of the ROM's register order (bot.v[0] + bot.v[1], sT * sB,
// diff[2] + (...), slope[1] + ...) fix the code generator's float register choices; rear is a
// u16 declared after k so that the stack homes match.
void func_motn_11C64(Car *car, u16 mode, Mtx4F *m, f32 *h) {
    F32x4 top = { 0.0f, 0.0f, 0.0f, 0.0f };
    F32x4 bot = { 0.0f, 0.0f, 0.0f, 0.0f };
    f32 diff[4];
    f32 avgBot[2];
    f32 avgTop[2];
    f32 d[2];
    f32 slope[2];
    f32 sB[2];
    f32 sT[2];
    f32 height;
    f32 c;
    f32 s;
    f32 s2;
    f32 c2;
    f32 q;
    f32 pitch;
    f32 roll;
    CarParams *p;
    Wheel *w;
    u16 ok;
    u16 i;
    Vec3F v;
    s32 front;
    f32 wb;
    Player *pl;
    u16 k;
    u16 rear;
    Vec3F vy;
    Vec3F vz;
    Vec3F vx;
    Vec3F vz2;

    pitch = 0.0f;
    rear = 0;
    front = 0;
    ok = 1;
    roll = 0.0f;
    p = car->params;
    wb = p->unk8 + p->unkC;
    pl = car->player;
    for (i = 0; i < car->unk1130; i++) {
        k = car->unk1134[i].wheel;
        if (mode) {
            w = &car->wheels[k] + ((s32 *)car)[k] * 0;
            top.v[k] = car->unk6FC - w->pos.z;
            bot.v[k] = w->unk8;
        } else {
            w = &car->wheels[k] + ((s32 *)car)[k] * 0;
            top.v[k] = car->unk6FC - w->unk48;
            if (h != NULL) {
                bot.v[k] = car->unk6FC - h[k];
            } else {
                bot.v[k] = car->unk6FC - w->pos.z;
            }
        }
        diff[k] = top.v[k] - bot.v[k];
    }
    if (car->wheels[0].unk2 == 0 && car->wheels[1].unk2 == 0) {
        front = 1;
        avgBot[0] = (bot.v[0] + bot.v[1]) * 0.5f;
        avgTop[0] = (top.v[0] + top.v[1]) * 0.5f;
        d[0] = avgTop[0] - avgBot[0];
        sB[0] = ((bot.v[1] - bot.v[0]) * 0.5f) / p->unk0;
        sT[0] = ((top.v[1] - top.v[0]) * 0.5f) / p->unk0;
    }
    if (car->wheels[2].unk2 == 0 && car->wheels[3].unk2 == 0) {
        rear = 1;
        avgBot[1] = (bot.v[2] + bot.v[3]) * 0.5f;
        avgTop[1] = (top.v[2] + top.v[3]) * 0.5f;
        d[1] = avgTop[1] - avgBot[1];
        sB[1] = ((bot.v[3] - bot.v[2]) * 0.5f) / p->unk4;
        sT[1] = ((top.v[3] - top.v[2]) * 0.5f) / p->unk4;
    }
    switch (car->unk1130) {
    case 1:
        height = diff[car->unk1134[0].wheel];
        break;
    case 2:
        if (front) {
            height = d[0];
            q = sT[0] * sB[0] + 1.0f;
            if (((q > 0.0f) ? q : -q) < 0.00001f) {
                ok = 0;
            } else {
                roll = (sT[0] - sB[0]) / q;
            }
        } else if (rear) {
            height = d[1];
            q = sT[1] * sB[1] + 1.0f;
            if (((q > 0.0f) ? q : -q) < 0.00001f) {
                ok = 0;
            } else {
                roll = (sT[1] - sB[1]) / q;
            }
        } else if (car->unk1134[0].wheel == 0 || car->unk1134[0].wheel == 1) {
            pitch = (diff[car->unk1134[0].wheel] - diff[car->unk1134[1].wheel]) / wb;
            height = diff[car->unk1134[1].wheel] + pitch * p->unkC;
        } else {
            pitch = (diff[car->unk1134[1].wheel] - diff[car->unk1134[0].wheel]) / wb;
            height = diff[car->unk1134[0].wheel] + pitch * p->unkC;
        }
        break;
    case 3:
        if (front) {
            if (car->wheels[2].unk2 == 0) {
                d[1] = diff[2] + (d[0] - diff[0]);
            } else {
                d[1] = diff[3] + (d[0] - diff[1]);
            }
            q = sT[0] * sB[0] + 1.0f;
            if (((q > 0.0f) ? q : -q) < 0.00001f) {
                ok = 0;
            } else {
                roll = (sT[0] - sB[0]) / q;
            }
        } else {
            if (car->wheels[0].unk2 == 0) {
                d[0] = diff[0] + (d[1] - diff[2]);
            } else {
                d[0] = diff[1] + (d[1] - diff[3]);
            }
            q = sT[1] * sB[1] + 1.0f;
            if (((q > 0.0f) ? q : -q) < 0.00001f) {
                ok = 0;
            } else {
                roll = (sT[1] - sB[1]) / q;
            }
        }
        pitch = (d[0] - d[1]) / wb;
        height = d[1] + pitch * p->unkC;
        break;
    case 4:
        pitch = (d[0] - d[1]) / wb;
        height = d[1] + pitch * p->unkC;
        for (i = 0; i < 2; i++) {
            q = sT[i] * sB[i] + 1.0f;
            if (((q > 0.0f) ? q : -q) < 0.00001f) {
                ok = 0;
                break;
            }
            slope[i] = (sT[i] - sB[i]) / q;
        }
        if (ok) {
            roll = slope[1] + ((slope[0] - slope[1]) * p->unkC) / wb;
        }
        break;
    }
    if (h != NULL) {
        height = D_80025C80->unk08(height, 0.0f, pl->anim->unk42C);
    }
    D_80025C04->mul(&v, (Vec3F *)&m->m[2][0], height);
    D_80025C04->add((Vec3F *)&m->m[3][0], (Vec3F *)&m->m[3][0], &v);
    if (((pitch > 0.0f) ? pitch : -pitch) > 0.00001f) {
        if (h != NULL) {
            roll = D_80025C80->unk08(roll, 0.0f, pl->anim->unk424);
        }
        c = D_80025C2C->sqrtF(1.0f / (pitch * pitch + 1.0f));
        s = c * pitch;
        D_80025C04->copy(&vy, (Vec3F *)&m->m[1][0]);
        D_80025C04->copy(&vz, (Vec3F *)&m->m[2][0]);
        m->m[1][0] = c * vy.x + s * vz.x;
        m->m[1][1] = c * vy.y + s * vz.y;
        m->m[1][2] = c * vy.z + s * vz.z;
        m->m[2][0] = c * vz.x - s * vy.x;
        m->m[2][1] = c * vz.y - s * vy.y;
        m->m[2][2] = c * vz.z - s * vy.z;
    }
    if (ok) {
        if (((roll > 0.0f) ? roll : -roll) > 0.00001f) {
            if (h != NULL) {
                roll = D_80025C80->unk08(roll, 0.0f, pl->anim->unk428);
            }
            c2 = D_80025C2C->sqrtF(1.0f / (roll * roll + 1.0f));
            s2 = c2 * roll;
            D_80025C04->copy(&vx, (Vec3F *)&m->m[0][0]);
            D_80025C04->copy(&vz2, (Vec3F *)&m->m[2][0]);
            m->m[0][0] = c2 * vx.x - s2 * vz2.x;
            m->m[0][1] = c2 * vx.y - s2 * vz2.y;
            m->m[0][2] = c2 * vx.z - s2 * vz2.z;
            m->m[2][0] = s2 * vx.x + c2 * vz2.x;
            m->m[2][1] = s2 * vx.y + c2 * vz2.y;
            m->m[2][2] = s2 * vx.z + c2 * vz2.z;
        }
        if (mode) {
            D_80025BFC->unk40(&car->unk944, m);
        }
    }
}
//@ func_motn_12748
void func_motn_12748(Car *car) {
    func_motn_11C64(car, 1, &car->mtx, 0);
}
//@ func_motn_12770
void func_motn_12770(Car *car) {
    CarParams *p;
    Wheel *w;
    u16 i;
    f32 comp;
    f32 k;
    f32 sign;
    f32 a;
    f32 c;
    f32 s;
    f32 damp;
    f32 t;
    f32 v;

    p = car->params;
    for (i = 0; i < car->unk1130; i++) {
        w = &car->wheels[car->unk1134[i].wheel];
        comp = -w->pos.z - p->unk10;
        if (p->unk70 <= comp) {
            w->unk2C = 0.0f;
            comp = p->unk70;
        } else if (comp <= -p->unk6C) {
            w->unk2C = 0.0f;
            comp = -p->unk6C;
        } else {
            if (comp > 0.0f || (comp == 0.0f && w->unk2C > 0.0f)) {
                k = car->unk1260 * car->unk1260 * (p->unk70 * p->unk70 - comp * comp);
            } else {
                k = car->unk1260 * car->unk1260 * (p->unk6C * p->unk6C - comp * comp);
            }
            if (k < w->unk2C * w->unk2C) {
                sign = (w->unk2C != 0.0f) ? ((w->unk2C >= 0.0f) ? 1.0f : -1.0f) : 0.0f;
                w->unk2C = D_80025C2C->sqrtF(k) * sign;
            }
        }
        a = car->unk1264 * D_80025CF0.unk80;
        c = D_80025C2C->cosF(a);
        s = D_80025C2C->sinF(a);
        damp = D_80025C80->unkDC(-car->unk1268 * D_80025CF0.unk80);
        t = car->unk1268 * comp;
        v = (w->unk2C + t) / car->unk1264;
        w->unk2C = ((car->unk1264 * v - t) * s - (comp * car->unk1264 + v * car->unk1268) * c) * damp;
        comp = (v * s + comp * c) * damp;
        if (comp < -p->unk6C) {
            comp = -p->unk6C;
        } else if (p->unk70 < comp) {
            comp = p->unk70;
        }
        w->pos.z = -comp - p->unk10;
        car->unk71C[w->unk0].a.z = w->pos.z;
        if (w->unk6 != 0 && -p->unk10 < w->pos.z) {
            w->unk6 = 0;
        }
    }
    if (car->unk1130 != 0) {
        func_motn_11C64(car, 1, &car->mtx, 0);
    }
}
//@ func_motn_12B14
// Ground contact test. The contact is read through a named entry pointer `e` assigned at the top
// of the loop body: the two tests of e->unk14 then load the field twice as in the ROM, and the
// pointer's home sits between ret and sum (round 12).
u16 func_motn_12B14(Car *car, Vec3F *dir) {
    u16 i;
    u16 ret;
    CarGround *e;
    Vec3F sum;
    u16 n;

    ret = 0;
    n = 0;
    if (car->unkE52 != 0) {
        for (i = 0; i < car->unkE52; i++) {
            e = &car->unkE54[i];
            if (e->unk14 == 0 || e->unk14 == 3) {
                if (n == 0) {
                    D_80025C04->copy(&sum, &e->unk8);
                } else {
                    D_80025C04->add(&sum, &sum, &e->unk8);
                }
                n++;
            }
        }
        if (n >= 3) {
            ret = 1;
        } else if (n == 2) {
            D_80025C04->mul(&sum, &sum, 0.5f);
            if (D_80025C04->dot(&sum, dir) < 0.0f) {
                ret = 1;
            }
        } else if (n == 1 && D_80025C04->dot(&sum, dir) < 0.99f) {
            ret = 1;
        }
    }
    return ret;
}
//@ func_motn_12CF0
void func_motn_12CF0(Car *car) {
    Player *pl;

    pl = car->player;
    if (car->unk70E != 0) {
        if (car->unk710->unk84 == 0) {
            car->unk70E = 0;
        } else if (D_80025CF0.unk7C - car->unk710->unk70 > 0.25 || car->unk70E == 1) {
            D_motn_B00004->unk14(pl->anim, 0x1B, 0, 0);
        } else {
            D_motn_B00004->unk14(pl->anim, 0x1B, 1, 0);
        }
    }
    if (car->unk70E == 0) {
        D_80025C54->unkFC(car->unk914, 0, 1.0f);
        D_motn_B00004->unk14(pl->anim, 0x1B, 1, 0);
        D_80025C7C->unk20(pl->cam, 0xE, 0, 0);
        func_motn_039BC(car);
    }
}
//@ func_motn_12E44
void func_motn_12E44(Car *car) {
    Player *pl;
    s32 pad;

    pl = car->player;
    D_80025C54->unk70(car->unk918, D_80025CF0.unk90);
    D_80025BEC->unk30(car->player->dobj, 1);
    D_80025C7C->unk20(pl->cam, 0xE, 0, 0);
    D_motn_B00004->unk14(pl->anim, 0x1B, 1, 0);
    D_80025CC4->unk38(pl->idx);
    if (D_motn_B00071 != 0xFF) {
        D_80025BF4->unk5C(D_motn_B00071);
    }
}
//@ func_motn_12F38
void func_motn_12F38(Car *car) {
    Player *pl;

    pl = car->player;
    D_80025C54->unk70(car->unk918, 0);
    D_80025BEC->unk38(pl->dobj, 1);
    D_motn_B00004->unk14(pl->anim, 0x1B, 0, 0xA, 0, 0);
    D_80025CE8->unk04(pl->idx, 1.0f, 0.5f, 0.0f);
    D_80025CE8->unk04(pl->idx, 0.7f, 0.5f, 0.5f);
    D_80025CE8->unk04(pl->idx, 0.4f, 0.5f, 1.0f);
    D_80025C7C->unk20(pl->cam, 0x12, 3, pl->cam->unk15C, 0);
    {
        // a block-scope initialiser: the copy from its anonymous .data object is made here, after
        // the calls above (at function scope it is made first: 91 words differ, MEASURED)
        Vec3F v = { 0.0f, 0.0f, 2.0f };

        D_motn_B00004->unk48(D_80025CA8->unk08(car->player->dobj, 0x63, &v, 8.0f, 2.0f, -1), pl->anim);
    }
}
//@ func_motn_130E4
void func_motn_130E4(Car *car, Vec3F *pos, u16 explode) {
    Player *pl;

    pl = car->player;
    if (car->unk6F8 == 2) {
        car->unk718 -= D_80025CF0.unk80;
        if (car->unk718 < 0.0f) {
            car->unk718 = 0.0f;
            car->unk6F8 = 3;
        }
    } else {
        if (car->unk6F8 == 0) {
            D_80025C78->unkCC(&D_motn_B00028);
            D_80025CC4->unk34(pl->snd, pl->idx);
            if (D_80025CF0.unk44 == 5) {
                D_80025C78->unkE4(0xF);
            }
            if (explode == 0 || pos == NULL) {
                D_80025C78->unk08(&D_motn_B00028, 0x3E, 0x7FFF, D_80025C78->unk48(), 1.0f);
            }
        }
        if (explode != 0 && pos != NULL) {
            D_80025CD0->unk04(pos, car->unk8BC * 4.0f);
        }
        car->unk70C = 7;
        car->unk6F8 = 1;
        car->unk718 = 2.0f;
    }
}
//@ func_motn_13284
void func_motn_13284(Car *car) {
    f32 ang;
    f32 c;
    f32 s;
    f32 lim;
    f32 side;
    Vec3F v;
    Vec3F off;
    u16 mode;

    if (car->vel.y < 20.0f) {
        car->unk8D4 = 0;
        return;
    }
    if (car->unk8D4 < 3) {
        mode = car->unk8D4;
        if (mode == 1) {
            D_80025C04->cross(&v, &car->unk990, &car->params->unkBC);
        } else {
            off.x = -car->params->unkBC.x;
            off.y = car->params->unkBC.y;
            off.z = car->params->unkBC.z;
            D_80025C04->cross(&v, &car->unk990, &off);
        }
        D_80025C04->add(&v, &v, &car->vel);
        D_80025BFC->unkB0(&car->mtx, &v, &v);
        side = D_80025C04->dot(&v, &car->unk8D8);
    } else {
        mode = car->unk8D4 - 2;
    }
    c = D_80025C04->dot(&car->unk8D8, (Vec3F *)car->mtx.m[1]);
    s = D_80025C2C->sqrtF(1.0f - c * c);
    ang = D_80025C2C->atan2F(s, c);
    if (car->unk8D4 < 3) {
        if (ang > 1.4835299f && side < 0.0f) {
            if ((mode == 1 && car->unk990.z <= 0.0f) || (mode == 2 && car->unk990.z >= 0.0f)) {
                car->unk8D4 = 0;
            }
            return;
        }
        car->unk8D4 += 2;
    } else if (ang > 1.4835299f) {
        car->unk8D4 = 0;
        return;
    }
    if (mode == 1) {
        lim = -((1.5185299f - ang) / 0.6f);
        if (lim < car->unk990.z) {
            car->unk990.z = lim;
            return;
        }
    }
    if (mode == 2) {
        lim = (1.5185299f - ang) / 0.6f;
        if (car->unk990.z < lim) {
            car->unk990.z = lim;
        }
    }
}
// The frame needs v declared between pl and s (it takes the word at sp+0x48 although it lives only
// in registers) and one more local after d (the unused e moves the call-crossing temporaries from
// sp+0x30 and sp+0x34 to sp+0x2C and sp+0x30). The absolute-value tests compare with 0.f, a zero
// kept apart from the 0.0f that the rest of the function holds in $f16 (MEASURED).
void func_motn_13568(Car *car, f32 steer, Vec3F *force, Vec3F *torque, Vec3F *out, Vec3F *unused, Vec3F *w) {
    u16 flag;
    IsctHit hit;
    IsctSeg seg;
    Player *pl;
    f32 v;
    f32 s;
    f32 d;
    f32 e;

    flag = 0;
    if (car->unk10E0 >= 3 && ((steer > 0.f) ? steer : -steer) > 0.8f) {
        if (car->unk8E4 == 0.0f) {
            if (car->unkA3C == 1 && car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 &&
                (car->unkA40[0].type == 4 || car->unkA40[0].type == 5) &&
                ((w->z > 0.f) ? w->z : -w->z) < 0.5f) {
                car->unk8E4 += D_80025CF0.unk80;
                D_80025C04->copy(&car->unk8E8, &car->unkA40[0].normal);
            } else if (car->unkA3C == 2 && car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 &&
                       car->unkA40[1].unk20 != 1 && car->unkA40[1].unk20 != 2 &&
                       ((car->unkA40[0].type == 4 && car->unkA40[1].type == 5) ||
                        (car->unkA40[0].type == 5 && car->unkA40[1].type == 4))) {
                car->unk8E4 += D_80025CF0.unk80;
                if (steer > 0.0f) {
                    if (car->unkA40[0].type == 4) {
                        D_80025C04->copy(&car->unk8E8, &car->unkA40[0].normal);
                    } else {
                        D_80025C04->copy(&car->unk8E8, &car->unkA40[1].normal);
                    }
                } else if (car->unkA40[0].type == 5) {
                    D_80025C04->copy(&car->unk8E8, &car->unkA40[0].normal);
                } else {
                    D_80025C04->copy(&car->unk8E8, &car->unkA40[1].normal);
                }
            } else {
                car->unk8E4 = 0.0f;
            }
        } else if (D_80025C04->dot(&car->unk8E8, (Vec3F *)&car->mtx.m[1][0]) < -0.25f) {
            car->unk8E4 += D_80025CF0.unk80;
        } else {
            car->unk8E4 = 0.0f;
        }
        if (car->unk8E4 > 0.0f) {
            car->unk990.z = -((steer != 0.0f) ? ((steer >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * 1.5f;
            if (car->unk8E4 < 0.6f) {
                car->unk990.z *= car->unk8E4 / 0.6f;
            }
        }
        if (car->unk11C == 0) {
            if (car->unk8F4 == 0.0f) {
                if (car->unkA3C == 1 && car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 &&
                    (car->unkA40[0].type == 7 || car->unkA40[0].type == 6) &&
                    ((w->z > 0.f) ? w->z : -w->z) < 0.5f) {
                    car->unk8F4 += D_80025CF0.unk80;
                    D_80025C04->copy(&car->unk8F8, &car->unkA40[0].normal);
                } else if (car->unkA3C == 2 && car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 &&
                           car->unkA40[1].unk20 != 1 && car->unkA40[1].unk20 != 2 &&
                           ((car->unkA40[0].type == 7 && car->unkA40[1].type == 6) ||
                            (car->unkA40[0].type == 6 && car->unkA40[1].type == 7))) {
                    car->unk8F4 += D_80025CF0.unk80;
                    if (steer > 0.0f) {
                        if (car->unkA40[0].type == 6) {
                            D_80025C04->copy(&car->unk8F8, &car->unkA40[0].normal);
                        } else {
                            D_80025C04->copy(&car->unk8F8, &car->unkA40[1].normal);
                        }
                    } else if (car->unkA40[0].type == 7) {
                        D_80025C04->copy(&car->unk8F8, &car->unkA40[0].normal);
                    } else {
                        D_80025C04->copy(&car->unk8F8, &car->unkA40[1].normal);
                    }
                } else {
                    car->unk8F4 = 0.0f;
                }
            } else if (D_80025C04->dot(&car->unk8F8, (Vec3F *)&car->mtx.m[1][0]) > 0.25f) {
                car->unk8F4 += D_80025CF0.unk80;
            } else {
                car->unk8F4 = 0.0f;
            }
            if (car->unk8F4 > 0.0f) {
                car->unk990.z = ((steer != 0.0f) ? ((steer >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * 1.5f;
                if (car->unk8F4 < 0.6f) {
                    car->unk990.z *= car->unk8F4 / 0.6f;
                }
            }
        }
        if (car->unk904 == 0.0f) {
            if (car->unkA3C == 1 && car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 &&
                ((D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)&car->mtx.m[1][0]) > 0.f)
                     ? D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)&car->mtx.m[1][0])
                     : -D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)&car->mtx.m[1][0])) < 0.2f) {
                if (car->unkA40[0].type == 4 && steer < 0.0f) {
                    if (car->unk990.z > 0.0f) {
                        car->unk990.z = 0.0f;
                    }
                    if (car->vel.x > 0.0f) {
                        car->vel.x = 0.0f;
                    }
                    if (torque->z > 0.0f) {
                        torque->z = 0.0f;
                    }
                    if (force->x > 0.0f) {
                        force->x = 0.0f;
                        flag = 1;
                    }
                    car->unk904 += D_80025CF0.unk80;
                } else if (car->unkA40[0].type == 5 && steer > 0.0f) {
                    if (car->unk990.z < 0.0f) {
                        car->unk990.z = 0.0f;
                    }
                    if (car->vel.x < 0.0f) {
                        car->vel.x = 0.0f;
                    }
                    if (torque->z < 0.0f) {
                        torque->z = 0.0f;
                    }
                    if (force->x < 0.0f) {
                        force->x = 0.0f;
                        flag = 1;
                    }
                    car->unk904 += D_80025CF0.unk80;
                } else {
                    car->unk904 = 0.0f;
                }
            } else if (car->unkA3C == 2) {
                if (car->unkA40[0].unk20 != 1 && car->unkA40[0].unk20 != 2 && car->unkA40[1].unk20 != 1 &&
                    car->unkA40[1].unk20 != 2) {
                    if ((car->unkA40[0].type == 4 && car->unkA40[1].type == 6) ||
                        (car->unkA40[0].type == 6 && car->unkA40[1].type == 4)) {
                        if (steer < 0.0f) {
                            if (car->unk990.z > 0.0f) {
                                car->unk990.z = 0.0f;
                            }
                            if (car->vel.x > 0.0f) {
                                car->vel.x = 0.0f;
                            }
                            if (torque->z > 0.0f) {
                                torque->z = 0.0f;
                            }
                            if (force->x > 0.0f) {
                                force->x = 0.0f;
                                flag = 1;
                            }
                            car->unk904 += D_80025CF0.unk80;
                        }
                    } else if (((car->unkA40[0].type == 7 && car->unkA40[1].type == 5) ||
                                (car->unkA40[0].type == 5 && car->unkA40[1].type == 7)) &&
                               steer > 0.0f) {
                        if (car->unk990.z < 0.0f) {
                            car->unk990.z = 0.0f;
                        }
                        if (car->vel.x < 0.0f) {
                            car->vel.x = 0.0f;
                        }
                        if (torque->z < 0.0f) {
                            torque->z = 0.0f;
                        }
                        if (force->x < 0.0f) {
                            force->x = 0.0f;
                            flag = 1;
                        }
                        car->unk904 += D_80025CF0.unk80;
                    }
                }
            } else {
                car->unk904 = 0.0f;
            }
            if (flag != 0) {
                D_80025BFC->unkB0(&car->mtx, out, force);
            }
        } else {
            pl = car->player;
            s = -((steer != 0.0f) ? ((steer >= 0.0f) ? 1.0f : -1.0f) : 0.0f);
            D_80025C04->mul(&seg.p1, (Vec3F *)&car->mtx, -s * car->params->unkA4.x);
            D_80025C04->mul(&seg.p0, (Vec3F *)&car->mtx, 3.0f * s * car->params->unkA4.x);
            D_80025C04->add(&seg.p1, &seg.p1, (Vec3F *)&car->mtx.m[3][0]);
            D_80025C04->add(&seg.p0, &seg.p0, (Vec3F *)&car->mtx.m[3][0]);
            seg.flags = 1;
            if (D_80025C6C->unkA8(&seg.p0, 9, pl->unk64, pl->dobj, &hit) != 0 &&
                D_80025C04->dot(&hit.normal, &car->unk9E4) < car->unk8C4) {
                if (((D_80025C04->dot(&hit.normal, (Vec3F *)&car->mtx.m[1][0]) > 0.f)
                         ? D_80025C04->dot(&hit.normal, (Vec3F *)&car->mtx.m[1][0])
                         : -D_80025C04->dot(&hit.normal, (Vec3F *)&car->mtx.m[1][0])) < 0.2f &&
                    ((car->vel.x - car->params->unkBC.y * car->unk990.z) * steer < 0.0f ||
                     car->unk990.z * steer > 0.0f)) {
                    car->unk904 += D_80025CF0.unk80;
                } else {
                    car->unk904 = 0.0f;
                }
            } else {
                car->unk904 = 0.0f;
            }
        }
        if (car->unk904 > 0.0f) {
            v = -((steer != 0.0f) ? ((steer >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * 1.5f;
            if (car->unk904 < 0.6f) {
                v *= car->unk904 / 0.6f;
            }
            if (car->unk990.z * v < 0.0f || ((v > 0.f) ? v : -v) > ((car->unk990.z > 0.f) ? car->unk990.z : -car->unk990.z)) {
                car->unk990.z = v;
            }
            d = car->params->unkBC.y * car->unk990.z;
            if ((car->vel.x - d) * steer < 0.0f) {
                car->vel.x = d;
            }
        }
    } else {
        car->unk8E4 = 0.0f;
        car->unk8F4 = 0.0f;
        car->unk904 = 0.0f;
    }
}
//@ func_motn_14430
void func_motn_14430(Car *car, f32 throttle) {
    CarParams *p;

    p = car->params;
    if (((car->vel.y > 0.0f) ? car->vel.y : -car->vel.y) < 17.8816f) {
        return;
    }
    if (car->unk10E0 < 3) {
        return;
    }
    if (car->unkA3C == 1 &&
        ((D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)car->mtx.m[1]) > 0.0f) ? D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)car->mtx.m[1]) : -D_80025C04->dot(&car->unkA40[0].normal, (Vec3F *)car->mtx.m[1])) < 0.2f &&
        D_80025C04->dot(&car->unkA40[0].normal, &car->unk9E4) < car->unk8C4) {
        if (((car->unkA40[0].type == 4 || car->unkA40[0].type == 6) && throttle >= 0.0f) ||
            ((car->unkA40[0].type == 5 || car->unkA40[0].type == 7) && throttle <= 0.0f)) {
            car->vel.y *= 1.0f - p->unkA0;
        }
    } else if (car->unkA3C == 2 && (D_80025C04->dot(&car->unkA40[0].normal, &car->unk9E4) < car->unk8C4 ||
                                    D_80025C04->dot(&car->unkA40[1].normal, &car->unk9E4) < car->unk8C4)) {
        if ((car->unkA40[0].type == 4 && car->unkA40[1].type == 6) || (car->unkA40[0].type == 6 && car->unkA40[1].type == 4)) {
            if (throttle >= 0.0f) {
                car->vel.y *= 1.0f - p->unkA0;
            }
        } else if (((car->unkA40[0].type == 7 && car->unkA40[1].type == 5) || (car->unkA40[0].type == 5 && car->unkA40[1].type == 7)) &&
                   throttle > 0.0f) {
            car->vel.y *= 1.0f - p->unkA0;
        }
    }
}
//@ func_motn_1475C
void func_motn_1475C(void) {
}
//@ func_motn_14764
void func_motn_14764(void) {
}
//@ func_motn_1476C
void func_motn_1476C(void) {
}
//@ func_motn_14774
void func_motn_14774(Car *car) {
    f32 k;
    f32 t;
    f32 x1;
    f32 x0;
    f32 v;
    f32 one;
    f32 zero;
    f32 center;
    f32 scale;

    one = 1.f;
    D_80025C34->unk0C(0.2f, 0.2f, 1.2f, one);
    D_80025C34->unk10(40, 191, 280, 200);
    k = D_80025C68->eval(&D_motn_D00328, car->unk6C4);
    center = 160.0f;
    scale = 120.0f;
    zero = 0.0f;
    v = k / 70.0f;
    v = scale * v;
    x0 = center - v;
    x1 = v + center;
    D_80025C34->unk0C(one, zero, zero, one);
    D_80025C34->unk10(x0, 192, x1, 199);
    t = car->unk6D4;
    v = D_80025C68->eval(&D_motn_D0065C, t) * k / 70.0f;
    if (v > zero) {
        x0 = center;
        x1 = scale * v + center;
    } else {
        x1 = center;
        x0 = scale * v + center;
    }
    D_80025C34->unk0C(zero, one, zero, one);
    D_80025C34->unk10(x0, 193, x1, 198);
    x1 = car->unk694 / 70.0f;
    if (x1 > zero) {
        x0 = center;
        x1 = scale * x1 + center;
    } else {
        x0 = scale * x1 + center;
        x1 = center;
    }
    D_80025C34->unk0C(zero, zero, one, one);
    D_80025C34->unk10(x0, 194, x1, 197);
    D_80025C34->unk0C(one, one, one, one);
    v = t * one;
    x1 = scale * v + center + 1.0f;
    D_80025C34->unk10(x1 - 2.0f, 189, x1, 202);
}
//@ func_motn_14A68
void func_motn_14A68(s32 arg0) {
}
//@ func_motn_14A70
void func_motn_14A70(Car *car) {
    Player *pl;

    pl = car->player;
    D_80025C78->unkCC(&D_motn_B00030);
    D_80025C78->unk08(&D_motn_B00030, 0x6B, 0x7FFF, D_80025C78->unk48() * 0.8f, 1.0f);
    car->unk690 = D_motn_D00010;
    D_80025CE8->unk04(pl->idx, 0.4f, 2.0f, 0.0f);
    D_80025CE8->unk04(pl->idx, 0.7f, 0.5f, 0.5f);
    D_80025CE8->unk04(pl->idx, 1.0f, 0.5f, 1.0f);
    D_motn_B00004->unk14(pl->anim, 0xA, 1, 0);
}
//@ func_motn_14BB0
void func_motn_14BB0(Car *car, IsctHit *hit) {
    u32 id;
    u32 part;
    f32 spd;
    f32 imp;
    Mtx4F m;
    Mtx4F inv;
    Vec3F rel;
    Vec3F lp;
    Vec3F ln;
    s32 id2;
    f32 h;
    Vec3F e;
    Vec3F n;
    Player *pl;
    f32 vol;
    f32 s;
    f32 c;
    f32 d;
    Vec3F axis;
    Mtx4F rot;
    Mtx4F tmp;

    pl = car->player;
    D_80025C78->unkCC(&D_motn_B00018);
    id = hit->unk0C & 0xFFFFFF;
    part = (u32)hit->unk0C >> 24;
    D_80025C1C->unk80(id, part, &m);
    D_80025BFC->unk38(&inv, &m);
    D_80025C04->cross(&rel, &car->unk990, &hit->point);
    D_80025C04->add(&rel, &rel, &car->vel);
    spd = -D_80025C04->dot(&rel, &hit->unk40);
    D_80025BFC->unkB0(&car->mtx, &rel, &rel);
    imp = spd * D_80025CF0.unk80 * (1.0f - hit->t);
    D_80025BFC->unk48(&inv, &lp, &hit->pos);
    D_80025BFC->unkB0(&inv, &ln, &hit->normal);
    D_80025C04->mul(&ln, &ln, -imp);
    D_80025C04->add(&ln, &ln, &lp);
    hit->unk30 = 3.0f;
    D_80025C04->mul(&e, (Vec3F *)m.m[2], 3.0f);
    D_80025C04->add(&e, &e, (Vec3F *)m.m[3]);
    D_80025C6C->unkA4(&id2, &h, &n, 2, &e, pl->unk64);
    if (spd < 0.0f || hit->unk30 < D_80025C04->length(&ln) ||
        e.z - h < car->params->unk10 + car->unk6FC) {
        e.z = h + 0.1f;
        D_80025C04->sub(&e, &e, (Vec3F *)m.m[3]);
        D_80025C04->normal((Vec3F *)m.m[2], &e);
        if (D_80025C04->dot(&rel, (Vec3F *)m.m[1]) < 0.0f) {
            D_80025C04->cross((Vec3F *)m.m[0], &n, (Vec3F *)m.m[2]);
        } else {
            D_80025C04->cross((Vec3F *)m.m[0], (Vec3F *)m.m[2], &n);
        }
        D_80025C04->normal((Vec3F *)m.m[0], (Vec3F *)m.m[0]);
        D_80025C04->cross((Vec3F *)m.m[1], (Vec3F *)m.m[2], (Vec3F *)m.m[0]);
        D_80025C04->normal((Vec3F *)m.m[1], (Vec3F *)m.m[1]);
        D_80025C1C->unk9C(id, D_80025C1C->unkA0(id) & ~1);
    } else {
        D_80025C04->normal(&ln, &ln);
        c = ln.z;
        s = D_80025C2C->sqrtF(1.0f - c * c);
        d = D_80025C2C->sqrtF(ln.x * ln.x + ln.y * ln.y);
        axis.x = -ln.y / d;
        axis.y = ln.x / d;
        axis.z = 0.0f;
        D_80025BFC->unk64(&rot, &axis, s, c);
        D_80025BFC->unk40(&tmp, &rot);
        D_80025BFC->unkBC(&tmp, &m, &tmp);
        D_80025BFC->unk10(&m, &tmp);
    }
    D_80025C1C->unk78(id, part, &m);
    D_80025C1C->unk7C(id, 3, 0);
    vol = ((spd > 0.0f) ? spd : -spd) * 0.025f;
    if (vol < 0.5f) {
        vol = 0.5f;
    } else if (vol > 1.f) {
        vol = 1.f;
    }
    D_80025C78->unk08(&D_motn_B00018, 0x2D, 0x7FFF, D_80025C78->unk48() * vol, 1.0f);
}
//@ func_motn_151CC
// The swinging gates. No variable for the new angle (`sign + D_motn_B000D8[i]` is written at
// each use and the optimiser keeps one register), and the bare `if (removed)` test
// (MEASURED).
void func_motn_151CC(void) {
    u16 i;
    u16 removed;
    u32 id;
    u32 part;
    f32 sign;
    f32 vel;
    f32 delta;
    Mtx4F m;

    removed = 0;
    for (i = 0; i < D_motn_D0002C; i++) {
        id = D_motn_B00098[i] & 0xFFFFFF;
        part = D_motn_B00098[i] >> 24;
        D_80025C1C->unk80(id, part, &m);
        sign = (D_motn_B000B8[i] != 0.0f) ? ((D_motn_B000B8[i] >= 0.0f) ? 1.0f : -1.0f) : 0.0f;
        vel = D_motn_B000B8[i] + D_80025C2C->sqrtF(1.0f - m.m[2][2] * m.m[2][2]) * (2.0f * sign * D_80025CF0.unk80);
        delta = (D_motn_B000B8[i] + vel) * 0.5f * D_80025CF0.unk80;
        sign = (delta > 0) ? delta : -delta;
        if (sign + D_motn_B000D8[i] < 1.5707963f) {
            if (removed) {
                D_motn_B000B8[i - removed] = vel;
                D_motn_B000D8[i - removed] = sign + D_motn_B000D8[i];
                D_motn_B00098[i - removed] = D_motn_B00098[i];
            } else {
                D_motn_B000B8[i] = vel;
                D_motn_B000D8[i] = sign + D_motn_B000D8[i];
            }
        } else {
            sign = (vel != 0.0f) ? ((vel >= 0.0f) ? 1.0f : -1.0f) : 0.0f;
            delta = (1.5707963f - D_motn_B000D8[i]) * sign;
            removed++;
            D_80025C1C->unk7C(id, 3, 0);
        }
        D_80025BFC->rotate(&m, delta, 'x');
        D_80025C1C->unk78(id, part, &m);
    }
    D_motn_D0002C -= removed;
}
//@ func_motn_154B8
void func_motn_154B8(Car *car, u32 soid, Vec3F *point) {
    u32 id;
    f32 dot;
    u16 i;
    f32 speed;
    f32 vol;
    Vec3F v;
    Mtx4F m;

    D_80025C78->unkCC(&D_motn_B00020);
    for (i = 0; i < D_motn_D0002C; i++) {
        if (soid == D_motn_B00098[i]) {
            return;
        }
    }
    id = soid & 0xFFFFFF;
    D_80025C1C->unk80(id, soid >> 24, &m);
    D_80025BFC->unkB0(&car->mtx, &v, &car->vel);
    dot = D_80025C04->dot(&v, (Vec3F *)m.m[1]);
    speed = -dot;
    if (D_motn_D0002C < 8) {
        D_motn_B00098[D_motn_D0002C] = soid;
        D_motn_B000B8[D_motn_D0002C] = speed * 0.5f;
        D_motn_B000D8[D_motn_D0002C] = 0.0f;
        D_motn_D0002C++;
    } else {
        D_motn_B00098[0] = soid;
        D_motn_B000B8[0] = speed * 0.5f;
        D_motn_B000D8[0] = 0.0f;
    }
    D_80025C1C->unk9C(id, D_80025C1C->unkA0(id) & ~1);
    vol = ((speed > 0.0f) ? speed : -speed) * 0.025f;
    if (vol < 0.5f) {
        vol = 0.5f;
    } else if (vol > 1.f) {
        vol = 1.f;
    }
    D_80025C78->unk08(&D_motn_B00020, 0x3D, 0x7FFF, D_80025C78->unk48() * vol, 1.0f);
}
//@ func_motn_15724
s32 func_motn_15724(Car *car, f32 angle) {
    s32 ret;
    f32 limit;
    f32 prev;
    f32 x;
    f32 sum;

    prev = car->unk67C;
    x = D_80025C2C->sinF(angle) * car->unk6C4;
    car->unk67C = angle - car->unk674;
    limit = D_80025C68->eval(&D_motn_D001E0, car->unk6C4);
    ret = 0;
    if (x < 0.0f) {
        x = 0.0f;
    } else if (limit < x) {
        x = limit;
    }
    sum = (car->unk67C + prev) * 57.29578f + x;
    if (car->params->unkEC + limit < sum) {
        ret = 1;
        car->unk67C = -90.0f;
        return ret;
    }
    return ret;
}
//@ func_motn_15828
f32 func_motn_15828(f32 x, s32 which) {
    Graph *g;

    if (which != 0) {
        g = &D_motn_D00328;
    } else {
        g = &D_motn_D003CC;
    }
    return D_80025C68->eval(g, x);
}
//@ func_motn_15870
u16 func_motn_15870(Car *car) {
    return car->unk70C;
}
//@ func_motn_15878
void func_motn_15878(void) {
    if (D_80025CF0.unk20 != 0) {
        D_80025C78->unk44(D_80025CF0.unk20);
        switch ((s32)(D_80025C2C->randF() * 4.0f)) {
            case 0:
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                if (D_motn_D00020 != 0) {
                    D_motn_B00070 = D_80025C78->unk0C(0xEA, 0x7FFF, D_80025C78->unk4C(), 500000);
                    D_motn_D00020 = 0;
                }
                break;
        }
    }
}
//@ func_motn_15954
void func_motn_15954(void) {
    if (D_80025CF0.unk20 != 0) {
        D_80025C78->unk44(D_80025CF0.unk20);
        switch ((s32)(D_80025C2C->randF() * 4.0f)) {
            case 0:
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                if (D_motn_D00024 != 0) {
                    D_motn_B00071 = D_80025C78->unk0C(0xF0, 0x7FFF, D_80025C78->unk4C() * 0.9f, 500);
                    D_motn_D00024 = 0;
                }
                break;
        }
    }
}
//@ func_motn_15A3C
void func_motn_15A3C(Car *car) {
    s32 i;
    s32 battle;

    if (car->unk10E0 == 0) {
        battle = D_80025CF0.unk44 == 6;
        for (i = 0; i < car->unkA3C; i++) {
            if ((car->unkA40[i].type >= 8 && car->unkA40[i].type < 12) ||
                (car->unkA40[i].type < 4 && !battle && car->unk9D8.z >= 0.0f)) {
                D_80025C04->mul(&car->unk9D8, &car->unk9D8, 1.0f - D_motn_D00014);
            }
        }
    }
}

// the module descriptor: the interface table's size and the entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(MotnInterface *);
} D_motn_D009F0 = { 0x58, 0, func_motn_00000 };

// caranim.o: the car animation (cara): creates each car's display object, wheels, driver and
// shadow, sets the body colour, animates suspension, wheel spin and steering, emits wheel
// particles (skid marks, spray, sparks) and exhaust, and holds the surface and colour tables
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

// a colour as four 8-bit unsigned bit fields
typedef struct {
    u32 r : 8;
    u32 g : 8;
    u32 b : 8;
    u32 a : 8;
} Rgba;

typedef union {
    f32 m[4][4];
} Mtx4F;

// a colour as four bytes
typedef struct {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Color8;

// a surface type: grip and particle behaviour of a ground material
typedef struct {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s16 unkC;
    /* 0x0E */ s16 unkE;
    /* 0x10 */ s16 type;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ char *name;
} Surface; // size = 0x1C

// a spark particle (sparks.o), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ Vec3F pos;
} Spark;

// a wheel's ground contact (motion.o), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[2];
    /* 0x002 */ u16 unk2;
    /* 0x004 */ u8 pad4[0x14 - 0x4];
    /* 0x014 */ f32 unk14;
    /* 0x018 */ f32 unk18;
    /* 0x01C */ u8 pad1C[0x30 - 0x1C];
    /* 0x030 */ Vec3F pos;
    /* 0x03C */ u8 pad3C[0x48 - 0x3C];
    /* 0x048 */ f32 unk48;
    /* 0x04C */ u8 pad4C[0xDC - 0x4C];
    /* 0x0DC */ s32 unkDC;
    /* 0x0E0 */ s32 unkE0;
    /* 0x0E4 */ u8 padE4[4];
    /* 0x0E8 */ s32 unkE8;
    /* 0x0EC */ s32 unkEC;
    /* 0x0F0 */ u8 padF0[0x12C - 0xF0];
    /* 0x12C */ u16 surface;
    /* 0x12E */ u8 pad12E[2];
} CarContact; // size = 0x130

// a car model: display models, wheel positions and exhaust
typedef struct {
    /* 0x00 */ s32 models[3];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 tex[2];
    /* 0x18 */ Vec3F wheels[4];
    /* 0x48 */ s32 parts[4];
    /* 0x58 */ s32 unk58;
    /* 0x5C */ f32 unk5C;
    /* 0x60 */ f32 unk60;
    /* 0x64 */ f32 unk64;
    /* 0x68 */ char *name;
} CarModel; // size = 0x6C

// a UVMD model file, fields used here
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s32 flags;
    /* 0x08 */ u8 pad8[0x18 - 0x8];
} ModelPrim; // size = 0x18

typedef struct {
    /* 0x00 */ ModelPrim *prims;
    /* 0x04 */ u8 count;
    /* 0x05 */ u8 pad5[0x2C - 0x5];
} ModelPart; // size = 0x2C

typedef struct {
    /* 0x00 */ ModelPart *parts;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ u8 count;
    /* 0x09 */ u8 pad9[3];
} ModelLod; // size = 0xC

typedef struct {
    /* 0x00 */ ModelLod *lods;
    /* 0x04 */ u8 count;
} ModelData;

// the car's definition (motion.o), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ f32 unk4;
    /* 0x08 */ u8 pad8[0x10 - 0x8];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 pad14[0xD4 - 0x14];
    /* 0xD4 */ Vec3F unkD4;
} CarDef;

// the car's physics object (motion.o), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x62C];
    /* 0x62C */ Mtx4F unk62C;
    /* 0x66C */ u8 pad66C[0x708 - 0x66C];
    /* 0x708 */ CarDef *def;
} Car;

// a player (plyr.o)
typedef struct {
    /* 0x00 */ Car *car;
    /* 0x04 */ u8 pad4[0x64 - 0x4];
    /* 0x64 */ s32 unk64;
} Player;

// the car's animation state
typedef struct {
    /* 0x000 */ Player *player;
    /* 0x004 */ struct Camera *cam;
    /* 0x008 */ s32 dobj;
    /* 0x00C */ s32 index;
    /* 0x010 */ s32 unk10;
    /* 0x014 */ u8 pad14[0x24 - 0x14];
    /* 0x024 */ u8 unk24;
    /* 0x025 */ u8 unk25;
    /* 0x026 */ u8 pad26[2];
    /* 0x028 */ f32 unk28;
    /* 0x02C */ f32 unk2C;
    /* 0x030 */ s32 unk30;
    /* 0x034 */ s32 unk34;
    /* 0x038 */ u8 pad38[0x3C - 0x38];
    /* 0x03C */ Mtx4F partMtx[8];
    /* 0x23C */ u8 unk23C;
    /* 0x23D */ u8 unk23D;
    /* 0x23E */ u8 unk23E;
    /* 0x23F */ u8 unk23F;
    /* 0x240 */ u8 unk240;
    /* 0x241 */ u8 unk241;
    /* 0x242 */ u8 unk242;
    /* 0x243 */ u8 unk243;
    /* 0x244 */ u8 unk244;
    /* 0x245 */ u8 unk245;
    /* 0x246 */ u8 unk246;
    /* 0x247 */ u8 pad247;
    /* 0x248 */ s32 light;
    /* 0x24C */ f32 unk24C;
    /* 0x250 */ s32 unk250;
    /* 0x254 */ s32 unk254;
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 shadow;
    /* 0x260 */ Mtx4F unk260;
    /* 0x2A0 */ s32 unk2A0[4];
    /* 0x2B0 */ s32 unk2B0[4];
    /* 0x2C0 */ Spark *sparks[4];
    /* 0x2D0 */ s32 skids[4];
    /* 0x2E0 */ s32 sprays[4];
    /* 0x2F0 */ s32 wheels[4];
    /* 0x300 */ s32 rgb[3];
    /* 0x30C */ s32 rgbDir[3];
    /* 0x318 */ Mtx4F mtx;
    /* 0x358 */ Mtx4F unk358;
    /* 0x398 */ f32 *unk398;
    /* 0x39C */ CarContact *unk39C;
    /* 0x3A0 */ Car *unk3A0;
    /* 0x3A4 */ s32 unk3A4;
    /* 0x3A8 */ f32 unk3A8;
    /* 0x3AC */ Vec3F unk3AC;
    /* 0x3B8 */ Vec3F unk3B8;
    /* 0x3C4 */ Vec3F unk3C4;
    /* 0x3D0 */ f32 unk3D0;
    /* 0x3D4 */ f32 unk3D4;
    /* 0x3D8 */ f32 unk3D8;
    /* 0x3DC */ Vec3F unk3DC;
    /* 0x3E8 */ f32 unk3E8;
    /* 0x3EC */ f32 unk3EC;
    /* 0x3F0 */ u16 unk3F0;
    /* 0x3F2 */ u16 unk3F2;
    /* 0x3F4 */ s16 unk3F4;
    /* 0x3F6 */ s16 unk3F6;
    /* 0x3F8 */ f32 unk3F8;
    /* 0x3FC */ f32 unk3FC;
    /* 0x400 */ f32 unk400;
    /* 0x404 */ s32 color;
    /* 0x408 */ s32 model;
    /* 0x40C */ s32 curColor;
    /* 0x410 */ s32 curModel;
    /* 0x414 */ f32 unk414;
    /* 0x418 */ f32 unk418;
    /* 0x41C */ f32 unk41C;
    /* 0x420 */ f32 unk420;
    /* 0x424 */ f32 unk424;
    /* 0x428 */ f32 unk428;
    /* 0x42C */ f32 unk42C;
    /* 0x430 */ f32 unk430;
    /* 0x434 */ f32 unk434;
    /* 0x438 */ f32 unk438;
    /* 0x43C */ f32 unk43C;
    /* 0x440 */ f32 unk440;
    /* 0x444 */ f32 unk444;
    /* 0x448 */ f32 unk448;
    /* 0x44C */ f32 unk44C;
    /* 0x450 */ f32 unk450;
    /* 0x454 */ f32 unk454;
    /* 0x458 */ f32 unk458;
} CarAnim; // size = 0x45C

// a camera (cam.o), fields used here
typedef struct Camera {
    /* 0x000 */ s16 chan;
    /* 0x002 */ u8 pad2[0x220 - 0x2];
    /* 0x220 */ s32 unk220;
} Camera;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ u8 pad28[0x34 - 0x28];
    /* 0x0034 */ s32 unk34;
    /* 0x0038 */ u8 pad38[0x80 - 0x38];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86;
    /* 0x0088 */ u8 pad88[0x90 - 0x88];
    /* 0x0090 */ s32 unk90;
    /* 0x0094 */ u8 pad94[0xA4 - 0x94];
    /* 0x00A4 */ s32 unkA4;
    /* 0x00A8 */ u8 padA8[0xC0 - 0xA8];
    /* 0x00C0 */ s32 unkC0;
    /* 0x00C4 */ u8 padC4[0x174 - 0xC4];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178[0x6F74 - 0x178];
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6FA7 - 0x6F78];
    /* 0x6FA7 */ u8 unk6FA7;
    /* 0x6FA8 */ u8 unk6FA8;
    /* 0x6FA9 */ u8 unk6FA9;
} GameState;

// interface tables of the modules called here
typedef struct {
    void *unk00;
    s32 (*unk04)(s32 chan, s32 prop, ...);
} ChanInterface;

typedef struct {
    void *unk00[0x10 / 4];
    s32 (*add)(s32 list, void (*fn)(s32), s32 before, s32 prio);
} CbckInterface;

typedef struct {
    void *unk00[0x10 / 4];
    s32 (*unk10)(s32 id);
    void *unk14[(0x3C - 0x14) / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x4C - 0x40) / 4];
    void (*unk4C)(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 alpha);
    void *unk50[(0x6C - 0x50) / 4];
    u16 *(*unk6C)(void);
    void *unk70;
    void (*unk74)(void);
} GmgrInterface;

typedef struct {
    void *unk00;
    void (*unk04)(void);
    void (*unk08)(void);
} TanmInterface;

typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 id, s32 model);
    void (*unk14)(s32 id, s32 model);
    s32 (*unk18)(s32 id);
    void (*props)(s32 id, ...);
    void (*getProps)(s32 id, ...);
    void (*unk24)(s32 id, s32 part, Mtx4F *src);
    void (*unk28)(s32 id, s32 part, Mtx4F *dst);
    void *unk2C;
    void (*unk30)(s32 id, s32 flags);
    void *unk34;
    void (*unk38)(s32 id, s32 flags);
    s32 (*create)(void);
    void *unk40[(0x5C - 0x40) / 4];
    void (*unk5C)(s32 id, s32 arg1, s32 arg2, s32 arg3);
} DobjInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *m);
    void (*mul)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
    void *unk24;
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[(0x48 - 0x34) / 4];
    void (*transform)(Mtx4F *m, Vec3F *dst, Vec3F *src);
} FmtxInterface;

typedef struct {
    void *unk00[0x8 / 4];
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
    void *unk3C[(0x44 - 0x3C) / 4];
    s32 (*unk44)(Vec3F *v);
} FvecInterface;

typedef struct {
    void *unk00[0x8 / 4];
    f32 (*sin)(f32 x);
    void *unk0C[(0x24 - 0xC) / 4];
    f32 (*atan2)(f32 y, f32 x);
    void *unk28[(0x34 - 0x28) / 4];
    f32 (*randF)(void);
} MathInterface;

typedef struct {
    void *unk00[0xC / 4];
    f32 (*unk0C)(f32 target, f32 cur, f32 rate);
    void *unk10[(0x60 - 0x10) / 4];
    f32 (*unk60)(f32 angle);
    void *unk64[(0xD0 - 0x64) / 4];
    void (*unkD0)(s32 tex, char *name, f32 value);
    void *unkD4[(0x104 - 0xD4) / 4];
    // func_misc_038D8 returns s32 (misc.c); with `void` the tuning panel's D_cara_B00004 test
    // loaded into $v0 instead of the ROM's $v1 (func_cara_01564, measured)
    s32 (*unk104)(s32 win, char *label, s32 type, f32 min, f32 max, void *value, s32 *field);
    void *unk108[(0x120 - 0x108) / 4];
    f32 (*unk120)(void);
} MiscInterface;

typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(void);
    void (*unk20)(s32 light);
} LghtInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*color)(f32 r, f32 g, f32 b, f32 a);
} GeomInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*set)(s32 flags);
    void (*clear)(s32 flags);
    void (*texture)(s32 tex);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(ModelPrim *prim, s32 tex1, s32 tex0);
    void *unk28[(0x50 - 0x28) / 4];
    void (*push)(void);
    void (*pop)(void);
    void *unk58;
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1);
} StatInterface;

typedef struct {
    void *unk00[0x30 / 4];
    Camera **cur;
} CammInterface;

typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 id);
    void *unk0C;
    void (*unk10)(s32 slot, Mtx4F *m);
    void (*setProps)(s32 slot, ...);
    void (*get)(s32 slot, ...);
    void *unk1C[(0x28 - 0x1C) / 4];
    void (*unk28)(s32 slot);
    void (*unk2C)(s32 slot);
    void *unk30[(0x3C - 0x30) / 4];
    void (*unk3C)(s32 slot, f32 *values, s16 count);
} UpfxInterface;

typedef struct {
    void *unk00[0xC / 4];
    Spark *(*unk0C)(s32 arg);
    s32 (*unk10)(Spark *spark, Mtx4F *m);
} SparInterface;

typedef struct {
    void *unk00[0x84 / 4];
    void (*unk84)(s32 menu, s32 win);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16 id);
    void (*unk9C)(s32 win, char *title);
    void *unkA0[(0xC4 - 0xA0) / 4];
    void (*setName)(s32 field, char *name);
    void *unkC8[(0xD0 - 0xC8) / 4];
    void (*unkD0)(s32 field, void (*cb)(s32));
    void *unkD4[(0xE4 - 0xD4) / 4];
    void (*unkE4)(s32 field, char **list);
} GuiInterface;

typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(void);
    void (*unk0C)(s32 skid);
    void (*unk10)(s32 skid, Vec3F *pos, Vec3F *dir, Color8 *col, f32 strength, s32 mode, f32 size);
} SkidInterface;

typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 type);
    void (*unk0C)(s32 spray, s32 fade);
    void (*unk10)(s32 spray, Vec3F *pos, Vec3F *dir);
} SpryInterface;

typedef struct {
    void *unk00;
    s32 (*unk04)(CarAnim *anim);
    void *unk08;
    void (*unk0C)(s32 shadow, void *light);
    void (*unk10)(s32 shadow, void *light, s32 arg2);
    void (*unk14)(s32 shadow, s32 chan);
} ShadInterface;

typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 index);
} CaudInterface;

typedef struct {
    void *unk00[0x30 / 4];
    void (*unk30)(s32 track, s32 poly, u8 *r, u8 *g, u8 *b);
    void *unk34[(0x54 - 0x34) / 4];
    void (*unk54)(s32 track, s32 poly, s32 arg2, s32 arg3, u8 *r, u8 *g, u8 *b, u8 *depth);
} TerrInterface;

// the current scene (scene.o), fields used here
typedef struct {
    u8 pad0[0x2C];
} SceneLight;

typedef struct {
    /* 0x00 */ s8 pad0[8];
    /* 0x08 */ s8 unk8;
    /* 0x09 */ s8 pad9[0x28 - 0x9];
    /* 0x28 */ SceneLight lights[4];
} Scene;

typedef struct {
    void *unk00[0x2C / 4];
    Scene *cur;
} ScenInterface;

typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(Vec3F *pos, s32 light);
    void *unk14;
    void (*unk18)(s32 index, s32 arg1, s32 light);
    void (*unk1C)(s32 arg1, s32 light);
} LightInterface;

// a texture from uvFtGetData('UVTX', ...), fields used here
typedef struct {
    u8 pad0[0xC];
    u16 *pixels;
} UvTexture;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00[0x24 / 4];
    u16 *(*unk24)(void);
} TextInterface;

// interface table of this module
typedef struct {
    void (*unload)(void);
    CarAnim *(*create)(Player *player, s32 dobj, void *cam);
    void (*unk08)(CarAnim *anim);
    void (*unk0C)(CarAnim *anim);
    void (*update)(CarAnim *anim);
    void (*set)(CarAnim *anim, ...);
    void (*unk18)(CarAnim *anim, s32 arg1);
    void (*unk1C)(CarAnim *anim, s32 arg1);
    void (*unk20)(CarAnim *anim, s32 arg1);
    void (*unk24)(s32 menu);
    void (*unk28)(s32 arg0);
    Surface *(*surface)(s32 id);
    void (*colors)(s32 color, u8 *r, u8 *g, u8 *b);
    void (*unk34)(s32 chan);
    char *(*colorName)(s32 color);
    s32 (*find)(s32 dobj);
    s32 (*list)(CarAnim **out);
    s32 (*count)(void);
    void (*unk48)(s32 dobj, CarAnim *anim);
} CaraInterface;

extern ChanInterface *D_80025BDC;
extern CbckInterface *D_80025BE0;
extern TerrInterface *D_80025C1C;
extern DobjInterface *D_80025BEC;
extern FmtxInterface *D_80025BFC;
extern FvecInterface *D_80025C04;
extern GmgrInterface *D_80025C08;
extern TextInterface *D_80025C20; // uvtexture_rom.o
extern MathInterface *D_80025C2C;
extern GeomInterface *D_80025C34;
extern StatInterface *D_80025C44;
extern TanmInterface *D_80025C48;
extern LghtInterface *D_80025C50;
extern GuiInterface *D_80025C64;
extern UpfxInterface *D_80025C70;
extern CammInterface *D_80025C7C;
extern SkidInterface *D_80025C98; // skid.o
extern SpryInterface *D_80025C9C; // spray.o
extern SparInterface *D_80025CA0; // sparks.o
extern CaudInterface *D_80025CC4; // caraudio.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern LightInterface *D_80025C8C; // light.o
extern GameState D_80025CF0;

// the surface types, indexed by the terrain's surface id
Surface D_cara_D00000[30] = {
    { 1.0f, 1.0f, 0, 0, 0, 1, 0, 0, 1, 0, { 0, 0 }, "NONE" },
    { 1.0f, 1.0f, 1, 1, 1, 1, 1, 2, 1, 0, { 0, 0 }, "ROAD" },
    { 0.9f, 0.9f, 2, 2, 0, 1, 2, 2, 0, 0, { 0, 0 }, "DIRT" },
    { 1.0f, 0.97f, 3, 3, 0, 1, 3, 2, 0, 0, { 0, 0 }, "GRASS" },
    { 1.0f, 1.0f, 0, 0, 0, 0, 0, 1, 0, 0, { 0, 0 }, "WATER" },
    { 1.0f, 0.97f, 5, 0, 0, 1, 4, 1, 1, 0, { 0, 0 }, "DRIVEWATER" },
    { 1.0f, 0.95f, 4, 4, 0, 1, 12, 4, 0, 0, { 0, 0 }, "SNOW" },
    { 1.0f, 1.0f, 1, 1, 1, 1, 1, 2, 0, 0, { 0, 0 }, "ROCK" },
    { 1.0f, 1.0f, 0, 0, 1, 1, 0, 2, 0, 0, { 0, 0 }, "METAL" },
    { 0.9f, 1.0f, 0, 0, 0, 1, 0, 2, 0, 0, { 0, 0 }, "GLASS" },
    { 0.0f, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, { 0, 0 }, "SHADOW" },
    { 1.0f, 1.0f, 4, 4, 0, 1, 12, 4, 0, 1, { 0, 0 }, "DRIVABLESNOW" },
    { 0.85f, 1.0f, 1, 0, 0, 1, 5, 3, 0, 0, { 0, 0 }, "ICE" },
    { 1.0f, 1.0f, 2, 2, 0, 1, 2, 2, 1, 0, { 0, 0 }, "DIRTROAD" },
    { 1.0f, 1.0f, 3, 3, 0, 1, 3, 2, 1, 0, { 0, 0 }, "GRASSROAD" },
    { 1.0f, 1.0f, 1, 1, 0, 1, 6, 4, 1, 0, { 0, 0 }, "SNOWROAD" },
    { 1.0f, 1.0f, 1, 0, 0, 1, 5, 3, 1, 0, { 0, 0 }, "ICEROAD" },
    { 1.0f, 1.0f, 1, 5, 0, 1, 7, 2, 1, 0, { 0, 0 }, "LEAFROAD" },
    { 1.0f, 1.0f, 1, 0, 0, 1, 8, 6, 1, 0, { 0, 0 }, "WOODROAD" },
    { 1.0f, 1.0f, 1, 1, 1, 1, 1, 2, 1, 0, { 0, 0 }, "SIGN" },
    { 1.0f, 0.95f, 0, 1, 0, 1, 1, 2, 1, 0, { 0, 0 }, "LAVA" },
    { 1.0f, 1.0f, 1, 0, 0, 1, 9, 6, 1, 0, { 0, 0 }, "ROTTENWOOD" },
    { 1.0f, 1.0f, 1, 1, 0, 1, 10, 2, 1, 0, { 0, 0 }, "MARBLE" },
    { 1.0f, 1.0f, 1, 1, 0, 1, 11, 2, 1, 0, { 0, 0 }, "BRICK" },
    { 1.0f, 1.0f, 0, 0, 1, 1, 0, 7, 1, 0, { 0, 0 }, "CHAINLINK" },
    { 1.0f, 1.0f, 1, 1, 1, 1, 0, 8, 1, 0, { 0, 0 }, "CONCRETE" },
    { 1.0f, 1.0f, 0, 0, 0, 0, 0, 5, 1, 0, { 0, 0 }, "LEAVES" },
    { 1.0f, 0.9f, 6, 0, 0, 1, 0, 1, 1, 0, { 0, 0 }, "DRIVEPUDDLE" },
    { 1.0f, 1.0f, 1, 1, 1, 1, 1, 2, 1, 0, { 0, 0 }, "PARKINGMETER" },
    { 1.0f, 1.0f, 0, 0, 0, 0, 0, 0, 1, 0, { 0, 0 }, "NONCOLLIDE" },
};
f32 D_cara_D00348 = 0.08f;
f32 D_cara_D0034C = 0.0f;
f32 D_cara_D00350 = 5.0f;
u8 D_cara_D00354 = 0;
u8 D_cara_D00358 = 0;
ShadInterface *D_cara_D0035C = NULL; // shadow.o

// the car models, indexed by anim->model
CarModel D_cara_D00360[14] = {
    { { 0x56, 0x64, 0x68 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.4f, -0.52f, 0.18f, "BEETLE VIEWS" },
    { { 0x56, 0x64, 0x68 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.4f, -0.52f, 0.18f, "BEETLE" },
    { { 0x17F, 0x180, 0x181 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.4f, -0.52f, 0.18f, "BEETLE" },
    { { 0x182, 0x183, 0x184 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.4f, -0.52f, 0.18f, "BEETLE" },
    { { 0x58, 0x187, 0x188 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.3f, -0.52f, 0.18f, "BEETLE_ACCEL" },
    { { 0x5F, 0x18B, 0x18C }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.3f, -0.52f, 0.18f, "BEETLE_BOLT" },
    { { 0x69, 0x195, 0x196 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.3f, -0.52f, 0.18f, "BEETLE STRIPE" },
    { { 0x62, 0x191, 0x192 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.6f, -0.52f, 0.23f, "BEETLE_DAISY" },
    { { 0x65, 0x193, 0x194 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.2f, -0.45f, 0.22f, "BEETLE_RACER" },
    { { 0x57, 0x185, 0x186 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.15f, -0.52f, 0.24f, "BEETLE_ABD" },
    { { 0x5C, 0x189, 0x18A }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.6f, -0.52f, 0.23f, "BEETLE_ALIEN" },
    { { 0x61, 0x18F, 0x190 }, -1, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 1, 0.3f, -0.52f, 0.18f, "BEETLE_COP" },
    { { 0x59, 0x5A, 0x5B }, 5, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 0, 0.4f, -0.52f, 0.18f, "BEETLE_AI" },
    { { 0x60, 0x18D, 0x18E }, 5, { 0x13B, 0x13C },
      { { -0.096f, -1.647f, 0.963f }, { 0.096f, -1.647f, 0.963f }, { -0.635f, -1.832f, 0.729f }, { 0.635f, -1.832f, 0.729f } },
      { 1, 2, 3, 4 }, 0, 0.6f, -0.52f, 0.18f, "BEETLE_CHROME" },
};

// the body colours, 0xRRGGBB00
s32 D_cara_D00948[21] = {
    0xFF202000, 0xFFFF2000, 0x3026FF00, 0xB0FF5000, 0xFF982000, 0x20202000,
    0xFFFFFF00, 0x32103200, 0x8996FF00, 0x104B1000, 0xFF109600, 0x96969600,
    0x10B46E00, 0x82786900, 0xFF64FF00, 0x1096FF00, 0x50101400, 0x9610FF00,
    0x10106400, 0x32FFFF00, 0x50466400,
};

// the wheel positions for the particle emitters
Vec3F D_cara_D0099C[4] = {
    { 0.7f, 1.4f, -0.1f },
    { -0.7f, 1.4f, -0.1f },
    { 0.7f, -1.4f, -0.1f },
    { -0.7f, -1.4f, -0.1f },
};

// ten values func_cara_0358C passes to the particle effect interface (UPFX slot 0x3C)
f32 D_cara_D009CC[10] = { 0.5f, 0.6f, 0.7f, 0.9f, 1.3f, 1.5f, 1.6f, 1.9f, 2.0f, 2.3f };

// .bss in ROM order (D_cara_B00000 is not referred to by any function)
static s32 D_cara_B00000;
static CarAnim *D_cara_B00004;
static s32 D_cara_B00008;
static s32 D_cara_B0000C;
static s32 D_cara_B00010;
static CarAnim *D_cara_B00018[8];
static s32 D_cara_B00038;
static Surface D_cara_B00040;
static s32 D_cara_B0005C;
static s32 D_cara_B00060;
static f32 D_cara_B00068[4];
static f32 D_cara_B00078[4];
static f32 D_cara_B00088[4];
static f32 D_cara_B00098[4];
static f32 D_cara_B000A8[4];
static f32 D_cara_B000B8[4];
static f32 D_cara_B000C8[4];
static f32 D_cara_B000D8[4];
// the surface names for the tuning panel's list (func_cara_01564): a module-local symbol, so the
// two peeled stores of its copy loop are relative to .bss, share one `lui $at` and are scheduled
// copy 1 first, as in the ROM (with a global label each took its own `lui $at`)
static char *D_cara_B000E8[30];

void func_cara_00308(void);
CarAnim *func_cara_003AC(Player *player, s32 dobj, void *cam);
void func_cara_00788(CarAnim *anim);
void func_cara_007B0(CarAnim *anim);
void func_cara_00B08(CarAnim *anim);
void func_cara_00C8C(CarAnim *anim, ...);
void func_cara_01420(CarAnim *anim, s32 arg1);
void func_cara_01494(CarAnim *anim, s32 arg1);
void func_cara_0149C(CarAnim *anim, s32 arg1);
void func_cara_014A4(s32 arg0);
void func_cara_014DC(s32 arg0);
void func_cara_01564(s32 menu);
void func_cara_01AD0(s32 arg0);
Surface *func_cara_01BC8(s32 id);
void func_cara_01C04(s32 color, u8 *r, u8 *g, u8 *b);
void func_cara_01C54(CarAnim *anim);
void func_cara_01D6C(CarAnim *anim);
void func_cara_02FD4(CarAnim *anim);
void func_cara_039E0(s32 id, f32 *c0, f32 *c1);
s32 func_cara_0358C(s32 id, f32 scale, Rgba *rgba);
void func_cara_0371C(s32 slot, f32 *c0, f32 *c1, Rgba *rgba);
void func_cara_03A80(CarAnim *anim);
void func_cara_033F4(CarAnim *anim);
void func_cara_03BDC(CarAnim *anim);
void func_cara_04074(s32 arg0);
f32 func_cara_04224(s32 id, f32 *speed, s16 flag);
f32 func_cara_042C4(CarAnim *anim, s16 flag);
void func_cara_04568(CarAnim *anim);
void func_cara_04A40(CarAnim *anim);
void func_cara_04ACC(CarAnim *anim, CarModel *model, s32 chan);
void func_cara_04CA0(CarAnim *anim);
void func_cara_05194(s32 arg0);
void func_cara_05220(CarAnim *anim);
void func_cara_05304(CarAnim *anim, s32 view);
void func_cara_054B4(CarAnim *anim);
void func_cara_05910(CarAnim *anim);
void func_cara_05B24(s32 chan);
void func_cara_05B7C(s32 arg0);
void func_cara_05DE4(CarAnim *anim, s32 chan);
char *func_cara_05FE8(s32 color);
s32 func_cara_0603C(s32 dobj);
s32 func_cara_06094(CarAnim **out);
s32 func_cara_060E0(void);
void func_cara_060EC(CarAnim *anim);
void func_cara_06158(s32 dobj, CarAnim *anim);

void func_cara_00000(CaraInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_cara_00308;
    iface->unk28 = func_cara_01AD0;
    iface->create = func_cara_003AC;
    iface->surface = func_cara_01BC8;
    iface->unk08 = func_cara_00788;
    iface->colors = func_cara_01C04;
    iface->unk0C = func_cara_007B0;
    iface->unk34 = func_cara_05B24;
    iface->update = func_cara_00B08;
    iface->colorName = func_cara_05FE8;
    iface->set = func_cara_00C8C;
    iface->find = func_cara_0603C;
    iface->unk18 = func_cara_01420;
    iface->list = func_cara_06094;
    iface->unk1C = func_cara_01494;
    iface->count = func_cara_060E0;
    iface->unk20 = func_cara_0149C;
    iface->unk48 = func_cara_06158;
    iface->unk24 = func_cara_01564;
    D_cara_B00038 = 0;
    D_80025C98 = uvModuleGet('skid');
    D_80025C9C = uvModuleGet('spry');
    D_80025CA0 = uvModuleGet('spar');
    D_cara_D0035C = uvModuleGet('shad');
    uvFtAcquire('UVMD', 0x6C);
    uvFtAcquire('UVMD', 0x5E);
    uvFtAcquire('UVTX', 0xB5);
    uvFtAcquire('UVPX', 0xB);
    uvFtAcquire('UVPX', 0xD);
    uvFtAcquire('UVPX', 0xA);
    uvFtAcquire('UVPX', 0xE);
    uvFtAcquire('UVPX', 0xC);
    D_cara_B00040 = D_cara_D00000[D_cara_B00060];
    func_cara_039E0(0xB, D_cara_B00068, D_cara_B00078);
    func_cara_039E0(0xD, D_cara_B00088, D_cara_B00098);
    func_cara_039E0(0xA, D_cara_B000A8, D_cara_B000B8);
    func_cara_039E0(0xE, D_cara_B000C8, D_cara_B000D8);
    uvFtAcquire('UVTX', 0x1A7);
    if (D_80025CF0.unk24 >= 2) {
        func_cara_04074(0);
    }
    D_80025BE0->add(D_80025C08->unk10(1), func_cara_014A4, 0, 0);
}

void func_cara_00308(void) {
    if (D_80025C98 != NULL) {
        uvModuleRelease('skid');
        D_80025C98 = NULL;
    }
    if (D_80025C9C != NULL) {
        uvModuleRelease('spry');
        D_80025C9C = NULL;
    }
    if (D_80025CA0 != NULL) {
        uvModuleRelease('spar');
        D_80025CA0 = NULL;
    }
    if (D_cara_D0035C != NULL) {
        uvModuleRelease('shad');
        D_cara_D0035C = NULL;
    }
}

CarAnim *func_cara_003AC(Player *player, s32 dobj, void *cam) {
    CarAnim *anim;
    s32 i;

    anim = _uvMemAllocAlign8(sizeof(CarAnim));
    for (i = 0; i < 8; i++) {
        if (D_cara_B00018[i] == NULL) {
            D_cara_B00018[i] = anim;
            break;
        }
    }
    uvMemSet(anim, 0, sizeof(CarAnim));
    D_cara_B00038++;
    anim->index = i;
    anim->unk30 = 1;
    anim->unk34 = 1;
    anim->player = player;
    anim->dobj = dobj;
    anim->cam = cam;
    anim->unk430 = anim->unk434 = 0.5f;
    anim->unk438 = 0.2f;
    anim->unk43C = 0.15f;
    anim->unk440 = 0.17f;
    anim->unk444 = 0.1f;
    anim->unk450 = 0.10f;
    anim->unk3F6 = 0;
    anim->unk3F4 = 0;
    anim->unk246 = 0;
    anim->unk10 = 0;
    anim->unk458 = 0.5f;
    anim->unk28 = anim->unk2C = anim->unk3FC = anim->unk400 = 0.0f;
    anim->unk42C = anim->unk428 = anim->unk424 = 5.0f;
    anim->unk454 = 0.25f;
    anim->unk41C = 0.78539807f;
    anim->unk420 = 10.0f;
    anim->unk23C = 0;
    anim->unk244 = 1;
    anim->unk245 = 1;
    anim->unk23D = 0;
    anim->unk23E = 0;
    anim->unk23F = 0;
    anim->unk240 = 0;
    anim->unk241 = 0;
    anim->unk242 = 0;
    anim->unk243 = 0;
    anim->curModel = -1;
    anim->curColor = -1;
    anim->model = 0;
    anim->color = 0;
    anim->unk24 = 0;
    anim->unk3C4.x = 0.0f;
    anim->unk3C4.y = 0.0f;
    anim->unk3C4.z = 0.0f;
    D_80025BFC->identity(&anim->mtx);
    D_80025BFC->identity(&anim->unk358);
    anim->light = D_80025C50->unk1C();
    anim->unk250 = -1;
    anim->unk254 = -1;
    anim->unk24C = 3.0f;
    anim->unk258 = D_80025BEC->create();
    anim->shadow = 0;
    D_80025BFC->identity(&anim->unk260);
    for (i = 0; i < 4; i++) {
        anim->sparks[i] = NULL;
        anim->skids[i] = 0;
        anim->sprays[i] = 0;
        anim->unk2B0[i] = -1;
        anim->unk2A0[i] = 0;
        anim->wheels[i] = D_80025BEC->create();
        D_80025BEC->unk14(anim->wheels[i], 0x6C);
        D_80025BEC->unk38(anim->wheels[i], 1);
    }
    D_80025BEC->unk14(anim->unk258, 0x5E);
    D_80025BEC->unk38(anim->unk258, 3);
    D_80025BEC->props(anim->unk258, 4, func_cara_033F4, anim, 0);
    anim->rgb[2] = 0;
    anim->rgb[1] = 0;
    anim->rgb[0] = 0;
    anim->rgbDir[2] = 1;
    anim->rgbDir[1] = 1;
    anim->rgbDir[0] = 1;
    anim->unk39C = NULL;
    anim->unk3A4 = 0;
    anim->unk3A0 = NULL;
    anim->unk3A8 = 0.0f;
    anim->unk3D8 = 0.0f;
    anim->unk3D4 = 0.0f;
    anim->unk3D0 = 0.0f;
    anim->unk3F2 = 1;
    anim->unk3F0 = 1;
    if (D_cara_B00004 == NULL) {
        D_cara_B00004 = anim;
        func_cara_05194(0);
    }
    func_cara_00788(anim);
    D_80025BEC->props(anim->dobj, 4, func_cara_054B4, anim, 0);
    D_80025BEC->props(anim->dobj, 5, func_cara_05910, anim, 0);
    return anim;
}


void func_cara_00788(CarAnim *anim) {
    func_cara_007B0(anim);
    func_cara_00B08(anim);
}

void func_cara_007B0(CarAnim *anim) {
    s32 i;
    s32 c;
    s32 color;

    if (D_80025CF0.unk6F74 != 2) {
        switch (D_80025CF0.unk6FA7) {
            case 1:
                anim->model = 12;
                break;
            case 2:
                if (anim->model != 12) {
                    anim->model = 13;
                }
                break;
        }
    }
    if (anim->model != anim->curModel) {
        func_cara_04CA0(anim);
    }
    if (D_80025CF0.unk6F74 != 2 && D_80025CF0.unk6FA7 == 3) {
        D_80025BEC->props(anim->dobj, 3, D_cara_D00360[anim->curModel].parts[0], 0);
        D_cara_D00358 = 1;
    } else {
        D_80025BEC->props(anim->dobj, 2, D_cara_D00360[anim->curModel].parts[0], 0);
        D_cara_D00358 = 0;
    }
    if (D_80025CF0.unk6FA9 != 0 && D_80025CF0.unk6F74 != 2) {
        for (i = 0; i < 3; i++) {
            anim->rgb[i] += (s32)(10.0f * D_80025C2C->randF() * anim->rgbDir[i]);
            if (anim->rgb[i] >= 256) {
                anim->rgb[i] = 255;
                anim->rgbDir[i] = -1;
            } else if (anim->rgb[i] < 0) {
                anim->rgb[i] = 0;
                anim->rgbDir[i] = 1;
            }
        }
        c = ((anim->rgb[0] & 0xFF) << 24) | ((anim->rgb[1] & 0xFF) << 16) | ((anim->rgb[2] & 0xFF) << 8);
        D_80025BEC->unk5C(anim->dobj, c, c, 0);
    } else if (anim->color != anim->curColor) {
        color = anim->color;
        D_80025BEC->unk5C(anim->dobj, D_cara_D00948[color], D_cara_D00948[color], 0);
        anim->curColor = anim->color;
        if (anim == D_cara_B00004) {
            c = D_cara_D00948[color];
            D_cara_B00008 = (c >> 24) & 0xFF;
            D_cara_B0000C = (c >> 16) & 0xFF;
            D_cara_B00010 = (c >> 8) & 0xFF;
        }
    }
    if (anim->unk245 != 0) {
        func_cara_03BDC(anim);
    }
    if (anim->unk23F != 0) {
        func_cara_04568(anim);
    } else {
        D_80025BEC->unk24(anim->dobj, 0, &anim->mtx);
        D_80025BFC->copy(&anim->unk358, &anim->mtx);
    }
}
void func_cara_00B08(CarAnim *anim) {
    if (D_80025CF0.unk6F74 != 2) {
        func_cara_01C54(anim);
    }
    if (anim->unk241 != 0) {
        func_cara_04A40(anim);
    }
    if (anim->unk23D != 0 || anim->unk240 != 0) {
        func_cara_05220(anim);
    }
    if (anim->unk23D != 0) {
        func_cara_01D6C(anim);
    }
    if (anim->unk3A0 != NULL) {
        func_cara_02FD4(anim);
    }
    if (anim->unk240 != 0) {
        func_cara_03A80(anim);
    }
    if (D_cara_B00060 != D_cara_B0005C) {
        D_cara_B00060 = D_cara_B0005C;
        D_cara_B00040 = D_cara_D00000[D_cara_B00060];
    }
    D_cara_D00000[D_cara_B00060] = D_cara_B00040;
    anim->unk3F0 = anim->unk3F2;
}
void func_cara_00C8C(CarAnim *anim, ...) {
    va_list args;
    s32 i;
    u8 old;
    Vec3F *v;
    s16 tag;

    if (anim == NULL) {
        return;
    }
    va_start(args, anim);
    while (TRUE) {
        tag = va_arg(args, s32);
        switch (tag) {
            case 0:
                return;
            case 1:
                old = anim->unk23D;
                anim->unk23D = va_arg(args, s32);
                if (anim->unk23D != old) {
                    for (i = 0; i < 4; i++) {
                        if (anim->skids[i] != 0) {
                            D_80025C98->unk0C(anim->skids[i]);
                            anim->skids[i] = 0;
                        }
                        if (anim->sprays[i] != 0) {
                            D_80025C9C->unk0C(anim->sprays[i], 1);
                            anim->sprays[i] = 0;
                        }
                        if (anim->unk2B0[i] != -1) {
                            D_80025C70->unk2C(anim->unk2B0[i]);
                            anim->unk2B0[i] = -1;
                        }
                    }
                }
                break;
            case 3:
                if (anim->unk23F == 0) {
                    anim->unk10 = 0;
                }
                anim->unk23F = va_arg(args, s32);
                break;
            case 7:
                anim->unk243 = va_arg(args, s32);
                if (anim->unk243 != 0 && anim->shadow == 0) {
                    anim->shadow = D_cara_D0035C->unk04(anim);
                }
                break;
            case 15:
                D_80025BFC->copy(&anim->mtx, va_arg(args, Mtx4F *));
                if (D_80025CF0.unk90 != 0 && anim->unk3A0 != NULL) {
                    D_80025BFC->translate(&anim->mtx, anim->unk3A0->def->unkD4.x, anim->unk3A0->def->unkD4.y,
                                          anim->unk3A0->def->unkD4.z);
                }
                D_80025BEC->unk24(anim->dobj, 0, &anim->mtx);
                break;
            case 2:
                anim->unk23E = va_arg(args, s32);
                break;
            case 4:
                anim->unk240 = va_arg(args, s32);
                break;
            case 5:
                anim->unk241 = va_arg(args, s32);
                break;
            case 6:
                anim->unk242 = va_arg(args, s32);
                break;
            case 11:
                anim->unk39C = va_arg(args, CarContact *);
                break;
            case 12:
                anim->unk3A4 = va_arg(args, s32);
                break;
            case 13:
                anim->unk3A0 = va_arg(args, Car *);
                break;
            case 14:
                anim->unk3A8 = va_arg(args, f64);
                break;
            case 16:
                v = va_arg(args, Vec3F *);
                anim->unk3AC.x = v->x;
                anim->unk3AC.y = v->y;
                anim->unk3AC.z = v->z;
                break;
            case 17:
                v = va_arg(args, Vec3F *);
                anim->unk3B8.x = v->x;
                anim->unk3B8.y = v->y;
                anim->unk3B8.z = v->z;
                break;
            case 18:
                v = va_arg(args, Vec3F *);
                anim->unk3C4.x = v->x;
                anim->unk3C4.y = v->y;
                anim->unk3C4.z = v->z;
                break;
            case 19:
                anim->unk3D0 = va_arg(args, f64);
                break;
            case 20:
                anim->unk3D4 = va_arg(args, f64);
                break;
            case 21:
                anim->unk3D8 = va_arg(args, f64);
                break;
            case 22:
                anim->unk3E8 = va_arg(args, f64);
                break;
            case 23:
                v = va_arg(args, Vec3F *);
                anim->unk3DC.x = v->x;
                anim->unk3DC.y = v->y;
                anim->unk3DC.z = v->z;
                break;
            case 24:
                anim->unk3F2 = va_arg(args, s32);
                break;
            case 26:
                anim->unk3EC = va_arg(args, f64);
                break;
            case 27:
                anim->unk30 = va_arg(args, s32);
                break;
            case 28:
                anim->unk34 = va_arg(args, s32);
                break;
            case 29:
                anim->unk3F8 = va_arg(args, f64);
                break;
            case 30:
                anim->unk398 = va_arg(args, f32 *);
                break;
            case 9:
                anim->model = va_arg(args, s32);
                break;
            case 8:
                anim->color = va_arg(args, s32);
                break;
            case 25:
                anim->unk3F4 = va_arg(args, s32);
                break;
            case 10:
                if (va_arg(args, s32) != 0) {
                    anim->unk24C = 0.0f;
                } else {
                    anim->unk24C = 3.0f;
                }
                break;
            default:
                return;
        }
    }
}

void func_cara_01420(CarAnim *anim, s32 arg1) {
    s32 i;

    if (anim->unk240 != 0) {
        for (i = 0; i < 4; i++) {
            if (anim->sparks[i] == NULL) {
                break;
            }
        }
        if (i != 4) {
            anim->sparks[i] = D_80025CA0->unk0C(arg1);
        }
    }
}

void func_cara_01494(CarAnim *anim, s32 arg1) {
    anim->unk24 = arg1;
}

void func_cara_0149C(CarAnim *anim, s32 arg1) {
    anim->unk25 = arg1;
}

void func_cara_014A4(s32 arg0) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_cara_B00018[i] == NULL) {
            break;
        }
        D_cara_B00018[i]->unk23C = 0;
    }
}

void func_cara_014DC(s32 arg0) {
    s32 c;
    s32 i;

    i = D_cara_B00004->curColor;
    c = ((D_cara_B00008 & 0xFF) << 24) | ((D_cara_B0000C & 0xFF) << 16) | ((D_cara_B00010 & 0xFF) << 8);
    D_cara_D00948[i] = c;
    D_80025BEC->unk5C(D_cara_B00004->dobj, c, c, 0);
}

// The minimum arguments alternate `0.0f` and `0` (or `-1.0f` and `-1`) so that IDO materialises
// each one at its call as the ROM does.
void func_cara_01564(s32 menu) {
    s32 win;
    s32 field;
    s32 i;

    for (i = 0; i < 30; i++) {
        D_cara_B000E8[i] = D_cara_D00000[i].name;
    }
    win = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(win, "anim");
    D_80025C64->unk84(menu, win);
    D_80025C80->unk104(win, "wheel pos", 0x11, -1.0f, 1.0f, &D_cara_D00348, &field);
    D_80025C80->unk104(win, "wheel roll", 0x11, -1, 1.0f, &D_cara_D0034C, &field);
    if (D_cara_B00004 != NULL) {
        D_80025C80->unk104(win, "jumpoff", 0x11, 0.0f, 1.0f, &D_cara_B00004->unk450, &field);
        D_80025C80->unk104(win, "zsmooth", 0x11, 0, 100.0f, &D_cara_B00004->unk42C, &field);
        D_80025C80->unk104(win, "s c scale", 0x11, 0.0f, 1.0f, &D_cara_B00004->unk454, &field);
        D_80025C80->unk104(win, "s e scale", 0x11, 0, 1.0f, &D_cara_B00004->unk458, &field);
        D_80025C80->unk104(win, "color", 0x12, 0.0f, 20.0f, &D_cara_B00004->color, &field);
        D_80025C80->unk104(win, "red", 0x12, 0, 255.0f, &D_cara_B00008, &field);
        D_80025C64->unkD0(field, func_cara_014DC);
        D_80025C80->unk104(win, "green", 0x12, 0.0f, 255.0f, &D_cara_B0000C, &field);
        D_80025C64->unkD0(field, func_cara_014DC);
        D_80025C80->unk104(win, "blue", 0x12, 0, 255.0f, &D_cara_B00010, &field);
        D_80025C64->unkD0(field, func_cara_014DC);
        D_80025C80->unk104(win, "max no blur", 0x11, 0.0f, 200.0f, &D_cara_D00350, &field);
        D_80025C80->unk104(win, "car", 2, 0, 13.0f, &D_cara_B00004->model, &field);
        D_80025C64->unkD0(field, func_cara_05194);
        func_cara_05194(field);
    }
    D_80025C80->unk104(win, "mtrlid", 2, 0.0f, 29.0f, &D_cara_B0005C, &field);
    D_80025C64->unkE4(field, D_cara_B000E8);
    D_80025C80->unk104(win, "lonfric", 0x11, 0, 1.0f, &D_cara_B00040.unk0, &field);
    D_80025C80->unk104(win, "rollfric", 0x11, 0.0f, 1.0f, &D_cara_B00040.unk4, &field);
    D_80025C64->unkD0(field, func_cara_05194);
    func_cara_05194(field);
}
void func_cara_01AD0(s32 arg0) {
    if (uvFtGetData('UVTX', 0x1A7) != NULL) {
        D_80025C44->push();
        D_80025C44->texture(0x1A7);
        D_80025C44->set(0x20000);
        D_80025C44->clear(0x9FFC0000);
        D_80025C34->color(1.0f, 1.0f, 1.0f, 1.0f);
        D_80025C44->rect(0x104, 0x124, 0xA, 0x2A, 0.0f, 1.0f, 0.0f, 1.0f);
        D_80025C44->pop();
    }
}

Surface *func_cara_01BC8(s32 id) {
    if (id == 0xFFF) {
        id = 0;
    }
    if (D_80025CF0.unk34 != 0) {
        id = 0;
    }
    return &D_cara_D00000[id];
}

void func_cara_01C04(s32 color, u8 *r, u8 *g, u8 *b) {
    s32 c;

    if (color < 0 || color >= 21) {
        *r = 0xFF;
        *g = 0xFF;
        *b = 0xFF;
        return;
    }
    c = D_cara_D00948[color];
    *r = c >> 24 & 0xFF;
    *g = c >> 16 & 0xFF;
    *b = c >> 8 & 0xFF;
}

void func_cara_01C54(CarAnim *anim) {
    Mtx4F m;
    s32 i;
    f32 s;

    switch (D_80025CF0.unk6FA7) {
        case 4:
            s = 0.1f;
            i = 0;
            break;
        case 5:
            i = 1;
            s = 0.10f;
            break;
        case 6:
            i = 2;
            s = 0.2f;
            break;
        default:
            D_cara_D00354 = 0;
            return;
    }
    D_cara_D00354 = i + 1;
    D_80025BEC->unk28(anim->dobj, 0, &m);
    m.m[i][0] *= s;
    m.m[i][1] *= s;
    m.m[i][2] *= s;
    m.m[i][3] *= s;
    D_80025BEC->unk24(anim->dobj, 0, &m);
}
// wheel skid marks, spray and dust particles (the spellings that decide
// the match: the integer-typed surface address `s`, the single byte-arithmetic `slot` assignment,
// the `default` arm of the particle switch and the zero-product term on `anim`)
void func_cara_01D6C(CarAnim *anim) {
    s32 *slot;
    s32 surf;
    CarContact *contacts;
    Vec3F pos[4];
    Vec3F fwd;
    Vec3F up;
    Vec3F side;
    Mtx4F m;
    Mtx4F m2;
    s32 i;
    s32 particle;
    s32 kind;
    s32 spray;
    f32 strength;
    f32 slip;
    f32 size;
    Color8 col;
    s16 pad2;
    s16 mode;
    u8 ids[4] = { 1, 2, 0, 0 };
    u8 dummy;
    u8 depth;
    Color8 skid;
    Color8 spark;
    s32 s;

    contacts = anim->unk39C;
    size = D_cara_D00360[anim->curModel].unk64;
    D_80025BEC->unk28(anim->dobj, 0, &m);
    for (i = 0; i < 4; i++) {
        D_80025C04->copy(&pos[i], &D_cara_D0099C[i]);
        switch (D_cara_D00354) {
            case 1:
                if (i == 0 || i == 3) {
                    continue;
                }
                pos[i].x = 0.0f;
                size = 0.08f;
                break;
            case 2:
                if (i == 0 || i == 1) {
                    continue;
                }
                pos[i].y = 0.0f;
                break;
            case 3:
                pos[i].y -= 0.6f;
                break;
        }
        spray = 0;
        depth = 0;
        D_80025BFC->transform(&m, &pos[i], &pos[i]);
        if (contacts != NULL) {
            slip = contacts[i].unk18;
            surf = contacts[i].surface;
        } else {
            slip = anim->unk398[i];
            surf = 0;
        }
        if (surf == 0xFFF) {
            surf = 0;
        }
        col.r = 0;
        col.g = 0;
        col.b = 0;
        col.a = 200;
        if (contacts != NULL && contacts[i].unk2 == 0) {
            if (contacts[i].unkDC == 1) {
                D_80025C1C->unk30(anim->player->unk64, contacts[i].unkE0, &col.r, &col.g, &col.b);
                if (D_cara_D00000[surf].unk8 == 6) {
                    D_80025C1C->unk54(anim->player->unk64, contacts[i].unkE0, contacts[i].unkE8, contacts[i].unkEC,
                                      &dummy, &dummy, &dummy, &depth);
                }
            }
            s = (s32)&D_cara_D00000[surf];
            skid.r = col.r;
            skid.g = col.g;
            skid.b = col.b;
            skid.a = col.a;
            switch (((Surface *)s)->unk8) {
                case 0:
                case 1:
                    skid.r = col.r * 0.1f;
                    skid.g = col.g * 0.1f;
                    skid.b = col.b * 0.1f;
                    mode = 0;
                    break;
                case 2:
                    skid.r = (col.r + 80) * 0.5f;
                    skid.g = (col.g + 60) * 0.5f;
                    skid.b = (col.b + 40) * 0.5f;
                    mode = 1;
                    break;
                case 3:
                    skid.r = (col.r + 80) * 0.5f;
                    skid.g = (col.g + 60) * 0.5f;
                    skid.b = (col.b + 40) * 0.5f;
                    mode = 1;
                    break;
                case 4:
                    mode = 1;
                    break;
                case 5:
                    spray = 1;
                    break;
                case 6:
                    if (depth >= 14) {
                        skid.r = col.r * 0.1f;
                        skid.g = col.g * 0.1f;
                        skid.b = col.b * 0.1f;
                        mode = 0;
                    } else {
                        spray = 1;
                    }
                    break;
            }
        } else {
            s = (s32)&D_cara_D00000[surf];
            switch (((Surface *)s)->unk8) {
                case 0:
                case 1:
                    skid.r = 0;
                    skid.g = 0;
                    skid.b = 0;
                    mode = 0;
                    break;
                case 2:
                    skid.r = 0x38;
                    skid.g = 0x41;
                    skid.b = 0x21;
                    mode = 1;
                    break;
                case 3:
                    skid.r = 0x38;
                    skid.g = 0x41;
                    skid.b = 0x21;
                    mode = 1;
                    break;
                case 4:
                    skid.r = 0xD6;
                    skid.g = 0xD6;
                    skid.b = 0xD6;
                    mode = 1;
                    break;
            }
        }
        D_80025BFC->identity(&m2);
        spark.r = col.r;
        spark.g = col.g;
        spark.b = col.b;
        spark.a = col.a;
        switch (((Surface *)s)->unkA) {
            case 0:
                particle = -1;
                break;
            case 1:
                particle = 13;
                break;
            case 2:
                particle = 10;
                break;
            case 3:
                particle = 11;
                break;
            case 4:
                particle = 14;
                break;
            default:
                particle = -1;
                break;
        }
        if (contacts == NULL || i < 2) {
            particle = -1;
        }
        if ((contacts != NULL && contacts[i].unk2 != 0) || anim->unk3F2 != 1 + ((s32)anim & 1) * 0) {
            kind = 0;
        } else if (slip < 0.9f || spray != 0) {
            if (anim->unk3A8 < 10.0f) {
                kind = 2;
            } else {
                kind = 1;
            }
        } else {
            kind = 0;
        }
        slot = (s32 *)((u8 *)anim->unk2B0 + i * 4);
        if (kind != 0 && D_80025CF0.unkA4 != 6) {
            if (contacts != NULL) {
                strength = contacts[i].unk14;
                if (strength < 0.0f) {
                    strength = 0.0f;
                } else if (strength > 5000.0f) {
                    strength = 5000.0f;
                }
                strength /= 5000.0f;
                strength *= 1.0f - slip;
            } else {
                strength = 1.0f - slip;
            }
            if (spray != 0) {
                if (anim->skids[i] != 0) {
                    D_80025C98->unk0C(anim->skids[i]);
                    anim->skids[i] = 0;
                }
                if (anim->sprays[i] == 0) {
                    anim->sprays[i] = D_80025C9C->unk08(ids[i]);
                }
            } else {
                if (anim->sprays[i] != 0) {
                    D_80025C9C->unk0C(anim->sprays[i], 1);
                    anim->sprays[i] = 0;
                }
                if (anim->skids[i] == 0) {
                    anim->skids[i] = D_80025C98->unk08();
                }
            }
            if (anim->skids[i] != 0 || anim->sprays[i] != 0) {
                if (D_80025C04->unk44(&anim->unk3DC) == 0) {
                    D_80025C04->normal(&up, &anim->unk3DC);
                    D_80025C04->normal(&fwd, (Vec3F *)m.m[2]);
                    D_80025C04->cross(&side, &fwd, &up);
                    D_80025C04->normal(&side, &side);
                } else {
                    D_80025C04->normal(&side, (Vec3F *)m.m[0]);
                    D_80025C04->normal(&up, (Vec3F *)m.m[1]);
                    D_80025C04->normal(&fwd, (Vec3F *)m.m[2]);
                }
                pos[i].x += fwd.x * 0.4f;
                pos[i].y += fwd.y * 0.4f;
                pos[i].z += fwd.z * 0.4f;
            }
            if (anim->skids[i] != 0) {
                slip = strength;
                if (slip < 0.3f) {
                    slip = 0.3f;
                } else if (slip > 0.6f) {
                    slip = 0.6f;
                }
                D_80025C98->unk10(anim->skids[i], pos + i, &side, &skid, slip, mode, size);
            } else if (anim->sprays[i] != 0) {
                D_80025C9C->unk10(anim->sprays[i], pos + i, &side);
            }
            if (surf != anim->unk2A0[i]) {
                if (*slot != -1) {
                    D_80025C70->unk2C(*slot);
                    *slot = -1;
                }
            }
            if (kind == 2) {
                if (*slot == -1 && particle != -1) {
                    *slot = func_cara_0358C(particle, strength, (Rgba *)&spark);
                }
                if (*slot != -1) {
                    m2.m[3][0] = pos[i].x;
                    m2.m[3][1] = pos[i].y;
                    m2.m[3][2] = pos[i].z + 0.2f;
                    D_80025C70->unk10(*slot, &m2);
                }
            }
        } else {
            if (anim->skids[i] != 0) {
                D_80025C98->unk0C(anim->skids[i]);
                anim->skids[i] = 0;
            }
            if (anim->sprays[i] != 0) {
                D_80025C9C->unk0C(anim->sprays[i], 1);
                anim->sprays[i] = 0;
            }
            if (*slot != -1) {
                D_80025C70->unk2C(*slot);
                *slot = -1;
            }
        }
        anim->unk2A0[i] = surf;
    }
}
void func_cara_02FD4(CarAnim *anim) {
    Vec3F pos;
    Mtx4F m;
    Mtx4F part;

    if (anim->unk24C >= 3.0f) {
        anim->unk24C = 3.0f;
        D_80025BEC->unk38(anim->unk258, 2);
        if (anim->unk250 != -1) {
            D_80025C70->unk2C(anim->unk250);
        }
        if (anim->unk254 != -1) {
            D_80025C70->unk2C(anim->unk254);
        }
        anim->unk250 = -1;
        anim->unk254 = -1;
        return;
    }
    pos.x = 0.0f;
    pos.y = D_cara_D00360[anim->curModel].unk60;
    pos.z = 0.0f;
    anim->unk24C += D_80025CF0.unk80;
    D_80025BEC->unk28(anim->dobj, D_cara_D00360[anim->curModel].parts[0], &part);
    D_80025BEC->unk28(anim->dobj, 0, &m);
    D_80025BFC->mul(&m, &m, &part);
    if (D_cara_D00354 == 2) {
        pos.y = 0.0f;
    }
    D_80025BFC->transform(&m, &pos, &pos);
    *(Vec3F *)m.m[3] = pos;
    if (anim->unk30 != 0) {
        D_80025BEC->unk30(anim->unk258, 2);
    } else {
        D_80025BEC->unk38(anim->unk258, 2);
    }
    D_80025BEC->unk24(anim->unk258, 0, &m);
    D_80025C04->copy(&pos, &anim->unk39C[2].pos);
    if (D_cara_D00354 == 1) {
        pos.x = 0.0f;
    }
    if (D_cara_D00354 == 2) {
        pos.y = 0.0f;
    }
    if (anim->unk250 == -1) {
        anim->unk250 = func_cara_0358C(12, 1.0f, NULL);
    }
    if (anim->unk250 != -1) {
        D_80025BFC->transform(&anim->mtx, &pos, &pos);
        D_80025C70->setProps(anim->unk250, 0x1010, pos.x, pos.y, pos.z + 0.5f, 0);
    }
    if (D_cara_D00354 != 1) {
        D_80025C04->copy(&pos, &anim->unk39C[3].pos);
        if (D_cara_D00354 == 2) {
            pos.y = 0.0f;
        }
        if (anim->unk254 == -1) {
            anim->unk254 = func_cara_0358C(12, 1.0f, NULL);
        }
        if (anim->unk254 != -1) {
            D_80025BFC->transform(&anim->mtx, &pos, &pos);
            D_80025C70->setProps(anim->unk254, 0x1010, pos.x, pos.y, pos.z + 0.5f, 0);
        }
    }
}
void func_cara_033F4(CarAnim *anim) {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
    f32 t;
    f32 u;
    s32 c;
    s32 i;

    t = anim->unk24C; u = 3.0f - anim->unk24C;
    i = anim->curColor;
    if (D_80025CF0.unk6FA9 != 0 && D_80025CF0.unk6F74 != 2) {
        r = anim->rgb[0] * 0.00392f;
        g = anim->rgb[1] * 0.00392f;
        b = anim->rgb[2] * 0.00392f;
    } else {
        c = D_cara_D00948[i];
        r = ((c >> 24) & 0xFF) * 0.00392f;
        g = ((c >> 16) & 0xFF) * 0.00392f;
        b = ((c >> 8) & 0xFF) * 0.00392f;
    }
    if (t <= 0.5f) {
        a = t;
    } else if (u >= 0.0f && u <= 0.5f) {
        a = u;
    } else if (t > 3) {
        a = 0.0f;
    } else {
        a = 0.5f;
    }
    D_80025C08->unk3C(r, g, b, a);
}
s32 func_cara_0358C(s32 id, f32 scale, Rgba *rgba) {
    s32 slot;

    if (id < 0) {
        return -1;
    }
    slot = D_80025C70->unk08(id);
    if (slot != -1) {
        D_80025C70->unk3C(slot, D_cara_D009CC, 10);
        D_80025C70->setProps(slot, 0x1015, 1, 0x1026, 1, 0x1007, scale, 0);
        switch (id) {
            case 11:
                func_cara_0371C(slot, D_cara_B00068, D_cara_B00078, rgba);
                break;
            case 13:
                func_cara_0371C(slot, D_cara_B00088, D_cara_B00098, rgba);
                break;
            case 10:
                func_cara_0371C(slot, D_cara_B000A8, D_cara_B000B8, rgba);
                break;
            case 14:
                func_cara_0371C(slot, D_cara_B000C8, D_cara_B000D8, rgba);
                break;
        }
        D_80025C70->unk28(slot);
    }
    return slot;
}

void func_cara_0371C(s32 slot, f32 *c0, f32 *c1, Rgba *rgba) {
    f32 r0;
    f32 g0;
    f32 b0;
    f32 r1;
    f32 g1;
    f32 b1;
    f32 dr;
    f32 dg;
    f32 db;
    f32 a;

    dr = rgba->r / 255.0f;
    dg = rgba->g / 255.0f;
    db = rgba->b / 255.0f;
    a = rgba->a / 255.0f;
    dr *= 0.5f;
    dg *= 0.5f;
    db *= 0.5f;
    dr -= 0.25f;
    dg -= 0.25f;
    db -= 0.25f;
    r0 = c0[0] + dr;
    g0 = c0[1] + dg;
    b0 = c0[2] + db;
    r1 = c1[0] + dr;
    g1 = c1[1] + dg;
    b1 = c1[2] + db;
    if (r0 < 0.0f) {
        r0 = 0.0f;
    } else if (r0 > 1.0f) {
        r0 = 1.0f;
    }
    if (g0 < 0.0f) {
        g0 = 0.0f;
    } else if (g0 > 1.0f) {
        g0 = 1.0f;
    }
    if (b0 < 0.0f) {
        b0 = 0.0f;
    } else if (b0 > 1.0f) {
        b0 = 1.0f;
    }
    if (r1 < 0.0f) {
        r1 = 0.0f;
    } else if (r1 > 1.0f) {
        r1 = 1.0f;
    }
    if (g1 < 0.0f) {
        g1 = 0.0f;
    } else if (g1 > 1.0f) {
        g1 = 1.0f;
    }
    if (b1 < 0.0f) {
        b1 = 0.0f;
    } else if (b1 > 1.0f) {
        b1 = 1.0f;
    }
    D_80025C70->setProps(slot, 0x1005, r0, g0, b0, a, 0x4026, r1, g1, b1, a, 0);
}

void func_cara_039E0(s32 id, f32 *c0, f32 *c1) {
    s32 slot;

    slot = D_80025C70->unk08(id);
    D_80025C70->get(slot, 0x1005, &c0[0], &c0[1], &c0[2], &c0[3], 0);
    D_80025C70->get(slot, 0x4026, &c1[0], &c1[1], &c1[2], &c1[3], 0);
}
void func_cara_03A80(CarAnim *anim) {
    f32 s;
    Mtx4F m;
    s32 i;

    s = anim->unk3A8;
    for (i = 0; i < 4; i++) {
        if (anim->sparks[i] == NULL) {
            continue;
        }
        D_80025BFC->copy(&m, &anim->unk260);
        if (s < 20.0f) {
            s /= 20.0f;
            D_80025BFC->scale(&m, s, s, s);
        }
        m.m[3][0] = anim->sparks[i]->pos.x;
        m.m[3][1] = anim->sparks[i]->pos.y;
        m.m[3][2] = anim->sparks[i]->pos.z;
        if (D_80025CA0->unk10(anim->sparks[i], &m) == 0) {
            anim->sparks[i] = NULL;
            D_80025CC4->unk14(i);
        }
    }
}
void func_cara_03BDC(CarAnim *anim) {
    s32 model;
    Mtx4F m;
    f32 spinR;
    f32 spinF;
    f32 y;
    f32 steer;
    f32 rot;
    CarContact *c;
    u16 w;
    s32 i;
    CarDef *def;
    f32 a;
    f32 b;

    model = anim->curModel;
    i = D_80025BEC->unk18(anim->dobj);
    if (i != D_cara_D00360[model].models[0] && i != D_cara_D00360[model].models[1] &&
        i != D_cara_D00360[model].models[2]) {
        return;
    }
    if (anim->unk246 != 0) {
        spinR = anim->unk3FC;
        spinF = anim->unk400;
        spinR = -0.10471976f * spinR * D_80025CF0.unk80;
        spinF = -0.10471976f * spinF * D_80025CF0.unk80;
    } else {
        spinR = (-anim->unk3B8.y * D_80025CF0.unk80) / 0.35f;
        spinF = spinR;
    }
    steer = -(anim->unk3E8 * 1.2 * 0.01745329052209854);
    if (D_cara_D00360[model].parts[1] == -1) {
        return;
    }
    if (anim->unk3A0 != NULL) {
        def = anim->unk3A0->def;
    }
    if (anim->unk25 == 0) {
        anim->unk2C += spinF;
    }
    anim->unk2C = D_80025C80->unk60(anim->unk2C);
    anim->unk28 += spinR;
    anim->unk28 = D_80025C80->unk60(anim->unk28);
    for (i = 0; i < 3; i++) {
        D_80025BFC->copy(&m, &anim->partMtx[i]);
        if (anim->unk3A0 != NULL) {
            D_80025BFC->mul(&m, &m, &anim->unk3A0->unk62C);
            if (i == 0) {
                w = 2;
            } else {
                w = i - 1;
            }
            c = &anim->unk39C[w];
            if (w < 2) {
                D_80025BFC->translate(&m, 0.0f, 0.0f, c->unk48 + def->unk10);
            } else {
                a = c[0].unk48;
                b = c[1].unk48;
                y = def->unk10 + 0.5 * (a + b);
                rot = D_80025C2C->atan2(b - a, 2.0f * def->unk4);
                D_80025BFC->translate(&m, D_cara_D00348 * 0.1f, 0.0f, y);
                D_80025BFC->rotate(&m, D_cara_D0034C * 0.1f + rot, 'y');
            }
        }
        if (i > 0) {
            D_80025BFC->rotate(&m, steer, 'z');
            D_80025BFC->rotate(&m, anim->unk28, 'x');
        } else {
            if (D_cara_D00348 != 0.0f) {
                D_80025BFC->translate(&m, D_cara_D00348 * 0.1f, 0.0f, 0.0f);
            }
            if (D_cara_D0034C != 0.0f) {
                D_80025BFC->rotate(&m, D_cara_D0034C * 0.1f, 'y');
            }
            D_80025BFC->rotate(&m, anim->unk2C, 'x');
        }
        D_80025BEC->unk24(anim->dobj, D_cara_D00360[model].parts[i + 1], &m);
    }
}
// Copies the 32x32 texture 0x1A7 from the frame buffer (or clears it to grey), rows flipped and
// every other row's columns swapped in pairs. `y = j` at the top of the body is what makes IDO's
// two-way unroll keep a separate row pointer for each copy (the copied row is `31 - y`); with the
// row written on `j` the second copy reuses the first pointer with a displacement.
void func_cara_04074(s32 capture) {
    u16 *cur;
    UvTexture *tex;
    u16 *fb;
    u16 *pix;
    s32 i;
    s32 j;
    s32 x;
    s32 y;

    cur = D_80025C20->unk24();
    tex = uvFtGetData('UVTX', 0x1A7);
    fb = D_80025C08->unk6C();
    if (tex == NULL) {
        return;
    }
    pix = tex->pixels;
    if (pix == NULL) {
        return;
    }
    if (cur != NULL && cur == pix) {
        return;
    }
    for (i = 0; i < 32; i++) {
        for (j = 0; j < 32; j++) {
            y = j;
            x = i;
            if ((j & 1) == 0) {
                if (i % 4 < 2) {
                    x = i + 2;
                } else {
                    x = i - 2;
                }
            }
            if (capture) {
                pix[(31 - y) * 32 + x] = fb[i * 4 + j * 640 + 0x1E60];
            } else {
                pix[(31 - y) * 32 + x] = 0x7BDF;
            }
        }
    }
}
// The lava test compares the addresses as integers: with the pointer compare
// `s == &D_cara_D00000[18]` the optimiser builds the element's address from the table base
// already held for `s` (`addiu 0x1F8` on it, one word shorter); the integer compare loads it
// with its own lui/addiu pair, as the ROM does (MEASURED).
f32 func_cara_04224(s32 id, f32 *speed, s16 flag) {
    f32 grip;
    Surface *s;

    grip = 0.0f;
    if (id == 0xFFF) {
        id = 0;
    }
    s = &D_cara_D00000[id];
    if (s->unk8 == 2 || s->unk8 == 3) {
        grip += 0.125f;
    }
    if ((s32)s == (s32)&D_cara_D00000[18] && flag == 0) {
        if (*speed < 10.0f) {
            *speed = 10.0f;
        }
        grip += 0.5f;
    }
    return grip;
}
// Body roll and pitch wobble. The car speed is read from anim->unk3A8 at each use: a named
// speed local would take a home word, while the repeated load is a code-motion item that asks
// for the second spill-slot word the frame needs. The two empty do-while statements add blocks
// so &scale is not held in a callee-saved register.
f32 func_cara_042C4(CarAnim *anim, s16 flag) {
    f32 ret;
    f32 *angle;
    f32 grip;
    f32 t;
    f32 k;
    f32 scale;
    f32 a;
    s32 i;

    do {} while (0);
    do {} while (0);
    grip = 0.05f;
    ret = 0;
    scale = 1.0f;
    if (anim->unk39C == NULL) {
        return ret;
    }
    if (flag) {
        angle = &anim->unk448;
    } else {
        angle = &anim->unk44C;
    }
    for (i = 0; i < 2; i++) {
        grip += func_cara_04224(anim->unk39C[i].surface, &scale, flag);
    }
    if (anim->unk3A8 > 1.0f) {
        k = anim->unk3A8 * 0.005f;
    } else {
        k = 0;
    }
    if (((*angle > 0.0f) ? *angle : -*angle) > 180.0f) {
        *angle = 0.0f;
    } else if (((*angle > 0.0f) ? *angle : -*angle) > 0.f) {
        a = (anim->unk3A8 > 45.0f) ? 45.0f : anim->unk3A8;
        if (*angle < 0) {
            a = -a;
        }
        *angle += a * scale;
        ret = D_80025C2C->sin(*angle * 0.0174533f) * (grip * (0.3f - k));
    } else {
        t = grip * k * 4.0f;
        if (D_80025C80->unk120() < t) {
            *angle = 1.0f;
        } else if (1.0f - t < D_80025C80->unk120()) {
            *angle = -1.0f;
        }
    }
    return ret;
}
void func_cara_04568(CarAnim *anim) {
    Mtx4F m2;
    Mtx4F m;
    Vec3F pos;
    f32 roll;
    f32 pitch;
    f32 r1;
    f32 r2;
    f32 f;
    f32 k;
    s32 s;

    D_80025BFC->copy(&m, &anim->mtx);
    if (!D_80025CF0.unkC0) {
        D_80025BEC->unk24(anim->dobj, 0, &m);
        D_80025BFC->copy(&anim->unk358, &m);
        return;
    }
    pos = *(Vec3F *)m.m[3];
    roll = func_cara_042C4(anim, 1) - 0.01 * anim->unk3AC.x * anim->unk430;
    pitch = func_cara_042C4(anim, 0) + 0.01 * anim->unk3AC.y * anim->unk434;
    if (anim->unk440 < ((roll > 0.0f) ? roll : -roll)) {
        s = (roll >= 0.0f) ? 1 : -1;
        roll = s * anim->unk440;
    }
    if (anim->unk444 < ((pitch > 0.0f) ? pitch : -pitch)) {
        s = (pitch >= 0.0f) ? 1 : -1;
        pitch = s * anim->unk444;
    }
    if (D_cara_D00354 != 0) {
        pitch = roll = 0;
    } else {
        k = D_cara_D00360[anim->curModel].unk5C;
        roll *= k;
        pitch *= k;
    }
    anim->unk414 = D_80025C80->unk0C(roll, anim->unk414, anim->unk438);
    anim->unk418 = D_80025C80->unk0C(pitch, anim->unk418, anim->unk43C);
    if (anim->unk3A8 > 5.0f) {
        if (anim->unk3A8 > 10.0f) {
            f = 1.0f;
        } else {
            f = anim->unk3A8 * 0.2f - 1.0f;
        }
        r1 = (D_80025C80->unk120() - 0.5f) * 0.0005f;
        r2 = D_80025C80->unk120() - 0.5f;
        anim->unk414 += r1 * anim->unk3AC.x * f;
        anim->unk418 += r2 * 0.000125f * anim->unk3AC.y * f;
    }
    if (anim->unk3A0 != NULL) {
        D_80025BFC->mul(&m2, &anim->partMtx[7], &anim->unk3A0->unk62C);
    } else {
        D_80025BFC->copy(&m2, &anim->partMtx[7]);
    }
    D_80025BFC->rotate(&m2, anim->unk418, 'x');
    D_80025BFC->rotate(&m2, anim->unk414, 'y');
    D_80025BFC->mul(&anim->unk358, &m, &m2);
    D_80025BEC->unk24(anim->dobj, D_cara_D00360[anim->curModel].parts[0], &m2);
    if (anim->unk24 != 0 && D_cara_D00360[anim->curModel].unkC != -1) {
        D_80025BEC->unk24(anim->dobj, D_cara_D00360[anim->curModel].unkC, &m2);
    }
    if (anim->curModel == 11) {
        D_80025BEC->unk24(anim->dobj, 5, &m2);
    }
}
void func_cara_04A40(CarAnim *anim) {
    CarModel *m;

    if (anim->curModel != -1) {
        m = &D_cara_D00360[anim->curModel];
        if (m->unkC != -1) {
            // the redundant mask spends one scratch register the ROM spends here
            D_80025BEC->props(anim->dobj, (anim->unk24 & 0xFF) ? 2 : 3, m->unkC, 0);
        }
    }
}
void func_cara_04ACC(CarAnim *anim, CarModel *model, s32 chan) {
    s32 i;
    Mtx4F m;
    Vec3F pos;
    Vec3F pad; // an unused vector of the frame

    if (anim->unk241 != 0 && D_cara_D00354 == 0) {
        D_80025BDC->unk04(chan, 7, &pos, 0);
        D_80025BFC->identity(&m);
        D_80025C04->sub((Vec3F *)m.m[1], (Vec3F *)anim->unk358.m[3], &pos);
        D_80025C04->normal((Vec3F *)m.m[1], (Vec3F *)m.m[1]);
        D_80025C04->cross((Vec3F *)m.m[0], (Vec3F *)m.m[1], (Vec3F *)m.m[2]);
        D_80025C04->normal((Vec3F *)m.m[0], (Vec3F *)m.m[0]);
        D_80025C04->cross((Vec3F *)m.m[2], (Vec3F *)m.m[0], (Vec3F *)m.m[1]);
        D_80025C04->normal((Vec3F *)m.m[2], (Vec3F *)m.m[2]);
        for (i = 0; i < 4; i++) {
            D_80025BFC->transform(&anim->unk358, (Vec3F *)m.m[3], &model->wheels[i]);
            D_80025BEC->unk24(anim->wheels[i], 0, &m);
        }
    }
}
// The two zero-product terms below make no code; they give `new` the register-allocation
// priority and the live range the ROM's colouring shows.
void func_cara_04CA0(CarAnim *anim) {
    s32 new;
    s32 old;
    ModelData *md;
    ModelLod *lod;
    ModelPart *part;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 hide;

    old = anim->curModel;
    new = anim->model;
    D_80025C08->unk74();
    D_80025C48->unk08();
    if (old != -1) {
        for (i = 0; i < 3; i++) {
            if (D_cara_D00360[old].parts[i + 1] != -1) {
                D_80025BEC->unk24(anim->dobj, D_cara_D00360[old].parts[i + 1], &anim->partMtx[i]);
            }
        }
        D_80025BEC->unk24(anim->dobj, D_cara_D00360[old].parts[0], &anim->partMtx[7]);
    }
    for (i = 0; i < 3; i++) {
        if (D_cara_D00360[new].models[i] >= 0) {
            uvFtAcquire('UVMD', D_cara_D00360[new].models[i]);
        }
    }
    uvFtAcquire('UVTX', D_cara_D00360[new].tex[1]);
    uvFtAcquire('UVTX', D_cara_D00360[new].tex[0]);
    D_80025BEC->unk14(anim->dobj, 0xFFFF);
    D_80025BEC->unk14(anim->dobj, D_cara_D00360[new].models[0]);
    D_80025BEC->unk24(anim->dobj, 0, &anim->mtx);
    if (old != -1) {
        for (i = 0; i < 3; i++) {
            if (D_cara_D00360[old].models[i] >= 0) {
                uvFtRelease('UVMD', D_cara_D00360[old].models[i]);
            }
        }
        uvFtRelease('UVTX', D_cara_D00360[old].tex[1]);
        uvFtRelease('UVTX', D_cara_D00360[new].tex[0]);
    }
    D_80025C48->unk04();
    for (i = 0; i < 3; i++) {
        if (D_cara_D00360[new].models[i] >= 0) {
            md = uvFtGetData('UVMD', D_cara_D00360[new].models[i]);
            for (j = 0; j < md->count; j++) {
                lod = &md->lods[j];
                for (k = 0; k < lod->count; k++) {
                    part = &lod->parts[k];
                    hide = 0;
                    for (n = 0; n < 3; n++) {
                        if (k == D_cara_D00360[new].parts[n + 1]) {
                            hide = 1 + ((new + k) & 1) * 0;
                        }
                    }
                    for (n = 0; n < part->count; n++) {
                        if (part->prims[n].flags & 0x1800000) {
                            part->prims[n].flags &= ~0x400000;
                        }
                        if (hide) {
                            part->prims[n].flags |= 0x400000;
                        }
                        part->prims[n].flags &= ~0x400000;
                    }
                }
            }
        }
    }
    if (D_cara_D00360[new].unkC != -1) {
        D_80025BEC->props(anim->dobj, 3, D_cara_D00360[new].unkC, 0);
    }
    for (i = 0; i < 4; i++) {
        D_80025BEC->unk38(anim->wheels[i], 3);
    }
    for (i = 0; i < 3; i++) {
        if (D_cara_D00360[new].parts[i + 1] != -1) {
            D_80025BEC->unk28(anim->dobj, D_cara_D00360[new].parts[i + 1], &anim->partMtx[i]);
        }
    }
    D_80025BEC->unk28(anim->dobj, D_cara_D00360[new].parts[0], &anim->partMtx[7]);
    anim->curModel = (new & 2) * 0 + anim->model;
}
void func_cara_05194(s32 field) {
    if (D_cara_B00004->model != D_cara_B00004->curModel) {
        func_cara_04CA0(D_cara_B00004);
        if (field != 0) {
            D_80025C64->setName(field, D_cara_D00360[D_cara_B00004->model].name);
        }
    }
}

void func_cara_05220(CarAnim *anim) {
    s32 pad[3]; // three unused words of the frame

    D_80025BFC->identity(&anim->unk260);
    D_80025C04->normal((Vec3F *)anim->unk260.m[1], &anim->unk3DC);
    D_80025C04->cross((Vec3F *)anim->unk260.m[0], (Vec3F *)anim->unk260.m[1], (Vec3F *)anim->unk260.m[2]);
    D_80025C04->normal((Vec3F *)anim->unk260.m[0], (Vec3F *)anim->unk260.m[0]);
    D_80025C04->cross((Vec3F *)anim->unk260.m[2], (Vec3F *)anim->unk260.m[0], (Vec3F *)anim->unk260.m[1]);
    D_80025C04->normal((Vec3F *)anim->unk260.m[2], (Vec3F *)anim->unk260.m[2]);
}

void func_cara_05304(CarAnim *anim, s32 arg1) {
    Mtx4F m;
    Vec3F pos;
    s32 k;
    s32 i;

    if (anim->unk244) {
        D_80025BEC->unk28(anim->dobj, 0, &m);
        pos = *(Vec3F *)m.m[3];
        D_80025C8C->unk18(anim->index, arg1, anim->light);
        D_80025C8C->unk10(&pos, anim->light);
    } else {
        D_80025C8C->unk1C(arg1, anim->light);
    }
    if (anim->unk243 != 0) {
        if (anim->player != NULL) {
            k = anim->player->unk64;
        } else {
            k = D_80025C84->cur->unk8;
        }
        if (anim->unk3F2 == 1 || anim->unk3F2 == 0) {
            k = -1;
        }
        D_cara_D0035C->unk10(anim->shadow, &D_80025C84->cur->lights[0], k);
        if (anim->player != NULL) {
            for (i = 0; i < 3; i++) {
                D_cara_D0035C->unk0C(anim->shadow, &D_80025C84->cur->lights[i + 1]);
            }
        }
    }
}
// Pre-draw callback: light, shadow, blur alpha. The first absolute value of unk3FC stores each
// arm into `f` (a dead store the source keeps): that gives its range the priority the ROM's
// float colouring needs.
void func_cara_054B4(CarAnim *anim) {
    ModelData *md;
    ModelLod *lod;
    ModelPart *part;
    f32 speed;
    s32 j;
    s32 k;
    s32 n;
    s32 tex1;
    s32 tex0;
    f32 f;
    f32 alpha;

    if ((*D_80025C7C->cur)->unk220 >= 0) {
        if (anim->unk23C == 0) {
            func_cara_05304(anim, (*D_80025C7C->cur)->unk220);
            anim->unk23C = 1;
        }
        D_80025C50->unk20(anim->light);
        if (anim->unk243 != 0) {
            D_cara_D0035C->unk14(anim->shadow, (*D_80025C7C->cur)->chan);
        }
    } else {
        D_80025C50->unk20(-1);
    }
    if (anim->unk25 == 0) {
        if (anim->unk246 != 0) {
            speed = ((((anim->unk400 > 0.0f) ? anim->unk400 : -anim->unk400) < ((anim->unk3FC > 0.0f) ? (f = anim->unk3FC) : (f = -anim->unk3FC))) ? ((anim->unk400 > 0.0f) ? anim->unk400 : -anim->unk400) : ((anim->unk3FC > 0.0f) ? anim->unk3FC : -anim->unk3FC)) * 2.1991148f / 60.0f;
        } else {
            speed = anim->unk3A8;
        }
        alpha = speed / D_cara_D00350;
        f = (alpha > 0.0f) ? alpha : -alpha;
        alpha = 1.0f - f;
        if (f > 1.0f) {
            alpha = 0;
        }
    } else {
        alpha = 1.0f;
    }
    if (uvModuleGetLoaded('slct')) {
        alpha = 1.0f;
    }
    if (D_80025CF0.unk86 != 0) {
        alpha = 1.0f;
    }
    D_80025C08->unk4C(0, 0, 0, 0, 0xFF, alpha * 255.0f);
    if (D_cara_D00354 == 0 && D_cara_D00358 == 0) {
        func_cara_05DE4(anim, (*D_80025C7C->cur)->chan);
    }
    if (anim->curModel != -1) {
        if (anim->unk24 != 0) {
            tex1 = D_cara_D00360[anim->curModel].tex[0];
            tex0 = D_cara_D00360[anim->curModel].tex[1];
        } else {
            tex0 = D_cara_D00360[anim->curModel].tex[0];
            tex1 = D_cara_D00360[anim->curModel].tex[1];
        }
        if (tex1 != -1 && tex0 != -1) {
            md = uvFtGetData('UVMD', D_80025BEC->unk18(anim->dobj));
            for (j = 0; j < md->count; j++) {
                lod = &md->lods[j];
                for (k = 0; k < lod->count; k++) {
                    part = &lod->parts[k];
                    for (n = 0; n < part->count; n++) {
                        D_80025C44->unk24(&part->prims[n], tex1, tex0);
                    }
                }
            }
        }
    }
}
void func_cara_05910(CarAnim *anim) {
    ModelData *md;
    ModelLod *lod;
    ModelPart *part;
    ModelPrim *prim;
    s32 j;
    s32 k;
    s32 n;
    s32 tex1;
    s32 tex0;

    D_80025C50->unk20(-1);
    if (anim->curModel != -1) {
        tex1 = D_cara_D00360[anim->curModel].tex[1];
        tex0 = D_cara_D00360[anim->curModel].tex[0];
        if (tex1 != -1 && tex0 != -1) {
            md = uvFtGetData('UVMD', D_80025BEC->unk18(anim->dobj));
            for (j = 0; j < md->count; j++) {
                lod = &md->lods[j];
                for (k = 0; k < lod->count; k++) {
                    part = &lod->parts[k];
                    for (n = 0; n < part->count; n++) {
                        D_80025C44->unk24(&part->prims[n], tex1, tex0);
                    }
                }
            }
            if (D_cara_D00354 == 0 && D_cara_D00358 == 0) {
                D_80025BEC->unk10(anim->dobj, D_cara_D00360[anim->curModel].models[0]);
            }
        }
    }
}

void func_cara_05B24(s32 chan) {
    s32 list;

    D_80025BDC->unk04(chan, 6, &list, 0);
    D_80025BE0->add(list, func_cara_05B7C, 0, 0x14);
}

void func_cara_05B7C(s32 chan) {
    CarAnim *anim;
    CarModel *cm;
    CarAnim **p;
    s32 j;
    s32 vis;
    f32 x;

    if (D_80025CF0.unk24 < 2) {
        func_cara_04074(1);
    }
    if (D_cara_B00004 != NULL && uvFtGetData('UVTX', 0x436) != NULL) {
        x = D_cara_B00004->unk3A8 * 0.005f;
        D_80025C80->unkD0(0x436, "u2", 2.0f * x);
        D_80025C80->unkD0(0x436, "v2", x);
    }
    for (p = D_cara_B00018; p < D_cara_B00018 + 8; p++) {
        anim = *p;
        if (anim == NULL) {
            return;
        }
        if (anim->curModel == -1) {
            return;
        }
        cm = &D_cara_D00360[anim->curModel];
        if (anim->unk30 != 0 && (anim->unk34 != 0 || (anim->cam != NULL && chan != anim->cam->chan))) {
            D_80025BEC->unk30(anim->dobj, 2);
            vis = 1;
        } else {
            D_80025BEC->unk38(anim->dobj, 2);
            vis = 0;
        }
        if (cm->unk58 != 0) {
            if (vis != 0 && anim->unk24 != 0) {
                for (j = 0; j < 4; j++) {
                    D_80025BEC->unk30(anim->wheels[j], 2);
                }
                func_cara_04ACC(anim, cm, chan);
            } else {
                for (j = 0; j < 4; j++) {
                    D_80025BEC->unk38(anim->wheels[j], 2);
                }
            }
        }
    }
}
void func_cara_05DE4(CarAnim *anim, s32 chan) {
    CarModel *cm;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 r;
    Mtx4F m;
    Vec3F v;
    s32 model;

    cm = &D_cara_D00360[anim->curModel];
    if (cm->models[1] > 0 && cm->models[2] > 0) {
        model = cm->models[0];
        D_80025BEC->unk28(anim->dobj, 0, &m);
        D_80025BDC->unk04(chan, 7, &v, 0);
        D_80025C04->sub(&v, &v, (Vec3F *)m.m[3]);
        dx = D_80025C04->dot(&v, (Vec3F *)m.m[0]);
        dy = D_80025C04->dot(&v, (Vec3F *)m.m[1]);
        dz = D_80025C04->dot(&v, (Vec3F *)m.m[2]);
        if (dy < 0.0f) {
            r = dz / dy;
            if (r >= -0.466f && r < -0.100334674f) {
                r = dx / dy;
                if (((r > 0) ? r : -r) <= 0.466f) {
                    if (r > 0.0f) {
                        model = cm->models[1];
                    } else {
                        model = cm->models[2];
                    }
                }
            }
        }
        D_80025BEC->unk10(anim->dobj, model);
    }
}

char *func_cara_05FE8(s32 color) {
    // the colour names in English, German and French (D_80025CF0.unk174 is the language)
    static char *D_cara_D009F8[3][21] = {
        {
            "RED", "YELLOW", "BLUE", "GREEN", "ORANGE", "BLACK", "SILVER",
            "GRAPE", "BABY BLUE", "RACING GREEN", "FUSCHIA", "GRAY", "SEA SPRAY", "BRONZE",
            "PINK", "SKY", "BURGUNDY", "PURPLE", "MIDNIGHT BLUE", "SPEARMINT", "CHARCOAL",
        },
        {
            "ROT", "GELB", "BLAU", "GR}N", "ORANGE", "SCHWARZ", "SILBER",
            "BORDEAUX", "HELLBLAU", "GRASGR}N", "PINK", "GRAU", "PETROL", "BRONZE",
            "ROSA", "HIMMELBLAU", "BURGUND", "LILA", "NACHTBLAU", "MINTGR}N", "SCHWARZ",
        },
        {
            "ROUGE", "JAUNE", "BLEU", "VERT", "ORANGE", "NOIR", "GRIS METAL",
            "LIE-DE-VIN", "BLEU PALE", "VERT BOUTEILLE", "FUCHSIA", "GRIS", "BLEU LAGON", "BRONZE",
            "ROSE", "BLEU CIEL", "BORDEAUX", "VIOLET", "BLEU NUIT", "MENTHE VERTE", "ANTHRACITE",
        },
    };

    if (color < -1 || color >= 21) {
        return "INVALID";
    }
    return D_cara_D009F8[D_80025CF0.unk174][color];
}

s32 func_cara_0603C(s32 dobj) {
    u16 i;

    for (i = 0; i < D_cara_B00038; i++) {
        if (dobj == D_cara_B00018[i]->dobj) {
            return i;
        }
    }
    return -1;
}

s32 func_cara_06094(CarAnim **out) {
    s32 i;

    for (i = 0; i < D_cara_B00038; i++) {
        out[i] = D_cara_B00018[i];
    }
    return D_cara_B00038;
}

s32 func_cara_060E0(void) {
    return D_cara_B00038;
}

void func_cara_060EC(CarAnim *anim) {
    if ((*D_80025C7C->cur)->unk220 >= 0) {
        D_80025C50->unk20(anim->light);
    } else {
        D_80025C50->unk20(-1);
    }
}

void func_cara_06158(s32 dobj, CarAnim *anim) {
    s32 c = anim->color;

    D_80025BEC->unk5C(dobj, D_cara_D00948[c], D_cara_D00948[c], 0);
    D_80025BEC->props(dobj, 4, func_cara_060EC, anim, 0);
}

// the module descriptor: the interface table's size and the entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(CaraInterface *);
} D_cara_D00AF4 = { 0x4C, 0, func_cara_00000 };

// cam.o: the game camera (camm): viewport, projection, chase/orbit modes, fog and the debug
// camera panel
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// fog settings (scene.o slot 0x24 copies a scene's)
typedef struct {
    /* 0x00 */ s32 mode;
    /* 0x04 */ f32 r;
    /* 0x08 */ f32 g;
    /* 0x0C */ f32 b;
    /* 0x10 */ f32 near;
    /* 0x14 */ f32 far;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 rate;
} CamFog; // size = 0x20

// a camera mode preset (the debug panel names the first eleven fields)
typedef struct {
    /* 0x00 */ f32 translate;
    /* 0x04 */ f32 rollGain;
    /* 0x08 */ f32 pitchGain;
    /* 0x0C */ f32 track;
    /* 0x10 */ f32 minRad;
    /* 0x14 */ f32 rad;
    /* 0x18 */ f32 el;
    /* 0x1C */ f32 maxEl;
    /* 0x20 */ f32 az;
    /* 0x24 */ f32 spdGain;
    /* 0x28 */ f32 accelGain;
    /* 0x2C */ f32 x;
    /* 0x30 */ f32 y;
    /* 0x34 */ f32 z;
    /* 0x38 */ s32 unk38;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ s32 next;
    /* 0x44 */ s32 unk44;
} CamMode; // size = 0x48

typedef struct {
    /* 0x000 */ s16 chan;
    /* 0x002 */ s16 player;
    /* 0x004 */ s16 x0;
    /* 0x006 */ s16 x1;
    /* 0x008 */ s16 y0;
    /* 0x00A */ s16 y1;
    /* 0x00C */ s32 fovMode;
    /* 0x010 */ s32 dirty;
    /* 0x014 */ f32 fovDeg;
    /* 0x018 */ f32 fovY;
    /* 0x01C */ f32 fovX;
    /* 0x020 */ f32 near;
    /* 0x024 */ f32 far;
    /* 0x028 */ f32 left;
    /* 0x02C */ f32 right;
    /* 0x030 */ f32 bottom;
    /* 0x034 */ f32 top;
    /* 0x038 */ f32 zoom;
    /* 0x03C */ f32 lod;
    /* 0x040 */ s32 unk40;
    /* 0x044 */ f32 minDist;
    /* 0x048 */ f32 maxDist;
    /* 0x04C */ f32 dist;
    /* 0x050 */ f32 unk50;
    /* 0x054 */ s32 unk54;
    /* 0x058 */ f32 unk58;
    /* 0x05C */ f32 unk5C;
    /* 0x060 */ f32 unk60;
    /* 0x064 */ f32 unk64;
    /* 0x068 */ u8 pad68[0xF8 - 0x68];
    /* 0x0F8 */ f32 unkF8;
    /* 0x0FC */ u8 padFC[0x13C - 0xFC];
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ s32 unk140;
    /* 0x144 */ f32 unk144;
    /* 0x148 */ s32 unk148;
    /* 0x14C */ f32 unk14C;
    /* 0x150 */ f32 az;
    /* 0x154 */ f32 el;
    /* 0x158 */ f32 roll;
    /* 0x15C */ f32 rad;
    /* 0x160 */ f32 curRad;
    /* 0x164 */ f32 curAz;
    /* 0x168 */ f32 curEl;
    /* 0x16C */ f32 curRoll;
    /* 0x170 */ f32 rate;
    /* 0x174 */ f32 unk174;
    /* 0x178 */ Vec3F up;
    /* 0x184 */ Vec3F pos;
    /* 0x190 */ f32 unk190;
    /* 0x194 */ u8 unk194;
    /* 0x195 */ u8 unk195;
    /* 0x198 */ s32 unk198;
    /* 0x19C */ f32 unk19C;
    /* 0x1A0 */ f32 unk1A0;
    /* 0x1A4 */ u8 unk1A4;
    /* 0x1A5 */ u8 unk1A5;
    /* 0x1A6 */ u8 unk1A6;
    /* 0x1A7 */ u8 unk1A7;
    /* 0x1A8 */ Mtx4F mtx;
    /* 0x1E8 */ void *target;
    /* 0x1EC */ s32 mode;
    /* 0x1F0 */ Vec3F tpos;
    /* 0x1FC */ f32 unk1FC;
    /* 0x200 */ f32 unk200;
    /* 0x204 */ f32 unk204;
    /* 0x208 */ f32 unk208;
    /* 0x20C */ f32 unk20C;
    /* 0x210 */ f32 unk210;
    /* 0x214 */ s32 *unk214;
    /* 0x218 */ s32 unk218;
    /* 0x21C */ s32 unk21C;
    /* 0x220 */ s32 env;
    /* 0x224 */ CamFog fog;
    /* 0x244 */ CamFog fog2;
    /* 0x264 */ u8 unk264;
} Camera; // size = 0x268

// per-player controls in the game state
typedef struct {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u8 pad14[0x24 - 0x14];
} GamePlayer; // size = 0x24

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8;
    /* 0x000C */ s32 unkC;
    /* 0x0010 */ u8 pad10[0x24 - 0x10];
    /* 0x0024 */ s32 unk24; // D_80025D14
    /* 0x0028 */ u8 pad28[0x54 - 0x28];
    /* 0x0054 */ s32 unk54;
    /* 0x0058 */ u8 pad58[0x7C - 0x58];
    /* 0x007C */ f32 unk7C;
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86;
    /* 0x0088 */ u8 pad88[0x98 - 0x88];
    /* 0x0098 */ u8 unk98[4];
    /* 0x009C */ s16 unk9C;
    /* 0x009E */ u8 pad9E[0xA0 - 0x9E];
    /* 0x00A0 */ s32 unkA0;
    /* 0x00A4 */ s32 unkA4;
    /* 0x00A8 */ u8 padA8[0xD4 - 0xA8];
    /* 0x00D4 */ s32 unkD4;
    /* 0x00D8 */ s32 unkD8;
    /* 0x00DC */ u8 padDC[0x18C - 0xDC];
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x6F74 - 0x190];
    /* 0x6F74 */ s32 unk6F74;
    /* 0x6F78 */ u8 pad6F78[0x6FA6 - 0x6F78];
    /* 0x6FA6 */ u8 unk6FA6;
    /* 0x6FA7 */ u8 pad6FA7[0x6FAA - 0x6FA7];
    /* 0x6FAA */ u8 unk6FAA;
    /* 0x6FAB */ u8 pad6FAB[0x6FD0 - 0x6FAB];
    /* 0x6FD0 */ GamePlayer players[4];
} GameState;

// interface table of this module
typedef struct {
    void *unk[0x38 / 4];
} CamInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void *unk00;
    void (*get)(s32 chanId, ...);
    void (*set)(s32 chanId, ...);
    void (*setMode)(s32 chanId, s32 mode);
    void (*setFrustum)(s32 chanId, f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);
    void (*setViewport)(s32 chanId, s32 x0, s32 x1, s32 y0, s32 y1);
    void *unk18;
    s32 (*alloc)(void);
    void (*free)(s32 chanId);
    void (*unk24)(s32 chanId);
    void (*setMatrix)(s32 chanId, Mtx4F *m);
} ChanInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 chanId);
    void *unk10[2];
    s16 (*unk18)(s32 id);
    void *unk1C[(0x38 - 0x1C) / 4];
    void (*unk38)(s32, s32);
    void *unk3C[2];
    void (*unk44)(s32 chanId, f32 lod);
} DobjInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x8 / 4];
    void (*set)(s32 env, ...);
    void (*get)(s32 env, ...);
    void *unk10;
    void (*unk14)(s32 chanId);
    void (*unk18)(s32 chanId, s32 env);
    void (*unk1C)(s32 env);
} UenvInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[2];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk30[(0x4C - 0x30) / 4];
    void (*mul)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *dst, Vec3F *src);
    f32 (*length)(Vec3F *v);
    void *unk10[2];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void *unk1C[2];
    void (*cross)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void (*add)(Vec3F *dst, Vec3F *a, Vec3F *b);
    void *unk2C[2];
    void (*sub)(Vec3F *dst, Vec3F *a, Vec3F *b);
} FvecInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00;
    void (*unk04)(s32 chanId);
    void (*unk08)(s32 chanId, s32);
    s32 (*unk0C)(s32 chanId);
    void *unk10[2];
    s32 (*unk18)(s32, s32);
    s32 (*unk1C)(s32, s32);
    s32 (*unk20)(s32, f32, f32, f32, f32, s32 *, f32 **, Vec3F **);
    void *unk24[(0x5C - 0x24) / 4];
    void (*unk5C)(s32);
    void *unk60[(0x70 - 0x60) / 4];
    void (*unk70)(s32 chanId, f32 lod);
    void *unk74[(0x84 - 0x74) / 4];
    s16 (*unk84)(s32);
} TerrInterface;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32);
} TextInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32 x);
    void *unk08[(0x34 - 0x08) / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvfx_rom.o (FXFX)
typedef struct {
    void *unk00;
    void (*unk04)(s32 chanId);
} FxInterface;

// interface table of uvsort_rom.o (SORT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 chanId);
} SortInterface;

// interface table of uvdbg_rom.o (UDBG)
typedef struct {
    void *unk00[0x20 / 4];
    void (*unk20)(s32 chanId);
} DbgInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x84 / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
    void *unkA0[(0xD0 - 0xA0) / 4];
    void (*unkD0)(s32, void (*)(s32));
} GuiInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*unk04)(s32 *graph, f32 x);
} GrphInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x54 / 4];
    s32 (*unk54)(Vec3F *a, Vec3F *b, s32, s32, s32, s32, void *hit);
} IsectInterface;

// interface table of gamegui.o (ggui) and other modules with a per-camera hook
typedef struct {
    void *unk00[0x20 / 4];
    void (*unk20)(s32 chanId);
} GguiInterface;

typedef struct {
    void *unk00;
    void (*unk04)(s32 chanId);
    void *unk08;
    void (*unk0C)(s32 chanId);
    void (*unk10)(s32 chanId);
} HookInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00;
    void (*unk04)(void *h, s16 sound, s32, f32 vol, f32 pitch, f32 pan, Mtx4F *m);
    void *unk08[(0x48 - 0x08) / 4];
    f32 (*unk48)(void);
    void *unk4C[(0xCC - 0x4C) / 4];
    void (*unkCC)(void *h);
} SndInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x8 / 4];
    f32 (*unk08)(f32 target, f32 cur, f32 rate);
    f32 (*unk0C)(f32 target, f32 cur, f32 rate);
    void *unk10[(0x1C - 0x10) / 4];
    void (*unk1C)(Vec3F v, f32 *rad, f32 *az, f32 *el);
    void (*unk20)(f32 rad, f32 az, f32 el, Vec3F *out);
    void *unk24[2];
    f32 (*unk2C)(f32);
    f32 (*unk30)(f32);
    f32 (*unk34)(f32);
    void *unk38;
    void (*unk3C)(Mtx4F *m, f32 *x, f32 *y, f32 *z, f32 *a, f32 *b, f32 *c);
    void *unk40[(0x50 - 0x40) / 4];
    void (*unk50)(Mtx4F *dst, Mtx4F *a, Mtx4F *b, f32 t);
    void *unk54[(0xE0 - 0x54) / 4];
    void (*unkE0)(Vec3F *dst, Vec3F *a, Vec3F *b, f32 t);
    void *unkE4[(0x104 - 0xE4) / 4];
    void (*unk104)(s32 win, char *label, s32, f32 min, f32 max, void *value, s32 *out);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    s8 pad0[8];
    s8 unk8;
    s8 unk9;
    s8 padA[0xD8 - 0xA];
    CamFog fog;
} Scene;

typedef struct {
    void *unk00[0x24 / 4];
    void (*copyFog)(CamFog *dst, CamFog *src);
    void *unk28;
    Scene *cur;
} ScenInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s32 player, s32 mask);
    s32 (*unk20)(s32 player);
    s32 (*unk24)(s32 player);
    void *unk28[2];
    s32 (*unk30)(Camera *cam);
    void *unk34[3];
    u8 *unk40;
} RplyInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(void *spline, f32, s32);
    void (*unk0C)(f32 *, void *spline, Vec3F *, s32);
    void (*unk10)(void *spline);
    void *unk14[(0x44 - 0x14) / 4];
    void (*unk44)(void *spline, f32 *, f32 *);
} TdataInterface;

// interface table of rain.o (rain)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32 chanId, f32, f32);
    void (*unk08)(s32, s32);
    void (*unk0C)(s32, s32);
} RainInterface;

// interface table of env.o (envm)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 chanId, f32 *out);
    void *unk0C;
    s32 (*unk10)(Vec3F *pos, CamFog *fog, u8 *);
    void *unk14;
    s32 (*unk18)(Vec3F *pos, Vec3F *dir, CamFog *fog);
} EnvInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x50 / 4];
    u8 *unk50;
} CaudInterface;

// interface table of expl.o (expl)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unkC)(Vec3F *pos, f32 *out);
} ExplInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(void *car, s32, s32, s32);
    void *unk18[(0x2C - 0x18) / 4];
    void *(*unk2C)(s32);
    void *unk30;
    void (*unk34)(s32 chanId);
    void *unk38;
    s32 (*unk3C)(s32);
} CaraInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern UenvInterface *D_80025BF8;  // uvenv_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern TerrInterface *D_80025C1C;  // uvterra_rom.o
extern TextInterface *D_80025C20;  // uvtexture_rom.o
extern MathInterface *D_80025C2C;  // uvmath_rom.o
extern FxInterface *D_80025C40;    // uvfx_rom.o
extern SortInterface *D_80025C4C;  // uvsort_rom.o
extern DbgInterface *D_80025C58;   // uvdbg_rom.o
extern GuiInterface *D_80025C64;   // uvgui_rom.o
extern GrphInterface *D_80025C68;  // uvgrph_rom.o
extern IsectInterface *D_80025C6C; // uvisect_rom.o
extern HookInterface *D_80025C70;  // uvpfx_rom.o
extern GguiInterface *D_80025C74;  // gamegui.o
extern SndInterface *D_80025C78;   // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern RplyInterface *D_80025C90;  // replay.o
extern HookInterface *D_80025C94;
extern HookInterface *D_80025C98;
extern HookInterface *D_80025C9C;  // spray.o
extern TdataInterface *D_80025CB0; // tdata.o
extern RainInterface *D_80025CB4;  // rain.o
extern EnvInterface *D_80025CB8;   // env.o
extern HookInterface *D_80025CBC;  // ripple.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern HookInterface *D_80025CCC;
extern ExplInterface *D_80025CD0;  // expl.o
extern GameState D_80025CF0;

// Thirteen presets; the fourteenth (mode 13, the attract-mode orbit) is func_camm_04558's static,
// emitted right after this table, and callers index it as D_camm_D00000[13].
CamMode D_camm_D00000[13] = {
    { 0.0f, 0.5f, 0.75f, 3.8f, 0.0f, 6.0f, 0.5f, 1.57f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1, 1, 3, 4 },
    { 1.0f, 0.65f, 1.0f, 3.8f, 2.5f, 4.36f, 0.13f, 0.36f, 0.0f, 0.01f, 0.02f, 0.0f, -0.5f, 1.5f, 1, 1, 2, 4 },
    { 1.0f, 0.3f, 1.25f, 2.3f, 3.0f, 7.0f, 0.23f, 0.35f, 0.0f, 0.04f, 0.04f, 0.0f, 0.32f, 1.3f, 1, 1, 3, 5 },
    { 0.0f, 1.0f, 0.9f, 15.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.8f, 1.1f, 0, 0, 1, 6 },
    { 0.0f, -0.65f, -1.0f, 3.8f, 2.5f, 4.36f, 0.13f, 0.36f, 3.14f, 0.01f, 0.02f, 0.0f, 0.5f, 1.5f, 1, 1, -1, -1 },
    { 0.0f, -0.3f, -1.25f, 2.3f, 3.0f, 7.0f, 0.23f, 0.35f, 3.14f, 0.04f, 0.04f, 0.0f, -0.32f, 1.3f, 1, 1, -1, -1 },
    { 0.0f, -1.0f, -0.9f, 30.0f, 1.0f, 1.0f, 0.0f, 0.0f, 3.14f, 0.0f, 0.0f, 0.0f, -1.7f, 0.9f, 0, 0, -1, -1 },
    { 0.0f, 0.5f, 0.0f, 10.0f, 4.0f, 4.0f, 0.0f, 0.0f, 1.6f, 0.0f, 0.0f, 0.15f, 0.0f, 1.6f, 1, 0, -1, -1 },
    { 0.0f, 0.5f, 0.0f, 10.0f, 4.0f, 4.0f, 0.0f, 0.0f, -1.6f, 0.0f, 0.0f, -0.6f, 0.0f, 1.6f, 1, 0, -1, -1 },
    { 1.0f, 0.5f, 1.0f, 3.8f, 4.0f, 8.12f, 0.13f, 0.3f, 0.0f, 0.01f, 0.02f, 0.0f, 0.32f, 1.4f, 1, 1, 3, 11 },
    { 1.0f, 0.5f, 1.0f, 3.8f, 3.25f, 5.0f, 0.14f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 1, 1, 3, 12 },
    { 0.0f, -0.5f, -1.0f, 3.8f, 4.0f, 8.12f, 0.13f, 0.3f, 3.14f, 0.01f, 0.02f, 0.0f, -0.32f, 1.4f, 1, 1, -1, -1 },
    { 0.0f, -0.5f, -1.0f, 3.8f, 3.25f, 5.0f, 0.14f, 0.5f, 3.14f, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 1, 1, -1, -1 },
};

// defined after func_camm_04558: initialised .data follows definition order, and these follow
// that function's static in the ROM
extern s32 D_camm_D003F0; // mode-change sound played
extern s32 D_camm_D003F4[8];
extern s32 D_camm_D00414[8];
extern s32 D_camm_D00434[8];
extern Vec3F D_camm_D00454;



static s32 D_camm_B00000;
static s32 D_camm_B00004;         // current camera (interface slot 0x30)
f32 D_camm_B00008;         // level-of-detail scale (interface slot 0x34)
CaraInterface *D_camm_B0000C;     // caranim.o
s32 D_camm_B00010;         // line-of-sight timer
s32 D_camm_B00014;         // environment update timer
Camera *D_camm_B00018[8];  // cameras by channel
Camera *D_camm_B00038;     // camera being edited in the debug panel
static s32 D_camm_B0003C;         // number of cameras

void func_camm_00128(void);
void func_camm_00130(Camera *cam, s32 env);
Camera *func_camm_00190(void);
void func_camm_0076C(Camera *cam);
void func_camm_007C0(Camera *cam);
void func_camm_00C0C(Camera *cam);
void func_camm_00E80(Camera *cam);
void func_camm_0116C(Camera *cam, s32 mode);
void func_camm_0154C(Camera *cam);
void func_camm_015C0(Camera *cam);
void func_camm_018E0(Camera *cam, void *target);
void func_camm_01B2C(Camera *cam, void *target, CamMode *m);
void func_camm_01D3C(Camera *cam, void *target, CamMode *m);
void func_camm_02158(Camera *cam, void *target, CamMode *m);
void func_camm_0225C(Camera *cam);
void func_camm_022E0(Camera *cam, void *target);
void func_camm_0263C(Camera *cam);
void func_camm_02934(Camera *cam, void *target, CamMode *m);
s32 func_camm_02E08(Camera *cam);
void func_camm_02FEC(Mtx4F *m, f32 t);
void func_camm_0317C(Camera *cam);
void func_camm_031B4(Camera *cam);
void func_camm_03394(Camera *cam, ...);
void func_camm_03A20(Camera *cam, f32 zoom);
void func_camm_03A9C(Camera *cam, Mtx4F *m);
void func_camm_03ACC(s32 parent);
void func_camm_04080(s32 arg0);
void func_camm_04094(s32 arg0);
void func_camm_040D0(Camera *cam, CamFog *src);
void func_camm_042FC(Camera *cam);
void func_camm_04558(Camera *cam);

void func_camm_00000(CamInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk[0x00 / 4] = func_camm_00128;
    iface->unk[0x28 / 4] = func_camm_03A9C;
    iface->unk[0x04 / 4] = func_camm_00190;
    iface->unk[0x2C / 4] = func_camm_03ACC;
    iface->unk[0x08 / 4] = func_camm_0076C;
    iface->unk[0x0C / 4] = func_camm_00E80;
    iface->unk[0x10 / 4] = func_camm_0116C;
    iface->unk[0x14 / 4] = func_camm_0154C;
    iface->unk[0x18 / 4] = func_camm_0317C;
    iface->unk[0x1C / 4] = func_camm_031B4;
    iface->unk[0x20 / 4] = func_camm_03394;
    iface->unk[0x24 / 4] = func_camm_03A20;
    iface->unk[0x30 / 4] = &D_camm_B00004;
    iface->unk[0x34 / 4] = &D_camm_B00008;
    D_camm_B00008 = 1.0f;
    D_camm_B0003C = 0;
    uvFtAcquire('UVFT', 3);
    D_camm_B0000C = uvModuleGet('cara');
    D_camm_B00010 = uvTimerAlloc((s32) "LOSCHECK");
    D_camm_B00014 = uvTimerAlloc((s32) "CAMENVUPDATE");
}

void func_camm_00128(void) {
}

void func_camm_00130(Camera *cam, s32 env) {
    if (env != -1) {
        D_80025BF8->unk1C(cam->env);
    }
    D_80025BF8->unk18(cam->chan, cam->env);
}

Camera *func_camm_00190(void) {
    Mtx4F m;
    Camera *cam;
    HookInterface *hook;

    cam = _uvMemAllocAlign8(sizeof(Camera));
    switch (D_camm_B0003C) {
        case 0:
            cam->env = 4;
            break;
        case 1:
            cam->env = 5;
            break;
        case 2:
            cam->env = 6;
            break;
        case 3:
            cam->env = 7;
            break;
        default:
            cam->env = -1;
    }
    if (cam->env >= 0) {
        uvFtAcquire('UVEN', cam->env);
    }
    D_camm_B0003C++;
    cam->chan = D_80025BDC->alloc();
    cam->player = 0;
    cam->unk13C = 0;
    cam->unkF8 = 0.0f;
    D_80025BDC->set(cam->chan, 5, 0, 0x13F, 0, 0xEF, 0);
    func_camm_03394(cam, 1, 0, 0);
    cam->x0 = 0x13;
    cam->x1 = 0x128;
    cam->y1 = 0xDD;
    cam->y0 = 0x12;
    cam->fovMode = 1;
    cam->dirty = 1;
    cam->fovDeg = 74.99999f;
    switch (D_80025CF0.unk6FAA) {
        case 0:
            cam->fovY = 75.0f * 0.01745329f;
            break;
        case 1:
            cam->fovY = 120.0f * 0.01745329f;
            D_80025CF0.unk54 = 0;
            break;
        case 2:
            cam->fovY = 40.0f * 0.01745329f;
            D_80025CF0.unk54 = 0;
            break;
        default:
            cam->fovY = 75.0f * 0.01745329f;
    }
    if (D_80025CF0.unk6F74 == 2 || D_80025CF0.unkA4 == 6) {
        cam->fovY = 75.0f * 0.01745329f;
    }
    cam->unk40 = 0;
    cam->minDist = 0.0f;
    cam->dist = 0.0f;
    cam->unk54 = 2;
    cam->unk140 = 0;
    cam->unk144 = 0.0f;
    cam->unk148 = 1;
    cam->unk14C = 0.0f;
    cam->az = 0.0f;
    cam->el = 0.0f;
    cam->roll = 0.0f;
    cam->rad = 0.0f;
    cam->curRad = 0.0f;
    cam->curAz = 0.0f;
    cam->curEl = 0.0f;
    cam->curRoll = 0.0f;
    cam->rate = 0.0f;
    cam->unk174 = 0.0f;
    cam->up.x = 0.0f;
    cam->up.y = 0.0f;
    cam->pos.x = 0.0f;
    cam->pos.y = 0.0f;
    cam->pos.z = 0.0f;
    cam->unk190 = 0.0f;
    cam->unk194 = 0;
    cam->unk195 = 0;
    cam->unk198 = 0;
    cam->unk1A0 = 0.0f;
    cam->unk1A4 = 0;
    cam->unk1A5 = 0;
    cam->unk1A6 = 0;
    cam->unk1A7 = 0;
    cam->unk64 = cam->unk58 = 20.0f;
    cam->up.z = cam->unk50 = cam->lod = cam->zoom = 1.0f;
    cam->near = 1.f;
    cam->far = 300.0f;
    cam->maxDist = 200.0f;
    cam->unk5C = 1.0;
    cam->unk60 = 200.0;
    cam->unk19C = 0.f;
    D_80025BFC->identity(&m);
    func_camm_03A9C(cam, &m);
    cam->target = NULL;
    cam->mode = -1;
    cam->unk214 = NULL;
    cam->unk1FC = 0.0f;
    cam->tpos.x = 0.0f;
    cam->unk200 = 0.0f;
    cam->tpos.y = 0.0f;
    cam->unk204 = 0.0f;
    cam->tpos.z = 0.0f;
    cam->unk208 = 0.0f;
    cam->unk20C = 0.0f;
    cam->unk210 = 0.0f;
    func_camm_00130(cam, D_80025C84->cur->unk9);
    D_80025C84->copyFog(&cam->fog, &D_80025C84->cur->fog);
    D_80025C84->copyFog(&cam->fog2, &D_80025C84->cur->fog);
    cam->unk21C = 0;
    cam->unk264 = 0;
    D_camm_B00018[cam->chan] = cam;
    D_80025BDC->setMode(cam->chan, 2);
    D_80025C4C->unk0C(cam->chan);
    D_80025BEC->unk0C(cam->chan);
    D_80025BF8->unk14(cam->chan);
    D_80025C1C->unk04(cam->chan);
    D_80025C40->unk04(cam->chan);
    D_80025C58->unk20(cam->chan);
    D_80025C74->unk20(cam->chan);
    if (D_80025C94 != NULL) {
        D_80025C94->unk04(cam->chan);
    }
    if (D_80025CBC != NULL) {
        D_80025CBC->unk0C(cam->chan);
    }
    if (D_80025C98 != NULL) {
        D_80025C98->unk04(cam->chan);
    }
    if (D_80025C9C != NULL) {
        D_80025C9C->unk04(cam->chan);
    }
    if (D_80025CCC != NULL) {
        D_80025CCC->unk10(cam->chan);
    }
    if (D_80025C70 != NULL) {
        D_80025C70->unk04(cam->chan);
    }
    if ((hook = uvModuleGetLoaded('slct')) != NULL) {
        hook->unk0C(cam->chan);
    }
    if ((hook = uvModuleGetLoaded('cara')) != NULL) {
        ((CaraInterface *)hook)->unk34(cam->chan);
    }
    if (D_80025CB4 != NULL) {
        cam->unk218 = D_80025CB4->unk04(cam->chan, 1.0f, 0);
        D_80025CB4->unk08(cam->unk218, 1);
    }
    D_80025C1C->unk08(cam->chan, D_80025C84->cur->unk8);
    return cam;
}

void func_camm_0076C(Camera *cam) {
    D_camm_B0003C--;
    D_80025BDC->free(cam->chan);
    cam->chan = -1;
}

// Fog update. `fog` is assigned once and copy-propagated into every use, so each use is the
// address expression `cam + 0x224`; the unk10 branch writes through it (`fog->rate`), which makes
// that expression partially available above the unk18 branch, and code motion then computes it
// before func_camm_040D0 and carries it across the call in the shared optimiser slot (0x70).
void func_camm_007C0(Camera *cam) {
    CamFog tmp;
    s32 fogMode;
    s32 pad1;
    CamFog *src;
    f32 t;
    f32 x;
    f32 r;
    f32 g;
    f32 b;
    CamFog *fog;
    Vec3F *p;

    if (cam == NULL) {
        return;
    }
    uvTimerStart(D_camm_B00014);
    if (D_80025CF0.unk6F74 == 2) {
        fogMode = 0;
    } else {
        fogMode = D_80025CF0.unk6FA6;
    }
    fog = &cam->fog;
    if (cam->unk21C != 0 || D_80025CF0.unkA4 == 6) {
        if (D_80025CF0.unkA4 != 6) {
            D_80025C84->copyFog(&cam->fog, &D_80025C84->cur->fog);
        }
    } else if (fogMode == 1) {
        fog->mode = 2;
        fog->r = fog->g = fog->b = 0.0f;
        fog->near = 0.3f;
        fog->far = 1.0f;
        fog->unk18 = 300.0f;
        fog->rate = 1.0f;
    } else if (fogMode == 2) {
        func_camm_00C0C(cam);
        func_camm_040D0(cam, &cam->fog2);
    } else {
        p = (Vec3F *)&cam->mtx.m[3][0];
        if (D_80025CB8->unk10(p, &tmp, &cam->unk264)) {
            src = &cam->fog2;
            D_80025C84->copyFog(src, &tmp);
            fog->rate = src->rate;
        }
        if (D_80025CB8->unk18(p, (Vec3F *)&cam->mtx.m[1][0], &tmp)) {
            func_camm_040D0(cam, &tmp);
            fog->rate = tmp.rate;
        } else {
            func_camm_040D0(cam, &cam->fog2);
        }
        if (D_80025CB8->unk08(cam->chan, &x)) {
            cam->fog.unk18 = x;
        }
    }
    if (D_80025CB4 != NULL && cam->unk214 != NULL) {
        D_80025CB4->unk0C(cam->unk218, cam->unk214[1]);
    }
    if (D_80025C84->cur->unk9 >= 0) {
        D_80025BF8->get(D_80025C84->cur->unk9, 10, &r, &g, &b, 0);
        if (fog->near > 0.0f) {
            t = 1.0f - fog->far;
            r = fog->far * fog->r + t * r;
            g = fog->far * fog->g + t * g;
            b = fog->far * fog->b + t * b;
        }
        D_80025BF8->set(cam->env, 10, r, g, b, 7, fog->unk18, 1, fog->r, fog->g, fog->b, 0);
        if (fog->mode == 1) {
            D_80025BF8->set(cam->env, 2, fog->near, fog->far, 0);
        } else {
            D_80025BF8->set(cam->env, 3, fog->near, fog->far, 0);
        }
        if (fog->unk18 != cam->far) {
            cam->far = fog->unk18;
            func_camm_031B4(cam);
        }
    }
    uvTimerStop(D_camm_B00014);
}

void func_camm_00C0C(Camera *cam) {
    s32 pad;
    CamFog *fog;

    if (cam == NULL) {
        return;
    }
    cam->fog2.mode = 2;
    cam->fog2.near = 0.3f;
    cam->fog2.far = 1.0f;
    cam->fog2.unk18 = 300.0f;
    cam->fog.rate = 0.5f;
    fog = &cam->fog2;
    fog->r += D_80025C2C->randF() * D_80025CF0.unk80 * D_camm_D003F4[cam->chan];
    fog->g += D_80025C2C->randF() * D_80025CF0.unk80 * D_camm_D00414[cam->chan];
    fog->b += D_80025C2C->randF() * D_80025CF0.unk80 * D_camm_D00434[cam->chan];
    if (fog->r > 1.0f) {
        fog->r = 1.0f;
        D_camm_D003F4[cam->chan] = -1;
    } else if (fog->r < 0.0f) {
        fog->r = 0.0f;
        D_camm_D003F4[cam->chan] = 1;
    }
    if (fog->g > 1.0f) {
        fog->g = 1.0f;
        D_camm_D00414[cam->chan] = -1;
    } else if (fog->g < 0.0f) {
        fog->g = 0.0f;
        D_camm_D00414[cam->chan] = 1;
    }
    if (fog->b > 1.0f) {
        fog->b = 1.0f;
        D_camm_D00434[cam->chan] = -1;
    } else if (fog->b < 0.0f) {
        fog->b = 0.0f;
        D_camm_D00434[cam->chan] = 1;
    }
}

void func_camm_00E80(Camera *cam) {
    s32 active;
    s32 *p;

    active = 1;
    D_80025BDC->get(cam->chan, 7, &cam->pos, 8, &cam->up, 0);
    if (cam->dirty) {
        func_camm_031B4(cam);
    }
    if (cam->target != NULL && !cam->unk1A4) {
        p = *(s32 **)((u8 *)cam->target + 0x3A0);
        if (p != NULL && *(f32 *)((u8 *)p + 0xA08) > 2.0f) {
            active = 0;
        }
        if (D_80025CF0.unk86 == 0 && cam->unk13C != 0) {
            func_camm_0116C(cam, -1);
        }
        if (D_80025CF0.unk86 != 0) {
            func_camm_04558(cam);
        } else if ((D_80025CF0.unk9C == 1 && D_80025CF0.unk8 == -1) || D_80025CF0.unk9C == 2 ||
                   (D_80025CF0.unkC != 0 && D_80025CF0.unkA0 == 0)) {
            if (!D_80025C90->unk30(cam)) {
                func_camm_04558(cam);
            }
        } else if (cam->unk140 == 2) {
            func_camm_042FC(cam);
            active = 0;
        } else if (cam->unk140 == 5) {
            func_camm_04558(cam);
        } else if (cam->unk140 == 3 || D_80025CF0.unkA4 == 6 || cam->unk140 == 4) {
            func_camm_015C0(cam);
        } else {
            active = 0;
        }
    }
    if (D_80025CF0.unk54 && active) {
        D_80025C1C->unk5C(1);
    } else {
        D_80025C1C->unk5C(0);
    }
    cam->unk13C = D_80025CF0.unk86;
    D_80025BDC->setMatrix(cam->chan, &cam->mtx);
    func_camm_007C0(cam);
    cam->lod = 0.78539807f / cam->fovX * D_camm_B00008 * cam->zoom;
    D_80025C1C->unk70(cam->chan, cam->lod);
    D_80025BEC->unk44(cam->chan, cam->lod);
    if (D_80025C94 != NULL) {
        D_80025C94->unk0C(cam->chan);
    }
}

void func_camm_0116C(Camera *cam, s32 mode) {
    CamMode *p;
    void *target;
    Mtx4F m1;
    Mtx4F m2;

    target = cam->target;
    if (mode < 0) {
        p = &D_camm_D00000[func_camm_02E08(cam)];
    } else {
        p = &D_camm_D00000[mode];
    }
    D_camm_B0000C->unk14(target, 0x1C, p->unk38, 0);
    func_camm_03A20(cam, 1.0f);
    *D_80025C90->unk40 = 2;
    cam->unk1FC = p->x;
    cam->unk200 = p->y;
    cam->unk204 = p->z;
    cam->unk195 = 0;
    cam->unk194 = 0;
    cam->unk174 = 0.0f;
    cam->unk190 = 0.0f;
    D_80025BFC->copy(&m1, (Mtx4F *)((u8 *)target + 0x358));
    D_80025BFC->translate(&m1, cam->unk1FC, cam->unk200, 0.0f);
    D_80025C80->unk3C(&m1, &cam->tpos.x, &cam->tpos.y, &cam->tpos.z, &cam->unk208, &cam->unk20C, &cam->unk210);
    cam->tpos.z += cam->unk204;
    cam->curAz = cam->az = cam->unk208 + p->az;
    cam->curEl = cam->el = -cam->unk20C * p->pitchGain + p->el;
    cam->curRad = cam->rad = p->rad;
    cam->curRoll = cam->roll = cam->unk210 * p->rollGain;
    if (cam->unk1A5) {
        func_camm_02158(cam, target, p);
    }
    uvTimerStart(D_camm_B00010);
    if (p->unk38 && !D_80025CF0.unkD4) {
        if (cam->unk1A6 && p->unk3C) {
            func_camm_022E0(cam, target);
        }
        if (cam->unk1A7 && p->unk3C) {
            func_camm_0263C(cam);
        }
        if (cam->rad < p->minRad) {
            cam->rad = p->minRad;
            cam->el = -cam->unk20C * p->pitchGain + p->maxEl;
        }
        cam->curRad = cam->rad;
        cam->curAz = cam->az;
        cam->curEl = cam->el;
        cam->curRoll = cam->roll;
    }
    uvTimerStop(D_camm_B00010);
    cam->unk148 = -cam->unk148;
    cam->unk14C = cam->az;
    D_80025BFC->copy(&m2, (Mtx4F *)((u8 *)target + 0x358));
    D_80025BFC->translate(&m2, cam->unk1FC, cam->unk200, 0.0f);
    m2.m[0][1] = 0.0f;
    m2.m[0][2] = 0.0f;
    m2.m[1][0] = 0.0f;
    m2.m[1][2] = 0.0f;
    m2.m[2][0] = 0.0f;
    m2.m[2][1] = 0.0f;
    m2.m[0][0] = 1.0f;
    m2.m[1][1] = 1.0f;
    m2.m[2][2] = 1.0f;
    D_80025BFC->rotate(&m2, cam->curAz, 'z');
    D_80025BFC->rotate(&m2, cam->curRoll, 'y');
    D_80025BFC->rotate(&m2, -cam->curEl, 'x');
    D_80025BFC->translate(&m2, 0.0f, -cam->curRad, cam->unk204);
    D_80025BFC->copy(&cam->mtx, &m2);
}

void func_camm_0154C(Camera *cam) {
    if (cam->unk264) {
        D_80025C84->copyFog(&cam->fog, &D_80025C84->cur->fog);
        D_80025C84->copyFog(&cam->fog2, &D_80025C84->cur->fog);
        cam->unk264 = 0;
    }
}

void func_camm_015C0(Camera *cam) {
    static s32 D_camm_B00040[2];
    CamMode *p;
    void *target;
    s32 mask;
    Mtx4F m;
    s32 pad1;
    s32 pad2;

    target = cam->target;
    if (D_80025CF0.unk18C && D_80025C90->unk1C(cam->player, 0x100)) {
        cam->unk40 = !cam->unk40;
    }
    if (cam->unk40) {
        func_camm_018E0(cam, target);
        return;
    }
    cam->unk50 += D_80025CF0.unk80;
    if (cam->unk50 > 0.3f) {
        cam->unk50 = 0.3f;
    }
    func_camm_03A20(cam, 1.0f);
    if (D_80025CF0.unkA4 == 6) {
        mask = 8;
    } else {
        mask = D_80025CF0.players[cam->player].unkC;
    }
    if (!D_80025CF0.unk98[cam->player]) {
        mask = 0;
    }
    if (D_80025CF0.unk86 == 0 && D_80025C90->unk1C(cam->player, mask)) {
        p = &D_camm_D00000[cam->mode];
        if (cam->mode == 3 && D_camm_B0003C == 2) {
            cam->mode = 9;
        } else if (cam->mode == 3 && D_camm_B0003C >= 3) {
            cam->mode = 10;
        } else {
            cam->mode = p->next;
        }
        p = &D_camm_D00000[cam->mode];
        D_camm_B0000C->unk14(target, 0x1C, p->unk38, 0);
        if (!D_camm_D003F0) {
            D_80025BFC->identity(&m);
            D_80025C78->unkCC(D_camm_B00040);
            D_80025C78->unk04(D_camm_B00040, 0x52, 0x7FFF, D_80025C78->unk48() * 0.8f, 1.0f, 0.0f, &m);
            D_camm_D003F0 = 1;
        }
        *D_80025CC4->unk50 = 1;
    } else {
        p = &D_camm_D00000[func_camm_02E08(cam)];
        if (!p->unk38) {
            D_camm_B0000C->unk14(target, 0x1C, p->unk38, 0);
        }
        D_camm_D003F0 = 0;
    }
    func_camm_01B2C(cam, target, p);
}

void func_camm_018E0(Camera *cam, void *target) {
    Mtx4F m;
    Vec3F *pos;
    f32 d;
    f32 lim;
    f32 unused;
    f32 dx;
    f32 dy;
    f32 dz;

    D_80025BFC->copy(&m, (Mtx4F *)((u8 *)target + 0x358));
    dx = cam->mtx.m[3][0] - m.m[3][0];
    dy = cam->mtx.m[3][1] - m.m[3][1];
    dz = cam->mtx.m[3][2] - m.m[3][2];
    d = D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz);
    if (d > 0.0f) {
        dx /= d;
        dy /= d;
        dz /= d;
    }
    pos = (Vec3F *)&cam->mtx.m[3][0];
    if (d < cam->minDist) {
        lim = cam->minDist - d;
        pos->x += lim * dx;
        pos->y += lim * dy;
        pos->z += lim * dz;
        d = cam->minDist;
    } else if (cam->maxDist < d) {
        lim = d - cam->maxDist;
        pos->x -= lim * dx;
        pos->y -= lim * dy;
        pos->z -= lim * dz;
        d = cam->maxDist;
    }
    cam->dist = d;
    func_camm_03A20(cam, D_80025C68->unk04(&cam->unk54, d));
    func_camm_02FEC(&cam->mtx, cam->unk50);
    cam->unk50 -= D_80025CF0.unk80;
    if (cam->unk50 < 0.0f) {
        cam->unk50 = 0;
    }
    D_80025BFC->mul(&cam->mtx, &m, &cam->mtx);
    D_camm_B0000C->unk14(target, 0x1C, 1, 0);
    D_80025BEC->unk38(*(s32 *)((u8 *)target + 8), 4);
}

void func_camm_01B2C(Camera *cam, void *target, CamMode *p) {
    Mtx4F m;

    D_80025BFC->copy(&m, (Mtx4F *)((u8 *)target + 0x358));
    D_80025BFC->translate(&m, cam->unk1FC, cam->unk200, 0);
    D_80025C80->unk3C(&m, &cam->tpos.x, &cam->tpos.y, &cam->tpos.z, &cam->unk208, &cam->unk20C, &cam->unk210);
    cam->tpos.z += cam->unk204;
    cam->el = -cam->unk20C * p->pitchGain;
    cam->az = cam->unk208 + p->az;
    cam->rad = p->rad;
    cam->roll = cam->unk210 * p->rollGain;
    func_camm_01D3C(cam, target, p);
    cam->el += p->el * (1.0f - cam->unk190);
    if (cam->unk1A5) {
        func_camm_02158(cam, target, p);
    }
    uvTimerStart(D_camm_B00010);
    if (p->unk38 && !D_80025CF0.unkD4) {
        if (cam->unk1A6 && p->unk3C) {
            func_camm_022E0(cam, target);
        }
        if (cam->unk1A7 && p->unk3C) {
            func_camm_0263C(cam);
        }
        if (cam->rad < p->minRad) {
            cam->rad = p->minRad;
            cam->el = -cam->unk20C * p->pitchGain + p->maxEl;
        }
    }
    uvTimerStop(D_camm_B00010);
    if (cam->unk195) {
        func_camm_0225C(cam);
    }
    func_camm_02934(cam, target, p);
}

void func_camm_01D3C(Camera *cam, void *target, CamMode *p) {
    f32 blend;
    f32 a;
    f32 t;
    f32 speed;
    u16 surface;
    f32 az;
    f32 el;
    f32 rad;
    f32 b;
    Vec3F v;
    Vec3F n;
    Vec3F up;

    up = D_camm_D00454;
    surface = *(u16 *)((u8 *)target + 0x3F2);
    if (p->translate == 0.0f) {
        cam->unk174 = 0.0f;
        cam->unk190 = 0.0f;
        cam->unk194 = 0;
        return;
    }
    if (surface == 2 || surface == 3) {
        if (cam->unk194 < 3) {
            cam->unk194++;
            blend = 0.0f;
        } else {
            blend = 1.0f;
            cam->unk194 = 6;
        }
    } else if (cam->unk194 >= 4) {
        blend = 1.0f;
        cam->unk194--;
    } else {
        cam->unk194 = 0;
        blend = 0.0f;
    }
    speed = D_80025C04->length((Vec3F *)((u8 *)target + 0x3DC)) / 7.0f;
    if (speed < 0.0f) {
        speed = 0.0f;
    } else if (speed > 1.0f) {
        speed = 1.0f;
    }
    if (D_80025CF0.unkD8) {
        t = speed;
    } else {
        t = blend * speed;
    }
    if (cam->rate != 0.0f) {
        cam->unk190 = D_80025C80->unk0C(t, cam->unk190, cam->rate);
    } else {
        cam->unk190 = t;
    }
    a = D_80025C04->dot((Vec3F *)((u8 *)cam->target + 0x3DC), (Vec3F *)((u8 *)target + 0x368)) / 50.0f;
    if (a < 0.0f) {
        a = 0.0f;
    } else if (a > 1.0f) {
        a = 1.0f;
    }
    t = p->translate * a * (1.0f - cam->unk190);
    if (cam->rate != 0.0f) {
        cam->unk174 = D_80025C80->unk0C(t, cam->unk174, cam->rate);
    } else {
        cam->unk174 = t;
    }
    if (cam->unk174 != 0.0f || cam->unk190 != 0.0f) {
        D_80025C80->unk20(cam->rad, cam->az - 1.5707963f, cam->el, &v);
        if (cam->unk174 != 0.0f) {
            n.x = -((Vec3F *)((u8 *)target + 0x368))->x;
            n.y = -((Vec3F *)((u8 *)target + 0x368))->y;
            n.z = -((Vec3F *)((u8 *)target + 0x368))->z;
            D_80025C80->unkE0(&v, &v, &n, cam->unk174);
        }
        if (cam->unk190 != 0.0f) {
            n.x = -((Vec3F *)((u8 *)target + 0x3DC))->x;
            n.y = -((Vec3F *)((u8 *)target + 0x3DC))->y;
            n.z = -((Vec3F *)((u8 *)target + 0x3DC))->z;
            D_80025C80->unkE0(&v, &v, &n, cam->unk190);
        }
        D_80025C80->unk1C(v, &rad, &az, &el);
        cam->az = az + 1.5707963f;
        cam->el = el;
        cam->roll *= 1.0f - cam->unk190;
    }
}

void func_camm_02158(Camera *cam, void *target, CamMode *p) {
    f32 out;
    f32 a;
    f32 t;
    Vec3F v;
    s32 pad1;
    s32 pad2;

    a = *(f32 *)((u8 *)target + 0x3BC);
    if (a > 0.0f) {
        t = a;
    } else {
        t = -a;
    }
    a = *(f32 *)((u8 *)target + 0x3B0);
    cam->rad += t * p->spdGain + a * p->accelGain;
    D_80025C80->unk20(cam->rad, cam->az - 1.5707963f, cam->el, &v);
    D_80025C04->add(&v, &v, &cam->tpos);
    if (D_80025CD0->unkC(&v, &out)) {
        func_camm_03394(cam, 0x12, 3, out, 0);
    }
}

void func_camm_0225C(Camera *cam) {
    if (cam->unk198 % 2) {
        cam->unk19C = 0.05f;
    } else {
        cam->unk19C = -0.05f;
    }
    cam->unk198--;
    if (cam->unk198 < 0) {
        cam->unk195 = 0;
        cam->unk198 = 0;
        cam->unk19C = 0.0f;
        cam->unk1A0 = 0.0f;
        return;
    }
    cam->roll += cam->unk19C * cam->unk1A0;
}

// a hit record filled by uvisect_rom.o slot 0x54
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

// a surface record of caranim.o (slot 0x2C)
typedef struct {
    /* 0x00 */ u8 pad0[0xE];
    /* 0x0E */ s16 unkE;
} CamModel;

typedef struct {
    /* 0x000 */ u8 pad0[0x111];
    /* 0x111 */ u8 unk111;
} CamCarInfo;

// a player of plyr.o
typedef struct {
    /* 0x00 */ CamCarInfo *car;
} CamPlayer;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00[0x18 / 4];
    CamPlayer *(*get)(s32 i);
    s32 (*find)(s32 dobj);
} PlyrInterface;

// Pulls the camera in when something blocks the view of the target. One pointer `pl` holds the
// find result, the player's record and then the target: one variable is one live range, and that
// range covers the blocks where the find and get results arrive in $v0, so $v0 is forbidden and
// the target takes $v1 as in the ROM. The folded read `pl->car * 0` in the last assignment keeps
// the earlier values alive (otherwise they are overwritten before any read and removed).
void func_camm_022E0(Camera *cam, void *target) {
    IsctHit hit;
    s32 pad[2];
    Vec3F v;
    f32 az;
    f32 el;
    f32 rad;
    s32 pad64;
    s32 terr;
    s32 pad5C;
    CamModel *model;
    s32 pad54;
    s32 surf;
    u8 check;
    u8 flags;
    u8 visible;
    s16 modelId;
    s32 idx;
    s32 pad40;
    s32 id;
    CamPlayer *pl;
    PlyrInterface *plyr;

    D_80025C80->unk20(cam->rad, cam->az - 1.5707963f, cam->el, &v);
    D_80025C04->add(&v, &v, &cam->tpos);
    terr = D_80025C1C->unk0C(cam->chan);
    if (D_80025C6C->unk54(&cam->tpos, &v, 0, 11, *(s32 *)((u8 *)target + 8), terr, &hit)) {
        model = NULL;
        flags = 0;
        visible = 1;
        check = 0;
        if (hit.kind == 1) {
            surf = D_80025C1C->unk1C(terr, hit.unk0C);
        } else {
            if (hit.kind == 8) {
                modelId = D_80025C1C->unk84(hit.unk0C & 0xFFFFFF);
                check = 1;
            } else {
                plyr = uvModuleGetLoaded('plyr');
                id = hit.unk0C & 0xFFFFFF;
                modelId = D_80025BEC->unk18(id);
                if (plyr != NULL) {
                    idx = plyr->find(id);
                    pl = (CamPlayer *)idx;
                    if (idx >= 0 && (pl = plyr->get(idx))->car->unk111) {
                        visible = 0;
                    }
                    pl = (CamPlayer *)((s32)*(CamPlayer **)cam->target + (s32)pl->car * 0);
                    if (pl != NULL && visible && pl->car->unk111 && D_camm_B0000C->unk3C(id) >= 0) {
                        visible = 0;
                    }
                }
                check = 1;
            }
        }
        if (check) {
            flags = ((u8 *)uvFtGetData('UVMD', modelId))[5] & 0x70;
        }
        if (!check) {
            surf = D_80025C20->unk04(surf & 0xFFF);
            model = D_camm_B0000C->unk2C(surf);
        }
        if ((check && !flags && visible) || (model != NULL && model->unkE != 0)) {
            D_80025C04->sub(&v, &hit.pos, &cam->tpos);
            D_80025C80->unk1C(v, &rad, &az, &el);
            cam->el = el;
            cam->az = az + 1.5707963f;
            cam->rad = rad;
        }
    }
}

void func_camm_0263C(Camera *cam) {
    s32 n;
    s32 unused;
    f32 *weights;
    Vec3F *points;
    s32 i;
    f32 w;
    Vec3F sum;
    Vec3F back;
    Vec3F v;
    s32 terr;
    f32 pad2;
    f32 rad;
    f32 az;
    f32 el;

    D_80025C80->unk20(cam->rad, cam->az - 1.5707963f, cam->el, &v);
    back.x = -v.x;
    back.y = -v.y;
    back.z = -v.z;
    D_80025C04->add(&v, &v, &cam->tpos);
    terr = D_80025C1C->unk0C(cam->chan);
    n = D_80025C1C->unk20(terr, v.x, v.y, v.z, 0.5f, &unused, &weights, &points);
    if (n != 0) {
        sum.x = sum.y = sum.z = 0.0f;
        i = 0;
        if (n > 0) {
            do {
                w = weights[i];
                if (D_80025C04->dot(&points[i], &back) < 0.f) {
                    continue;
                }
                if (weights[i] > 0.0f) {
                    w = weights[i] * 0.5f + 0.5f;
                } else {
                    w = (-1.0f - w) * -0.5f;
                }
                sum.x += points[i].x * w;
                sum.y += points[i].y * w;
                sum.z += points[i].z * w;
            } while (++i != n);
        }
        D_80025C04->add(&v, &sum, &v);
        D_80025C04->sub(&v, &v, &cam->tpos);
        D_80025C80->unk1C(v, &rad, &az, &el);
        cam->el = el;
        cam->az = az + 1.5707963f;
        cam->rad = rad;
    }
}

void func_camm_02934(Camera *cam, void *target, CamMode *p) {
    Mtx4F m;
    f32 a;

    a = 0.0f;
    if (p->track != a && cam->rate != a) {
        if (cam->rate != a) {
            cam->rate = D_80025C80->unk08(p->track, cam->rate, cam->rate);
        } else {
            cam->rate = p->track;
        }
    } else {
        cam->rate = a;
    }
    while (cam->curAz - cam->az > 3.1415927f) {
        cam->curAz -= 6.2831855f;
    }
    while (cam->curAz - cam->az < -3.1415927f) {
        cam->curAz += 6.2831855f;
    }
    // The elevation reference is read after the loop head's current elevation in the ROM (the
    // assembler breaks the scheduling tie by source line): pin its line one past the loop head.
#line 1212
    a = cam->el;
#line 1211
    while (cam->curEl - a > 3.1415927f) {
        cam->curEl -= 6.2831855f;
    }
    while (cam->curEl - a < -3.1415927f) {
        cam->curEl += 6.2831855f;
    }
    while (cam->curRoll - cam->roll > 3.1415927f) {
        cam->curRoll -= 6.2831855f;
    }
    while (cam->curRoll - cam->roll < -3.1415927f) {
        cam->curRoll += 6.2831855f;
    }
    a = cam->el;
    if (cam->rate != 0.0f) {
        cam->curEl = D_80025C80->unk08(a, cam->curEl, cam->rate);
        cam->curAz = D_80025C80->unk08(cam->az, cam->curAz, cam->rate);
        cam->curRad = D_80025C80->unk08(cam->rad, cam->curRad, cam->rate);
        if (cam->unk195) {
            cam->curRoll = D_80025C80->unk08(cam->roll, cam->curRoll, 30.0f);
        } else {
            cam->curRoll = D_80025C80->unk08(cam->roll, cam->curRoll, cam->rate);
        }
        cam->unk1FC = D_80025C80->unk08(p->x, cam->unk1FC, cam->rate);
        cam->unk200 = D_80025C80->unk08(p->y, cam->unk200, cam->rate);
        cam->unk204 = D_80025C80->unk08(p->z, cam->unk204, cam->rate);
    } else {
        cam->curEl = a;
        cam->curRoll = cam->roll;
        cam->curAz = cam->az;
        cam->curRad = cam->rad;
        cam->unk1FC = p->x;
        cam->unk200 = p->y;
        cam->unk204 = p->z;
    }
    if (p->track != 0.0f && cam->rate == 0.0f) {
        cam->rate = p->track;
    }
    D_80025BFC->copy(&m, (Mtx4F *)((u8 *)target + 0x358));
    D_80025BFC->translate(&m, cam->unk1FC, cam->unk200, 0.0f);
    m.m[0][1] = 0.0f;
    m.m[0][2] = 0.0f;
    m.m[1][0] = 0.0f;
    m.m[1][2] = 0.0f;
    m.m[2][0] = 0.0f;
    m.m[2][1] = 0.0f;
    m.m[0][0] = 1.0f;
    m.m[1][1] = 1.0f;
    m.m[2][2] = 1.0f;
    D_80025BFC->rotate(&m, cam->curAz, 'z');
    D_80025BFC->rotate(&m, cam->curRoll, 'y');
    D_80025BFC->rotate(&m, -cam->curEl, 'x');
    D_80025BFC->translate(&m, 0.0f, -cam->curRad, cam->unk204);
    D_80025BFC->copy(&cam->mtx, &m);
}

s32 func_camm_02E08(Camera *cam) {
    static f32 D_camm_B00048;
    s32 mode;
    s32 pressed;
    s32 held;
    s32 mask;

    if (D_80025CF0.unkA4 == 6) {
        mask = 2;
    } else {
        mask = D_80025CF0.players[cam->player].unk10;
    }
    pressed = D_80025C90->unk20(cam->player);
    held = D_80025C90->unk24(cam->player);
    if ((D_80025CF0.unk9C == 0 && D_80025CF0.unkA4 == 5) || D_80025CF0.unkA4 == 6) {
        if ((pressed & mask) && D_80025CF0.unk98[cam->player]) {
            if (D_80025CF0.unk18C && (pressed & 1) && !(mask & 1)) {
                mode = 8;
            } else if (D_80025CF0.unk18C && (pressed & 2) && !(mask & 2)) {
                mode = 7;
            } else {
                mode = D_camm_D00000[cam->mode].unk44;
                if (!(held & mask) && D_camm_B00048 != D_80025CF0.unk7C) {
                    D_camm_B00048 = D_80025CF0.unk7C;
                    func_camm_0116C(cam, mode);
                }
            }
            if (mode == -1) {
                mode = cam->mode;
            }
        } else {
            mode = cam->mode;
            if ((held & mask) && D_camm_B00048 != D_80025CF0.unk7C) {
                D_camm_B00048 = D_80025CF0.unk7C;
                func_camm_0116C(cam, mode);
            }
        }
    } else {
        mode = cam->mode;
    }
    return mode;
}

void func_camm_02FEC(Mtx4F *m, f32 t) {
    Vec3F y;
    Vec3F x;
    Vec3F z;

    x = *(Vec3F *)m->m[0];
    y = *(Vec3F *)m->m[1];
    z = *(Vec3F *)m->m[2];
    z.x *= t;
    z.y *= t;
    z.z = z.y * t + (1.0f - t);
    D_80025C04->cross(&x, &y, &z);
    D_80025C04->normal(&x, &x);
    D_80025C04->cross(&z, &x, &y);
    D_80025C04->normal(&z, &z);
    *(Vec3F *)m->m[0] = x;
    *(Vec3F *)m->m[1] = y;
    *(Vec3F *)m->m[2] = z;
}

void func_camm_0317C(Camera *cam) {
    D_camm_B00004 = (s32)cam;
    D_80025BDC->unk24(cam->chan);
}

void func_camm_031B4(Camera *cam) {
    f32 aspect;

    cam->dirty = 0;
    aspect = (f32)(cam->y1 - cam->y0) / (f32)(cam->x1 - cam->x0);
    switch (cam->fovMode) {
        case 0:
            cam->fovY = 2.0f * D_80025C80->unk30(D_80025C80->unk2C(cam->fovX * 0.5f) / aspect);
            break;
        case 1:
            cam->fovX = 2.0f * D_80025C80->unk30(D_80025C80->unk2C(cam->fovY * 0.5f) * aspect);
            break;
    }
    cam->left = -D_80025C80->unk2C(cam->fovY * 0.5f);
    cam->right = D_80025C80->unk2C(cam->fovY * 0.5f);
    cam->bottom = -D_80025C80->unk2C(cam->fovX * 0.5f);
    cam->top = D_80025C80->unk2C(cam->fovX * 0.5f);
    D_80025BDC->setViewport(cam->chan, cam->x0, cam->x1, cam->y0, cam->y1);
    func_camm_03A20(cam, cam->zoom);
}

void func_camm_03394(Camera *cam, ...) {
    s32 pad1;
    s32 pad2;
    CamMode *p;
    va_list ap;
    u8 shake;
    s16 tag;
    f32 amount;

    p = &D_camm_D00000[func_camm_02E08(cam)];
    va_start(ap, cam);
    while (1) {
        tag = va_arg(ap, s32);
        switch (tag) {
            case 0:
                return;
            case 2:
                cam->dirty = 1;
                cam->x0 = va_arg(ap, s32);
                break;
            case 3:
                cam->dirty = 1;
                cam->x1 = va_arg(ap, s32);
                break;
            case 5:
                cam->dirty = 1;
                cam->y0 = va_arg(ap, s32);
                break;
            case 4:
                cam->dirty = 1;
                cam->y1 = va_arg(ap, s32);
                break;
            case 8:
                cam->dirty = 1;
                cam->fovY = va_arg(ap, f64);
                break;
            case 9:
                cam->dirty = 1;
                cam->fovX = va_arg(ap, f64);
                break;
            case 10:
                cam->dirty = 1;
                cam->fovMode = va_arg(ap, s32);
                break;
            case 6:
                cam->dirty = 1;
                cam->near = va_arg(ap, f64);
                break;
            case 7:
                cam->dirty = 1;
                cam->far = va_arg(ap, f64);
                break;
            case 12:
                cam->player = va_arg(ap, s32);
                break;
            case 13:
                func_camm_00130(cam, va_arg(ap, s32));
                break;
            case 14:
                cam->unk1A4 = va_arg(ap, s32);
                if (cam->unk1A4 && !p->unk38) {
                    func_camm_0116C(cam, 13);
                }
                break;
            case 15:
                cam->unk1A6 = va_arg(ap, s32);
                break;
            case 16:
                cam->unk1A7 = va_arg(ap, s32);
                break;
            case 17:
                cam->unk1A5 = va_arg(ap, s32);
                break;
            case 18:
                shake = va_arg(ap, s32);
                amount = va_arg(ap, f64);
                if (!(amount > 0.f)) {
                    amount = -amount;
                }
                if (shake != 1 || !p->unk38) {
                    if (shake == 1 || shake == 2) {
                        amount /= 30.0f;
                        if (amount < 0.0f) {
                            amount = 0.0f;
                        } else if (amount > 1.0f) {
                            amount = 1.0f;
                        }
                        cam->unk198 = 7;
                    } else if (shake == 3) {
                        amount /= 15.0f;
                        if (amount < 0.0f) {
                            amount = 0.0f;
                        } else if (amount > 1.0f) {
                            amount = 1.0f;
                        }
                        amount = 1.0f - amount;
                        cam->unk198 = 12;
                    } else {
                        amount = 1.0f;
                    }
                    if (cam->unk1A0 < amount) {
                        cam->unk1A0 = amount;
                    }
                    cam->unk195 = shake;
                }
                break;
            case 11:
                D_camm_B0000C = uvModuleGetLoaded('cara');
                cam->target = va_arg(ap, void *);
                if (cam->mode == -1) {
                    if (D_80025CF0.unk24 == 2) {
                        cam->mode = 9;
                    } else if (D_80025CF0.unk24 >= 3) {
                        cam->mode = 10;
                    } else {
                        cam->mode = 1;
                    }
                }
                func_camm_031B4(cam);
                func_camm_0116C(cam, -1);
                D_80025BDC->setMatrix(cam->chan, &cam->mtx);
                break;
            case 1:
                if ((s16)va_arg(ap, s32)) {
                    D_80025BDC->setMode(cam->chan, 2);
                    D_80025BDC->set(cam->chan, 15, 1, 0);
                } else {
                    D_80025BDC->setMode(cam->chan, 2);
                    D_80025BDC->set(cam->chan, 15, 2, 0);
                }
                break;
            case 19:
                cam->unk214 = va_arg(ap, s32 *);
                break;
            default:
                return;
        }
    }
}

void func_camm_03A20(Camera *cam, f32 zoom) {
    f32 left;
    f32 right;
    f32 bottom;
    f32 top;
    f32 near;
    f32 far;

    cam->zoom = zoom;
    left = cam->left;
    right = cam->right;
    bottom = cam->bottom;
    top = cam->top;
    near = cam->near * zoom;
    far = cam->far;
    D_80025BDC->setFrustum(cam->chan, left, right, bottom, top, near, far);
}

void func_camm_03A9C(Camera *cam, Mtx4F *m) {
    D_80025BFC->copy(&cam->mtx, m);
}

void func_camm_03ACC(s32 parent) {
    s32 pad0; // unused: the ROM frame has one word above `out` and two below `k`
    s32 out;
    s32 panel;
    Camera *cam;
    s32 i;
    s32 k;
    s32 pad1;
    s32 pad2;

    for (i = 0; i < 8; i++) {
        cam = D_camm_B00018[i];
        if (cam != NULL && cam->target != NULL) {
            break;
        }
    }
    if (i != 8) {
        D_camm_B00038 = cam;
        k = func_camm_02E08(cam);
        D_camm_D00000[0] = D_camm_D00000[k];
        cam->mode = 0;
        D_camm_D00000[0].next = 3;
        panel = D_80025C64->unk98(D_80025C64->unk94());
        D_80025C64->unk9C(panel, "cam");
        D_80025C64->unk84(parent, panel);
        D_80025C80->unk104(panel, "lodscale", 0x11, 0.01f, 10.0f, &D_camm_B00008, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "translate", 0x11, 0.0f, 1.0f, &D_camm_D00000[0].translate, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "rollgain", 0x11, -2.0f, 2.0f, &D_camm_D00000[0].rollGain, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "pitgain", 0x11, -2.0f, 2.0f, &D_camm_D00000[0].pitchGain, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "track", 0x11, 0.0f, 100.0f, &D_camm_D00000[0].track, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "minrad", 0x11, 1.0f, 100.0f, &D_camm_D00000[0].minRad, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "rad", 0x11, 1.0f, 100.0f, &D_camm_D00000[0].rad, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "el", 0x11, 0.0f, 3.14f, &D_camm_D00000[0].el, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "maxel", 0x11, 0.0f, 3.14f, &D_camm_D00000[0].maxEl, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "az", 0x11, -3.12f, 3.12f, &D_camm_D00000[0].az, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "spdgain", 0x11, 0.0f, 1.0f, &D_camm_D00000[0].spdGain, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "accelgain", 0x11, 0.0f, 1.0f, &D_camm_D00000[0].accelGain, &out);
        D_80025C64->unkD0(out, func_camm_04080);
        D_80025C80->unk104(panel, "fov x", 0x11, 1.0f, 179.0f, &cam->fovDeg, &out);
        D_80025C64->unkD0(out, func_camm_04094);
    }
}

void func_camm_04080(s32 arg0) {
    D_camm_B00018[0]->mode = 0;
}

void func_camm_04094(s32 arg0) {
    D_camm_B00038->fovY = D_camm_B00038->fovDeg * 0.01745329f;
    D_camm_B00038->dirty = 1;
    D_camm_B00038->fovMode = 1;
}

void func_camm_040D0(Camera *cam, CamFog *src) {
    f32 rate;
    CamFog *fog;

    fog = &cam->fog;
    if (D_80025C80->unk34(D_80025C04->dot(&cam->up, (Vec3F *)cam->mtx.m[1])) > 0.523f) {
        rate = 0.0f;
    } else {
        rate = fog->rate;
    }
    if (fog->mode != 0 && src->mode != 0) {
        if (rate != 0.0f) {
            fog->r = D_80025C80->unk0C(src->r, fog->r, rate);
            fog->g = D_80025C80->unk0C(src->g, fog->g, rate);
            fog->b = D_80025C80->unk0C(src->b, fog->b, rate);
        } else {
            fog->r = src->r;
            fog->g = src->g;
            fog->b = src->b;
        }
    } else if (src->mode != 0) {
        fog->r = src->r;
        fog->g = src->g;
        fog->b = src->b;
    }
    fog->unk18 = src->unk18;
    if (rate != 0.0f) {
        fog->near = D_80025C80->unk0C(src->near, fog->near, rate);
        fog->far = D_80025C80->unk0C(src->far, fog->far, rate);
    } else {
        fog->near = src->near;
        fog->far = src->far;
    }
    if (src->mode != 0) {
        fog->mode = src->mode;
    }
    if (fog->near == 0.0f || fog->near == 1.0f) {
        fog->mode = 0;
    }
}

void func_camm_042FC(Camera *cam) {
    void *car;
    f32 az;
    f32 el;
    f32 dist;
    f32 t;
    Vec3F pos;
    s32 spline[4];
    Mtx4F mtx;
    f32 u;

    car = *(void **)cam->target;
    if (D_80025CB0 == NULL || cam->unk144 > 2.0f) {
        func_camm_0116C(cam, -1);
        cam->unk140 = 0;
        cam->unk144 = 0.0f;
        return;
    }
    t = 1.0f - cam->unk144 * 0.5f;
    dist = *(f32 *)((u8 *)*(void **)car + 0x104) + 100.0f * t;
    D_80025CB0->unk10(spline);
    D_80025CB0->unk08(spline, dist, 0);
    D_80025CB0->unk0C(&u, spline, &pos, 0);
    D_80025CB0->unk44(spline, &az, &el);
    pos.z += 2.0f + 10.0f * t;
    D_80025BFC->identity(&mtx);
    D_80025BFC->rotate(&mtx, az + 3.1415927f, 'z');
    D_80025BFC->rotate(&mtx, el, 'x');
    *(Vec3F *)&mtx.m[3][0] = pos;
    if (cam->unk144 >= 1.5f) {
        func_camm_0116C(cam, -1);
        t = (cam->unk144 - 1.5f) / 0.5f;
        D_80025C80->unk50(&mtx, &mtx, &cam->mtx, t);
    }
    D_80025BFC->copy(&cam->mtx, &mtx);
    cam->unk144 += D_80025CF0.unk80;
}

void func_camm_04558(Camera *cam) {
    static CamMode D_camm_D003A8 = { 0.0f, 0.0f, 0.0f, 4.0f, 3.0f, 6.0f, 0.3f, 0.6f, 0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 1.5f, 1, 1, -1, -1 };
    s32 pad;
    void *target;
    Mtx4F m;

    target = cam->target;
    D_camm_B0000C->unk14(target, 0x1C, D_camm_D003A8.unk38, 0);
    D_80025BFC->copy(&m, (Mtx4F *)((u8 *)target + 0x358));
    D_80025BFC->translate(&m, cam->unk1FC, cam->unk200, 0);
    D_80025C80->unk3C(&m, &cam->tpos.x, &cam->tpos.y, &cam->tpos.z, &cam->unk208, &cam->unk20C, &cam->unk210);
    cam->tpos.z += cam->unk204;
    if (D_80025CF0.unk86 != 0 && cam->unk13C == 0) {
        cam->unk14C = cam->curAz;
        if (cam->zoom != 1.0f) {
            func_camm_03A20(cam, 1.0f);
        }
    }
    cam->unk14C += D_camm_D003A8.az * D_80025CF0.unk80 * cam->unk148;
    while (cam->unk14C > 3.1415927f) {
        cam->unk14C -= 6.2831855f;
    }
    while (cam->unk14C < -3.1415927f) {
        cam->unk14C += 6.2831855f;
    }
    cam->az = cam->unk14C;
    cam->el = D_camm_D003A8.el;
    cam->rad = D_camm_D003A8.rad;
    cam->roll = 0.0f;
    uvTimerStart(D_camm_B00010);
    if (D_camm_D003A8.unk38 && !D_80025CF0.unkD4) {
        if (cam->unk1A6 && D_camm_D003A8.unk3C) {
            func_camm_022E0(cam, target);
        }
        if (cam->unk1A7 && D_camm_D003A8.unk3C) {
            func_camm_0263C(cam);
        }
        if (cam->rad < D_camm_D003A8.minRad) {
            cam->rad = D_camm_D003A8.minRad;
            cam->el = D_camm_D003A8.maxEl;
        }
    }
    uvTimerStop(D_camm_B00010);
    func_camm_02934(cam, target, &D_camm_D003A8);
}

s32 D_camm_D003F0 = 0; // mode-change sound played
s32 D_camm_D003F4[8] = { 1, 1, 1, 1, 0, 0, 0, 0 };
s32 D_camm_D00414[8] = { 1, 1, 1, 1, 0, 0, 0, 0 };
s32 D_camm_D00434[8] = { 1, 1, 1, 1, 0, 0, 0, 0 };
Vec3F D_camm_D00454 = { 0.0f, 0.0f, 1.0f };

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(CamInterface *);
    s32 unk8;
} D_camm_D00460 = { 0x38, 0, func_camm_00000, 0 };

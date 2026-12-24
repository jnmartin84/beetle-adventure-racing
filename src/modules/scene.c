// scene.o: the table of scenes (tracks, battle arenas, intro fly-bys), loading a scene's terrain,
// environment, lights, fog, music and level module, and the scene debug menu (scen)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

// fog settings
typedef struct {
    /* 0x00 */ s32 mode; // 0: none, 1: hardware, 2: software
    /* 0x04 */ f32 r;
    /* 0x08 */ f32 g;
    /* 0x0C */ f32 b;
    /* 0x10 */ f32 start;
    /* 0x14 */ f32 max;
    /* 0x18 */ f32 farPlane;
    /* 0x1C */ f32 rate;
} Fog; // size = 0x20

typedef struct {
    /* 0x00 */ u8 pad0[0x2C];
} LightSrc; // size = 0x2C

// the current scene
typedef struct {
    /* 0x00 */ u32 module; // level module tag
    /* 0x04 */ u32 tag;
    /* 0x08 */ s8 terrain;
    /* 0x09 */ s8 env;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 pad10[0x12 - 0x10];
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u8 pad14[0x24 - 0x14];
    /* 0x24 */ f32 (*starts)[4];
    /* 0x28 */ LightSrc sun;
    /* 0x54 */ LightSrc lights[3];
    /* 0xD8 */ Fog fog;
} Scene; // size = 0xF8

// one entry of the scene table
typedef struct {
    /* 0x00 */ s16 terrain;
    /* 0x02 */ s16 env;
    /* 0x04 */ u32 module; // level module tag, 0 for none
    /* 0x08 */ char *name;
    /* 0x0C */ u32 tag;
    /* 0x10 */ s16 music;
    /* 0x12 */ u8 glare;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ u8 dset; // 'UVDS' file, 0xFF for none
    /* 0x18 */ s32 unk18;
    /* 0x1C */ f32 starts[8][4]; // x, y, z, heading
} SceneDef; // size = 0x9C

typedef struct {
    void (*unload)(void);
    s32 (*unk04)(s32 i);
    s32 (*unk08)(s32 i);
    s32 (*unk0C)(s32 scene);
    s32 (*unk10)(s32 scene);
    void (*load)(s32 scene);
    void (*unk18)(void);
    void (*update)(void);
    void (*addMenu)(s32 bar);
    void (*copyFog)(Fog *dst, Fog *src);
    void (*lerpFog)(Fog *dst, Fog *a, Fog *b, f32 t);
    Scene *cur;
} ScenInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x18];
    /* 0x0018 */ s32 unk18;
    /* 0x001C */ u8 pad1C[0x24 - 0x1C];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x44 - 0x2C];
    /* 0x0044 */ s32 unk44; // scene
    /* 0x0048 */ u8 pad48[0xA4 - 0x48];
    /* 0x00A4 */ s32 unkA4;
    /* 0x00A8 */ u8 padA8[0xC8 - 0xA8];
    /* 0x00C8 */ s32 unkC8; // weather
    /* 0x00CC */ u8 padCC[0xF0 - 0xCC];
    /* 0x00F0 */ char *unkF0; // scene name
    /* 0x00F4 */ u8 padF4[0x6F74 - 0xF4];
    /* 0x6F74 */ s32 unk6F74;
    /* 0x6F78 */ u8 pad6F78[0x6FA4 - 0x6F78];
    /* 0x6FA4 */ u8 unk6FA4;
    /* 0x6FA5 */ u8 unk6FA5;
} GameState;

typedef struct {
    /* 0x000 */ u8 pad0[0x21C];
    /* 0x21C */ s32 unk21C;
} Camera;

typedef struct {
    /* 0x00 */ Camera *cams[4];
    /* 0x10 */ s16 count;
} Screens;

// the model file ('UVMD')
typedef struct {
    /* 0x00 */ u8 pad0[0x5];
    /* 0x05 */ u8 flags;
    /* 0x06 */ u8 pad6[0x20 - 0x6];
    /* 0x20 */ void *smack;
} ModelData;

typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ f32 value;
} UguiSlider;

// interface table of a level module (tk01, lev1, mp01, ...)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
} LevelInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(void);
} MidiInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x18 / 4];
    s32 (*unk18)(s32 obj);
    void *unk1C[(0x40 - 0x1C) / 4];
    void (*unk40)(s32 obj);
} DobjInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 env, ...);
} UenvInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x6C / 4];
    s32 (*unk6C)(s32 terrain, s32 model, s32 **objs);
    void *unk70[(0x7C - 0x70) / 4];
    void (*unk7C)(s32 obj, s32, s32, s32);
    void *unk80[(0xB8 - 0x80) / 4];
    s32 *unkB8; // no scenery objects
} TerrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x38 / 4];
    f32 (*unk38)(void);
} MathInterface;

// interface table of uvlight_rom.o (LGHT)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(Vec3F *dir, Vec3F *ambient, Vec3F *color);
} LghtInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x84 / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
    void *unkA0[(0xC4 - 0xA0) / 4];
    void (*unkC4)(UguiSlider *s, char *text);
    void *unkC8[(0xD0 - 0xC8) / 4];
    void (*unkD0)(s32 field, void (*cb)(UguiSlider *));
    void *unkD4[(0xE4 - 0xD4) / 4];
    void (*unkE4)(s32 field, char **names);
} GuiInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x64 / 4];
    void (*unk64)(s32);
} IsctInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x34 / 4];
    void (*unk34)(u16 music);
    void (*unk38)(s32);
    void (*unk3C)(s32);
} SndInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    void (*unk104)(s32 win, char *label, s32 flags, f32 min, f32 max, void *value, s32 *out);
    void *unk108;
    void (*unk10C)(s32 win, char *label, void (*cb)(s32));
} MiscInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x18 / 4];
    Screens *unk18;
} ScrnInterface;

// interface table of light.o (lght)
typedef struct {
    void *unk00;
    void (*unk04)(LightSrc *l, s32 type);
} LightInterface;

// interface table of glare.o (glar)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 prop, ...);
} GlareInterface;

extern MidiInterface *D_80025BE4;  // uvcmidi_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern UenvInterface *D_80025BF8;  // uvenv_rom.o
extern TerrInterface *D_80025C1C;  // uvterra_rom.o
extern MathInterface *D_80025C2C;  // uvmath_rom.o
extern LghtInterface *D_80025C50;  // uvlight_rom.o
extern GuiInterface *D_80025C64;   // uvgui_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScrnInterface *D_80025C88;  // scrn.o
extern LightInterface *D_80025C8C; // light.o
extern GlareInterface *D_80025C94; // glare.o
extern void *D_80025CB4;           // rain.o
extern GameState D_80025CF0;
extern s32 D_8002CB8C;
extern s32 D_8002CC64;
extern u8 D_8002CC9C;
extern s32 D_8002D1A8;

extern void *uvParamGet(s32 id);
extern int sprintf(char *buf, const char *fmt, ...);

SceneDef D_scen_D00000[34] = {
    { -1, -1, 0, "NONE", 'NONE', -1, 0, 0, 0xFF, -1 },
    { 18, 22, 0, "TEST ROAD", 'TEST', -1, 1, 0, 0xFF, -1,
      { { -834.0f, -1498.0f, 0.0f, -1.6f },
        { -834.0f, -1502.0f, 0.0f, -1.6f },
        { -846.0f, -1498.0f, 0.0f, -1.6f },
        { -846.0f, -1502.0f, 0.0f, -1.6f } } },
    { 17, 22, 'lev1', "TEST GRID", 'GRID', -1, 1, 0, 0xFF, -1,
      { { 10.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 10.0f, 0.0f, 1.6f },
        { -10.0f, 0.0f, 0.0f, 3.1f },
        { 0.0f, -10.0f, 0.0f, 4.7f } } },
    { 0, 12, 0, "CHECKER BOARD", 'CHCK', -1, 1, 0, 0xFF, -1,
      { { 0.0f, 250.0f, 0.0f, 0.0f } } },
    { 16, 12, 0, "ROUND TRACK", 'ROND', -1, 1, 0, 0xFF, -1,
      { { -1000.0f, 0.0f, 0.0f, 0.0f } } },
    { 19, 14, 'tk01', "Coventry Cove", 'ENGL', 9, 1, 1, 0x03, 0,
      { { -0.2f, 5.0f, 0.0f, 0.0f },
        { 0.2f, 15.0f, 0.0f, 0.0f },
        { -0.2f, 25.0f, 0.0f, 0.0f },
        { 0.2f, 35.0f, 0.0f, 0.0f },
        { -0.2f, 45.0f, 0.0f, 0.0f },
        { 0.2f, 55.0f, 0.0f, 0.0f },
        { -0.2f, 65.0f, 0.0f, 0.0f },
        { 0.2f, 75.0f, 0.0f, 0.0f } } },
    { 23, 15, 'tk02', "Wicked Woods", 'WKWD', 4, 0, 1, 0xFF, 5,
      { { -0.2f, 85.0f, 0.0f, 0.0f },
        { 0.2f, 95.0f, 0.0f, 0.0f },
        { -0.2f, 105.0f, 0.0f, 0.0f },
        { 0.2f, 115.0f, 0.0f, 0.0f },
        { -0.2f, 125.0f, 0.0f, 0.0f },
        { 0.2f, 135.0f, 0.0f, 0.0f },
        { -0.2f, 145.0f, 0.0f, 0.0f },
        { 0.2f, 155.0f, 0.0f, 0.0f } } },
    { 34, 16, 'tk03', "Mount Mayhem", 'ALPS', 2, 0, 1, 0x00, 1,
      { { -0.2f, 35.0f, 0.0f, 0.0f },
        { 0.2f, 45.0f, 0.0f, 0.0f },
        { -0.2f, 55.0f, 0.0f, 0.0f },
        { 0.2f, 65.0f, 0.0f, 0.0f },
        { -0.2f, 75.0f, 0.0f, 0.0f },
        { 0.2f, 85.0f, 0.0f, 0.0f },
        { -0.2f, 95.0f, 0.0f, 0.0f },
        { 0.2f, 105.0f, 0.0f, 0.0f } } },
    { 20, 17, 'tk04', "Sunset Sands", 'DSRT', 1, 1, 1, 0x02, 3,
      { { -0.2f, 10.0f, 0.0f, 0.0f },
        { 0.2f, 20.0f, 0.0f, 0.0f },
        { -0.2f, 30.0f, 0.0f, 0.0f },
        { 0.2f, 40.0f, 0.0f, 0.0f },
        { -0.2f, 50.0f, 0.0f, 0.0f },
        { 0.2f, 60.0f, 0.0f, 0.0f },
        { -0.2f, 70.0f, 0.0f, 0.0f },
        { 0.2f, 80.0f, 0.0f, 0.0f } } },
    { 22, 18, 'tk05', "Inferno Isle", 'JUNG', 5, 1, 1, 0x04, 2,
      { { -0.2f, 5.0f, 0.0f, 0.0f },
        { 0.2f, 15.0f, 0.0f, 0.0f },
        { -0.2f, 25.0f, 0.0f, 0.0f },
        { 0.2f, 35.0f, 0.0f, 0.0f },
        { -0.2f, 45.0f, 0.0f, 0.0f },
        { 0.2f, 55.0f, 0.0f, 0.0f },
        { -0.2f, 65.0f, 0.0f, 0.0f },
        { 0.2f, 75.0f, 0.0f, 0.0f } } },
    { 35, 19, 'tk06', "Metro Madness", 'TRK6', 3, 0, 1, 0x01, 4,
      { { -0.2f, 5.0f, 0.0f, 0.0f },
        { 0.2f, 15.0f, 0.0f, 0.0f },
        { -0.2f, 25.0f, 0.0f, 0.0f },
        { 0.2f, 35.0f, 0.0f, 0.0f },
        { -0.2f, 45.0f, 0.0f, 0.0f },
        { 0.2f, 55.0f, 0.0f, 0.0f },
        { -0.2f, 65.0f, 0.0f, 0.0f },
        { 0.2f, 75.0f, 0.0f, 0.0f } } },
    { 36, 3, 'tk07', "Stunt O Rama", 'TRK7', 6, 0, 0, 0xFF, -1,
      { { -977.7f, -149.9f, 144.2f, 3.33f },
        { -977.7f, -149.9f, 144.2f, 3.33f },
        { -977.7f, -149.9f, 144.2f, 3.33f },
        { -977.7f, -149.9f, 144.2f, 3.33f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f } } },
    { 19, 10, 0, "TRACK 8", 'TRK8', 7, 0, 0, 0xFF, -1,
      { { -954.3f, -1445.8f, -94.5f, -0.65f },
        { -959.5f, -1442.0f, -94.5f, -0.65f },
        { -963.4f, -1439.6f, -94.5f, -0.65f },
        { -951.1f, -1448.2f, -94.5f, -0.65f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f } } },
    { 19, 10, 0, "TRACK 9", 'TRK9', -1, 0, 0, 0xFF, -1,
      { { -954.3f, -1445.8f, -94.5f, -0.65f },
        { -959.5f, -1442.0f, -94.5f, -0.65f },
        { -963.4f, -1439.6f, -94.5f, -0.65f },
        { -951.1f, -1448.2f, -94.5f, -0.65f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f } } },
    { 19, 10, 0, "TRACK 10", 'TR10', -1, 0, 0, 0xFF, -1,
      { { -954.3f, -1445.8f, -94.5f, -0.65f },
        { -959.5f, -1442.0f, -94.5f, -0.65f },
        { -963.4f, -1439.6f, -94.5f, -0.65f },
        { -951.1f, -1448.2f, -94.5f, -0.65f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f },
        { 0.0f, 0.0f, 69.0f, 0.0f } } },
    { 14, 13, 0, "DRAGSTRIP", 'DRAG', -1, 0, 0, 0xFF, -1,
      { { 0.0f, 1950.0f, 0.0f, 3.14f },
        { 0.0f, 1960.0f, 0.0f, 0.0f },
        { 0.0f, 1970.0f, 0.0f, 0.0f },
        { 0.0f, 1980.0f, 0.0f, 0.0f },
        { 0.0f, 1990.0f, 0.0f, 0.0f },
        { 0.0f, 2000.0f, 0.0f, 0.0f },
        { 0.0f, 2010.0f, 0.0f, 0.0f },
        { 0.0f, 2020.0f, 0.0f, 0.0f } } },
    { 12, 3, 0, "DERBY", 'DRBY', -1, 0, 0, 0xFF, -1,
      { { 25.0f, 1350.0f, 0.0f, 0.0f },
        { 35.0f, 1350.0f, 0.0f, 0.0f },
        { 45.0f, 1350.0f, 0.0f, 0.0f },
        { 55.0f, 1350.0f, 0.0f, 0.0f },
        { 65.0f, 1350.0f, 0.0f, 0.0f },
        { 75.0f, 1350.0f, 0.0f, 0.0f },
        { 85.0f, 1350.0f, 0.0f, 0.0f },
        { 95.0f, 1350.0f, 0.0f, 0.0f } } },
    { 24, 3, 'mp01', "MULT 1", 'MLT1', 0, 0, 0, 0xFF, -1,
      { { -120.0f, 70.0f, 0.0f, -2.355f },
        { 120.0f, 70.0f, 0.0f, 2.355f },
        { -70.0f, -50.0f, 0.0f, -0.785f },
        { 70.0f, -50.0f, 0.0f, 0.785f } } },
    { 26, 2, 'mp02', "MULT 2", 'MLT2', 1, 0, 0, 0xFF, -1,
      { { -80.0f, 80.0f, 0.0f, -2.355f },
        { 80.0f, 80.0f, 0.0f, 2.355f },
        { -80.0f, -80.0f, 0.0f, -0.785f },
        { 80.0f, -80.0f, 0.0f, 0.785f } } },
    { 27, 2, 'mp03', "MULT 3", 'MLT3', 5, 0, 0, 0xFF, -1,
      { { 96.0f, 0.0f, 35.0f, 3.2f },
        { 102.0f, 0.0f, 35.0f, 3.2f },
        { 108.0f, 0.0f, 35.0f, 3.2f },
        { 114.0f, 0.0f, 35.0f, 3.2f } } },
    { 28, 2, 'mp04', "MULT 4", 'MLT4', 6, 0, 0, 0xFF, -1,
      { { -140.0f, 60.0f, 1.3f, -2.355f },
        { 150.0f, 60.0f, 1.3f, 2.355f },
        { -140.0f, -60.0f, 1.3f, -0.785f },
        { 150.0f, -60.0f, 1.3f, 0.785f } } },
    { 29, 3, 'mp05', "MULT 5", 'MLT5', 7, 0, 0, 0xFF, -1,
      { { 0.0f, 30.0f, 0.0f, 0.0f },
        { 0.0f, -30.0f, 0.0f, 3.33f },
        { 30.0f, 0.0f, 0.0f, 5.0f },
        { -30.0f, 0.0f, 0.0f, 1.7f } } },
    { 30, 2, 'mp06', "MULT 6", 'MLT6', 9, 0, 0, 0xFF, -1,
      { { 70.0f, 70.0f, 80.0f, 3.15f },
        { -70.0f, -70.0f, 80.0f, 0.0f },
        { -70.0f, 70.0f, 80.0f, 3.15f },
        { 70.0f, -70.0f, 80.0f, 0.0f } } },
    { 31, 24, 'mp07', "MULT 7", 'MLT7', 0, 0, 0, 0xFF, -1,
      { { -210.0f, 17.5f, 15.0f, 5.0f },
        { -210.0f, 12.5f, 15.0f, 5.0f },
        { -210.0f, 7.5f, 15.0f, 5.0f },
        { -210.0f, 2.5f, 15.0f, 5.0f } } },
    { 32, 3, 'mp08', "MULT 8", 'MLT8', 1, 0, 0, 0xFF, -1,
      { { 239.6f, -7.77f, 4.86f, 1.67f },
        { 239.6f, -12.77f, 4.86f, 1.67f },
        { 239.6f, -2.77f, 4.86f, 1.67f },
        { 239.6f, -17.77f, 4.86f, 1.67f } } },
    { 33, 2, 'mp09', "MULT 9", 'MLT9', 5, 0, 0, 0xFF, -1,
      { { -67.37f, 64.46f, 10.09f, -2.48f },
        { 67.05f, 64.46f, 10.09f, 2.48f },
        { -67.14f, -64.72f, 10.75f, -0.85f },
        { 66.81f, -64.72f, 10.75f, 0.85f } } },
    { 25, 3, 0, "MULT 10", 'MLT4', 6, 0, 0, 0xFF, -1,
      { { 80.0f, 0.0f, 0.0f, 1.57f },
        { -80.0f, 0.0f, 0.0f, -1.57f },
        { 0.0f, 80.0f, 0.0f, 3.14f },
        { 0.0f, -80.0f, 0.0f, 0.0f } } },
    { 38, 14, 'tk01', "INTRO1", 'ENGL', -1, 1, 1, 0x03, -1,
      { { 0.0f, 1540.0f, 55.0f, 0.0f } } },
    { 39, 15, 'tk02', "INTRO2", 'WKWD', -1, 0, 1, 0xFF, -1,
      { { 27.71f, 765.87f, 82.0f, 1.679f } } },
    { 4, 16, 'tk03', "INTRO3", 'ALPS', -1, 0, 1, 0x00, -1,
      { { 0.0f, 2525.0f, 230.0f, 0.0f } } },
    { 5, 17, 'tk04', "INTRO4", 'DSRT', -1, 1, 1, 0x02, -1,
      { { -10.7f, 2446.25f, 93.0f, 0.052f } } },
    { 6, 18, 'tk05', "INTRO5", 'JUNG', -1, 1, 1, 0x04, -1,
      { { 62.14f, 1886.93f, 50.0f, -0.335f } } },
    { 7, 19, 'tk06', "INTRO6", 'TRK6', -1, 0, 1, 0x01, -1,
      { { -1.72f, 3561.33f, 17.0f, 0.0f } } },
    { 37, 23, 0, "FINISH", 'FINI', -1, 0, 0, 0xFF, -1 },
};
s32 D_scen_D014B8[6] = { 5, 7, 9, 8, 10, 6 };
s32 D_scen_D014D0[9] = { 17, 24, 19, 18, 23, 20, 21, 22, 25 };
s32 D_scen_D014F4[3] = { 11, 61, 50 };
s32 D_scen_D01500[6][4] = {
    { 1, 1, 0, 0 }, { 1, 1, 1, 1 }, { 1, 1, 0, 0 }, { 1, 1, 1, 1 }, { 1, 1, 0, 0 }, { 1, 0, 0, 0 },
};
s32 D_scen_D01560[6] = { 0, 1, 5, 6, 7, 9 };
s32 D_scen_D01578[8] = { 0, 1, 2, 3, 4, 6, 7, 9 };

static s32 D_scen_B00000[2]; // unused
static Scene D_scen_B00008;
static LevelInterface *D_scen_B00100;

void func_scen_00188(s32 model);
void func_scen_002A8(void);
void func_scen_002F0(void);
void func_scen_00374(void);
void func_scen_003F4(s32 scene);
void func_scen_00C58(void);
void func_scen_00C60(void);
void func_scen_00CB8(); /* defined with an unused double parameter, called with none */
void func_scen_00EC0(void);
void func_scen_00EC8(s32 bar);
void func_scen_01254(s32 button);
void func_scen_012B0(s32 button);
void func_scen_012B8(UguiSlider *s);
void func_scen_01324(UguiSlider *s);
void func_scen_013F4(Fog *dst, Fog *src);
void func_scen_01438(Fog *dst, Fog *a, Fog *b, f32 t);

s32 func_scen_00000(s32 i) {
    if (i >= 6) {
        i = 5;
    } else if (i < 0) {
        i = 0;
    }
    return D_scen_D014B8[i];
}

s32 func_scen_00030(s32 i) {
    if (i >= 9) {
        i = 8;
    } else if (i < 0) {
        i = 0;
    }
    return D_scen_D014D0[i];
}

s32 func_scen_00060(s32 scene) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (scene == D_scen_D014B8[i]) {
            return i;
        }
    }
    return 0;
}

s32 func_scen_000FC(s32 scene) {
    s32 i;

    for (i = 0; i < 9; i++) {
        if (scene == D_scen_D014D0[i]) {
            return i;
        }
    }
    return 0;
}

void func_scen_00188(s32 model) {
    s32 *count;
    s32 i;
    s32 *objs;
    s32 n;

    count = uvParamGet(10);
    if (D_scen_B00008.terrain != -1) {
        for (i = 0; i < *count; i++) {
            if (D_80025BEC->unk18(i) == model) {
                D_80025BEC->unk40(i);
            }
        }
        n = D_80025C1C->unk6C(D_scen_B00008.terrain, model, &objs);
        for (i = 0; i < n; i++) {
            D_80025C1C->unk7C(objs[i], 1, -1, 0);
        }
    }
}

void func_scen_002A8(void) {
    s32 i;

    for (i = 0; i < 3; i++) {
        func_scen_00188(D_scen_D014F4[i]);
    }
}

void func_scen_002F0(void) {
    s32 n;
    s32 i;
    ModelData *m;

    n = uvFtGetCount('UVMD');
    for (i = 0; i < n; i++) {
        m = uvFtGetData('UVMD', i);
        if (m != NULL && (m->flags & 0x70)) {
            func_scen_00188(i);
        }
    }
}

void func_scen_00374(void) {
    s32 n;
    s32 i;
    ModelData *m;

    n = uvFtGetCount('UVMD');
    for (i = 0; i < n; i++) {
        m = uvFtGetData('UVMD', i);
        if (m != NULL && m->smack != NULL) {
            func_scen_00188(i);
        }
    }
}

// pad0 and pad1 are unused named words: the ROM's frame is 0x68 bytes with the saved terrain at
// sp+0x5C and the spilled start pointer at sp+0x40.
void func_scen_003F4(s32 scene) {
    SceneDef *def;
    s32 k;
    s32 terrain;
    s32 pad0;
    s32 r;
    s32 pad1;
    s32 i;

    def = &D_scen_D00000[scene];
    D_scen_B00008.module = def->module;
    D_scen_B00008.tag = def->tag;
    D_scen_B00008.terrain = def->terrain;
    D_scen_B00008.env = def->env;
    D_scen_B00008.unkC = def->unk18;
    D_scen_B00008.starts = def->starts;
    D_scen_B00008.unk12 = def->unk13;
    D_80025CF0.unkF0 = def->name;
    if (scene >= 5 && scene < 11) {
        if (D_80025CF0.unk28 >= 3) {
            k = 2;
        } else if (D_80025CF0.unk28 == 1) {
            k = 1;
        } else {
            k = (D_80025CF0.unk24 == 2) ? 3 : 0;
        }
        if (D_80025CF0.unkA4 == 3) {
            D_8002D1A8 = 0;
        } else {
            D_8002D1A8 = D_scen_D01500[scene - 5][k];
        }
    }
    if (def->dset != 0xFF) {
        uvFtAcquire('UVDS', def->dset);
    }
    if (D_scen_B00008.env != -1) {
        uvFtAcquire('UVEN', D_scen_B00008.env);
    }
    if (D_scen_B00008.terrain != -1) {
        uvFtAcquire('UVTR', D_scen_B00008.terrain);
    }
    if (D_scen_B00008.terrain == 0x22) {
        D_80025CF0.unkC8 = 2;
    } else {
        D_80025CF0.unkC8 = 0;
    }
    if (D_80025CF0.unkC8 == 2) {
        D_80025CB4 = uvModuleGet('rain');
    } else {
        D_80025CB4 = NULL;
    }
    if (def->glare) {
        D_80025C94 = uvModuleGet('glar');
        if (D_scen_B00008.terrain == 0x14) {
            D_80025C94->unk08(3, -4721.0f, -1116.0f, 505.5f, 0);
        } else if (D_scen_B00008.terrain == 0x16) {
            D_80025C94->unk08(3, -1200.0f, 1645.0f, 850.0f, 0);
        } else if (D_scen_B00008.terrain == 0x13) {
            D_80025C94->unk08(3, 1700.0f, -3000.0f, 2000.0f, 0);
        }
    } else {
        D_80025C94 = NULL;
    }
    func_scen_00CB8();
    D_scen_B00008.unk13 = 0;
    if (D_scen_B00008.module != 0) {
        D_scen_B00100 = uvModuleGet(D_scen_B00008.module);
    } else {
        D_scen_B00100 = NULL;
    }
    D_80025C6C->unk64(0x275);
    if ((D_80025CF0.unk28 <= 0 && D_80025CF0.unkA4 == 5 && D_80025CF0.unk6FA4 == 0) || D_80025CF0.unkA4 == 2) {
        func_scen_002A8();
        // compared as integers: IDO folds the element offset into the address only then
        if ((s32)def->starts == (s32)D_scen_D00000[8].starts) {
            terrain = D_scen_B00008.terrain;
            D_scen_B00008.terrain = 0x15;
            uvFtAcquire('UVTR', 0x15);
            func_scen_002A8();
            D_scen_B00008.terrain = terrain;
        }
    }
    if (D_80025CF0.unkA4 == 5 && D_80025CF0.unk6F74 != 2) {
        switch (D_80025CF0.unk6FA5) {
            case 1: func_scen_00374(); break; // one line: the reloads after the call tie on it
            case 2:
                *D_80025C1C->unkB8 = 1;
                break;
        }
        if (D_80025CF0.unk24 == 2) {
            func_scen_00374();
            func_scen_002F0();
        }
    }
    if (D_scen_B00008.env != -1) {
        D_80025BF8->unk0C(D_scen_B00008.env, 7, &D_scen_B00008.fog.farPlane, 1, &D_scen_B00008.fog.r,
                          &D_scen_B00008.fog.g, &D_scen_B00008.fog.b, 2, &D_scen_B00008.fog.start,
                          &D_scen_B00008.fog.max, 0);
        if (D_scen_B00008.fog.start == 0.0f || D_scen_B00008.fog.start == 1.0f) {
            D_80025BF8->unk0C(D_scen_B00008.env, 3, &D_scen_B00008.fog.start, &D_scen_B00008.fog.max, 0);
            if (D_scen_B00008.fog.start == 0.0f || D_scen_B00008.fog.start == 1.0f) {
                D_scen_B00008.fog.mode = 0;
            } else {
                D_scen_B00008.fog.mode = 2;
            }
        } else {
            D_scen_B00008.fog.mode = 1;
        }
        D_scen_B00008.fog.rate = 0.0f;
    } else {
        D_scen_B00008.fog.mode = 0;
        D_scen_B00008.fog.r = 1.0f;
        D_scen_B00008.fog.g = 1.0f;
        D_scen_B00008.fog.b = 1.0f;
        D_scen_B00008.fog.start = 0.0f;
        D_scen_B00008.fog.max = 0.0f;
        D_scen_B00008.fog.rate = 0.0f;
        D_scen_B00008.fog.farPlane = 300.0f;
    }
    if (def->music != -1) {
        D_80025C78->unk3C(D_80025CF0.unk18);
        D_80025BE4->unk2C();
        if (D_80025CF0.unkA4 == 4) {
            def->music = -1;
        } else if (D_8002CB8C != 4 && D_8002CB8C != 5 && D_8002CB8C != 6 && D_8002CB8C != 7 && D_8002CB8C != 8) {
            if (D_80025CF0.unkA4 == 6) {
                for (i = 0; i < 6; i++) {
                    if (def->music == D_scen_D01560[i]) {
                        r = D_80025C2C->unk38() * 6.0f;
                        if (r < 0) {
                            r = 0;
                        } else if (r >= 6) {
                            r = 5;
                        }
                        def->music = D_scen_D01560[r];
                    }
                }
            }
            if (D_8002CC9C != 0 && D_8002CC64 != 2) {
                for (i = 0; i < 8; i++) {
                    if (def->music == D_scen_D01578[i]) {
                        r = D_80025C2C->unk38() * 8.0f;
                        if (r < 0) {
                            r = 0;
                        } else if (r >= 8) {
                            r = 7;
                        }
                        def->music = D_scen_D01578[r];
                    }
                }
            }
            D_80025C78->unk34(def->music);
        } else {
            D_80025C78->unk34(8);
        }
        if (def->music != -1) {
            D_80025C78->unk38(0);
        }
    }
}

void func_scen_00C58(void) {
}

void func_scen_00C60(void) {
    if (D_scen_B00100 != NULL) {
        D_scen_B00100->unk04();
    }
    if (D_scen_B00008.fog.mode == 0) {
        D_scen_B00008.fog.start = 0.0f;
        D_scen_B00008.fog.max = 0.0f;
    }
}

/* Default light vectors. The ROM keeps the zero in f14 and 0.3 in f0 with f2 and f12 unused:
 * the zero must be coloured after three ranges holding f0, f2 and f12 that interfere with it.
 * The parameter `a` is never passed (the caller uses the old-style declaration) and is read only
 * by empty tests, so it costs no code: as a parameter it prefers its arrival register f12. The
 * `a != a` tests stretch the zero's live range over seven blocks (priority 4.0 -> 1.33, below
 * 0.3's 2.0), and the `if (a)` tests make a double zero constant range in 0.3's block
 * (priority 2.0, coloured after 0.3, first fit f2). */
void func_scen_00CB8(f64 a) {
    Vec3F color;
    Vec3F ambient;
    Vec3F dir;
    s32 i;

    dir.z = 1.0f;
    dir.x = 0.0f;
    dir.y = 0.0f;
    ambient.y = 0.0f;
    ambient.x = 0.0f;
    if (a != a) { } if (a != a) { } if (a != a) { }
    ambient.z = 0.0f;
    color.y = 0.3f;
    color.x = 0.3f;
    color.z = 0.3f;
    if (a) { } if (a) { } if (a) { }
    if (D_scen_B00008.env != -1) {
        D_80025BF8->unk0C(D_scen_B00008.env, 6, &dir.x, &dir.y, &dir.z, 8, &color.x, &color.y, &color.z, 9,
                          &ambient.x, &ambient.y, &ambient.z, 0);
    }
    D_80025C50->unk18(&dir, &ambient, &color);
    D_80025C8C->unk04(&D_scen_B00008.sun, 0);
    for (i = 0; i < 3; i++) {
        D_80025C8C->unk04(&D_scen_B00008.lights[i], 1);
    }
}

void func_scen_00E0C(ScenInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_scen_00EC0;
    iface->lerpFog = func_scen_01438;
    iface->unk04 = func_scen_00000;
    iface->unk08 = func_scen_00030;
    iface->unk0C = func_scen_00060;
    iface->unk10 = func_scen_000FC;
    iface->load = func_scen_003F4;
    iface->unk18 = func_scen_00C58;
    iface->update = func_scen_00C60;
    iface->addMenu = func_scen_00EC8;
    iface->copyFog = func_scen_013F4;
    iface->cur = &D_scen_B00008;
}

void func_scen_00EC0(void) {
}

void func_scen_00EC8(s32 bar) {
    s32 window;
    s32 field;

    window = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(window, "scene");
    D_80025C64->unk84(bar, window);
    // integer bounds for the first three sliders: 0.0f at all eight calls is held in $f20
    D_80025C80->unk104(window, "track", 2, 0, 33, &D_80025CF0.unk44, &field);
    D_80025C64->unkD0(field, func_scen_012B8);
    func_scen_012B8((UguiSlider *)field);
    D_80025C80->unk104(window, "weather", 2, 0, 3, &D_80025CF0.unkC8, &field);
    D_80025C64->unkD0(field, func_scen_012B8);
    D_80025C64->unkD0(field, func_scen_01324);
    func_scen_01324((UguiSlider *)field);
    D_80025C80->unk10C(window, "edit env", func_scen_01254);
    D_80025C80->unk10C(window, "print env", func_scen_012B0);
    {
        static char *D_scen_D01598[] = { "NONE", "HARDWARE", "SOFTWARE" };

        D_80025C80->unk104(window, "fogtype", 0x12, 0, 2, &D_scen_B00008.fog.mode, &field);
        D_80025C64->unkE4(field, D_scen_D01598);
    }
    D_80025C80->unk104(window, "fogstart", 0x11, 0.0f, 1.0f, &D_scen_B00008.fog.start, &field);
    D_80025C80->unk104(window, "fogmax", 0x11, 0.0f, 1.0f, &D_scen_B00008.fog.max, &field);
    D_80025C80->unk104(window, "farplane", 0x11, 10, 3000, &D_scen_B00008.fog.farPlane, &field);
    D_80025C80->unk104(window, "fog red", 0x11, 0.0f, 1.0f, &D_scen_B00008.fog.r, &field);
    D_80025C80->unk104(window, "fog green", 0x11, 0.0f, 1.0f, &D_scen_B00008.fog.g, &field);
    D_80025C80->unk104(window, "fog blue", 0x11, 0.0f, 1.0f, &D_scen_B00008.fog.b, &field);
}

void func_scen_01254(s32 button) {
    s32 i;
    Camera *cam;

    for (i = 0; i < D_80025C88->unk18->count; i++) {
        cam = D_80025C88->unk18->cams[i];
        cam->unk21C = 1;
    }
}

void func_scen_012B0(s32 button) {
}

void func_scen_012B8(UguiSlider *s) {
    SceneDef *def;

    D_80025CF0.unk44 = s->value;
    def = &D_scen_D00000[D_80025CF0.unk44];
    D_80025C64->unkC4(s, def->name);
}

void func_scen_01324(UguiSlider *s) {
    char buf[16];

    D_80025CF0.unkC8 = s->value;
    switch (D_80025CF0.unkC8) {
        case 0:
            sprintf(buf, "CLEAR");
            break;
        case 1:
            sprintf(buf, "SNOW");
            break;
        case 2:
            sprintf(buf, "RAIN");
            break;
        case 3:
            sprintf(buf, "NOT SUPPORTED");
            break;
    }
    D_80025C64->unkC4(s, buf);
}

void func_scen_013F4(Fog *dst, Fog *src) {
    dst->mode = src->mode;
    dst->r = src->r;
    dst->g = src->g;
    dst->b = src->b;
    dst->start = src->start;
    dst->max = src->max;
    dst->farPlane = src->farPlane;
    dst->rate = src->rate;
}

void func_scen_01438(Fog *dst, Fog *a, Fog *b, f32 t) {
    f32 s;

    if (t <= 0.0f) {
        func_scen_013F4(dst, a);
        return;
    }
    if (t >= 1.0f) {
        func_scen_013F4(dst, b);
        return;
    }
    s = 1.0f - t;
    dst->r = a->r * s + b->r * t;
    dst->g = a->g * s + b->g * t;
    dst->b = a->b * s + b->b * t;
    dst->start = a->start * s + b->start * t;
    dst->max = a->max * s + b->max * t;
    dst->farPlane = a->farPlane * s + b->farPlane * t;
    dst->rate = a->rate * s + b->rate * t;
    if (dst->start == 0.0f || dst->start == 1.0f) {
        dst->mode = 0;
    } else if (a->mode != 0 && b->mode != 0) {
        if (t > 0.5f) {
            dst->mode = b->mode;
        } else {
            dst->mode = a->mode;
        }
    } else if (a->mode == 0) {
        dst->mode = b->mode;
    } else {
        dst->mode = a->mode;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ScenInterface *);
} D_scen_D015A4 = { 0x30, 0, func_scen_00E0C };

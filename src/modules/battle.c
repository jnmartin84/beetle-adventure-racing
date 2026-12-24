// battle.o: battle mode: collect the coloured items and reach the flag while fighting the other
// players with pick-up weapons; score screen, map and HUD (batl)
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

// a contact between two cars (motion.o)
typedef struct {
    /* 0x00 */ u16 type; // 1 or 2: another car
    /* 0x02 */ s16 car;  // its player index
    /* 0x04 */ u8 pad4[0x28 - 0x4];
} CarContact; // size = 0x28

typedef struct {
    /* 0x000 */ Vec3F pos;
    /* 0x00C */ f32 unkC;
    /* 0x010 */ f32 unk10;
    /* 0x014 */ f32 unk14;
    /* 0x018 */ u8 pad18[0xF4 - 0x18];
    /* 0x0F4 */ s32 unkF4;
    /* 0x0F8 */ u8 padF8[0x111 - 0xF8];
    /* 0x111 */ u8 unk111;
    /* 0x112 */ u8 pad112[0x618 - 0x112];
    /* 0x618 */ Vec3F unk618;
    /* 0x624 */ u8 pad624[0x670 - 0x624];
    /* 0x670 */ f32 unk670;
    /* 0x674 */ u8 pad674[0x6C4 - 0x674];
    /* 0x6C4 */ f32 unk6C4; // speed
    /* 0x6C8 */ u8 pad6C8[0x70C - 0x6C8];
    /* 0x70C */ u16 unk70C;
    /* 0x70E */ u8 pad70E[0x9D8 - 0x70E];
    /* 0x9D8 */ Vec3F unk9D8; // velocity
    /* 0x9E4 */ u8 pad9E4[0xA3C - 0x9E4];
    /* 0xA3C */ s16 numContacts;
    /* 0xA3E */ u8 padA3E[0xA60 - 0xA3E];
    /* 0xA60 */ CarContact contacts[1];
} CarObj;

typedef struct {
    /* 0x00 */ s16 chan;
    /* 0x02 */ u8 pad2[0x1C - 0x2];
    /* 0x1C */ f32 fovX;
    /* 0x20 */ u8 pad20[0x1A8 - 0x20];
    /* 0x1A8 */ Mtx4F mtx;
    /* 0x1E8 */ u8 pad1E8[0x21C - 0x1E8];
    /* 0x21C */ s32 unk21C;
    /* 0x220 */ s32 env;
    /* 0x224 */ s32 fogMode;
    /* 0x228 */ f32 fogR;
    /* 0x22C */ f32 fogG;
    /* 0x230 */ f32 fogB;
    /* 0x234 */ f32 fogNear;
    /* 0x238 */ f32 fogFar;
} Camera;

// car animation state of caranim.o
typedef struct {
    /* 0x000 */ u8 pad0[0x3D0];
    /* 0x3D0 */ f32 heading;
} CarAnim;

// a player of plyr.o
typedef struct {
    /* 0x00 */ CarObj *obj;
    /* 0x04 */ CarAnim *anim;
    /* 0x08 */ s32 snd;
    /* 0x0C */ Camera *cam;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 port;
    /* 0x18 */ s32 dobj;
} Player;

typedef struct {
    /* 0x00 */ s32 color;
    /* 0x04 */ s32 state; // 0 in the pool, 1 on the field, 2 carried
    /* 0x08 */ s32 pos;   // index into the item positions
    /* 0x0C */ f32 timer;
    /* 0x10 */ s32 obj;
    /* 0x14 */ SoundHandle snd;
} BattleItem; // size = 0x1C

typedef struct {
    /* 0x000 */ BattleItem items[30];
    /* 0x348 */ s32 needed;
    /* 0x34C */ s32 maxPool;
    /* 0x350 */ s32 pool;
    /* 0x354 */ f32 delayRate;
    /* 0x358 */ s32 field;
    /* 0x35C */ s32 maxField;
    /* 0x360 */ f32 colorRate;
    /* 0x364 */ s32 lastPos;
} ItemSet; // size = 0x368

typedef struct {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 state; // 0 in the pool, 1 on the field, 2 taken
    /* 0x08 */ s32 pos;   // index into the weapon positions
    /* 0x0C */ f32 timer;
    /* 0x10 */ s32 variant;
    /* 0x14 */ s32 obj;
    /* 0x18 */ SoundHandle snd;
    /* 0x20 */ SoundHandle snd2;
} BattleWeapon; // size = 0x28

typedef struct {
    /* 0x000 */ BattleWeapon weapons[20];
    /* 0x320 */ s32 maxPool;
    /* 0x324 */ s32 pool;
    /* 0x328 */ f32 delayRate;
    /* 0x32C */ s32 field;
    /* 0x330 */ s32 maxField;
    /* 0x334 */ f32 rate;
    /* 0x338 */ s32 lastPos;
} WeaponSet; // size = 0x33C

struct BattlePlayer;

typedef struct {
    /* 0x00 */ s32 type;
    /* 0x04 */ s32 active;
    /* 0x08 */ f32 life;
    /* 0x0C */ struct BattlePlayer *owner;
    /* 0x10 */ struct BattlePlayer *target;
    /* 0x14 */ s32 obj;
    /* 0x18 */ Vec3F pos;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ s32 fx;
    /* 0x2C */ SoundHandle snd;
    /* 0x34 */ SoundHandle snd2;
} Missile; // size = 0x3C

typedef struct BattlePlayer {
    /* 0x000 */ Player *player;
    /* 0x004 */ f32 speed;
    /* 0x008 */ s32 squashed;
    /* 0x00C */ s32 squashes;
    /* 0x010 */ f32 damage;
    /* 0x014 */ f32 dealt;
    /* 0x018 */ BattleItem *items[30];
    /* 0x090 */ BattleWeapon *weapon;
    /* 0x094 */ s32 ammo;
    /* 0x098 */ s32 unk98;
    /* 0x09C */ s32 unk9C;
    /* 0x0A0 */ s32 numItems;
    /* 0x0A4 */ f32 health;
    /* 0x0A8 */ f32 invuln;
    /* 0x0AC */ f32 unkAC;
    /* 0x0B0 */ f32 unkB0;
    /* 0x0B4 */ f32 unkB4;
    /* 0x0B8 */ Vec3F unkB8;
    /* 0x0C4 */ SoundHandle snd;
    /* 0x0CC */ s32 unkCC;
    /* 0x0D0 */ s32 numAttrs;
    /* 0x0D4 */ u32 attrIds[150];
    /* 0x32C */ f32 attrVals[150];
    /* 0x584 */ s32 unk584;
    /* 0x588 */ SoundHandle snd2;
    /* 0x590 */ s32 arrow;
    /* 0x594 */ f32 unk594;
    /* 0x598 */ f32 unk598;
    /* 0x59C */ s32 model;
    /* 0x5A0 */ f32 unk5A0;
    /* 0x5A4 */ f32 unk5A4;
    /* 0x5A8 */ s32 unk5A8;
    /* 0x5AC */ f32 unk5AC;
    /* 0x5B0 */ s32 unk5B0;
    /* 0x5B4 */ s32 flash;
} BattlePlayer; // size = 0x5B8

typedef struct {
    /* 0x0000 */ BattlePlayer players[4];
    /* 0x16E0 */ ItemSet items;
    /* 0x1A48 */ WeaponSet weapons;
    /* 0x1D84 */ Missile missiles[20];
    /* 0x2234 */ s32 numPlayers;
    /* 0x2238 */ f32 mapScale;
    /* 0x223C */ s32 mapX;
    /* 0x2240 */ s32 mapY;
    /* 0x2244 */ f32 damFactor;
    /* 0x2248 */ f32 damageMin;
    /* 0x224C */ f32 damageMax;
    /* 0x2250 */ f32 missileSpeed;
    /* 0x2254 */ s32 numItemPos;
    /* 0x2258 */ s32 numWeaponPos;
    /* 0x225C */ s32 winner;
    /* 0x2260 */ s32 state;
    /* 0x2264 */ s32 flag;
    /* 0x2268 */ f32 fogR;
    /* 0x226C */ f32 fogG;
    /* 0x2270 */ f32 fogB;
    /* 0x2274 */ f32 time;
} Battle; // size = 0x2278

typedef struct {
    s16 car;
    s16 color;
    u8 unk4;
    u8 unk5;
} PlayerCfg; // size = 0x6

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ u8 pad28[0x44 - 0x28];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x7C - 0x48];
    /* 0x007C */ f32 unk7C;
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86; // paused
    /* 0x0088 */ s16 unk88;
    /* 0x008A */ u8 pad8A[0x90 - 0x8A];
    /* 0x0090 */ s32 unk90; // dynamics group
    /* 0x0094 */ s32 unk94;
    /* 0x0098 */ u8 unk98[4];
    /* 0x009C */ s16 unk9C; // replay
    /* 0x009E */ u8 pad9E[0xB0 - 0x9E];
    /* 0x00B0 */ s32 unkB0;
    /* 0x00B4 */ u8 padB4[0xBC - 0xB4];
    /* 0x00BC */ s32 unkBC;
    /* 0x00C0 */ u8 padC0[0xCC - 0xC0];
    /* 0x00CC */ s32 unkCC;
    /* 0x00D0 */ u8 padD0[0x138 - 0xD0];
    /* 0x0138 */ PlayerCfg cfg[4];
    /* 0x0150 */ u8 pad150[0x174 - 0x150];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178[0x18C - 0x178];
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x7064 - 0x190];
    /* 0x7064 */ s32 wins[4];
    /* 0x7074 */ s32 losses[4];
    /* 0x7084 */ s32 unk7084; // item field option
    /* 0x7088 */ s32 unk7088; // weapon option
    /* 0x708C */ s32 unk708C;
    /* 0x7090 */ s32 unk7090; // time limit in minutes
    /* 0x7094 */ s32 unk7094; // colour rate option
    /* 0x7098 */ s32 unk7098; // start handicap
    /* 0x709C */ s32 unk709C;
    /* 0x70A0 */ s32 unk70A0; // damage option
} GameState;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
    void (*unk0C)(Player *p);
    void (*unk10)(s32 type, Vec3F *pos);
} BattleInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void *unk00;
    void (*unk04)(s32 ch, s32 prop, ...);
} ChanInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0x18 / 4];
    s32 (*unk18)(s32 port, s32 button);
} ContInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 id, s32 model);
    u16 (*unk18)(s32 id);
    void (*unk1C)(s32 id, s32 kind, void *callback, void *arg, s32);
    void (*unk20)(s32 id, s32 prop, ...);
    void (*unk24)(s32 id, s32 part, Mtx4F *src);
    void (*unk28)(s32 id, s32 part, Mtx4F *dst);
    void *unk2C;
    void (*unk30)(s32 id, s32 flags);
    void *unk34;
    void (*unk38)(s32 id, s32 flags);
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[(0x58 - 0x34) / 4];
    void (*ortho)(Mtx4F *m, f32 l, f32 r, f32 b, f32 t);
    void *unk5C[(0x70 - 0x5C) / 4];
    void (*pop)(void);
    void (*load)(Mtx4F *m);
    void *unk78;
    void (*push)(Mtx4F *m);
} FmtxInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00;
    void (*unk04)(s32 font);
    void (*unk08)(f64 sx, f64 sy);
    void (*unk0C)(s32 r, s32 g, s32 b, s32 a);
    void *unk10[(0x24 - 0x10) / 4];
    void (*unk24)(s32 x, s32 y, char *s);
    void (*unk28)(void);
} FontInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    f32 (*length)(Vec3F *v);
    void *unk10[(0x1C - 0x10) / 4];
    void (*copy)(Vec3F *vd, Vec3F *va);
    f32 (*scalarProj)(Vec3F *a, Vec3F *b);
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*add)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk2C[(0x34 - 0x2C) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*scale)(Vec3F *vd, Vec3F *va, f32 s);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x58 - 0x40) / 4];
    void (*unk58)(s32 x0, s32 x1, s32 y0, s32 y1);
    void *unk5C[(0x84 - 0x5C) / 4];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;

// interface table of uvsprt_rom.o (SPRT)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void *unk08[(0x10 - 0x8) / 4];
    void (*unk10)(s32 sprite);
    void *unk14[(0x1C - 0x14) / 4];
    void (*unk1C)(s32 sprite, ...);
} SprtInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dest, const char *fmt, ...);
} StrgInterface;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(s32 texture, ...);
} TextInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
    void *unk08[(0x30 - 0x8) / 4];
    void (*seed)(u32 seed);
    f32 (*randF)(void);
    f32 (*unk38)(void);
} MathInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
    void (*unk10)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*unk0C)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*unk20)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 flags);
    void (*unk10)(s32 flags);
    void (*unk14)(s32 texture);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*unk5C)(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1);
} StatInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 which, f32 value);
    void *unk10[(0x120 - 0x10) / 4];
    void (*unk120)(s32 grp);
    void (*unk124)(s32 grp);
    void (*unk128)(s32 grp, s32 which, f32 value);
} UdynInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 parent, s32 win);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16 id);
    void (*unk78)(s32 win, char *name);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32 win, s32 panel);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16 id);
    void (*unk9C)(s32 panel, char *name);
} GuiInterface;

typedef struct {
    /* 0x00 */ void *src;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8 pad10[0x58 - 0x10];
} IsctHit; // size = 0x58

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x54 / 4];
    s32 (*unk54)(Vec3F *p1, Vec3F *p0, s32 flags, s32 mask, s32 dobj, s32 arg5, IsctHit *hit);
} IsctInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 id);
    void *unk0C;
    void (*unk10)(s32 slot, Mtx4F *m);
    void (*unk14)(s32 slot, ...);
    void *unk18[(0x28 - 0x18) / 4];
    void (*unk28)(s32 slot);
    void (*unk2C)(s32 slot);
    void *unk30[(0x4C - 0x30) / 4];
    s32 *unk4C;
} UpfxInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 active);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*callback)(void));
    void *unk20[(0x28 - 0x20) / 4];
    u8 *unk28;
} GguiInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00;
    void (*unk04)(SoundHandle *h, s32 sound, s32 arg2, f32 vol, f32 pitch, f32 pan, Mtx4F *m);
    void (*unk08)(SoundHandle *h, s32 sound, s32 arg2, f32 vol, f32 pitch);
    void *unk0C[(0x2C - 0xC) / 4];
    void (*unk2C)(void);
    void *unk30[(0x40 - 0x30) / 4];
    void (*unk40)(s32 level);
    void *unk44;
    f32 (*unk48)(void);
    f32 (*unk4C)(void);
    void *unk50[(0x60 - 0x50) / 4];
    void (*unk60)(SoundHandle *h, s32 sound, s32 arg2, f32 vol);
    void *unk64[(0x70 - 0x64) / 4];
    void (*unk70)(SoundHandle *h);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *h);
    void *unkD0[(0xDC - 0xD0) / 4];
    void (*unkDC)(void);
    void (*unkE0)(s32 sound);
    void (*unkE4)(s32 sound);
} SndmInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(Camera *cam);
    void (*unk20)(Camera *cam, s32 prop, ...);
    void *unk24[(0x2C - 0x24) / 4];
    void (*unk2C)(s32 parent);
    Camera **unk30;
    f32 *unk34;
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*unk34)(f32 x);
    void *unk38[(0xFC - 0x38) / 4];
    void (*unkFC)(char *name, s32 timer, s32 y);
    void *unk100;
    s32 (*unk104)(s32 parent, char *name, s32 flags, f32 min, f32 max, void *value, s32 *out);
} MiscInterface;

typedef struct {
    u8 pad0[0x8];
    s8 unk8;
} SceneInfo;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneInfo *unk2C;
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*unk04)(s32 count, s32 *cams);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 pause);
} RplyInterface;

// interface table of piece.o (piec)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 obj, s32 model, Vec3F *pos, f32 a, f32 b, s32 c);
    void (*unk0C)(s32, s32, ...);
} PiecInterface;

// break-apart pieces of a model (the model's file data + 0x20)
typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ u8 pad24[0x2C - 0x24];
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
} PieceInfo;

typedef struct {
    /* 0x00 */ u8 pad0[0x20];
    /* 0x20 */ PieceInfo *pieces;
} ModelData;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(Player *p);
    void *unk10[(0x34 - 0x10) / 4];
    void (*unk34)(s32 snd, s32 idx);
    void (*unk38)(s32 idx);
    void *unk3C[(0x4C - 0x3C) / 4];
    void (*unk4C)(Player *p, s32 idx);
} CaudInterface;

// interface table of expl.o (expl)
typedef struct {
    void *unk00;
    void (*unk04)(Vec3F *pos, f32 radius);
} ExplInterface;

// interface table of rumble.o (rumb)
typedef struct {
    void *unk00;
    void (*unk04)(s32 port, f32 level, f32 strength, f32 duration);
} RumbInterface;

// interface table of pause.o (paus)
typedef struct {
    void *unk00;
    void (*unk04)(s32 mode);
    void (*unk08)(void);
    void (*unk0C)(void);
} PausInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(CarAnim *anim);
    void *unk0C[(0x14 - 0xC) / 4];
    void (*unk14)(CarAnim *anim, s32 prop, ...);
    void *unk18[(0x30 - 0x18) / 4];
    void (*unk30)(s32 color, u8 *r, u8 *g, u8 *b);
} CaraInterface;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00;
    Player *(*unk04)(s32 port);
    void (*unk08)(Player *p);
    void (*unk0C)(Player *p);
    void (*unk10)(s32 win);
    void *unk14[(0x20 - 0x14) / 4];
    void (*unk20)(Player *p);
} PlyrInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(CarObj *obj, Vec3F *pos, s32);
    void *unk40[(0x48 - 0x40) / 4];
    void (*unk48)(CarObj *obj);
} MotnInterface;

// interface table of uvvattr_rom.o (VATR)
typedef struct {
    void *unk00;
    void (*unk04)(u32 id, s32 flags, ...);
    void *unk08;
    s32 (*unk0C)(s32 max, u32 *out, s32 flags, ...);
} VatrInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern ContInterface *D_80025BE8;  // uvcont_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FontInterface *D_80025C00;  // uvfont_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern SprtInterface *D_80025C14;  // uvsprt_rom.o
extern StrgInterface *D_80025C18;  // uvstring_rom.o
extern TextInterface *D_80025C20;  // uvtexture_rom.o
extern MathInterface *D_80025C2C;  // uvmath_rom.o
extern GeomInterface *D_80025C34;  // uvgeom_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern UdynInterface *D_80025C54;  // uvdyn_rom.o
extern GuiInterface *D_80025C64;   // uvgui_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern GguiInterface *D_80025C74;  // gamegui.o
extern SndmInterface *D_80025C78;  // snd.o
extern CammInterface *D_80025C7C;  // cam.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern ScrnInterface *D_80025C88;  // scrn.o
extern RplyInterface *D_80025C90;  // replay.o
extern PiecInterface *D_80025CA8;  // piece.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern ExplInterface *D_80025CD0;  // expl.o
extern RumbInterface *D_80025CE8;  // rumble.o
extern GameState D_80025CF0;

static s32 D_batl_B00000;
static PausInterface *D_batl_B00004;
static CaraInterface *D_batl_B00008;
static PlyrInterface *D_batl_B0000C;
static MotnInterface *D_batl_B00010;
static VatrInterface *D_batl_B00014;
static s32 D_batl_B00018;
static s32 D_batl_B0001C;
static s32 D_batl_B00020;
static s32 D_batl_B00024;
static s32 D_batl_B00028;
static s32 D_batl_B0002C;
static s32 D_batl_B00030;
static s32 D_batl_B00034;
static s32 D_batl_B00038;
static Battle D_batl_B00040;
static Vec3F D_batl_B022B8[30];
static Vec3F D_batl_B02420[30];
static s32 D_batl_B02588;
static s32 D_batl_B02590[4];
static s32 D_batl_B025A0[4];
static SoundHandle D_batl_B025B0[4];
static SoundHandle D_batl_B025D0[4];

Vec3F D_batl_D00000[14] = {
    { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f, 0.0f },
    { 1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 1.0f },
    { 0.0f, 0.0f, 0.0f }, { 0.5f, 0.5f, 0.5f },
    { 1.0f, 1.0f, 1.0f }, { 0.3f, 0.3f, 0.3f },
    { 0.7f, 0.7f, 0.7f }, { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
};
Vec3F D_batl_D000A8[8] = {
    { 0.0f, 0.0f, 0.0f }, { 0.5f, 0.5f, 0.5f },
    { 1.0f, 1.0f, 1.0f }, { 0.3f, 0.3f, 0.3f },
    { 0.7f, 0.7f, 0.7f }, { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f },
};
s32 D_batl_D00108[8] = { 3, 3, 5, 1, 1, 1, 1, 0 };
Vec3F D_batl_D00128[12] = {
    { 39.5f, 0.0f, 10.0f }, { 1.13f, -1.9f, 39.9f },
    { 104.7f, 0.0f, 31.2f }, { -4.56f, 0.0f, 4.45f },
    { 0.0f, 0.0f, 16.14f }, { 0.0f, 0.1f, 56.86f },
    { 11.15f, 9.56f, 12.0f }, { 4.86f, 0.97f, 12.59f },
    { 0.0f, 0.0f, 5.5f }, { 2.1f, -0.35f, 20.28f },
    { 2.1f, -0.35f, 20.28f }, { 2.1f, -0.35f, 20.28f },
};
s32 D_batl_D001B8[6] = { 30, 170, 30, 170, 100, 100 };
s32 D_batl_D001D0[6] = { 185, 185, 80, 80, 185, 80 };
s32 D_batl_D001E8[3][2] = { { 65, 66 }, { 97, 98 }, { 95, 96 } };
s32 D_batl_D00200[3][2] = { { 63, 64 }, { 93, 94 }, { 91, 92 } };
s32 D_batl_D00218[3] = { 261, 420, 419 };
f32 D_batl_D00224[3] = { 0.33f, 0.1f, -0.25f };
s32 D_batl_D00230[9] = { 55, 55, 55, 55, 55, 55, 55, 55, 55 };
s32 D_batl_D00254[9] = { 272, 274, 280, 262, 278, 268, 276, 61, 52 };
s32 D_batl_D00278[9] = { 270, 52, 52, 52, 52, 46, 52, 52, 52 };
s32 D_batl_D0029C[5] = { 1008, 1010, 1016, 1008, 1014 };
s32 D_batl_D002B0[4] = { 1005, 1012, 1008, 1008 };
s32 D_batl_D002C0[6] = { 1018, 1004, 1002, 1019, 1007, 1003 };
s32 D_batl_D002D8[3] = { 262, 266, 264 };
s32 D_batl_D002E4[3] = { 283, 285, 284 };
s32 D_batl_D002F0[10] = { 282, 1021, 1410, 1411, 1412, 1413, 1414, 1415, 1416, 1417 };
s32 D_batl_D00318 = 0;
s32 D_batl_D0031C = 1;
s32 D_batl_D00320 = 1;
s32 D_batl_D00324[13] = { 0, 0, 0, 0, 200, 125, 200, 200, 210, 120, 250, 270, 125 };
extern char *D_batl_D00358[3][4];
extern s32 D_batl_D00388[8];
extern f32 D_batl_D003A8[4];

// a random index in [0, n): the product truncates toward zero, so both ends are clamped
#define RAND_INDEX(x, n) x = D_80025C2C->randF() * (n); if (x < 0) { x = 0; } else if ((n) - 1 < x) { x = (n) - 1; }

void func_batl_006A4(void);
void func_batl_00788(void);
void func_batl_00D38(Player *p);
void func_batl_00DB0(void);
void func_batl_01318(s32 type, Vec3F *pos);
void func_batl_013D8(void);
void func_batl_01A68(void);
void func_batl_01B34(void);
void func_batl_01BB8(void);
void func_batl_01DB0(void);
void func_batl_02750(void);
void func_batl_0282C(void);
void func_batl_02CD0(void);
void func_batl_02F6C(void);
void func_batl_0372C(void);
void func_batl_03A54(void);
void func_batl_03D08(void);
void func_batl_04074(s32 arg0);
void func_batl_0425C(void);
void func_batl_04438(BattlePlayer *bp);
void func_batl_04580(BattlePlayer *bp);
void func_batl_04694(BattlePlayer *bp);
void func_batl_049C8(BattlePlayer *bp);
void func_batl_04F18(BattlePlayer *bp, f32 time);
void func_batl_04F9C(BattlePlayer *bp, f32 time);
void func_batl_05034(BattlePlayer *bp, f32 time);
void func_batl_050D4(BattlePlayer *bp);
void func_batl_05538(void);
s32 func_batl_05764(BattlePlayer *bp, BattlePlayer *by, f32 amount, s32 arg3);
void func_batl_05A1C(BattlePlayer *bp, BattlePlayer *by);
void func_batl_05ADC(BattlePlayer *bp, BattlePlayer *by);
s32 func_batl_05C3C(BattlePlayer *bp, BattlePlayer *from);
void func_batl_05D34(BattlePlayer *bp);
void func_batl_05E68(s32 i);
void func_batl_06170(ItemSet *set);
void func_batl_06344(void);
void func_batl_0652C(BattleItem *item);
void func_batl_06784(BattleItem *item);
void func_batl_06804(BattleItem *item);
void func_batl_06900(BattleItem *item);
s32 func_batl_06954(Vec3F *pos, f32 radius);
void func_batl_06AD0(WeaponSet *set);
void func_batl_06C84(void);
void func_batl_06E98(BattleWeapon *w);
void func_batl_07254(BattleWeapon *w);
void func_batl_0733C(BattleWeapon *w);
void func_batl_073BC(BattleWeapon *w, BattlePlayer *bp);
void func_batl_07740(BattleWeapon *w, BattlePlayer *bp);
s32 func_batl_078EC(Vec3F *pos, f32 radius);
void func_batl_07A68(BattleWeapon *w);
void func_batl_07C58(Missile *m);
void func_batl_07DC4(void);
void func_batl_07E78(Missile *m);
void func_batl_07F30(Missile *m);
Missile *func_batl_07FF4(void);
void func_batl_0807C(BattlePlayer *bp);
void func_batl_081D8(Missile *m);
void func_batl_08454(Missile *m, BattlePlayer *bp);
void func_batl_085F8(BattlePlayer *bp);
void func_batl_08858(Missile *m);
void func_batl_08B70(BattlePlayer *bp);
void func_batl_08DC8(Missile *m);
void func_batl_090F0(Missile *m);
s32 func_batl_09144(Missile *m, f32 life);
s32 func_batl_09314(Missile *m, Vec3F *p1, Vec3F *p0);
void func_batl_09410(Missile *m);
void func_batl_0969C(Missile *m, f32 rate);
void func_batl_09838(Mtx4F *m, Vec3F *dir);
void func_batl_09910(Missile *m);

void func_batl_00000(BattleInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_batl_006A4;
    iface->update = func_batl_00788;
    iface->unk0C = func_batl_00D38;
    iface->unk10 = func_batl_01318;
    iface->draw = func_batl_01B34;
    D_80025CF0.unk88 = 0;
    D_batl_B0002C = D_80025CF0.unkCC;
    D_batl_B00030 = *D_80025C70->unk4C;
    D_batl_B00034 = D_80025CF0.unkB0;
    D_batl_B00038 = D_80025CF0.unk94;
    D_80025CF0.unkCC = 1;
    D_80025CF0.unk94 = 11;
    if (D_80025CF0.unk24 == 2) {
        *D_80025C7C->unk34 = 0.7f;
    } else {
        *D_80025C7C->unk34 = 0.5f;
    }
    D_batl_B00018 = uvTimerAlloc("BATTLE CAR");
    D_batl_B0001C = uvTimerAlloc("BATTLE CAR POST");
    D_batl_B00020 = uvTimerAlloc("BATTLE ITEMS WEAPONS");
    D_batl_B00024 = uvTimerAlloc("BATTLE DYNSYS");
    D_batl_B00028 = uvTimerAlloc("BATTLE HUD");
    D_batl_B00004 = uvModuleGet('paus');
    D_batl_B00008 = uvModuleGetLoaded('cara');
    D_batl_B0000C = uvModuleGet('plyr');
    D_batl_B00010 = uvModuleGet('motn');
    uvModuleGet('batl');
    D_batl_B00014 = uvModuleGet('VATR');
    uvFtAcquire('UVTX', 0x418);
    uvFtAcquire('UVTX', 0x2A);
    uvFtAcquire('UVTX', 0x409);
    uvFtAcquire('UVTX', 0x3F0);
    uvFtAcquire('UVTX', 0x3F2);
    uvFtAcquire('UVTX', 0x3F8);
    uvFtAcquire('UVTX', 0x3ED);
    uvFtAcquire('UVTX', 0x3F4);
    uvFtAcquire('UVTX', 0x3F6);
    uvFtAcquire('UVTX', 0x3EC);
    uvFtAcquire('UVTX', 0x3FA);
    uvFtAcquire('UVTX', 0x3FB);
    uvFtAcquire('UVTX', 0x3EA);
    uvFtAcquire('UVTX', 0x3EB);
    uvFtAcquire('UVTX', 0x3EF);
    uvFtAcquire('UVMD', 0x34);
    uvFtAcquire('UVMD', 0x60);
    uvFtAcquire('UVMD', 0x110);
    uvFtAcquire('UVMD', 0x112);
    uvFtAcquire('UVMD', 0x118);
    uvFtAcquire('UVMD', 0x106);
    uvFtAcquire('UVMD', 0x10A);
    uvFtAcquire('UVMD', 0x108);
    uvFtAcquire('UVMD', 0x10C);
    uvFtAcquire('UVMD', 0x116);
    uvFtAcquire('UVMD', 0x10E);
    uvFtAcquire('UVMD', 0x114);
    uvFtAcquire('UVMD', 0x3D);
    uvFtAcquire('UVMD', 0x2E);
    uvFtAcquire('UVMD', 4);
    uvFtAcquire('UVMD', 0x11B);
    uvFtAcquire('UVMD', 0x11D);
    uvFtAcquire('UVMD', 0x11C);
    uvFtAcquire('UVMD', 0x11A);
    uvFtAcquire('UVMD', 0x37);
    uvFtAcquire('UVMD', D_batl_D00218[D_80025CF0.unk174]);
    uvFtAcquire('UVPX', 6);
    uvFtAcquire('UVTS', 0xC);
    uvFtAcquire('UVTX', 0x40F);
    uvFtAcquire('UVTX', 0x410);
    uvFtAcquire('UVTX', 0x411);
    uvFtAcquire('UVTX', 0x412);
    uvFtAcquire('UVTX', 0x413);
    uvFtAcquire('UVTX', 0x414);
    uvFtAcquire('UVTX', 0x415);
    uvFtAcquire('UVTX', 0x416);
    uvFtAcquire('UVTX', D_batl_D002B0[D_80025CF0.unk44]);
    uvFtAcquire('UVBT', D_batl_D001E8[D_80025CF0.unk174][0]);
    uvFtAcquire('UVBT', D_batl_D001E8[D_80025CF0.unk174][1]);
    uvFtAcquire('UVBT', D_batl_D00200[D_80025CF0.unk174][0]);
    uvFtAcquire('UVBT', D_batl_D00200[D_80025CF0.unk174][1]);
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk128(D_80025CF0.unk90, 0, 1.0f);
    }
    D_batl_B00040.numPlayers = D_80025CF0.unk24;
    D_80025CF0.unkB0 = 2;
    D_batl_B00040.damFactor = 0.01f;
    D_batl_B00040.damageMin = 0.010f;
    D_batl_B00040.damageMax = 0.35f;
    D_batl_B00040.missileSpeed = 100.0f;
    D_batl_B00040.time = 0.0f;
    D_batl_B00040.numItemPos = 0;
    D_batl_B00040.numWeaponPos = 0;
    D_batl_B00040.winner = -1;
    D_batl_B00040.state = 0;
    D_80025C2C->seed(D_80025C2C->unk38() * 1000.0f);
    func_batl_06170(&D_batl_B00040.items);
    func_batl_06AD0(&D_batl_B00040.weapons);
    func_batl_07C58(D_batl_B00040.missiles);
    D_batl_B02588 = 1;
    for (i = 0; i < 4; i++) {
        D_80025C78->unkCC(&D_batl_B025B0[i]);
        D_80025C78->unkCC(&D_batl_B025D0[i]);
    }
}

void func_batl_006A4(void) {
    s32 i;

    D_80025CF0.unkCC = D_batl_B0002C;
    D_80025CF0.unk94 = D_batl_B00038;
    D_80025CF0.unkB0 = D_batl_B00034;
    *D_80025C70->unk4C = D_batl_B00030;
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk98[i] = 0;
        D_80025C78->unk70(&D_batl_B025B0[i]);
        D_80025C78->unk70(&D_batl_B025D0[i]);
    }
}

void func_batl_00788(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        D_80025CF0.unk98[i] = 0;
    }
    if (D_batl_B02588 != 0) {
        func_batl_013D8();
    }
    switch (D_batl_B00040.state) {
    case 0:
        D_batl_D00320 = 1;
        D_batl_D00318 = D_80025C2C->randF() * 4.0f;
        if (D_batl_D0031C != 0) {
            func_batl_04074(D_batl_D00318);
        }
        func_batl_00DB0();
        break;
    case 1:
        D_80025C78->unkE4(0x9B);
        D_80025C78->unkE4(0x6B);
        D_80025C78->unkE4(0x2C);
        D_80025C78->unkE4(0x80);
        D_80025C78->unkE4(0x41);
        D_80025C78->unkE4(0x6A);
        D_80025C78->unkE4(0x81);
        D_80025C78->unkE4(0x83);
        D_80025C78->unkE4(0xAA);
        D_80025C78->unkE4(0xAF);
        D_80025C78->unkE4(0xB0);
        D_80025C78->unkE4(0xB1);
        D_80025C78->unkE4(0x4D);
        D_80025C78->unkE4(0x86);
        D_80025C78->unkE4(0xAC);
        D_80025C78->unkE4(0xAD);
        D_80025C78->unkE4(0xAE);
        D_80025C78->unkE4(0xA0);
        D_80025C78->unkE4(0xDF);
        D_80025C78->unkE4(0x9F);
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            D_batl_B0000C->unk20(D_batl_B00040.players[i].player);
            if (D_80025BE8->unk18(i, 0x1000) || D_80025BE8->unk18(i, 0x8000)) {
                D_batl_B00040.state = 2;
            }
            D_80025CC4->unk34(D_batl_B00040.players[i].player->snd, i);
        }
        D_80025C78->unk40(0);
        D_80025C78->unkDC();
        D_80025C78->unkE0(0xDB);
        D_80025C78->unkE0(0xC);
        D_80025C78->unkE0(0xE);
        D_80025C78->unk2C();
        break;
    case 2:
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            D_batl_B0000C->unk20(D_batl_B00040.players[i].player);
            if (D_80025BE8->unk18(i, 0x1000) || D_80025BE8->unk18(i, 0x8000)) {
                D_batl_B00040.state = 3;
                D_batl_B00004->unk04(3);
            }
            D_80025CC4->unk34(D_batl_B00040.players[i].player->snd, i);
        }
        D_80025C78->unk40(0);
        D_80025C78->unkDC();
        D_80025C78->unkE0(0xDB);
        D_80025C78->unkE0(0xC);
        D_80025C78->unkE0(0xE);
        D_80025C78->unk2C();
        break;
    case 3:
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            D_batl_B0000C->unk20(D_batl_B00040.players[i].player);
        }
        D_batl_D0031C = 1;
        D_batl_B00004->unk08();
        D_80025C78->unk2C();
        break;
    }
}

void func_batl_00D38(Player *p) {
    s32 i;

    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        if (p == D_batl_B00040.players[i].player) {
            func_batl_05ADC(&D_batl_B00040.players[i], NULL);
        }
    }
}

void func_batl_00DB0(void) {
    s32 i;
    s32 max;
    s32 play;
    SoundHandle snd;
    BattlePlayer *bp;

    play = 0;
    if (D_80025CF0.unk7090 * 60.0f < D_batl_B00040.time && D_80025CF0.unk7090 > 0) {
        D_batl_B00040.state = 1;
        max = 0;
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            if (max < D_batl_B00040.players[i].numItems) {
                max = D_batl_B00040.players[i].numItems;
                D_batl_B00040.winner = D_batl_B00040.players[i].player->port;
            }
        }
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            if (max == D_batl_B00040.players[i].numItems && i != D_batl_B00040.winner) {
                D_batl_B00040.winner = -1;
            }
        }
        for (i = 0; i < 4; i++) {
            D_80025CF0.losses[i]++;
        }
        if (D_batl_B00040.winner >= 0) {
            D_80025CF0.losses[D_batl_B00040.winner]--;
            D_80025CF0.wins[D_batl_B00040.winner]++;
        }
    }
    if (D_80025CF0.unk9C == 0 && D_80025CF0.unk86 == 0 && D_80025CF0.unk88 == 0) {
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            if (D_80025BE8->unk18(i, 0x1000)) {
                D_80025C90->unk0C(D_80025CF0.unk86 == 0);
            }
        }
    }
    i = 0;
    if (D_80025CF0.unk86 != 0) {
        D_batl_B00004->unk08();
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            D_80025CC4->unk0C(D_batl_B00040.players[i].player);
            D_batl_B0000C->unk20(D_batl_B00040.players[i].player);
        }
    } else {
        D_batl_B00040.time += D_80025CF0.unk80;
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            D_80025CC4->unk4C(D_batl_B00040.players[i].player, i);
            D_80025CC4->unk38(D_batl_B00040.players[i].player->port);
        }
        uvTimerStart(D_batl_B00018);
        D_80025BEC->unk38(D_batl_B00040.flag, 2);
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            func_batl_04694(&D_batl_B00040.players[i]);
            if (D_batl_B00040.players[i].numItems >= D_batl_B00040.items.needed) {
                if (D_batl_D00324[i] == 0) {
                    play = 1;
                }
                D_batl_D00324[i] = 1;
                D_80025BEC->unk30(D_batl_B00040.flag, 2);
            } else {
                D_batl_D00324[i] = 0;
            }
        }
        if (play) {
            D_80025C78->unkCC(&snd);
            D_80025C78->unk08(&snd, 0x97, 0x7FFF, D_80025C78->unk4C(), 0.5f);
        }
        uvTimerStop(D_batl_B00018);
        if (D_80025CF0.unk90 != 0) {
            uvTimerStart(D_batl_B00024);
            D_80025C54->unk0C(0, D_80025CF0.unk80);
            D_80025C54->unk124(D_80025CF0.unk90);
            uvTimerStop(D_batl_B00024);
        }
        uvTimerStart(D_batl_B00020);
        func_batl_05538();
        func_batl_06344();
        func_batl_06C84();
        func_batl_07DC4();
        uvTimerStop(D_batl_B00020);
        uvTimerStart(D_batl_B0001C);
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            func_batl_050D4(&D_batl_B00040.players[i]);
        }
        uvTimerStop(D_batl_B0001C);
        for (i = 0; i < D_80025CF0.unk24; i++) {
            D_80025CF0.unk98[i] = 1;
        }
    }
}
void func_batl_01318(s32 type, Vec3F *pos) {
    switch (type) {
    case 0:
        D_80025C04->copy(&D_batl_B022B8[D_batl_B00040.numItemPos], pos);
        D_batl_B00040.numItemPos++;
        break;
    case 1:
        D_80025C04->copy(&D_batl_B02420[D_batl_B00040.numWeaponPos], pos);
        D_batl_B00040.numWeaponPos++;
        break;
    }
}

void func_batl_013D8(void) {
    s32 i;
    s32 cams[4];
    Mtx4F m;

    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        D_batl_B00040.players[i].player = D_batl_B0000C->unk04(i);
        func_batl_04438(&D_batl_B00040.players[i]);
        cams[i] = (s32)D_batl_B00040.players[i].player->cam;
    }
    D_80025C88->unk04(D_batl_B00040.numPlayers, cams);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        D_batl_B00008->unk14(D_batl_B00040.players[i].player->anim, 9, 12, 8, D_80025CF0.cfg[i].color, 0);
        D_batl_B00008->unk08(D_batl_B00040.players[i].player->anim);
        D_80025BEC->unk30(D_batl_B00040.players[i].player->dobj, 2);
        D_80025BEC->unk30(D_batl_B00040.players[i].player->dobj, 1);
        D_batl_B00040.players[i].arrow = D_80025BEC->unk3C();
        D_80025BEC->unk14(D_batl_B00040.players[i].arrow, D_batl_D002E4[i]);
        D_80025BEC->unk1C(D_batl_B00040.players[i].arrow, 4, func_batl_05E68, (void *)i, 0);
        D_80025BEC->unk30(D_batl_B00040.players[i].arrow, 2);
        D_80025BEC->unk38(D_batl_B00040.players[i].arrow, 1);
        D_80025C7C->unk1C(D_batl_B00040.players[i].player->cam);
        switch (D_80025CF0.unk7098) {
        case 0:
            break;
        case 1:
            func_batl_04F18(&D_batl_B00040.players[i], -1.0f);
            break;
        case 2:
            func_batl_04F9C(&D_batl_B00040.players[i], -1.0f);
            break;
        case 3:
            func_batl_05034(&D_batl_B00040.players[i], -1.0f);
            break;
        }
    }
    D_batl_B00040.flag = D_80025BEC->unk3C();
    D_80025BEC->unk14(D_batl_B00040.flag, D_batl_D00218[D_80025CF0.unk174]);
    D_80025BEC->unk38(D_batl_B00040.flag, 2);
    D_80025BEC->unk38(D_batl_B00040.flag, 1);
    D_80025BFC->identity(&m);
    m.m[3][0] = D_batl_D00128[D_80025CF0.unk44 - 17].x;
    m.m[3][1] = D_batl_D00128[D_80025CF0.unk44 - 17].y;
    m.m[3][2] = D_batl_D00128[D_80025CF0.unk44 - 17].z + 2.0f;
    D_80025BEC->unk24(D_batl_B00040.flag, 0, &m);
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk120(D_80025CF0.unk90);
    }
    D_80025C74->unk1C(func_batl_03D08);
    D_80025C74->unk10(0);
    D_batl_B00040.mapScale = D_batl_D002F0[D_80025CF0.unk44];
    if (D_batl_B00040.numPlayers < 3) {
        D_batl_B00040.mapScale = 32.0f / D_batl_B00040.mapScale;
        D_batl_B00040.mapX = 260;
        D_batl_B00040.mapY = 120;
    } else if (D_batl_B00040.numPlayers == 4) {
        D_batl_B00040.mapScale = 32.0f / D_batl_B00040.mapScale;
        D_batl_B00040.mapX = 160;
        D_batl_B00040.mapY = 120;
    } else {
        D_batl_B00040.mapScale = 46.0f / D_batl_B00040.mapScale;
        D_batl_B00040.mapX = 230;
        D_batl_B00040.mapY = 69;
    }
    D_batl_B00040.fogR = D_batl_B00040.players[0].player->cam->fogR;
    D_batl_B00040.fogG = D_batl_B00040.players[0].player->cam->fogG;
    D_batl_B00040.fogB = D_batl_B00040.players[0].player->cam->fogB;
    for (i = 0; i < 4; i++) {
        D_batl_B02590[i] = D_80025C14->unk04();
        D_batl_B025A0[i] = D_80025C14->unk04();
        D_80025C14->unk1C(D_batl_B02590[i], 9, D_batl_D00200[D_80025CF0.unk174][0], 0);
        D_80025C14->unk1C(D_batl_B025A0[i], 9, D_batl_D00200[D_80025CF0.unk174][1], 0);
        if (D_batl_B00040.numPlayers < 3) {
            D_80025C14->unk1C(D_batl_B02590[i], 2, D_batl_D001B8[i + 4] - 5, D_batl_D001D0[i + 4], 3, 1, 0);
            D_80025C14->unk1C(D_batl_B025A0[i], 2, D_batl_D001B8[i + 4] - 5, D_batl_D001D0[i + 4], 3, 1, 0);
        } else {
            D_80025C14->unk1C(D_batl_B02590[i], 2, D_batl_D001B8[i] - 5, D_batl_D001D0[i], 3, 1, 0);
            D_80025C14->unk1C(D_batl_B025A0[i], 2, D_batl_D001B8[i] - 5, D_batl_D001D0[i], 3, 1, 0);
        }
    }
    D_batl_B02588 = 0;
}
void func_batl_01A68(void) {
    D_80025C80->unkFC("CAR", D_batl_B00018, 180);
    D_80025C80->unkFC("CAR POST", D_batl_B0001C, 170);
    D_80025C80->unkFC("ITEMS", D_batl_B00020, 150);
    D_80025C80->unkFC("DYNSYS", D_batl_B00024, 160);
    D_80025C80->unkFC("HUD", D_batl_B00028, 150);
}

void func_batl_01B34(void) {
    if (D_80025CF0.unk86 != 0) {
        D_batl_B00004->unk0C();
    }
    uvTimerStart(D_batl_B00028);
    func_batl_01BB8();
    uvTimerStop(D_batl_B00028);
    if (D_80025CF0.unk18C != 0 && D_80025CF0.unkBC == 2) {
        func_batl_01A68();
    }
}

void func_batl_01BB8(void) {
    Mtx4F m;

    D_80025C08->unk58(0, D_80025C08->unk88(), 0, D_80025C08->unk84());
    D_80025BFC->ortho(&m, 0.0f, D_80025C08->unk88() - 1, 0.0f, D_80025C08->unk84() - 1);
    D_80025BFC->load(&m);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0xBA7C0000);
    switch (D_batl_B00040.state) {
    case 0:
        if (D_80025CF0.unk86 == 0 && D_80025CF0.unk709C == 0) {
            func_batl_02750();
            func_batl_0282C();
        }
        func_batl_02F6C();
        func_batl_0372C();
        func_batl_03A54();
        func_batl_02CD0();
        break;
    case 1:
    case 2:
        func_batl_01DB0();
        break;
    case 3:
        D_batl_B00004->unk0C();
        break;
    }
    D_80025C44->unk54();
}
char *D_batl_D00358[3][4] = {
    { "Squashes", "Squashed", "Wins", "Losses" },
    { "Flach", "Lang", "Siege", "Niederlagen" },
    { "Pulv)risations", "Atomis)s", "Victoires", "D)faites" },
};

// The empty `do {} while (0);` at the end of the squash arm ends the optimiser's basic block
// before the arm's jump, so the code generator closes the arm's alias region (.alias) before the
// `b` instead of after it. After the jump those records would form an unreachable block that
// falls into the else arm, the assembler would not recognise the loop, and its cross-block pull
// would stop after 10 candidates instead of 100: the clamps' `slti` would then not move into the
// `bgez` delay slots.
void func_batl_01DB0(void) {
    s32 v;
    Mtx4F m1;
    Mtx4F m2;
    s32 i;
    s32 x;
    char buf[44];
    SoundHandle snd;
    s32 y;
    s32 a;
    s32 b;

    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025C78->unkCC(&snd);
    D_80025BFC->identity(&m2);
    D_80025C44->unk14(0xFFF);
    D_80025BFC->identity(&m1);
    D_80025BFC->translate(&m1, 0.0f, 1.0f, 0.0f);
    D_80025BFC->push(&m1);
    D_80025C38->unk0C();
    D_80025C38->unk04(22, 225, 0, 0, 0, 0, 0, 0, 175);
    D_80025C38->unk04(22, 16, 0, 0, 0, 0, 0, 0, 175);
    D_80025C38->unk04(298, 16, 0, 0, 0, 0, 0, 0, 175);
    D_80025C38->unk04(298, 225, 0, 0, 0, 0, 0, 0, 175);
    D_80025C38->unk20();
    D_80025C00->unk04(1);
    D_80025C00->unk08(1.0, 1.0);
    v = (D_batl_B00040.state == 1) ? 0 : 2;
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        x = D_batl_D001B8[i];
        y = D_batl_D001D0[i];
        if (D_batl_B00040.numPlayers < 3) {
            x = D_batl_D001B8[i + 4];
            y = D_batl_D001D0[i + 4];
        }
        if (D_batl_B00040.state == 1) {
            a = D_batl_B00040.players[i].squashes;
            b = D_batl_B00040.players[i].squashed;
            do {
            } while (0);
        } else {
            a = D_80025CF0.wins[i];
            b = D_80025CF0.losses[i];
        }
        if (a < 0) {
            a = 0;
        } else if (a >= 100) {
            a = 99;
        }
        if (b < 0) {
            b = 0;
        } else if (b >= 100) {
            b = 99;
        }
        D_80025C00->unk04(1);
        D_80025C00->unk0C(0, 0, 0, 255);
        D_80025C00->unk24(x + 2, y - 27, D_batl_D00358[D_80025CF0.unk174][v]);
        D_80025C00->unk24(x + 2, y - 52, D_batl_D00358[D_80025CF0.unk174][v + 1]);
        D_80025C00->unk04(0);
        D_80025C00->unk0C(0, 0, 0, 255);
        D_80025C18->sprintf(buf, "%2d", a);
        D_80025C00->unk24(x + 94, y - 29, buf);
        D_80025C18->sprintf(buf, "%2d", b);
        D_80025C00->unk24(x + 94, y - 54, buf);
        if (i == D_batl_B00040.winner) {
            D_80025C14->unk1C(D_batl_B02590[i], 9, D_batl_D001E8[D_80025CF0.unk174][0], 0);
            D_80025C14->unk1C(D_batl_B025A0[i], 9, D_batl_D001E8[D_80025CF0.unk174][1], 0);
            if (D_batl_B00040.numPlayers < 3) {
                D_80025C14->unk1C(D_batl_B02590[i], 2, D_batl_D001B8[i + 4] - 5, D_batl_D001D0[i + 4], 3, 1, 0);
                D_80025C14->unk1C(D_batl_B025A0[i], 2, D_batl_D001B8[i + 4] - 5, D_batl_D001D0[i + 4], 3, 1, 0);
            } else {
                D_80025C14->unk1C(D_batl_B02590[i], 2, D_batl_D001B8[i] - 5, D_batl_D001D0[i], 3, 1, 0);
                D_80025C14->unk1C(D_batl_B025A0[i], 2, D_batl_D001B8[i] - 5, D_batl_D001D0[i], 3, 1, 0);
            }
            D_80025C00->unk04(1);
            D_80025C00->unk0C(251, 204, 30, 255);
            D_80025C00->unk24(x, y - 25, D_batl_D00358[D_80025CF0.unk174][v]);
            D_80025C00->unk24(x, y - 50, D_batl_D00358[D_80025CF0.unk174][v + 1]);
            func_batl_0425C();
        } else {
            D_80025C00->unk04(1);
            D_80025C00->unk0C(30, 227, 255, 255);
            D_80025C00->unk24(x, y - 25, D_batl_D00358[D_80025CF0.unk174][v]);
            D_80025C00->unk24(x, y - 50, D_batl_D00358[D_80025CF0.unk174][v + 1]);
        }
        D_80025C00->unk04(0);
        D_80025C00->unk0C(255, 255, 255, 255);
        D_80025C18->sprintf(buf, "%2d", a);
        D_80025C00->unk24(x + 90, y - 25, buf);
        D_80025C18->sprintf(buf, "%2d", b);
        D_80025C00->unk24(x + 90, y - 50, buf);
        D_80025C00->unk28();
        D_80025C14->unk1C(D_batl_B025A0[i], 3, 1, 11, 1, 12, 0, 0);
        D_80025C14->unk10(D_batl_B025A0[i]);
        D_80025C14->unk10(D_batl_B02590[i]);
    }
    D_80025C44->unk54();
    D_80025BFC->pop();
}
void func_batl_02750(void) {
    s32 r;

    r = (D_batl_B00040.numPlayers == 3) ? 46 : 32;
    D_80025C44->unk14(D_batl_D002B0[D_80025CF0.unk44]);
    D_80025C08->unk3C(1, 1, 1, 1);
    D_80025C44->unk5C(D_batl_B00040.mapX - r, D_batl_B00040.mapX + r - 1, D_batl_B00040.mapY - r,
                      D_batl_B00040.mapY + r - 1, 0.0f, 1.0f, 0.0f, 1.0f);
}

void func_batl_0282C(void) {
    s32 i;
    s32 x;
    s32 y;
    Mtx4F m;
    u8 r;
    u8 g;
    u8 b;
    f32 cr;
    f32 cg;
    f32 cb;
    BattleItem *item;
    BattlePlayer *bp;
    s32 j;

    D_80025C44->unk14(0xFFF);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        D_batl_B00008->unk30(D_80025CF0.cfg[i].color, &r, &g, &b);
        D_80025BEC->unk28(bp->player->dobj, 0, &m);
        m.m[0][0] = 1.0f;
        m.m[0][1] = 0.0f;
        m.m[0][2] = 0.0f;
        m.m[1][0] = 0.0f;
        m.m[1][1] = 1.0f;
        m.m[1][2] = 0.0f;
        m.m[2][0] = 0.0f;
        m.m[2][1] = 0.0f;
        m.m[2][2] = 1.0f;
        m.m[3][2] = 0.0f;
        m.m[3][0] = m.m[3][0] * D_batl_B00040.mapScale + D_batl_B00040.mapX;
        m.m[3][1] = m.m[3][1] * D_batl_B00040.mapScale + D_batl_B00040.mapY;
        D_80025BFC->rotate(&m, bp->player->anim->heading, 'z');
        D_80025BFC->push(&m);
        D_80025C38->unk0C();
        D_80025C38->unk04(0, 5, 0, 0, 0, 0, 0, 0, 200);
        D_80025C38->unk04(-4, -5, 0, 0, 0, 0, 0, 0, 200);
        D_80025C38->unk04(4, -5, 0, 0, 0, 0, 0, 0, 200);
        D_80025C38->unk20();
        D_80025C38->unk0C();
        D_80025C38->unk04(0, 3, 0, 0, 0, r, g, b, 200);
        D_80025C38->unk04(-2, -3, 0, 0, 0, r, g, b, 200);
        D_80025C38->unk04(2, -3, 0, 0, 0, r, g, b, 200);
        D_80025C38->unk20();
        D_80025BFC->pop();
    }
    if (&D_batl_B00040.items.field) {
    for (j = 0; j < 30; j++) {
        item = &D_batl_B00040.items.items[j];
        if (item->state == 1) {
            cr = D_batl_D00000[item->color].x;
            cg = D_batl_D00000[item->color].y;
            cb = D_batl_D00000[item->color].z;
            D_80025BEC->unk28(item->obj, 0, &m);
            D_80025C34->unk0C(cr, cg, cb, 1.0f);
            x = m.m[3][0] * D_batl_B00040.mapScale + D_batl_B00040.mapX;
            y = m.m[3][1] * D_batl_B00040.mapScale + D_batl_B00040.mapY;
            D_80025C34->unk10(x - 2, y - 2, x + 1, y + 1);
        }
    }
}
}

void func_batl_02CD0(void) {
    s32 i;
    BattlePlayer *bp;
    Mtx4F m;
    s32 x1;
    s32 y0;
    s32 y1;
    s32 x0;

    D_80025C44->unk14(0xFFF);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        if (bp->flash > 0) {
            bp->flash--;
            D_80025C44->unk14(0xFFF);
            D_80025BFC->identity(&m);
            D_80025BFC->translate(&m, 0.0f, 1.0f, 0.0f);
            D_80025BFC->push(&m);
            D_80025BDC->unk04(bp->player->cam->chan, 5, &x0, &x1, &y0, &y1, 0);
            D_80025C38->unk0C();
            D_80025C38->unk04(x0, y1, 0, 0, 0, 200, 0, 0, 140);
            D_80025C38->unk04(x0, y0, 0, 0, 0, 200, 0, 0, 140);
            D_80025C38->unk04(x1, y0, 0, 0, 0, 200, 0, 0, 140);
            D_80025C38->unk04(x1, y1, 0, 0, 0, 200, 0, 0, 140);
            D_80025C38->unk20();
            D_80025BFC->pop();
        }
    }
}
void func_batl_02F6C(void) {
    s32 i;
    Mtx4F m;
    BattlePlayer *bp;
    s32 fh;
    s32 ww;
    s32 w;
    s32 h;
    s32 tw;
    s32 th;
    s32 x0;
    s32 x1;
    s32 y0;
    s32 y1;

    D_80025BFC->identity(&m);
    D_80025BFC->translate(&m, 0, 1.0f, 0);
    D_80025BFC->push(&m);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        D_80025BDC->unk04(bp->player->cam->chan, 5, &x0, &x1, &y0, &y1, 0);
        D_80025C20->unk1C(0x409, 1, &w, &h, 0);
        D_80025C44->unk14(0x409);
        D_80025C38->unk0C();
        ww = w;
        th = h << 5;
        tw = ww << 5;
        y0 += 4;
        x0 += 2;
        x1 -= 2;
        if (D_batl_B00040.numPlayers >= 3 && (i == 1 || i == 3)) {
            D_80025C38->unk04(x1 - ww, y0, 0, tw, 0, 255, 255, 255, 240);
            D_80025C38->unk04(x1, y0, 0, 0, 0, 255, 255, 255, 240);
            D_80025C38->unk04(x1, y0 + h, 0, 0, th, 255, 255, 255, 240);
            D_80025C38->unk04(x1 - ww, y0 + h, 0, tw, th, 255, 255, 255, 240);
        } else {
            D_80025C38->unk04(x0, y0, 0, 0, 0, 255, 255, 255, 240);
            D_80025C38->unk04(x0 + ww, y0, 0, tw, 0, 255, 255, 255, 240);
            D_80025C38->unk04(x0 + ww, y0 + h, 0, tw, th, 255, 255, 255, 240);
            D_80025C38->unk04(x0, y0 + h, 0, 0, th, 255, 255, 255, 240);
        }
        D_80025C38->unk20();
        D_80025C44->unk14(0x2A);
        D_80025C20->unk1C(0x2A, 1, &w, &h, 0);
        fh = h * bp->health;
        tw = w << 5;
        if (bp->health >= 0.25f || bp->unk594 > 0.0f) {
            D_80025C38->unk0C();
            if (D_batl_B00040.numPlayers >= 3 && (i == 1 || i == 3)) {
                D_80025C38->unk04(x1 - w, y0, 0, tw, 0, 255, 255, 255, 240);
                D_80025C38->unk04(x1, y0, 0, 0, 0, 255, 255, 255, 240);
                D_80025C38->unk04(x1, y0 + fh, 0, 0, fh << 5, 255, 255, 255, 240);
                D_80025C38->unk04(x1 - w, y0 + fh, 0, tw, fh << 5, 255, 255, 255, 240);
            } else {
                D_80025C38->unk04(x0, y0, 0, 0, 0, 255, 255, 255, 240);
                D_80025C38->unk04(x0 + w, y0, 0, tw, 0, 255, 255, 255, 240);
                D_80025C38->unk04(x0 + w, y0 + fh, 0, tw, fh << 5, 255, 255, 255, 240);
                D_80025C38->unk04(x0, y0 + fh, 0, 0, fh << 5, 255, 255, 255, 240);
            }
            D_80025C38->unk20();
            bp->unk594 -= 2.0f * D_80025CF0.unk80;
            if (bp->unk594 <= 0.0f) {
                bp->unk594 = -1.0f;
            }
        } else {
            bp->unk594 += 2.0f * D_80025CF0.unk80;
            if (bp->unk594 >= 0.0f) {
                bp->unk594 = 1.0f;
            }
        }
    }
    D_80025BFC->pop();
}

void func_batl_0372C(void) {
    s32 i;
    Mtx4F m;
    BattlePlayer *bp;
    s32 y;
    s32 xr;
    s32 x;
    s32 pad;
    s32 x0;
    s32 x1;
    s32 y1;
    s32 y0;
    char buf[16];

    D_80025C44->unk14(0xFFF);
    D_80025C00->unk04(8);
    D_80025C00->unk08(1.0, 1.0);
    D_80025BFC->identity(&m);
    D_80025BFC->push(&m);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        D_80025BDC->unk04(bp->player->cam->chan, 5, &x0, &x1, &y0, &y1, 0);
        if (bp->weapon != NULL) {
            D_80025C44->unk14(D_batl_D0029C[bp->weapon->type]);
            if (D_batl_B00040.numPlayers >= 3) {
                if (i == 0 || i == 1) {
                    y = y1 - 34;
                } else {
                    y = y0 + 4;
                }
                if (i == 0 || i == 2) {
                    x = x1 - 36;
                } else {
                    x = x0 + 4;
                }
            } else {
                if (i == 0) {
                    y = y1 - 34;
                } else {
                    y = y0 + 4;
                }
                x = x1 - 36;
            }
            xr = x + 32;
            y0 += 8;
            D_80025C08->unk3C(1, 1, 1, 1);
            D_80025C44->unk5C(x, xr - 1, y, y + 31, 0.0f, 1.0f, 0.0f, 1.0f);
            if (D_batl_D00108[bp->weapon->type] >= 2) {
                D_80025C18->sprintf(buf, "%d", bp->ammo);
                D_80025C00->unk0C(200, 200, 200, 255);
                D_80025C00->unk24(xr - 8, y - 4, buf);
                D_80025C00->unk28();
            }
        }
    }
    D_80025BFC->pop();
}
void func_batl_03A54(void) {
    s32 i;
    Mtx4F m;
    BattlePlayer *bp;
    s32 j;
    s32 k;
    f32 a;
    s32 x;
    s32 pad;
    s32 y1;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 pad2;
    s32 pad3;

    D_80025C44->unk14(0xFFF);
    D_80025C08->unk3C(1, 1, 1, 1);
    D_80025BFC->identity(&m);
    D_80025BFC->push(&m);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        if (bp->numItems < D_batl_B00040.items.needed || bp->unk598 > 0.0f) {
            for (j = 0; j < 6; j++) {
                a = 0.5f;
                for (k = 0; k < bp->numItems; k++) {
                    if (j == bp->items[k]->color) {
                        a = 1.0f;
                    }
                }
                D_80025BDC->unk04(bp->player->cam->chan, 5, &x0, &x1, &y0, &y1, 0);
                D_80025C08->unk3C(a, a, a, a);
                D_80025C44->unk14(D_batl_D002C0[j]);
                if (D_batl_B00040.numPlayers >= 3 && (i == 1 || i == 3)) {
                    x = x1 - 25;
                } else {
                    x = x0 + 10;
                }
                y0 += j * 15;
                D_80025C44->unk5C(x, x + 15, y0 + 4, y0 + 19, 0.0f, 1.0f, 0.0f, 1.0f);
            }
        }
    }
    D_80025BFC->pop();
}
void func_batl_03D08(void) {
    s32 parent;
    s32 window;
    s32 panel;
    s32 out;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "battle");
    D_80025C64->unk08(parent, window);
    D_80025C7C->unk2C(window);
    D_batl_B0000C->unk10(window);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "adjust");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "needed", 2, 1.0f, 30.0f, &D_batl_B00040.items.needed, &out);
    D_80025C80->unk104(panel, "max pool", 2, 1.0f, 30.0f, &D_batl_B00040.items.maxPool, &out);
    D_80025C80->unk104(panel, "max field", 2, 1.0f, 30.0f, &D_batl_B00040.items.maxField, &out);
    D_80025C80->unk104(panel, "delay rate", 0x11, 0.0f, 20.0f, &D_batl_B00040.items.delayRate, &out);
    D_80025C80->unk104(panel, "color rate", 0x11, 0.0f, 20.0f, &D_batl_B00040.items.colorRate, &out);
    D_80025C80->unk104(panel, "dam factor", 0x11, 0.0f, 1.0f, &D_batl_B00040.damFactor, &out);
    D_80025C80->unk104(panel, "damage min", 0x11, 0.0f, 1.0f, &D_batl_B00040.damageMin, &out);
    D_80025C80->unk104(panel, "damage min", 0x11, 0.0f, 1.0f, &D_batl_B00040.damageMax, &out);
    D_80025C80->unk104(panel, "missile speed", 0x11, 0.0f, 100.0f, &D_batl_B00040.missileSpeed, &out);
}
void func_batl_04074(s32 arg0) {
    switch (arg0) {
    case 0:
        if (D_batl_D0031C != 0) {
            D_80025C78->unk08(&D_batl_B025B0[0], 0xA2, 0x7F37, D_80025C78->unk4C() * 0.9f, 0.5f);
            D_batl_D0031C = 0;
        }
        break;
    case 1:
        if (D_batl_D0031C != 0) {
            D_80025C78->unk08(&D_batl_B025B0[1], 0xA3, 0x7F37, D_80025C78->unk4C() * 0.9f, 0.5f);
            D_batl_D0031C = 0;
        }
        break;
    case 2:
        if (D_batl_D0031C != 0) {
            D_80025C78->unk08(&D_batl_B025B0[2], 0xA4, 0x7F37, D_80025C78->unk4C() * 0.9f, 0.5f);
            D_batl_D0031C = 0;
        }
        break;
    case 3:
        if (D_batl_D0031C != 0) {
            D_80025C78->unk08(&D_batl_B025B0[3], 0xA5, 0x7F37, D_80025C78->unk4C() * 0.9f, 0.5f);
            D_batl_D0031C = 0;
        }
        break;
    }
}

void func_batl_0425C(void) {
    f32 r;

    r = D_80025C2C->randF();
    if (D_batl_D00320 != 0) {
        switch ((s32)(r * 4.0f)) {
        case 0:
            D_80025C78->unk08(&D_batl_B025D0[0], 0xA1, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            break;
        case 1:
            D_80025C78->unk08(&D_batl_B025D0[1], 0xB2, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            break;
        case 2:
            D_80025C78->unk08(&D_batl_B025D0[2], 0xB3, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            break;
        case 3:
            D_80025C78->unk08(&D_batl_B025D0[3], 0xB4, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            break;
        }
        D_batl_D00320 = 0;
    }
}
void func_batl_04438(BattlePlayer *bp) {
    s32 i;

    bp->squashed = 0;
    bp->squashes = 0;
    bp->numItems = 0;
    bp->damage = 0.0f;
    bp->dealt = 0.0f;
    bp->unkAC = 0.0f;
    bp->health = 1.0f;
    bp->invuln = 0.75f;
    bp->unkB0 = bp->player->obj->unk670;
    bp->unkB4 = bp->player->obj->unk6C4;
    bp->unkB8 = bp->player->obj->unk618;
    bp->weapon = NULL;
    bp->ammo = 0;
    bp->unk98 = 0;
    bp->unk9C = 0;
    bp->flash = 0;
    bp->unk5B0 = 0;
    bp->unk5A8 = 0;
    bp->unk594 = 0.0f;
    bp->unk598 = 0.0f;
    bp->unk5A0 = 0.0f;
    bp->unk5A4 = 0.0f;
    bp->unk5AC = 0.0f;
    D_80025C78->unkCC(&bp->snd);
    D_80025C78->unkCC(&bp->snd2);
    for (i = 0; i < 30; i++) {
        bp->items[i] = NULL;
    }
    func_batl_04580(bp);
    bp->model = D_80025BEC->unk18(bp->player->dobj);
}

void func_batl_04580(BattlePlayer *bp) {
    s16 val;
    s32 i;

    bp->numAttrs = D_batl_B00014->unk0C(150, bp->attrIds, 8, 0x2E, 4, 4, -1000000.0f, 0);
    for (i = 0; i < bp->numAttrs; i++) {
        D_batl_B00014->unk04(bp->attrIds[i], 4, &val, 0);
        bp->attrVals[i] = val / 100.0f;
    }
    D_80025C78->unkCC(&bp->snd2);
}
void func_batl_04694(BattlePlayer *bp) {
    Mtx4F m;
    Camera *cam;
    Player *p;

    D_80025BEC->unk28(bp->player->dobj, 0, &m);
    p = bp->player;
    bp->speed = p->obj->unk6C4;
    if (bp->unk5A0 > 0.0f) {
        bp->unk5A0 -= D_80025CF0.unk80;
        if (bp->unk5A0 <= 0.0f) {
            bp->unk5A0 = 0.0f;
            cam = p->cam;
            cam->fogNear = 0.0f;
            cam->fogFar = 1.0f;
            cam->fogR = D_batl_B00040.fogR;
            cam->fogG = D_batl_B00040.fogG;
            cam->fogB = D_batl_B00040.fogB;
            cam->unk21C = 1;
            p = bp->player;
        }
    }
    if (bp->unk5B0 != 0 && bp->unk5AC > 0.0f) {
        bp->unk5AC -= D_80025CF0.unk80;
        cam = p->cam;
        if (bp->unk5AC <= 0.0f) {
            bp->unk5AC = 0.0f;
            bp->unk5B0 = 0;
            D_80025C7C->unk20(cam, 10, 0, 9, -cam->fovX, 0);
            p = bp->player;
        }
    }
    if (bp->unk5A8 != 0 && bp->unk5A4 > 0.0f) {
        bp->unk5A4 -= D_80025CF0.unk80;
        cam = p->cam;
        if (bp->unk5A4 <= 0.0f) {
            bp->unk5A4 = 0.0f;
            bp->unk5A8 = 0;
            D_80025C7C->unk20(cam, 10, 0, 9, cam->fovX * 0.4f, 0);
            p = bp->player;
        }
    }
    D_batl_B0000C->unk08(p);
    if (bp->invuln > 0.0f) {
        bp->invuln -= D_80025CF0.unk80;
    }
    if (bp->unkAC > 0.0f) {
        bp->unkAC -= D_80025CF0.unk80;
        if (bp->unkAC <= 0.0f) {
            D_batl_B00008->unk14(bp->player->anim, 9, 12, 0);
            D_80025C78->unk70(&bp->snd2);
        }
    }
    if (bp->weapon != NULL && bp->ammo > 0) {
        func_batl_049C8(bp);
    }
    if (bp->ammo <= 0) {
        bp->ammo = 0;
        if (bp->weapon != NULL) {
            func_batl_0733C(bp->weapon);
            bp->weapon = NULL;
        }
    }
    m.m[3][2] += 2.0f;
    D_80025BEC->unk24(bp->arrow, 0, &m);
    D_80025BEC->unk30(bp->arrow, 2);
}
void func_batl_049C8(BattlePlayer *bp) {
    s32 i;
    s32 v;
    Mtx4F m;

    D_80025BFC->identity(&m);
    switch (bp->weapon->type) {
    case 0:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            func_batl_0807C(bp);
            bp->ammo--;
        }
        break;
    case 1:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            func_batl_085F8(bp);
            bp->ammo--;
        }
        break;
    case 2:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            func_batl_08B70(bp);
            bp->ammo--;
        }
        break;
    case 4:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            D_batl_B00010->unk48(bp->player->obj);
            bp->ammo--;
        }
        break;
    case 5:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            D_batl_B00008->unk14(bp->player->anim, 9, 13, 0);
            bp->ammo--;
            bp->unkAC = 10.0f;
            D_80025BEC->unk28(bp->player->dobj, 0, &m);
            D_80025C78->unk70(&bp->snd2);
            D_80025C78->unkCC(&bp->snd2);
            D_80025C78->unk60(&bp->snd2, 0x9B, 0x4E20, D_80025C78->unk48());
        }
        break;
    case 6:
        if (D_80025BE8->unk18(bp->player->port, 0x10)) {
            v = D_80025C2C->randF() * 3.0f;
            if (v < 0) {
                v = 0;
            } else if (v >= 3) {
                v = 2;
            }
            switch (v) {
            case 0:
                for (i = 0; i < D_batl_B00040.numPlayers; i++) {
                    if (bp != &D_batl_B00040.players[i]) {
                        func_batl_04F18(&D_batl_B00040.players[i], 10.0f);
                    }
                }
                D_80025C78->unk70(&bp->snd);
                D_80025C78->unkCC(&bp->snd);
                D_80025C78->unk08(&bp->snd, 0xA0, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            case 1:
                for (i = 0; i < D_batl_B00040.numPlayers; i++) {
                    if (bp != &D_batl_B00040.players[i]) {
                        func_batl_05034(&D_batl_B00040.players[i], 10.0f);
                    }
                }
                D_80025C78->unk70(&bp->snd);
                D_80025C78->unkCC(&bp->snd);
                D_80025C78->unk08(&bp->snd, 0xDF, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            case 2:
                for (i = 0; i < D_batl_B00040.numPlayers; i++) {
                    if (bp != &D_batl_B00040.players[i]) {
                        func_batl_04F9C(&D_batl_B00040.players[i], 10.0f);
                    }
                }
                D_80025C78->unk70(&bp->snd);
                D_80025C78->unkCC(&bp->snd);
                D_80025C78->unk08(&bp->snd, 0x9F, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            }
            bp->ammo--;
        }
        break;
    }
}
void func_batl_04F18(BattlePlayer *bp, f32 time) {
    if (bp->unk5A0 >= 0.0f) {
        bp->unk5A0 = time;
        bp->player->cam->fogNear = 0.01f;
        bp->player->cam->fogFar = 1.0f;
        bp->player->cam->fogR = 1.0f;
        bp->player->cam->fogG = 1.0f;
        bp->player->cam->fogB = 1.0f;
        bp->player->cam->unk21C = 1;
    }
}

void func_batl_04F9C(BattlePlayer *bp, f32 time) {
    Camera *cam;

    cam = bp->player->cam;
    if (bp->unk5AC >= 0.0f) {
        bp->unk5AC = time;
        if (bp->unk5B0 == 0) {
            bp->unk5B0 = 1;
            D_80025C7C->unk20(cam, 10, 0, 9, -cam->fovX, 0);
        }
    }
}

void func_batl_05034(BattlePlayer *bp, f32 time) {
    Camera *cam;

    cam = bp->player->cam;
    if (bp->unk5A4 >= 0.0f) {
        bp->unk5A4 = time;
        if (bp->unk5A8 == 0) {
            bp->unk5A8 = 1;
            D_80025C7C->unk20(cam, 10, 0, 9, cam->fovX * 2.5f, 0);
        }
    }
}
void func_batl_050D4(BattlePlayer *bp) {
    f32 radius;
    Mtx4F m;
    s32 idx;
    s32 ok;
    s32 k;
    s32 i;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 n;
    BattleItem *item;
    BattleWeapon *w;

    D_batl_B0000C->unk0C(bp->player);
    D_80025BEC->unk20(bp->player->dobj, 7, &radius, 0);
    D_80025BEC->unk28(bp->player->dobj, 0, &m);
    idx = func_batl_06954((Vec3F *)m.m[3], radius);
    if (idx != -1) {
        ok = 1;
        for (k = 0; k < bp->numItems; k++) {
            if (D_batl_B00040.items.items[idx].color == bp->items[k]->color) {
                ok = 0;
            }
        }
        if (ok == 1) {
            item = &D_batl_B00040.items.items[idx];
            func_batl_06804(item);
            bp->items[bp->numItems] = item;
            bp->numItems++;
            if (bp->numItems >= D_batl_B00040.items.needed) {
                D_80025C78->unk70(&item->snd);
                D_80025C78->unkCC(&item->snd);
                D_80025C78->unk08(&item->snd, 0x97, 0x7FFF, D_80025C78->unk4C(), 0.5f);
            }
        } else {
            item = &D_batl_B00040.items.items[idx];
            func_batl_06804(item);
            func_batl_06784(item);
        }
    }
    idx = func_batl_078EC((Vec3F *)m.m[3], radius);
    if (idx != -1) {
        w = &D_batl_B00040.weapons.weapons[idx];
        func_batl_073BC(w, bp);
        if (bp->weapon == NULL) {
            bp->weapon = w;
            bp->ammo = D_batl_D00108[w->type];
            if (w->type == 3) {
                func_batl_05764(bp, NULL, D_batl_D00224[w->variant], 0);
                func_batl_07A68(w);
                bp->invuln = 0.0f;
                func_batl_0733C(w);
                bp->ammo = 0;
                bp->weapon = NULL;
            }
        } else {
            if (w->type == 3) {
                func_batl_05764(bp, NULL, D_batl_D00224[w->variant], 0);
                func_batl_07A68(w);
                bp->invuln = 0.0f;
            }
            func_batl_0733C(w);
        }
    }
    if (bp->numItems >= D_batl_B00040.items.needed && D_batl_B00040.winner == -1) {
        n = D_80025CF0.unk44 - 17;
        dx = m.m[3][0] - D_batl_D00128[n].x;
        dy = m.m[3][1] - D_batl_D00128[n].y;
        dz = m.m[3][2] - D_batl_D00128[n].z;
        if (D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz) < radius + 5.0f) {
            D_batl_B00040.state = 1;
            D_batl_B00040.winner = bp->player->port;
            for (i = 0; i < 4; i++) {
                D_80025CF0.losses[i]++;
            }
            D_80025CF0.losses[D_batl_B00040.winner]--;
            D_80025CF0.wins[D_batl_B00040.winner]++;
        }
    }
}
void func_batl_05538(void) {
    Player *p;
    s32 pad2;
    s32 i;
    s32 k;
    CarObj *obj;
    BattlePlayer *other;
    f32 d;
    f32 sum;
    f32 a;
    f32 b;
    f32 s1;
    f32 s2;

    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        p = D_batl_B00040.players[i].player;
        obj = p->obj;
        for (k = 0; k < obj->numContacts; k++) {
            switch (obj->contacts[k].type) {
            case 1:
            case 2:
                other = &D_batl_B00040.players[obj->contacts[k].car];
                s2 = other->speed;
                s1 = D_batl_B00040.players[i].speed;
                d = D_80025C2C->sqrtF(s1 * s1 + s2 * s2) * D_batl_B00040.damFactor;
                s1 = D_batl_B00040.players[i].speed;
                s2 = other->speed;
                sum = s1 + s2;
                if (sum > 0) {
                    a = s2 * d / sum;
                    b = s1 * d / sum;
                    if (D_batl_B00040.players[i].unkAC > 0.0f) {
                        b = 1.0f;
                    }
                    if (other->unkAC > 0.0f) {
                        a = 1.0f;
                    }
                    func_batl_05764(&D_batl_B00040.players[i], other, -a, 0);
                    func_batl_05764(other, &D_batl_B00040.players[i], -b, 0);
                }
                break;
            case 0:
                break;
            case 3:
                break;
            }
        }
    }
}
s32 func_batl_05764(BattlePlayer *bp, BattlePlayer *by, f32 amount, s32 arg3) {
    s32 result;

    result = 0;
    if (amount > 0.0f) {
        bp->health += amount;
        if (bp->health > 1.0f) {
            bp->health = 1.0f;
        }
    } else if (((by != NULL && by->unkAC > 0.0) || bp->invuln <= 0.0f) && bp->unkAC <= 0.0f &&
               bp->player->obj->unk111 == 0 && bp->player->obj->unk70C != 7 && bp->player->obj->unk70C != 5) {
        amount = -amount;
        if (amount < D_batl_B00040.damageMin) {
            amount = D_batl_B00040.damageMin;
        }
        if (D_batl_B00040.damageMax < amount) {
            amount = D_batl_B00040.damageMax;
        }
        if (D_80025CF0.unk70A0 == 1) {
            amount /= 2;
        } else if (D_80025CF0.unk70A0 == 2) {
            amount *= 2;
        } else if (D_80025CF0.unk70A0 == 3) {
            amount *= 3.0f;
        }
        if (by != NULL && by->unkAC > 0.0f && arg3 == 0) {
            amount = bp->health;
            result = 2;
        }
        if (amount > 0.0f) {
            bp->flash = amount * 12.0f;
        }
        bp->damage += amount;
        if (by != NULL) {
            by->dealt += amount;
        }
        if (result != 2) {
            result = 1;
            D_80025CE8->unk04(bp->player->port, 0.5f, 0.4f, 0.0f);
        }
        bp->health -= amount;
        if (bp->health < 0.0f) {
            bp->health = 0.0f;
        }
        if (bp->health <= 0.0f) {
            func_batl_05A1C(bp, by);
            result = -result;
        } else {
            bp->invuln = 0.75f;
        }
    } else {
        bp->invuln = 0.75f;
    }
    return result;
}

void func_batl_05A1C(BattlePlayer *bp, BattlePlayer *by) {
    CarObj *obj;
    Mtx4F m;

    bp->player->obj->unkF4 = 0;
    obj = bp->player->obj;
    obj->pos = bp->unkB8;
    obj->unkC = bp->unkB0;
    obj->unk10 = bp->unkB4;
    obj->unk14 = D_80025CF0.unk7C;
    D_80025BEC->unk28(bp->player->dobj, 0, &m);
    D_batl_B00010->unk3C(bp->player->obj, (Vec3F *)m.m[3], 0);
    func_batl_05ADC(bp, by);
}

void func_batl_05ADC(BattlePlayer *bp, BattlePlayer *by) {
    s32 n;
    s32 k;
    s32 j;

    if (!(bp->invuln > 0.0f)) {
        bp->unkAC = 0.0f;
        bp->flash = 0;
        bp->health = 1.0f;
        bp->invuln = 4.0f;
        D_80025CE8->unk04(bp->player->port, 1.0f, 0.7f, 0.0f);
        D_batl_B00008->unk14(bp->player->anim, 9, 12, 0);
        D_80025C78->unk70(&bp->snd2);
        bp->squashed++;
        if (by != NULL) {
            by->squashes++;
            func_batl_05D34(by);
        }
        n = (bp->numItems != 0) ? 1 : 0;
        for (k = 0; k < n; k++) {
            j = bp->numItems - k - 1;
            func_batl_06784(bp->items[j]);
            bp->items[j] = NULL;
        }
        bp->numItems -= n;
        if (bp->weapon != NULL) {
            bp->ammo = 0;
            func_batl_0733C(bp->weapon);
        }
    }
}
s32 func_batl_05C3C(BattlePlayer *bp, BattlePlayer *from) {
    s32 k;
    s32 found;
    s32 j;
    s32 color;

    k = 0;
    found = 1;
    while (k < from->numItems && found && from->unkAC <= 0.0f) {
        found = 0;
        color = from->items[k]->color;
        for (j = 0; j < bp->numItems; j++) {
            if (color == bp->items[j]->color) {
                found = 1;
            }
        }
        if (!found) {
            bp->items[bp->numItems] = from->items[k];
            bp->numItems++;
            from->numItems--;
            from->items[k] = from->items[from->numItems];
        }
        k++;
    }
    return !found;
}

void func_batl_05D34(BattlePlayer *bp) {
    s32 i;
    BattleItem *item;
    s32 c;
    s32 found;

    for (i = 0; i < 30 && D_batl_B00040.items.items[i].state != 0; i++) {
    }
    if (i < 30) {
        item = &D_batl_B00040.items.items[i];
        func_batl_0652C(item);
        func_batl_06804(item);
        for (c = 0; c < D_batl_B00040.items.needed; c++) {
            found = 0;
            for (i = 0; i < bp->numItems; i++) {
                if (c == bp->items[i]->color) {
                    found = 1;
                }
            }
            if (!found) {
                item->color = c;
                bp->items[bp->numItems] = item;
                bp->numItems++;
                return;
            }
        }
    }
}
void func_batl_05E68(s32 i) {
    BattlePlayer *bp;
    Camera *cam;
    Mtx4F r;
    Mtx4F m;
    f32 s;
    f32 len;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 pad;

    bp = &D_batl_B00040.players[i];
    D_80025BEC->unk28(bp->player->dobj, 0, &m);
    D_80025BFC->identity(&r);
    r.m[3][0] = m.m[3][0];
    r.m[3][1] = m.m[3][1];
    r.m[3][2] = m.m[3][2] + 2.0f;
    cam = *D_80025C7C->unk30;
    if (i == cam->chan) {
        s = 0.0f;
    } else {
        dx = r.m[3][0] - cam->mtx.m[3][0];
        dy = r.m[3][1] - cam->mtx.m[3][1];
        dz = r.m[3][2] - cam->mtx.m[3][2];
        s = D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz) / 10.0f;
        if (D_80025C2C->sqrtF(dx * dx + dy * dy) < 1.0f) { len = 1.0f;
        } else {
            len = D_80025C2C->sqrtF(dx * dx + dy * dy);
        }
        dy /= len;
        dx /= len;
        r.m[0][0] = -dy;
        r.m[1][1] = -dy;
        r.m[0][1] = dx;
        r.m[1][0] = -dx;
    }
    D_80025BFC->scale(&r, s, s, s);
    D_80025BEC->unk24(bp->arrow, 0, &r);
    if (bp->numItems < D_batl_B00040.items.needed || bp->unk598 > 0.0f) {
        D_80025BEC->unk30(bp->arrow, 2);
        bp->unk598 -= 2.0f * D_80025CF0.unk80;
        if (bp->unk598 <= 0.0f) {
            bp->unk598 = -1.0f;
        }
    } else {
        D_80025BEC->unk38(bp->arrow, 2);
        bp->unk598 += 2.0f * D_80025CF0.unk80;
        if (bp->unk598 >= 0.0f) {
            bp->unk598 = 1.0f;
        }
    }
}
void func_batl_06170(ItemSet *set) {
    s32 i;
    BattleItem *item;

    set->needed = 6;
    set->maxPool = 24;
    set->pool = 0;
    set->field = 0;
    set->delayRate = 10.0f;
    if (D_80025CF0.unk7084 == 0) {
        set->maxField = D_batl_B00040.numPlayers - 1;
    } else {
        set->maxField = D_batl_D00388[D_80025CF0.unk7084];
    }
    set->colorRate = D_batl_D003A8[D_80025CF0.unk7094];
    set->lastPos = 0;
    for (i = 0; i < 30; i++) {
        item = &set->items[i];
        item->color = i % set->needed;
        item->pos = 0;
        item->obj = D_80025BEC->unk3C();
        D_80025BEC->unk14(item->obj, D_batl_D00230[item->color]);
        D_80025BEC->unk1C(item->obj, 4, func_batl_06900, item, 0);
        func_batl_06784(item);
        item->timer = 0.5f;
        D_80025C78->unkCC(&item->snd);
    }
}

void func_batl_06344(void) {
    s32 i;
    BattleItem *item;
    s32 c;

    if (D_batl_B00040.numItemPos < D_batl_B00040.items.maxField) {
        D_batl_B00040.items.maxField = D_batl_B00040.numItemPos - 2;
        if (D_batl_B00040.items.maxField < 0) {
            D_batl_B00040.items.maxField = 0;
        }
    }
    for (i = 0; i < D_batl_B00040.items.maxPool; i++) {
        item = &D_batl_B00040.items.items[i];
        switch (item->state) {
        case 0:
            if (D_batl_B00040.items.field < D_batl_B00040.items.maxField) {
                if (item->timer > 0.0f) {
                    item->timer -= D_80025CF0.unk80;
                } else {
                    func_batl_0652C(item);
                }
            }
            break;
        case 1:
            if (item->timer > 0.0f) {
                item->timer -= D_80025CF0.unk80;
            } else {
                c = item->color + 1;
                if (c >= D_batl_B00040.items.needed) {
                    c = 0;
                }
                item->color = c;
                item->timer = D_batl_B00040.items.colorRate;
                D_80025BEC->unk14(item->obj, D_batl_D00230[c]);
            }
            break;
        case 2:
            break;
        }
    }
}

void func_batl_0652C(BattleItem *item) {
    s32 again;
    s32 pos;
    s32 k;
    s32 pad;
    Mtx4F m;

    again = 1;
    do {
        RAND_INDEX(pos, D_batl_B00040.numItemPos);
        if (pos != D_batl_B00040.items.lastPos) {
            again = 0;
            for (k = 0; k < D_batl_B00040.items.maxPool; k++) {
                if (D_batl_B00040.items.items[k].state == 1 && pos == D_batl_B00040.items.items[k].pos) {
                    again = 1;
                }
            }
        }
    } while (again);
    D_batl_B00040.items.pool--;
    D_batl_B00040.items.field++;
    item->pos = pos;
    RAND_INDEX(item->color, D_batl_B00040.items.needed);
    D_80025BEC->unk14(item->obj, D_batl_D00230[item->color]);
    item->timer = D_batl_B00040.items.colorRate;
    item->state = 1;
    D_80025BFC->identity(&m);
    m.m[3][0] = D_batl_B022B8[pos].x;
    m.m[3][1] = D_batl_B022B8[pos].y;
    m.m[3][2] = D_batl_B022B8[pos].z;
    D_80025BEC->unk24(item->obj, 0, &m);
    D_80025BEC->unk30(item->obj, 2);
    D_80025BEC->unk38(item->obj, 1);
}

void func_batl_06784(BattleItem *item) {
    item->pos = 0;
    item->timer = D_batl_B00040.items.delayRate;
    item->state = 0;
    D_batl_B00040.items.pool++;
    D_80025BEC->unk38(item->obj, 2);
    D_80025BEC->unk38(item->obj, 1);
}

void func_batl_06804(BattleItem *item) {
    Mtx4F m;

    D_batl_B00040.items.lastPos = item->pos;
    item->pos = 0;
    item->timer = D_batl_B00040.items.delayRate;
    item->state = 2;
    D_batl_B00040.items.field--;
    D_80025BEC->unk28(item->obj, 0, &m);
    D_80025C78->unk04(&item->snd, 0x84, 0x7FFA, D_80025C78->unk48(), 1.0f, 0.0f, &m);
    D_80025BEC->unk38(item->obj, 2);
    D_80025BEC->unk38(item->obj, 1);
}

void func_batl_06900(BattleItem *item) {
    D_80025C08->unk3C(D_batl_D00000[item->color].x, D_batl_D00000[item->color].y, D_batl_D00000[item->color].z, 1.0f);
}

s32 func_batl_06954(Vec3F *pos, f32 radius) {
    s32 i;
    BattleItem *item;
    f32 r;
    s32 found;
    f32 dx;
    f32 dy;
    f32 dz;

    found = -1;
    for (i = 0; i < D_batl_B00040.items.maxPool; i++) {
        item = &D_batl_B00040.items.items[i];
        if (item->state == 1) {
            D_80025BEC->unk20(item->obj, 7, &r, 0);
            dx = pos->x - D_batl_B022B8[item->pos].x;
            dy = pos->y - D_batl_B022B8[item->pos].y;
            dz = pos->z - D_batl_B022B8[item->pos].z;
            if (D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz) < (radius + r) / 2) {
                found = i;
            }
        }
    }
    return found;
}
void func_batl_06AD0(WeaponSet *set) {
    s32 i;
    BattleWeapon *w;

    set->maxPool = 16;
    set->pool = 0;
    set->field = 0;
    set->delayRate = 10.0f;
    if ((D_80025CF0.unk7088 == 6 && D_80025CF0.unk708C == 3) || D_80025CF0.unk7088 == 8) {
        set->maxField = 0;
    } else {
        set->maxField = 12;
    }
    set->rate = 10.0f;
    set->lastPos = 0;
    for (i = 0; i < 20; i++) {
        w = &set->weapons[i];
        w->type = i % 7;
        w->variant = 0;
        w->pos = 0;
        w->obj = D_80025BEC->unk3C();
        D_80025BEC->unk14(w->obj, D_batl_D00254[w->type]);
        func_batl_0733C(w);
        D_80025C78->unkCC(&w->snd);
        D_80025C78->unkCC(&w->snd2);
        w->timer = 0.5f;
    }
}

void func_batl_06C84(void) {
    s32 i;
    BattleWeapon *w;

    if (D_batl_B00040.numWeaponPos - 2 < D_batl_B00040.weapons.maxField) {
        D_batl_B00040.weapons.maxField = D_batl_B00040.numWeaponPos - 2;
        if (D_batl_B00040.weapons.maxField < 0) {
            D_batl_B00040.weapons.maxField = 0;
        }
    }
    for (i = 0; i < D_batl_B00040.weapons.maxPool; i++) {
        w = &D_batl_B00040.weapons.weapons[i];
        switch (w->state) {
        case 0:
            if (D_batl_B00040.weapons.field < D_batl_B00040.weapons.maxField) {
                if (w->timer > 0.0f) {
                    w->timer -= D_80025CF0.unk80;
                } else {
                    func_batl_06E98(w);
                }
            }
            break;
        case 1:
            if (w->timer > 0.0f) {
                w->timer -= D_80025CF0.unk80;
            } else {
                w->timer = D_batl_B00040.weapons.rate;
                if (w->type == 3 && D_80025CF0.unk708C == 0) {
                    if (w->variant != 0) {
                        w->variant = 0;
                    } else {
                        w->variant = 2;
                    }
                    D_80025BEC->unk14(w->obj, D_batl_D002D8[w->variant]);
                    func_batl_07254(w);
                }
            }
            break;
        case 2:
            break;
        }
    }
}

void func_batl_06E98(BattleWeapon *w) {
    s32 pos;
    s32 k;
    s32 again;
    s32 n;
    s32 pad;

    again = 1;
    do {
        RAND_INDEX(pos, D_batl_B00040.numWeaponPos);
        if (pos != D_batl_B00040.weapons.lastPos) {
            again = 0;
            for (k = 0; k < D_batl_B00040.weapons.maxPool; k++) {
                if (D_batl_B00040.weapons.weapons[k].state == 1 && pos == D_batl_B00040.weapons.weapons[k].pos) {
                    again = 1;
                }
            }
        }
    } while (again);
    again = 0;
    for (k = 0; k < D_batl_B00040.weapons.maxPool; k++) {
        if (D_batl_B00040.weapons.weapons[k].state == 1 && D_batl_B00040.weapons.weapons[k].type == 6) {
            again = 1;
        }
    }
    n = again ? 6 : 7;
    D_batl_B00040.weapons.pool--;
    D_batl_B00040.weapons.field++;
    w->pos = pos;
    RAND_INDEX(w->type, n);
    while (w->type == 3 && D_80025CF0.unk708C == 3) {
        RAND_INDEX(w->type, n);
    }
    if (w->type != 3) {
        switch (D_80025CF0.unk7088) {
        case 0:
            break;
        case 1:
            w->type = 0;
            break;
        case 2:
            w->type = 1;
            break;
        case 3:
            w->type = 2;
            break;
        case 4:
            w->type = 4;
            break;
        case 5:
            w->type = 6;
            break;
        case 6:
            w->type = 3;
            break;
        case 7:
            w->type = 5;
            break;
        }
    }
    if (D_80025CF0.unk708C == 2) {
        w->variant = 2;
    } else {
        w->variant = 0;
    }
    if (w->type == 3) {
        D_80025BEC->unk14(w->obj, D_batl_D002D8[w->variant]);
    } else {
        D_80025BEC->unk14(w->obj, D_batl_D00254[w->type]);
    }
    w->timer = D_batl_B00040.weapons.rate;
    w->state = 1;
    D_80025C78->unkCC(&w->snd);
    D_80025C78->unkCC(&w->snd2);
    func_batl_07254(w);
}

void func_batl_07254(BattleWeapon *w) {
    Mtx4F m;

    D_80025BFC->identity(&m);
    m.m[3][0] = D_batl_B02420[w->pos].x;
    m.m[3][1] = D_batl_B02420[w->pos].y;
    m.m[3][2] = D_batl_B02420[w->pos].z;
    D_80025BEC->unk24(w->obj, 0, &m);
    D_80025BEC->unk30(w->obj, 2);
    D_80025BEC->unk38(w->obj, 1);
}

void func_batl_0733C(BattleWeapon *w) {
    w->pos = 0;
    w->timer = D_batl_B00040.weapons.delayRate;
    w->state = 0;
    D_batl_B00040.weapons.pool++;
    D_80025BEC->unk38(w->obj, 2);
    D_80025BEC->unk38(w->obj, 1);
}

void func_batl_073BC(BattleWeapon *w, BattlePlayer *bp) {
    Mtx4F m;
    s32 pad1;
    s32 pad2;

    D_batl_B00040.weapons.lastPos = w->pos;
    w->pos = 0;
    w->timer = D_batl_B00040.weapons.delayRate;
    w->state = 2;
    D_batl_B00040.weapons.field--;
    D_80025BEC->unk28(w->obj, 0, &m);
    D_80025C78->unk70(&w->snd);
    D_80025C78->unkCC(&w->snd);
    if (w->type != 5) {
        D_80025C78->unk04(&w->snd, 0x4D, 0x7FF5, D_80025C78->unk48() * 0.8f, 1.0f, 0.0f, &m);
    } else {
        D_80025C78->unk04(&w->snd, 0x6A, 0x7FF5, D_80025C78->unk48() * 0.8f, 1.0f, 0.0f, &m);
    }
    if (w->type == 3) {
        D_80025C78->unk70(&w->snd2);
        D_80025C78->unkCC(&w->snd2);
        switch (w->variant) {
        case 0:
            switch ((s32)D_80025C2C->randF()) {
            case 0:
                D_80025C78->unk08(&w->snd2, 0x86, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            case 1:
                D_80025C78->unk08(&w->snd2, 0xAC, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            }
            break;
        case 1:
            break;
        case 2:
            switch ((s32)D_80025C2C->randF()) {
            case 0:
                D_80025C78->unk08(&w->snd2, 0xAD, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            case 1:
                D_80025C78->unk08(&w->snd2, 0xAE, 0x7FEB, D_80025C78->unk4C(), 0.5f);
                break;
            }
            break;
        }
    }
    func_batl_07740(w, bp);
    D_80025BEC->unk38(w->obj, 2);
    D_80025BEC->unk38(w->obj, 1);
}

void func_batl_07740(BattleWeapon *w, BattlePlayer *bp) {
    ModelData *md;
    PieceInfo *pi;
    f32 a;
    f32 len;
    f32 b;
    f32 x;
    f32 y;
    Vec3F v;
    Vec3F *vel;

    md = uvFtGetData('UVMD', D_80025BEC->unk18(w->obj));
    if (md != NULL && md->pieces != NULL) {
        pi = md->pieces;
        a = pi->unk8;
        b = pi->unk20;
        vel = &bp->player->obj->unk9D8;
        len = D_80025C04->length(vel);
        D_80025C04->scale(&v, vel, a);
        v.z += pi->unkC;
        D_80025CE8->unk04(bp->player->port, 0.5f, 0.3f, 0);
        D_80025CA8->unk0C(0, 3, b, 1, 0, 5, 3, 2, 0, 0);
        x = pi->unk10 + pi->unk14 * len;
        y = pi->unk18 + pi->unk1C * len;
        D_80025CA8->unk08(w->obj, pi->unk2C, &v, x, y, pi->unk30);
    }
}

s32 func_batl_078EC(Vec3F *pos, f32 radius) {
    s32 i;
    BattleWeapon *w;
    f32 r;
    s32 found;
    f32 dx;
    f32 dy;
    f32 dz;

    found = -1;
    for (i = 0; i < D_batl_B00040.weapons.maxPool; i++) {
        w = &D_batl_B00040.weapons.weapons[i];
        if (w->state == 1) {
            D_80025BEC->unk20(w->obj, 7, &r, 0);
            dx = pos->x - D_batl_B02420[w->pos].x;
            dy = pos->y - D_batl_B02420[w->pos].y;
            dz = pos->z - D_batl_B02420[w->pos].z;
            if (D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz) < (radius + r) / 2) {
                found = i;
            }
        }
    }
    return found;
}

void func_batl_07A68(BattleWeapon *w) {
    s32 pad1;
    s32 pad2;

    D_80025C78->unk70(&w->snd2);
    D_80025C78->unkCC(&w->snd2);
    switch (w->variant) {
    case 0:
        switch ((s32)D_80025C2C->randF()) {
        case 0:
            D_80025C78->unk08(&w->snd2, 0x86, 0x7FEB, D_80025C78->unk4C(), 0.5f);
            break;
        case 1:
            D_80025C78->unk08(&w->snd2, 0xAC, 0x7FEB, D_80025C78->unk4C(), 0.5f);
            break;
        }
        break;
    case 1:
        break;
    case 2:
        switch ((s32)D_80025C2C->randF()) {
        case 0:
            D_80025C78->unk08(&w->snd2, 0xAD, 0x7FEB, D_80025C78->unk4C(), 0.5f);
            break;
        case 1:
            D_80025C78->unk08(&w->snd2, 0xAE, 0x7FEB, D_80025C78->unk4C(), 0.5f);
            break;
        }
        break;
    }
}
void func_batl_07C58(Missile *missiles) {
    s32 i;
    Missile *m;
    Mtx4F mtx;

    D_80025BFC->identity(&mtx);
    for (i = 0; i < 20; i++) {
        m = &missiles[i];
        m->type = 0;
        m->target = NULL;
        m->owner = NULL;
        m->obj = D_80025BEC->unk3C();
        D_80025BEC->unk14(m->obj, D_batl_D00278[m->type]);
        D_80025BEC->unk1C(m->obj, 4, func_batl_090F0, m, 0);
        D_80025BEC->unk24(m->obj, 0, &mtx);
        func_batl_07E78(m);
        D_80025C78->unkCC(&m->snd);
        D_80025C78->unkCC(&m->snd2);
    }
}

void func_batl_07DC4(void) {
    s32 i;
    Missile *m;

    for (i = 0; i < 20; i++) {
        m = &D_batl_B00040.missiles[i];
        if (m->active == 1) {
            switch (m->type) {
            case 0:
                func_batl_081D8(m);
                break;
            case 1:
                func_batl_08858(m);
                break;
            case 2:
                func_batl_08DC8(m);
                break;
            }
        }
    }
}

void func_batl_07E78(Missile *m) {
    m->active = 0;
    D_80025BEC->unk38(m->obj, 2);
    D_80025BEC->unk38(m->obj, 1);
    if (m->fx >= 0) {
        D_80025C70->unk2C(m->fx);
        m->fx = -1;
    }
    D_80025C78->unkCC(&m->snd);
    D_80025C78->unkCC(&m->snd2);
}

void func_batl_07F30(Missile *m) {
    m->active = 1;
    D_80025BEC->unk14(m->obj, D_batl_D00278[m->type]);
    m->fx = -1;
    D_80025BEC->unk30(m->obj, 2);
    D_80025BEC->unk30(m->obj, 1);
    D_80025C78->unkCC(&m->snd);
    D_80025C78->unkCC(&m->snd2);
}

Missile *func_batl_07FF4(void) {
    s32 i;
    Missile *found;
    Missile *oldest;
    Missile *m;

    oldest = &D_batl_B00040.missiles[0];
    found = NULL;
    for (i = 0; found == NULL && i < 20; i++) {
        m = &D_batl_B00040.missiles[i];
        if (D_batl_B00040.missiles[i].active == 0) {
            found = m;
        } else if (m->life < oldest->life) {
            oldest = m;
        }
    }
    if (found == NULL) {
        found = oldest;
    }
    return found;
}

void func_batl_0807C(BattlePlayer *bp) {
    Missile *m;
    Mtx4F m1;
    Mtx4F m2;

    m = func_batl_07FF4();
    m->type = 0;
    m->target = NULL;
    m->life = 30.0f;
    m->owner = bp;
    func_batl_07F30(m);
    D_80025BEC->unk38(m->obj, 1);
    D_80025BFC->identity(&m1);
    D_80025BEC->unk28(bp->player->dobj, 0, &m2);
    D_80025BFC->translate(&m2, 0.0f, -2.0f, 0.0f);
    m1.m[3][0] = m2.m[3][0];
    m1.m[3][1] = m2.m[3][1];
    m1.m[3][2] = m2.m[3][2];
    D_80025BEC->unk24(m->obj, 0, &m1);
    m->pos = *(Vec3F *)m1.m[3];
    D_80025C78->unk08(&m->snd, 0x80, 0x7FF5, D_80025C78->unk48(), 1.0f);
}

void func_batl_081D8(Missile *m) {
    s32 pad;
    s32 r;
    Mtx4F mtx;
    s32 hit;
    BattlePlayer *bp;

    m->life -= D_80025CF0.unk80;
    if (m->life <= 0.0f) {
        D_80025BEC->unk28(m->obj, 0, &mtx);
        D_80025C78->unk04(&m->snd, 0x2C, 0x7FF5, D_80025C78->unk48() * 0.9f, 1.0f, 0.0f, &mtx);
        D_80025CD0->unk04((Vec3F *)mtx.m[3], 75.0f);
        func_batl_07E78(m);
        return;
    }
    hit = func_batl_09144(m, 27.0f);
    if (hit != -1) {
        bp = &D_batl_B00040.players[hit];
        D_80025C7C->unk20(bp->player->cam, 0x12, 3, 1.0f, 0);
        r = func_batl_05764(bp, m->owner, -0.35f, 1);
        D_80025CE8->unk04(bp->player->port, 0.5f, 0.3f, 0);
        bp->invuln = 0.0f;
        D_80025BEC->unk28(m->obj, 0, &mtx);
        D_80025C78->unk04(&m->snd, 0x41, 0x7FF5, D_80025C78->unk48() * 0.9f, 1.0f, 0.0f, &mtx);
        if (r < 0) {
            func_batl_09910(m);
        }
        D_80025CD0->unk04((Vec3F *)mtx.m[3], 75.0f);
        func_batl_08454(m, bp);
        func_batl_07E78(m);
    }
}

void func_batl_08454(Missile *m, BattlePlayer *bp) {
    ModelData *md;
    PieceInfo *pi;
    f32 a;
    f32 len;
    f32 b;
    f32 x;
    f32 y;
    Vec3F v;
    Vec3F *vel;

    md = uvFtGetData('UVMD', D_batl_D00278[m->type]);
    if (md != NULL && md->pieces != NULL) {
        pi = md->pieces;
        a = pi->unk8;
        b = pi->unk20;
        vel = &bp->player->obj->unk9D8;
        len = D_80025C04->length(vel);
        D_80025C04->scale(&v, vel, a);
        v.z += pi->unkC;
        D_80025CE8->unk04(bp->player->port, 0.5f, 0.5, 0);
        D_80025CA8->unk0C(0, 3, b, 1, 0, 5, 3, 2, 0, 0);
        x = pi->unk10 + pi->unk14 * len;
        y = pi->unk18 + pi->unk1C * len;
        D_80025CA8->unk08(m->obj, pi->unk2C, &v, x, y, pi->unk30);
    }
}

void func_batl_085F8(BattlePlayer *bp) {
    Missile *m;
    Mtx4F mtx;
    f32 r2;
    f32 r1;

    m = func_batl_07FF4();
    m->type = 1;
    m->target = NULL;
    m->life = 10.0f;
    m->owner = bp;
    m->unk24 = 0.0f;
    D_80025BEC->unk14(m->obj, 0x34);
    D_80025BEC->unk20(m->obj, 7, &r1, 0);
    D_80025BEC->unk20(bp->player->dobj, 7, &r2, 0);
    D_80025BEC->unk28(bp->player->dobj, 0, &mtx);
    D_80025BFC->translate(&mtx, 0, 1.0f, 1.0f);
    D_80025BEC->unk24(m->obj, 0, &mtx);
    m->pos = *(Vec3F *)mtx.m[3];
    func_batl_07F30(m);
    D_80025BEC->unk38(m->obj, 2);
    D_80025C78->unk04(&m->snd, 0x81, 0x7FF5, D_80025C78->unk48() * 0.8f, 1.0f, 0.0f, &mtx);
    m->fx = D_80025C70->unk08(6);
    if (m->fx >= 0) {
        D_80025C70->unk14(m->fx, 0x1010, mtx.m[3][0], mtx.m[3][1], mtx.m[3][2], 0x1003, 1.0f, 1.0f, 1.0f, 0x1026, 1, 0);
        D_80025C70->unk28(m->fx);
    }
}

void func_batl_08858(Missile *m) {
    Mtx4F mtx;
    s32 pad;
    s32 hit;
    s32 r;
    f32 dist;

    m->life -= D_80025CF0.unk80;
    if (m->life <= 0.0f) {
        func_batl_07E78(m);
        return;
    }
    func_batl_09410(m);
    func_batl_0969C(m, 7.5f);
    D_80025BEC->unk28(m->obj, 0, &mtx);
    m->pos = *(Vec3F *)mtx.m[3];
    dist = D_80025CF0.unk80 * D_batl_B00040.missileSpeed;
    D_80025BFC->translate(&mtx, 0.0f, dist, 0.0f);
    D_80025BEC->unk24(m->obj, 0, &mtx);
    D_80025BEC->unk38(m->owner->player->dobj, 1);
    hit = func_batl_09314(m, (Vec3F *)mtx.m[3], &m->pos);
    D_80025BEC->unk30(m->owner->player->dobj, 1);
    if (hit != 0) {
        if (hit > 0) {
            D_80025C7C->unk20(D_batl_B00040.players[hit - 1].player->cam, 0x12, 3, 1.0f, 0);
            r = func_batl_05764(&D_batl_B00040.players[hit - 1], m->owner, -0.35f, 1);
            D_80025CE8->unk04(D_batl_B00040.players[hit - 1].player->port, 0.5f, 0.3f, 0);
            D_batl_B00040.players[hit - 1].invuln = 0.0f;
        } else {
            r = 0;
        }
        D_80025BEC->unk28(m->obj, 0, &mtx);
        D_80025C78->unk04(&m->snd, 0x83, 0x7FF5, D_80025C78->unk48() * 0.9f, 1.0f, 0.0f, &mtx);
        if (r < 0) {
            func_batl_09910(m);
        }
        D_80025CD0->unk04(&m->pos, 75.0f);
        func_batl_07E78(m);
    }
    if (m->fx >= 0) {
        D_80025C70->unk10(m->fx, &mtx);
    }
}

void func_batl_08B70(BattlePlayer *bp) {
    Missile *m;
    Mtx4F mtx;
    f32 r2;
    f32 r1;

    m = func_batl_07FF4();
    m->type = 2;
    m->target = NULL;
    m->life = 10.0f;
    m->owner = bp;
    D_80025BEC->unk14(m->obj, 0x34);
    D_80025BEC->unk20(m->obj, 7, &r1, 0);
    D_80025BEC->unk20(bp->player->dobj, 7, &r2, 0);
    D_80025BEC->unk28(bp->player->dobj, 0, &mtx);
    D_80025BFC->translate(&mtx, 0, 1.0f, 1.0f);
    D_80025BEC->unk24(m->obj, 0, &mtx);
    m->pos = *(Vec3F *)mtx.m[3];
    func_batl_07F30(m);
    D_80025BEC->unk38(m->obj, 2);
    D_80025C78->unk04(&m->snd, 0x81, 0x7FF5, D_80025C78->unk48() * 0.8f, 1.0f, 0.0f, &mtx);
    m->fx = D_80025C70->unk08(6);
    if (m->fx >= 0) {
        D_80025C70->unk14(m->fx, 0x1010, mtx.m[3][0], mtx.m[3][1], mtx.m[3][2], 0x1003, 1.0f, 1.0f, 1.0f, 0x1026, 1, 0);
        D_80025C70->unk28(m->fx);
    }
}

void func_batl_08DC8(Missile *m) {
    s32 pad;
    s32 hit;
    s32 r;
    f32 dist;
    Mtx4F mtx;

    m->life -= D_80025CF0.unk80;
    if (m->life <= 0.0f) {
        func_batl_07E78(m);
        return;
    }
    D_80025BEC->unk28(m->obj, 0, &mtx);
    m->pos = *(Vec3F *)mtx.m[3];
    dist = D_80025CF0.unk80 * D_batl_B00040.missileSpeed;
    D_80025BFC->translate(&mtx, 0.0f, dist, 0.0f);
    D_80025BEC->unk24(m->obj, 0, &mtx);
    D_80025BEC->unk38(m->owner->player->dobj, 1);
    hit = func_batl_09314(m, (Vec3F *)mtx.m[3], &m->pos);
    D_80025BEC->unk30(m->owner->player->dobj, 1);
    if (hit != 0) {
        if (hit > 0) {
            r = func_batl_05C3C(m->owner, &D_batl_B00040.players[hit - 1]);
            D_80025CE8->unk04(D_batl_B00040.players[hit - 1].player->port, 0.5f, 0.3f, 0);
        } else {
            r = 0;
        }
        D_80025BEC->unk28(m->obj, 0, &mtx);
        D_80025C78->unk70(&m->snd);
        D_80025C78->unkCC(&m->snd);
        if (r == 1) {
            D_80025C78->unk08(&m->snd, 0xAA, 0x7FEB, D_80025C78->unk4C(), 0.5f);
        } else {
            D_80025C78->unk04(&m->snd, 0x83, 0x7FF5, D_80025C78->unk48() * 0.9f, 1.0f, 0.0f, &mtx);
        }
        D_80025CD0->unk04(&m->pos, 75.0f);
        func_batl_07E78(m);
    }
    if (m->fx >= 0) {
        D_80025C70->unk10(m->fx, &mtx);
    }
}

void func_batl_090F0(Missile *m) {
    D_80025C08->unk3C(D_batl_D000A8[m->type].x, D_batl_D000A8[m->type].y, D_batl_D000A8[m->type].z, 0.5f);
}

s32 func_batl_09144(Missile *m, f32 life) {
    s32 i;
    s32 found;
    BattlePlayer *bp;
    f32 r2;
    f32 r1;
    Mtx4F m2;
    Mtx4F m1;
    f32 dx;
    f32 dy;
    f32 dz;

    found = -1;
    D_80025BEC->unk20(m->obj, 7, &r1, 0);
    D_80025BEC->unk28(m->obj, 0, &m1);
    for (i = 0; i < D_batl_B00040.numPlayers; i++) {
        bp = &D_batl_B00040.players[i];
        if (bp != m->owner || m->life < life) {
            D_80025BEC->unk20(bp->player->dobj, 7, &r2, 0);
            D_80025BEC->unk28(bp->player->dobj, 0, &m2);
            dx = m1.m[3][0] - m2.m[3][0];
            dy = m1.m[3][1] - m2.m[3][1];
            dz = m1.m[3][2] - m2.m[3][2];
            if (D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz) < (r1 + r2) / 2) {
                found = i;
            }
        }
    }
    return found;
}

s32 func_batl_09314(Missile *m, Vec3F *p1, Vec3F *p0) {
    IsctHit hit;
    s32 result;
    s32 id;
    s32 i;
    s32 pad1;
    s32 pad2;

    result = 0;
    if (D_80025C6C->unk54(p0, p1, 0, 0xFF, m->obj, D_80025C84->unk2C->unk8, &hit) != 0) {
        result = -1;
        if (hit.kind == 2) {
            id = hit.unk0C & 0xFFFFFF;
            if (id == m->owner->player->dobj) {
                result = 0;
            } else {
                result = 0;
                for (i = 0; i < D_batl_B00040.numPlayers; i++) {
                    if (id == D_batl_B00040.players[i].player->dobj) {
                        result = i + 1;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

void func_batl_09410(Missile *m) {
    s32 i;
    BattlePlayer *bp;
    f32 best;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 angle;
    Mtx4F mt;
    Mtx4F mm;
    Vec3F d;

    D_80025BEC->unk28(m->obj, 0, &mm);
    if (m->target != NULL) {
        D_80025BEC->unk28(m->target->player->dobj, 0, &mt);
        D_80025C04->sub(&d, (Vec3F *)mt.m[3], (Vec3F *)mm.m[3]);
        angle = D_80025C04->scalarProj((Vec3F *)mm.m[1], &d);
        if (D_80025C80->unk34(angle) > 1.5707963f) {
            m->target = NULL;
        }
    }
    if (m->target == NULL) {
        best = 0.0f;
        for (i = 0; i < D_batl_B00040.numPlayers; i++) {
            bp = &D_batl_B00040.players[i];
            if (&D_batl_B00040.players[i] != m->owner) {
                D_80025BEC->unk28(bp->player->dobj, 0, &mt);
                D_80025C04->sub(&d, (Vec3F *)mt.m[3], (Vec3F *)mm.m[3]);
                angle = D_80025C04->scalarProj((Vec3F *)mm.m[1], &d);
                if (D_80025C80->unk34(angle) < 1.0f) {
                    dx = mm.m[3][0] - mt.m[3][0];
                    dy = mm.m[3][1] - mt.m[3][1];
                    dz = mm.m[3][2] - mt.m[3][2];
                    dist = D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz);
                    if (dist < best || m->target == NULL) {
                        m->target = &D_batl_B00040.players[i];
                        best = dist;
                    }
                }
            }
        }
    }
}

void func_batl_0969C(Missile *m, f32 rate) {
    Mtx4F mm;
    Mtx4F mt;
    Vec3F fwd;
    Vec3F d;
    Vec3F dir;
    f32 speed;

    if (m->target != NULL) {
        D_80025BEC->unk28(m->obj, 0, &mm);
        D_80025BEC->unk28(m->target->player->dobj, 0, &mt);
        mt.m[3][2] += 1.0f;
        D_80025C04->copy(&fwd, (Vec3F *)mm.m[1]);
        D_80025C04->normal(&fwd, &fwd);
        D_80025C04->sub(&d, (Vec3F *)mt.m[3], (Vec3F *)mm.m[3]);
        D_80025C04->normal(&d, &d);
        speed = rate * D_80025CF0.unk80;
        D_80025C04->scale(&d, &d, speed);
        D_80025C04->add(&dir, &fwd, &d);
        D_80025C04->normal(&dir, &dir);
        func_batl_09838(&mm, &dir);
        D_80025BEC->unk24(m->obj, 0, &mm);
    }
}

void func_batl_09838(Mtx4F *m, Vec3F *dir) {
    D_80025C04->copy((Vec3F *)m->m[1], dir);
    D_80025C04->cross((Vec3F *)m->m[0], dir, (Vec3F *)m->m[2]);
    D_80025C04->cross((Vec3F *)m->m[2], (Vec3F *)m->m[0], dir);
    D_80025C04->normal((Vec3F *)m->m[0], (Vec3F *)m->m[0]);
    D_80025C04->normal((Vec3F *)m->m[1], (Vec3F *)m->m[1]);
    D_80025C04->normal((Vec3F *)m->m[2], (Vec3F *)m->m[2]);
}

void func_batl_09910(Missile *m) {
    switch ((s32)(D_80025C2C->randF() * 3.0f)) {
    case 0:
        D_80025C78->unk08(&m->snd2, 0xAF, 0x7FEB, D_80025C78->unk4C(), 0.5f);
        break;
    case 1:
        D_80025C78->unk08(&m->snd2, 0xB0, 0x7FEB, D_80025C78->unk4C(), 0.5f);
        break;
    case 2:
        D_80025C78->unk08(&m->snd2, 0xB1, 0x7FEB, D_80025C78->unk4C(), 0.5f);
        break;
    }
}

s32 D_batl_D00388[8] = { 0, 1, 2, 3, 4, 5, 6, 0 };
f32 D_batl_D003A8[4] = { 2.0f, 10.0f, 1.0f, 0.1f };

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(BattleInterface *);
} D_batl_D003B8 = { 0x14, 0, func_batl_00000 };

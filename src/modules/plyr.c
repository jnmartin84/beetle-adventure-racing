// plyr.o: the player (plyr): creates a player's car, camera, sounds and AI driver, reads the
// controller each frame, detects stuck, upside-down and off-track cars, and draws the race HUD
// (lap, place, time, speed, gear, compass, wrong-way warning, minimap) and the debug overlays
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    u8 voice;
    u8 pad5[3];
} SoundHandle;

// a point of the track's centre line (tdata.o)
typedef struct {
    s16 seg;
    s16 idx;
} TrackId;

typedef struct {
    /* 0x00 */ TrackId id;
    /* 0x04 */ f32 dist;
    /* 0x08 */ f32 lat;
    /* 0x0C */ u16 frac;
} TrackPos; // size = 0x10

typedef struct {
    /* 0x00 */ Vec3F up;
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ Vec3F fwd;
    /* 0x24 */ Vec3F side;
    /* 0x30 */ f32 len;
    /* 0x34 */ f32 width;
} TrackPoint; // size = 0x38

// a car's engine sounds (caraudio.o)
typedef struct {
    /* 0x00 */ s16 sound0;
    /* 0x02 */ s16 sound1;
    /* 0x04 */ f32 pitch0Min;
    /* 0x08 */ f32 pitch0Max;
    /* 0x0C */ f32 pitch1Min;
    /* 0x10 */ f32 pitch1Max;
} EngineDef; // size = 0x14

typedef struct {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ EngineDef *def;
} CarSound;

// a HUD element's screen position, one per viewport
typedef struct {
    s16 x;
    s16 y;
} HudPos;

// a texture's sampling state: scroll offsets and wrap modes, fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
} TexMode;

// a UVTX texture header, fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ TexMode *mode;
    /* 0x0C */ u8 *data;
    /* 0x10 */ u8 pad10[0x1A - 0x10];
    /* 0x1A */ u16 size;
    /* 0x1C */ u16 width;
    /* 0x1E */ u16 height;
    /* 0x20 */ u8 pad20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 pad22[2];
    /* 0x24 */ u8 unk24;
} Texture;

// a wheel of the car
typedef struct {
    /* 0x000 */ u16 unk0;
    /* 0x002 */ u16 unk2;
    /* 0x004 */ u16 unk4;
    /* 0x006 */ u8 pad6[0x12C - 0x6];
    /* 0x12C */ u16 surface;
    /* 0x12E */ u8 pad12E[0x130 - 0x12E];
} Wheel; // size = 0x130

// a contact of the car's body with the ground or a wall
typedef struct {
    /* 0x00 */ s16 type;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ s32 unk4;
    /* 0x08 */ u8 pad8[0x20 - 0x8];
    /* 0x20 */ u16 unk20;
    /* 0x22 */ u8 pad22[0x28 - 0x22];
} Contact; // size = 0x28

typedef struct {
    /* 0x00 */ s32 type;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ Vec3F normal;
    /* 0x14 */ u8 pad14[4];
} Hit; // size = 0x18

typedef struct {
    /* 0x00 */ s32 wheel;
    /* 0x04 */ u8 pad4[0xC - 0x4];
    /* 0x0C */ f32 unkC;
} WheelHit; // size = 0x10

typedef struct {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8 pad14[0xA4 - 0x14];
    /* 0xA4 */ f32 unkA4;
} CarDef;

typedef struct {
    /* 0x00 */ u32 flags;
    /* 0x04 */ u8 pad4[0x1C - 0x4];
} CarPart; // size = 0x1C

// the car's physics object (motion.o), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x100];
    /* 0x100 */ TrackPos pos;
    /* 0x110 */ u8 pad110[0x11C - 0x110];
    /* 0x11C */ s16 gear;
    /* 0x11E */ u8 pad11E[2];
    /* 0x120 */ f32 rpm;
    /* 0x124 */ u8 pad124[0x128 - 0x124];
    /* 0x128 */ Wheel wheels[4];
    /* 0x5E8 */ Mtx4F mtx;
    /* 0x628 */ u8 pad628[0x66C - 0x628];
    /* 0x66C */ f32 unk66C;
    /* 0x670 */ u8 pad670[0x6A8 - 0x670];
    /* 0x6A8 */ f32 unk6A8;
    /* 0x6AC */ u8 pad6AC[0x6C4 - 0x6AC];
    /* 0x6C4 */ f32 speed;
    /* 0x6C8 */ f32 unk6C8;
    /* 0x6CC */ u8 pad6CC[0x708 - 0x6CC];
    /* 0x708 */ CarDef *def;
    /* 0x70C */ u16 state;
    /* 0x70E */ u8 pad70E[0x734 - 0x70E];
    /* 0x734 */ CarPart parts[4];
    /* 0x7A4 */ u8 pad7A4[0x8BC - 0x7A4];
    /* 0x8BC */ s32 unk8BC;
    /* 0x8C0 */ u8 pad8C0[0x8C4 - 0x8C0];
    /* 0x8C4 */ s32 unk8C4;
    /* 0x8C8 */ u8 pad8C8[0x8D0 - 0x8C8];
    /* 0x8D0 */ s32 unk8D0;
    /* 0x8D4 */ u8 pad8D4[0x910 - 0x8D4];
    /* 0x910 */ s32 unk910;
    /* 0x914 */ u8 pad914[0x918 - 0x914];
    /* 0x918 */ s32 unk918;
    /* 0x91C */ u8 pad91C[0x984 - 0x91C];
    /* 0x984 */ Vec3F unk984;
    /* 0x990 */ Vec3F unk990;
    /* 0x99C */ u8 pad99C[0x9D8 - 0x99C];
    /* 0x9D8 */ Vec3F unk9D8;
    /* 0x9E4 */ Vec3F unk9E4;
    /* 0x9F0 */ u8 pad9F0[0xA08 - 0x9F0];
    /* 0xA08 */ f32 unkA08;
    /* 0xA0C */ u8 padA0C[0xA3C - 0xA0C];
    /* 0xA3C */ s16 ncontacts;
    /* 0xA3E */ u8 padA3E[2];
    /* 0xA40 */ Contact contacts[26];
    /* 0xE50 */ s16 unkE50;
    /* 0xE52 */ s16 nhits;
    /* 0xE54 */ Hit hits[26];
    /* 0x10C4 */ u16 unk10C4;
    /* 0x10C6 */ u8 pad10C6[0x10E0 - 0x10C6];
    /* 0x10E0 */ u16 unk10E0;
    /* 0x10E2 */ u8 pad10E2[0x112E - 0x10E2];
    /* 0x112E */ u16 unk112E;
    /* 0x1130 */ u16 nwheelHits;
    /* 0x1132 */ u8 pad1132[2];
    /* 0x1134 */ WheelHit wheelHits[8];
} Car;

// the car's animation object (caranim.o), fields used here
typedef struct {
    /* 0x000 */ s32 unk0;
    /* 0x004 */ u8 pad4[0xC - 0x4];
    /* 0x00C */ s32 unkC;
    /* 0x010 */ u8 pad10[0x348 - 0x10];
    /* 0x348 */ f32 mapX;
    /* 0x34C */ f32 mapY;
    /* 0x350 */ u8 pad350[0x404 - 0x350];
    /* 0x404 */ s32 unk404;
    /* 0x408 */ s32 unk408;
    /* 0x40C */ s32 color;
    /* 0x410 */ s32 model;
} CarAnim;

// a camera (cam.o), fields used here
typedef struct {
    /* 0x000 */ s16 chan;
    /* 0x002 */ s16 player;
    /* 0x004 */ s16 x0;
    /* 0x006 */ s16 x1;
    /* 0x008 */ s16 y0;
    /* 0x00A */ s16 y1;
    /* 0x00C */ u8 padC[0x140 - 0xC];
    /* 0x140 */ s32 unk140;
} Camera;

// an AI driver (ai.o), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ f32 time;
} AiDriver;

typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ f32 dist;
} AiRank;

typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ AiRank *first;
} AiRanking;

// MAX comes from PR/gbi.h: ((a) > (b) ? (a) : (b))
#define DIST(a, b) (((a) < (b)) ? ((b) - (a)) : -((b) - (a)))

typedef struct {
    /* 0x00 */ Car *car;
    /* 0x04 */ CarAnim *anim;
    /* 0x08 */ CarSound *snd;
    /* 0x0C */ Camera *cam;
    /* 0x10 */ AiDriver *ai;
    /* 0x14 */ s32 port;
    /* 0x18 */ s32 dobj;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D; // disqualified
    /* 0x20 */ f32 unk20;
    /* 0x24 */ s32 gas;
    /* 0x28 */ s32 brake;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ f32 steer;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ u16 unk3C;
    /* 0x40 */ f32 unk40;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ f64 time;
    /* 0x58 */ s32 place;
    /* 0x5C */ s32 unk5C;
    /* 0x60 */ f32 unk60;
    /* 0x64 */ s32 unk64;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ s32 lap;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ f32 unk78;
    /* 0x7C */ f32 unk7C;
} Player; // size = 0x80

// a start position of the scene
typedef struct {
    Vec3F pos; // y is the distance along the track
    f32 heading;
} StartPos; // size = 0x10

// the scene description (scene.o), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ s8 unk8;
    /* 0x09 */ u8 pad9[0xC - 0x9];
    /* 0x0C */ s32 map;
    /* 0x10 */ u8 pad10[0x13 - 0x10];
    /* 0x13 */ u8 laps;
    /* 0x14 */ f32 lapDist[4];
    /* 0x24 */ StartPos *starts;
} Scene;

// a minimap description, per scene map
typedef struct {
    /* 0x00 */ s32 tex;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 x[2];
    /* 0x10 */ s32 y[2];
} MapDef; // size = 0x18

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ s32 a;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
    /* 0x18 */ s32 g;
    /* 0x1C */ s32 h;
    /* 0x20 */ s32 i;
} PortConfig; // size = 0x24

typedef struct {
    /* 0x0000 */ u8 pad0[0x24];
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ u8 pad28[0x2C - 0x28];
    /* 0x002C */ f32 unk2C;
    /* 0x0030 */ u8 pad30[0x80 - 0x30];
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ u8 pad84[0x86 - 0x84];
    /* 0x0086 */ s16 unk86;
    /* 0x0088 */ s16 unk88;
    /* 0x008A */ u8 pad8A[0x90 - 0x8A];
    /* 0x0090 */ s32 unk90;
    /* 0x0094 */ u8 pad94[0x96 - 0x94];
    /* 0x0096 */ u16 unk96;
    /* 0x0098 */ s32 unk98;
    /* 0x009C */ u8 pad9C[0xA4 - 0x9C];
    /* 0x00A4 */ s32 unkA4;
    /* 0x00A8 */ u8 padA8[0xB8 - 0xA8];
    /* 0x00B8 */ s32 unkB8;
    /* 0x00BC */ u8 padBC[0xE4 - 0xBC];
    /* 0x00E4 */ f32 unkE4;
    /* 0x00E8 */ u8 padE8[0xEC - 0xE8];
    /* 0x00EC */ f32 unkEC;
    /* 0x00F0 */ u8 padF0[0x174 - 0xF0];
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 pad178;
    /* 0x0179 */ u8 unk179;
    /* 0x017A */ u8 pad17A;
    /* 0x017B */ u8 unk17B;
    /* 0x017C */ u8 unk17C;
    /* 0x017D */ u8 pad17D[0x180 - 0x17D];
    /* 0x0180 */ s32 unk180;
    /* 0x0184 */ u8 pad184[0x18C - 0x184];
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x6E9C - 0x190];
    /* 0x6E9C */ s32 unk6E9C;
    /* 0x6EA0 */ u8 pad6EA0[0x6F6C - 0x6EA0];
    /* 0x6F6C */ s32 unk6F6C;
    /* 0x6F70 */ u8 pad6F70[0x6F74 - 0x6F70];
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6FA4 - 0x6F78];
    /* 0x6FA4 */ u8 unk6FA4;
    /* 0x6FA5 */ u8 pad6FA5[0x6FAB - 0x6FA5];
    /* 0x6FAB */ u8 unk6FAB;
    /* 0x6FAC */ u8 pad6FAC[0x6FC0 - 0x6FAC];
    /* 0x6FC0 */ PortConfig ports[4];
    /* 0x7050 */ s32 unk7050[4];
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
    void *unk00[0xC / 4];
    f32 (*stick)(s32 port, s32 axis);
    void *unk10;
    s32 (*buttons)(s32 port);
    s32 (*held)(s32 port, s32 mask);
    s32 (*released)(s32 port, s32 mask);
} ContInterface;

typedef struct {
    void *unk00[0x38 / 4];
    void (*unk38)(s32 id, s32 flags);
    s32 (*create)(void);
} DobjInterface;

typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*unk2C)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk30[(0x48 - 0x30) / 4];
    void (*transform)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unk4C[(0x58 - 0x4C) / 4];
    void (*ortho)(Mtx4F *m, f32 left, f32 right, f32 bottom, f32 top);
    void *unk5C[(0x70 - 0x5C) / 4];
    void (*pop)(void);
    void (*unk74)(Mtx4F *m);
    void *unk78;
    void (*push)(Mtx4F *m);
    void *unk80[(0xB0 - 0x80) / 4];
    void (*unkB0)(Mtx4F *m, Vec3F *dst, Vec3F *src);
} FmtxInterface;

typedef struct {
    void *unk00;
    void (*set)(s32 font);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*width)(char *s);
    s32 (*height)(void);
    void *unk20;
    void (*print)(s32 x, s32 y, char *s);
    void (*draw)(void);
} FontInterface;

typedef struct {
    void *unk00[0xC / 4];
    f32 (*length)(Vec3F *v);
    void *unk10[(0x18 - 0x10) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *dst, Vec3F *src);
} FvecInterface;

typedef struct {
    void *unk00[0x3C / 4];
    void (*color)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x58 - 0x40) / 4];
    void (*viewport)(s32 x0, s32 x1, s32 y0, s32 y1);
    void *unk5C[(0x84 - 0x5C) / 4];
    s32 (*height)(void);
    s32 (*width)(void);
} GmgrInterface;

typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
} StrgInterface;

typedef struct {
    void *unk00[0x1C / 4];
    void (*size)(s32 tex, s32 prop, ...);
    void *unk20;
    u8 *(*unk24)(void);
} TextInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*color)(f32 r, f32 g, f32 b, f32 a);
    void (*rect)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

typedef struct {
    void *unk00;
    void (*vertex)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*begin)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*end)(void);
} DgeoInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*set)(s32 flags);
    void (*clear)(s32 flags);
    void (*texture)(s32 tex);
    void *unk18[(0x50 - 0x18) / 4];
    void (*push)(void);
    void (*pop)(void);
    void *unk58;
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 s0, f32 s1, f32 t0, f32 t1);
} StatInterface;

typedef struct {
    void *unk00[0x48 / 4];
    void (*unk48)(s32 id, s32 prop, s32 value);
    void (*unk4C)(s32 id, s32 prop, ...);
    void (*unk50)(s32 id, s32 prop, Vec3F v);
    void *unk54;
    void (*get)(s32 id, s32 prop, Vec3F *out);
    void (*unk5C)(s32 id, s32 prop, Mtx4F *m);
    void *unk60[(0x70 - 0x60) / 4];
    void (*unk70)(s32 id, s32 enable);
    void *unk74[(0x90 - 0x74) / 4];
    void (*unk90)(s32 id, s32 dobj);
    void *unk94[(0xB0 - 0x94) / 4];
    void (*unkB0)(s32 id, Vec3F *normal, s32 a, s32 b);
    void *unkB4;
    void (*unkB8)(s32 id);
} DynInterface;

typedef struct {
    void *unk00[0x38 / 4];
    void (*unk38)(s32 id, s32 dobj);
    void *unk3C[(0xA4 - 0x3C) / 4];
    s32 (*unkA4)(s32 *surf, f32 *height, Vec3F *normal, s32 arg3, Vec3F *from, s32 surface);
} IsctInterface;

typedef struct {
    void *unk00;
    void (*play3D)(SoundHandle *h, s16 sound, s32 prio, f32 vol, f32 pitch, f32 pan, Mtx4F *m);
    s16 (*play)(SoundHandle *h, s16 sound, s32 prio, f32 vol, f32 pitch);
    void *unk0C[(0x48 - 0xC) / 4];
    f32 (*unk48)(void);
    f32 (*volume)(void);
    void *unk50[(0x60 - 0x50) / 4];
    s16 (*play2D)(SoundHandle *h, s16 sound, s32 prio, f32 vol);
    void *unk64[(0x70 - 0x64) / 4];
    void (*stop)(SoundHandle *h);
    void *unk74;
    void (*unk78)(SoundHandle *h, u8 value);
    void *unk7C[(0xCC - 0x7C) / 4];
    void (*init)(SoundHandle *h);
} SndmInterface;

typedef struct {
    void *unk00;
    Camera *(*create)(void);
    void *unk08[(0x20 - 0x8) / 4];
    void (*set)(Camera *cam, s32 prop, ...);
} CammInterface;

typedef struct {
    void *unk00[0x24 / 4];
    void (*angles)(f32 x, f32 y, f32 z, f32 *rho, f32 *theta, f32 *phi);
} MiscInterface;

typedef struct {
    void *unk00[0x2C / 4];
    Scene *cur;
} ScenInterface;

typedef struct {
    void *unk00[0x1C / 4];
    s32 (*held)(s32 port, s32 mask);
    void *unk20[(0x28 - 0x20) / 4];
    s32 (*pressed)(s32 port, s32 mask);
} RplyInterface;

typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(CarAnim *anim, Camera *cam);
    s32 (*unk1C)(s32 gas, s32 brake, s32 button, f32 steer);
    void (*unk20)(f32 *speed, f32 *angle);
    void *unk24[(0x30 - 0x24) / 4];
    AiDriver *(*create)(f32 speed, TrackPos *pos, CarAnim *anim);
    void (*update)(AiDriver *ai, f32 speed, TrackPos *pos);
    void *unk38;
    void *unk3C;
    s32 (*place)(AiDriver *ai);
    void *unk44;
    AiRanking *(*leader)(void);
    void *unk4C;
    void (*unk50)(s32 on);
} AimdInterface;

typedef struct {
    void *unk00[0x8 / 4];
    void (*advance)(TrackPos *pos, f32 dist, Vec3F *p);
    TrackId (*getPoint)(TrackPos *pos, Vec3F *p, Vec3F *up);
    void (*init)(TrackPos *pos);
    void *unk14[(0x34 - 0x14) / 4];
    TrackPoint *(*matrix)(TrackPos *pos, Mtx4F *m);
    void *unk38[(0x5C - 0x38) / 4];
    TrackPoint *(*point)(TrackId id);
    void *unk60[(0x6C - 0x60) / 4];
    void (*minimap)(Player *p, u8 *img, s32 w, s32 h);
} TdtaInterface;

typedef struct {
    void *unk00[0x20 / 4];
    s32 (*unk20)(s32 arg0);
} EnvmInterface;

typedef struct {
    void *unk00;
    CarSound *(*create)(EngineDef *def, s32 idx);
    void (*restart)(Player *p);
    void (*update)(Player *p);
    void *unk10[(0x34 - 0x10) / 4];
    void (*mute)(CarSound *snd, s32 idx);
    void *unk38[(0x50 - 0x38) / 4];
    u8 *state;
} CaudInterface;

typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Player *p);
    void (*unk0C)(Player *p, s32 port);
} EsndInterface;

typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(Player *p);
} BatlInterface;

// interface table of motion.o (motn)
typedef struct {
    void *unk00;
    Car *(*create)(Player *p, Mtx4F *m, u16 model, f32 dist);
    void *unk08;
    void (*unk0C)(Car *car, f32 arg1);
    void (*place)(Car *car, Vec3F *pos, f32 heading, f32 arg3);
    void *unk14[(0x1C - 0x14) / 4];
    void (*control)(Car *car, s32 gas, u32 brake, s32 arg3, f32 steer, s32 arg5, s32 arg6);
    void *unk20[(0x30 - 0x20) / 4];
    void (*unk30)(void);
    void (*unk34)(void);
    void *unk38;
    void (*reset)(Car *car, Vec3F *pos, s32 arg2);
    void (*unk40)(Car *car); // func_motn_14774 (debug panel): one parameter
    void *unk44[(0x54 - 0x44) / 4];
    s32 (*unk54)(Car *car);
} MotnInterface;

typedef struct {
    u8 pad0[0x15];
    u8 unk15;
    u8 pad16[0x18 - 0x16];
    char *unk18;
} Surface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00;
    CarAnim *(*create)(Player *p, s32 dobj, Camera *cam);
    void (*unk08)(CarAnim *anim);
    void *unk0C;
    void (*update)(CarAnim *anim);
    void (*set)(CarAnim *anim, s32 prop, ...);
    void *unk18;
    void (*unk1C)(CarAnim *anim, s32 brake);
    void (*unk20)(CarAnim *anim, s32 arg1);
    void (*unk24)(s32 arg0);
    void (*unk28)(CarAnim *anim);
    Surface *(*surface)(s32 wheel);
    void (*colors)(s32 color, u8 *r, u8 *g, u8 *b);
    void *unk34[(0x40 - 0x34) / 4];
    s32 (*list)(CarAnim **out);
    s32 (*unk44)(void);
} CaraInterface;

// interface table of results.o (resu)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32 arg0);
} ResuInterface;

// this module's interface table
typedef struct {
    void (*unload)(void);
    Player *(*create)(s32 port);
    void (*update)(Player *p);
    void (*unk0C)(Player *p);
    void (*unk10)(s32 win);
    void (*unk14)(void);
    Player *(*get)(s32 i);
    s32 (*find)(s32 dobj);
    void (*unk20)(Player *p);
    s32 *noHud;
    f32 *speedScale;
} PlyrInterface;

extern ChanInterface *D_80025BDC;  // uvchannel_rom.o
extern CbckInterface *D_80025BE0;  // uvcback_rom.o
extern ContInterface *D_80025BE8;  // uvcont_rom.o
extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FontInterface *D_80025C00;  // uvfont_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern StrgInterface *D_80025C18;  // uvstring_rom.o
extern TextInterface *D_80025C20;  // uvtexture_rom.o
extern GeomInterface *D_80025C34;  // uvgeom_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern DynInterface *D_80025C54;   // uvdyn_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern SndmInterface *D_80025C78;  // snd.o
extern CammInterface *D_80025C7C;  // cam.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern RplyInterface *D_80025C90;  // replay.o
extern AimdInterface *D_80025CAC;  // ai.o
extern TdtaInterface *D_80025CB0;  // tdata.o
extern EnvmInterface *D_80025CB8;  // env.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern EsndInterface *D_80025CC8;  // envsnd.o
extern BatlInterface *D_80025CD8;  // battle.o
extern GameState D_80025CF0;


void func_plyr_00000(PlyrInterface *iface);
void func_plyr_00590(void);
Player *func_plyr_00678(s32 port);
void func_plyr_00C3C(Player *p);
void func_plyr_01484(Player *p);
void func_plyr_01DC4(Player *p);
void func_plyr_02220(s32 win);
void func_plyr_02268(void);
Player *func_plyr_022CC(s32 i);
s32 func_plyr_022E0(s32 dobj);
void func_plyr_02338(void);
void func_plyr_02340(void);
void func_plyr_02B90(Player *p, s32 i);
void func_plyr_02F14(Player *p, s32 i);
void func_plyr_0397C(Player *p);
void func_plyr_03B40(Player *p);
void func_plyr_04088(Player *p, s32 i);
void func_plyr_044F8(Mtx4F *m);
void func_plyr_047C8(s32 x, s32 y, f32 angle);
void func_plyr_04CE0(s32 i, s32 x, s32 y);
void func_plyr_050AC(void);
void func_plyr_05624(s32 i);
void func_plyr_05688(s32 i);
void func_plyr_05C1C(s32 i);
void func_plyr_06604(Player *p);

typedef struct {
    char *s[3];
} Msgs;
typedef struct {
    char s[12];
} TimeFmt;
typedef struct {
    char s[13];
} TimeFmt13;
typedef struct {
    u8 s[3];
} Flags3;
typedef struct {
    s32 s[4];
} Ids4;

// .rodata: timer names, messages and formats, in ROM order
const char D_plyr_R00000[] = "CARANIM";
const char D_plyr_R00008[] = "CARAUDIO";
const char D_plyr_R00014[] = "COLLPOST";
const char D_plyr_R00020[] = "MAPDRAW";
const char D_plyr_R00028[] = "Disqualified";
const char D_plyr_R00038[] = "Disqualifiziert";
const char D_plyr_R00048[] = "Disqualifi) !"; // the font draws ')' as an accented e
const TimeFmt D_plyr_R00058 = { "%2d:%2d.%2d" };
const char D_plyr_R00064[] = "%d";
const char D_plyr_R00068[] = "%d";
const char D_plyr_R0006C[] = "%d";
const char D_plyr_R00070[] = "/%d";
const char D_plyr_R00074[] = "/%d";
const char D_plyr_R00078[] = "%c";
const char D_plyr_R0007C[] = "%d";
const TimeFmt13 D_plyr_R00080 = { "-%2d:%2d.%2d" };
const char D_plyr_R00090[] = "POS %6.1f %6.1f %6.1f";
const char D_plyr_R000A8[] = "%6.1f MPH %6.1f KPS";
const char D_plyr_R000BC[] = "%6.1f RPM";
const char D_plyr_R000C8[] = "GEAR %c   OFFTR %3.2f ";
const char D_plyr_R000E0[] = "HDOT %3.1f DEG";
const char D_plyr_R000F0[] = "TRACKPOS %6.1f M";
const char D_plyr_R00104[] = "FINISH";

// .data, in ROM order (the module descriptor last)
s32 D_plyr_D00000[2] = { 0, 0 };
s32 D_plyr_D00008[3] = { 0x2F, 0x57A, 0x579 };
s32 D_plyr_D00014[3] = { 0x2B, 0x578, 0x577 };
s32 D_plyr_D00020[3] = { 0x2C, 0x5AD, 0x5AD };
s32 D_plyr_D0002C[2] = { 0x46, 0x47 };
MapDef D_plyr_D00034[6] = {
    { 0x547, 0.029951809f, { 0xDD, 0x1A }, { 0x29, 0x57 } },
    { 0x33, 0.0322574601f, { 0xBA, 0xF }, { 0x1D, 0x58 } },
    { 0x548, 0.0347383358f, { 0xB9, 0x14 }, { 0x26, 0x5A } },
    { 0x34, 0.0300763287f, { 0xD8, 0x1A }, { 0x29, 0x54 } },
    { 0x32, 0.0334931016f, { 0xD5, 0x1A }, { 0x29, 0x60 } },
    { 0x549, 0.0529829673f, { 0xBB, 0x14 }, { 0x29, 0x56 } },
};
s32 D_plyr_D000C4[2] = { 0x38, 0x39 };
s32 D_plyr_D000CC = 0;
f32 D_plyr_D000D0 = 6.0f;
u8 D_plyr_D000D4[16] = { 0xE6, 0xE6, 0xE6, 0xE6, 0xE7, 0xE7, 0xE7, 0xE8, 0xE8, 0xE8, 0xE9, 0x99, 0xE6, 0x15, 0, 0 };
u8 D_plyr_D000E4 = 1;
u8 D_plyr_D000E8 = 1;
u8 D_plyr_D000EC = 1;
u8 D_plyr_D000F0 = 1;
u8 D_plyr_D000F4 = 1;
u8 D_plyr_D000F8 = 1;
u8 D_plyr_D000FC = 1;
u8 D_plyr_D00100 = 1;
EngineDef D_plyr_D00104[14] = {
    { 0x63, 0x62, 0.5f, 1.0f, 0.3f, 1.0f },
    { 0x63, 0x62, 0.5f, 1.0f, 0.3f, 1.0f },
    { 0x4, 0x5, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x69, 0x68, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x63, 0x62, 0.5f, 1.0f, 0.3f, 1.0f },
    { 0x4, 0x5, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x69, 0x68, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x63, 0x62, 0.5f, 1.0f, 0.3f, 1.0f },
    { 0x4, 0x5, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x69, 0x68, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x61, 0x60, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x63, 0x62, 0.5f, 1.0f, 0.3f, 1.0f },
    { 0x69, 0x68, 0.5f, 1.85f, 0.3f, 1.5f },
    { 0x61, 0x60, 0.5f, 1.85f, 0.3f, 1.5f },
};
Msgs D_plyr_D0021C = { (char *) D_plyr_R00028, (char *) D_plyr_R00038, (char *) D_plyr_R00048 };
s32 D_plyr_D00228 = 1;
char D_plyr_D0022C[] = "RN123456789";
Flags3 D_plyr_D00238 = { 0, 0, 0 };
Vec3F D_plyr_D0023C = { 0.0f, -29.0f, 0.0f };
char D_plyr_D00248[] = "RN123456789";
Ids4 D_plyr_D00254 = { 0, 1, 2, 3 };
s32 D_plyr_D00264[4] = { 0x96, 0x5A, 0x96, 0x5A };
s32 D_plyr_D00274[4] = { 0x3A, 0x3A, 0x1E, 0x1E };
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(PlyrInterface *);
    s32 unk8;
} D_plyr_D00284 = { 0x2C, 0, func_plyr_00000, 0 };

// .bss, in ROM order
static s32 D_plyr_B00000;
static s32 D_plyr_B00004;
static f32 D_plyr_B00008;
static HudPos D_plyr_B00010[2];
static HudPos D_plyr_B00018[2];
static HudPos D_plyr_B00020[2];
static HudPos D_plyr_B00028[2];
static HudPos D_plyr_B00030[2];
static HudPos D_plyr_B00038[2];
static HudPos D_plyr_B00040[2];
static u8 *D_plyr_B00048;
static MotnInterface *D_plyr_B0004C;
static CaraInterface *D_plyr_B00050;
static ResuInterface *D_plyr_B00054;
static Player *D_plyr_B00058[4];
static s32 D_plyr_B00068;
static s32 D_plyr_B0006C;
static s32 D_plyr_B00070;
static s32 D_plyr_B00074;
static SoundHandle D_plyr_B00078[4];
static SoundHandle D_plyr_B00098;
static SoundHandle D_plyr_B000A0;
static SoundHandle D_plyr_B000A8;
static SoundHandle D_plyr_B000B0;
static SoundHandle D_plyr_B000B8;
static SoundHandle D_plyr_B000C0;
static SoundHandle D_plyr_B000C8;
static SoundHandle D_plyr_B000D0;

void func_plyr_00000(PlyrInterface *iface) {
    Texture *tex;
    s32 map;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_plyr_00590;
    iface->create = func_plyr_00678;
    iface->update = func_plyr_01484;
    iface->unk0C = func_plyr_01DC4;
    iface->unk10 = func_plyr_02220;
    iface->unk14 = func_plyr_02268;
    iface->get = func_plyr_022CC;
    iface->find = func_plyr_022E0;
    iface->unk20 = func_plyr_06604;
    iface->noHud = &D_plyr_B00004;
    iface->speedScale = &D_plyr_B00008;
// IDO's assembler breaks scheduling ties by source line: the speed scale's constant load issues
// among the table stores only when its statement carries a line no later than the fifth store's.
// The first #line gives it the line of `iface->unload = func_plyr_00590;` and the second
// restores the physical numbering; both numbers move when lines are added above them.
#line 823
    D_plyr_B00008 = 0.83f;
#line 841
    D_plyr_B0004C = uvModuleGet('motn');
    D_plyr_B00050 = uvModuleGet('cara');
    D_plyr_B00054 = uvModuleGet('resu');
    D_plyr_B00068 = uvTimerAlloc((s32) D_plyr_R00000);
    D_plyr_B00070 = uvTimerAlloc((s32) D_plyr_R00008);
    D_plyr_B0006C = uvTimerAlloc((s32) D_plyr_R00014);
    D_plyr_B00074 = uvTimerAlloc((s32) D_plyr_R00020);
    if ((D_80025CF0.unk6F74 == 2 || D_80025CF0.unk6FA4 != 0) && D_80025CF0.unk24 == 1) {
        uvFtAcquire(TAG_UVTX, 0x2E);
    }
    if (D_80025CF0.unk24 == 1) {
        tex = uvFtAcquire(TAG_UVTX, D_plyr_D000C4[0]);
        uvFtAcquire(TAG_UVTX, D_plyr_D000C4[1]);
        uvFtAcquire(TAG_UVTX, 0x36);
        D_plyr_B00048 = _uvMemAllocAlign8(tex->size);
        uvMemSet(D_plyr_B00048, 0, tex->size);
    }
    map = D_80025C84->cur->map;
    if (map >= 0) {
        uvFtAcquire(TAG_UVTX, D_plyr_D00034[map].tex);
        uvFtAcquire(TAG_UVTX, 0x54D);
    }
    uvFtAcquire(TAG_UVTX, 0x37);
    uvFtAcquire(TAG_UVTX, D_plyr_D00014[D_80025CF0.unk174]);
    uvFtAcquire(TAG_UVTX, D_plyr_D00020[D_80025CF0.unk174]);
    uvFtAcquire(TAG_UVTX, 0x2D);
    uvFtAcquire(TAG_UVTX, D_plyr_D00008[D_80025CF0.unk174]);
    uvFtAcquire(TAG_UVFT, 3);
    uvFtAcquire(TAG_UVFT, 7);
    uvFtAcquire(TAG_UVFT, 8);
    uvFtAcquire(TAG_UVTX, 0x49);
    for (i = 0; i < 2; i++) {
        uvFtAcquire(TAG_UVTX, D_plyr_D0002C[i]);
    }
    switch (D_80025CF0.unk24) {
        case 1:
            D_plyr_B00010[0].x = 0xEB; D_plyr_B00010[0].y = 0x24;
            D_plyr_B00018[0].x = 0x19; D_plyr_B00018[0].y = 0xBC;
            D_plyr_B00020[0].x = 0x1A; D_plyr_B00020[0].y = 0x14;
            D_plyr_B00028[0].x = 0xE8; D_plyr_B00028[0].y = 0x13;
            D_plyr_B00030[0].x = 0xEC; D_plyr_B00030[0].y = 0xAD;
            D_plyr_B00038[0].x = 0xD0; D_plyr_B00038[0].y = 0xC7;
            D_plyr_B00040[0].x = 0x7F; D_plyr_B00040[0].y = 0x16;
            break;
        case 2:
            D_plyr_B00010[0].x = 0xEB; D_plyr_B00010[0].y = 0x85;
            D_plyr_B00018[0].x = 0x18; D_plyr_B00018[0].y = 0xBD;
            D_plyr_B00020[0].x = 0; D_plyr_B00020[0].y = 0;
            D_plyr_B00028[0].x = 0xEC; D_plyr_B00028[0].y = 0x79;
            D_plyr_B00030[0].x = 0xEE; D_plyr_B00030[0].y = 0xB0;
            D_plyr_B00038[0].x = 0xD1; D_plyr_B00038[0].y = 0xC9;
            D_plyr_B00040[0].x = 0x7F; D_plyr_B00040[0].y = 0x7C;
            D_plyr_B00010[1].x = 0xEB; D_plyr_B00010[1].y = 0x1E;
            D_plyr_B00018[1].x = 0x18; D_plyr_B00018[1].y = 0x12;
            D_plyr_B00020[1].x = 0; D_plyr_B00020[1].y = 0;
            D_plyr_B00028[1].x = 0xEC; D_plyr_B00028[1].y = 0x11;
            D_plyr_B00030[1].x = 0xEE; D_plyr_B00030[1].y = 0x49;
            D_plyr_B00038[1].x = 0xD1; D_plyr_B00038[1].y = 0x62;
            D_plyr_B00040[1].x = 0x7F; D_plyr_B00040[1].y = 0x14;
            break;
    }
    D_80025C78->init(&D_plyr_B000A0);
    D_80025C78->init(&D_plyr_B000A8);
    D_80025C78->init(&D_plyr_B00098);
    D_80025C78->init(&D_plyr_B000B0);
    D_80025C78->init(&D_plyr_B000B8);
    D_80025C78->init(&D_plyr_B000C0);
    D_80025C78->init(&D_plyr_B000C8);
    D_80025C78->init(&D_plyr_B000D0);
}

void func_plyr_00590(void) {
    D_80025C78->stop(&D_plyr_B000A0);
    D_80025C78->stop(&D_plyr_B000A8);
    D_80025C78->stop(&D_plyr_B00098);
    D_80025C78->stop(&D_plyr_B000B0);
    D_80025C78->stop(&D_plyr_B000B8);
    D_80025C78->stop(&D_plyr_B000C0);
    D_80025C78->stop(&D_plyr_B000C8);
    D_80025C78->stop(&D_plyr_B000D0);
}

Player *func_plyr_00678(s32 port) {
    Player *p;
    Vec3F pos;
    Mtx4F mtx;
    f32 heading;
    f32 dist;
    StartPos *start;
    s32 chan;
    TrackPos tpos;
    f32 rho;
    f32 theta;
    f32 phi;

    p = _uvMemAllocAlign8(sizeof(Player));
    uvMemSet(p, 0, sizeof(Player));
    D_plyr_D000CC++;
    p->port = port;
    p->gas = 0;
    p->unk1C = 0;
    p->brake = 0;
    p->unk2C = 0;
    p->unk30 = 1;
    p->unk3C = 0;
    p->place = 0;
    p->unk1D = 0;
    p->unk5C = 0;
    p->steer = 0.0f;
    p->unk38 = 0.0f;
    p->unk44 = 0.0f;
    p->unk4C = 0.0f;
    p->unk20 = 0.0f;
    p->time = 0.0;
    p->unk60 = 5.0f;
    p->unk64 = D_80025C84->cur->unk8;
    p->unk68 = 0;
    p->lap = 0;
    p->unk70 = 0.0f;
    p->unk74 = 0.0f;
    p->unk78 = 0.0f;
    p->unk7C = 0.0f;
    p->unk48 = 0.0f;
    p->dobj = D_80025BEC->create();
    p->cam = D_80025C7C->create();
    start = &D_80025C84->cur->starts[port];
    if (D_80025CB0 != NULL) {
        D_80025CB0->init(&tpos);
        D_80025CB0->advance(&tpos, start->pos.y + D_80025CF0.unk2C, NULL);
        tpos.lat = start->pos.x;
        D_80025CB0->matrix(&tpos, &mtx);
        if (start->pos.z != 0.0f) {
            mtx.m[3][2] = start->pos.z;
        }
        pos = *(Vec3F *) &mtx.m[3][0];
        D_80025C80->angles(mtx.m[1][0], mtx.m[1][1], mtx.m[1][2], &rho, &theta, &phi);
        heading = theta - 1.5707963f;
        if (start->heading != 0.0f) {
            heading = start->heading;
        }
        dist = tpos.dist;
    } else {
        pos = start->pos;
        dist = 0.0f;
        heading = start->heading;
        D_80025BFC->identity(&mtx);
        *(Vec3F *) &mtx.m[3][0] = pos;
    }
    p->car = D_plyr_B0004C->create(p, &mtx, D_80025CF0.unk96, dist);
    if (D_80025CF0.unk90 != 0) {
        D_80025C6C->unk38(p->car->unk910, p->dobj);
        D_80025C54->unk90(p->car->unk918, p->dobj);
        D_80025C54->unk48(p->car->unk918, 9, p->car->unk8BC);
    }
    p->anim = D_plyr_B00050->create(p, p->dobj, p->cam);
    D_plyr_B0004C->place(p->car, &pos, heading, 0.0f);
    D_plyr_B00050->set(p->anim, 1, 1, 2, 1, 3, 1, 4, 1, 5, 1, 6, 1, 7, 1, 0xB, p->car->wheels, 0xC, &p->car->gear, 0xD,
                       p->car, 0xF, &p->car->mtx, 0);
    p->anim->unk408 = 1;
    p->anim->unk404 = 0;
    D_plyr_B00050->unk08(p->anim);
    D_80025C7C->set(p->cam, 0xB, p->anim, 0x13, &p->car->pos, 0xC, p->port, 0xF, 1, 0x10, 1, 0x11, 1, 0);
    D_plyr_B00058[p->cam->chan] = p;
    D_80025BDC->unk04(p->cam->chan, 6, &chan, 0);
    D_80025BE0->add(chan, func_plyr_05624, 0, 0xDC);
    if (D_80025CAC != NULL) {
        p->ai = D_80025CAC->create(p->car->speed, &p->car->pos, p->anim);
    } else {
        p->ai = NULL;
    }
    p->snd = D_80025CC4->create(D_plyr_D00104, p->port);
    *D_80025CC4->state = 1;
    return p;
}
void func_plyr_00C3C(Player *p) {
    Car *car;
    s32 i;
    s32 r;
    s32 mask;
    Contact *c;
    Wheel *w;
    f32 dot;
    f32 dot2;
    f32 sx;
    u16 count;
    u16 found;
    f32 d;

    car = p->car;
    if (D_80025CF0.unkA4 == 6) {
        mask = 0x20;
    } else {
        mask = D_80025CF0.ports[p->port].g;
    }
    if ((car->mtx.m[2][2] < -0.5f && car->nwheelHits == 0 && car->ncontacts != 0) || p->unk38 > 0.0f) {
        found = 0;
        for (i = 0; i < car->ncontacts; i++) {
            c = &car->contacts[i];
            if (c->type < 4 || c->unk4 == 4) {
                continue;
            }
            if (c->type == 8 || c->type == 9 || c->type == 10 || c->type == 11) {
                found = 1;
                break;
            }
        }
        if (car->mtx.m[2][2] >= -0.5f) {
            p->unk38 = 0.0f;
        } else if (p->unk38 > 0.0f || (p->unk38 == 0.0f && found)) {
            p->unk38 += D_80025CF0.unk80;
        }
    } else {
        p->unk38 = 0.0f;
    }
    if (car->ncontacts != 0 || p->unk3C > 0) {
        dot = D_80025C04->dot(&car->unk9E4, (Vec3F *) car->mtx.m[2]);
        dot2 = D_80025C04->dot(&car->unk9E4, (Vec3F *) car->mtx.m[0]);
        if (((dot > 0.0f) ? dot : -dot) < 0.6f && ((dot2 > 0.0f) ? dot2 : -dot2) > 0.8f &&
            ((p->unk40 < dot) ? dot - p->unk40 : -(dot - p->unk40)) < 0.05f) {
            p->unk3C++;
        } else {
            p->unk3C = 0;
        }
        if (p->unk3C >= 3) {
            sx = (dot2 != 0.0f) ? ((dot2 >= 0.0f) ? 1.0f : -1.0f) : 0.0f;
            d = (((car->mtx.m[2][2] != 0.0f) ? ((car->mtx.m[2][2] >= 0.0f) ? 1.0f : -1.0f) : 0.0f) * sx * 1.5f *
                 D_80025CF0.unk80) /
                .6f;
            car->unk990.y += d;
            car->unk984.z += -sx * d * car->def->unkA4;
            if (((car->unk990.y > 0.0f) ? car->unk990.y : -car->unk990.y) >= 1.5f) {
                p->unk3C = 0;
            }
        }
        p->unk40 = dot;
    }
    count = 0;
    i = 0;
    if (car->nwheelHits >= 3 || p->unk4C > 0.0f) {
        found = 0;
        for (i = 0; i < car->nwheelHits; i++) {
            w = &car->wheels[car->wheelHits[i].wheel];
            if (car->wheelHits[i].unkC < 0.754f) {
                if (D_plyr_B00050->surface(w->surface)->unk15 == 0) {
                    count++;
                }
            }
        }
        if (count >= 3) {
            if (car->speed < 5.0f) {
                p->unk4C += D_80025CF0.unk80;
            } else if (car->nhits != 0) {
                for (i = 0; i < car->nhits; i++) {
                    if (car->hits[i].type >= 4 && D_80025C04->dot(&car->hits[i].normal, &car->unk9E4) < .754f) {
                        found = 1;
                        break;
                    }
                }
                if (found) {
                    p->unk4C += D_80025CF0.unk80;
                }
            }
        } else {
            p->unk4C = 0.0f;
        }
    }
    r = D_80025CB8->unk20(p->anim->unkC);
    if (r == 1) {
        car->state = 6;
        if (D_80025CF0.unkA4 == 6) {
            D_80025CD8->unk0C(p);
        }
    } else if (r == 2) {
        D_plyr_B0004C->reset(car, (Vec3F *) car->mtx.m[3], 0);
        if (D_80025CF0.unkA4 == 6) {
            D_80025CD8->unk0C(p);
        }
    } else if (D_80025BE8->held(p->port, mask) != 0 && D_80025CF0.unkA4 != 6 && D_80025CF0.unk88 != 3 &&
               car->state != 7) {
        car->state = 6;
    } else if (p->unk38 > 1.0f) {
        p->unk38 = 0.0f;
        D_plyr_B0004C->reset(car, (Vec3F *) car->mtx.m[3], 0);
        if (D_80025CF0.unkA4 == 6) {
            D_80025CD8->unk0C(p);
        }
    } else if (p->unk44 > 1.0f) {
        p->unk44 = 0.0f;
        car->state = 6;
        if (D_80025CF0.unkA4 == 6) {
            D_80025CD8->unk0C(p);
        }
    } else if (p->unk4C > 3.0f) {
        p->unk4C = 0.0f;
        car->state = 6;
        if (D_80025CF0.unkA4 == 6) {
            D_80025CD8->unk0C(p);
        }
    }
}
void func_plyr_01484(Player *p) {
    s32 ai;
    s32 buttons;
    u16 i;
    u16 flag;
    Car *car;
    s32 *ptr;
    s32 hornMask;
    s32 gasMask;
    s32 brakeMask;
    s32 upMask;
    s32 downMask;
    s32 mask2C;
    s32 r;
    u8 snd;
    f32 vol;
    f32 stick;

    buttons = D_80025BE8->buttons(p->port);
    flag = 0;
    car = p->car;
    if (D_80025CF0.unkA4 == 6) {
        hornMask = 1;
        gasMask = 0x8000;
        brakeMask = 0x4000;
        mask2C = 4;
        upMask = 0x10;
        downMask = 0x2000;
    } else {
        hornMask = D_80025CF0.ports[p->port].f;
        gasMask = D_80025CF0.ports[p->port].a;
        brakeMask = D_80025CF0.ports[p->port].b;
        mask2C = D_80025CF0.ports[p->port].c;
        upMask = D_80025CF0.ports[p->port].d;
        downMask = D_80025CF0.ports[p->port].e;
    }
    if (p->unk1D != 0) {
        func_plyr_0397C(p);
    }
    if (D_80025CAC != NULL) {
        if ((buttons & hornMask) && p->anim->model == 11) {
            D_80025CAC->unk50(1);
        } else {
            D_80025CAC->unk50(0);
        }
    }
    ptr = &D_80025CF0.unk98;
    if (p->unk1D == 0 && ptr != NULL && D_80025CF0.unkA4 != 6 &&
        D_80025BE8->held(p->port, hornMask) != 0) {
        snd = D_plyr_D000D4[p->anim->model];
        if (D_80025CF0.unk6FAB != 0 && D_80025CF0.unk6F74 != 2 && D_80025CF0.unkA4 != 6) {
            snd = D_80025CF0.unk6FAB - 1;
        }
        D_80025C78->init(&D_plyr_B00078[p->port]);
        D_80025C78->unk78(&D_plyr_B00078[p->port], 0);
        r = D_plyr_B0004C->unk54(car);
        if (r != 5 && r != 7) {
            if (snd == 0xE9) {
                vol = 1.0f;
            } else {
                vol = 0.8f;
            }
            D_80025C78->play2D(&D_plyr_B00078[p->port], snd, 0x7FFF, D_80025C78->unk48() * vol);
        } else {
            D_80025C78->stop(&D_plyr_B00078[p->port]);
        }
    }
    if (D_80025BE8->released(p->port, hornMask) != 0) {
        D_80025C78->stop(&D_plyr_B00078[p->port]);
    }
    if (p->place != 0 || p->unk1C != 0) {
        p->gas = 0;
        p->brake = 1;
        p->unk2C = 0;
        p->unk30 = 0;
        p->steer = 0.0f;
        buttons = 0;
        D_plyr_B00050->unk20(p->anim, 0);
    } else if (p->unk1D != 0) {
        p->gas = 0;
        p->brake = 1;
        p->unk2C = 0;
        p->unk30 = 0;
        p->steer = 0.0f;
        buttons = 0;
    } else {
        if (D_80025CF0.unk7050[p->port] == 2) {
            stick = D_80025BE8->stick(p->port, 1);
            if (stick >= 0.25f) {
                p->gas = 1;
            } else {
                p->gas = 0;
            }
            if (stick <= -0.25f) {
                p->brake = 1;
            } else {
                p->brake = 0;
            }
            if (D_80025CF0.unkA4 == 6) {
                if (buttons & gasMask) {
                    p->gas = 1;
                }
                if (buttons & brakeMask) {
                    p->brake = 1;
                }
            }
        } else {
            if (buttons & gasMask) {
                p->gas = 1;
            } else {
                p->gas = 0;
            }
            if (buttons & brakeMask) {
                p->brake = 1;
            } else {
                p->brake = 0;
            }
        }
        D_plyr_B00050->unk1C(p->anim, p->brake);
        if (buttons & mask2C) {
            p->unk2C = 1;
        } else {
            p->unk2C = 0;
        }
        D_plyr_B00050->unk20(p->anim, p->unk2C);
        if (p->car->state != 6 && p->car->state != 5 && p->car->state != 7) {
            func_plyr_00C3C(p);
        }
        p->steer = D_80025BE8->stick(p->port, 0);
        if (D_80025BE8->held(p->port, upMask) != 0) {
            p->unk30 = 1;
        } else if (D_80025BE8->held(p->port, downMask) != 0) {
            p->unk30 = -1;
        } else {
            p->unk30 = 0;
        }
        if (D_80025CAC != NULL && D_80025CF0.unk18C != 0) {
            if (D_80025C90->pressed(p->port, 2) != 0 && D_80025C90->held(p->port, 1) != 0) {
                D_80025CAC->unk18(p->anim, p->cam);
            }
            ai = D_80025CAC->unk1C(p->gas, p->brake, downMask & buttons, p->steer);
        } else {
            ai = 0;
        }
    }
    if (car->unk112E == 2) {
        if (car->unk10C4 != 0) {
            flag = 1;
        } else {
            for (i = 0; i < car->ncontacts; i++) {
                if (car->contacts[i].unk20 == 1 || car->contacts[i].unk20 == 2) {
                    flag = 1;
                    break;
                }
            }
        }
    }
    if (ai != 0) {
        D_plyr_B0004C->control(p->car, 0, 1, 0, 0.0f, 0, 0);
    } else {
        D_plyr_B0004C->control(p->car, p->gas, p->brake, p->unk2C, p->steer, p->unk30, buttons & downMask);
    }
    if (D_80025CF0.unk90 != 0) {
        i = 0;
        D_80025C54->unk5C(car->unk918, 6, &car->mtx);
        D_80025C54->unk50(car->unk918, 0x11, car->unk984);
        D_80025C54->unk50(car->unk918, 0x12, car->unk990);
        if (car->unk10E0 >= 3 || flag) {
            D_80025C54->unkB0(car->unk918, &car->unk9E4, car->unk8C4, car->unk8D0);
            car->unk112E = 2;
        } else {
            D_80025C54->unkB8(car->unk918);
            if (car->unk10E0 != 0) {
                car->unk112E = 1;
            } else {
                car->unk112E = 0;
            }
        }
        for (i = 0; i < 4; i++) {
            car->parts[i].flags = 1;
            if (car->wheels[i].unk4 != 5) {
                car->parts[i].flags |= 0x16;
                car->parts[i].flags |= 8;
            }
        }
    }
    p->unk1C = 0;
}
void func_plyr_01DC4(Player *p) {
    Car *car;
    f32 height;
    f32 ground;
    Vec3F normal;
    s32 surf;

    height = 0.0f;
    car = p->car;
    if (D_80025CF0.unk90 != 0) {
        uvTimerStart(D_plyr_B0006C);
        D_80025C54->get(car->unk918, 0x11, &car->unk984);
        D_80025C54->get(car->unk918, 0x12, &car->unk990);
        D_80025BFC->unkB0(&car->mtx, &car->unk9D8, &car->unk984);
        if (D_80025C6C->unkA4(&surf, &ground, &normal, 0, (Vec3F *) car->mtx.m[3], p->unk64) != 0) {
            car->unkA08 = car->mtx.m[3][2] - ground;
        } else if (car->state == 1 || car->state == 3) {
            car->unkA08 = 0.0f;
            normal.y = 0.0f;
            normal.x = 0.0f;
            normal.z = 1.0f;
        } else {
            car->unkA08 = car->mtx.m[3][2];
            normal.y = 0.0f;
            normal.x = 0.0f;
            normal.z = 1.0f;
        }
        if (car->nwheelHits == 0) {
            D_80025C04->copy(&car->unk9E4, &normal);
        }
        height = car->unkA08 - car->def->unk10 + 0.005f;
        if (height < 0.0f) {
            height = 0.0f;
        }
        car->speed = D_80025C04->length(&car->unk984);
        car->unk66C += car->speed * D_80025CF0.unk80 * 0.000625f;
        car->unk6A8 = (car->unk984.y != 0.0f) ? ((car->unk984.y >= 0.0f) ? 1.0f : -1.0f) : 0.0f;
        uvTimerStop(D_plyr_B0006C);
    }
    D_plyr_B00050->set(p->anim, 0xE, car->speed, 0x11, &car->unk984, 0x12, &car->unk990, 0x17, &car->unk9D8, 0x1D,
                       height, 0);
    uvTimerStart(D_plyr_B00068);
    D_plyr_B00050->update(p->anim);
    uvTimerStop(D_plyr_B00068);
    uvTimerStart(D_plyr_B00070);
    if (p->snd->def != &D_plyr_D00104[p->anim->model]) {
        p->snd->def = &D_plyr_D00104[p->anim->model];
        D_80025CC4->restart(p);
    }
    D_80025CC4->update(p);
    D_80025CC8->unk0C(p, p->port);
    D_80025CC8->unk08(p);
    uvTimerStop(D_plyr_B00070);
    if (p->ai != NULL && p->place == 0) {
        D_80025CAC->update(p->ai, p->car->speed, &p->car->pos);
        if (p->car->pos.dist < D_80025CF0.unkEC) {
            p->time = D_80025CF0.unkE4;
        } else {
            p->time = p->ai->time;
            p->place = D_80025CAC->place(p->ai);
            p->cam->unk140 = 1;
            if (D_80025CF0.unk6F74 == 2) {
                D_80025CF0.unk6F6C = p->unk68;
            }
        }
    }
}

void func_plyr_02220(s32 win) {
    D_plyr_B0004C->unk30();
    D_plyr_B00050->unk24(win);
}

void func_plyr_02268(void) {
    D_plyr_B0004C->unk34();
    if (D_plyr_D000CC < 3 && (D_80025CF0.unk88 == 0 || D_80025CF0.unk88 == 3)) {
        func_plyr_02340();
    }
}

Player *func_plyr_022CC(s32 i) {
    return D_plyr_B00058[i];
}

s32 func_plyr_022E0(s32 dobj) {
    u16 i;

    for (i = 0; i < D_plyr_D000CC; i++) {
        if (dobj == D_plyr_B00058[i]->dobj) {
            return i;
        }
    }
    return -1;
}

void func_plyr_02338(void) {
}

void func_plyr_02340(void) {
    Player *p;
    s32 i;
    s32 j;
    s32 k;
    s32 count;
    s32 n;
    f32 f;
    Scene *scene; // unused: its home slot is part of the ROM frame; the lap loop reads D_80025C84->cur directly

    count = 0;
    if (D_80025CF0.unk6E9C != 0 || D_plyr_D00228 == 0) {
        D_plyr_D00228 = 0;
        return;
    }
    D_80025C44->push();
    D_80025C44->set(0x800000);
    D_80025C44->clear(0x1E600000);
    D_80025C08->viewport(0, D_80025C08->width(), 0, D_80025C08->height());
    for (i = 0; i < D_plyr_D000CC; i++) {
        if (D_plyr_B00058[i] == NULL) {
            continue;
        }
        p = D_plyr_B00058[i];
        if (p->place != 0) {
            continue;
        }
        if (D_80025CAC != NULL && D_80025CF0.unk86 == 0 && p->unk1D == 0) {
            n = D_80025CAC->place(p->ai);
            p->unk78 += D_80025CF0.unk80;
            if (n >= 2) {
                func_plyr_03B40(p);
            } else {
                p->unk74 = 0.0f;
            }
        }
        if (D_plyr_D000CC == 2 && D_80025CF0.unkA4 == 5) {
            for (j = 0; j < 2; j++) {
                D_plyr_B0004C->unk0C(D_plyr_B00058[j]->car, D_plyr_B00058[j]->unk74);
            }
        }
        if (p->unk1D != 0 && D_plyr_D00228 != 0) {
            Msgs msgs;
            s32 x0;
            s32 x1;
            s32 y0;
            s32 y1;
            s32 x;
            s32 y;
            f32 t;

            msgs = D_plyr_D0021C;
            t = p->unk20;
            D_80025BDC->unk04(p->cam->chan, 5, &x0, &x1, &y0, &y1, 0);
            if (D_plyr_D000CC >= 2) {
                if (t < 0.0f) {
                    t = 0.0f;
                } else if (t > 2.0f) {
                    t = 2.0f;
                }
                t = 1.0f - t / 2.0f;
                D_80025C34->color(0.0f, 0.0f, 0.0f, t);
                D_80025C44->texture(0xFFF);
                D_80025C44->rect(x0, x1, y0, y1, 0.0f, 2.0f, 0.0f, 2.0f);
            }
            D_80025C00->set(0);
            x = 160 - D_80025C00->width(msgs.s[D_80025CF0.unk174]) / 2;
            y = y0 + (y1 - y0) / 2 - D_80025C00->height() / 2;
            D_80025C00->color(0xF5, 0xD8, 0x19, 0xFF);
            D_80025C00->print(x, y, msgs.s[D_80025CF0.unk174]);
            continue;
        }
        {
            n = 1;
            for (k = 0; k < D_80025C84->cur->laps - 1; k++) {
                if (D_80025C84->cur->lapDist[k] < p->car->pos.dist) {
                    n++;
                }
            }
            if (p->lap < n) {
                p->lap = n;
            }
            if (p->lap == 2 && D_plyr_D000E4 != 0) {
                D_80025C78->play(&D_plyr_B000A0, 0x72, 0x7FFF, D_80025C78->volume(), 0.5f);
                D_plyr_D000E4 = 0;
            }
            if (p->lap == 3 && D_plyr_D000E8 != 0) {
                D_80025C78->play(&D_plyr_B000A8, 0x79, 0x7FFF, D_80025C78->volume(), 0.5f);
                D_plyr_D000E8 = 0;
            }
            if (p->unk7C > 0.0f) {
                p->unk7C -= D_80025CF0.unk80;
            }
            if (D_80025CF0.unk6F74 == 2) {
                if (p->unk68 >= D_plyr_B00054->unk04(D_80025CF0.unk180) && p->unk68 < 100 && D_plyr_D000F8 != 0) {
                    D_80025C78->play(&D_plyr_B000C8, 0xA6, 0x7FFF, D_80025C78->volume(), 0.5f);
                    D_plyr_D000F8 = 0;
                    p->unk7C = 5.0f;
                }
                if (p->unk68 == 100 && D_plyr_D000FC != 0) {
                    D_80025C78->play(&D_plyr_B000D0, 0xA7, 0x7FFF, D_80025C78->volume(), 0.5f);
                    D_plyr_D000FC = 0;
                    p->unk7C = 5.0f;
                }
            }
            if (D_80025CB0 != NULL) {
                func_plyr_02B90(p, i);
            }
            func_plyr_04088(p, i);
            if (D_80025CF0.unk17C == 0 || D_plyr_B00004 != 0) {
                continue;
            }
            count++;
            f = p->car->rpm / 10000.0f;
            if (f < 0.0f) {
                f = 0.0f;
            } else if (f > 1.0f) {
                f = 1.0f;
            }
            f *= 6.2831855f;
            func_plyr_047C8(D_plyr_B00018[i].x, D_plyr_B00018[i].y, f);
            if (D_80025CB0 != NULL && D_80025CF0.unk17B == 1 && D_plyr_D000CC == 1) {
                func_plyr_04CE0(i, D_plyr_B00010[i].x, D_plyr_B00010[i].y);
            }
            func_plyr_02F14(p, i);
        }
    }
    if (count != 0 && D_80025CF0.unk17B == 2) {
        func_plyr_050AC();
    }
    D_80025C44->pop();
    D_80025C00->draw();
}
void func_plyr_02B90(Player *p, s32 i) {
    TrackPos *pos;
    TrackPoint *tp;
    f32 t;
    Vec3F *fwd;
    Vec3F pt;
    f32 f;
    s32 n;
    f32 x;
    f32 y;
    f32 dz;
    s32 w;
    s32 h;

    pos = &p->car->pos;
    D_80025C20->size(D_plyr_D00008[D_80025CF0.unk174], 1, &w, &h, 0);
    x = 160 - w / 2;
    y = D_plyr_B00040[i].y;
    D_80025CB0->getPoint(pos, &pt, NULL);
    dz = pt.z - p->car->mtx.m[3][2];
    if (((pos->lat > 0) ? pos->lat : -pos->lat) < 3.0f) {
        fwd = (Vec3F *) p->car->mtx.m[1];
        tp = D_80025CB0->point(pos->id);
        if (D_80025C04->dot(fwd, &tp->fwd) < 0.0f) {
            if ((!(((dz > 0) ? dz : -dz) > 2.0f) || p->unk70 != 0.0f) && D_80025CF0.unk86 == 0) {
                p->unk70 += D_80025CF0.unk80;
            }
        } else {
            p->unk70 = 0.0f;
        }
        if (p->unk70 > 2.5f) {
            n = (p->unk70 - 2.5f) * 1000.0f;
            f = (f32) (n % 2000U) / 1000.0f;
            t = f;
            if (f > 1.0f) {
                t = 2.0f - f;
            }
            D_80025C44->texture(D_plyr_D00008[D_80025CF0.unk174]);
            D_80025C08->color(0.91373f, 0.1451f, 0.1451f, t * 0.7f);
            D_80025C44->rect(x, w + x - 1, y, h + y - 1, 0.0f, 1.0f, 0.0f, 1.0f);
        }
    } else {
        p->unk70 = 0.0f;
    }
}
void func_plyr_02F14(Player *p, s32 i) {
    TimeFmt fmt;
    char buf[80];
    f32 speed;
    s32 place;
    s32 x;
    s32 y;
    s32 w1;
    s32 w2;
    s32 t;
    f32 spd;
    s32 hund;
    u32 n;
    f32 alpha;

    fmt = D_plyr_R00058;
    if (D_80025CF0.unk174 == 2) {
        fmt.s[3] = '\'';
        fmt.s[7] = '"';
    }
    D_80025C00->color(0xFF, 0xFF, 0xFF, 0xFF);
    D_80025C00->scale(1.0, 1.0);
    D_80025C44->texture(D_plyr_D00014[D_80025CF0.unk174]);
    D_80025C08->color(0.0f, 228.0f / 255.0f, 1.0f, 1.0f);
    D_80025C44->rect(D_plyr_B00030[i].x, D_plyr_B00030[i].x + 0x37, D_plyr_B00030[i].y, D_plyr_B00030[i].y + 0x10,
                     0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->texture(D_plyr_D00020[D_80025CF0.unk174]);
    D_80025C08->color(0.0f, 228.0f / 255.0f, 1.0f, 1.0f);
    D_80025C44->rect(D_plyr_B00028[i].x, D_plyr_B00028[i].x + 0x39, D_plyr_B00028[i].y, D_plyr_B00028[i].y + 0x10,
                     0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->texture(0x2D);
    D_80025C08->color(0.0f, 228.0f / 255.0f, 1.0f, 1.0f);
    D_80025C44->rect(D_plyr_B00038[i].x, D_plyr_B00038[i].x + 0x54, D_plyr_B00038[i].y, D_plyr_B00038[i].y + 0x14,
                     0.0f, 1.0f, 0.0f, 1.0f);
    if ((D_80025CF0.unk6F74 == 2 || D_80025CF0.unk6FA4 != 0) && D_80025CF0.unk24 == 1) {
        alpha = 1.0f;
        if (p->unk7C > 0.0f) {
            n = p->unk7C * 1000.0f;
            alpha = (f32) (n % 500) / 500.0f;
        }
        D_80025C44->texture(0x2E);
        D_80025C08->color(0.97647f, 0.77647f, 0.0f, alpha);
        D_80025C44->rect(D_plyr_B00020[i].x, D_plyr_B00020[i].x + 0x43, D_plyr_B00020[i].y, D_plyr_B00020[i].y + 0xE,
                         0.0f, 1.0f, 0.0f, 1.0f);
    }
    if (D_80025CAC != NULL) {
        if (p->place == 0) {
            place = D_80025CAC->place(p->ai);
        }
    } else {
        place = 0;
    }
    spd = (p->car->unk6C8 > 0.0f) ? p->car->unk6C8 : -p->car->unk6C8;
    if (D_80025CF0.unk179 != 0) {
        speed = (f32) ((spd / 60.0f) * (2.0f * 3.1415927f * 0.33)) * 2.2369363f;
    } else {
        speed = (f32) ((spd / 60.0f) * (2.0f * 3.1415927f * 0.33)) * 3.6f;
    }
    speed *= D_plyr_B00008;
    {
        s32 min;
        s32 sec;

        t = p->time;
        min = t / 60;
        hund = (p->time - t) * 100.0;
        if (min < 10) {
            fmt.s[0] = '0'; fmt.s[1] = '%';
        }
        sec = t % 60;
        if (sec < 10) {
            fmt.s[4] = '0'; fmt.s[5] = '%';
        }
        if (hund < 10) {
            fmt.s[8] = '0'; fmt.s[9] = '%';
        }
        D_80025C00->set(7);
        x = D_plyr_B00028[i].x + 4;
        y = D_plyr_B00028[i].y + 2;
        D_80025C18->sprintf(buf, D_plyr_R00064, place);
        D_80025C00->print(x, y, buf);
        w1 = D_80025C00->width(buf);
        x = D_plyr_B00030[i].x + 4;
        y = D_plyr_B00030[i].y - 3;
        D_80025C18->sprintf(buf, D_plyr_R00068, p->lap);
        D_80025C00->print(x, y, buf);
        w2 = D_80025C00->width(buf);
        x = D_plyr_B00018[i].x + 0x23;
        y = D_plyr_B00018[i].y - 1;
        D_80025C18->sprintf(buf, D_plyr_R0006C, (s32) speed);
        D_80025C00->print(x, y, buf);
        D_80025C00->set(8);
        D_80025C00->color(0xAF, 0xAF, 0xAF, 0xFF);
        x = D_plyr_B00028[i].x + w1 + 4;
        y = D_plyr_B00028[i].y + 2;
        D_80025C18->sprintf(buf, D_plyr_R00070, D_plyr_B00050->unk44());
        D_80025C00->print(x, y, buf);
        x = D_plyr_B00030[i].x + w2 + 4;
        y = D_plyr_B00030[i].y + 2;
        D_80025C18->sprintf(buf, D_plyr_R00074, D_80025C84->cur->laps);
        D_80025C00->print(x, y, buf);
        x = D_plyr_B00038[i].x + 4;
        y = D_plyr_B00038[i].y + 2;
        D_80025C18->sprintf(buf, fmt.s, min, sec, hund);
        D_80025C00->print(x, y, buf);
        x = D_plyr_B00018[i].x + 0x24;
        y = D_plyr_B00018[i].y + 0x12;
        D_80025C18->sprintf(buf, D_plyr_R00078, D_plyr_D0022C[p->car->gear]);
        D_80025C00->print(x, y, buf);
        D_80025C00->color(0xFF, 0xFF, 0xFF, 0xFF);
        if ((D_80025CF0.unk6F74 == 2 || D_80025CF0.unk6FA4 != 0) && D_80025CF0.unk24 == 1) {
            x = D_plyr_B00020[i].x + 0x2C;
            y = D_plyr_B00020[i].y;
            D_80025C18->sprintf(buf, D_plyr_R0007C, p->unk68);
            D_80025C00->print(x, y, buf);
        }
    }
}
void func_plyr_0397C(Player *p) {
    Mtx4F mtx;

    D_80025BFC->identity(&mtx);
    if (D_plyr_D00100 != 0) {
        D_80025C78->stop(&D_plyr_B000C0);
        D_80025C78->init(&D_plyr_B000C0);
        D_80025C78->play3D(&D_plyr_B000C0, 0x8E, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f, 0.0f, &mtx);
        D_plyr_D00100 = 0;
    }
    D_80025CC4->mute(p->snd, p->port);
    func_plyr_06604(p);
    if (p->unk20 >= 0.0f) {
        p->unk20 -= D_80025CF0.unk80;
        if (p->unk20 < 0.0f && D_plyr_D000CC >= 2) {
            D_80025C54->unk70(p->car->unk918, 0);
            D_80025BEC->unk38(p->dobj, 1);
            D_plyr_B00050->set(p->anim, 0x1B, 0, 0);
        }
    }
}
void func_plyr_03B40(Player *p) {
    AiRanking *r;
    f32 m;
    f32 d;
    Flags3 flags;

    flags = D_plyr_D00238;
    if (D_80025CAC == NULL) {
        return;
    }
    if (p->unk74 < 60.0f) {
        flags.s[2] = 1;
    }
    if (p->unk74 < 50.0f) {
        flags.s[1] = 1;
    }
    if (p->unk74 < 30.0f) {
        flags.s[0] = 1;
    }
    r = D_80025CAC->leader();
    m = (D_80025CF0.unkEC < r->first->dist) ? D_80025CF0.unkEC : r->first->dist;
    d = m - p->car->pos.dist;
    if (m > 0.0f) {
        p->unk74 = d * 0.02f;
    } else {
        p->unk74 = 0.0f;
    }
    if (p->unk74 > 30.0f) {
        TrackPos pos;
        Vec3F pt;
        s32 pad; // unused: the ROM frame has this word between pt and the call's result slot

        pos = p->car->pos;
        D_80025CB0->getPoint(&pos, &pt, NULL);
        d = DIST(p->car->mtx.m[3][2], pt.z);
        d = MAX(d, DIST(p->car->mtx.m[3][1], pt.y));
        d = MAX(d, DIST(p->car->mtx.m[3][0], pt.x));
        if (d > 30.0f) {
            d -= 30.0f;
            d /= 50.0f;
            if (d < 0.0f) {
                d = 0.0f;
            } else if (d > 10.0f) {
                d = 10.0f;
            }
            p->unk74 -= d * (p->unk74 - 30.0f) / 40.0f;
        }
    }
    if (p->unk74 > 60.0f) {
        p->unk1D = 1;
        p->unk20 = 2.0f;
        if (flags.s[2] != 0) {
            D_80025C78->play(&D_plyr_B000C0, 0x8E, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
        }
    } else if (p->unk74 > 50.0f) {
        if (flags.s[1] != 0) {
            if (D_plyr_D000F4 != 0) {
                D_80025C78->play(&D_plyr_B000B8, 0x8C, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
            } else {
                D_80025C78->play(&D_plyr_B000B8, 0x8D, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
            }
            D_plyr_D000F4 = !D_plyr_D000F4;
        }
    } else if (p->unk74 > 30.0f && flags.s[0] != 0) {
        if (D_plyr_D000F0 != 0) {
            D_80025C78->play(&D_plyr_B000B0, 0x8A, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
        } else {
            D_80025C78->play(&D_plyr_B000B0, 0x8B, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
        }
        D_plyr_D000F0 = !D_plyr_D000F0;
    }
}
void func_plyr_04088(Player *p, s32 i) {
    s32 t;
    s32 hund;
    char buf[20];
    TimeFmt13 fmt;
    s32 x;
    s32 y;
    u8 flag;
    u32 n;
    f32 f;

    fmt = D_plyr_R00080;
    flag = 0;
    if (D_80025CF0.unk174 == 2) {
        fmt.s[4] = '\'';
        fmt.s[8] = '"';
    }
    x = D_plyr_B00038[i].x - 3;
    y = D_plyr_B00038[i].y - 10;
    D_80025C00->set(8);
    if (p->unk74 > 50.0f) {
        n = p->unk78 * 1000.0f;
        flag = 1;
        f = (f32) (n % 500) / 500.0f;
        D_80025C00->color(0x96, 0x46, 0, 204.0f * f);
    } else if (p->unk74 > 30.0f) {
        flag = 1;
        D_80025C00->color(0xFF, 0xFF, 0, 0xFF);
    } else if (p->unk74 > 0.0f) {
        if (p->unk78 > 23.0f) {
            p->unk78 = 0.0f;
        } else if (p->unk78 > 20.0f) {
            flag = 1;
        }
        D_80025C00->color(0xFF, 0xFF, 0xFF, 0xFF);
    }
    if (flag) {
        t = p->unk74;
        hund = (p->unk74 - t) * 100.0f;
        if (t / 60 < 10) {
            fmt.s[1] = '0'; fmt.s[2] = '%';
        }
        if (t % 60 < 10) {
            fmt.s[5] = '0';
            fmt.s[6] = '%';
        }
        if (hund < 10) {
            fmt.s[9] = '0';
            fmt.s[10] = '%';
        }
        D_80025C18->sprintf(buf, fmt.s, t / 60, t % 60, hund);
        D_80025C00->print(x, y, buf);
        D_80025C00->color(0xFF, 0xFF, 0xFF, 0xFF);
    }
}
void func_plyr_044F8(Mtx4F *m) {
    Mtx4F proj;

    D_80025BFC->ortho(&proj, 0.0f, D_80025C08->width() - 1, 0.0f, D_80025C08->height() - 1);
    D_80025BFC->unk74(&proj);
    D_80025C44->texture(0xFFF);
    D_80025C44->set(0x400000);
    D_80025BFC->unk2C(m, 0.0f, -14.0f, 0.0f);
    D_80025BFC->push(m);
    D_80025C38->begin();
    D_80025C38->vertex(-1, 0, 0, 0, 0, 0, 0, 0, 0x80);
    D_80025C38->vertex(-3, 0, 0, 0, 0, 0, 0, 0, 0x80);
    D_80025C38->vertex(-2, -21, 0, 0, 0, 0, 0, 0, 0x80);
    D_80025C38->end();
    D_80025C38->begin();
    D_80025C38->vertex(1, 0, 0, 0, 0, 200, 0, 0, 0xFF);
    D_80025C38->vertex(-1, 0, 0, 0, 0, 200, 0, 0, 0xFF);
    D_80025C38->vertex(0, -21, 0, 0, 0, 200, 0, 0, 0xFF);
    D_80025C38->end();
    D_80025BFC->pop();
    D_80025C44->clear(0x400000);
}
// Tachometer: the needle texture is drawn over two 90x45 strips stacked below each other, clipped
// to each strip. Spellings that decided the match (MEASURED one at a time):
// `left` and `top` use the integer parameters (`x - cx`, `y - cy`), and with them
// `fy - cy` and `(f64) fx` are computed twice as in the ROM; `fy = y` before `left` and
// `l = left` before the loop order their stack temporaries; the empty `if (l + 89) {}` and the
// empty do-while loops cost no code but add basic blocks, which places the body's computations
// in the ROM's order and sets the priorities that pick t1/t2/t3 and s3/s4/s5; `- 1` with an
// integer literal gives the last call its own 1.0 constant; p0-p2 are three unused words of the
// ROM's frame.
void func_plyr_047C8(s32 x, s32 y, f32 angle) {
    f32 fx;
    f32 fy;
    f32 cx;
    f32 cy;
    f32 left;
    s32 top;
    s32 i;
    Mtx4F mtx;
    Vec3F v;
    TexMode *mode;
    s32 l;
    s32 x0;
    f32 s;
    f32 t;
    f32 size;
    s32 p0;
    s32 p1;
    s32 p2;
    s32 y0;
    s32 x1;
    s32 y1;

    v = D_plyr_D0023C;
    D_80025BFC->identity(&mtx);
    D_80025BFC->rotate(&mtx, -(angle + 0.62831855f), 'z');
    D_80025BFC->transform(&mtx, &v, &v);
    cx = v.x + 29.0f;
    cy = v.y + 29.0f;
    fx = x;
    if (cx < 0.0f) {
        cx = 0.0f;
    } else if (cx > 58.0f) {
        cx = 58.0f;
    }
    fy = y;
    left = x - cx;
    l = left;
    if (cy < 0.0f) {
        cy = 0.0f;
    } else if (cy > 58.0f) {
        cy = 58.0f;
    }
    mtx.m[3][0] += left + 45.0f;
    mtx.m[3][1] += (fy - cy) + 45.0f;
    top = y - cy;
    size = 32.0f;
    for (i = 0; i < 2; i++) {
        mode = ((Texture *) uvFtGetData(TAG_UVTX, D_plyr_D0002C[i]))->mode;
        mode->unk18 = 3;
        mode->unk19 = 3;
        mode->unk8 = 0.0f;
        mode->unkC = 0.0f;
        if (top < fy + 32.0f && fy < top + 45) {
            t = (f64) fy - top;
            if (l + 89) {}
            do {} while (0);
            y0 = (f64) fy;
            x1 = fx + 32.0f - 1.0f;
            x0 = (f64) fx;
            s = (f64) fx - l;
            y1 = fy + 32.0f - 1.0f;
            while (t < 0.0f) {
                t += size;
            }
            while (t > size) {
                t -= size;
            }
            mode->unk14 = (2.0f * t) / size;
            while (s < 0.0f) {
                s += size;
            }
            while (s > size) {
                s -= size;
            }
            mode->unk10 = (2.0f * s) / size;
            D_80025C44->texture(D_plyr_D0002C[i]);
            if (x0 < l) {
                x0 = l;
            }
            if (x1 > l + 89) {
                x1 = l + 89;
            }
            if (y0 < top) {
                y0 = top;
            }
            if (y1 > top + 44) {
                y1 = top + 44;
            }
            D_80025C44->rect(x0, x1, y0, y1, (f32) (x0 - l) / 89.0f, (f32) (x1 - l) / 89.0f, (f32) (y0 - top) / 44.0f, (f32) (y1 - top) / 44.0f);
        }
        top += 45;
    }
    do {} while (0);
    func_plyr_044F8(&mtx);
    do {} while (0);
    D_80025C44->texture(0x49);
    D_80025C44->rect(fx, fx + 52.0f - 1, fy, fy + 32.0f - 1.0f, 0.0f, 1.0f, 0.0f, 1.0f);
}
void func_plyr_04CE0(s32 i, s32 x, s32 y) {
    u8 *cur;
    Texture *tex;
    u32 *src;
    u32 *dst;
    s16 row;
    s16 col;
    s16 r2;
    s16 c2;
    u8 r;
    u8 g;
    u8 b;

    cur = D_80025C20->unk24();
    tex = uvFtGetData(TAG_UVTX, D_plyr_D000C4[i]);
    src = (u32 *) D_plyr_B00048;
    dst = (u32 *) tex->data;
    if (tex != NULL && tex->data != NULL && (cur == NULL || cur != tex->data) && tex->unk21 == 1 && tex->unk24 == 4) {
        uvMemSet(D_plyr_B00048, 0, tex->size);
        uvTimerStart(D_plyr_B00074);
        D_80025CB0->minimap(D_plyr_B00058[i], D_plyr_B00048, 0x40, tex->height);
        uvTimerStop(D_plyr_B00074);
        for (row = 0; row < 8; row++) {
            for (col = 0; col < tex->height; col++) {
                r2 = row;
                c2 = col;
                if (col & 1) {
                    if (row & 1) {
                        r2 = row - 1;
                    } else {
                        r2 = row + 1;
                    }
                }
                dst[c2 * 8 + r2] = src[col * 8 + row];
            }
        }
        D_80025C44->texture(D_plyr_D000C4[i]);
        D_80025C44->rect(x, tex->width + x - 1, y, tex->height + y - 1, 0.0f, 1.0f, 0.0f, 1.0f);
        D_80025C44->texture(0x37);
        D_plyr_B00050->colors(D_plyr_B00058[i]->anim->color, &r, &g, &b);
        D_80025C08->color((u32) r * 0.00392f, (u32) g * 0.00392f, (u32) b * 0.00392f, 1.0f);
        D_80025C44->rect(x + 0x19, x + 0x1E, y + 0xD, y + 0x12, 0.0f, 1.0f, 0.0f, 1.0f);
        D_80025C44->texture(0x36);
        D_80025C44->rect(x, tex->width + x - 1, y, tex->height + y - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    }
}
void func_plyr_050AC(void) {
    CarAnim *cars[8];
    s32 n;
    s32 x;
    s32 y;
    s32 k;
    s32 w;
    s32 h;
    s32 i;
    s32 hw;
    s32 hh;
    s32 dw;
    s32 dh;
    u8 r;
    u8 g;
    u8 b;
    s32 idx;

    idx = D_80025C84->cur->map;
    if (idx < 0) {
        return;
    }
    if (D_plyr_D000CC == 1) {
        k = 0;
    } else {
        k = 1;
    }
    D_80025C20->size(D_plyr_D00034[idx].tex, 1, &w, &h, 0);
    hw = w >> 1;
    hh = h >> 1;
    x = D_plyr_D00034[idx].x[k];
    y = D_plyr_D00034[idx].y[k];
    D_80025C44->texture(D_plyr_D00034[idx].tex);
    D_80025C08->color(0.8f, 0.8f, 0.8f, 0.7f);
    D_80025C44->rect(x, x + w - 1, y, y + h - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C20->size(0x54D, 1, &w, &h, 0);
    dw = w >> 1;
    dh = h >> 1;
    n = D_plyr_B00050->list(cars);
    for (i = 0; i < n; i++) {
        if (cars[i]->unk0 != 0) {
            continue;
        }
        x = cars[i]->mapX * D_plyr_D00034[idx].scale;
        y = cars[i]->mapY * D_plyr_D00034[idx].scale;
        x += hw + D_plyr_D00034[idx].x[k] - dw;
        y += hh + D_plyr_D00034[idx].y[k] - dh;
        D_80025C44->texture(0x54D);
        D_plyr_B00050->colors(cars[i]->color, &r, &g, &b);
        D_80025C08->color((u32) r * 0.00392f, (u32) g * 0.00392f, (u32) b * 0.00392f, 0.8f);
        D_80025C44->rect(x, x + w - 1, y, y + h - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    }
    D_80025C20->size(0x37, 1, &w, &h, 0);
    dw = w >> 1;
    dh = h >> 1;
    for (i = 0; i < D_plyr_D000CC; i++) {
        x = D_plyr_B00058[i]->anim->mapX * D_plyr_D00034[idx].scale;
        y = D_plyr_B00058[i]->anim->mapY * D_plyr_D00034[idx].scale;
        x += hw + D_plyr_D00034[idx].x[k] - dw;
        y += hh + D_plyr_D00034[idx].y[k] - dh;
        D_80025C44->texture(0x37);
        D_plyr_B00050->colors(D_plyr_B00058[i]->anim->color, &r, &g, &b);
        D_80025C08->color((u32) r * 0.00392f, (u32) g * 0.00392f, (u32) b * 0.00392f, 0.8f);
        D_80025C44->rect(x, x + w - 1, y, y + h - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    }
}

void func_plyr_05624(s32 i) {
    if (D_80025CF0.unkB8 == 1 || D_80025CF0.unkB8 == 3) {
        func_plyr_05688(i);
    }
    if (D_80025CF0.unkB8 == 2 || D_80025CF0.unkB8 == 3) {
        func_plyr_05C1C(i);
    }
}

void func_plyr_05688(s32 i) {
    Player *p;
    char buf[6][0x100];
    s32 x;
    s32 maxw;
    s32 j;
    s32 ypos;
    f32 spd;
    f32 angle;
    Camera *cam;
    s32 h;
    s32 w;
    s32 pad64;
    s32 y;
    s32 pad5C;
    s32 total;
    s32 lh;
    s32 lines;

    p = D_plyr_B00058[i];
    D_80025C00->set(3);
    D_80025C00->color(0, 0xFF, 0, 0xFF);
    D_80025C00->scale(1.0, 1.0);
    sprintf(buf[0], D_plyr_R00090, p->car->mtx.m[3][0], p->car->mtx.m[3][1], p->car->mtx.m[3][2]);
    spd = p->car->unk984.y;
    angle = p->car->unk990.z;
    if (D_80025CAC != NULL) {
        D_80025CAC->unk20(&spd, &angle);
    }
    D_80025C18->sprintf(buf[1], D_plyr_R000A8, ((spd > 0.0f) ? spd : -spd) * 2.2369363f, spd);
    D_80025C18->sprintf(buf[2], D_plyr_R000BC, p->car->rpm);
    D_80025C18->sprintf(buf[3], D_plyr_R000C8, D_plyr_D00248[p->car->gear], p->car->pos.lat);
    D_80025C18->sprintf(buf[4], D_plyr_R000E0, angle * 57.29578f);
    D_80025C18->sprintf(buf[5], D_plyr_R000F0, p->car->pos.dist);
    maxw = 0;
    lines = 6;
    cam = p->cam;
    if (D_80025CF0.unk18C == 0) {
        lines = 2;
    }
    h = cam->y1 - cam->y0 + 1;
    w = cam->x1 - cam->x0 + 1;
    x = cam->x0 + w * 0.05f;
    y = cam->y0 + h * 0.05f;
    lh = D_80025C00->height();
    total = lines * lh + lines * 3 + 3;
    for (j = 0; j < 6; j++) {
        if (D_80025C00->width(buf[j]) >= maxw) {
            maxw = D_80025C00->width(buf[j]);
        }
    }
    maxw += 6;
    D_80025C44->push();
    D_80025C44->set(0x04820FFF);
    D_80025C44->clear(0x9B7C0000);
    D_80025C34->color(0.0f, 0.0f, 0.0f, 0.4f);
    D_80025C44->texture(0xFFF);
    D_80025C44->rect(x, x + maxw, y, y + total, 0.0f, 2.0f, 0.0f, 2.0f);
    D_80025C44->pop();
    ypos = y + total - lh - 3;
    for (j = 0; j < 6; j++) {
        if (D_80025CF0.unk18C != 0 || j == 0 || j == 5) {
            maxw = lh + 3;
            D_80025C00->print(x + 3, ypos, buf[j]);
            ypos -= maxw;
        }
    }
    if (D_80025CF0.unkEC < p->car->pos.dist) {
        D_80025C00->print(0x8C, 0x78, D_plyr_R00104);
        if (D_plyr_D000EC != 0) {
            D_80025C78->play(&D_plyr_B00098, 0x71, 0x7FFF, D_80025C78->volume() * 0.9f, 0.5f);
            D_plyr_D000EC = 0;
        }
    }
    D_80025C00->draw();
}

// Debug wheel and contact panel. The colour calls outside the contact loop pass integer literals
// (converted at compile time, materialised at each call) and the loop passes 1.0f/0.0f (held in
// two callee-saved float registers for the loop only).
void func_plyr_05C1C(s32 i) {
    Player *p;
    f32 mph;
    Car *car;
    Ids4 ids;
    s32 grip[4];
    s32 hit[4];
    s32 j;
    s32 k;
    s32 ok;
    Contact *c;

    p = D_plyr_B00058[i];
    car = p->car;
    mph = D_80025C04->length(&car->unk984) * 2.2369363f;
    ids = D_plyr_D00254;
    for (j = 0; j < 4; j++) {
        grip[j] = car->wheels[j].unk2;
        hit[j] = 0;
    }
    D_plyr_B0004C->unk40(car);
    ok = 1;
    for (j = 0; j < 4; j++) {
        if (grip[j] == 0) {
            ok = 0;
            break;
        }
    }
    D_80025C34->color(0.2f, 0.2f, 1.2f, 1);
    D_80025C34->rect(0x28, 0xCB, 0x118, 0xD2);
    if (ok) {
        D_80025C34->color(0, 0, 1, 1);
    } else {
        D_80025C34->color(0.6f, 0.6, 0, 0.5f);
    }
    if (mph > 140.0f) {
        mph = 140.0f;
    }
    D_80025C34->rect(0x2A, 0xCD, (s32) (240.0f * mph / 140.0f + 40.0f) - 2, 0xD0);
    D_80025C34->color(0.2f, 0.2f, 0.2f, 1);
    D_80025C34->rect(0x81, 0x1D, 0x91, 0x3B);
    hit[0] = 0;
    hit[1] = 0;
    hit[2] = 0;
    hit[3] = 0;
    for (k = 0; k < car->ncontacts; k++) {
        c = &car->contacts[k];
        for (j = 0; j < 4; j++) {
            if (c->type == ids.s[j]) {
                hit[j] = 1;
            }
        }
        switch (c->type) {
            case 4:
                D_80025C34->color(1.0f, 0.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x89, 0x2C, 0x90, 0x3A);
                continue;
            case 5:
                D_80025C34->color(1.0f, 0.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x82, 0x2C, 0x89, 0x3A);
                continue;
            case 6:
                D_80025C34->color(1.0f, 0.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x89, 0x1E, 0x90, 0x2C);
                continue;
            case 7:
                D_80025C34->color(1.0f, 0.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x82, 0x1E, 0x89, 0x2C);
                continue;
            case 8:
                D_80025C34->color(0.0f, 1.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x89, 0x2C, 0x90, 0x3A);
                continue;
            case 9:
                D_80025C34->color(0.0f, 1.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x82, 0x2C, 0x89, 0x3A);
                continue;
            case 10:
                D_80025C34->color(0.0f, 1.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x89, 0x1E, 0x90, 0x2C);
                continue;
            case 11:
                D_80025C34->color(0.0f, 1.0f, 0.0f, 1.0f);
                D_80025C34->rect(0x82, 0x1E, 0x89, 0x2C);
                continue;
        }
    }
    if (hit[3]) {
        D_80025C34->color(1, 0, 0, 1);
    } else if (grip[3]) {
        D_80025C34->color(0.6f, 0.6, 0, 1);
    } else {
        D_80025C34->color(0, 0, 0, 1);
    }
    D_80025C34->rect(0x82, 0x1E, 0x86, 0x24);
    if (hit[2]) {
        D_80025C34->color(1, 0, 0, 1);
    } else if (grip[2]) {
        D_80025C34->color(0.6f, 0.6f, 0, 1);
    } else {
        D_80025C34->color(0, 0, 0, 1);
    }
    D_80025C34->rect(0x8C, 0x1E, 0x90, 0x24);
    if (hit[1]) {
        D_80025C34->color(1, 0, 0, 1);
    } else if (grip[1]) {
        D_80025C34->color(0.6f, 0.6f, 0, 1);
    } else {
        D_80025C34->color(0, 0, 0, 1);
    }
    D_80025C34->rect(0x83, 0x34, 0x86, 0x3A);
    if (hit[0]) {
        D_80025C34->color(1, 0, 0, 1);
    } else if (grip[0]) {
        D_80025C34->color(0.6f, 0.6f, 0, 1);
    } else {
        D_80025C34->color(0, 0, 0, 1);
    }
    D_80025C34->rect(0x8C, 0x34, 0x90, 0x3A);
    D_80025C00->set(3);
    D_80025C00->color(0, 0xFF, 0xFF, 0xFF);
    D_80025C00->scale(1.0, 1.0);
    for (j = 0; j < 4; j++) {
        D_80025C34->rect(0x8C, 0x34, 0x90, 0x3A);
        D_80025C34->rect(0x83, 0x34, 0x86, 0x3A);
        D_80025C34->rect(0x8C, 0x1E, 0x90, 0x24);
        D_80025C34->rect(0x82, 0x1E, 0x86, 0x24);
        D_80025C00->print(D_plyr_D00264[j], D_plyr_D00274[j], D_plyr_B00050->surface(p->car->wheels[j].surface)->unk18);
    }
    D_80025C00->draw();
    D_plyr_B00050->unk28(p->anim);
}

void func_plyr_06604(Player *p) {
    D_80025C78->stop(&D_plyr_B00078[p->port]);
}

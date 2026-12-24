// selection.o: the front-end selection screens (slct): title and main menus, game mode, car,
// track and option selection, built on menu.o's list menus
#include "common.h"
#include "kernel.h"

#define ARRAY_COUNT_U(arr) (sizeof(arr) / sizeof(arr[0]))

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    f32 v[6];
} Vec6F;

typedef struct {
    char *s[1];
} Lines1;

typedef struct {
    s16 unk0; // selectable
    s16 unk2; // state
    s16 unk4; // callback index
    s16 unk6;
    char *text[3];
} MenuItem; // size = 0x14

typedef struct {
    s16 count;
    s16 unk2;
    s16 cursor;
    s16 unk6;
    MenuItem *items;
} MenuList; // size = 0xC

typedef struct {
    s16 x;
    s16 y;
} MenuPos;

typedef struct Menu {
    /* 0x00 */ s16 nLists;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ struct Menu *parent;
    /* 0x08 */ MenuList *lists;
    /* 0x0C */ MenuPos *pos;
    /* 0x10 */ s16 enter; // callback indices
    /* 0x12 */ s16 draw;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 exit;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 spacing;
    /* 0x20 */ s32 unk20;
} Menu; // size = 0x24

// cam.o's camera, as far as this module uses it
typedef struct {
    /* 0x000 */ s16 chan;
    /* 0x002 */ s16 player;
    /* 0x004 */ s16 x0;
    /* 0x006 */ s16 x1;
    /* 0x008 */ s16 y0;
    /* 0x00A */ s16 y1;
    /* 0x00C */ u8 padC[0xF8 - 0xC];
    /* 0x0F8 */ f32 unkF8;
    /* 0x0FC */ Mtx4F unkFC;
    /* 0x13C */ u8 pad13C[0x1A8 - 0x13C];
    /* 0x1A8 */ Mtx4F mtx;
    /* 0x1E8 */ u8 pad1E8[0x220 - 0x1E8];
    /* 0x220 */ s32 env;
} Camera;

// a controller button and the function that draws its label on the controller screen
typedef struct {
    s32 button;
    void (*draw)(char *label);
} ButtonLabel;

typedef struct {
    s32 unk0[9];
} Rec24; // size = 0x24

// a controller pak file entry
typedef struct {
    s32 size;
    u8 unk4[0xC - 0x4];
    char unkC[5];  // extension
    char unk11[0x13]; // name
} PakFile; // size = 0x24

typedef struct {
    s32 unk0;
    s32 unk4;
} SndHandle; // size = 0x8

typedef struct {
    char name[5][16];
    f32 time[5];
} Records; // size = 0x64

typedef struct {
    /* 0x000 */ Records records[6];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ s32 unk260;
    /* 0x264 */ s32 unk264;
    /* 0x268 */ u8 unk268[9];
    /* 0x271 */ u8 unk271[18];
    /* 0x283 */ u8 pad283;
    /* 0x284 */ s32 unk284[2][9];
    /* 0x2CC */ u8 unk2CC[4];
    /* 0x2D0 */ s32 unk2D0;
    /* 0x2D4 */ s32 unk2D4;
    /* 0x2D8 */ s32 unk2D8;
    /* 0x2DC */ u8 unk2DC;
    /* 0x2DD */ u8 unk2DD;
    /* 0x2DE */ u8 unk2DE;
    /* 0x2DF */ u8 unk2DF;
} SaveData;

typedef struct {
    /* 0x0000 */ u8 pad0[0x8];
    /* 0x0008 */ s32 unk8; // next game state
    /* 0x000C */ s32 unkC;
    /* 0x0010 */ u8 pad10[0x14 - 0x10];
    /* 0x0014 */ s32 unk14;
    /* 0x0018 */ s32 unk18; // music volume
    /* 0x001C */ s32 unk1C; // effects volume
    /* 0x0020 */ s32 unk20; // speech volume
    /* 0x0024 */ s32 unk24; // players
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x44 - 0x2C];
    /* 0x0044 */ s32 unk44; // track
    /* 0x0048 */ u8 pad48[0x7C - 0x48];
    /* 0x007C */ f32 unk7C; // elapsed time
    /* 0x0080 */ f32 unk80; // frame time
    /* 0x0084 */ s16 unk84;
    /* 0x0086 */ u8 pad86[0x9C - 0x86];
    /* 0x009C */ s16 unk9C;
    /* 0x009E */ u8 pad9E[0x138 - 0x9E];
    /* 0x0138 */ struct {
        s16 unk0; // car
        s16 unk2; // colour
        u8 unk4;
        u8 unk5;
    } unk138[2];
    /* 0x0144 */ u8 pad144[0x150 - 0x144];
    /* 0x0150 */ char unk150[16];
    /* 0x0160 */ char unk160[16];
    /* 0x0170 */ s32 unk170;
    /* 0x0174 */ s32 unk174; // language
    /* 0x0178 */ u8 unk178;
    /* 0x0179 */ u8 unk179;
    /* 0x017A */ u8 unk17A;
    /* 0x017B */ u8 unk17B;
    /* 0x017C */ u8 unk17C;
    /* 0x017D */ u8 unk17D;
    /* 0x017E */ u8 unk17E;
    /* 0x017F */ u8 unk17F;
    /* 0x0180 */ s32 unk180;
    /* 0x0184 */ s32 unk184;
    /* 0x0188 */ u8 pad188[0x18C - 0x188];
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x6E9C - 0x190];
    /* 0x6E9C */ s32 unk6E9C;
    /* 0x6EA0 */ u8 pad6EA0[0x6EAA - 0x6EA0];
    /* 0x6EAA */ u8 unk6EAA[4];
    /* 0x6EAE */ s16 unk6EAE;
    /* 0x6EB0 */ u8 pad6EB0[0x6EC0 - 0x6EB0];
    /* 0x6EC0 */ s16 unk6EC0[2][4];
    /* 0x6ED0 */ s16 unk6ED0[2][4];
    /* 0x6EE0 */ u8 pad6EE0[0x6F64 - 0x6EE0];
    /* 0x6F64 */ s32 unk6F64;
    /* 0x6F68 */ s32 unk6F68;
    /* 0x6F6C */ u8 pad6F6C[0x6F70 - 0x6F6C];
    /* 0x6F70 */ s32 unk6F70;
    /* 0x6F74 */ s32 unk6F74; // game mode
    /* 0x6F78 */ u8 pad6F78[0x6F94 - 0x6F78];
    /* 0x6F94 */ s16 unk6F94;
    /* 0x6F96 */ u8 pad6F96[0x6F9A - 0x6F96];
    /* 0x6F9A */ u16 unk6F9A;
    /* 0x6F9C */ s32 unk6F9C;
    /* 0x6FA0 */ u8 pad6FA0[0x6FA4 - 0x6FA0];
    /* 0x6FA4 */ u8 unk6FA4; // cheat options (D_8002CC94 and on)
    /* 0x6FA5 */ u8 unk6FA5;
    /* 0x6FA6 */ u8 unk6FA6;
    /* 0x6FA7 */ u8 unk6FA7;
    /* 0x6FA8 */ u8 unk6FA8;
    /* 0x6FA9 */ u8 unk6FA9;
    /* 0x6FAA */ u8 unk6FAA;
    /* 0x6FAB */ u8 unk6FAB;
    /* 0x6FAC */ u8 unk6FAC;
    /* 0x6FAD */ u8 unk6FAD;
    /* 0x6FAE */ u8 pad6FAE[0x6FB0 - 0x6FAE];
    /* 0x6FB0 */ s32 unk6FB0;
    /* 0x6FB4 */ s32 unk6FB4;
    /* 0x6FB8 */ u16 unk6FB8;
    /* 0x6FBA */ u8 pad6FBA[0x6FBC - 0x6FBA];
    /* 0x6FBC */ s32 unk6FBC;
    /* 0x6FC0 */ Rec24 unk6FC0[4];
    /* 0x7050 */ s32 unk7050[10];
    /* 0x7078 */ u8 pad7078[0x7084 - 0x7078];
    /* 0x7084 */ s32 unk7084; // D_8002CD74
    /* 0x7088 */ s32 unk7088;
    /* 0x708C */ s32 unk708C;
    /* 0x7090 */ s32 unk7090;
    /* 0x7094 */ s32 unk7094; // D_8002CD84
    /* 0x7098 */ s32 unk7098;
    /* 0x709C */ s32 unk709C;
    /* 0x70A0 */ s32 unk70A0;
} GameState;

// interface table of game.o (game), as far as this module uses it
typedef struct {
    void *unk00[0x10 / 4];
    s32 *unk10;
} GameInterface;

// interface table of menuslct.o (menu)
typedef struct {
    void *unk00;
    s32 (*input)(u8 *latch, s16 port, MenuList *list);
    s32 (*button)(s32 port, MenuList *list);
    s32 (*leftRight)(s32 port, Menu *menu);
    void *unk10;
    void (*draw)(Menu *menu, s32);
    s32 (*firstItem)(MenuList *list);
    s32 (*allOn)(u8 *flags, s16 count);
    s32 (*allOff)(u8 *flags, s16 count);
    void (*box)(s32, s32, s32, s32, s32, s32, s32, s32);
    void *unk28[(0x34 - 0x28) / 4];
    void (*slider)(s32 *value, s32 max, s32 step, s32 index, Menu *menu);
    void *unk38[(0x40 - 0x38) / 4];
    void (*text)(s32 x, s32 y, s32 font, s32 r, s32 g, s32 b, s32 a, char *str, s32);
} MenuInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x50 - 0x40) / 4];
    void (*unk50)(s32 r, s32 g, s32 b);
    void *unk54;
    void (*unk58)(s32 x0, s32 x1, s32 y0, s32 y1);
    void *unk5C[(0x74 - 0x5C) / 4];
    void (*unk74)(void);
    void *unk78[(0x84 - 0x78) / 4];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;

// interface table of uvtexanim_rom.o (TANM)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(void);
} TanmInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00;
    void (*unk04)(void);
    s32 (*unk08)(s32 port);
    f32 (*unk0C)(s32 port, s32 axis);
    s32 (*unk10)(s32 port, s32 button);
    void *unk14;
    s32 (*unk18)(s32 port, s32 button);
    void *unk1C[(0x2C - 0x1C) / 4];
    s16 (*unk2C)(s32 port);
    void (*unk30)(void (*)(s32, s32, u16));
    void *unk34;
    s32 (*unk38)(s32 port);
    void (*unk3C)(s32, s32);
    s32 (*unk40)(s32 port, s32 file, PakFile *info);
    s32 (*unk44)(s32 port, s32, s32);
    s32 (*unk48)(s32 port, s32, s32, s32 size, s32 *file);
    void *unk4C;
    s32 (*unk50)(s32 port, s32 *free);
    s32 (*unk54)(s32 port, s32 file, s32, s32 size, void *data);
    s32 (*unk58)(s32 port, s32 file, s32, s32 size, void *data);
    void (*unk5C)(s32 port, s32);
} ContInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void (*unk08)(u8 id);
    void (*unk0C)(u8 id, u8);
    void *unk10[(0x40 - 0x10) / 4];
    void (*unk40)(u8 id, f32);
    void *unk44[(0x50 - 0x44) / 4];
    void (*unk50)(u8 id, s32, s32, s32);
    void (*unk54)(u8 id);
    void *unk58[(0x7C - 0x58) / 4];
    s32 (*unk7C)(void);
} EmitInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32);
    s32 (*unk08)(s32);
    s32 (*unk0C)(s32);
    s32 (*unk10)(s32);
} ScenInterface;

// interface table of uvsprt_rom.o (SPRT)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void (*unk08)(s32 sprite);
    void *unk0C;
    void (*unk10)(s32 sprite);
    s32 (*unk14)(s32 sprite);
    s32 (*unk18)(s32 sprite);
    void (*unk1C)(s32 sprite, ...);
} SprtInterface;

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
    void *unk50[(0x58 - 0x50) / 4];
    void (*ortho)(Mtx4F *m, f32 l, f32 r, f32 b, f32 t);
    void *unk5C[(0x70 - 0x5C) / 4];
    void (*unk70)(void);
    void (*unk74)(Mtx4F *m);
    void *unk78;
    void (*unk7C)(Mtx4F *m);
} FmtxInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*unk04)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*unk0C)(void);
    void *unk10;
    void (*unk14)(void);
    void (*unk18)(void);
    void *unk1C;
    void (*unk20)(void);
} DgeoInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
    void (*unk10)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32 obj, s32, Mtx4F *mtx);
    void *unk28;
    void (*unk2C)(s32 obj, s32);
    void *unk30[(0x3C - 0x30) / 4];
    s32 (*unk3C)(void);
    void (*unk40)(s32 obj);
} DobjInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(void);
} MidiInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00;
    void (*unk04)(s32 font);
    void (*unk08)(f64 sx, f64 sy);
    void (*unk0C)(s32 r, s32 g, s32 b, s32 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*unk18)(char *s);
    s32 (*unk1C)(void);
    void *unk20;
    void (*unk24)(s32 x, s32 y, char *s);
    void (*unk28)(void);
} FontInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
} StrgInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32 flags);
    void (*unk10)(s32 flags);
    void (*unk14)(s32 tex);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void *unk00;
    void (*unk04)(s32, s32, s32 *, s32);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x8 / 4];
    void (*play)(SndHandle *h, s32 id, s32 vol, f32, f32);
    void *unk0C[(0x20 - 0xC) / 4];
    void (*unk20)(s32);
    void (*unk24)(s32);
    void (*unk28)(s32);
    void *unk2C[(0x34 - 0x2C) / 4];
    void (*unk34)(s32);
    void (*unk38)(s32);
    void (*unk3C)(s32);
    void (*unk40)(s32);
    void (*unk44)(s32);
    void *unk48;
    f32 (*unk4C)(void);
    void *unk50[(0xBC - 0x50) / 4];
    s32 (*unkBC)(s32);
    void *unkC0[(0xCC - 0xC0) / 4];
    void (*init)(SndHandle *h);
    void *unkD0[(0xD8 - 0xD0) / 4];
    void (*unkD8)(s32);
    void (*unkDC)(void);
    void (*unkE0)(s32, ...);
    void *unkE4[(0xF4 - 0xE4) / 4];
    void (*unkF4)(u8);
} SndInterface;

// interface table of this module's other helper module (held in D_slct_B0002C)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32, s32 obj, Camera *cam);
    void (*unk08)(s32);
    void *unk0C[(0x14 - 0xC) / 4];
    void (*unk14)(s32 obj, s32 prop, ...);
} B2CInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 env, s32 prop, ...);
    void *unk0C[(0x18 - 0xC) / 4];
    void (*unk18)(s32, s32);
} UenvInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
} TerrInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00;
    Camera *(*unk04)(void);
    void *unk08[(0x20 - 0x8) / 4];
    void (*unk20)(Camera *cam, s32 prop, ...);
    void *unk24;
    void (*unk28)(Camera *cam, Mtx4F *m);
} CammInterface;

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00[0x1C / 4];
    void (*size)(s32 tex, s32, s32 *w, s32 *h, s32);
} TextInterface;

extern MidiInterface *D_80025BE4; // uvcmidi_rom.o
extern ContInterface *D_80025BE8; // uvcont_rom.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern UenvInterface *D_80025BF8; // uvenv_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern SprtInterface *D_80025C14; // uvsprt_rom.o
extern StrgInterface *D_80025C18; // uvstring_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern TextInterface *D_80025C20; // uvtexture_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern DgeoInterface *D_80025C38; // uvdgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern CammInterface *D_80025C7C; // cam.o
// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 layout, Camera **cams);
} ScrnInterface;
extern ScrnInterface *D_80025C88; // scrn.o
extern Camera *D_slct_D00D44[4];
extern Menu *D_slct_D00D54;
extern char *D_slct_D00F18[6][5]; // default record holders' names per track
extern s16 D_slct_D01874[2];
// cheat option menu strings, per language
extern char *D_slct_D01314[3][2];
extern char *D_slct_D0132C[3][8];
extern char *D_slct_D0138C[3][4];
extern char *D_slct_D013BC[3][4];
extern char *D_slct_D013EC[3][9];
extern char *D_slct_D01458[3][7];
extern char *D_slct_D014AC[3][2];
extern char *D_slct_D014C4[3][2];
extern char *D_slct_D014DC[3][4];
extern char *D_slct_D0150C[3][4];
extern char *D_slct_D01614[3][3];
extern char *D_slct_D01638[3][3];
extern char *D_slct_D0165C[3][7];
extern char *D_slct_D016B0[3][5];
extern char *D_slct_D016EC[3][3];
extern char *D_slct_D01710[3][2];
extern char *D_slct_D01728[3][2];
extern char *D_slct_D01740[3][3];
// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32, char *);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
} UguiInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*)(void));
    void *unk20;
    s32 (*unk24)(void);
    u8 *unk28;
} GguiInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    void (*unk104)(s32 panel, char *name, s32 flags, f32 min, f32 max, void *var, s32 *out);
} MiscInterface;

extern UguiInterface *D_80025C64; // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern MiscInterface *D_80025C80; // misc.o
// interface table of replay.o (rply), as far as this module uses it
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s32 player, s32 mask);
    void *unk20[(0x28 - 0x20) / 4];
    s32 (*unk28)(s32 player, s32 mask);
    f32 (*unk2C)(s32 player, s32 axis);
} RplyInterface;

extern RplyInterface *D_80025C90; // replay.o
extern u8 D_8002CD50;

// this module's own interface table, filled in by the entry point
typedef struct {
    void (*unk0)(void);
    void (*unk4)(void);
    void (*unk8)(void);
    void (*unkC)(s32);
} SlctInterface;
extern f32 D_slct_D0191C;
extern ScenInterface *D_80025C84; // scene.o
extern TanmInterface *D_80025C48; // uvtexanim_rom.o
extern GameState D_80025CF0;
extern f32 D_80025D70; // D_80025CF0.unk80, the frame time

extern s16 D_slct_D018B0; // port
extern s16 D_slct_D018B8;
extern s16 D_slct_D018BC;
extern s32 D_slct_D018D8;
extern s32 D_slct_D018DC;
extern s32 D_slct_D018E4;
extern s32 D_slct_D018E8;
typedef union {
    s32 w;
    u8 b[4];
} SlctEmitter;
extern SlctEmitter D_slct_D01854; // emitter
extern s32 D_slct_D01858;
extern MenuItem D_slct_D00254[];
extern u8 D_slct_D018A8; // fade state
extern s16 D_slct_D018AC; // fade level
extern s16 D_8002CC84;
extern u8 D_8002CC9B;
extern char *D_slct_D02288[3][11];
extern char *D_slct_D0153C[][15];
extern char *D_slct_D015F0[][3];
extern s32 D_8002CC64;
extern char *D_slct_D01284[3];
extern s32 D_slct_D02228[13];
extern SaveData D_8002CD98;
extern s32 D_slct_D01928;
extern s32 D_slct_D0192C;
extern s32 D_slct_D0193C;
extern s16 D_slct_D017E4[];
extern s16 D_slct_D017FC[];
extern s16 D_slct_D01808[];
extern s32 D_slct_D018C4;
extern s32 D_slct_D018A4;
extern Menu D_slct_D00DA4;
extern s32 D_8002CFF4;
extern s16 D_slct_D017D0[];
extern s32 D_8002CD40[];
extern ButtonLabel D_slct_D021C0[13];
extern f32 D_slct_D018E0;
extern f32 D_slct_D018D0;
extern Lines1 D_slct_D02324;
extern char *D_slct_D00E7C[3];
extern s32 D_slct_D0225C[11];
extern s32 D_slct_D018C0;
extern u8 D_slct_D01878[];
extern char *D_slct_D012F0[][3];
extern s16 D_slct_D018F4;
extern s16 D_slct_D018F8;
extern s32 D_slct_D018C8;
extern s32 D_slct_D0185C[6];
extern s16 D_slct_D01908;
extern s32 D_slct_D01918;
extern char *D_slct_D00F90[3][4];
extern s8 D_8002D064[];
extern s32 D_8002D01C[2][9];
extern Menu D_slct_D00BC4;
extern char *D_slct_D01260[3];
extern char *D_slct_D0126C[3];
extern char *D_slct_D01278[3];
extern char *D_slct_D00F0C[3];
extern s32 D_slct_D01920;
extern char *D_slct_D00FE4[3];
extern char *D_slct_D00FF0[3];
extern char *D_slct_D00FFC[3];
extern char *D_slct_D01008[3];
extern char *D_slct_D01014[3];
extern s32 D_slct_D018B4;
extern char *D_slct_D00EA0[][9];
extern s32 D_slct_D018CC;
extern s32 D_slct_D018EC;
extern s32 D_slct_D018F0;
extern s32 D_slct_D018FC;
extern f32 D_slct_D01900;
extern s32 D_slct_D01904;
extern char *D_slct_D00FC0[][2];
extern char *D_slct_D011C4[3][4];
extern char *D_slct_D011F4[3];
extern char *D_slct_D01290[3];
extern Vec3F D_slct_D023D4;
extern Vec3F D_slct_D023E0;
extern Vec3F D_slct_D01EE0;
extern Vec3F D_slct_D01EEC;
extern s32 D_slct_D01924;

extern s32 D_8002CFF8; // the save data's button maps (D_8002CD98.unk284)
extern s32 D_slct_D0190C;
extern f32 D_slct_D01910;
extern char *D_slct_D0120C[3];
extern char *D_slct_D01218[3];
extern char *D_slct_D01224[3];
extern char *D_slct_D01230[3];
extern char *D_slct_D0123C[3];
extern char *D_slct_D01248[3];
extern char *D_slct_D01254[3];
extern char *D_slct_D01200[3];
extern char *D_slct_D01764[3];
extern char *D_slct_D01770[3];
extern char *D_slct_D0177C[3];
extern char *D_slct_D01788[3];
extern char *D_slct_D01794[3];
extern char *D_slct_D017A0[3];
extern char *D_slct_D017AC[3];
extern char *D_slct_D017B8[3][2];
extern s32 D_8002CD54[4];
extern s32 D_8002CD64[4];
extern Menu D_slct_D00A5C;
extern void (*D_slct_D01D00[])();
extern Rec24 D_slct_D02130[];
extern s32 D_slct_D01948;
extern s32 D_slct_D01954[][3];
extern s32 D_slct_D0194C;
extern Menu D_slct_D002C8;
extern Menu D_slct_D0087C;
extern Menu D_slct_D00920;
extern s32 D_slct_D01E98[4];
extern s32 D_slct_D01EA8[4];
extern s32 D_slct_D01EB8[4];
extern s32 D_slct_D01EC8[4];
extern s16 D_slct_D0182C[9];
extern s32 D_8002CC8C;
extern s32 D_8002CCB0[2][9]; // button map per player
extern s32 D_slct_D01930;
extern s32 D_slct_D01934;
extern s32 D_slct_D01938;
extern s32 D_slct_D01940;
extern s32 D_slct_D01944;
extern s32 D_slct_D01950;
extern s32 D_8002CD74;
extern s32 D_8002CD78;
extern s32 D_8002CD7C;
extern s32 D_8002CD80;
extern s32 D_8002CD84;
extern s32 D_8002CD88;
extern s32 D_8002CD8C;
extern s32 D_8002CD90;
extern u8 D_8002CC94;
extern u8 D_8002CC95;
extern u8 D_8002CC96;
extern u8 D_8002CC97;
extern u8 D_8002CC98;
extern u8 D_8002CC99;
extern u8 D_8002CC9A;
extern u8 D_8002CC9C;
extern u8 D_8002CC9D;
typedef struct {
    /* 0x00 */ s16 unk0; // connected
    /* 0x02 */ s16 unk2; // port
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ u8 pad8[0x34 - 0x8];
} SlctB40; // size = 0x34
extern Menu D_slct_D00074;
extern Menu D_slct_D001E8;
extern Menu D_slct_D00230;
extern Menu D_slct_D0040C;
extern Menu D_slct_D00618;
extern Menu D_slct_D00674;
extern Menu D_slct_D006F8;
extern Menu D_slct_D007B0;
extern Menu D_slct_D00834;
extern Menu D_slct_D009EC;
extern Menu D_slct_D00AA4;
extern Menu D_slct_D00BC4;
extern Menu D_slct_D00CD8;
extern Menu D_slct_D003C4;
extern Menu D_slct_D00454;
extern Menu D_slct_D00740;
extern Menu D_slct_D008C4;
extern Menu D_slct_D00990;
extern MenuItem D_slct_D00764[];
extern char *D_slct_D00DC8[][4][2];
extern char *D_slct_D00E28[][3];
extern char *D_slct_D00E4C[];
extern char *D_slct_D00E58[][3];
extern s16 D_slct_D01814[];
extern MenuList D_slct_D00978[];
extern MenuList D_slct_D00908[];
extern Menu D_slct_D00B34;
extern Menu D_slct_D00C20;
extern Menu D_slct_D00C7C;
extern Menu D_slct_D00D20;
extern void (*D_slct_D019D8[])(); // menu callbacks, indexed by the menu and item callback fields

// .bss, in ROM order
static u8 D_slct_B00000[8];
static PakFile D_slct_B00008;
static B2CInterface *D_slct_B0002C;
static MenuInterface *D_slct_B00030;
static GameInterface *D_slct_B00034; // game.o
static s32 D_slct_B00038;
static s32 D_slct_B0003C;
static SlctB40 D_slct_B00040[4];
static s32 D_slct_B00110[2][11];
static s32 D_slct_B00168;
static s32 D_slct_B0016C;
static u8 D_slct_B00170;
static s32 D_slct_B00174;
static s32 D_slct_B00178;
static s32 D_slct_B0017C;
static s32 D_slct_B00180;
static s32 D_slct_B00184;
static s32 D_slct_B00188[2];
static u8 D_slct_B00190[4][8]; // button latches per port
static u8 D_slct_B001B0[4];
static s32 D_slct_B001B4;
static Camera **D_slct_B001B8;
static Menu *D_slct_B001BC; // current menu
static Menu *D_slct_B001C0; // previous menu
static s32 D_slct_B001C4;
static void (*D_slct_B001C8)();
static s32 D_slct_B001CC;
static u8 D_slct_B001D0[0x18];
static s32 D_slct_B001E8[8];
static s32 D_slct_B00208[8];
static u8 D_slct_B00228[0x6C];
static u8 D_slct_B00294[4];
static u8 D_slct_B00298[0x10];
static s16 D_slct_B002A8;
static s16 D_slct_B002AA;
static s16 D_slct_B002AC;
static s16 D_slct_B002AE;
static s16 D_slct_B002B0[10];
static s16 D_slct_B002C4;
static s16 D_slct_B002C6;
static s32 D_slct_B002C8;
static s32 D_slct_B002CC;
static s16 D_slct_B002D0[2];
static s16 D_slct_B002D4;
static s16 D_slct_B002D6;
static s16 D_slct_B002D8;
static s16 D_slct_B002DA;
static s16 D_slct_B002DC;
static s16 D_slct_B002DE;
static s32 D_slct_B002E0[3];
static s32 D_slct_B002EC;
static f32 D_slct_B002F0;
static f32 D_slct_B002F4;
static f32 D_slct_B002F8;
static f32 D_slct_B002FC;
static Vec3F D_slct_B00300;
static s32 D_slct_B0030C;
static s32 D_slct_B00310;
static s32 D_slct_B00314;
static s32 D_slct_B00318;
static s32 D_slct_B0031C;
static s32 D_slct_B00320;
static s32 D_slct_B00324;
static s32 D_slct_B00328;
static s32 D_slct_B0032C;
static s32 D_slct_B00330;
static s32 D_slct_B00334;
static s32 D_slct_B00338;
static s32 D_slct_B0033C;

void func_slct_00000(SlctInterface *iface);
void func_slct_000DC(void);
void func_slct_000E4(void);
void func_slct_003DC(void);
void func_slct_00580(s32 x0, s32 y0, s32 x1, s32 y1, s32 r0, s32 g0, s32 b0, s32 r1, s32 g1, s32 b1);
void func_slct_008B0(void);
void func_slct_01570(s32 arg0);
void func_slct_015D4(s32 arg0);
s32 func_slct_016CC(f64 min, f64 max);
void func_slct_017C8(void);
void func_slct_017D0(void);
void func_slct_017D8(void);
void func_slct_017E0(void);
void func_slct_0189C(u8 *value);
void func_slct_01964(s32 *value, s32 min, s32 max);
void func_slct_01A38(s16 *value, s32 min, s32 max);
void func_slct_01B1C(u8 *value, s32 min, s32 max);
void func_slct_01BF4(void);
void func_slct_01D04(void);
void func_slct_01FB0(void);
void func_slct_02254(void);
void func_slct_02588(void);
void func_slct_02994();
void func_slct_02D7C(void);
void func_slct_02D84(void);
void func_slct_02E34(void);
void func_slct_02E98(Menu *menu);
void func_slct_02F30(void);
void func_slct_02F80(void);
void func_slct_02FE4(void);
void func_slct_03050(void);
void func_slct_030E4(void);
void func_slct_0319C(void);
void func_slct_031E8(void);
void func_slct_03220(void);
void func_slct_03254(void);
void func_slct_03284(void);
void func_slct_032BC(void);
void func_slct_032EC(void);
void func_slct_03338(void);
void func_slct_0372C(void);
void func_slct_037F4(void);
void func_slct_0382C(void);
void func_slct_03868(void);
void func_slct_038A4(void);
void func_slct_038E0(void);
void func_slct_0390C(void);
void func_slct_03938(void);
void func_slct_039B0(void);
void func_slct_03A38(void);
void func_slct_03A64(void);
void func_slct_03A9C(void);
void func_slct_03AC8(void);
void func_slct_03B40(void);
void func_slct_03B6C(void);
void func_slct_03BAC(void);
void func_slct_03BEC(void);
void func_slct_03C2C(void);
void func_slct_03CA8(void);
void func_slct_03D24(void);
void func_slct_03DA0(void);
void func_slct_03DE0(void);
void func_slct_03E04(void);
void func_slct_03E28(void);
void func_slct_03E54(void);
void func_slct_03E78(void);
void func_slct_0437C(void);
void func_slct_045F4(void);
void func_slct_04620(void);
void func_slct_0464C(void);
void func_slct_04678(void);
void func_slct_046A4(void);
void func_slct_046D0(void);
void func_slct_046FC(void);
void func_slct_04728(void);
void func_slct_04754(void);
void func_slct_04780(void);
void func_slct_047AC(void);
void func_slct_047D8(void);
void func_slct_04804(void);
void func_slct_04830(void);
void func_slct_0485C(void);
void func_slct_04888(void);
void func_slct_048D8(void);
void func_slct_04A8C(void);
void func_slct_04ACC(void);
void func_slct_04AF8(void);
void func_slct_04B24(void);
void func_slct_04B2C(void);
void func_slct_04C1C(void);
void func_slct_04C24(void);
void func_slct_05078(void);
void func_slct_05140(void);
void func_slct_05644(void);
void func_slct_05CB0(void);
void func_slct_05E38(void);
void func_slct_05F48(void);
void func_slct_060D4(void);
void func_slct_06114(void);
void func_slct_0611C(void);
void func_slct_0626C(void);
void func_slct_062F8();
void func_slct_06924(void);
void func_slct_06DC4(void);
void func_slct_06F78(void);
void func_slct_06F80(void);
void func_slct_0705C();
void func_slct_078D4(void);
void func_slct_07AF8(void);
void func_slct_080D0(void);
void func_slct_081B4(void);
void func_slct_082FC(void);
void func_slct_08304(void);
void func_slct_083DC();
void func_slct_0884C(void);
void func_slct_08B24(void);
void func_slct_08BEC(void);
void func_slct_092F0();
void func_slct_099A0(void);
void func_slct_09C94(void);
void func_slct_09EA4(void);
void func_slct_09FC8(void);
void func_slct_0A104();
void func_slct_0A5E0(void);
void func_slct_0A778(void);
void func_slct_0A820(void);
void func_slct_0B070(void);
void func_slct_0B13C(void);
void func_slct_0B144(void);
void func_slct_0B458(void);
void func_slct_0B52C(void);
void func_slct_0B534(void);
void func_slct_0B600(void);
void func_slct_0B608(void);
void func_slct_0B724(void);
void func_slct_0B74C(void);
void func_slct_0BB14(void);
void func_slct_0BEC8(void);
void func_slct_0BFD0(void);
void func_slct_0BFFC(void);
void func_slct_0C454(void);
void func_slct_0C96C(void);
void func_slct_0CA50(void);
void func_slct_0CAB8(void);
void func_slct_0CAE8(void);
void func_slct_0CB18(void);
void func_slct_0CB50(void);
void func_slct_0CB74(void);
void func_slct_0CB9C(void);
void func_slct_0CBC4(void);
void func_slct_0CBEC(void);
void func_slct_0D134(void);
void func_slct_0D234(void);
void func_slct_0D25C(void);
void func_slct_0D280(void);
void func_slct_0D488(void);
void func_slct_0D514(void);
void func_slct_0D844(s32 arg0);
s32 func_slct_0D8B4(s32 button);
void func_slct_0D98C(void);
void func_slct_0D9F8();
void func_slct_0F0F8(void);
void func_slct_0F248(void);
void func_slct_0F294(void);
s32 func_slct_0F430(s32 arg0);
void func_slct_0F4BC(s32 player);
void func_slct_0F64C(s32 arg0);
void func_slct_0F6E0(void);
void func_slct_0F704(void);
void func_slct_0F9EC(void);
void func_slct_0FDB4();
void func_slct_103CC(void);
void func_slct_1057C(void);
void func_slct_10614(void);
void func_slct_10864(s16 a, s16 b);
void func_slct_10870(s16 a, s16 b);
void func_slct_1087C(void);
void func_slct_10884(void);
char *func_slct_1088C(s32 button);
void func_slct_10AA8(void);
void func_slct_10BD0(s32 x0, s32 x1, s32 y);
void func_slct_10D20(s32 y0, s32 y1, s32 x);
void func_slct_10E78(s32 x, s32 y, char *str);
void func_slct_11038(s32 x, s32 y, char *str);
void func_slct_111B8(char *arg0);
void func_slct_11204(char *arg0);
void func_slct_11250(char *arg0);
void func_slct_1129C(char *arg0);
void func_slct_112D8(char *arg0);
void func_slct_11324(char *arg0);
void func_slct_11370(char *arg0);
void func_slct_113BC(char *arg0);
void func_slct_11408(char *arg0);
void func_slct_11454(char *arg0);
void func_slct_114A0(char *arg0);
void func_slct_114DC(char *arg0);
void func_slct_11528(char *arg0);
void func_slct_11574(char *arg0);
void func_slct_115C0(void);
void func_slct_1162C(void);
void func_slct_116E0(s32 num, s32 den, s32 x, s32 y);
void func_slct_11870(void);
void func_slct_11B9C();
void func_slct_11F40(void);
void func_slct_133E0(s32 i, s32 unused, u16 value);
void func_slct_13418(void);
void func_slct_134F4(void);
void func_slct_1351C(void);
void func_slct_13568(void);
void func_slct_13594(void);
void func_slct_136CC(void);
void func_slct_1378C(void);
void func_slct_137D0(void);
void func_slct_13A88(void);
void func_slct_13DE0(void);
void func_slct_13E1C(void);
void func_slct_13E48(void);
void func_slct_13FA4(void);
void func_slct_13FAC(void);
void func_slct_13FB4(void);
void func_slct_13FBC(void);
void func_slct_13FC4();
void func_slct_146C8(s32 w, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a);
void func_slct_14CEC(void);
void func_slct_14CF4(void);
void func_slct_15040(void);
void func_slct_1532C(void);
void func_slct_155A0(void);
void func_slct_158DC(void);
void func_slct_159FC(void);
void func_slct_15A34(s32 arg0);
void func_slct_15AA0(void);
void func_slct_15AD0(s16 sfx, s32 *flag);
void func_slct_15B90(void);
void func_slct_15BB8(void);
void func_slct_15BE0(s32 arg0);
void func_slct_15C78(void);
void func_slct_15CA0(u32 arg0);
void func_slct_15D48(s32 arg0);
void func_slct_15D9C(void);
void func_slct_15DC4(void);
void func_slct_15DEC(s32 arg0);
void func_slct_15E80(s32 arg0);
void func_slct_15EF4(void);
void func_slct_15FB4(s32 arg0);
void func_slct_16028(void);
void func_slct_162D4(void);
void func_slct_1639C(void);
void func_slct_166CC(void);
void func_slct_16794(f32 x, f32 z, f32 unused, f32 angle, f32 unused2);
void func_slct_168C4(f32 x, f32 z, f32 angle);
void func_slct_16A50(s32 i, s32 arg1);
void func_slct_16ABC(void);
void func_slct_16D94(void);
void func_slct_16E78(void);
void func_slct_16F28(void);
s32 func_slct_16F54(void);
s32 func_slct_16FF4(s32 file);
void func_slct_17240(void);
void func_slct_17268(void);
void func_slct_172B4(void);
void func_slct_177A8(void);
void func_slct_181D0(void);
void func_slct_1843C(void);
void func_slct_1844C();
void func_slct_18800(void);
s32 func_slct_18E98(void);
void func_slct_19020(void);
void func_slct_19038(void);
void func_slct_19084(void);
void func_slct_19194(void);
void func_slct_19384(void);
void func_slct_19AA4(void);
void func_slct_19B78(void);
void func_slct_19B9C(void);
void func_slct_19BC8(void);
void func_slct_19D54(void);
void func_slct_19FB8(void);
void func_slct_1A0CC(void);
void func_slct_1A208(void);
void func_slct_1A210(void);
void func_slct_1A244(void);
void func_slct_1A5BC(s32 x, s32 y, s32 port);
void func_slct_1A7D0(void);
void func_slct_1A960(void);
f32 func_slct_1ABC8(s32 min, s32 sec, s32 hundredths);
void func_slct_1ABFC(void);
void func_slct_1B11C(void);
void func_slct_1B15C(void);
void func_slct_1B19C(void);
void func_slct_1B28C(void);
void func_slct_1B370(void);

// (.rodata starts with the strings of the .data tables defined after func_slct_00580)
void func_slct_00000(SlctInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unk0 = func_slct_000DC;
    iface->unk4 = func_slct_000E4;
    iface->unkC = func_slct_01570;
    iface->unk8 = func_slct_003DC;
#line 1156
    D_slct_B00030 = uvModuleGet('menu');
#line 1163
    func_slct_008B0();
    D_80025C74->unk1C(func_slct_18800);
    D_80025C74->unk10(0);
    if (D_8002CD50 != 0) {
        for (i = 0; i < 2; i++) {
            func_slct_0F4BC(i);
        }
        D_8002CD50 = 0;
    }
}
void func_slct_000DC(void) {
}
void func_slct_000E4(void) {
    if (D_slct_B00178 != 0) {
        if (D_slct_B001C8 != NULL) {
            D_slct_B001C8();
        }
        D_slct_B00178 = 0;
    }
    if (D_slct_B0017C != 0) {
        if (D_slct_B001C8 != NULL) {
            D_slct_B001C8();
        }
        D_slct_B00034 = uvModuleGetLoaded('game');
        *D_slct_B00034->unk10 = D_slct_B00180;
        D_slct_B0017C = 0;
    }
    if (D_slct_B00174 == 3) {
        if (D_slct_B00170 == 0) {
            if (D_slct_B001BC != NULL && D_slct_B001BC != &D_slct_D002C8) D_slct_B001BC->lists->cursor = 0;
            D_slct_B00170 = 1;
            D_slct_B00168 = 320;
            D_slct_B0016C = 0;
        }
        D_slct_B00168 -= 14;
        D_slct_B0016C -= 14;
        if (D_slct_B00168 <= 0) {
            D_slct_B00168 = 0;
            D_slct_B0016C = -320;
            D_slct_B00170 = 0;
            D_slct_B00174 = 0;
        }
    } else if (D_slct_B00174 == 4) {
        if (D_slct_B00170 == 0) {
            D_slct_B00170 = 1;
            D_slct_B00168 = -320;
            D_slct_B0016C = 0;
        }
        D_slct_B00168 += 14;
        D_slct_B0016C += 14;
        if (D_slct_B00168 >= 0) {
            D_slct_B00168 = 0;
            D_slct_B0016C = 320;
            D_slct_B00170 = 0;
            D_slct_B00174 = 0;
        }
    } else {
        switch (D_slct_D018A8) {
            case 2:
                D_slct_D018AC += 20;
                if (D_slct_D018AC >= 255) {
                    D_slct_D018AC = 255;
                    D_slct_D018A8 = 1;
                    if (D_slct_B001C8 != NULL) {
                        D_slct_B001C8();
                    }
                }
                break;
            default:
                D_slct_D018AC -= 20;
                if (D_slct_D018AC <= 0) {
                    D_slct_D018AC = 0;
                    D_slct_D018A8 = 0;
                }
                break;
            case 0:
                if (D_slct_B00170 == 0 && D_slct_D018A8 + (D_slct_D018A8 & 1) * 0 == 0 && D_slct_B001BC != NULL) {
                    D_slct_D019D8[D_slct_B001BC->enter]();
                }
                D_slct_D018E0 += D_80025CF0.unk80 * 10.0f;
                if (D_slct_D018E0 >= 360.0f) {
                    D_slct_D018E0 -= 360.0f;
                }
                break;
        }
    }
}
void func_slct_003DC(void) {
    if (D_slct_B001BC != NULL) {
        D_slct_D019D8[D_slct_B001BC->draw]();
        D_slct_B00030->draw(D_slct_B001BC, 1);
        if (D_slct_B001BC != &D_slct_D00230 && D_slct_B001BC != &D_slct_D00074 && D_slct_B001BC != &D_slct_D001E8 &&
            D_slct_B001BC != &D_slct_D00C20 && D_slct_B001BC != &D_slct_D00C7C && D_slct_B001BC != &D_slct_D00CD8 &&
            D_slct_B001BC != &D_slct_D00DA4) {
            func_slct_16ABC();
            if (D_slct_B001BC != &D_slct_D00D20) {
                func_slct_13FC4();
            } else {
                func_slct_1A244();
            }
        }
        if (D_slct_B001BC == &D_slct_D00920) {
            func_slct_1844C();
        }
        if (D_slct_B001BC == &D_slct_D0087C || D_slct_B001BC == &D_slct_D008C4) {
            func_slct_16D94();
        }
    }
    D_80025C00->unk28();
    if (D_slct_D018A8 != 0) {
        D_slct_B00030->box(0, 240, 320, 0, 0, 0, 0, D_slct_D018AC);
    }
}
void func_slct_00580(s32 x0, s32 y0, s32 x1, s32 y1, s32 r0, s32 g0, s32 b0, s32 r1, s32 g1, s32 b1) {
    Mtx4F proj;
    Mtx4F view;
    Mtx4F saved;
    s32 h;
    s32 w;

    D_80025BDC->unk04((*D_slct_B001B8)->chan, 1, &saved, 0);
    w = D_80025C08->unk88();
    h = D_80025C08->unk84();
    D_80025C08->unk58(0, w, 0, h);
    w = D_80025C08->unk88();
    h = D_80025C08->unk84();
    D_80025BFC->ortho(&proj, 0.0f, w - 1, 0.0f, h - 1);
    D_80025BFC->unk74(&proj);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025BFC->identity(&view);
    D_80025BFC->unk7C(&view);
    D_80025C38->unk0C();
    D_80025C38->unk04(x0, y0, 0, 0, 0, r0, g0, b0, 255);
    D_80025C38->unk04(x0, y1, 0, 0, 0, r1, g1, b1, 255);
    D_80025C38->unk04(x1, y1, 0, 0, 0, r1, g1, b1, 255);
    D_80025C38->unk04(x1, y0, 0, 0, 0, r0, g0, b0, 255);
    D_80025C38->unk20();
    D_80025BFC->unk70();
    D_80025C44->unk54();
    D_80025BFC->unk70();
    D_80025BFC->unk74(&saved);
}






// .data, in ROM order. The string literals of these initialisers open .rodata, in definition
// order (IDO does not merge equal strings); accented letters are the font's stand-in characters
// (")" for an acute e, "@" for an a umlaut and so on).

// menus: each menu's items, list positions and lists precede it
MenuItem D_slct_D00000[5] = {
    { 0, 2, 0x80, 2, { "Start With Saved Data", "Spieldaten laden", "Charger donn)es jeu" } },
    { 0, 2, 0x7E, 2, { "Create New Game", "Neues Spiel starten", "Commencer une nouvelle partie" } },
    { 0, 1, 0xC0, 2, { "Start Game Without Saving", "Spiel ohne Speichern starten", "Commencer la partie sans sauvegarder" } },
    { 0, 2, 0x97, 2, { "Manage Controller Pak", "Controller Pak organisieren", "Gestion cartouche de sauvegarde" } },
    { 0, 2, 0x96, 2, { "Repair Pak", "Controller Pak reparieren", "R)parer cartouche de sauvegarde" } },
};
MenuPos D_slct_D00064[1] = { { 0xA0, 0x64 } };
MenuList D_slct_D00068[1] = { { 5, 0, 0, 0, D_slct_D00000 } };
Menu D_slct_D00074 = { 1, 0, NULL, D_slct_D00068, D_slct_D00064, 0x7A, 0x7B, 0x7C, 0, 1, 4, 1 };
MenuItem D_slct_D00098[16] = {
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
    { 0, 0, 0x9C, 2, { "EMPTY                   ", "LEER            ", "VIDE            " } },
};
MenuPos D_slct_D001D8[1] = { { 0x48, 0xC6 } };
MenuList D_slct_D001DC[1] = { { 0x10, 1, 0, 0, D_slct_D00098 } };
Menu D_slct_D001E8 = { 1, 0, &D_slct_D00074, D_slct_D001DC, D_slct_D001D8, 0x98, 0x99, 0x9A, 0x9B, 0xC, 2, 1 };
MenuItem D_slct_D0020C[1] = {
    { 0, 1, 0x44, 2, { "", "", "" } },
};
MenuPos D_slct_D00220[1] = { { 0, 0xB4 } };
MenuList D_slct_D00224[1] = { { 1, 0, 0, 0, D_slct_D0020C } };
Menu D_slct_D00230 = { 1, 0, NULL, D_slct_D00224, D_slct_D00220, 0x45, 0x46, 0x47, 0x48, 1, 4, 1 };
MenuItem D_slct_D00254[5] = {
    { 0, 1, 4, 1, { "One Player", "Ein Spieler", "Pilote Solo" } },
    { 0, 1, 5, 1, { "Two Player", "Zwei Spieler", "Deux Pilotes" } },
    { 0, 1, 6, 1, { "Beetle Battle", "K@fer-Kampf", "Beetle Bang" } },
    { 0, 1, 8, 0, { "Options", "Optionen", "Options" } },
    { 0, 1, 0x15, 0, { "Records", "Rekorde", "Chronos" } },
};
MenuPos D_slct_D002B8[1] = { { 0x11F, 0x82 } };
MenuList D_slct_D002BC[1] = { { 5, 2, 0, 0, D_slct_D00254 } };
Menu D_slct_D002C8 = { 1, 0, NULL, D_slct_D002BC, D_slct_D002B8, 0x1A, 0x1D, 0x1E, 0x1F, 0, 6, 1 };
MenuItem D_slct_D002EC[10] = {
    { 2, 1, 0x34, 2, { "Speech", "Sprache", "Voix" } },
    { 2, 1, 0x35, 2, { "Effects", "Effekte", "Effets" } },
    { 2, 1, 0x36, 2, { "Music", "Musik", "Musique" } },
    { 1, 1, 0x37, 2, { "Sound", "Sound", "Son" } },
    { 1, 1, 0x3B, 2, { "Display", "Anzeige", "Affichage" } },
    { 1, 1, 0x3A, 2, { "Map", "Karte", "Carte" } },
    { 1, 1, 0x38, 2, { "Speed", "Geschwindigkeit", "Vitesse" } },
    { 1, 1, 0x3C, 2, { "Language", "Sprache", "Langue" } },
    { 0, 1, 9, 2, { "Controller", "Controller", "Manette" } },
    { 0, 2, 0xB, 2, { "Cheats", "Cheats", "Les d)lires" } },
};
MenuPos D_slct_D003B4[1] = { { 0x74, 0xB6 } };
MenuList D_slct_D003B8[1] = { { 0xA, 1, 0, 0, D_slct_D002EC } };
Menu D_slct_D003C4 = { 1, 0, &D_slct_D002C8, D_slct_D003B8, D_slct_D003B4, 0x30, 0x31, 0x32, 0x33, 1, 4, 1 };
MenuItem D_slct_D003E8[1] = {
    { 1, 1, 0x27, 2, { "", "", "" } },
};
MenuPos D_slct_D003FC[1] = { { 0x109, 0x1F } };
MenuList D_slct_D00400[1] = { { 1, 2, 1, 0, D_slct_D003E8 } };
Menu D_slct_D0040C = { 1, 0, &D_slct_D003C4, D_slct_D00400, D_slct_D003FC, 0x4D, 0x4E, 0x29, 0x2A, 0, 6, 1 };
MenuPos D_slct_D00430[1] = { { 0x109, 0x1F } };
MenuItem D_slct_D00434[1] = {
    { 1, 1, 0x53, 2, { "", "", "" } },
};
MenuList D_slct_D00448[1] = { { 1, 2, 1, 0, D_slct_D00434 } };
Menu D_slct_D00454 = { 1, 0, &D_slct_D0040C, D_slct_D00448, D_slct_D00430, 0x4F, 0x50, 0x51, 0x52, 0, 6, 1 };
MenuItem D_slct_D00478[20] = {
    { 1, 1, 0xA7, 2, { "Cheat Type", "Cheat-Typ", "Type Delires" } },
    { 1, 0, 0xA7, 2, { "", "", "" } },
    { 1, 1, 0xA8, 2, { "Number of Ladybugs", "Anzahl der Marienk@fer", "Nombre de Coccinelles" } },
    { 1, 1, 0xA9, 2, { "Ladybug Color Change", "Marienk@fer-Farbe @ndern", "Changement coccinelle" } },
    { 1, 1, 0xAA, 2, { "Health", "Gesundheit", "Caisses de sant)" } },
    { 1, 1, 0xAB, 2, { "Power-ups", "Power-ups", "Bonus" } },
    { 1, 1, 0xAC, 2, { "Time Limit", "Zeit-Limit", "Limite temps" } },
    { 1, 1, 0xAD, 2, { "Radar", "Radar", "Radar" } },
    { 1, 1, 0xAE, 2, { "Damage", "Schaden", "Dommages" } },
    { 1, 1, 0xAF, 2, { "? Mode", "?-Modus", "Mode myst(re?" } },
    { 1, 2, 0xB0, 2, { "Time Attack Bonus Boxes", "Zeitrennen-Bonus", "Bo^tes-bonus ctre montre" } },
    { 1, 2, 0xB1, 2, { "Breakables", "Zerbrechliches", "Destruction voitures" } },
    { 1, 2, 0xB2, 2, { "Environment", "Umgebung", "Environnement" } },
    { 1, 2, 0xB3, 2, { "Cars", "Wagen", "Voitures" } },
    { 1, 2, 0xB4, 2, { "Handicap - Two Player", "Handicap - Zwei Spieler", "Rattrapage - Deux Pilotes" } },
    { 1, 2, 0xB5, 2, { "Color Change", "Farbwechsel", "Autre couleur" } },
    { 1, 2, 0xB6, 2, { "Field of View", "Sichtfeld", "Vue" } },
    { 1, 2, 0xB7, 2, { "Horn", "Hupe", "Klaxon" } },
    { 1, 2, 0xB8, 2, { "Track Music", "Streckenmusik", "Piste musique" } },
    { 1, 2, 0xB9, 2, { "Handbrake power", "Handbremsen-Power", "Frein ` main" } },
};
MenuPos D_slct_D00608[1] = { { 0x32, 0xB4 } };
MenuList D_slct_D0060C[1] = { { 0x14, 1, 0, 0, D_slct_D00478 } };
Menu D_slct_D00618 = { 1, 0, &D_slct_D003C4, D_slct_D0060C, D_slct_D00608, 0xA5, 0xA6, 0xA3, 0xA4, 0xB, 3, 1 };
MenuItem D_slct_D0063C[2] = {
    { 0, 1, 0x11, 1, { "Single Race", "Einzelrennen", "Simple Course" } },
    { 0, 1, 0xC, 1, { "Championship", "Meisterschaft", "Championnat" } },
};
MenuPos D_slct_D00664[1] = { { 0x11F, 0x38 } };
MenuList D_slct_D00668[1] = { { 2, 2, 0, 0, D_slct_D0063C } };
Menu D_slct_D00674 = { 1, 0, &D_slct_D002C8, D_slct_D00668, D_slct_D00664, 0x55, 0x56, 0x57, 0x58, 0, 6, 1 };
MenuItem D_slct_D00698[4] = {
    { 0, 1, 0x88, 1, { "Novice", "Anf@nger", "Espoir" } },
    { 0, 1, 0x89, 1, { "Advanced", "Fortgeschr.", "Expert" } },
    { 0, 1, 0x8A, 1, { "Professional", "Profi", "Professionnel" } },
    { 0, 2, 0x8B, 1, { "Bonus", "Bonus", "Bonus" } },
};
MenuPos D_slct_D006E8[1] = { { 0x11F, 0x51 } };
MenuList D_slct_D006EC[1] = { { 4, 2, 0, 0, D_slct_D00698 } };
Menu D_slct_D006F8 = { 1, 0, &D_slct_D00674, D_slct_D006EC, D_slct_D006E8, 0x59, 0x5A, 0x8C, 0x8D, 0, 6, 1 };
MenuItem D_slct_D0071C[1] = {
    { 1, 1, 0, 2, { "", "", "" } },
};
MenuPos D_slct_D00730[1] = { { 0x6E, 0x96 } };
MenuList D_slct_D00734[1] = { { 1, 0, 0, 0, D_slct_D0071C } };
Menu D_slct_D00740 = { 1, 0, &D_slct_D006F8, D_slct_D00734, D_slct_D00730, 0x49, 0x4A, 0x4B, 0x4C, 1, 4, 1 };
MenuItem D_slct_D00764[3] = {
    { 0, 1, 0x69, 1, { "Full Grid", "Komplettes Feld", "Tous" } },
    { 0, 2, 0x6A, 1, { "Duel", "Zweikampf", "Duel" } },
    { 0, 1, 0x6B, 1, { "Time Attack", "Zeit-Rennen", "Contre la montre" } },
};
MenuPos D_slct_D007A0[1] = { { 0x11F, 0x51 } };
MenuList D_slct_D007A4[1] = { { 3, 2, 0, 0, D_slct_D00764 } };
Menu D_slct_D007B0 = { 1, 0, &D_slct_D00674, D_slct_D007A4, D_slct_D007A0, 0x5B, 0x5C, 0x66, 0x67, 0, 6, 1 };
MenuItem D_slct_D007D4[4] = {
    { 0, 1, 0x6C, 1, { "Easy", "Einfach", "Facile" } },
    { 0, 1, 0x6D, 1, { "Medium", "Mittel", "Moyen" } },
    { 0, 1, 0x6E, 1, { "Hard", "Schwierig", "Difficile" } },
    { 0, 2, 0x6F, 1, { "Expert", "Experte", "Expert" } },
};
MenuPos D_slct_D00824[1] = { { 0x11F, 0x51 } };
MenuList D_slct_D00828[1] = { { 4, 2, 0, 0, D_slct_D007D4 } };
Menu D_slct_D00834 = { 1, 0, &D_slct_D007B0, D_slct_D00828, D_slct_D00824, 0x5D, 0x5E, 0x5F, 0x60, 0, 6, 1 };
MenuItem D_slct_D00858[1] = {
    { 1, 1, 0x2E, 1, { "Track", "Strecke", "Circuit" } },
};
MenuPos D_slct_D0086C[1] = { { 0x109, 0x1F } };
MenuList D_slct_D00870[1] = { { 1, 2, 0, 0, D_slct_D00858 } };
Menu D_slct_D0087C = { 1, 0, &D_slct_D00834, D_slct_D00870, D_slct_D0086C, 0x18, 0x2B, 0x2C, 0x2D, 0, 6, 1 };
MenuItem D_slct_D008A0[1] = {
    { 1, 1, 0x61, 2, { "Track", "Strecke", "Circuit" } },
};
MenuPos D_slct_D008B4[1] = { { 0x109, 0x1F } };
MenuList D_slct_D008B8[1] = { { 1, 2, 0, 0, D_slct_D008A0 } };
Menu D_slct_D008C4 = { 1, 0, &D_slct_D002C8, D_slct_D008B8, D_slct_D008B4, 0x19, 0x63, 0x62, 0x64, 0, 6, 1 };
MenuItem D_slct_D008E8[1] = {
    { 1, 1, 0x23, 1, { "Car", "Wagen", "Voiture" } },
};
MenuPos D_slct_D008FC[3] = { { 0x107, 0x50 }, { 0x107, 0x8C }, { 0x107, 0x50 } };
MenuList D_slct_D00908[2] = { { 1, 2, 0, 0, D_slct_D008E8 }, { 1, 2, 0, 0, D_slct_D008E8 } };
Menu D_slct_D00920 = { 2, 0, &D_slct_D002C8, D_slct_D00908, D_slct_D008FC, 0x1B, 0x20, 0x21, 0x22, 0, 6, 1 };
MenuItem D_slct_D00944[2] = {
    { 0, 1, 0x74, 1, { "Automatic", "Automatik", "Automatique" } },
    { 0, 1, 0x75, 1, { "Manual", "Schaltung", "Manuelle" } },
};
MenuPos D_slct_D0096C[3] = { { 0x11F, 0x46 }, { 0x11F, 0xB4 }, { 0x11F, 0x46 } };
MenuList D_slct_D00978[2] = { { 2, 2, 0, 0, D_slct_D00944 }, { 2, 2, 0, 0, D_slct_D00944 } };
Menu D_slct_D00990 = { 2, 0, &D_slct_D00920, D_slct_D00978, D_slct_D0096C, 0x1C, 0x73, 0x70, 0x71, 0, 6, 1 };
MenuItem D_slct_D009B4[2] = {
    { 0, 0, 0, 2, { "PAINT SHOP", "G PAINT SHOP", "F PAINT SHOP" } },
    { 0, 1, 2, 2, { "RACE", "G RACE", "COURSE" } },
};
MenuPos D_slct_D009DC[1] = { { 0x3C, 0x8C } };
MenuList D_slct_D009E0[1] = { { 2, 1, 0, 0, D_slct_D009B4 } };
Menu D_slct_D009EC = { 1, 0, &D_slct_D00920, D_slct_D009E0, D_slct_D009DC, 0x18, 0, 0, 0, 1, 4, 1 };
MenuItem D_slct_D00A10[3] = {
    { 0, 1, 0x41, 1, { "Two Player", "Zwei Spieler", "Deux pilotes" } },
    { 0, 0, 0x42, 1, { "Three Player", "Drei Spieler", "Trois pilotes" } },
    { 0, 0, 0x43, 1, { "Four Player", "Vier Spieler", "Quatre pilotes" } },
};
MenuPos D_slct_D00A4C[1] = { { 0x11F, 0x51 } };
MenuList D_slct_D00A50[1] = { { 3, 2, 0, 0, D_slct_D00A10 } };
Menu D_slct_D00A5C = { 1, 0, &D_slct_D002C8, D_slct_D00A50, D_slct_D00A4C, 0x78, 0x79, 0x76, 0x77, 0, 6, 1 };
MenuItem D_slct_D00A80[1] = {
    { 1, 1, 0x40, 1, { "                ", "", "" } },
};
MenuPos D_slct_D00A94[1] = { { 0x41, 0x6D } };
MenuList D_slct_D00A98[1] = { { 1, 1, 0, 0, D_slct_D00A80 } };
Menu D_slct_D00AA4 = { 1, 0, &D_slct_D00A5C, D_slct_D00A98, D_slct_D00A94, 0x18, 0x3D, 0x3E, 0x3F, 0, 6, 1 };
// a menu nothing refers to
MenuItem D_slct_D00AC8[1] = {
    { 0, 1, 0, 2, { "", "", "" } },
};
MenuPos D_slct_D00ADC[1] = { { 0xA0, 0xB4 } };
MenuList D_slct_D00AE0[1] = { { 1, 0, 0, 0, D_slct_D00AC8 } };
Menu D_slct_D00AEC = { 1, 0, NULL, D_slct_D00AE0, D_slct_D00ADC, 0x18, 0x8E, 0x8F, 0x90, 1, 4, 1 };
MenuItem D_slct_D00B10[1] = {
    { 0, 1, 0x84, 2, { "", "", "" } },
};
MenuPos D_slct_D00B24[1] = { { 0x28, 0xB4 } };
MenuList D_slct_D00B28[1] = { { 1, 1, 0, 0, D_slct_D00B10 } };
Menu D_slct_D00B34 = { 1, 0, NULL, D_slct_D00B28, D_slct_D00B24, 0x17, 0x82, 0x83, 0, 1, 4, 1 };
// a menu nothing refers to
MenuItem D_slct_D00B58[1] = {
    { 0, 1, 0x85, 2, { "", "", "" } },
};
MenuPos D_slct_D00B6C[1] = { { 0x28, 0xB4 } };
MenuList D_slct_D00B70[1] = { { 1, 1, 0, 0, D_slct_D00B58 } };
Menu D_slct_D00B7C = { 1, 0, NULL, D_slct_D00B70, D_slct_D00B6C, 0x1A, 0x86, 0x87, 0, 1, 4, 1 };
MenuItem D_slct_D00BA0[1] = {
    { 1, 1, 0x24, 1, { "                ", "                ", "                " } },
};
MenuPos D_slct_D00BB4[1] = { { 0x41, 0x6D } };
MenuList D_slct_D00BB8[1] = { { 1, 1, 0, 0, D_slct_D00BA0 } };
Menu D_slct_D00BC4 = { 1, 0, &D_slct_D00AA4, D_slct_D00BB8, D_slct_D00BB4, 0x92, 0x93, 0x94, 0x95, 0, 6, 1 };
MenuItem D_slct_D00BE8[2] = {
    { 0, 1, 0x80, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 0xA2, 2, { "No", "Nein", "Non" } },
};
MenuPos D_slct_D00C10[1] = { { 0xA0, 0x64 } };
MenuList D_slct_D00C14[1] = { { 2, 0, 0, 0, D_slct_D00BE8 } };
Menu D_slct_D00C20 = { 1, 0, NULL, D_slct_D00C14, D_slct_D00C10, 0x9E, 0x9F, 0xA0, 0xA1, 1, 4, 1 };
MenuItem D_slct_D00C44[2] = {
    { 0, 1, 0x7F, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 0xA2, 2, { "No", "Nein", "Non" } },
};
MenuPos D_slct_D00C6C[1] = { { 0xA0, 0x64 } };
MenuList D_slct_D00C70[1] = { { 2, 0, 1, 0, D_slct_D00C44 } };
Menu D_slct_D00C7C = { 1, 0, NULL, D_slct_D00C70, D_slct_D00C6C, 0x9E, 0x9F, 0xA0, 0xA1, 1, 4, 1 };
MenuItem D_slct_D00CA0[2] = {
    { 0, 1, 0x81, 2, { "Yes", "Ja", "Oui" } },
    { 0, 1, 0xA2, 2, { "No", "Nein", "Non" } },
};
MenuPos D_slct_D00CC8[1] = { { 0xA0, 0x64 } };
MenuList D_slct_D00CCC[1] = { { 2, 0, 1, 0, D_slct_D00CA0 } };
Menu D_slct_D00CD8 = { 1, 0, NULL, D_slct_D00CCC, D_slct_D00CC8, 0xC1, 0xC2, 0, 0, 1, 4, 1 };
// an item nothing refers to (the list below shows D_slct_D00B10)
MenuItem D_slct_D00CFC[1] = {
    { 0, 1, 0x14, 2, { "", "", "" } },
};
MenuPos D_slct_D00D10[1] = { { 0x28, 0xB4 } };
MenuList D_slct_D00D14[1] = { { 1, 1, 0, 0, D_slct_D00B10 } };
Menu D_slct_D00D20 = { 1, 0, &D_slct_D00BC4, D_slct_D00D14, D_slct_D00D10, 0xC3, 0xBB, 0xBC, 0xBD, 1, 4, 1 };
Camera *D_slct_D00D44[4] = { NULL, NULL, NULL, NULL };
Menu *D_slct_D00D54 = &D_slct_D00074;
MenuItem D_slct_D00D58[3] = {
    { 0, 1, 0xC4, 2, { "English", "English", "English" } },
    { 0, 1, 0xC4, 2, { "Deutsch", "Deutsch", "Deutsch" } },
    { 0, 1, 0xC4, 2, { "Fran*ais", "Fran*ais", "Fran*ais" } },
};
MenuPos D_slct_D00D94[1] = { { 0xA0, 0x82 } };
MenuList D_slct_D00D98[1] = { { 3, 0, 0, 0, D_slct_D00D58 } };
Menu D_slct_D00DA4 = { 1, 0, NULL, D_slct_D00D98, D_slct_D00D94, 0xC7, 0xC8, 0xC9, 0, 1, 4, 1 };

// option values, per language
char *D_slct_D00DC8[3][4][2] = {
    {
        { "Mono", "Stereo" },
        { "On", "Off" },
        { "On", "Off" },
        { "MPH", "KMH" },
    },
    {
        { "Mono", "Stereo" },
        { "Ein", "Aus" },
        { "Ein", "Aus" },
        { "MPH", "KM/H" },
    },
    {
        { "Mono", "St)r)o" },
        { "Avec", "Sans" },
        { "Avec", "Sans" },
        { "MPH", "KM/H" },
    },
};
char *D_slct_D00E28[3][3] = {
    { "Off", "Zoom", "Full" },
    { "Aus", "Zoom", "Voll" },
    { "Sans", "Zoom", "Totalit)" },
};
char *D_slct_D00E4C[3] = { "English", "Deutsch", "Fran*ais" };
char *D_slct_D00E58[3][3] = {
    { "Audio", "Graphics", "Setup" },
    { "Audio", "Grafik", "Setup" },
    { "Audio", "Graphismes", "D)finir" },
};
char *D_slct_D00E7C[3] = { "Press Start", "Start Dr$cken", "Bouton Start" };
char *D_slct_D00E88[3] = { "Distance", "Entfernung", "Distance" }; // unreferenced
char *D_slct_D00E94[3] = { "Difficulty", "Schwierigkeitslevel", "Pilotage" }; // unreferenced
// track names
char *D_slct_D00EA0[3][9] = {
    { "Airport", "Parkade", "Stadium", "Castle", "Ice Flows", "Volcano", "Dunes", "Rooftops", "Woods" },
    { "Flughafen", "Parkhaus", "Stadion", "Schlo]", "Eisschollen", "Vulkan", "D$nen", "D@cher", "W@lder" },
    { "A)roport", "Parking", "Stade", "Ch~teau", "Banquise", "Volcan", "Dunes", "Toits", "For%t" },
};
char *D_slct_D00F0C[3] = { "EMPTY", "LEER", "VIDE" };
char *D_slct_D00F18[6][5] = {
    { "SCOTT", "JACKSON", "BROOKE", "HANNO", "SERENA" },
    { "ICEWOMAN", "MARK B", "BEN", "HOWARD", "FRANK" },
    { "DAVE K", "RAY", "LEWIS", "B4 YOU", "ROBERT" },
    { "SHAWN", "DAVE W", "U WISH", "SAM", "CHRIS" },
    { "BOB", "AVI", "RICHMOND", "DREW", "2A DIME" },
    { "GALIS", "EARL", "GARY", "OUTATIME", "KINGDEEZ" },
};
// controller configuration names
char *D_slct_D00F90[3][4] = {
    { "Standard", "Trigger", "Wheel", "Custom" },
    { "Standard", "Schiessw$tig", "Rad", "Individuell" },
    { "Standard", "Sympa", "Volant", "Personnaliser" },
};
char *D_slct_D00FC0[3][2] = {
    { "Accept", "Reset" },
    { "Best@tigen", "Zur$cksetzen" },
    { "Valider", "Par d)faut" },
};
char *D_slct_D00FD8[3] = { "None", "Keine", "Aucun" }; // unreferenced
// screen messages, per language
char *D_slct_D00FE4[3] = { "If Rumble Paks are to be used,", "Wenn Sie ein Rumble Pak", "Si vous devez utiliser" };
char *D_slct_D00FF0[3] = { "please insert them into the", "verwenden m#chten, stecken Sie", "des Rumble Paks," };
char *D_slct_D00FFC[3] = { "Controllers now.", "es bitte in einen Controller ein.", "ins)rez-les maintenant." };
char *D_slct_D01008[3] = { "Press A Button or Start Button", "Dr$cken Sie A oder Start,", "Bouton A ou bouton Start" };
char *D_slct_D01014[3] = { "to continue.", "um fortzufahren.", "pour continuer." };
char *D_slct_D01020[3] = { "Loading game data. Please wait.", "Spieldaten werden geladen. Bitte warten.", "Chargement des donn)es du jeu. Attendez." };
char *D_slct_D0102C[3] = { "Game data successfully loaded.", "Spieldaten erfolgreich geladen.", "Le chargement des donn)es du jeu a r)ussi." };
char *D_slct_D01038[3] = { "Error loading game data.", "Fehler beim Laden der Spieldaten.", "Erreur lors du chargement des donn)es." };
char *D_slct_D01044[3] = { "Creating game note. Please wait.", "Spieldaten werden erstellt. Bitte warten.", "Cr)ation d'une note de jeu. Attendez." };
char *D_slct_D01050[3] = { "Game note successfully created.", "Spieldaten erfolgreich erstellt.", "La cr)ation d'une note de jeu a r)ussi." };
char *D_slct_D0105C[3] = { "Error creating game note.", "Fehler beim Erstellen der Spieldaten.", "Erreur lors de la cr)ation d'une note de jeu." };
char *D_slct_D01068[3] = { "Attempting repair. Please wait.", "Reparaturversuch. Bitte warten.", "Tentative de r)paration. Attendez." };
char *D_slct_D01074[3] = { "Controller Pak successfully repaired.", "Controller Pak erfolgreich repariert.", "R)paration cartouche sauvegarde r)ussi." };
char *D_slct_D01080[3] = { "Failed to repair Controller Pak.", "Controller Pak konnte nicht repariert werden.", "Echec r)paration cartouche de sauvegarde." };
char *D_slct_D0108C[3] = { "No Controller Pak present.", "Kein Controller Pak vorhanden.", "Aucune cartouche de sauvegarde d)tect)e." };
char *D_slct_D01098[3] = { "Please connect the Controller Pak", "Bitte legen Sie ein Controller Pak ein,", "Ins)rez la cartouche de sauvegarde pour" };
char *D_slct_D010A4[3] = { "to load or save game data.", "um Spieldaten zu laden oder zu speichern.", "charger ou sauvegarder des donn)es." };
char *D_slct_D010B0[3] = { "Controller Pak detected.", "Controller Pak gefunden.", "Cartouche de sauvegarde d)tect)e." };
char *D_slct_D010BC[3] = { "Controller Pak detected.", "Controller Pak gefunden. Beetle ", "Cartouche de sauvegarde d)tect)e." };
char *D_slct_D010C8[3] = { "A Beetle Adventure Racing note exists.", "Adventure Racing-Daten existieren.", "Une note de jeu Beetle Adventure Racing existe." };
char *D_slct_D010D4[3] = { "There are not enough free notes on", "Auf dem Controller Pak sind nicht", "Le nombre de notes de jeu libres dans" };
char *D_slct_D010E0[3] = { "the Controller Pak to create the", "gen$gend freie Seiten, um Daten zum", "la cartouche de sauvegarde est insuffisant" };
char *D_slct_D010EC[3] = { "Beetle Adventure Racing game note.", "Beetle Adventure Racing-Spiel zu erzeugen.", "pour cr)er une note de jeu pour Beetle Adventure" };
char *D_slct_D010F8[3] = { "This game requires 4 pages.", "F$r dieses Spiel werden 4 Seiten ben#tigt.", "Racing.  Cette partie n)cessite 4 pages." };
char *D_slct_D01104[3] = { "There are not enough free pages on", "Auf dem Controller Pak sind nicht", "Le nombre de pages disponibles sur cette" };
char *D_slct_D01110[3] = { "the Controller Pak to create the", "gen$gend freie Seiten, um Daten zum", "cartouche de sauvegarde est insuffisant pour" };
char *D_slct_D0111C[3] = { "Beetle Adventure Racing game note.", "Beetle Adventure Racing-Spiel zu erzeugen.", "cr)er une note de jeu pour Beetle Adventure" };
char *D_slct_D01128[3] = { "This game requires 4 pages.", "F$r dieses Spiel werden 4 Seiten ben#tigt.", "Racing.  Cette partie n)cessite 4 pages." };
char *D_slct_D01134[3] = { "The Controller Pak is damaged", "Das Controller Pak ist besch@digt oder", "La cartouche de sauvegarde est endommag)e" };
char *D_slct_D01140[3] = { "or corrupted.  Try reconnecting", "zerst#rt. Versuchen Sie, das Controller", "ou corrompue. Ins)rez ` nouveau la cartouche de" };
char *D_slct_D0114C[3] = { "Controller Pak or select", "Pak erneut anzuschlie]en, oder w@hlen", "sauvegarde ou s)lectionnez l'option R)parer" };
char *D_slct_D01158[3] = { "Repair Pak from the menu.", "Sie Controller Pak reparieren aus dem Men$.", "cartouche de sauvegarde dans le menu." };
char *D_slct_D01164[3] = { "A new Controller Pak has been inserted.", "Ein neues Controller Pak wurde eingelegt.", "Une nouvelle cartouche de sauvegarde a )t) ins)r)e." };
char *D_slct_D01170[3] = { "This Controller Pak will be used.", "Das Controller Pak wird verwendet.", "Cette cartouche de sauvegarde sera utilis)e." };
char *D_slct_D0117C[3] = { "A peripheral device other than a", "Ein anderes Peripherieger@t als ein", "Un p)riph)rique autre que la cartouche" };
char *D_slct_D01188[3] = { "Controller Pak has been detected.", "Controller Pak wurde entdeckt.", "de sauvegarde a )t) d)tect)." };
char *D_slct_D01194[3] = { "Please insert the Controller Pak", "Bitte legen Sie ein Controller Pak ein,", "Ins)rez la cartouche de sauvegarde pour" };
char *D_slct_D011A0[3] = { "to load or save game data.", "um Spieldaten zu laden oder zu speichern.", "charger ou sauvegarder les donn)es du jeu." };
char *D_slct_D011AC[3] = { "The Controller is not fully inserted.", "Der Controller ist nicht vollst@ndig angeschlossen.", "La manette n'est pas ins)r)e correctement." };
char *D_slct_D011B8[3] = { "Please reinsert the Controller.", "Bitte schlie]en Sie den Controller erneut an.", "R)ins)rez la manette." };
char *D_slct_D011C4[3][4] = {
    { "Player 1", "Player 2", "Player 3", "Player 4" },
    { "Spieler 1", "Spieler 2", "Spieler 3", "Spieler 4" },
    { "Pilote 1", "Pilote 2", "Pilote 3", "Pilote 4" },
};
char *D_slct_D011F4[3] = { "Ready", "Bereit", "Pr%t" };
char *D_slct_D01200[3] = { "NO VALID CONTROLLER PAK", "KEIN CONTROLLER PAK", "AUCUNE CARTOUCHE DE SAUVEGARDE" };
char *D_slct_D0120C[3] = { "Creating game note. Please wait.", "Spieldaten werden erstellt. Bitte warten.", "Cr)ation d'une note de jeu. Attendez." };
char *D_slct_D01218[3] = { "Game note successfully created.", "Spieldaten erfolgreich erstellt.", "La cr)ation d'une note de jeu a r)ussi." };
char *D_slct_D01224[3] = { "Error creating game note.", "Fehler beim Erstellen der Spieldaten.", "Erreur lors de la cr)ation d'une note de jeu." };
char *D_slct_D01230[3] = { "Warning!", "Achtung!", "Attention!" };
char *D_slct_D0123C[3] = { "Creating a new game will delete an", "Wenn Sie ein neues Spiel starten, werden", "Si vous commencez une nouvelle partie," };
char *D_slct_D01248[3] = { "existing Beetle Adventure Racing note.", "bestehende Beetle Adventure Racing-Daten", "vous supprimerez la note de jeu Beetle Adventure" };
char *D_slct_D01254[3] = { "Are you sure you want to do this?", "gel#scht.  Sind Sie sicher, da] Sie das m#chten?", "Racing existante.  Confirmer votre choix ?" };
char *D_slct_D01260[3] = { "You will be unable to save any", "Sie k#nnen w@hrend Ihres Spiels", "Vous ne pourrez pas sauvegarder les" };
char *D_slct_D0126C[3] = { "progress made during your game.", "keine Fortschritte speichern.", "progressions r)alis)es en cours de partie." };
char *D_slct_D01278[3] = { "Continue?", "Sind Sie sicher?", "Confirmer ?" };
char *D_slct_D01284[3] = { "PLAYER 1", "SPIELER 1", "PILOTE 1" };
char *D_slct_D01290[3] = { "Up or down changes color", "Farbe wechseln mit Aufw./Abw.", "Haut ou Bas : changer couleur" };
// unreferenced
char *D_slct_D0129C[3][6] = {
    { "Novice", "Novice", "Advanced", "Advanced", "Pro", "Pro" },
    { "Anf@nger", "Anf@nger", "Fortgeschrittener", "Fortgeschrittener", "Profi", "Profi" },
    { "Espoir", "Espoir", "Confirm)", "Confirm)", "Pro", "Pro" },
};
char *D_slct_D012E4[3] = { "Miles", "Meilen", "Kilom(tres" }; // unreferenced
// name entry keys
char *D_slct_D012F0[3][3] = {
    { "Delete", "Space", "Enter" },
    { "L#schen", "Leerzeichen", "Enter" },
    { "Supprimer", "Espace", "Entr)e" },
};
// cheat option values
char *D_slct_D01314[3][2] = {
    { "Beetle Battle", "Single Race" },
    { "K@fer-Kampf", "Einzelrennen" },
    { "Beetle Bang", "Simple Course" },
};
char *D_slct_D0132C[3][8] = {
    { "Normal", "1", "2", "3", "4", "5", "6", "Power-ups Only" },
    { "Normal", "1", "2", "3", "4", "5", "6", "Nur Power-ups " },
    { "Par d)faut", "1", "2", "3", "4", "5", "6", "Bonus" },
};
char *D_slct_D0138C[3][4] = {
    { "Normal", "Slow", "Fast", "Insane" },
    { "Normal", "Langsam", "Schnell", "Wahnsinnig" },
    { "Par d)faut", "Lent", "Rapide", "M)ga rapide" },
};
char *D_slct_D013BC[3][4] = {
    { "Normal", "Good only", "Bad only", "Off" },
    { "Normal", "Gut", "Schlecht", "Aus" },
    { "Par d)faut", "R)parations", "Virus", "Sans" },
};
char *D_slct_D013EC[3][9] = {
    { "Normal", "Mines", "Rockets", "Stealer", "Nitros", "?", "Health", "Invincible", "Off" },
    { "Normal", "Minen", "Raketen", "R@uber", "Geschwindigkeitsschub", "?", "Gesundheit", "Unbesiegbar", "Aus" },
    { "Par d)faut", "Mines", "Missiles", "Voleurs", "Acc)l)ration", "?", "R)paration", "Invincibilit)", "Sans" },
};
char *D_slct_D01458[3][7] = {
    { "Off", "1 Minute", "2 Minutes", "3 Minutes", "4 Minutes", "5 Minutes", "6 Minutes" },
    { "Aus", "1 Minute", "2 Minutes", "3 Minutes", "4 Minutes", "5 Minutes", "6 Minutes" },
    { "Sans", "1 Minute", "2 Minutes", "3 Minutes", "4 Minutes", "5 Minutes", "6 Minutes" },
};
char *D_slct_D014AC[3][2] = {
    { "On", "Off" },
    { "Ein", "Aus" },
    { "Avec", "Sans" },
};
char *D_slct_D014C4[3][2] = {
    { "Off", "On" },
    { "Aus", "Ein" },
    { "Sans", "Avec" },
};
char *D_slct_D014DC[3][4] = {
    { "Normal", "Half", "Double", "Triple" },
    { "Normal", "Halb", "Doppelt", "Dreifach" },
    { "Par d)faut", "1/2", "x2", "x3" },
};
char *D_slct_D0150C[3][4] = {
    { "Normal", "Fog", "Flip", "Fish Eye" },
    { "Normal", "Nebel", "Umgekehrt", "Fischauge" },
    { "Par d)faut", "Brouillard", "Invers)", "Fish-eye" },
};
// controller button names
char *D_slct_D0153C[3][15] = {
    { "Left Button", "Control Pad Up", "Control Pad Left", "Control Pad Down", "Control Pad Right", "Z Button", "Left C", "Right Button", "Top C", "Right C", "Bottom C", "A Button", "B Button", "Start Button", "Control Stick" },
    { "Linker Knopf", "Control Pad aufw@rts", "Control Pad links", "Control Pad abw@rts", "Control Pad rechts", "Z-Knopf", "C-Knopf links", "Rechter Knopf", "C-Knopf oben", "C-Knopf rechts", "C-Knopf unten", "A-Knopf", "B-Knopf", "Start-Knopf", "Analog-Stick" },
    { "Bouton Gauche", "Pav) D Haut", "Pav) D Gauche", "Pav) D Bas", "Pav) D Droite", "Bouton Z", "Pav) C Gauche", "Bouton Droit", "Pav) C Haut", "Pav) C Droite", "Pav) C Bas", "Bouton A", "Bouton B", "Bouton Start", "Stick" },
};
char *D_slct_D015F0[3][3] = {
    { "Press A Button to assign control", "Press desired button", "Reverse = Gas + Shift Down" },
    { "A-Knopf zur Befehlszuordnung dr$cken.", "Gew$nschten Knopf dr$cken", "R$ckw@rts = Gas + Runterschalten" },
    { "Bouton A : assigner commande", "Appuyez sur le bouton requis", "M. arri(re : acc)l)r. + BV - 1" },
};
// more cheat option values
char *D_slct_D01614[3][3] = {
    { "On", "Off", "Invisible" },
    { "Ein", "Aus", "Unsichtbar" },
    { "Avec", "Sans", "Invisibilit)" },
};
char *D_slct_D01638[3][3] = {
    { "Normal", "Night", "Funky" },
    { "Normal", "Nacht", "Funky" },
    { "Par d)faut", "Nuit", "Wizz" },
};
char *D_slct_D0165C[3][7] = {
    { "Normal", "Low Res", "Chrome", "Just Wheels", "Squished X", "Squished Y", "Squished Z" },
    { "Normal", "Niedr. Aufl#sung", "Chrom", "Nur R@der", "Kurz X", "Schmal Y", "Flach Z" },
    { "Par d)faut", "Basse r)solution", "Armure", "Que les roues", "Courte", "Etroite", "Aplatie" },
};
char *D_slct_D016B0[3][5] = {
    { "Normal", "Slow", "Fast", "Insane", "Off" },
    { "Normal", "Langsam", "Schnell", "Wahnsinnig", "Aus" },
    { "Par d)faut", "Lente", "Rapide", "M)ga rapide", "Sans" },
};
char *D_slct_D016EC[3][3] = {
    { "Normal", "Fish Eye", "Tunnel" },
    { "Normal", "Fischauge", "Tunnel" },
    { "Par d)faut", "Fish-eye", "Tunnel" },
};
char *D_slct_D01710[3][2] = {
    { "Normal", "Special" },
    { "Normal", "Spezial" },
    { "Par d)faut", "Sp)cial" },
};
char *D_slct_D01728[3][2] = {
    { "Normal", "Random" },
    { "Normal", "Zufall" },
    { "Par d)faut", "Al)atoire" },
};
char *D_slct_D01740[3][3] = {
    { "Normal", "High", "Insane" },
    { "Normal", "Stark", "Wahnsinnig" },
    { "Par d)faut", "Lev)", "M)ga rapide" },
};
// Controller Pak note screen
char *D_slct_D01764[3] = { "Note Name", "Daten-Name", "Nom de la note" };
char *D_slct_D01770[3] = { "Pages", "Seiten", "Pages" };
char *D_slct_D0177C[3] = { "Press B to exit", "Zum Beenden B-Knopf dr`cken", "Bouton B : quitter" };
char *D_slct_D01788[3] = { "Press A to delete note", "Zum L~schen der Daten A-Knopf dr`cken", "Bouton A : supprimer note" };
char *D_slct_D01794[3] = { "Free Pages", "Freie Seiten", "Pages disponibles" };
char *D_slct_D017A0[3] = { "Delete this note?", "Diese Datei l~schen?", "Supprimer cette note ?" };
char *D_slct_D017AC[3] = { "Yes No", "Ja Nein", "Oui Non" };
char *D_slct_D017B8[3][2] = {
    { "Yes", "No" },
    { "Ja", "Nein" },
    { "Oui", "Non" },
};

// sprite and model file ids
s16 D_slct_D017D0[10] = { 0x43, 0x44, 0x56, 0x53, 0x54, 0x55, 2, 0x1F, 0x27, 0x1B };
s16 D_slct_D017E4[12] = { 0x37, 0x39, 0x38, 0x3B, 0x3A, 0x3D, 0, 5, 3, 0xA, 7, 0xE };
s16 D_slct_D017FC[6] = { 0x2B, 0x2F, 0x2D, 0x33, 0x31, 0x35 };
s16 D_slct_D01808[6] = { 0x2C, 0x30, 0x2E, 0x34, 0x32, 0x36 };
s16 D_slct_D01814[12] = { 0, 1, 2, 7, 8, 9, 0xE, 0xF, 0x10, 0, 0, 0 };
s16 D_slct_D0182C[9] = { 0x10, 0x17, 0x12, 0x13, 0x14, 0x15, 0x16, 0x11, 0x18 };
s16 D_slct_D01840[9] = { 1, 6, 4, 0xB, 8, 0xF, 0x1E, 0x24, 0x1C }; // unreferenced
SlctEmitter D_slct_D01854 = { -1 };
s32 D_slct_D01858 = 0;
s32 D_slct_D0185C[6] = { 0x97, 0x17D, 0x179, 0x178, 0x17E, 0x17A };
s16 D_slct_D01874[2] = { 0x20, 0x23 };
// name entry characters, then Delete, Space and Enter
u8 D_slct_D01878[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890.:?!DSE";
s32 D_slct_D018A4 = 1;
u8 D_slct_D018A8 = 0;
s16 D_slct_D018AC = 0;
s16 D_slct_D018B0 = 0;
s32 D_slct_D018B4 = 0;
s16 D_slct_D018B8 = -1;
s16 D_slct_D018BC = 1;
s32 D_slct_D018C0 = 0;
s32 D_slct_D018C4 = 0;
s32 D_slct_D018C8 = -1;
s32 D_slct_D018CC = -1;
f32 D_slct_D018D0 = 90.0f;
s32 D_slct_D018D4 = 0xFF; // unreferenced
s32 D_slct_D018D8 = -1;
s32 D_slct_D018DC = 0;
f32 D_slct_D018E0 = 0.0f;
s32 D_slct_D018E4 = -1;
s32 D_slct_D018E8 = -1;
s32 D_slct_D018EC = -1;
s32 D_slct_D018F0 = -1;
s16 D_slct_D018F4 = 0;
s16 D_slct_D018F8 = 0;
s32 D_slct_D018FC = 0;
f32 D_slct_D01900 = 0.0f;
s32 D_slct_D01904 = 1;
s16 D_slct_D01908 = 0;
s32 D_slct_D0190C = 0;
f32 D_slct_D01910 = 0.0f;
s32 D_slct_D01914 = 2; // unreferenced
s32 D_slct_D01918 = -1;
f32 D_slct_D0191C = 24.13f;
s32 D_slct_D01920 = 0;
s32 D_slct_D01924 = 1;
s32 D_slct_D01928 = 1;
s32 D_slct_D0192C = 1;
s32 D_slct_D01930 = 1;
s32 D_slct_D01934 = 1;
s32 D_slct_D01938 = 1;
s32 D_slct_D0193C = 1;
s32 D_slct_D01940 = 1;
s32 D_slct_D01944 = 1;
s32 D_slct_D01948 = 1;
s32 D_slct_D0194C = 1;
s32 D_slct_D01950 = 1;
s32 D_slct_D01954[11][3] = {
    { 0x1E, 0x28, 0x1E },
    { 0x28, 0x1E, 0x14 },
    { 0x14, 0x1E, 0x28 },
    { 0x32, 0x3C, 0x32 },
    { 0x3C, 0x32, 0x28 },
    { 0x28, 0x32, 0x3C },
    { 0x46, 0x50, 0x46 },
    { 0x50, 0x46, 0x3C },
    { 0x3C, 0x46, 0x50 },
    { 0x5A, 0x5A, 0x5A },
    { 0x64, 0x64, 0x64 },
};
// menu callbacks, indexed by the menu and item callback fields
void (*D_slct_D019D8[])() = {
    /* 0x00 */ func_slct_02D7C, func_slct_02D84, func_slct_02F30, func_slct_02F80,
    /* 0x04 */ func_slct_02FE4, func_slct_03050, func_slct_030E4, func_slct_0319C,
    /* 0x08 */ func_slct_031E8, func_slct_03254, func_slct_03284, func_slct_032BC,
    /* 0x0C */ func_slct_032EC, func_slct_038E0, func_slct_03AC8, func_slct_03B40,
    /* 0x10 */ func_slct_0390C, func_slct_03938, func_slct_03A38, func_slct_039B0,
    /* 0x14 */ func_slct_159FC, func_slct_03A64, func_slct_03A9C, func_slct_01BF4,
    /* 0x18 */ func_slct_01D04, func_slct_01FB0, func_slct_02254, func_slct_02588,
    /* 0x1C */ func_slct_02994, func_slct_04C1C, func_slct_04C24, func_slct_05078,
    /* 0x20 */ func_slct_05140, func_slct_05644, func_slct_05CB0, func_slct_05E38,
    /* 0x24 */ func_slct_05F48, func_slct_060D4, func_slct_06F78, func_slct_10884,
    /* 0x28 */ func_slct_1087C, func_slct_0D280, func_slct_0D488, func_slct_0611C,
    /* 0x2C */ func_slct_062F8, func_slct_06DC4, func_slct_06924, func_slct_04B2C,
    /* 0x30 */ func_slct_06F80, func_slct_0705C, func_slct_078D4, func_slct_08304,
    /* 0x34 */ func_slct_03C2C, func_slct_03CA8, func_slct_03D24, func_slct_03DA0,
    /* 0x38 */ func_slct_03DE0, func_slct_03E04, func_slct_03E28, func_slct_03E54,
    /* 0x3C */ func_slct_03E78, func_slct_083DC, func_slct_0884C, func_slct_08B24,
    /* 0x40 */ func_slct_08BEC, func_slct_03B6C, func_slct_03BAC, func_slct_03BEC,
    /* 0x44 */ func_slct_09FC8, func_slct_099A0, func_slct_092F0, func_slct_09C94,
    /* 0x48 */ func_slct_09EA4, func_slct_0A820, func_slct_0A104, func_slct_0A5E0,
    /* 0x4C */ func_slct_0A778, func_slct_10614, func_slct_0D514, func_slct_0F9EC,
    /* 0x50 */ func_slct_0FDB4, func_slct_103CC, func_slct_1057C, func_slct_0F294,
    /* 0x54 */ func_slct_0F6E0, func_slct_0B070, func_slct_0B13C, func_slct_16028,
    /* 0x58 */ func_slct_162D4, func_slct_0B458, func_slct_0B52C, func_slct_0B608,
    /* 0x5C */ func_slct_0B724, func_slct_0B534, func_slct_0B600, func_slct_1639C,
    /* 0x60 */ func_slct_166CC, func_slct_0BFFC, func_slct_0B74C, func_slct_0BB14,
    /* 0x64 */ func_slct_0BEC8, func_slct_0BFD0, func_slct_0C454, func_slct_0C96C,
    /* 0x68 */ func_slct_0CA50, func_slct_0CAB8, func_slct_0CAE8, func_slct_0CB18,
    /* 0x6C */ func_slct_0CB50, func_slct_0CB74, func_slct_0CB9C, func_slct_0CBC4,
    /* 0x70 */ func_slct_0CBEC, func_slct_0D134, func_slct_03220, func_slct_0B144,
    /* 0x74 */ func_slct_0D234, func_slct_0D25C, func_slct_07AF8, func_slct_080D0,
    /* 0x78 */ func_slct_081B4, func_slct_082FC, func_slct_11870, func_slct_11F40,
    /* 0x7C */ func_slct_13418, func_slct_134F4, func_slct_1351C, func_slct_13594,
    /* 0x80 */ func_slct_136CC, func_slct_1378C, func_slct_137D0, func_slct_13A88,
    /* 0x84 */ func_slct_13DE0, func_slct_13E1C, func_slct_13E48, func_slct_13FA4,
    /* 0x88 */ func_slct_037F4, func_slct_0382C, func_slct_03868, func_slct_038A4,
    /* 0x8C */ func_slct_03338, func_slct_0372C, func_slct_13FAC, func_slct_13FB4,
    /* 0x90 */ func_slct_13FBC, func_slct_14CEC, func_slct_14CF4, func_slct_15040,
    /* 0x94 */ func_slct_155A0, func_slct_158DC, func_slct_16E78, func_slct_16F28,
    /* 0x98 */ func_slct_172B4, func_slct_177A8, func_slct_181D0, func_slct_1843C,
    /* 0x9C */ func_slct_17240, func_slct_17268, func_slct_19194, func_slct_19384,
    /* 0xA0 */ func_slct_19AA4, func_slct_19B78, func_slct_19B9C, func_slct_0F0F8,
    /* 0xA4 */ func_slct_0F248, func_slct_0D98C, func_slct_0D9F8, func_slct_0437C,
    /* 0xA8 */ func_slct_045F4, func_slct_04620, func_slct_0464C, func_slct_04678,
    /* 0xAC */ func_slct_046A4, func_slct_046D0, func_slct_046FC, func_slct_04728,
    /* 0xB0 */ func_slct_04754, func_slct_04780, func_slct_047AC, func_slct_047D8,
    /* 0xB4 */ func_slct_04804, func_slct_04830, func_slct_0485C, func_slct_04A8C,
    /* 0xB8 */ func_slct_04ACC, func_slct_04AF8, func_slct_04B24, func_slct_19BC8,
    /* 0xBC */ func_slct_19D54, func_slct_1A0CC, func_slct_1A208, func_slct_1A210,
    /* 0xC0 */ func_slct_13568, func_slct_1A7D0, func_slct_1A960, func_slct_19FB8,
    /* 0xC4 */ func_slct_1ABFC, func_slct_1B11C, func_slct_1B15C, func_slct_1B19C,
    /* 0xC8 */ func_slct_1B28C, func_slct_1B370,
};
void (*D_slct_D01D00[])() = {
    /* 0x00 */ func_slct_02D7C, func_slct_03220, func_slct_159FC, func_slct_03AC8,
    /* 0x04 */ func_slct_03B40, func_slct_159FC, func_slct_02F30, func_slct_02F80,
    /* 0x08 */ func_slct_15AA0, func_slct_1A210,
};

void func_slct_008B0(void) {
    Mtx4F m;
    s32 i;
    s32 k;
    s32 j;
    Menu **p;
    char buf[12];

    D_slct_B0002C = uvModuleGet('cara');
    uvFtAcquire('UVTX', 0x3EC);
    uvFtAcquire('UVTX', 0x3FA);
    uvFtAcquire('UVTX', 0x3FB);
    uvFtAcquire('UVTX', 0x3EA);
    uvFtAcquire('UVTX', 0x3EB);
    uvFtAcquire('UVTX', 0x3EF);
    uvFtAcquire('UVTX', 0x59B);
    uvFtAcquire('UVTX', 0x59A);
    uvFtAcquire('UVTX', 0x3D);
    switch (D_80025CF0.unk174) {
        case 0:
            uvFtAcquire('UVTX', 0x31);
            uvFtAcquire('UVTX', 0x4A);
            uvFtAcquire('UVTX', 6);
            uvFtAcquire('UVTX', 0x3C);
            uvFtAcquire('UVTX', 0x14);
            uvFtAcquire('UVTX', 0x4B);
            uvFtAcquire('UVTX', 0x1C);
            uvFtAcquire('UVTX', 0x41);
            uvFtAcquire('UVTX', 0x3F);
            uvFtAcquire('UVTX', 0x44);
            uvFtAcquire('UVTX', 0x15);
            uvFtAcquire('UVTX', 0x18);
            uvFtAcquire('UVTX', 0x56F);
            break;
        case 1:
            uvFtAcquire('UVTX', 0x57C);
            uvFtAcquire('UVTX', 0x5A1);
            uvFtAcquire('UVTX', 0x58D);
            uvFtAcquire('UVTX', 0x599);
            uvFtAcquire('UVTX', 0x58F);
            uvFtAcquire('UVTX', 0x5A3);
            uvFtAcquire('UVTX', 0x595);
            uvFtAcquire('UVTX', 0x59F);
            uvFtAcquire('UVTX', 0x3F);
            uvFtAcquire('UVTX', 0x44);
            uvFtAcquire('UVTX', 0x591);
            uvFtAcquire('UVTX', 0x593);
            uvFtAcquire('UVTX', 0x597);
            uvFtAcquire('UVTX', 0x59D);
            break;
        case 2:
            uvFtAcquire('UVTX', 0x57B);
            uvFtAcquire('UVTX', 0x5A0);
            uvFtAcquire('UVTX', 0x58C);
            uvFtAcquire('UVTX', 0x598);
            uvFtAcquire('UVTX', 0x58E);
            uvFtAcquire('UVTX', 0x5A2);
            uvFtAcquire('UVTX', 0x594);
            uvFtAcquire('UVTX', 0x59E);
            uvFtAcquire('UVTX', 0x3F);
            uvFtAcquire('UVTX', 0x44);
            uvFtAcquire('UVTX', 0x590);
            uvFtAcquire('UVTX', 0x592);
            uvFtAcquire('UVTX', 0x596);
            uvFtAcquire('UVTX', 0x59C);
            break;
    }
    uvFtAcquire('UVTX', 4);
    uvFtAcquire('UVTX', 5);
    uvFtAcquire('UVTX', 0x21);
    uvFtAcquire('UVTX', 0x22);
    uvFtAcquire('UVTX', 0x1E);
    uvFtAcquire('UVTX', 0x20);
    uvFtAcquire('UVTX', 0x11);
    uvFtAcquire('UVTX', 0x12);
    uvFtAcquire('UVBT', 0x21);
    uvFtAcquire('UVBT', 0x22);
    uvFtAcquire('UVFT', 1);
    uvFtAcquire('UVFT', 0);
    if (D_slct_D018EC == -1) {
        D_slct_D018EC = D_80025C14->unk04();
    }
    if (D_slct_D018F0 == -1) {
        D_slct_D018F0 = D_80025C14->unk04();
    }
    D_80025C14->unk1C(D_slct_D018EC, 9, 0x21, 0);
    D_80025C14->unk1C(D_slct_D018F0, 9, 0x22, 0);
    D_80025C14->unk1C(D_slct_D018EC, 2, 0, 0, 3, 1, 0);
    D_80025C14->unk1C(D_slct_D018F0, 2, 0x116, 0, 3, 1, 0);
    D_80025BFC->identity(&m);
    m.m[3][0] = 0.0f;
    m.m[3][1] = -7.0f;
    m.m[3][2] = 0.0f;
    D_slct_B001B8 = D_slct_D00D44;
    for (i = 0; i < 4; i++) {
        D_slct_B001B8[i] = D_80025C7C->unk04();
        D_80025C7C->unk20(D_slct_B001B8[i], 10, 0, 9, 0.78539807f, 6, 1.0f, 7, 700.0f, 0);
        D_80025C7C->unk28(D_slct_B001B8[i], &m);
        D_slct_B001B8[i]->env = 11;
        D_80025C1C->unk08(D_slct_B001B8[i]->chan, -1);
        D_80025BF8->unk18(D_slct_B001B8[i]->chan, 11);
    }
    D_80025C88->setup(1, D_slct_B001B8);
    for (i = 0; i < 2; i++) {
        D_slct_B002D0[i] = D_80025C14->unk04();
        uvFtAcquire('UVBT', D_slct_D01874[i]);
    }
    D_slct_B00168 = D_slct_B0016C = 0;
    D_slct_B00170 = 0;
    D_slct_B00174 = 0;
    D_slct_B00178 = 0;
    D_slct_B001C0 = 0;
    m.m[3][1] = -100.0f;
    for (i = 0; i < 2; i++) {
        D_slct_B00208[i] = D_80025BEC->unk3C();
        D_slct_B001E8[i] = D_slct_B0002C->unk04(0, D_slct_B00208[i], D_slct_B001B8[i]);
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 1, 5, 1, 6, 1, 14, 10.0f, 9, D_80025CF0.unk138[i].unk0, 15, &m, 8,
                             D_80025CF0.unk138[i].unk2, 0);
        func_slct_16A50(i, 0);
    }
    for (i = 2; i < 8; i++) {
        D_slct_B00208[i] = D_80025BEC->unk3C();
        D_slct_B001E8[i] = D_slct_B0002C->unk04(0, D_slct_B00208[i], D_slct_B001B8[0]);
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 1, 5, 1, 6, 1, 14, 10.0f, 9, 1, 15, &m, 8, 1, 0);
        func_slct_16A50(i, 0);
    }
    func_slct_19084();
    D_slct_D018BC = 1;
    p = &D_slct_D00D54;
    if (D_80025CF0.unk84 != 0 && D_80025CF0.unkC != 1) {
        s32 min[6][5] = {
            { 6, 6, 7, 7, 8 },
            { 6, 6, 7, 7, 8 },
            { 8, 9, 9, 9, 10 },
            { 8, 8, 8, 9, 9 },
            { 7, 7, 7, 8, 8 },
            { 5, 5, 5, 5, 5 },
        };
        s32 sec[6][5] = {
            { 28, 41, 13, 47, 32 },
            { 32, 44, 1, 38, 25 },
            { 57, 10, 24, 55, 42 },
            { 5, 16, 37, 8, 38 },
            { 27, 45, 53, 2, 24 },
            { 2, 12, 22, 38, 50 },
        };
        s32 hun[6][5] = {
            { 66, 2, 36, 22, 20 },
            { 55, 44, 99, 66, 77 },
            { 77, 81, 53, 10, 17 },
            { 58, 16, 76, 96, 4 },
            { 98, 0, 83, 3, 72 },
            { 28, 28, 11, 47, 19 },
        };

        D_8002CD98.unk258 = 2;
        D_8002CD98.unk25C = 3;
        D_8002CD98.unk260 = 1;
        D_8002CD98.unk264 = 3;
        D_8002CD98.unk2D0 = D_80025CF0.unk18;
        D_8002CD98.unk2D4 = D_80025CF0.unk1C;
        D_8002CD98.unk2D8 = D_80025CF0.unk20;
        D_8002CD98.unk2DC = D_80025CF0.unk178;
        D_8002CD98.unk2DD = D_80025CF0.unk179;
        D_8002CD98.unk2DE = D_80025CF0.unk17B;
        D_8002CD98.unk2DF = D_80025CF0.unk17C;
        for (i = 0; i < 9; i++) {
            if (i < 3) {
                D_8002CD98.unk268[i] = 1;
            } else {
                D_8002CD98.unk268[i] = 0;
            }
        }
        for (i = 0; i < 18; i++) {
            D_8002CD98.unk271[i] = 0;
        }
        for (i = 0; i < 6; i++) {
            for (k = 0; k < 5; k++) {
                D_80025C18->sprintf(buf, "%s", D_slct_D00F18[i][k]);
                for (j = 0; j < 8; j++) {
                    D_8002CD98.records[i].name[k][j] = buf[j];
                }
                for (j = 8; j < 16; j++) {
                    D_8002CD98.records[i].name[k][j] = 0;
                }
                D_8002CD98.records[i].time[k] = func_slct_1ABC8(min[i][k], sec[i][k], hun[i][k]);
            }
        }
        D_80025CF0.unk84 = 0;
        D_80025CF0.unkC = 0;
        *p = &D_slct_D00DA4;
        D_slct_B001BC = D_slct_D00D54;
    } else if (D_80025CF0.unkC == 1) {
        D_slct_D018A4 = 0;
        *p = &D_slct_D00230;
        D_slct_B001BC = D_slct_D00D54;
    } else if (D_80025CF0.unk17E != 0) {
        D_slct_D018A4 = 0;
        D_slct_B001BC = &D_slct_D00AA4;
        D_slct_B001BC->parent = NULL;
    } else if (D_80025CF0.unk17F != 0) {
        D_slct_D018A4 = 0;
        D_slct_B001BC = &D_slct_D0087C;
        D_slct_B001BC->parent = NULL;
    } else {
        D_slct_D018A4 = 0;
        D_80025CF0.unkC = 0;
        D_slct_B001BC = &D_slct_D002C8;
    }
    for (i = 0; i < D_slct_B001BC->nLists; i++) {
        D_slct_B001BC->lists[i].cursor = D_slct_B00030->firstItem(&D_slct_B001BC->lists[i]);
    }
    D_slct_D019D8[D_slct_B001BC->unk14]();
}
void func_slct_01570(s32 arg0) {
    s32 chan;

    D_80025BDC->unk04(arg0, 6, &chan, 0);
    if (chan != 0) {
        D_80025BE0->unk10(chan, func_slct_015D4, 0, 5);
    }
}
void func_slct_015D4(s32 arg0) {
    switch (D_slct_D018BC) {
        case 4:
            func_slct_0626C();
            break;
        case 3:
            D_80025C08->unk50(255, 255, 255);
            break;
        case 2:
            D_80025C44->unk14(4);
            D_80025C44->rect(0, 320, 0, 240, 0.0f, 1.0f, 0.0f, 1.0f);
            break;
        default:
        case 1:
            D_80025C08->unk50(0, 0, 0);
        case 0:
            break;
    }
}



























s32 func_slct_016CC(f64 min, f64 max) {
    static f64 D_slct_D01E90 = 0.0;
    s32 a;
    s32 b;

    a = D_80025BE8->unk10(0, 0x8000);
    b = D_80025BE8->unk10(0, 0x1000);
    if (max < 0.0) {
        if (a != 0 || b != 0) {
            return 1;
        }
        return 0;
    }
    D_slct_D01E90 += D_80025D70;
    if (min < D_slct_D01E90) {
        if (max < D_slct_D01E90 || a != 0 || b != 0) {
            D_slct_D01E90 = 0.0;
            return 1;
        }
    }
    return 0;
}
void func_slct_017C8(void) {
}
void func_slct_017D0(void) {
}
void func_slct_017D8(void) {
}
void func_slct_017E0(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        D_slct_B00190[i][0] = 1;
        D_slct_B00190[i][1] = 1;
        D_slct_B00190[i][4] = 1;
        D_slct_B00190[i][5] = 1;
        D_slct_B00190[i][2] = 1;
        D_slct_B00190[i][3] = 1;
        D_slct_B00294[i] = 0;
    }
}
void func_slct_0189C(u8 *value) {
    s32 r;

    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (D_slct_D01E98[D_slct_D018B0] == 0 && (r == 1 || r == 2)) {
        if (*value == 1) {
            *value = 0;
        } else {
            *value = 1;
        }
    }
    D_slct_D01E98[D_slct_D018B0] = r;
}
void func_slct_01964(s32 *value, s32 min, s32 max) {
    s32 r;

    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (D_slct_D01EA8[D_slct_D018B0] == 0) {
        if (r == 1) {
            *value -= 1;
            if (*value < min) {
                *value = max;
            }
        } else if (r == 2) {
            *value += 1;
            if (*value > max) {
                *value = min;
            }
        }
    }
    D_slct_D01EA8[D_slct_D018B0] = r;
}
void func_slct_01A38(s16 *value, s32 min, s32 max) {
    s32 r;

    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (D_slct_D01EB8[D_slct_D018B0] == 0) {
        if (r == 1) {
            *value -= 1;
            if (*value < min) {
                *value = max;
            }
        } else if (r == 2) {
            *value += 1;
            if (*value > max) {
                *value = min;
            }
        }
    }
    D_slct_D01EB8[D_slct_D018B0] = r;
}
void func_slct_01B1C(u8 *value, s32 min, s32 max) {
    s32 r;

    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (D_slct_D01EC8[D_slct_D018B0] == 0) {
        if (r == 1) {
            if (*value == min) {
                *value = max;
            } else {
                *value -= 1;
            }
        } else if (r == 2) {
            *value += 1;
            if (*value > max) {
                *value = min;
            }
        }
    }
    D_slct_D01EC8[D_slct_D018B0] = r;
}
void func_slct_01BF4(void) {
    s32 r;

    D_slct_D018B0 = 0;
    D_slct_D018A8 = 0;
    r = D_slct_B00030->button(0, D_slct_B001BC->lists);
    if (r == 7) {
        if (D_slct_B00190[0][1] == 0) {
            D_slct_B00190[0][1] = 1;
            if (D_slct_B001BC->parent != NULL) {
                D_slct_B001C8 = D_slct_D019D8[1];
                D_slct_B0017C = 1;
                D_slct_B00180 = 0;
                return;
            }
        }
    } else {
        D_slct_B00190[0][1] = 0;
    }
    if (r == 8) {
        if (D_slct_B00190[0][0] == 0) {
            D_slct_B00190[0][0] = 1;
            D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
            D_slct_D018A8 = 2;
            D_slct_D018AC = 0;
        }
    } else {
        D_slct_B00190[0][0] = 0;
    }
}
void func_slct_01D04(void) {
    s32 r;
    MenuItem *item;

    D_slct_D018B0 = 0;
    D_slct_D018A8 = 0;
    D_slct_B001C0 = D_slct_B001BC->parent;
    if (D_slct_B001BC->lists->cursor != -1) {
        D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
    }
    r = D_slct_B00030->button(0, D_slct_B001BC->lists);
    item = &D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor];
    if (item->unk0 != 0) {
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_D019D8[item->unk4](D_slct_B001BC, item, D_slct_B001BC->lists);
        }
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                if (D_slct_B001BC->parent != NULL) {
                    D_slct_B001C8 = D_slct_D019D8[1];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 0;
                    return;
                }
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                    D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    } else {
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                if (D_slct_B001BC->parent != NULL) {
                    D_slct_B001C8 = D_slct_D019D8[1];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 0;
                }
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B001BC->lists->cursor != -1) {
                    D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    }
}
void func_slct_01FB0(void) {
    s32 r;
    MenuItem *item;

    D_slct_D018B0 = 0;
    D_slct_B001C0 = D_slct_B001BC->parent;
    if (D_slct_B001BC->lists->cursor != -1) {
        D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
    }
    r = D_slct_B00030->button(0, D_slct_B001BC->lists);
    item = &D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor];
    if (item->unk0 != 0) {
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_D019D8[item->unk4](D_slct_B001BC, item, D_slct_B001BC->lists);
        }
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                if (D_slct_B001BC->parent != NULL) {
                    D_slct_B001C8 = D_slct_D019D8[1];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                    return;
                }
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                    D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    } else {
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                if (D_slct_B001BC->parent != NULL) {
                    D_slct_B001C8 = D_slct_D019D8[1];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                }
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B001BC->lists->cursor != -1) {
                    D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
                    D_slct_B0017C = 1;
                    D_slct_B00180 = 1;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    }
}
































s32 D_slct_D01E98[4] = { 0 };
s32 D_slct_D01EA8[4] = { 0 };
s32 D_slct_D01EB8[4] = { 0 };
s32 D_slct_D01EC8[4] = { 0 };

void func_slct_02254(void) {
    static f32 D_slct_D01ED8 = 0.0f;
    static s32 D_slct_D01EDC = 0;
    s32 i;
    s32 r;
    s32 cursor;
    MenuItem *item;

    D_slct_D01EDC++;
    cursor = D_slct_B001BC->lists->cursor;
    if (D_slct_D01EDC >= 31) {
        func_slct_19084();
        if (D_slct_B00038 == 1) {
            func_slct_19038();
        } else {
            func_slct_19020();
        }
        D_slct_D01EDC = 0;
    }
    if (D_slct_B00170 == 0) {
        D_slct_D01ED8 += D_80025D70;
        if (D_slct_D01ED8 > 30.0f) {
            D_slct_D01ED8 = 0.0f;
            func_slct_15A34(2);
        }
        if (D_slct_B001BC->lists->cursor != -1 && D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists) != 0) {
            D_slct_D01ED8 = 0.0f;
        }
        if (cursor != D_slct_B001BC->lists->cursor) {
            D_slct_D0192C = 1;
        }
        r = D_slct_B00030->button(0, D_slct_B001BC->lists);
        if (r != 0) {
            D_slct_D01ED8 = 0.0f;
        }
        item = &D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor];
        if (item->unk0 != 0) {
            if (D_slct_B001BC->lists->cursor != -1) {
                D_slct_D019D8[item->unk4]();
            }
            if (r == 8) {
                if (D_slct_B00190[0][0] == 0) {
                    D_slct_B00190[0][0] = 1;
                    if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                        D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                        return;
                    }
                }
            } else {
                D_slct_B00190[0][0] = 0;
            }
        } else {
            if (r == 8) {
                if (D_slct_B00190[0][0] == 0) {
                    D_slct_B00190[0][0] = 1;
                    if (D_slct_B001BC->lists->cursor != -1) {
                        D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
                        D_slct_B0017C = 1;
                    }
                }
            } else {
                D_slct_B00190[0][0] = 0;
            }
        }
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
    func_slct_168C4(1.5f, 0.0f, -17.5f);
}
void func_slct_02588(void) {
    s32 i;
    s32 r;
    s16 k;

    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_D018B0 = i;
        r = D_slct_B00030->button(i, &D_slct_B001BC->lists[i]);
        if (D_slct_B00294[i] == 0) {
            k = D_slct_B001BC->lists[i].items[i].unk2;
            if (k != 0 && k != 2) {
                D_slct_D019D8[D_slct_D00908[i].items->unk4]();
            }
            if (r == 8 && D_slct_B00294[i] == 0) {
                if (D_slct_B00190[i][0] == 0) {
                    D_slct_B00190[i][0] = 1;
                    if (D_80025CF0.unk24 == 2) {
                        D_slct_D00908[D_slct_D018B0].count = -1;
                    }
                    D_slct_B00294[i] = 1;
                    if (D_80025CF0.unk24 == 1) {
                        func_slct_15DC4();
                    }
                    if (D_80025CF0.unk24 < 2 || D_slct_B00030->allOn(D_slct_B00294, D_80025CF0.unk24) != 0) {
                        if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                            D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                            D_slct_B00180 = 1;
                            D_slct_B0017C = 1;
                        }
                        return;
                    }
                }
            } else {
                D_slct_B00190[i][0] = 0;
            }
        }
        if (r == 7) {
            if (D_slct_B00190[i][1] == 0) {
                D_slct_B00190[i][1] = 1;
                if (D_slct_B00030->allOff(D_slct_B00294, D_80025CF0.unk24) != 0 && i == 0) {
                    if (D_slct_B001BC->parent != NULL) {
                        D_slct_B001C8 = D_slct_D019D8[1];
                        D_slct_B00180 = 0;
                        D_slct_B0017C = 1;
                    }
                    return;
                }
                if (D_slct_B001BC->nLists >= 2 && D_slct_B00294[i] == 1) {
                    D_80025C78->unk20(i);
                    D_slct_B00294[i] = 0;
                    D_slct_D00908[i].count = 1;
                }
            }
        } else {
            D_slct_B00190[i][1] = 0;
        }
    }
    if (D_80025CF0.unk24 < 2) {
        func_slct_168C4(0.7f + D_slct_B00300.x, D_slct_B00300.y, -17.5f);
    } else {
        func_slct_168C4(1.3f + D_slct_B00300.x, D_slct_B00300.y, -18.5f);
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_80025CF0.unk138[i].unk0 == 10) {
            D_80025CF0.unk138[i].unk2 = 1;
        }
        if (D_80025CF0.unk138[i].unk0 == 11) {
            D_80025CF0.unk138[i].unk2 = 6;
        }
        D_slct_B0002C->unk14(D_slct_B001E8[i], 9, D_80025CF0.unk138[i].unk0, 8, D_80025CF0.unk138[i].unk2, 0);
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_02994(void) {
    s32 i;
    s32 r;

    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_D018B0 = i;
        if (D_slct_B001BC->lists[i].cursor != -1 && D_slct_B00294[i] == 0) {
            D_slct_B00030->input(D_slct_B00190[0], i, &D_slct_B001BC->lists[i]);
        }
        r = D_slct_B00030->button(i, D_slct_B001BC->lists);
        if (D_slct_B001BC->lists[i].cursor != -1) {
            D_slct_D019D8[D_slct_B001BC->lists[i].items[D_slct_B001BC->lists[i].cursor].unk4]();
        }
        if (r == 7) {
            if (D_slct_B00190[i][1] == 0) {
                D_slct_B00190[i][1] = 1;
                if (D_slct_B00030->allOff(D_slct_B00294, D_80025CF0.unk24) != 0 && i == 0) {
                    if (D_slct_B001BC->parent != NULL) {
                        D_slct_B001C8 = D_slct_D019D8[1];
                        D_slct_B00180 = 0;
                        D_slct_B0017C = 1;
                    }
                    return;
                }
                if (D_80025CF0.unk24 == 2 && D_slct_B00294[i] == 1) {
                    D_80025C78->unk20(i);
                    D_slct_B00294[i] = 0;
                    D_slct_D00978[i].count = 2;
                }
            }
        } else {
            D_slct_B00190[i][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[i][0] != 0) continue;
            D_slct_B00190[i][0] = 1;
            D_slct_B00294[i] = 1;
            if (D_80025CF0.unk24 == 2) {
                D_slct_D00978[i].count = -1;
            }
            if (D_80025CF0.unk24 < 2 || D_slct_B00030->allOn(D_slct_B00294, D_80025CF0.unk24) != 0) {
                if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                    D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                    D_slct_B00180 = 1;
                    D_slct_B0017C = 1;
                }
                return;
            }
        } else {
            D_slct_B00190[i][0] = 0;
        }
    }
    if (D_80025CF0.unk24 < 2) {
        func_slct_168C4(0.7f + D_slct_B00300.x, D_slct_B00300.y, -17.5f);
    } else {
        func_slct_168C4(1.3f + D_slct_B00300.x, D_slct_B00300.y, -18.5f);
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk14(D_slct_B001E8[i], 9, D_80025CF0.unk138[i].unk0, 8, D_80025CF0.unk138[i].unk2, 0);
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_02D7C(void) {
}
void func_slct_02D84(void) {
    if (D_slct_B001BC->parent != NULL) {
        D_slct_D019D8[D_slct_B001BC->exit]();
        D_slct_B001C0 = D_slct_B001BC;
        D_slct_B001BC = D_slct_B001BC->parent;
        D_80025C08->unk74();
        D_80025C48->unk08();
        D_slct_D019D8[D_slct_B001BC->unk14]();
    }
}
void func_slct_02E34(void) {
    D_80025C08->unk74();
    D_80025C48->unk08();
    D_slct_D019D8[D_slct_B001BC->exit]();
}
void func_slct_02E98(Menu *menu) {
    if (D_slct_B001BC != NULL) {
        D_slct_B001C0 = D_slct_B001BC;
    }
    D_slct_B001BC = menu;
    if (D_slct_B001BC == &D_slct_D002C8) {
        D_80025C78->unkE0(0xE);
        D_80025C78->unkE0(0xDB);
    }
    D_slct_D019D8[D_slct_B001BC->unk14]();
}
void func_slct_02F30(void) {
    if (D_80025CF0.unk24 == 2 && D_80025CF0.unk17B == 1) {
        D_80025CF0.unk17B = 2;
    }
    D_80025CF0.unk8 = 5;
    func_slct_02E34();
}
void func_slct_02F80(void) {
    D_80025CF0.unk8 = 6;
    func_slct_02E34();
    if (D_80025CF0.unk24 < 2) {
        D_80025CF0.unk24 = 2;
    }
    if (D_80025CF0.unk44 < 17) {
        D_80025CF0.unk44 = 17;
    }
}
void func_slct_02FE4(void) {
    func_slct_15CA0(0);
    func_slct_02E34();
    D_slct_B00180 = 1;
    D_80025CF0.unk24 = 1;
    D_slct_D007B0.lists->items[1].unk2 = 1;
    D_slct_D007B0.parent = &D_slct_D00674;
    D_slct_D00674.lists->items[0].unk2 = 1;
    func_slct_02E98(&D_slct_D00674);
}
void func_slct_03050(void) {
    if (D_80025BE8->unk08(1) == 0) {
        func_slct_19038();
        return;
    }
    func_slct_15CA0(1);
    func_slct_02E34();
    D_slct_B00180 = 1;
    D_80025CF0.unk28 = 0;
    D_80025CF0.unk24 = 2;
    D_80025CF0.unk6F74 = 3;
    D_slct_D007B0.parent = &D_slct_D002C8;
    func_slct_039B0();
}
void func_slct_030E4(void) {
    s32 i;

    if (D_80025BE8->unk08(1) == 0) {
        func_slct_19038();
        return;
    }
    func_slct_15CA0(2);
    for (i = 0; i < 4; i++) {
        D_8002CD54[i] = 0;
        D_8002CD64[i] = 0;
    }
    func_slct_02E34();
    D_slct_B00180 = 1;
    D_8002CC64 = 4;
    func_slct_02E98(&D_slct_D00A5C);
}
void func_slct_0319C(void) {
    func_slct_02E34();
    if (D_80025CF0.unk24 < 2) {
        D_80025CF0.unk24 = 2;
    }
    func_slct_02E98(&D_slct_D00AA4);
}
void func_slct_031E8(void) {
    func_slct_15CA0(3);
    D_slct_B00180 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D003C4);
}
void func_slct_03220(void) {
    D_slct_B00180 = 1;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00990);
}
void func_slct_03254(void) {
    D_slct_B00180 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D0040C);
}
void func_slct_03284(void) {
    func_slct_15EF4();
    D_slct_B00180 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00454);
}
void func_slct_032BC(void) {
    D_slct_B00180 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00618);
}
void func_slct_032EC(void) {
    func_slct_02E34();
    D_80025CF0.unk28 = 7;
    D_80025CF0.unk6F74 = 2;
    func_slct_15D48(1);
    func_slct_02E98(&D_slct_D006F8);
}
void func_slct_03338(void) {
    s32 i;
    Mtx4F m1;
    Mtx4F m2;
    Vec3F v;
    f32 angle;
    s32 j;

    v = D_slct_D01EE0;
    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    for (i = 0; i < 3; i++) {
        if (i < D_8002CD98.unk260) {
            D_slct_D006F8.lists->items[i].unk2 = 1;
        } else {
            D_slct_D006F8.lists->items[i].unk2 = 0;
        }
    }
    if (D_8002CD98.unk260 == 4) {
        D_slct_D006F8.lists->items[3].unk2 = 1;
        D_slct_D006F8.pos->y = 106;
    } else {
        D_slct_D006F8.lists->items[3].unk2 = 2;
        D_slct_D006F8.pos->y = 81;
    }
    D_slct_B00184 = 7;
    D_80025CF0.unk44 = D_80025C84->unk04(0);
    D_80025CF0.unk6EAE = 0;
    D_80025CF0.unk6F68 = 0;
    D_80025CF0.unk6F64 = 0;
    D_80025CF0.unk6F70 = 0;
    D_80025CF0.unk6E9C = 0;
    D_80025CF0.unk9C = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            D_80025CF0.unk6EC0[i][j] = 0;
            D_80025CF0.unk6ED0[i][j] = 0;
        }
    }
    uvFtAcquire('UVTR', 9);
    uvFtAcquire('UVEN', 0xB);
    (*D_slct_B001B8)->env = 0xB;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 9);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0xB);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    m2.m[3][1] = -9.0f;
    D_80025BFC->translate(&m2, v.x, v.y, v.z);
    (*D_slct_B001B8)->unkF8 = -9.0f;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    D_80025BFC->translate(&m1, v.x, v.y, v.z);
    angle = 11.0f;
    D_80025BFC->rotate(&m1, angle * 0.01745329f, 'z');
    D_slct_B0002C->unk14(D_slct_B001E8[0], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, 4, 0);
    func_slct_16A50(0, 1);
    D_slct_B0002C->unk08(D_slct_B001E8[0]);
    D_slct_D018BC = 3;
    D_slct_B002A8 = 0;
    func_slct_16794(D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -10.0f, D_slct_B002FC);
}
void func_slct_0372C(void) {
    func_slct_16A50(0, 0);
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 9);
    uvFtRelease('UVEN', 0xB);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_037F4(void) {
    func_slct_15DEC(0);
    D_80025CF0.unk180 = 0;
    D_80025CF0.unk184 = 3;
    func_slct_038E0();
}
void func_slct_0382C(void) {
    func_slct_15DEC(1);
    D_80025CF0.unk180 = 1;
    D_80025CF0.unk184 = 4;
    func_slct_038E0();
}
void func_slct_03868(void) {
    func_slct_15DEC(2);
    D_80025CF0.unk180 = 2;
    D_80025CF0.unk184 = 5;
    func_slct_038E0();
}
void func_slct_038A4(void) {
    func_slct_15DEC(3);
    D_80025CF0.unk180 = 3;
    D_80025CF0.unk184 = 6;
    func_slct_038E0();
}
void func_slct_038E0(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00740);
}
void func_slct_0390C(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D009EC);
}
void func_slct_03938(void) {
    func_slct_02E34();
    D_8002CC64 = 1;
    func_slct_15D48(0);
    D_80025C18->sprintf(D_80025CF0.unk150, "%s", D_slct_D01284[D_80025CF0.unk174]);
    func_slct_02E98(&D_slct_D007B0);
}
void func_slct_039B0(void) {
    if (D_slct_B001BC == &D_slct_D007B0) {
        D_slct_D0087C.parent = &D_slct_D007B0;
    } else if (D_slct_B001BC == &D_slct_D00834) {
        func_slct_15B90();
        D_slct_D0087C.parent = &D_slct_D00834;
    } else if (D_slct_B001BC == &D_slct_D002C8) {
        D_slct_D0087C.parent = &D_slct_D002C8;
    }
    func_slct_02E34();
    func_slct_02E98(&D_slct_D0087C);
}
void func_slct_03A38(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00834);
}
void func_slct_03A64(void) {
    func_slct_15CA0(4);
    D_slct_B00180 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D008C4);
}
void func_slct_03A9C(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00230);
}
void func_slct_03AC8(void) {
    if (D_slct_B001BC == &D_slct_D00740) {
        D_slct_D00920.parent = &D_slct_D00740;
    } else if (D_slct_B001BC == &D_slct_D0087C) {
        D_slct_D00920.parent = &D_slct_D0087C;
    } else if (D_slct_B001BC == &D_slct_D00AA4) {
        D_slct_D00920.parent = &D_slct_D00AA4;
    }
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00920);
}
void func_slct_03B40(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00BC4);
}
void func_slct_03B6C(void) {
    D_80025CF0.unk24 = 2;
    func_slct_15FB4(0);
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00AA4);
}
void func_slct_03BAC(void) {
    D_80025CF0.unk24 = 3;
    func_slct_15FB4(1);
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00AA4);
}
void func_slct_03BEC(void) {
    D_80025CF0.unk24 = 4;
    func_slct_15FB4(2);
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00AA4);
}
void func_slct_03C2C(void) {
    D_80025C78->unkE0(0xAB);
    D_slct_B00030->slider(&D_80025CF0.unk20, 8, 1, 0, D_slct_B001BC);
    D_80025C78->unk44(D_80025CF0.unk20);
}
void func_slct_03CA8(void) {
    D_80025C78->unkE0(0xAB);
    D_slct_B00030->slider(&D_80025CF0.unk1C, 8, 1, 1, D_slct_B001BC);
    D_80025C78->unk40(D_80025CF0.unk1C);
}
void func_slct_03D24(void) {
    D_80025C78->unkE0(0xAB);
    D_slct_B00030->slider(&D_80025CF0.unk18, 8, 1, 2, D_slct_B001BC);
    D_80025C78->unk3C(D_80025CF0.unk18);
}
void func_slct_03DA0(void) {
    func_slct_0189C(&D_80025CF0.unk178);
    D_80025C78->unkF4(D_80025CF0.unk178);
}
void func_slct_03DE0(void) {
    func_slct_0189C(&D_80025CF0.unk179);
}
void func_slct_03E04(void) {
    func_slct_0189C(&D_80025CF0.unk17A);
}
void func_slct_03E28(void) {
    func_slct_01B1C(&D_80025CF0.unk17B, 0, 2);
}
void func_slct_03E54(void) {
    func_slct_0189C(&D_80025CF0.unk17C);
}
void func_slct_03E78(void) {
    s32 old;

    old = D_80025CF0.unk174;
    func_slct_01964(&D_80025CF0.unk174, 0, 2);
    if (old != D_80025CF0.unk174) {
        switch (old) {
            case 0:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x31);
                uvFtRelease('UVTX', 0x4A);
                uvFtRelease('UVTX', 6);
                uvFtRelease('UVTX', 0x3C);
                uvFtRelease('UVTX', 0x14);
                uvFtRelease('UVTX', 0x4B);
                uvFtRelease('UVTX', 0x1C);
                uvFtRelease('UVTX', 0x41);
                uvFtRelease('UVTX', 0x3F);
                uvFtRelease('UVTX', 0x44);
                uvFtRelease('UVTX', 0x15);
                uvFtRelease('UVTX', 0x18);
                uvFtRelease('UVTX', 0x56F);
                break;
            case 1:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x57C);
                uvFtRelease('UVTX', 0x5A1);
                uvFtRelease('UVTX', 0x58D);
                uvFtRelease('UVTX', 0x599);
                uvFtRelease('UVTX', 0x58F);
                uvFtRelease('UVTX', 0x5A3);
                uvFtRelease('UVTX', 0x595);
                uvFtRelease('UVTX', 0x59F);
                uvFtRelease('UVTX', 0x591);
                uvFtRelease('UVTX', 0x593);
                uvFtRelease('UVTX', 0x597);
                uvFtRelease('UVTX', 0x59D);
                uvFtRelease('UVTX', 0x44);
                break;
            case 2:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x57B);
                uvFtRelease('UVTX', 0x5A0);
                uvFtRelease('UVTX', 0x58C);
                uvFtRelease('UVTX', 0x598);
                uvFtRelease('UVTX', 0x58E);
                uvFtRelease('UVTX', 0x5A2);
                uvFtRelease('UVTX', 0x594);
                uvFtRelease('UVTX', 0x59E);
                uvFtRelease('UVTX', 0x590);
                uvFtRelease('UVTX', 0x592);
                uvFtRelease('UVTX', 0x596);
                uvFtRelease('UVTX', 0x59C);
                uvFtRelease('UVTX', 0x44);
                break;
        }
        switch (D_80025CF0.unk174) {
            case 0:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x31);
                uvFtAcquire('UVTX', 0x4A);
                uvFtAcquire('UVTX', 6);
                uvFtAcquire('UVTX', 0x3C);
                uvFtAcquire('UVTX', 0x14);
                uvFtAcquire('UVTX', 0x4B);
                uvFtAcquire('UVTX', 0x1C);
                uvFtAcquire('UVTX', 0x41);
                uvFtAcquire('UVTX', 0x3F);
                uvFtAcquire('UVTX', 0x44);
                uvFtAcquire('UVTX', 0x15);
                uvFtAcquire('UVTX', 0x18);
                uvFtAcquire('UVTX', 0x56F);
                D_80025CF0.unk179 = 1;
                break;
            case 1:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x57C);
                uvFtAcquire('UVTX', 0x5A1);
                uvFtAcquire('UVTX', 0x58D);
                uvFtAcquire('UVTX', 0x599);
                uvFtAcquire('UVTX', 0x58F);
                uvFtAcquire('UVTX', 0x5A3);
                uvFtAcquire('UVTX', 0x595);
                uvFtAcquire('UVTX', 0x59F);
                uvFtAcquire('UVTX', 0x591);
                uvFtAcquire('UVTX', 0x593);
                uvFtAcquire('UVTX', 0x597);
                uvFtAcquire('UVTX', 0x59D);
                uvFtAcquire('UVTX', 0x44);
                D_80025CF0.unk179 = 0;
                break;
            case 2:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x57B);
                uvFtAcquire('UVTX', 0x5A0);
                uvFtAcquire('UVTX', 0x58C);
                uvFtAcquire('UVTX', 0x598);
                uvFtAcquire('UVTX', 0x58E);
                uvFtAcquire('UVTX', 0x5A2);
                uvFtAcquire('UVTX', 0x594);
                uvFtAcquire('UVTX', 0x59E);
                uvFtAcquire('UVTX', 0x590);
                uvFtAcquire('UVTX', 0x592);
                uvFtAcquire('UVTX', 0x596);
                uvFtAcquire('UVTX', 0x59C);
                uvFtAcquire('UVTX', 0x44);
                D_80025CF0.unk179 = 0;
                break;
        }
    }
}
void func_slct_0437C(void) {
    s32 i;

    func_slct_01964(&D_slct_D01920, 0, 1);
    switch (D_slct_D01920) {
        case 0:
            for (i = 2; i < 10; i++) {
                if (D_8002CD98.unk271[i - 2] != 0) {
                    D_slct_D00618.lists->items[i].unk2 = 1;
                } else {
                    D_slct_D00618.lists->items[i].unk2 = 0;
                }
            }
            for (i = 10; i < 20; i++) {
                D_slct_D00618.lists->items[i].unk2 = 2;
            }
            break;
        case 1:
            for (i = 2; i < 10; i++) {
                D_slct_D00618.lists->items[i].unk2 = 2;
            }
            for (i = 10; i < 20; i++) {
                if (D_8002CD98.unk271[i - 2] != 0) {
                    D_slct_D00618.lists->items[i].unk2 = 1;
                } else {
                    D_slct_D00618.lists->items[i].unk2 = 0;
                }
            }
            break;
        default:
            D_slct_D01920 = 0;
            break;
    }
}
void func_slct_045F4(void) {
    func_slct_01964(&D_8002CD74, 0, 7);
}
void func_slct_04620(void) {
    func_slct_01964(&D_8002CD84, 0, 3);
}
void func_slct_0464C(void) {
    func_slct_01964(&D_8002CD7C, 0, 3);
}
void func_slct_04678(void) {
    func_slct_01964(&D_8002CD78, 0, 8);
}
void func_slct_046A4(void) {
    func_slct_01964(&D_8002CD80, 0, 6);
}
void func_slct_046D0(void) {
    func_slct_01964(&D_8002CD8C, 0, 1);
}
void func_slct_046FC(void) {
    func_slct_01964(&D_8002CD90, 0, 3);
}
void func_slct_04728(void) {
    func_slct_01964(&D_8002CD88, 0, 3);
}
void func_slct_04754(void) {
    func_slct_01B1C(&D_8002CC94, 0, 1);
}
void func_slct_04780(void) {
    func_slct_01B1C(&D_8002CC95, 0, 2);
}
void func_slct_047AC(void) {
    func_slct_01B1C(&D_8002CC96, 0, 2);
}
void func_slct_047D8(void) {
    func_slct_01B1C(&D_8002CC97, 0, 6);
}
void func_slct_04804(void) {
    func_slct_01B1C(&D_8002CC98, 0, 4);
}
void func_slct_04830(void) {
    func_slct_01B1C(&D_8002CC99, 0, 1);
}
void func_slct_0485C(void) {
    func_slct_01B1C(&D_8002CC9A, 0, 2);
}
void func_slct_04888(void) {
    if (D_slct_D01854.w != -1) {
        D_80025BF4->unk08(D_slct_D01854.w);
    }
    D_slct_D01854.w = -1;
    D_slct_D01858 = 0;
}
void func_slct_048D8(void) {
    f32 rate;

    if (D_8002CC9B == 0) {
        func_slct_04888();
        D_slct_D01858 = D_8002CC9B;
        return;
    }
    if (D_slct_D01858 != D_8002CC9B) {
        if (D_slct_D01854.w != -1) {
            D_80025BF4->unk08(D_slct_D01854.w);
        }
        D_slct_D01854.w = D_80025BF4->unk04();
        if (D_slct_D01854.w != -1) {
            D_slct_D01858 = D_8002CC9B;
            D_80025BF4->unk0C(D_slct_D01854.w, D_slct_D01858 - 1);
            D_80025BF4->unk50(D_slct_D01854.w, 5, 0, 0);
            rate = D_80025C78->unkBC(D_slct_D01858 - 1) / 22050.0f;
            if (rate < 0.0001f) {
                rate = 0.0001f;
            } else if (rate > 2.0f) {
                rate = 2.0f;
            }
            D_80025BF4->unk40(D_slct_D01854.w, rate);
            D_80025BF4->unk54(D_slct_D01854.w);
        }
    }
}
void func_slct_04A8C(void) {
    func_slct_01B1C(&D_8002CC9B, 0, D_80025BF4->unk7C());
}
void func_slct_04ACC(void) {
    func_slct_01B1C(&D_8002CC9C, 0, 1);
}
void func_slct_04AF8(void) {
    func_slct_01B1C(&D_8002CC9D, 0, 2);
}
void func_slct_04B24(void) {
}
void func_slct_04B2C(void) {
    s32 r;

    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (r == 1) {
        if (D_slct_B00190[D_slct_D018B0][4] == 0) {
            D_slct_B00190[D_slct_D018B0][4] = 1;
            if (D_80025CF0.unk24 != 1) {
                D_80025CF0.unk24--;
            }
        }
    } else {
        D_slct_B00190[D_slct_D018B0][4] = 0;
    }
    if (r == 2) {
        if (D_slct_B00190[D_slct_D018B0][5] == 0) {
            D_slct_B00190[D_slct_D018B0][5] = 1;
            if (D_80025CF0.unk24 != 4) {
                D_80025CF0.unk24++;
            }
        }
    } else {
        D_slct_B00190[D_slct_D018B0][5] = 0;
    }
}
void func_slct_04C1C(void) {
}
void func_slct_04C24(void) {
    Mtx4F m1;
    Mtx4F m2;
    Vec3F v;
    f32 angle;
    s32 pad[4];

    v = D_slct_D01EEC;
    func_slct_15EF4();
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xDB);
    if (D_slct_D01924 != 0) {
        D_80025C78->unk3C(D_80025CF0.unk18);
        D_80025BE4->unk2C();
        D_80025C78->unk34(0);
        D_80025C78->unk38(0);
        D_slct_D01924 = 0;
    }
    D_slct_D018E0 = 254.0f;
    D_80025CF0.unk17D = 0;
    D_slct_B00184 = 0;
    uvFtAcquire('UVTR', 0xA);
    uvFtAcquire('UVEN', 0xB);
    (*D_slct_B001B8)->env = 0xB;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 0xA);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0xB);
    D_80025BF8->unk08((*D_slct_B001B8)->env, 3, 0.9, 0.99, 1, 0.72, 0.77, 0.95, 0);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    D_80025BFC->translate(&m2, v.x + 1.5f, v.y + -8.5f, v.z + 1e-50f);
    (*D_slct_B001B8)->unkF8 = -8.5f;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    D_80025BFC->translate(&m1, v.x, v.y, v.z + 0.1f);
    angle = 76.0f;
    D_80025BFC->rotate(&m1, angle * 0.01745329f, 'z');
    angle = 13.0f;
    D_80025BFC->rotate(&m1, angle * 0.01745329f, 'x');
    D_slct_B0002C->unk14(D_slct_B001E8[0], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, 0, 0);
    func_slct_16A50(0, 1);
    D_slct_D018BC = 1;
    D_slct_B002A8 = 0;
    func_slct_19084();
    if (D_slct_B00038 < 2) {
        D_slct_D002C8.lists->items[1].unk2 = 0;
        D_slct_D002C8.lists->items[2].unk2 = 0;
    }
    func_slct_16794(1.5f, 0.0f, 0.0f, -17.5f, 0.0f);
}
void func_slct_05078(void) {
    func_slct_16A50(0, 0);
    D_80025C08->unk74();
    D_80025C48->unk08();
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
    uvFtRelease('UVTR', 0xA);
    uvFtRelease('UVEN', 0xB);
}
void func_slct_05140(void) {
    s32 i;
    s32 ok;
    s32 w;

    if (D_80025CF0.unk24 == 1) {
        func_slct_1A5BC(D_slct_B001BC->pos[0].x, D_slct_B001BC->pos[0].y, 0);
    }
    if (D_80025CF0.unk24 == 2) {
        if (D_slct_B00294[0] == 0) {
            func_slct_1A5BC(D_slct_B001BC->pos[1].x, D_slct_B001BC->pos[1].y, 0);
        }
        if (D_slct_B00294[1] == 0) {
            func_slct_1A5BC(D_slct_B001BC->pos[2].x, D_slct_B001BC->pos[2].y, 1);
        }
        D_80025C00->unk04(0);
        if (D_slct_B00294[0] != 0) {
            w = D_80025C00->unk18(D_slct_D011F4[D_80025CF0.unk174]);
            D_slct_B00030->text(D_slct_B001BC->pos[1].x - w, D_slct_B001BC->pos[1].y + (D_80025C00->unk1C() + D_slct_B001BC->spacing) / 2, 0, 210, 210, 210, 255, D_slct_D011F4[D_80025CF0.unk174], 1);
        }
        if (D_slct_B00294[1] != 0) {
            w = D_80025C00->unk18(D_slct_D011F4[D_80025CF0.unk174]);
            D_slct_B00030->text(D_slct_B001BC->pos[2].x - w, D_slct_B001BC->pos[2].y - (D_80025C00->unk1C() + D_slct_B001BC->spacing) / 2, 0, 210, 210, 210, 255, D_slct_D011F4[D_80025CF0.unk174], 1);
        }
    }
    if (D_80025CF0.unk24 == 2) {
        D_80025C00->unk04(1);
        D_80025C00->unk0C(90, 90, 90, 255);
        D_80025C00->unk24(D_slct_B001BC->pos[0].x - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][0]) + 11, 206, D_slct_D011C4[D_80025CF0.unk174][0]);
        D_80025C00->unk24(D_slct_B001BC->pos[1].x - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][1]) + 11, 20, D_slct_D011C4[D_80025CF0.unk174][1]);
    }
    ok = 1;
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_80025CF0.unk138[i].unk0 != 10 && D_80025CF0.unk138[i].unk0 != 11) {
            ok = 0;
            break;
        }
    }
    if (ok == 0) {
        D_80025C00->unk04(11);
        D_80025C00->unk0C(90, 90, 90, 255);
        D_80025C00->unk24(44, 22, D_slct_D01290[D_80025CF0.unk174]);
        D_80025C78->unkD8(0xC);
    } else {
        D_80025C78->unkE0(0xC);
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_slct_B00294[i] == 1) {
            D_80025C78->unk24(i);
        }
    }
}




Vec3F D_slct_D01EE0 = { -113.016f, 163.534f, 234.881f };
Vec3F D_slct_D01EEC = { 21.914f, 43.163f, 269.609f };

void func_slct_05644(void) {
    s32 i;
    Mtx4F m1;
    Mtx4F m2;
    f32 x[2] = { -19.483f, -19.112f };
    f32 y[2] = { 60.682f, 60.614f };
    f32 z[2] = { 33.374f, 31.0f };
    f32 yaw[2] = { 93.0f, 91.0f };
    f32 pitch[2] = { 0.0f, -12.0f };

    func_slct_15EF4();
    D_80025C78->unk28(D_80025CF0.unk24);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_80025CF0.unk6EAA[i] == 0) {
            if (D_80025CF0.unk6F74 == 2) {
                D_80025CF0.unk138[i].unk0 = i + 1 + D_80025CF0.unk180 * 3;
                D_80025CF0.unk138[i].unk2 = D_slct_D01814[D_80025CF0.unk138[i].unk0 - 1];
            } else {
                D_80025CF0.unk138[i].unk0 = i + 1;
                D_80025CF0.unk138[i].unk2 = D_slct_D01814[D_80025CF0.unk138[i].unk0 - 1];
            }
        }
    }
    D_slct_B00184 = 5;
    D_slct_D018E0 = 10.0f;
    func_slct_017E0();
    if ((u32)D_slct_D00920.parent == (u32)&D_slct_D00AA4) {
        D_slct_B002A8 = 2;
    } else {
        D_slct_B002A8 = 1;
    }
    switch (D_80025CF0.unk174) {
        case 0:
            uvFtAcquire('UVTX', 0x5AC);
            break;
        case 1:
            uvFtAcquire('UVTX', 0x5A9);
            break;
        case 2:
            uvFtAcquire('UVTX', 0x5A8);
            break;
    }
    uvFtAcquire('UVTR', 3);
    uvFtAcquire('UVEN', 0x12);
    (*D_slct_B001B8)->env = 0x12;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 3);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0x12);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    if (D_80025CF0.unk24 >= 2) {
        m2.m[3][1] = -8.3f;
        (*D_slct_B001B8)->unkF8 = -8.3f;
        m2.m[3][0] = 1.3f;
    } else {
        m2.m[3][1] = -6.75f;
        (*D_slct_B001B8)->unkF8 = -6.75f;
        m2.m[3][0] = 0.7f;
    }
    if (D_80025CF0.unk24 < 2) {
        D_80025BFC->translate(&m2, x[0], y[0], z[0]);
        D_slct_D00908[0].count = 1;
    } else {
        D_80025BFC->translate(&m2, x[0], y[0], z[1] + (z[0] - z[1]) - 0.6f);
        D_slct_D00908[0].count = 1;
        D_slct_D00908[1].count = 1;
    }
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_80025BFC->identity(&m1);
        D_80025BFC->translate(&m1, x[i], y[i], z[i]);
        D_80025BFC->rotate(&m1, yaw[i] * 0.01745329f, 'z');
        D_80025BFC->rotate(&m1, pitch[i] * 0.01745329f, 'x');
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, D_80025CF0.unk138[i].unk2, 0);
        func_slct_16A50(i, 1);
    }
    D_slct_D018BC = 3;
    if (D_80025CF0.unk24 >= 2) {
        func_slct_16794(1.3f + D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -18.5f, D_slct_B002FC);
    } else {
        func_slct_16794(0.7f + D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -17.5f, D_slct_B002FC);
    }
}
void func_slct_05CB0(void) {
    s32 i;

    for (i = 0; i < D_80025CF0.unk24; i++) {
        func_slct_16A50(i, 0);
        D_80025CF0.unk6EAA[i] = 1;
    }
    D_slct_D00920.lists->cursor = 0;
    D_80025C08->unk74();
    D_80025C48->unk08();
    switch (D_80025CF0.unk174) {
        case 0:
            uvFtRelease('UVTX', 0x5AC);
            break;
        case 1:
            uvFtRelease('UVTX', 0x5A9);
            break;
        case 2:
            uvFtRelease('UVTX', 0x5A8);
            break;
    }
    uvFtRelease('UVTR', 3);
    uvFtRelease('UVEN', 0x12);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_05E38(void) {
    s32 prev;
    s32 max;

    prev = D_80025CF0.unk138[D_slct_D018B0].unk0;
    max = (D_8002CFF4 >= 12) ? 11 : D_8002CFF4;
    if (D_slct_B00294[D_slct_D018B0] == 0) {
        func_slct_01A38(&D_80025CF0.unk138[D_slct_D018B0].unk0, 1, max);
        func_slct_05F48();
        if (prev != D_80025CF0.unk138[D_slct_D018B0].unk0) {
            D_slct_D01930 = 1;
            D_80025CF0.unk138[D_slct_D018B0].unk2 = D_slct_D01814[D_80025CF0.unk138[D_slct_D018B0].unk0 - 1];
            if (D_80025CF0.unk138[D_slct_D018B0].unk2 >= 21) {
                D_80025CF0.unk138[D_slct_D018B0].unk2 = 0;
            }
            D_slct_B0002C->unk14(D_slct_B001E8[D_slct_D018B0], 8, D_80025CF0.unk138[D_slct_D018B0].unk2, 0);
        }
    }
}
void func_slct_05F48(void) {
    static s32 D_slct_D01F20[4] = { 0 };
    s32 r;

    if (D_slct_B00294[D_slct_D018B0] == 0) {
        r = D_slct_B00030->input(D_slct_B00190[0], D_slct_D018B0, D_slct_B001BC->lists);
        if (D_slct_D01F20[D_slct_D018B0] == 0) {
            switch (r) {
                case 4:
                    D_80025CF0.unk138[D_slct_D018B0].unk2--;
                    if (D_80025CF0.unk138[D_slct_D018B0].unk2 < 0) {
                        D_80025CF0.unk138[D_slct_D018B0].unk2 = 20;
                    }
                    D_slct_B0002C->unk14(D_slct_B001E8[D_slct_D018B0], 8, D_80025CF0.unk138[D_slct_D018B0].unk2, 0);
                    break;
                case 3:
                    D_80025CF0.unk138[D_slct_D018B0].unk2++;
                    if (D_80025CF0.unk138[D_slct_D018B0].unk2 >= 21) {
                        D_80025CF0.unk138[D_slct_D018B0].unk2 = 0;
                    }
                    D_slct_B0002C->unk14(D_slct_B001E8[D_slct_D018B0], 8, D_80025CF0.unk138[D_slct_D018B0].unk2, 0);
                    break;
            }
        }
        D_slct_D01F20[D_slct_D018B0] = r;
    }
}
void func_slct_060D4(void) {
    func_slct_0189C(&D_80025CF0.unk138[D_slct_D018B0].unk4);
}
void func_slct_06114(void) {
}
void func_slct_0611C(void) {
    Mtx4F m;
    Vec6F unused = { { 20.35f, 14.34f, 20.14f, 24.96f, 23.75f, 24.62f } };

    D_slct_D018D0 -= 0.5f;
    if (D_slct_D018D0 < 0.0f) {
        D_slct_D018D0 += 360.0f;
    }
    D_80025BFC->identity(&m);
    D_80025BFC->rotate(&m, 0.41887897f, 'x');
    D_80025BFC->rotate(&m, D_slct_D018D0 * 0.01745329f, 'z');
    D_80025BEC->unk24(D_slct_B002EC, 0, &m);
    func_slct_1A5BC(D_slct_B001BC->pos->x, D_slct_B001BC->pos->y, 0);
}
void func_slct_0626C(void) {
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
}
// The out-of-range reset reads the level back (`D_slct_D018CC = D_slct_D018C8;` after storing 0):
// the code generator draws a scratch register for the reload and the assembler forwards the stored
// zero into it and deletes it, which puts every later scratch register one step on, as in the ROM.
// The empty do-while at the end adds a block to the range of `&D_slct_D018C8`, which keeps that
// address from taking a saved register for the whole function once the read-back is there.
void func_slct_062F8(void) {
    s32 h;
    s32 hw;
    s32 i;
    Mtx4F m;

    func_slct_15EF4();
    D_80025C78->unkE0(0xC);
    if (D_80025CF0.unk17F != 0) {
        D_80025C78->unkE0(0xE);
        D_slct_D018C8 = D_80025C84->unk0C(D_80025CF0.unk17F);
        D_slct_B001BC->parent = NULL;
        D_80025CF0.unk17F = 0;
        D_slct_D018CC = D_slct_D018C8;
        D_slct_D018AC = 255;
        D_slct_D018A8 = 1;
    } else {
        if (D_slct_D018C8 < 0 || D_slct_D018C8 >= 7) {
            D_slct_D018C8 = 0;
        }
        for (i = 0; i < 6; i++) {
            if (D_80025C84->unk04(i) == D_80025CF0.unk44) {
                D_slct_D018C8 = i;
                D_slct_D018CC = D_slct_D018C8;
                break;
            }
        }
    }
    if (D_slct_D018C8 >= D_8002CD98.unk258) {
        D_slct_D018C8 = 0;
        D_slct_D018CC = D_slct_D018C8;
    }
    if (D_slct_B001BC->parent == NULL) {
        D_80025C78->unkE0(0xE, &D_slct_D018C8);
    }
    D_80025BFC->identity(&m);
    m.m[3][1] = -10.0f;
    D_80025C7C->unk28(*D_slct_B001B8, &m);
    D_slct_B002A8 = 3;
    D_slct_D018BC = 4;
    D_slct_B00184 = 1;
    for (i = 0; i < 6; i++) {
        uvFtAcquire('UVMD', D_slct_D0185C[i]);
    }
    D_slct_B002EC = D_80025BEC->unk3C();
    D_80025BEC->unk14(D_slct_B002EC, D_slct_D0185C[D_slct_D018C8]);
    D_80025BEC->unk2C(D_slct_B002EC, 2);
    D_80025BFC->identity(&m);
    D_80025BFC->rotate(&m, 24.0f * 0.01745329f, 'x');
    D_80025BFC->rotate(&m, D_slct_D018D0 * 0.01745329f, 'z');
    D_80025BEC->unk24(D_slct_B002EC, 0, &m);
    uvFtAcquire('UVBT', D_slct_D017FC[D_slct_D018C8]);
    uvFtAcquire('UVBT', D_slct_D01808[D_slct_D018C8]);
    uvFtAcquire('UVBT', D_slct_D017E4[D_slct_D018C8]);
    D_slct_B002D6 = D_80025C14->unk04();
    D_slct_B002D4 = D_80025C14->unk04();
    if (D_slct_D018B8 == -1) {
        D_slct_D018B8 = D_80025C14->unk04();
    }
    D_80025C14->unk1C(D_slct_B002D4, 9, D_slct_D017FC[D_slct_D018C8], 0);
    D_80025C14->unk1C(D_slct_B002D6, 9, D_slct_D01808[D_slct_D018C8], 0);
    D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[D_slct_D018C8], 0);
    hw = D_80025C14->unk14(D_slct_B002D4) / 2;
    h = D_80025C14->unk18(D_slct_B002D4);
    D_80025C14->unk1C(D_slct_B002D4, 2, 160 - hw, 208 - h, 3, 1, 0);
    hw = D_80025C14->unk14(D_slct_B002D6) / 2;
    h = D_80025C14->unk18(D_slct_B002D6);
    D_80025C14->unk1C(D_slct_B002D6, 2, 160 - hw, 208 - h, 3, 1, 0);
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    h = D_80025C14->unk18(D_slct_D018B8);
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - h / 2, 3, 1, 0);
    do {
    } while (0);
}
void func_slct_06924(void) {
    s32 hw;
    s32 max;

    if (D_8002CD98.unk258 - 1 >= 6) {
        max = 5;
    } else {
        max = D_8002CD98.unk258 - 1;
    }
    D_slct_D018CC = D_slct_D018C8;
    func_slct_01964(&D_slct_D018C8, 0, max);
    if (D_slct_D018CC != D_slct_D018C8) {
        D_slct_D01944 = 1;
        D_80025C08->unk74();
        D_80025C48->unk08();
        uvFtRelease('UVBT', D_slct_D017FC[D_slct_D018CC]);
        uvFtRelease('UVBT', D_slct_D01808[D_slct_D018CC]);
        uvFtRelease('UVBT', D_slct_D017E4[D_slct_D018CC]);
        D_80025C14->unk08(D_slct_B002D6);
        D_80025C14->unk08(D_slct_B002D4);
        D_80025C14->unk08(D_slct_D018B8);
        D_slct_D018B8 = -1;
        uvFtAcquire('UVMD', D_slct_D0185C[D_slct_D018C8]);
        uvFtAcquire('UVBT', D_slct_D017FC[D_slct_D018C8]);
        uvFtAcquire('UVBT', D_slct_D01808[D_slct_D018C8]);
        uvFtAcquire('UVBT', D_slct_D017E4[D_slct_D018C8]);
        D_80025BEC->unk14(D_slct_B002EC, D_slct_D0185C[D_slct_D018C8]);
        D_80025BEC->unk2C(D_slct_B002EC, 2);
        D_slct_B002D6 = D_80025C14->unk04();
        D_slct_B002D4 = D_80025C14->unk04();
        D_slct_D018B8 = D_80025C14->unk04();
        D_80025C14->unk1C(D_slct_B002D4, 9, D_slct_D017FC[D_slct_D018C8], 0);
        D_80025C14->unk1C(D_slct_B002D6, 9, D_slct_D01808[D_slct_D018C8], 0);
        D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[D_slct_D018C8], 0);
        hw = D_80025C14->unk14(D_slct_B002D4) / 2;
        D_80025C14->unk1C(D_slct_B002D4, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D4), 3, 1, 0);
        hw = D_80025C14->unk14(D_slct_B002D6) / 2;
        D_80025C14->unk1C(D_slct_B002D6, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D6), 3, 1, 0);
        hw = D_80025C14->unk14(D_slct_D018B8) / 2;
        D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
    }
}
void func_slct_06DC4(void) {
    s32 i;

    if (D_slct_D018C8 < 0 || D_slct_D018C8 >= 7) {
        D_slct_D018C8 = 0;
    }
    D_80025CF0.unk44 = D_80025C84->unk04(D_slct_D018C8);
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', D_slct_D017FC[D_slct_D018C8]);
    uvFtRelease('UVBT', D_slct_D01808[D_slct_D018C8]);
    uvFtRelease('UVBT', D_slct_D017E4[D_slct_D018C8]);
    D_80025BEC->unk40(D_slct_B002EC);
    for (i = 0; i < 6; i++) {
        uvFtRelease('UVMD', D_slct_D0185C[i]);
    }
    D_80025C14->unk08(D_slct_B002D6);
    D_80025C14->unk08(D_slct_B002D4);
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
    if (D_slct_B00180 == 1) {
        func_slct_15BB8();
    }
}
void func_slct_06F78(void) {
}
void func_slct_06F80(void) {
    s32 cb;

    func_slct_01FB0();
    cb = D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4;
    if (cb == 11 || cb == 9) {
        D_80025C78->unkD8(0xAB);
    } else {
        D_80025C78->unkE0(0xAB);
    }
    if (cb == 11) {
        D_80025C78->unkE0(0xDB);
    } else {
        D_80025C78->unkD8(0xDB);
    }
}

void func_slct_0705C(void) {
    static s32 D_slct_D01F48[4] = { 0, 4, 8 };
    static s32 D_slct_D01F58 = 0;
    s32 i;
    s16 h;
    s16 x;
    s16 y;
    s32 vol[3];
    s32 r;

    vol[0] = D_80025CF0.unk20;
    vol[1] = D_80025CF0.unk1C;
    vol[2] = D_80025CF0.unk18;
    D_slct_B001B0[0] = D_80025CF0.unk178;
    D_slct_B001B0[1] = D_80025CF0.unk17C;
    D_slct_B001B0[2] = D_80025CF0.unk17B;
    D_slct_B001B0[3] = D_80025CF0.unk179;
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    D_80025C00->unk04(1);
    D_80025C00->unk08(1.0, 1.0);
    h = D_80025C00->unk1C() + 4;
    x = D_80025C00->unk18("Geschwindigkeit ") + D_slct_D003C4.pos->x;
    y = D_slct_D003C4.pos->y;
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    for (i = 0; i < 3; i++) {
        func_slct_116E0(vol[i], 8, x, y - 1);
        y -= h;
    }
    D_80025C44->unk54();
    y = D_slct_D003C4.pos->y - h * 3;
    if (D_slct_B001B0[1] == 0) {
        D_slct_B001B0[2] = 0;
        D_slct_D003C4.lists->items[5].unk2 = 0;
    } else {
        D_slct_B001B0[2] = D_80025CF0.unk17B;
        D_slct_D003C4.lists->items[5].unk2 = 1;
    }
    for (i = 0; i < 4; i++) {
        if (D_slct_D003C4.lists->cursor == i + 3 && i == 2) {
            D_slct_B00030->text(x, y, 1, 251, 204, 30, 255, D_slct_D00E28[D_80025CF0.unk174][D_slct_B001B0[i]], 1);
            y -= h;
        } else {
            /* A copy of i that survives into r (v1) for the in-place `r *= 8` below: the zero
             * term holds loads, so copy propagation refuses it, and it folds away later. The six
             * globals add six loop-invariant address ranges that interfere with the split piece
             * of &D_slct_D003C4 at the loop top, so that piece stops before this block and takes
             * v1 (round 17). */
            r = i + (D_slct_B0003C + D_slct_B00168 + D_slct_B0016C + D_slct_B00174 + D_slct_B00178 + D_slct_B0017C) * 0;
            if (i == 2) {
                D_slct_B00030->text(x, y, 1, 210, 210, 210, 255, D_slct_D00E28[D_80025CF0.unk174][D_slct_B001B0[i]], 1);
                y -= h;
            } else {
                r *= 8;
                if (D_slct_D003C4.lists->cursor == i + 3) {
                    D_slct_B00030->text(x, y, 1, 251, 204, 30, 255, D_slct_B001B0[i] ? *(char **)((u8 *)D_slct_D00DC8[D_80025CF0.unk174] + r) : *(char **)((u8 *)D_slct_D00DC8[D_80025CF0.unk174] + r + 4), 1);
                } else {
                    D_slct_B00030->text(x, y, 1, 210, 210, 210, 255, D_slct_B001B0[i] ? *(char **)((u8 *)D_slct_D00DC8[D_80025CF0.unk174] + r) : *(char **)((u8 *)D_slct_D00DC8[D_80025CF0.unk174] + r + 4), 1);
                }
                y -= h;
            }
        }
    }
    if (D_slct_D003C4.lists->cursor == 8) {
        if (D_slct_B00038 == 1) {
            D_slct_D01908 = 0;
        } else {
            r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
            if (D_slct_D01F58 == 0 && r != 0) {
                D_slct_D01908 = !D_slct_D01908;
            }
            D_slct_D01F58 = r;
            D_80025C78->unkD8(0xDB);
        }
        D_slct_B00030->text(x, y - h, 1, 251, 204, 30, 255, D_slct_D01908 ? "2" : "1", 1);
    } else {
        D_slct_B00030->text(x, y - h, 1, 210, 210, 210, 255, D_slct_D01908 ? "2" : "1", 1);
    }
    if (D_slct_D003C4.lists->cursor == i + 3) {
        D_slct_B00030->text(x, y, 1, 251, 204, 30, 255, D_slct_D00E4C[D_80025CF0.unk174], 1);
    } else {
        D_slct_B00030->text(x, y, 1, 210, 210, 210, 255, D_slct_D00E4C[D_80025CF0.unk174], 1);
    }
    D_80025C00->unk04(11);
    for (i = 0; i < 3; i++) {
        D_80025C00->unk04(11);
        x = D_slct_D003C4.pos->x - D_80025C00->unk18(D_slct_D00E58[D_80025CF0.unk174][i]) - 10;
        D_80025C00->unk04(1);
        y = D_slct_D003C4.pos->y - D_80025C00->unk1C() * D_slct_D01F48[i] - D_slct_D01F48[i] * 4;
        D_slct_B00030->text(x, y, 11, 30, 227, 255, 255, D_slct_D00E58[D_80025CF0.unk174][i], 1);
    }
    D_80025C00->unk28();
}
void func_slct_078D4(void) {
    s32 i;
    s32 found;
    s32 hw;

    func_slct_15EF4();
    D_slct_B002A8 = 0;
    D_slct_B00184 = 12;
    D_slct_B001B0[0] = D_80025CF0.unk178;
    D_slct_B001B0[1] = D_80025CF0.unk17C;
    D_slct_B001B0[2] = D_80025CF0.unk17B;
    D_slct_B001B0[3] = D_80025CF0.unk179;
    for (i = 0; i < D_slct_B001BC->nLists; i++) {
        D_slct_B001BC->lists[i].cursor = D_slct_B00030->firstItem(&D_slct_B001BC->lists[i]);
    }
    found = 0;
    for (i = 0; i < 18; i++) {
        if (D_8002CD98.unk271[i] != 0) {
            found = 1;
            break;
        }
    }
    if (found) {
        D_slct_B001BC->lists->items[9].unk2 = 1;
    }
    uvFtAcquire('UVBT', D_slct_D017E4[0]);
    if (D_slct_D018B8 == -1) {
        D_slct_D018B8 = D_80025C14->unk04();
    }
    D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[0], 0);
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
}



















void func_slct_07AF8(void) {
    s32 i;
    Mtx4F m1;
    Mtx4F m2;
    f32 x[8] = { -127.0f, -150.0f, -155.0f, -140.0f, -139.0f, -120.0f, -121.0f, -108.0f };
    f32 y[8] = { -8.0f, 6.0f, 3.0f, 7.0f, -4.0f, -2.0f, -17.0f, -19.0f };
    f32 z[8] = { 125.6f, 132.1f, 134.1f, 129.1f, 127.1f, 126.1f, 126.1f, 126.1f };
    f32 pitch[8] = { 0.0f, 25.0f, 25.0f, 20.0f, 17.0f, 0.0f, 0.0f, 0.0f };
    f32 roll[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    f32 yaw[8] = { 55.0f, 65.0f, 60.0f, 60.0f, 57.0f, 65.0f, 55.0f, 60.0f };

    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    D_slct_B00184 = 11;
    if (D_slct_B00038 == 4) {
        D_slct_D00A5C.lists->items[1].unk2 = 1;
        D_slct_D00A5C.lists->items[2].unk2 = 1;
    }
    if (D_slct_B00038 == 3) {
        D_slct_D00A5C.lists->items[1].unk2 = 1;
    }
    func_slct_017E0();
    uvFtAcquire('UVTR', 0xB);
    uvFtAcquire('UVEN', 0);
    (*D_slct_B001B8)->env = 0;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 0xB);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    m2.m[3][1] = -11.0f;
    D_80025BFC->translate(&m2, x[0], y[0], z[0]);
    D_80025BFC->translate(&m1, x[0], y[0], z[0]);
    D_80025BFC->mul(&m2, &m1, &m2);
    (*D_slct_B001B8)->unkF8 = -11.0f;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    for (i = 0; i < 4; i++) {
        D_80025BFC->identity(&m1);
        D_80025BFC->translate(&m1, x[i], y[i], z[i]);
        D_80025BFC->rotate(&m1, pitch[i] * 0.01745329f, 'x');
        D_80025BFC->rotate(&m1, roll[i] * 0.01745329f, 'y');
        D_80025BFC->rotate(&m1, yaw[i] * 0.01745329f, 'z');
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, i, 0);
        func_slct_16A50(i, 1);
    }
    D_slct_D018BC = 3;
    func_slct_16794(D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -10.0f, D_slct_B002FC);
}
void func_slct_080D0(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        func_slct_16A50(i, 0);
    }
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 0xB);
    uvFtRelease('UVEN', 0);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_081B4(void) {
    s16 cursor;
    s32 i;

    cursor = D_slct_B001BC->lists->cursor;
    func_slct_01D04();
    if (cursor != D_slct_B001BC->lists->cursor) {
        D_slct_D0194C = 1;
    }
    switch (D_slct_B001BC->lists->cursor) {
        case 0:
            for (i = 0; i < 2; i++) {
                func_slct_16A50(i, 1);
            }
            for (i = 2; i < 4; i++) {
                func_slct_16A50(i, 0);
            }
            break;
        case 1:
            for (i = 0; i < 3; i++) {
                func_slct_16A50(i, 1);
            }
            for (i = 3; i < 4; i++) {
                func_slct_16A50(i, 0);
            }
            break;
        case 2:
            for (i = 0; i < 4; i++) {
                func_slct_16A50(i, 1);
            }
            break;
    }
    func_slct_168C4(D_slct_B00300.x, D_slct_B00300.y, -10.0f);
}
void func_slct_082FC(void) {
}
void func_slct_08304(void) {
    D_80025CF0.unk178 = D_slct_B001B0[0];
    D_80025CF0.unk17C = D_slct_B001B0[1];
    D_80025CF0.unk17B = D_slct_B001B0[2];
    D_80025CF0.unk179 = D_slct_B001B0[3];
    D_8002CD98.unk2D0 = D_80025CF0.unk18;
    D_8002CD98.unk2D4 = D_80025CF0.unk1C;
    D_8002CD98.unk2D8 = D_80025CF0.unk20;
    D_8002CD98.unk2DC = D_80025CF0.unk178;
    D_8002CD98.unk2DD = D_80025CF0.unk179;
    D_8002CD98.unk2DE = D_80025CF0.unk17B;
    D_8002CD98.unk2DF = D_80025CF0.unk17C;
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', D_slct_D017E4[0]);
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
}
void func_slct_083DC(void) {
    s32 texty;
    s32 row;
    s32 col;
    s32 y;
    s32 lh;
    s32 x;
    s32 cx;
    s32 cy;

    cx = 40;
    cy = 149;
    D_80025C00->unk04(0);
    lh = D_80025C00->unk1C();
    D_80025C00->unk04(1);
    x = D_80025C00->unk1C();
    lh = (s32)(lh * 0.8);
    lh -= x;
    y = 151;
    x = 82;
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_B002DA);
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            D_80025C00->unk0C(0, 0, 0, 175);
            texty = y - 1;
            D_80025C00->unk04(1);
            if (D_slct_D018B4 == row * 3 + col) {
                D_80025C00->unk04(0);
                texty -= lh;
            }
            D_80025C00->unk24(x - D_80025C00->unk18(D_slct_D00EA0[D_80025CF0.unk174][row * 3 + col]) / 2 + 1, texty, D_slct_D00EA0[D_80025CF0.unk174][row * 3 + col]);
            if (D_slct_D018B4 == row * 3 + col) {
                cx += col * 81;
                cy -= row * 56;
                D_80025C00->unk0C(251, 204, 30, 255);
                D_80025C00->unk24(x - D_80025C00->unk18(D_slct_D00EA0[D_80025CF0.unk174][row * 3 + col]) / 2 - 1, y + 1, D_slct_D00EA0[D_80025CF0.unk174][row * 3 + col]);
            }
            if (D_8002CD98.unk268[row * 3 + col] == 0) {
                D_slct_B00030->box(x - 39, y + 56, x + 40, y - 2, 0, 0, 0, 196);
            }
            x += 79;
        }
        x = 82;
        y -= 56;
    }
    D_80025C14->unk1C(D_slct_B002DC, 2, cx, cy, 3, 1, 0);
    D_80025C14->unk10(D_slct_B002DC);
    D_80025C44->unk54();
}
void func_slct_0884C(void) {
    s32 i;
    s32 hw;

    func_slct_15EF4();
    D_slct_B002A8 = 4;
    D_slct_D018BC = 1;
    D_slct_B00184 = 2;
    if (D_80025CF0.unk17E != 0) {
        D_80025C78->unkE0(0xE);
        D_slct_D018B4 = D_80025C84->unk10(D_80025CF0.unk17E);
        D_80025CF0.unk17E = 0;
        D_slct_D018AC = 255;
        D_slct_D018A8 = 1;
    }
    if (D_slct_D018B4 < 0 || D_slct_D018B4 >= 10) {
        D_slct_D018B4 = 0;
    }
    if (D_slct_B001BC->parent == NULL) {
        D_80025C78->unkE0(0xE);
    }
    D_slct_D018CC = D_slct_D018B4;
    D_80025CF0.unk44 = D_80025C84->unk08(D_slct_D018B4);
    uvFtAcquire('UVBT', 0x26);
    D_slct_B002DA = D_80025C14->unk04();
    D_80025C14->unk1C(D_slct_B002DA, 9, 0x26, 0);
    hw = D_80025C14->unk14(D_slct_B002DA) / 2;
    D_80025C14->unk1C(D_slct_B002DA, 2, 160 - hw, 119 - D_80025C14->unk18(D_slct_B002DA) / 2, 3, 1, 0);
    for (i = 0; i < 9; i++) {
        uvFtAcquire('UVBT', D_slct_D0182C[i]);
    }
    D_slct_B002DC = D_80025C14->unk04();
    D_80025C14->unk1C(D_slct_B002DC, 9, D_slct_D0182C[D_slct_D018B4], 0);
    D_80025C14->unk14(D_slct_B002DC);
    D_80025C14->unk18(D_slct_B002DC);
    D_80025C14->unk1C(D_slct_B002DC, 2, 0, 122, 3, 1, 0);
}
void func_slct_08B24(void) {
    s32 i;

    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', 0x26);
    D_80025C14->unk08(D_slct_B002DA);
    D_80025C14->unk08(D_slct_B002DC);
    for (i = 0; i < 9; i++) {
        uvFtRelease('UVBT', D_slct_D0182C[i]);
    }
}
void func_slct_08BEC(void) {
    static f32 D_slct_D0201C = 0.0f;
    static f32 D_slct_D02020 = 0.0f;
    static f32 D_slct_D02024 = 0.0f;
    static f32 D_slct_D02028 = 0.0f;
    s32 *p;
    s32 old;

    p = &D_slct_D018B4;
    old = D_slct_D018B4;
    if (D_80025BE8->unk0C(0, 0) > 0.7f || D_80025BE8->unk10(0, 0x100) != 0) {
        if (D_slct_D02028 == 0.0f || D_slct_D02028 > 0.2f) {
            D_slct_D018B4++;
            if (D_slct_D018B4 % 3 == 0) {
                D_slct_D018B4 -= 3;
            }
            while (D_8002CD98.unk268[D_slct_D018B4] == 0) {
                D_slct_D018B4++;
                if (D_slct_D018B4 % 3 == 0) {
                    D_slct_D018B4 -= 3;
                }
            }
        }
        if (D_slct_D02028 > 0.2f) {
            D_slct_D02028 = 0.0f;
        }
        D_slct_D02028 += D_80025D70;
    } else {
        D_slct_D02028 = 0.0f;
    }
    if (D_80025BE8->unk0C(0, 0) < -0.7f || D_80025BE8->unk10(0, 0x200) != 0) {
        if (D_slct_D02024 == 0.0f || D_slct_D02024 > 0.2f) {
            D_slct_D018B4--;
            if ((D_slct_D018B4 + 1) % 3 == 0) {
                D_slct_D018B4 += 3;
            }
            while (D_8002CD98.unk268[D_slct_D018B4] == 0) {
                D_slct_D018B4--;
                if ((D_slct_D018B4 + 1) % 3 == 0) {
                    D_slct_D018B4 += 3;
                }
            }
        }
        if (D_slct_D02024 > 0.2f) {
            D_slct_D02024 = 0.0f;
        }
        D_slct_D02024 += D_80025D70;
    } else {
        D_slct_D02024 = 0.0f;
    }
    if (D_80025BE8->unk0C(0, 1) > 0.7f || D_80025BE8->unk10(0, 0x800) != 0) {
        if (D_slct_D0201C == 0.0f || D_slct_D0201C > 0.2f) {
            D_slct_D018B4 -= 3;
            if (D_slct_D018B4 < 0) {
                *p = D_slct_D018B4 + 9;
            }
            while (D_8002CD98.unk268[D_slct_D018B4] == 0) {
                D_slct_D018B4 -= 3;
                if (D_slct_D018B4 < 0) {
                    *p = D_slct_D018B4 + 9;
                }
            }
        }
        if (D_slct_D0201C > 0.2f) {
            D_slct_D0201C = 0.0f;
        }
        D_slct_D0201C += D_80025D70;
    } else {
        D_slct_D0201C = 0.0f;
    }
    if (D_80025BE8->unk0C(0, 1) < -0.7f || D_80025BE8->unk10(0, 0x400) != 0) {
        if (D_slct_D02020 == 0.0f || D_slct_D02020 > 0.2f) {
            D_slct_D018B4 += 3;
            if (D_slct_D018B4 >= 10) {
                *p = D_slct_D018B4 - 9;
            }
            while (D_8002CD98.unk268[D_slct_D018B4] == 0) {
                D_slct_D018B4 += 3;
                if (D_slct_D018B4 >= 9) {
                    *p = D_slct_D018B4 - 9;
                }
            }
        }
        if (D_slct_D02020 > 0.2f) {
            D_slct_D02020 = 0.0f;
        }
        D_slct_D02020 += D_80025D70;
    } else {
        D_slct_D02020 = 0.0f;
    }
    while (D_slct_D018B4 >= 9) {
        *p = D_slct_D018B4 - 9;
    }
    while (D_slct_D018B4 < 0) {
        *p = D_slct_D018B4 + 9;
    }
    if (old != D_slct_D018B4) {
        D_80025C08->unk74();
        D_80025C48->unk08();
        D_80025C14->unk08(D_slct_B002DC);
        D_slct_B002DC = D_80025C14->unk04();
        D_80025C14->unk1C(D_slct_B002DC, 9, D_slct_D0182C[D_slct_D018B4], 0);
    }
    D_80025CF0.unk44 = D_80025C84->unk08(D_slct_D018B4);
}

void func_slct_092F0(void) {
    s32 i;
    s32 k;
    s32 list[2] = { -1, -1 };
    static f32 D_slct_D02034 = 0.5f;

    switch (*(u16 *)&D_slct_B002C4) {
        case 0:
            D_80025C14->unk1C(D_slct_B002B0[0], 9, D_slct_D017D0[0], 2, 160 - D_80025C14->unk14(D_slct_B002B0[0]) / 2, 100, 3, 1, 0);
            list[0] = 0;
            D_80025C14->unk1C(D_slct_B002B0[1], 9, D_slct_D017D0[1], 2, 160 - D_80025C14->unk14(D_slct_B002B0[1]) / 2, 50, 3, 1, 0);
            list[1] = 1;
            break;
        case 1:
            switch (D_80025CF0.unk174) {
                case 0:
                    k = 3;
                    break;
                case 1:
                    k = 5;
                    break;
                case 2:
                    k = 4;
                    break;
            }
            D_80025C14->unk1C(D_slct_B002B0[k], 9, D_slct_D017D0[k], 2, 160 - D_80025C14->unk14(D_slct_B002B0[k]) / 2, 0, 3, 1, 0);
            list[1] = k;
            D_80025C14->unk1C(D_slct_B002B0[2], 9, D_slct_D017D0[2], 2, 160 - D_80025C14->unk14(D_slct_B002B0[2]) / 2, D_80025C14->unk18(D_slct_B002B0[k]), 3, 1, 0);
            list[0] = 2;
            break;
        case 2:
            D_80025C14->unk1C(D_slct_B002B0[6], 9, D_slct_D017D0[6], 2, 17, 135, 3, 1, 0);
            list[0] = 6;
            D_80025C14->unk1C(D_slct_B002B0[7], 9, D_slct_D017D0[7], 2, 100, 50, 3, 1, 0);
            list[1] = 7;
            break;
        case 3:
            break;
        case 4:
            break;
        case 5:
        default:
            D_80025C14->unk1C(D_slct_B002B0[9], 9, D_slct_D017D0[9], 2, 0, 0, 3, 1, 0);
            D_slct_D02034 -= D_80025D70;
            list[0] = 9;
            if (D_slct_D02034 < -0.5f) {
                D_slct_D02034 = 0.5f;
            }
            if (D_slct_D02034 > 0.0f) {
                D_80025C00->unk04(1);
                D_slct_B00030->text(270 - D_80025C00->unk18(D_slct_D00E7C[D_80025CF0.unk174]), 23, 1, 251, 204, 30, 255, D_slct_D00E7C[D_80025CF0.unk174], 1);
            }
            func_slct_15BE0(3);
            break;
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    /* These zero-valued conditions preserve IDO's scheduling boundaries. */
    if (list[0] != -1) {
        i = (u32)&list * 0U;
        if (!i) {
            i += i;
            i = D_slct_B002C4 * 0;
            do {
                D_80025C14->unk10(D_slct_B002B0[list[i]]);
                i++;
            } while (i < 2 && list[i] != -1);
        }
    }
    D_80025C44->unk54();
    i = (s32)&list * 0;
    k = D_slct_B002C4 | i;
    if (!i) {
        i += i;
        if (k == 5 + i * 0 && D_80025CF0.unk174 != 0) {
            D_80025C44->unk50();
            D_80025C44->unk10(0x1EE00000);
            switch (D_80025CF0.unk174) {
                case 1:
                    D_80025C44->unk14(0x5B5);
                    break;
                case 2:
                    D_80025C44->unk14(0x5B4);
                    break;
            }
            D_80025C44->rect(167, 278, 207, 217, 0.f, 1.0f, 0.f, 1.0f);
            D_80025C44->unk54();
        }
    }
}
void func_slct_099A0(void) {
    s32 r;
    s32 i;

    r = 0;
    if ((D_80025BE8->unk18(0, 0x10) != 0 || D_80025BE8->unk18(0, 0x20) != 0) && D_80025CF0.unk18C != 0) {
        D_8002CD98.unk258 = 6;
        D_8002CD98.unk25C = 11;
        D_8002CD98.unk264 = 9;
        for (i = 0; i < D_8002CD98.unk264; i++) {
            D_8002CD98.unk268[i] = 1;
        }
        D_8002CD98.unk260 = 4;
        i = 0;
        while (i < 18) {
            D_8002CD98.unk271[i] = 1;
            i++;
        }
        D_80025CF0.unk6FA4 = 1;
        D_slct_B002C4 = 5;
    }
    switch (D_slct_B002C4) {
        case 0:
            if (func_slct_016CC(3.0, 5.0) == 0) {
                return;
            }
            r = 8;
            break;
        case 1:
            if (func_slct_016CC(3.0, 5.0) == 0) {
                return;
            }
            r = 8;
            break;
        case 2:
            if (func_slct_016CC(2.0, 3.0) == 0) {
                return;
            }
            r = 8;
            break;
        case 3:
            if (func_slct_016CC(2.0, 3.0) == 0) {
                return;
            }
            r = 8;
            break;
        case 5:
            if (func_slct_016CC(3.0, 20.0) == 0) {
                return;
            }
            r = 8;
            break;
    }
    if (r == 8) {
        if (D_slct_B002C4 >= 5) {
            D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
            D_slct_B00180 = 1;
            D_slct_B0017C = 1;
        } else {
            D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
            D_slct_D018A8 = 2;
            D_slct_D018AC = 0;
        }
    }
}
void func_slct_09C94(void) {
    s32 i;

    D_slct_D018AC = 255;
    D_slct_D018A8 = 1;
    D_slct_D018BC = 1;
    D_slct_B001BC = &D_slct_D00230;
    D_slct_B001C0 = NULL;
    switch (D_80025CF0.unk174) {
        case 0:
            break;
        case 1:
            uvFtAcquire('UVTX', 0x5B5);
            break;
        case 2:
            uvFtAcquire('UVTX', 0x5B4);
            break;
    }
    func_slct_15EF4();
    D_80025C78->unkE0(0xAB);
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xDB);
    for (i = 0; i < 10; i++) {
        D_slct_B002B0[i] = D_80025C14->unk04();
        uvFtAcquire('UVBT', D_slct_D017D0[i]);
    }
    if (D_80025CF0.unk17D == 0 && D_80025CF0.unkC == 0) {
        D_slct_D018AC = 255;
        D_slct_D018A8 = 1;
        D_slct_D018BC = 1;
        func_slct_02E98(&D_slct_D002C8);
        return;
    }
    D_slct_D018BC = 1;
    D_slct_B002C4 = 0;
    if (D_80025CF0.unk17D != 0 && D_80025CF0.unkC != 0) {
        D_80025CF0.unkC = 0;
        D_slct_B002C4 = 5;
        D_slct_D018AC = 255;
        D_slct_D018A8 = 1;
    }
}
void func_slct_09EA4(void) {
    s32 i;

    D_80025C08->unk74();
    D_80025C48->unk08();
    for (i = 0; i < 10; i++) {
        uvFtRelease('UVBT', D_slct_D017D0[i]);
        D_80025C14->unk08(D_slct_B002B0[i]);
        D_slct_B002B0[i] = -1;
    }
    switch (D_80025CF0.unk174) {
        case 0:
            break;
        case 1:
            uvFtRelease('UVTX', 0x5B5);
            break;
        case 2:
            uvFtRelease('UVTX', 0x5B4);
            break;
    }
    D_slct_D018BC = 2;
}
void func_slct_09FC8(void) {
    func_slct_15EF4();
    D_80025C78->unkE0(0xAB);
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xDB);
    D_slct_B002C4++;
    func_slct_017E0();
    if (D_slct_B002C4 == 4 || D_slct_B002C4 == 3) {
        func_slct_15A34(1);
    }
    if (D_slct_B002C4 >= 5) {
        func_slct_02E34();
        func_slct_15C78();
        D_80025C78->unk3C(D_80025CF0.unk18);
        D_80025BE4->unk2C();
        D_80025C78->unk34(0);
        D_80025C78->unk38(0);
        func_slct_02E98(&D_slct_D002C8);
    }
}
void func_slct_0A104(void) {
    s32 x;
    s32 k;
    s32 i;
    char buf[16];
    s32 j;
    s32 n;

    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    D_80025C00->unk04(1);
    for (i = 0, n = 0; i < 5; i++, n += 8) {
        for (j = 0; j < 8; j++) {
            x = j * 28 + 61;
            k = n + j;
            D_80025C18->sprintf(buf, "%c", D_slct_D01878[k]);
            if (k == D_slct_D018C0) {
                D_slct_B00030->text(x - D_80025C00->unk18(buf) / 2, 185 - i * 23, 1, 251, 204, 30, 255, buf, 1);
            } else {
                D_slct_B00030->text(x - D_80025C00->unk18(buf) / 2, 185 - i * 23, 1, 255, 255, 255, 255, buf, 1);
            }
        }
        D_80025C00->unk28();
    }
    k = 185 - i * 23;
    for (i = 40, x = 96; i < 43; i++, x += 64) {
        j = x;
        switch (i) {
            case 40:
                D_80025C18->sprintf(buf, "%s", D_slct_D012F0[D_80025CF0.unk174][0]);
                break;
            case 41:
                if (D_80025CF0.unk174 != 0) {
                    j = x + 4;
                }
                D_80025C18->sprintf(buf, "%s", D_slct_D012F0[D_80025CF0.unk174][1]);
                break;
            case 42:
                D_80025C18->sprintf(buf, "%s", D_slct_D012F0[D_80025CF0.unk174][2]);
                break;
        }
        if (i == D_slct_D018C0) {
            D_slct_B00030->text(j - D_80025C00->unk18(buf) / 2, k, 1, 251, 204, 30, 255, buf, 1);
        } else {
            D_slct_B00030->text(j - D_80025C00->unk18(buf) / 2, k, 1, 255, 255, 255, 255, buf, 1);
        }
    }
    D_80025C00->unk04(0);
    D_slct_B00030->text(160 - D_80025C00->unk18(D_80025CF0.unk150) / 2, 43, 0, 30, 227, 255, 255, D_80025CF0.unk150, 1);
}
void func_slct_0A5E0(void) {
    s32 hw;

    func_slct_15EF4();
    uvFtAcquire('UVBT', D_slct_D017E4[0]);
    if (D_slct_D018B8 == -1) {
        D_slct_D018B8 = D_80025C14->unk04();
    }
    D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[0], 0);
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
    D_slct_B00184 = 15;
    D_slct_B002A8 = 3;
    D_80025C18->sprintf(D_80025CF0.unk150, "%s", D_80025CF0.unk160);
    if (D_80025CF0.unk170 > 0) {
        D_slct_D018C0 = 42;
    } else {
        D_slct_D018C0 = 0;
    }
}
void func_slct_0A778(void) {
    func_slct_017E0();
    D_80025C18->sprintf(D_80025CF0.unk160, "%s", D_80025CF0.unk150);
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', D_slct_D017E4[0]);
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
}












void func_slct_0A820(void) {
    static f32 D_slct_D02038 = 0.0f;
    static f32 D_slct_D0203C = 0.0f;
    static f32 D_slct_D02040 = 0.0f;
    static f32 D_slct_D02044 = 0.0f;

    if (D_80025C90->unk1C(0, 0x8000) != 0 || D_80025C90->unk1C(0, 0x1000) != 0) {
        if (D_slct_D018C0 == 42) {
            D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
            D_slct_B0017C = 1;
            D_slct_B00180 = 1;
            return;
        }
        if (D_slct_D018C0 == 41) {
            if (D_80025CF0.unk170 < 8) {
                D_80025CF0.unk150[D_80025CF0.unk170] = ' ';
                D_80025CF0.unk170++;
                D_80025CF0.unk150[D_80025CF0.unk170] = '\0';
            }
        } else if (D_slct_D018C0 == 40) {
            if (--D_80025CF0.unk170 < 0) {
                D_80025CF0.unk170 = 0;
            }
            D_80025CF0.unk150[D_80025CF0.unk170] = '\0';
        } else if (D_80025CF0.unk170 < 8) {
            D_80025CF0.unk150[D_80025CF0.unk170] = D_slct_D01878[D_slct_D018C0];
            D_80025CF0.unk170++;
            D_80025CF0.unk150[D_80025CF0.unk170] = '\0';
        }
        if (D_80025CF0.unk170 == 8) {
            D_slct_D018C0 = 42;
        }
    }
    if (D_80025C90->unk1C(0, 0x4000) != 0) {
        D_slct_B001C8 = D_slct_D019D8[1];
        D_slct_B0017C = 1;
        D_slct_B00180 = 0;
        return;
    }
    if (D_80025C90->unk2C(0, 0) < -0.7f || D_80025C90->unk28(0, 2) != 0 || D_80025C90->unk28(0, 0x200) != 0) {
        if (D_slct_D02038 == 0.0f || D_slct_D02038 > 0.2f) {
            if (D_slct_D018C0 == 40) {
                D_slct_D018C0 = 42;
            } else if (!(D_slct_D018C0 % 8)) {
                D_slct_D018C0 += 7;
            } else {
                D_slct_D018C0--;
            }
            if (D_slct_D018C0 < 0) {
                D_slct_D018C0 += 8;
            }
        }
        if (D_slct_D02038 > 0.2f) {
            D_slct_D02038 = 0.0f;
        }
        D_slct_D02038 += D_80025CF0.unk80;
    } else {
        D_slct_D02038 = 0.0f;
    }
    if (D_80025C90->unk2C(0, 0) > 0.7f || D_80025C90->unk28(0, 1) != 0 || D_80025C90->unk28(0, 0x100) != 0) {
        if (D_slct_D0203C == 0.0f || D_slct_D0203C > 0.2f) {
            if (D_slct_D018C0 == 42) {
                D_slct_D018C0 = 40;
            } else if (D_slct_D018C0 % 8 == 7) {
                D_slct_D018C0 -= 7;
            } else {
                D_slct_D018C0++;
            }
            if (D_slct_D018C0 >= 43) {
                D_slct_D018C0 = 40;
            }
        }
        if (D_slct_D0203C > 0.2f) {
            D_slct_D0203C = 0.0f;
        }
        D_slct_D0203C += D_80025CF0.unk80;
    } else {
        D_slct_D0203C = 0.0f;
    }
    if (D_80025C90->unk2C(0, 1) > 0.7f || D_80025C90->unk28(0, 8) != 0 || D_80025C90->unk28(0, 0x800) != 0) {
        if (D_slct_D02040 == 0.0f || D_slct_D02040 > 0.2f) {
            if (D_slct_D018C0 == 0 || D_slct_D018C0 == 1 || D_slct_D018C0 == 2) {
                D_slct_D018C0 = 40;
            } else if (D_slct_D018C0 == 3 || D_slct_D018C0 == 4) {
                D_slct_D018C0 = 41;
            } else if (D_slct_D018C0 == 5 || D_slct_D018C0 == 6 || D_slct_D018C0 == 7) {
                D_slct_D018C0 = 42;
            } else if (D_slct_D018C0 == 40) {
                D_slct_D018C0 = 33;
            } else if (D_slct_D018C0 == 41) {
                D_slct_D018C0 = 35;
            } else if (D_slct_D018C0 == 42) {
                D_slct_D018C0 = 38;
            } else {
                D_slct_D018C0 -= 8;
            }
            if (D_slct_D018C0 < 0) {
                D_slct_D018C0 = 42;
            }
        }
        if (D_slct_D02040 > 0.2f) {
            D_slct_D02040 = 0.0f;
        }
        D_slct_D02040 += D_80025CF0.unk80;
    } else {
        D_slct_D02040 = 0.0f;
    }
    if (D_80025C90->unk2C(0, 1) < -0.7f || D_80025C90->unk28(0, 4) != 0 || D_80025C90->unk28(0, 0x400) != 0) {
        if (D_slct_D02044 == 0.0f || D_slct_D02044 > 0.2f) {
            if (D_slct_D018C0 == 32 || D_slct_D018C0 == 33 || D_slct_D018C0 == 34) {
                D_slct_D018C0 = 40;
            } else if (D_slct_D018C0 == 35 || D_slct_D018C0 == 36) {
                D_slct_D018C0 = 41;
            } else if (D_slct_D018C0 == 37 || D_slct_D018C0 == 38 || D_slct_D018C0 == 39) {
                D_slct_D018C0 = 42;
            } else if (D_slct_D018C0 == 40) {
                D_slct_D018C0 = 1;
            } else if (D_slct_D018C0 == 41) {
                D_slct_D018C0 = 3;
            } else if (D_slct_D018C0 == 42) {
                D_slct_D018C0 = 6;
            } else {
                D_slct_D018C0 += 8;
            }
            if (D_slct_D018C0 >= 43) {
                D_slct_D018C0 = 0;
            }
        }
        if (D_slct_D02044 > 0.2f) {
            D_slct_D02044 = 0.0f;
        }
        D_slct_D02044 += D_80025CF0.unk80;
    } else {
        D_slct_D02044 = 0.0f;
    }
}
void func_slct_0B070(void) {
    s16 cursor;
    s32 i;

    cursor = D_slct_B001BC->lists->cursor;
    func_slct_01D04();
    if (cursor != D_slct_B001BC->lists->cursor) {
        D_slct_D01940 = 1;
    }
    func_slct_168C4(0.0f, 0.0f, -20.0f);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_0B13C(void) {
}
void func_slct_0B144(void) {
    s32 w;
    s32 i;

    if (D_80025CF0.unk24 >= 2) {
        D_80025C00->unk04(1);
        D_80025C00->unk0C(90, 90, 90, 255);
        D_80025C00->unk24(268 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][0]), 206, D_slct_D011C4[D_80025CF0.unk174][0]);
        D_80025C00->unk24(268 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][1]), 20, D_slct_D011C4[D_80025CF0.unk174][1]);
        D_80025C00->unk04(0);
        if (D_slct_B00294[0] != 0) {
            w = D_80025C00->unk18(D_slct_D011F4[D_80025CF0.unk174]);
            D_slct_B00030->text(D_slct_B001BC->pos[1].x - w, D_slct_B001BC->pos[1].y - (D_80025C00->unk1C() + D_slct_B001BC->spacing) / 2, 0, 210, 210, 210, 255, D_slct_D011F4[D_80025CF0.unk174], 1);
        }
        if (D_slct_B00294[1] != 0) {
            w = D_80025C00->unk18(D_slct_D011F4[D_80025CF0.unk174]);
            D_slct_B00030->text(D_slct_B001BC->pos[2].x - w, D_slct_B001BC->pos[2].y - (D_80025C00->unk1C() + D_slct_B001BC->spacing) / 2, 0, 210, 210, 210, 255, D_slct_D011F4[D_80025CF0.unk174], 1);
        }
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_slct_B00294[i] == 1) {
            D_80025C78->unk24(i);
        }
    }
}
void func_slct_0B458(void) {
    s16 cursor;
    s32 i;

    cursor = D_slct_B001BC->lists->cursor;
    func_slct_01D04();
    if (cursor != D_slct_B001BC->lists->cursor) {
        D_slct_D0193C = 1;
    }
    func_slct_168C4(D_slct_B00300.x, D_slct_B00300.y, -10.0f);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_0B52C(void) {
}
void func_slct_0B534(void) {
    s16 cursor;
    s32 i;

    cursor = D_slct_B001BC->lists->cursor;
    func_slct_01D04();
    if (cursor != D_slct_B001BC->lists->cursor) {
        D_slct_D01950 = 1;
    }
    func_slct_168C4(0.0f, 0.0f, -10.0f);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_0B600(void) {
}
void func_slct_0B608(void) {
    s16 cursor;
    s32 i;

    cursor = D_slct_B001BC->lists->cursor;
    func_slct_01D04();
    if (cursor != D_slct_B001BC->lists->cursor) {
        D_slct_D01948 = 1;
    }
    switch (D_slct_B001BC->lists->cursor) {
        case 0:
            for (i = 0; i < 8; i++) {
                func_slct_16A50(i, 1);
            }
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                func_slct_16A50(i, 1);
            }
            for (i = 2; i < 8; i++) {
                func_slct_16A50(i, 0);
            }
            break;
        case 2:
            func_slct_16A50(0, 1);
            for (i = 1; i < 8; i++) {
                func_slct_16A50(i, 0);
            }
            break;
    }
}
void func_slct_0B724(void) {
    func_slct_168C4(0.0f, 0, -10.0f);
}
void func_slct_0B74C(void) {
    s32 i;
    s32 hw;

    func_slct_15EF4();
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xAB);
    D_slct_B002A8 = 0;
    D_slct_B00184 = 9;
    for (i = 0; i < D_slct_B001BC->nLists; i++) {
        D_slct_B001BC->lists[i].cursor = D_slct_B00030->firstItem(&D_slct_B001BC->lists[i]);
    }
    D_slct_D018C4 = 0;
    uvFtAcquire('UVBT', D_slct_D017FC[D_slct_D018C4]);
    uvFtAcquire('UVBT', D_slct_D01808[D_slct_D018C4]);
    uvFtAcquire('UVBT', D_slct_D017E4[D_slct_D018C4]);
    D_slct_B002D6 = D_80025C14->unk04();
    D_slct_B002D4 = D_80025C14->unk04();
    if (D_slct_D018B8 == -1) {
        D_slct_D018B8 = D_80025C14->unk04();
    }
    D_80025C14->unk1C(D_slct_B002D4, 9, D_slct_D017FC[D_slct_D018C4], 0);
    D_80025C14->unk1C(D_slct_B002D6, 9, D_slct_D01808[D_slct_D018C4], 0);
    D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[D_slct_D018C4], 0);
    hw = D_80025C14->unk14(D_slct_B002D4) / 2;
    D_80025C14->unk1C(D_slct_B002D4, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D4), 11, 1, 12, 0, 3, 0, 0);
    hw = D_80025C14->unk14(D_slct_B002D6) / 2;
    D_80025C14->unk1C(D_slct_B002D6, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D6), 11, 1, 12, 0, 3, 0, 0);
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
}
void func_slct_0BB14(void) {
    char buf[52];
    s32 i;
    s32 y;
    char fmt[20] = "%2.2d:%02.2d.%02.2d";

    if (D_80025CF0.unk174 == 2) {
        fmt[5] = '\'';
        fmt[12] = '"';
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    D_80025C00->unk04(1);
    y = 124;
    D_80025C00->unk0C(0, 0, 0, 255);
    for (i = 0; i < 5; i++) {
        if (D_80025CF0.unk174 != 2) {
            D_80025C18->sprintf(buf, "%d. %s", i + 1, D_8002CD98.records[D_slct_D018C4].name[i]);
        } else {
            D_80025C18->sprintf(buf, "%d %s", i + 1, D_8002CD98.records[D_slct_D018C4].name[i]);
        }
        D_slct_B00030->text(65, y, 1, 255, 255, 255, 255, buf, 1);
        D_80025C18->sprintf(buf, fmt, (s32)D_8002CD98.records[D_slct_D018C4].time[i] / 60, (s32)D_8002CD98.records[D_slct_D018C4].time[i] % 60, (s32)((D_8002CD98.records[D_slct_D018C4].time[i] - (s32)D_8002CD98.records[D_slct_D018C4].time[i]) * 100.0f));
        D_slct_B00030->text(254 - D_80025C00->unk18(buf), y, 1, 255, 255, 255, 255, buf, 1);
        y = y - D_80025C00->unk1C() - 4;
    }
    func_slct_1A5BC(D_slct_B001BC->pos->x, D_slct_B001BC->pos->y, 0);
}
void func_slct_0BEC8(void) {
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', D_slct_D017FC[D_slct_D018C4]);
    uvFtRelease('UVBT', D_slct_D01808[D_slct_D018C4]);
    uvFtRelease('UVBT', D_slct_D017E4[D_slct_D018C4]);
    D_80025C14->unk08(D_slct_B002D6);
    D_80025C14->unk08(D_slct_B002D4);
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
}
void func_slct_0BFD0(void) {
    func_slct_01964(&D_80025CF0.unk180, 0, 2);
}
void func_slct_0BFFC(void) {
    s32 max;
    s32 hw;
    s32 old;

    if (D_8002CD98.unk258 - 1 >= 6) {
        max = 5;
    } else {
        max = D_8002CD98.unk258 - 1;
    }
    D_80025C08->unk74();
    D_80025C48->unk08();
    old = D_slct_D018C4;
    func_slct_01964(&D_slct_D018C4, 0, max);
    if (old != D_slct_D018C4) {
        uvFtRelease('UVBT', D_slct_D017FC[old]);
        uvFtRelease('UVBT', D_slct_D01808[old]);
        uvFtRelease('UVBT', D_slct_D017E4[old]);
        D_80025C14->unk08(D_slct_B002D6);
        D_80025C14->unk08(D_slct_B002D4);
        D_80025C14->unk08(D_slct_D018B8);
        D_slct_D018B8 = -1;
        uvFtAcquire('UVBT', D_slct_D017FC[D_slct_D018C4]);
        uvFtAcquire('UVBT', D_slct_D01808[D_slct_D018C4]);
        uvFtAcquire('UVBT', D_slct_D017E4[D_slct_D018C4]);
        D_slct_B002D6 = D_80025C14->unk04();
        D_slct_B002D4 = D_80025C14->unk04();
        D_slct_D018B8 = D_80025C14->unk04();
        D_80025C14->unk1C(D_slct_B002D4, 9, D_slct_D017FC[D_slct_D018C4], 0);
        D_80025C14->unk1C(D_slct_B002D6, 9, D_slct_D01808[D_slct_D018C4], 0);
        D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[D_slct_D018C4], 0);
        hw = D_80025C14->unk14(D_slct_B002D4) / 2;
        D_80025C14->unk1C(D_slct_B002D4, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D4), 11, 1, 12, 0, 3, 0, 0);
        hw = D_80025C14->unk14(D_slct_B002D6) / 2;
        D_80025C14->unk1C(D_slct_B002D6, 2, 160 - hw, 208 - D_80025C14->unk18(D_slct_B002D6), 11, 1, 12, 0, 3, 0, 0);
        hw = D_80025C14->unk14(D_slct_D018B8) / 2;
        D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
    }
}









void func_slct_0C454(void) {
    s32 i;
    Mtx4F m1;
    Mtx4F m2;
    f32 x[8] = { -127.0f, -150.0f, -155.0f, -140.0f, -139.0f, -120.0f, -121.0f, -108.0f };
    f32 y[8] = { -8.0f, 6.0f, 3.0f, 7.0f, -4.0f, -2.0f, -17.0f, -19.0f };
    f32 z[8] = { 125.6f, 132.1f, 134.1f, 129.1f, 127.1f, 126.1f, 126.1f, 126.1f };
    f32 pitch[8] = { 0.0f, 25.0f, 25.0f, 20.0f, 17.0f, 0.0f, 0.0f, 0.0f };
    f32 roll[8] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    f32 yaw[8] = { 55.0f, 65.0f, 60.0f, 60.0f, 57.0f, 65.0f, 55.0f, 60.0f };

    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    D_slct_B00184 = 3;
    D_slct_D018E0 = 10.0f;
    func_slct_017E0();
    if (D_80025CF0.unk24 >= 2) {
        D_slct_D00764[1].unk2 = 2;
    } else {
        D_slct_D00764[1].unk2 = 1;
    }
    uvFtAcquire('UVTR', 0xB);
    uvFtAcquire('UVEN', 0);
    (*D_slct_B001B8)->env = 0;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 0xB);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0);
    D_80025BFC->identity(&m2);
    m2.m[3][1] = -8.0f;
    D_80025BFC->translate(&m2, x[0], y[0], z[0]);
    (*D_slct_B001B8)->unkF8 = -8.0f;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    for (i = 0; i < 8; i++) {
        D_80025BFC->identity(&m1);
        D_80025BFC->translate(&m1, x[i], y[i], z[i]);
        D_80025BFC->rotate(&m1, yaw[i] * 0.01745329f, 'z');
        D_80025BFC->rotate(&m1, pitch[i] * 0.01745329f, 'x');
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, i, 0);
        func_slct_16A50(i, 1);
    }
    D_slct_D018BC = 3;
    D_slct_B002A8 = 0;
    func_slct_16794(0.0f, 0.0f, 0.0f, -10.0f, 0.0f);
}
void func_slct_0C96C(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        func_slct_16A50(i, 0);
    }
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 0xB);
    uvFtRelease('UVEN', 0);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_0CA50(void) {
    func_slct_01964(&D_80025CF0.unk28, 0, 7);
    if (D_slct_B00030->button(0, D_slct_B001BC->lists) == 8) {
        D_slct_B00190[0][0] = 1;
        func_slct_039B0();
    }
}
void func_slct_0CAB8(void) {
    func_slct_15E80(0);
    D_80025CF0.unk28 = 7;
    func_slct_03A38();
}
void func_slct_0CAE8(void) {
    func_slct_15E80(1);
    D_80025CF0.unk28 = 1;
    func_slct_03A38();
}
void func_slct_0CB18(void) {
    func_slct_15E80(2);
    D_80025CF0.unk28 = 0;
    D_80025CF0.unk6F74 = 5;
    func_slct_039B0();
}
void func_slct_0CB50(void) {
    D_80025CF0.unk180 = 0;
    func_slct_039B0();
}
void func_slct_0CB74(void) {
    D_80025CF0.unk180 = 1;
    func_slct_039B0();
}
void func_slct_0CB9C(void) {
    D_80025CF0.unk180 = 2;
    func_slct_039B0();
}
void func_slct_0CBC4(void) {
    D_80025CF0.unk180 = 3;
    func_slct_039B0();
}
void func_slct_0CBEC(void) {
    s32 i;
    Mtx4F m1;
    Mtx4F m2;
    f32 x[2] = { -19.483f, -19.112f };
    f32 y[2] = { 60.682f, 60.614f };
    f32 z[2] = { 33.374f, 31.0f };
    f32 yaw[2] = { 93.0f, 91.0f };
    f32 pitch[2] = { 0.0f, -12.0f };

    func_slct_15EF4();
    D_80025C78->unk28(D_80025CF0.unk24);
    D_80025C78->unkE0(0xDB);
    func_slct_017E0();
    D_slct_B002A8 = 5;
    D_slct_B00184 = 6;
    D_slct_D018E0 = 10.0f;
    uvFtAcquire('UVTR', 3);
    uvFtAcquire('UVEN', 0x12);
    (*D_slct_B001B8)->env = 0x12;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 3);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0x12);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    if (D_80025CF0.unk24 >= 2) {
        m2.m[3][1] = -8.3f;
        (*D_slct_B001B8)->unkF8 = -8.3f;
        m2.m[3][0] = 1.3f;
    } else {
        m2.m[3][1] = -6.75f;
        (*D_slct_B001B8)->unkF8 = -6.75f;
        m2.m[3][0] = 0.7f;
    }
    if (D_80025CF0.unk24 < 2) {
        D_80025BFC->translate(&m2, x[0], y[0], z[0]);
    } else {
        D_80025BFC->translate(&m2, x[0], y[0], z[1] + (z[0] - z[1]) - 0.6f);
    }
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_80025BFC->identity(&m1);
        D_80025BFC->translate(&m1, x[i], y[i], z[i]);
        D_80025BFC->rotate(&m1, yaw[i] * 0.01745329f, 'z');
        D_80025BFC->rotate(&m1, pitch[i] * 0.01745329f, 'x');
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, D_80025CF0.unk138[i].unk2, 0);
        func_slct_16A50(i, 1);
    }
    D_slct_D018BC = 3;
    if (D_80025CF0.unk24 >= 2) {
        func_slct_16794(1.3f + D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -18.5f, D_slct_B002FC);
    } else {
        func_slct_16794(0.7f + D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -17.5f, D_slct_B002FC);
    }
    D_slct_D00978[0].count = 2;
    D_slct_D00978[1].count = 2;
}
void func_slct_0D134(void) {
    s32 i;

    for (i = 0; i < D_80025CF0.unk24; i++) {
        func_slct_16A50(i, 0);
    }
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 3);
    uvFtRelease('UVEN', 0x12);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
    func_slct_017E0();
}
void func_slct_0D234(void) {
    D_80025CF0.unk138[D_slct_D018B0].unk4 = 1;
}
void func_slct_0D25C(void) {
    D_80025CF0.unk138[D_slct_D018B0].unk4 = 0;
}
void func_slct_0D280(void) {
    s32 unused;
    s32 hw;

    uvFtAcquire('UVBT', 0x1D);
    uvFtAcquire('UVTX', 0x5B6);
    uvFtAcquire('UVTX', 0x5B7);
    D_slct_B00184 = 13;
    D_slct_B002D8 = D_80025C14->unk04();
    D_80025C14->unk1C(D_slct_B002D8, 9, 0x1D, 0);
    hw = D_80025C14->unk14(D_slct_B002D8) / 2;
    D_80025C14->unk1C(D_slct_B002D8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_B002D8) / 2, 3, 1, 0);
    D_slct_D018B0 = D_slct_D01908;
    func_slct_15EF4();
    D_80025C78->unkE0(0xC);
    D_80025C78->unk28(2);
    D_80025C78->unk24(1 - D_slct_D018B0);
    D_slct_D0040C.lists->items[0].text[D_80025CF0.unk174] = D_slct_D00F90[D_80025CF0.unk174][D_80025CF0.unk7050[D_slct_D018B0]];
    D_slct_D0040C.lists->cursor = 0;
    D_slct_D01918 = -1;
}
void func_slct_0D488(void) {
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', 0x1D);
    uvFtRelease('UVTX', 0x5B6);
    uvFtRelease('UVTX', 0x5B7);
    D_80025C14->unk08(D_slct_B002D8);
}
void func_slct_0D514(void) {
    Mtx4F proj;
    Mtx4F view;
    Mtx4F saved;
    MenuPos *pos;
    s32 h;
    s32 w;

    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_B002D8);
    D_80025C44->unk54();
    D_80025BDC->unk04((*D_slct_B001B8)->chan, 1, &saved, 0);
    w = D_80025C08->unk88();
    h = D_80025C08->unk84();
    D_80025C08->unk58(0, w, 0, h);
    w = D_80025C08->unk88();
    h = D_80025C08->unk84();
    D_80025BFC->ortho(&proj, 0.0f, w - 1, 0.0f, h - 1);
    D_80025BFC->unk74(&proj);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025BFC->identity(&view);
    D_80025BFC->unk7C(&view);
    func_slct_10AA8();
    D_80025BFC->unk70();
    D_80025C44->unk54();
    if (D_slct_D01918 == -1) {
        pos = D_slct_B001BC->pos;
        func_slct_1A5BC(pos->x, pos->y, D_slct_D018B0);
    }
    D_80025C00->unk04(11);
    D_slct_B00030->text((320 - D_80025C00->unk18(D_slct_D015F0[D_80025CF0.unk174][2])) / 2, 55, 11, 210, 210, 210, 255, D_slct_D015F0[D_80025CF0.unk174][2], 1);
}

// controller configurations (Standard, Trigger, Wheel, Custom): the button for each action
Rec24 D_slct_D02130[4] = {
    { { 0x8000, 0x4000, 4, 0x10, 0x2000, 1, 0x20, 8, 2 } },
    { { 0x2000, 0x8000, 0x4000, 0x10, 4, 1, 0x20, 8, 2 } },
    { { 0, 0, 0x4000, 0x810, 0x420, 1, 0x2000, 8, 0x8000 } },
    { { 0x8000, 0x4000, 4, 0x10, 0x2000, 1, 0x20, 8, 2 } },
};
ButtonLabel D_slct_D021C0[13] = {
    { 0x20, func_slct_11204 },
    { 0x800, func_slct_11250 },
    { 0x200, func_slct_1129C },
    { 0x400, func_slct_112D8 },
    { 0x100, func_slct_11324 },
    { 0x2000, func_slct_11370 },
    { 2, func_slct_113BC },
    { 0x10, func_slct_11408 },
    { 8, func_slct_11454 },
    { 1, func_slct_114A0 },
    { 4, func_slct_114DC },
    { 0x8000, func_slct_11528 },
    { 0x4000, func_slct_11574 },
};
s32 D_slct_D02228[13] = { 0x20, 0x800, 0x200, 0x400, 0x100, 0x2000, 2, 0x10, 8, 1, 4, 0x8000, 0x4000 };
// indices into the button names D_slct_D0153C; the first nine can be assigned
s32 D_slct_D0225C[11] = { 0xB, 0xC, 0xA, 7, 5, 9, 0, 8, 6, 0xD, 0xE };
// action names per language
char *D_slct_D02288[3][11] = {
    { "Gas", "Brake", "Hand Brake", "Shift Up", "Shift Down", "Horn", "Abort", "Camera", "Mirror", "Pause", "Steer" },
    { "Gas", "Bremsen", "Handbremse", "Gang Rauf", "Gang Runter", "Hupe", "Abbrechen", "Kamera", "Spiegel", "Pause", "Lenken" },
    { "Acc)l)rer", "Freiner", "Frein Main", "BV +1", "BV -1", "Klaxon", "Abandon", "Cam)ra", "R)tro", "Pause", "Direction" },
};

void func_slct_0D844(s32 arg0) {
    if (arg0 != 3) {
        D_80025CF0.unk6FC0[D_slct_D018B0] = D_slct_D02130[arg0];
    }
}
s32 func_slct_0D8B4(s32 button) {
    s32 i;

    for (i = 0; i < 11; i++) {
        if (D_8002CCB0[0][i] & button) {
            return i;
        }
    }
    return -1;
}
void func_slct_0D98C(void) {
    func_slct_01FB0();
    if (D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4 == 0xB7) {
        func_slct_048D8();
    } else {
        func_slct_04888();
    }
}
void func_slct_0D9F8(void) {
    char buf[32];
    s32 h;

    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    D_80025C00->unk04(11);
    h = D_80025C00->unk1C() + D_slct_B001BC->spacing;
    if (D_slct_B001BC->lists->cursor == 0) {
        D_slct_B00030->text(190, D_slct_B001BC->pos->y, 11, 251, 204, 30, 255, D_slct_D01314[D_80025CF0.unk174][D_slct_D01920], 1);
    } else {
        D_slct_B00030->text(190, D_slct_B001BC->pos->y, 11, 210, 210, 210, 255, D_slct_D01314[D_80025CF0.unk174][D_slct_D01920], 1);
    }
    switch (D_slct_D01920) {
        case 0:
            if (D_8002CD98.unk271[0] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D0132C[D_80025CF0.unk174][D_80025CF0.unk7084]);
                if (D_slct_B001BC->lists->cursor == 2) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 2, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 2, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[1] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D0138C[D_80025CF0.unk174][D_80025CF0.unk7094]);
                if (D_slct_B001BC->lists->cursor == 3) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 3, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 3, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[2] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D013BC[D_80025CF0.unk174][D_80025CF0.unk708C]);
                if (D_slct_B001BC->lists->cursor == 4) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 4, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 4, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[3] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D013EC[D_80025CF0.unk174][D_80025CF0.unk7088]);
                if (D_slct_B001BC->lists->cursor == 5) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 5, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 5, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[4] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D01458[D_80025CF0.unk174][D_80025CF0.unk7090]);
                if (D_slct_B001BC->lists->cursor == 6) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 6, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 6, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[5] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D014AC[D_80025CF0.unk174][D_80025CF0.unk709C]);
                if (D_slct_B001BC->lists->cursor == 7) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 7, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 7, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[6] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D014DC[D_80025CF0.unk174][D_80025CF0.unk70A0]);
                if (D_slct_B001BC->lists->cursor == 8) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 8, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 8, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[7] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D0150C[D_80025CF0.unk174][D_80025CF0.unk7098]);
                if (D_slct_B001BC->lists->cursor == 9) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 9, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 9, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            D_80025C00->unk28();
            break;
        case 1:
            if (D_8002CD98.unk271[8] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D014C4[D_80025CF0.unk174][D_80025CF0.unk6FA4]);
                if (D_slct_B001BC->lists->cursor == 10) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 2, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 2, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[9] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D01614[D_80025CF0.unk174][D_80025CF0.unk6FA5]);
                if (D_slct_B001BC->lists->cursor == 11) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 3, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 3, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[10] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D01638[D_80025CF0.unk174][D_80025CF0.unk6FA6]);
                if (D_slct_B001BC->lists->cursor == 12) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 4, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 4, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[11] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D0165C[D_80025CF0.unk174][D_80025CF0.unk6FA7]);
                if (D_slct_B001BC->lists->cursor == 13) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 5, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 5, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[12] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D016B0[D_80025CF0.unk174][D_80025CF0.unk6FA8]);
                if (D_slct_B001BC->lists->cursor == 14) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 6, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 6, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[13] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D014C4[D_80025CF0.unk174][D_80025CF0.unk6FA9]);
                if (D_slct_B001BC->lists->cursor == 15) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 7, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 7, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            D_80025C00->unk28();
            if (D_8002CD98.unk271[14] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D016EC[D_80025CF0.unk174][D_80025CF0.unk6FAA]);
                if (D_slct_B001BC->lists->cursor == 16) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 8, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 8, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[15] != 0) {
                if (D_80025CF0.unk6FAB) {
                    D_80025C18->sprintf(buf, "%s %d", D_slct_D01710[D_80025CF0.unk174][1], D_80025CF0.unk6FAB);
                } else {
                    D_80025C18->sprintf(buf, "%s", D_slct_D01710[D_80025CF0.unk174][0]);
                }
                if (D_slct_B001BC->lists->cursor == 17) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 9, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 9, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[16] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D01728[D_80025CF0.unk174][D_80025CF0.unk6FAC]);
                if (D_slct_B001BC->lists->cursor == 18) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 10, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 10, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            if (D_8002CD98.unk271[17] != 0) {
                D_80025C18->sprintf(buf, "%s", D_slct_D01740[D_80025CF0.unk174][D_80025CF0.unk6FAD]);
                if (D_slct_B001BC->lists->cursor == 19) {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 11, 11, 251, 204, 30, 255, buf, 1);
                } else {
                    D_slct_B00030->text(190, D_slct_B001BC->pos->y - h * 11, 11, 210, 210, 210, 255, buf, 1);
                }
            }
            D_80025C00->unk28();
            break;
    }
}
void func_slct_0F0F8(void) {
    s32 hw;

    func_slct_15EF4();
    D_80025C78->unkE0(0xAB);
    D_slct_D018BC = 0;
    D_slct_B001BC->lists->cursor = 0;
    D_slct_B00184 = 12;
    uvFtAcquire('UVBT', 0x63);
    D_slct_D018B8 = D_80025C14->unk04();
    D_80025C14->unk1C(D_slct_D018B8, 9, 0x63, 0);
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
}
void func_slct_0F248(void) {
    uvFtRelease('UVBT', 0x63);
    D_80025C14->unk08(D_slct_D018B8);
    func_slct_04888();
}
void func_slct_0F294(void) {
    s32 *cur;
    s32 *save;
    s32 i;

    cur = D_80025CF0.unk6FC0[D_slct_D018B0].unk0;
    save = D_8002CD98.unk284[D_slct_D018B0];
    D_slct_B001C8 = D_slct_D019D8[8];
    D_slct_B0017C = 1;
    for (i = 0; i < 9; i++) {
        cur[i] = D_slct_D02228[D_slct_B00110[D_slct_D018B0][i]];
        save[i] = cur[i];
    }
}
s32 func_slct_0F430(s32 arg0) {
    s32 i;

    for (i = 0; i < 13; i++) {
        if (arg0 == D_slct_D02228[i]) {
            return i;
        }
    }
    return -1;
}
void func_slct_0F4BC(s32 player) {
    s32 i;
    s32 *cur;
    s32 *save;

    cur = D_80025CF0.unk6FC0[player].unk0;
    save = D_8002CD98.unk284[player];
    for (i = 0; i < 9; i++) {
        D_slct_B00110[player][i] = D_slct_D0225C[i];
        cur[i] = D_slct_D02228[D_slct_D0225C[i]];
        save[i] = D_slct_D02228[D_slct_D0225C[i]];
    }
    D_80025CF0.unk7050[i] = 0;
}
void func_slct_0F64C(s32 arg0) {
    s32 i;
    s32 *dst;
    s32 *src;

    dst = D_slct_B00110[arg0];
    src = D_8002CD98.unk284[arg0];
    for (i = 0; i < 9; i++) {
        dst[i] = func_slct_0F430(src[i]);
    }
}
void func_slct_0F6E0(void) {
    func_slct_0F4BC(D_slct_D018B0);
}
void func_slct_0F704(void) {
    s32 b;
    s32 i;
    s32 *map;
    s32 *sel;

    if (D_80025BE8->unk18(D_slct_D018B0, 0xFF3F) != 0) {
        if (D_80025BE8->unk18(D_slct_D018B0, 0x20) != 0) {
            b = 0;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x800) != 0) {
            b = 1;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x200) != 0) {
            b = 2;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x400) != 0) {
            b = 3;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x100) != 0) {
            b = 4;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x2000) != 0) {
            b = 5;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x2) != 0) {
            b = 6;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x10) != 0) {
            b = 7;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x8) != 0) {
            b = 8;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x1) != 0) {
            b = 9;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x4) != 0) {
            b = 10;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x8000) != 0) {
            b = 11;
        } else if (D_80025BE8->unk18(D_slct_D018B0, 0x4000) != 0) {
            b = 12;
        } else {
            return;
        }
        D_slct_D018FC = 0;
        D_slct_D01900 = 0.0f;
        map = D_slct_B00110[D_slct_D018B0];
        sel = map;
        sel += D_slct_D018F8;
        if (b != *sel) {
            for (i = 0; i < 9; i++) {
                if (b == map[i]) {
                    *sel ^= map[i];
                    map[i] ^= *sel;
                    *sel ^= map[i];
                    goto end;
                }
            }
            *sel = b;
        }
    }
end:;
}















void func_slct_0F9EC(void) {
    static s32 D_slct_D0230C = 0;
    static s32 D_slct_D02310 = 0;
    static s32 D_slct_D02314[2] = { 0, 0 };
    static s32 D_slct_D0231C[2] = { 0, 0 };
    s16 *p;

    p = &D_slct_D018F8;
    func_slct_15EF4();
    D_80025C78->unk28(2);
    D_80025C78->unk24(1 - D_slct_D018B0);
    D_80025C78->unkE0(0xDB);
    if (D_slct_D018FC != 0) {
        D_80025C78->unkE0(0xC);
        func_slct_0F704();
        return;
    }
    D_80025C78->unkD8(0xC);
    if (D_slct_D018F8 == 9) {
        D_80025C78->unkD8(0xDB);
    } else {
        D_80025C78->unkE0(0xDB);
    }
    if (D_80025BE8->unk18(D_slct_D018B0, 0x4000) != 0) {
        func_slct_0F294();
        D_slct_B001C8 = D_slct_D019D8[9];
        D_slct_B0017C = 1;
    }
    if (D_slct_D018F8 == 9) {
        D_slct_D0230C = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
        if (D_slct_D0231C[D_slct_D018B0] == 0 && D_slct_D0230C != 0) {
            D_slct_D018F4 = !D_slct_D018F4;
        }
    }
    D_slct_D02310 = D_slct_B00030->input(D_slct_B00190[0], D_slct_D018B0, D_slct_B001BC->lists);
    if (D_slct_D02314[D_slct_D018B0] == 0) {
        if (D_slct_D02310 == 3) {
            D_slct_D018F8--;
            if (D_slct_D018F8 < 0) {
                *p = 9;
            }
        }
        if (D_slct_D02310 == 4) {
            D_slct_D018F8++;
            if (D_slct_D018F8 >= 10) {
                D_slct_D018F8 = 0;
            }
        }
    }
    D_slct_D00454.lists->items->text[D_80025CF0.unk174] = D_slct_D00FC0[D_80025CF0.unk174][D_slct_D018F4];
    if (D_slct_D018F8 == 9) {
        D_slct_B001BC->lists->cursor = 0;
    } else {
        D_slct_B001BC->lists->cursor = -1;
    }
    if (D_80025BE8->unk18(D_slct_D018B0, 0x9000) != 0) {
        if (D_slct_D018F8 == 9) {
            if (D_slct_D018F4 != 0) {
                func_slct_0F6E0();
            } else {
                func_slct_0F294();
            }
        } else {
            D_slct_D018FC = 1;
            D_slct_D01900 = D_80025CF0.unk7C;
            D_slct_D01904 = 1;
        }
    }
    D_slct_D0231C[D_slct_D018B0] = D_slct_D0230C;
    D_slct_D02314[D_slct_D018B0] = D_slct_D02310;
}
void func_slct_0FDB4(void) {
    s32 i;
    s32 y;
    s32 w;

    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_B002D8);
    D_80025C44->unk54();
    D_80025C00->unk04(1);
    D_80025C00->unk0C(210, 210, 210, 255);
#line 5242
    y = 185; /* carries a line after the loop header's: scheduled after the i and i * 4 initialisations */
#line 5241
    for (i = 0; i < 11; i++) {
        if (i == 5) {
            D_80025C00->unk28();
        }
        if (i == 9 || i == 10) {
            /* the two zero terms raise the priority of i and i * 4 above y's (register order i, i * 4, y) */
            D_slct_B00030->text(52, y + ((i * 4) & 1) * 0 + (i & 2) * 0, 1, 210, 210, 210, 255, D_slct_D02288[D_80025CF0.unk174][i], 0);
            D_slct_B00030->text(138, y, 1, 210, 210, 210, 255, D_slct_D0153C[D_80025CF0.unk174][D_slct_D0225C[i]], 0);
        } else {
            if (i == D_slct_D018F8) {
                D_slct_B00030->text(52, y, 1, 251, 204, 30, 255, D_slct_D02288[D_80025CF0.unk174][i], 1);
            } else {
                D_slct_B00030->text(52, y, 1, 210, 210, 210, 255, D_slct_D02288[D_80025CF0.unk174][i], 1);
            }
            if (i == D_slct_D018F8) {
                if (D_slct_D018FC == 0) {
                    D_slct_B00030->text(138, y, 1, 251, 204, 30, 255, D_slct_D0153C[D_80025CF0.unk174][D_slct_B00110[D_slct_D018B0][i]], 1);
                }
            } else {
                D_slct_B00030->text(138, y, 1, 210, 210, 210, 255, D_slct_D0153C[D_80025CF0.unk174][D_slct_B00110[D_slct_D018B0][i]], 1);
            }
        }
        y -= 13;
    }
    D_80025C00->unk04(11);
    w = D_80025C00->unk18(D_slct_D015F0[D_80025CF0.unk174][D_slct_D018FC]);
    if (D_slct_D018FC != 0) {
        if (D_80025CF0.unk7C - D_slct_D01900 > 0.5f) {
            D_slct_D01900 = D_80025CF0.unk7C;
            D_slct_D01904 = !D_slct_D01904;
        }
        if (D_slct_D01904 != 0) {
            D_slct_B00030->text((320 - w) / 2, 15, 11, 210, 210, 210, 255, D_slct_D015F0[D_80025CF0.unk174][1], 1);
        }
    } else {
        D_slct_B00030->text((320 - w) / 2, 15, 11, 210, 210, 210, 255, D_slct_D015F0[D_80025CF0.unk174][0], 1);
    }
    func_slct_1A5BC(D_slct_B001BC->pos->x, D_slct_B001BC->pos->y, D_slct_D018B0);
}
void func_slct_103CC(void) {
    s32 *src;
    s32 hw;
    s32 i;

    src = D_8002CD98.unk284[D_slct_D018B0];
    uvFtAcquire('UVBT', 0x57);
    uvFtAcquire('UVTX', 0x5B6);
    uvFtAcquire('UVTX', 0x5B7);
    D_slct_D018F8 = 0;
    D_slct_D018F4 = 0;
    D_slct_B002D8 = D_80025C14->unk04();
    D_80025C14->unk1C(D_slct_B002D8, 9, 0x57, 0);
    hw = D_80025C14->unk14(D_slct_B002D8) / 2;
    D_80025C14->unk1C(D_slct_B002D8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_B002D8) / 2, 3, 1, 0);
    for (i = 0; i < 9; i++) {
        D_slct_B00110[D_slct_D018B0][i] = func_slct_0F430(src[i]);
    }
}
void func_slct_1057C(void) {
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVBT', 0x57);
    uvFtRelease('UVTX', 0x5B6);
    uvFtRelease('UVTX', 0x5B7);
    D_slct_B00180 = 1;
    D_80025C14->unk08(D_slct_B002D8);
}
void func_slct_10614(void) {
    s32 r;
    s32 a;
    s32 b;

    D_slct_B001C0 = D_slct_B001BC->parent;
    D_slct_B00190[D_slct_D018B0][1] = 1;
    D_slct_B00190[D_slct_D018B0][0] = 1;
    r = D_slct_B00030->leftRight(D_slct_D018B0, D_slct_B001BC);
    if (D_slct_B001B4 == 0) {
        if (r == 1) {
            D_80025CF0.unk7050[D_slct_D018B0]++;
            if (D_80025CF0.unk7050[D_slct_D018B0] >= 4) {
                D_80025CF0.unk7050[D_slct_D018B0] = 0;
            }
        }
        if (r == 2) {
            D_80025CF0.unk7050[D_slct_D018B0]--;
            if (D_80025CF0.unk7050[D_slct_D018B0] < 0) {
                D_80025CF0.unk7050[D_slct_D018B0] = 3;
            }
        }
        D_8002D064[D_slct_D018B0] = D_80025CF0.unk7050[D_slct_D018B0];
    }
    D_slct_D0040C.lists->items[0].text[D_80025CF0.unk174] = D_slct_D00F90[D_80025CF0.unk174][D_80025CF0.unk7050[D_slct_D018B0]];
    a = D_80025BE8->unk18(D_slct_D018B0, 0x9000);
    b = D_80025BE8->unk18(D_slct_D018B0, 0x4000);
    if (a != 0 || b != 0) {
        D_slct_B0017C = 1;
        D_slct_B00180 = 1;
        D_slct_B001C8 = D_slct_D019D8[1];
        switch (D_80025CF0.unk7050[D_slct_D018B0]) {
            case 0:
                func_slct_0D844(0);
                break;
            case 1:
                func_slct_0D844(1);
                break;
            case 2:
                func_slct_0D844(2);
                break;
            case 3:
                if (a != 0) {
                    D_slct_B00180 = 0;
                    D_slct_B001C8 = D_slct_D019D8[10];
                }
                break;
        }
    }
    D_slct_B001B4 = r;
}
void func_slct_10864(s16 a, s16 b) {
}
void func_slct_10870(s16 a, s16 b) {
}
void func_slct_1087C(void) {
}
void func_slct_10884(void) {
}
char *func_slct_1088C(s32 button) {
    s32 *map;
    s32 i;

    if (D_80025CF0.unk7050[D_slct_D018B0] == 3) {
        map = D_8002CD98.unk284[D_slct_D018B0];
    } else {
        map = D_slct_D02130[D_80025CF0.unk7050[D_slct_D018B0]].unk0;
    }
    for (i = 0; i < 11; i++) {
        if (map[i] & button) {
            return D_slct_D02288[D_80025CF0.unk174][i];
        }
    }
    return NULL;
}
void func_slct_10AA8(void) {
    s32 i;
    s32 n;
    char *s;

    D_80025C00->unk08(1.0, 1.0);
    D_80025C00->unk04(1);
    D_80025C00->unk0C(255, 255, 255, 255);
    func_slct_111B8("Pause");
    func_slct_115C0();
    if (D_8002CD40[D_slct_D018B0] == 2) {
        func_slct_1162C();
    }
    n = 13;
    for (i = 0; i < n; i++) {
        s = func_slct_1088C(D_slct_D021C0[i].button);
        if (s != NULL) {
            D_slct_D021C0[i].draw(s);
        }
    }
    D_80025C00->unk08(1.0, 1.0);
}
void func_slct_10BD0(s32 x0, s32 x1, s32 y) {
    s32 left;
    s32 right;
    s32 bottom;
    s32 top;

    left = x0 + D_slct_B00328;
    bottom = y - D_slct_B00324 / 2 + D_slct_B0032C;
    right = x1 + D_slct_B00330;
    top = D_slct_B00324 / 2 + y + D_slct_B0032C;
    D_80025C34->unk0C(0.75f, 0.75f, 0.75f, 1.0f);
    D_80025C34->unk10(left, bottom + 1, right, top + 1);
    D_80025C34->unk0C(0.25f, 0.25f, 0.25f, 1.0f);
    D_80025C34->unk10(left, bottom - 1, right, top - 1);
    D_80025C34->unk0C(0.5f, 0.5f, 0.5f, 1.0f);
    D_80025C34->unk10(left, bottom, right, top);
}
void func_slct_10D20(s32 y0, s32 y1, s32 x) {
    s32 left;
    s32 bottom;
    s32 right;
    s32 top;

    left = x - D_slct_B00324 / 2 + D_slct_B00328;
    bottom = y0 + D_slct_B0032C;
    right = D_slct_B00324 / 2 + x + D_slct_B00328;
    top = y1 + D_slct_B00334;
    D_80025C34->unk0C(0.75f, 0.75f, 0.75f, 1.0f);
    D_80025C34->unk10(left + 1, bottom + 1, right + 1, top);
    D_80025C34->unk0C(0.25f, 0.25f, 0.25f, 1.0f);
    D_80025C34->unk10(left - 1, bottom, right - 1, top - 1);
    D_80025C34->unk0C(0.5f, 0.5f, 0.5f, 1.0f);
    D_80025C34->unk10(left, bottom, right, top);
}
void func_slct_10E78(s32 x, s32 y, char *str) {
    D_80025C00->unk04(11);
    if (D_slct_B00188[0] != 0) {
        D_slct_B00030->text(x - D_80025C00->unk18(str) + D_slct_B00338 - 3, y + D_slct_B0033C - D_80025C00->unk1C() / 2, 11, 251, 204, 30, 255, str, 1);
    } else {
        D_slct_B00030->text(x - D_80025C00->unk18(str) + D_slct_B00338 - 3, y + D_slct_B0033C - D_80025C00->unk1C() / 2, 11, 210, 210, 210, 255, str, 1);
    }
    D_80025C00->unk28();
}
void func_slct_11038(s32 x, s32 y, char *str) {
    D_80025C00->unk04(11);
    if (D_slct_B00188[0] != 0) {
        D_slct_B00030->text(x + D_slct_B00338 + 5, y + D_slct_B0033C - D_80025C00->unk1C() / 2, 11, 251, 204, 30, 255, str, 1);
    } else {
        D_slct_B00030->text(x + D_slct_B00338 + 5, y + D_slct_B0033C - D_80025C00->unk1C() / 2, 11, 210, 210, 210, 255, str, 1);
    }
    D_80025C00->unk28();
}
void func_slct_111B8(char *arg0) {
    func_slct_10BD0(0x74, 0xA3, 0xBD);
    func_slct_10D20(0x86, 0xBD, 0xA3);
    func_slct_10E78(0x74, 0xBD, arg0);
}
void func_slct_11204(char *arg0) {
    func_slct_10BD0(0x74, 0x8E, 0xB1);
    func_slct_10D20(0x98, 0xB1, 0x8E);
    func_slct_10E78(0x74, 0xB1, arg0);
}
void func_slct_11250(char *arg0) {
    func_slct_10BD0(0x74, 0x88, 0x90);
    func_slct_10D20(0x8B, 0x90, 0x88);
    func_slct_10E78(0x74, 0x90, arg0);
}
void func_slct_1129C(char *arg0) {
    func_slct_10BD0(0x74, 0x80, 0x81);
    func_slct_10E78(0x74, 0x81, arg0);
}
void func_slct_112D8(char *arg0) {
    func_slct_10BD0(0x74, 0x88, 0x72);
    func_slct_10D20(0x72, 0x76, 0x88);
    func_slct_10E78(0x74, 0x72, arg0);
}
void func_slct_11324(char *arg0) {
    func_slct_10BD0(0x74, 0x91, 0x63);
    func_slct_10D20(0x63, 0x7D, 0x91);
    func_slct_10E78(0x74, 0x63, arg0);
}
void func_slct_11370(char *arg0) {
    func_slct_10D20(0x57, 0x5C, 0x97);
    func_slct_10BD0(0x74, 0x97, 0x57);
    func_slct_10E78(0x74, 0x57, arg0);
}
void func_slct_113BC(char *arg0) {
    func_slct_10BD0(0xB9, 0xCD, 0xAD);
    func_slct_10D20(0x89, 0xAD, 0xB9);
    func_slct_11038(0xCD, 0xAD, arg0);
}
void func_slct_11408(char *arg0) {
    func_slct_10BD0(0xBE, 0xCD, 0x9F);
    func_slct_10D20(0x96, 0x9F, 0xBE);
    func_slct_11038(0xCD, 0x9F, arg0);
}
void func_slct_11454(char *arg0) {
    func_slct_10D20(0x8C, 0x91, 0xC0);
    func_slct_10BD0(0xC0, 0xCD, 0x91);
    func_slct_11038(0xCD, 0x91, arg0);
}
void func_slct_114A0(char *arg0) {
    func_slct_10BD0(0xCA, 0xCD, 0x82);
    func_slct_11038(0xCD, 0x82, arg0);
}
void func_slct_114DC(char *arg0) {
    func_slct_10D20(0x75, 0x79, 0xC0);
    func_slct_10BD0(0xC0, 0xCD, 0x75);
    func_slct_11038(0xCD, 0x75, arg0);
}
void func_slct_11528(char *arg0) {
    func_slct_10D20(0x67, 0x71, 0xB9);
    func_slct_10BD0(0xB9, 0xCD, 0x67);
    func_slct_11038(0xCD, 0x67, arg0);
}
void func_slct_11574(char *arg0) {
    func_slct_10D20(0x59, 0x77, 0xB3);
    func_slct_10BD0(0xB3, 0xCD, 0x59);
    func_slct_11038(0xCD, 0x59, arg0);
}
void func_slct_115C0(void) {
    func_slct_10BD0(0xA3, 0xCD, 0x4A);
    func_slct_10D20(0x4A, 0x64, 0xA3);
    func_slct_11038(0xCD, 0x4A, D_slct_D02288[D_80025CF0.unk174][10]);
}
void func_slct_1162C(void) {
    char buf[80];
    s32 x;

    x = 0x74;
    D_80025C18->sprintf(buf, "%s/%s", D_slct_D02288[D_80025CF0.unk174][0], D_slct_D02288[D_80025CF0.unk174][1]);
    if (D_80025CF0.unk174 == 2) {
        x = 0x8C;
    }
    func_slct_10BD0(x, 0xA3, 0x4A);
    func_slct_10D20(0x4A, 0x64, 0xA3);
    func_slct_10E78(x, 0x4A, buf);
}
void func_slct_116E0(s32 num, s32 den, s32 x, s32 y) {
    s32 w;
    s32 h;
    f32 frac;

    D_80025C44->unk14(0x11);
    D_80025C20->size(0x11, 1, &w, &h, 0);
    D_80025C44->rect(x, w + x - 1, y, h + y - 1, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->unk14(0x12);
    D_80025C20->size(0x12, 1, &w, &h, 0);
    frac = (f32) num / (f32) den;
    D_80025C44->rect(x, x + ((s32) (w * frac) - 1.f), y + 2, y + h + 1, 0.0f, frac, 0.0f, 1.0f);
}
void func_slct_11870(void) {
    s32 file;

    if (D_slct_D0190C != 0) {
        file = (s32)&D_slct_B001BC;
        (*(Menu **)file)->unk20 = 0;
        switch (D_slct_D0190C) {
            case 1:
            case 3:
                if (D_slct_D01910 > 0.0f) {
                    D_slct_D01910 -= D_80025D70;
                } else {
                    D_slct_D01910 = 0.0f;
                    D_slct_D0190C = 0;
                    func_slct_02E34();
                    func_slct_02E98(&D_slct_D00230);
                }
                break;
            case 2:
            case 4:
                if (D_slct_D01910 > 0.0f) {
                    D_slct_D01910 -= D_80025D70;
                } else {
                    D_slct_D01910 = 0.0f;
                    D_slct_B001BC->unk20 = 1;
                    func_slct_13418();
                }
                break;
            case 5:
            case 6:
                if (D_slct_D01910 > 0.0f) {
                    D_slct_D01910 -= D_80025D70;
                } else {
                    D_slct_D01910 = 0.0f;
                    D_slct_B001BC->unk20 = 1;
                    func_slct_13418();
                }
                break;
        }
    } else {
        if (D_slct_B00040[0].unk6 != 0) {
            D_slct_D018E8 = -1;
            if (D_slct_B00040[0].unk4 & 1) {
                D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
                file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
                if (file >= 0) {
                    D_slct_D018E4 = file;
                    D_8002CC8C = file;
                } else {
                    D_slct_D018E4 = -1;
                    D_8002CC8C = -1;
                }
            }
            D_slct_B00040[0].unk6 = 0;
            D_slct_B001C8 = func_slct_11B9C;
            D_slct_D018A8 = 2;
            D_slct_D018AC = 0;
            return;
        }
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
        }
        if (D_slct_B00030->button(0, D_slct_B001BC->lists) == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B001BC->lists->cursor != -1) {
                    D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
                    D_slct_D018A8 = 2;
                    D_slct_D018AC = 0;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    }
}
void func_slct_11B9C(void) {
    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    D_80025C78->unkE0(0xE);
    D_80025CF0.unk6F9A = D_slct_B00040[0].unk4;
    switch (D_slct_B00040[0].unk4) {
        case 0:
            D_80025C78->unkE0(0xC);
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 2;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
        case 1:
        case 3:
            if (D_slct_D018E4 >= 0) {
                D_slct_D00074.lists->items[0].unk2 = 1;
            } else {
                D_slct_D00074.lists->items[0].unk2 = 2;
            }
            D_slct_D00074.lists->items[1].unk2 = 1;
            D_slct_D00074.lists->items[2].unk2 = 1;
            if (D_slct_D018E8 == 7 || D_slct_D018E8 == 8) {
                D_slct_D00074.lists->items[1].unk2 = 2;
                D_slct_D00074.lists->items[3].unk2 = 1;
            } else {
                D_slct_D00074.lists->items[3].unk2 = 2;
            }
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
        case 9:
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 2;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 1;
            break;
        case 17:
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 1;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
        case 2:
        case 4:
            D_80025C78->unkE0(0xC);
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 2;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
        case 32:
            D_80025C78->unkE0(0xC);
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 2;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
        default:
            D_80025C78->unkE0(0xC);
            D_slct_D00074.lists->items[0].unk2 = 2;
            D_slct_D00074.lists->items[1].unk2 = 2;
            D_slct_D00074.lists->items[2].unk2 = 1;
            D_slct_D00074.lists->items[3].unk2 = 2;
            D_slct_D00074.lists->items[4].unk2 = 2;
            break;
    }
    D_slct_B001BC->lists->cursor = D_slct_B00030->firstItem(D_slct_B001BC->lists);
}

void func_slct_11F40(void) {
    s32 y;
    s32 i;
    s32 n;
    char buf[4][256];

    D_80025C00->unk0C(30, 227, 255, 255);
    if (D_80025CF0.unk174 == 0) {
        D_80025C00->unk04(1);
    } else {
        D_80025C00->unk04(11);
    }
    n = (s32)&D_slct_D0190C;
    if (*(s32 *)n != 0) {
        D_slct_B001BC->unk20 = 0;
        switch (*(s32 *)n) {
            case 1:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01020[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D0102C[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
            case 2:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01020[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01038[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
            case 3:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01044[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01050[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
            case 4:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01044[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D0105C[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
            case 5:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01068[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01074[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
            case 6:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01068[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01080[D_80025CF0.unk174]);
                    D_80025C00->unk24(160 - D_80025C00->unk18(buf[0]) / 2, 120 - D_80025C00->unk1C() / 2, buf[0]);
                    return;
                }
                break;
        }
    } else {
        switch (D_80025CF0.unk6F9A) {
            case 0:
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                D_80025C18->sprintf(buf[0], "%s", D_slct_D0108C[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[1], "%s", D_slct_D01098[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[2], "%s", D_slct_D010A4[D_80025CF0.unk174]);
                n = 3;
                break;
            case 1:
            case 3:
                D_80025C18->sprintf(buf[0], "%s", D_slct_D010B0[D_80025CF0.unk174]);
                n = 1;
                if (D_slct_D018E4 >= 0) {
                    D_80025C78->unkE0(0xE);
                    D_80025C78->unkE0(0xDB);
                    D_80025C78->unkD8(0xC);
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D010BC[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[1], "%s", D_slct_D010C8[D_80025CF0.unk174]);
                    n = 2;
                } else if (D_slct_D018E8 == 8) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D010D4[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[1], "%s", D_slct_D010E0[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[2], "%s", D_slct_D010EC[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[3], "%s", D_slct_D010F8[D_80025CF0.unk174]);
                    n = 4;
                } else if (D_slct_D018E8 == 7) {
                    D_80025C18->sprintf(buf[0], "%s", D_slct_D01104[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[1], "%s", D_slct_D01110[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[2], "%s", D_slct_D0111C[D_80025CF0.unk174]);
                    D_80025C18->sprintf(buf[3], "%s", D_slct_D01128[D_80025CF0.unk174]);
                    n = 4;
                }
                break;
            case 9:
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xDB);
                D_80025C18->sprintf(buf[0], "%s", D_slct_D01134[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[1], "%s", D_slct_D01140[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[2], "%s", D_slct_D0114C[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[3], "%s", D_slct_D01158[D_80025CF0.unk174]);
                n = 4;
                break;
            case 17:
                D_80025C18->sprintf(buf[0], "%s", D_slct_D01164[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[1], "%s", D_slct_D01170[D_80025CF0.unk174]);
                n = 2;
                break;
            case 2:
            case 4:
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                D_80025C18->sprintf(buf[0], "%s", D_slct_D0117C[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[1], "%s", D_slct_D01188[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[2], "%s", D_slct_D01194[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[3], "%s", D_slct_D011A0[D_80025CF0.unk174]);
                n = 4;
                break;
            case 32:
                D_80025C78->unkE0(0xAB);
                D_80025C78->unkE0(0xE);
                D_80025C78->unkE0(0xC);
                D_80025C78->unkE0(0xDB);
                D_80025C18->sprintf(buf[0], "%s", D_slct_D011AC[D_80025CF0.unk174]);
                D_80025C18->sprintf(buf[1], "%s", D_slct_D011B8[D_80025CF0.unk174]);
                n = 2;
                break;
            default:
                n = 0;
                break;
        }
        y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * (n + 1) + D_slct_B001BC->pos->y;
        for (i = 0; i < n; i++) {
            D_80025C00->unk24(160 - D_80025C00->unk18(buf[i]) / 2, y - (D_80025C00->unk1C() + D_slct_B001BC->spacing) * i, buf[i]);
        }
    }
}
void func_slct_133E0(s32 i, s32 unused, u16 value) {
    D_slct_B00040[i].unk4 = value;
    D_slct_B00040[i].unk6 = 1;
}
void func_slct_13418(void) {
    s32 file;

    D_slct_D018BC = 1;
    D_slct_D018E4 = -1;
    D_slct_D0190C = 0;
    func_slct_19084();
    D_80025CF0.unk6F9A = D_slct_B00040[0].unk4;
    if (D_slct_B00040[0].unk4 & 1) {
        D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
        file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
        if (file >= 0) {
            D_slct_D018E4 = file;
            D_8002CC8C = file;
        } else {
            D_slct_D018E4 = -1;
            D_80025CF0.unk6F9C = -1;
        }
    }
    func_slct_11B9C();
    D_slct_B001C8 = func_slct_11B9C;
}
void func_slct_134F4(void) {
    D_slct_D018BC = 1;
    func_slct_017E0();
}
void func_slct_1351C(void) {
    if (D_slct_D018E4 >= 0) {
        func_slct_02E34();
        func_slct_02E98(&D_slct_D00C7C);
    } else {
        func_slct_13594();
    }
}
void func_slct_13568(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00CD8);
}
void func_slct_13594(void) {
    s32 result;
    s32 file;

    if (D_slct_D018E4 >= 0) {
        D_slct_D018D8 = D_slct_D018E4;
        func_slct_17268();
    }
    D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
    result = D_80025BE8->unk48(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4, 0x400, &file);
    switch (result) {
        case 0:
            if (file >= 0) {
                D_80025CF0.unk6F94 = 1;
                D_80025CF0.unk6F9C = file;
                if (func_slct_16F54() != 0 && func_slct_16FF4(file) != 0) {
                    D_slct_D0190C = 3;
                    D_slct_D01910 = 3.0f;
                    return;
                }
            }
            break;
        case 7:
            D_slct_D018E8 = 7;
            break;
        case 8:
            D_slct_D018E8 = 8;
            break;
        case -1:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 9:
        case 10:
        case 11:
            break;
    }
    D_slct_D0190C = 4;
    D_slct_D01910 = 3.0f;
}
void func_slct_136CC(void) {
    s32 file;

    D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
    file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
    if (file >= 0 && func_slct_16FF4(file) != 0) {
        D_80025CF0.unk6F9C = file;
        D_80025CF0.unk6F94 = 1;
        D_slct_D0190C = 1;
        D_slct_D01910 = 3.0f;
    } else {
        D_slct_D0190C = 2;
        D_slct_D01910 = 3.0f;
        func_slct_017E0();
    }
}
void func_slct_1378C(void) {
    D_slct_D018A8 = 2;
    D_slct_D018AC = 0;
    D_8002CC84 = 0;
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00230);
}
void func_slct_137D0(void) {
    s32 i;
    s32 y;
    char lines[6][64];
    s32 w;

    D_80025C18->sprintf(lines[0], "%s", D_slct_D00FE4[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[1], "%s", D_slct_D00FF0[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[2], "%s", D_slct_D00FFC[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[3], "%s", "");
    D_80025C18->sprintf(lines[4], "%s", D_slct_D01008[D_80025CF0.unk174]);
    D_80025C18->sprintf(lines[5], "%s", D_slct_D01014[D_80025CF0.unk174]);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    D_80025C00->unk04(1);
    y = D_80025C00->unk1C() * 5;
    y = y / 2 + 120;
    for (i = 0; i < 6; i++) {
        w = D_80025C00->unk18(lines[i]);
        D_slct_B00030->text(160 - w / 2, y - D_80025C00->unk1C() * i, 1, 251, 204, 30, 255, lines[i], 1);
    }
}
void func_slct_13A88(void) {
    s32 hw;

    func_slct_15EF4();
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xDB);
    if (D_slct_B001C0 == &D_slct_D00990) {
        D_slct_B001BC->parent = &D_slct_D00990;
        D_slct_B002A8 = 6;
    } else if (D_slct_B001C0 == &D_slct_D00D20) {
        D_slct_B001BC->parent = &D_slct_D00D20;
        D_slct_B002A8 = 7;
    }
    D_slct_B00184 = 14;
    if (D_slct_D018B8 == -1) {
        D_slct_D018B8 = D_80025C14->unk04();
    }
    if (D_80025CF0.unk6F74 != 2) {
        if (D_slct_D018C8 < 0 || D_slct_D018C8 >= 7) {
            D_slct_D018C8 = 0;
        }
        uvFtAcquire('UVBT', D_slct_D017E4[D_slct_D018C8]);
        D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[D_slct_D018C8], 0);
    } else {
        switch (D_80025CF0.unk180) {
            case 0:
                uvFtAcquire('UVBT', D_slct_D017E4[2]);
                D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[2], 0);
                break;
            case 1:
                uvFtAcquire('UVBT', D_slct_D017E4[3]);
                D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[3], 0);
                break;
            case 2:
                uvFtAcquire('UVBT', D_slct_D017E4[4]);
                D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[4], 0);
                break;
            case 3:
                uvFtAcquire('UVBT', D_slct_D017E4[5]);
                D_80025C14->unk1C(D_slct_D018B8, 9, D_slct_D017E4[5], 0);
                break;
        }
    }
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
}
void func_slct_13DE0(void) {
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
}
void func_slct_13E1C(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00B34);
}
void func_slct_13E48(void) {
    Camera *cam;
    s32 x;
    s32 y;
    Lines1 lines;
    s32 i;
    s32 w;
    s32 h;

    lines = D_slct_D02324;
    cam = *D_slct_B001B8;
    x = cam->x0;
    y = cam->y0;
    x += (cam->x1 - cam->x0) / 2;
    y += (cam->y1 - cam->y0) / 2;
    y += D_80025C00->unk1C() * 5 / 2;
    D_80025C00->unk04(5);
    for (i = 0; i < 1; i++) {
        w = D_80025C00->unk18(lines.s[i]);
        D_80025C00->unk24(x - w / 2, y - D_80025C00->unk1C() * i, lines.s[i]);
    }
}
void func_slct_13FA4(void) {
}
void func_slct_13FAC(void) {
}
void func_slct_13FB4(void) {
}
void func_slct_13FBC(void) {
}
void func_slct_13FC4(void) {
    s32 x;
    s32 pad; // unused: holds the frame slot the ROM has here
    s32 w;
    s32 h;
    s32 tex;
    s32 off;

    off = 0;
    switch (D_80025CF0.unk174) {
        case 0:
            switch (D_slct_B00184) {
                case 0:
                    w = 0x4B; h = 0x12; tex = 0x31;
                    break;
                case 1:
                    w = 0x50; h = 0x13; tex = 0x4A;
                    break;
                case 2:
                    w = 0x54; h = 0x12; tex = 0x6;
                    break;
                case 3:
                case 11:
                    w = 0x4C; h = 0x12; tex = 0x3C;
                    break;
                case 4:
                case 5:
                    w = 0x43; h = 0x11; tex = 0x14;
                    break;
                case 6:
                    w = 0x59; h = 0x11; tex = 0x4B;
                    break;
                case 7:
                    w = 0x56; h = 0x12; tex = 0x15;
                    break;
                case 8:
                    w = 0x77; h = 0xC; tex = 0x1C;
                    break;
                case 9:
                    w = 0x39; h = 0x10; tex = 0x41;
                    break;
                case 10:
                    w = 0x3E; h = 0xF; tex = 0x3F;
                    break;
                case 12:
                    w = 0x39; h = 0x11; tex = 0x3D;
                    break;
                case 14:
                    w = 0x4B; h = 0x10; tex = 0x44;
                    break;
                case 13:
                    w = 0x4C; h = 0x11; tex = 0x18;
                    break;
                case 15:
                    w = 0x54; h = 0x12; tex = 0x56F;
                    break;
            }
            break;
        case 1:
            switch (D_slct_B00184) {
                case 0:
                    w = 0x4B; h = 0x12; tex = 0x57C;
                    break;
                case 1:
                    w = 0x71; h = 0xF; tex = 0x5A1;
                    break;
                case 2:
                    w = 0x65; h = 0x12; tex = 0x58D;
                    break;
                case 3:
                case 11:
                    w = 0x34; h = 0x12; tex = 0x599;
                    break;
                case 4:
                case 5:
                    w = 0x65; h = 0xE; tex = 0x58F;
                    break;
                case 6:
                    w = 0x36; h = 0x11; tex = 0x5A3;
                    break;
                case 7:
                    w = 0x58; h = 0x12; tex = 0x591;
                    break;
                case 8:
                    w = 0x76; h = 0xD; tex = 0x595;
                    break;
                case 9:
                    w = 0x39; h = 0x10; tex = 0x59F;
                    break;
                case 10:
                    w = 0x3E; h = 0xF; tex = 0x59D;
                    break;
                case 12:
                    w = 0x39; h = 0x11; tex = 0x59B;
                    break;
                case 14:
                    w = 0x4B; h = 0x10; tex = 0x44;
                    break;
                case 13:
                    w = 0x4C; h = 0x11; tex = 0x593;
                    break;
                case 15:
                    w = 0x63; h = 0x12; tex = 0x597;
                    break;
            }
            break;
        case 2:
            switch (D_slct_B00184) {
                case 0:
                    w = 0x58; h = 0x12; tex = 0x57B;
                    break;
                case 1:
                    w = 0x33; h = 0xF; tex = 0x5A0;
                    break;
                case 2:
                    w = 0x3A; h = 0x12; tex = 0x58C;
                    break;
                case 3:
                case 11:
                    w = 0x4C; h = 0x12; tex = 0x598;
                    break;
                case 4:
                case 5:
                    w = 0x43; h = 0x11; tex = 0x58E;
                    break;
                case 6:
                    w = 0x2B; h = 0x11; tex = 0x5A2;
                    break;
                case 7:
                    w = 0x4C; h = 0x12; tex = 0x590;
                    break;
                case 8:
                    w = 0x3A; h = 0xD; tex = 0x594;
                    break;
                case 9:
                    w = 0x39; h = 0x10; tex = 0x59E;
                    break;
                case 10:
                    w = 0x3E; h = 0xF; tex = 0x59C;
                    break;
                case 12:
                    w = 0x39; h = 0x11; tex = 0x59A;
                    break;
                case 14:
                    w = 0x4B; h = 0x10; tex = 0x44;
                    break;
                case 13:
                    w = 0x4C; h = 0x11; tex = 0x592;
                    break;
                case 15:
                    w = 0x63; h = 0x12; tex = 0x596;
                    break;
            }
            break;
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0x1E600000);
    D_80025C44->unk14(tex);
    x = w + 43;
    D_80025C44->rect(43, x, 206, h + 206, 0.0f, 1.0f, 0.0f, 1.0f);
    if (D_slct_B00184 == 13) {
        if (D_80025CF0.unk174 == 2) {
            off = -15;
        }
        if (D_slct_D018B0 == 0) {
            D_80025C44->unk14(0x5B6);
            D_80025C44->rect(x + off + 2, x + off + 12, 209, 221, 0.0f, 1.0f, 0.0f, 1.0f);
        } else {
            D_80025C44->unk14(0x5B7);
            D_80025C44->rect(x + off + 2, x + off + 12, 208, 222, 0.0f, 1.0f, 0.0f, 1.0f);
        }
    }
    D_80025C44->unk54();
}
void func_slct_146C8(s32 w, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a) {
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    if (w == 0) {
        D_80025C38->unk14();
        D_80025C38->unk04(x0, y0, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0, y1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y0, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y0, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0, y1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk18();
    } else {
        D_80025C38->unk14();
        D_80025C38->unk04(x0, y1 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w, y1 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w, y1 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk18();
        D_80025C38->unk14();
        D_80025C38->unk04(x0 + w, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w + 2, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w + 2, y1 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w + 2, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk18();
        D_80025C38->unk14();
        D_80025C38->unk04(x0 + w + 1, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w + 1, y0 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x0 + w + 1, y0 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y0 - 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk04(x1, y0 + 1, 0, 0, 0, r, g, b, a);
        D_80025C38->unk18();
    }
    D_80025C44->unk54();
}
void func_slct_14CEC(void) {
}
void func_slct_14CF4(void) {
    s32 i;
    s32 r;

    func_slct_1532C();
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_D018B0 = i;
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_B00030->input(D_slct_B00190[0], i, D_slct_B001BC->lists);
        }
        r = D_slct_B00030->button(i, D_slct_B001BC->lists);
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4]();
        }
        if (r == 7) {
            if (D_slct_B00190[i][1] == 0) {
                D_slct_B00190[i][1] = 1;
                if (D_slct_B00030->allOff(D_slct_B00294, D_80025CF0.unk24) != 0 && i == 0) {
                    if (D_slct_B001BC->parent != NULL) {
                        D_slct_B001C8 = D_slct_D019D8[1];
                        D_slct_B00180 = 0;
                        D_slct_B0017C = 1;
                    }
                    return;
                }
                if (D_slct_B00294[i] == 1) {
                    D_slct_B00294[i] = 0;
                    D_80025C78->unk20(i);
                    D_slct_B001BC->lists->cursor = D_slct_B00030->firstItem(D_slct_B001BC->lists);
                }
            }
        } else {
            D_slct_B00190[i][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[i][0] == 0) {
                D_slct_B00294[i] = 1;
                D_slct_B00190[i][0] = 1;
                if (D_80025CF0.unk24 < 2 || D_slct_B00030->allOn(D_slct_B00294, D_80025CF0.unk24) != 0) {
                    if (D_slct_D01D00[D_slct_B002A8] != func_slct_02D7C) {
                        D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
                        D_slct_B00180 = 1;
                        D_slct_B0017C = 1;
                    }
                    return;
                }
            }
        } else {
            D_slct_B00190[i][0] = 0;
        }
    }
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_slct_B0002C->unk14(D_slct_B001E8[i], 9, 1, 8, D_80025CF0.unk138[i].unk2, 0);
        D_slct_B0002C->unk08(D_slct_B001E8[i]);
    }
}
void func_slct_15040(void) {
    s32 x[4];
    s32 y[4];
    s32 i;

    D_80025C00->unk04(1);
    x[0] = 105 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][0]);
    x[1] = 275 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][1]);
    x[2] = 105 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][2]);
    x[3] = 275 - D_80025C00->unk18(D_slct_D011C4[D_80025CF0.unk174][3]);
    y[0] = 42;
    y[1] = 42;
    y[2] = 186;
    y[3] = 186;
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_slct_B00294[i] == 0) {
            D_slct_B00030->text(x[i], y[i], 1, 251, 204, 30, 255, D_slct_D011C4[D_80025CF0.unk174][i], 1);
        } else {
            D_slct_B00030->text(x[i], y[i], 1, 210, 210, 210, 255, D_slct_D011F4[D_80025CF0.unk174], 1);
        }
        if (D_slct_B00294[i] == 1) {
            D_80025C78->unk24(i);
        }
    }
    D_80025C00->unk04(11);
    D_80025C00->unk0C(90, 90, 90, 255);
    D_80025C00->unk24(44, 22, D_slct_D01290[D_80025CF0.unk174]);
}





























Lines1 D_slct_D02324 = { { "TEMPORARY FILE SELECTION SCREEN" } };

void func_slct_1532C(void) {
    static f32 D_slct_D02328 = 39.11f;
    static f32 D_slct_D0232C = -27.301f;
    static f32 D_slct_D02330 = 30.564f;
    Mtx4F m1;
    Mtx4F m2;

    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    D_80025BFC->translate(&m2, D_slct_D02328 + D_slct_B00300.x + 4.98, D_slct_D0232C + D_slct_B00300.y - 3.79, D_slct_D02330 + D_slct_B00300.z + 0.95 + 0.26);
    (*D_slct_B001B8)->unkF8 = D_slct_B002F0 + 9.500000190734863;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025C7C->unk20(*D_slct_B001B8, 9, 0.5319762951135636, 0);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    D_80025BFC->rotate(&(*D_slct_B001B8)->unkFC, (D_slct_B002F4 + 36.190000000000005) * 0.01745329f, 'z');
    D_80025BFC->rotate(&(*D_slct_B001B8)->unkFC, (D_slct_B002F8 + -21.39) * 0.01745329f, 'x');
    D_80025BFC->translate(&(*D_slct_B001B8)->unkFC, 0.0f, -(*D_slct_B001B8)->unkF8, 0.0f);
    D_80025BFC->copy(&(*D_slct_B001B8)->mtx, &(*D_slct_B001B8)->unkFC);
}


























// unreferenced
s32 D_slct_D02334[6][4] = {
    { 0, 2, 4, 6 },
    { 0, 2, 4, 6 },
    { 0, 0, 0, 0 },
    { 6, 6, 6, 6 },
    { 0, 0, 0, 0 },
    { 0, 0, 0, 0 },
};

void func_slct_155A0(void) {
    s32 i;
    f32 x[4] = { 41.554f, 45.097f, 39.117f, 43.259f };
    f32 y[4] = { -30.849f, -29.916f, -27.301f, -25.904f };
    f32 z[4] = { 30.564f, 30.564f, 30.564f, 30.564f };
    f32 angle[4] = { -109.0f, -177.0f, -118.0f, 165.0f };
    Mtx4F m;

    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    D_80025C78->unk28(D_80025CF0.unk24);
    D_slct_B002A8 = 9;
    D_slct_B00184 = 4;
    func_slct_017E0();
    uvFtAcquire('UVTR', 2);
    uvFtAcquire('UVEN', 0xB);
    (*D_slct_B001B8)->env = 0xB;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 2);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0xB);
    func_slct_1532C();
    for (i = 0; i < D_80025CF0.unk24; i++) {
        D_80025BFC->identity(&m);
        D_80025BFC->translate(&m, x[i], y[i], z[i]);
        D_80025BFC->rotate(&m, angle[i] * 0.01745329f, 'z');
        D_slct_B0002C->unk14(D_slct_B001E8[i], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m, 8, i, 0);
        func_slct_16A50(i, 1);
    }
    D_slct_D018BC = 3;
}
void func_slct_158DC(void) {
    s32 i;

    D_80025C7C->unk20(*D_slct_B001B8, 9, 0.78539807f, 0);
    for (i = 0; i < 8; i++) {
        func_slct_16A50(i, 0);
    }
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 2);
    uvFtRelease('UVEN', 0xB);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_159FC(void) {
    func_slct_02E34();
    D_slct_D018BC = 1;
    func_slct_02E98(&D_slct_D00B34);
}
void func_slct_15A34(s32 arg0) {
    if (arg0 == 1) {
        D_80025CF0.unk44 = 27;
        D_80025CF0.unk14 = 0;
    }
    D_slct_B002A8 = 8;
    D_80025CF0.unkC = arg0;
    D_slct_B001C8 = D_slct_D01D00[D_slct_B002A8];
    D_slct_D018A8 = 2;
    D_slct_D018AC = 0;
}
void func_slct_15AA0(void) {
    if (D_80025CF0.unk17D != 0) {
        D_80025CF0.unk8 = 2;
        return;
    }
    D_80025CF0.unk8 = 3;
}
void func_slct_15AD0(s16 sfx, s32 *flag) {
    SndHandle h;

    if (D_80025CF0.unk20 != 0) {
        D_80025C78->unk44(D_80025CF0.unk20);
        D_80025C78->init(&h);
        if (*flag != 0) {
            D_80025C78->play(&h, sfx, 0x7FFF, D_80025C78->unk4C() * 0.9f, 0.5f);
            *flag = 0;
        }
    }
}
void func_slct_15B90(void) {
    func_slct_15AD0(0xBC, &D_slct_D01950);
}
void func_slct_15BB8(void) {
    func_slct_15AD0(0xE4, &D_slct_D01944);
}
void func_slct_15BE0(s32 arg0) {
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xDB);
    switch (arg0) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            func_slct_15AD0(0x7A, &D_slct_D01928);
            break;
    }
}
void func_slct_15C78(void) {
    func_slct_15AD0(0x7B, &D_slct_D01934);
}
void func_slct_15CA0(u32 arg0) {
    switch (arg0) {
        case 0:
            func_slct_15AD0(0xB9, &D_slct_D0192C);
            break;
        case 1:
            func_slct_15AD0(0xE5, &D_slct_D0192C);
            break;
        case 2:
            func_slct_15AD0(0xB7, &D_slct_D0192C);
            break;
        case 3:
            func_slct_15AD0(0xBA, &D_slct_D0192C);
            break;
        case 4:
            func_slct_15AD0(0xBB, &D_slct_D0192C);
            break;
    }
}
void func_slct_15D48(s32 arg0) {
    switch (arg0) {
        case 0:
            func_slct_15AD0(0xE0, &D_slct_D01940);
            break;
        case 1:
            func_slct_15AD0(0xE1, &D_slct_D01940);
            break;
    }
}
void func_slct_15D9C(void) {
    func_slct_15AD0(0xB5, &D_slct_D01938);
}
void func_slct_15DC4(void) {
    func_slct_15AD0(0xB6, &D_slct_D01930);
}
void func_slct_15DEC(s32 arg0) {
    switch (arg0) {
        case 0:
            func_slct_15AD0(0xBF, &D_slct_D0193C);
            break;
        case 1:
            func_slct_15AD0(0xC0, &D_slct_D0193C);
            break;
        case 2:
            func_slct_15AD0(0xC1, &D_slct_D0193C);
            break;
        case 3:
            func_slct_15AD0(0xC2, &D_slct_D0193C);
            break;
    }
}
void func_slct_15E80(s32 arg0) {
    switch (arg0) {
        case 0:
            func_slct_15AD0(0xE2, &D_slct_D01948);
            break;
        case 1:
            func_slct_15AD0(0xB8, &D_slct_D01948);
            break;
        case 2:
            func_slct_15AD0(0xE3, &D_slct_D01948);
            break;
    }
}
void func_slct_15EF4(void) {
    s32 i;

    D_80025C78->unk44(D_80025CF0.unk20);
    D_80025C78->unk40(D_80025CF0.unk1C);
    D_80025C78->unk3C(D_80025CF0.unk18);
    D_80025C78->unkDC();
    D_80025C78->unk28(1);
    for (i = 0; i < 4; i++) {
        D_80025C78->unk20(i);
    }
}
void func_slct_15FB4(s32 arg0) {
    switch (arg0) {
        case 0:
            func_slct_15AD0(0xE5, &D_slct_D0194C);
            break;
        case 1:
            func_slct_15AD0(0xEE, &D_slct_D0194C);
            break;
        case 2:
            func_slct_15AD0(0xEF, &D_slct_D0194C);
            break;
    }
}
void func_slct_16028(void) {
    Mtx4F m1;
    Mtx4F m2;
    Vec3F v;
    s32 pad[4];

    v = D_slct_D023D4;
    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    uvFtAcquire('UVTR', 8);
    uvFtAcquire('UVEN', 0x12);
    D_slct_B00184 = 10;
    D_slct_D018E0 = 120.0f;
    (*D_slct_B001B8)->env = 0x12;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 8);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0x12);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    D_80025BFC->translate(&m2, v.x, v.y + -8.5f, v.z + 1e-50f);
    (*D_slct_B001B8)->unkF8 = -8.5f;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    D_80025BFC->translate(&m1, v.x, v.y, v.z);
    D_80025BFC->rotate(&m1, -8.0f * 0.01745329f, 'x');
    D_slct_B0002C->unk14(D_slct_B001E8[0], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, 4, 0);
    func_slct_16A50(0, 1);
    D_slct_D018BC = 3;
    D_slct_B002A8 = 0;
    func_slct_16794(0.0f, 0.0f, 0.0f, -20.0f, 0.0f);
}
void func_slct_162D4(void) {
    func_slct_16A50(0, 0);
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 8);
    uvFtRelease('UVEN', 0x12);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_1639C(void) {
    Mtx4F m1;
    Mtx4F m2;
    Vec3F v;
    f32 height;
    f32 angle;

    v = D_slct_D023E0;
    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    if (D_8002CFF8 == 4) {
        D_slct_D00834.lists->items[3].unk2 = 1;
        D_slct_D00834.pos->y = 106;
    } else {
        D_slct_D00834.lists->items[3].unk2 = 2;
        D_slct_D00834.pos->y = 81;
    }
    D_slct_B00184 = 8;
    D_slct_D018E0 = 10.0f;
    uvFtAcquire('UVTR', 9);
    uvFtAcquire('UVEN', 0xB);
    (*D_slct_B001B8)->env = 0xB;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, 9);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, 0xB);
    D_80025BFC->identity(&m1);
    D_80025BFC->identity(&m2);
    height = -9.0f;
    D_80025BFC->translate(&m2, v.x, v.y + height, v.z);
    (*D_slct_B001B8)->unkF8 = height;
    D_80025C7C->unk28(*D_slct_B001B8, &m2);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &(*D_slct_B001B8)->mtx);
    D_80025BFC->translate(&m1, v.x, v.y, v.z);
    angle = 11.0f;
    D_80025BFC->rotate(&m1, angle * 0.01745329f, 'z');
    D_slct_B0002C->unk14(D_slct_B001E8[0], 2, 0, 5, 0, 6, 0, 14, 10.0f, 9, 1, 15, &m1, 8, 1, 0);
    func_slct_16A50(0, 1);
    D_slct_D018BC = 1;
    D_slct_B002A8 = 0;
    func_slct_16794(D_slct_B00300.x, D_slct_B00300.y, D_slct_B002F4, -10.0f, D_slct_B002FC);
}
void func_slct_166CC(void) {
    func_slct_16A50(0, 0);
    D_80025C08->unk74();
    D_80025C48->unk08();
    uvFtRelease('UVTR', 9);
    uvFtRelease('UVEN', 0xB);
    (*D_slct_B001B8)->env = -1;
    D_80025C1C->unk08((*D_slct_B001B8)->chan, -1);
    D_80025BF8->unk18((*D_slct_B001B8)->chan, -1);
}
void func_slct_16794(f32 x, f32 z, f32 unused, f32 angle, f32 unused2) {
    D_80025BFC->translate(&(*D_slct_B001B8)->unkFC, -x, -(*D_slct_B001B8)->unkF8, -z);
    D_80025BFC->rotate(&(*D_slct_B001B8)->unkFC, D_slct_D018E0 * 0.01745329f, 'z');
    D_80025BFC->rotate(&(*D_slct_B001B8)->unkFC, angle * 0.01745329f, 'x');
    D_80025BFC->translate(&(*D_slct_B001B8)->unkFC, x, (*D_slct_B001B8)->unkF8, z);
    D_80025BFC->copy(&(*D_slct_B001B8)->mtx, &(*D_slct_B001B8)->unkFC);
}
void func_slct_168C4(f32 x, f32 z, f32 angle) {
    Mtx4F m;

    D_80025BFC->copy(&m, &(*D_slct_B001B8)->unkFC);
    D_80025BFC->translate(&m, -x, -(*D_slct_B001B8)->unkF8, -z);
    m.m[0][0] = 1.0f;
    m.m[1][1] = 1.0f;
    m.m[2][2] = 1.0f;
    m.m[0][1] = 0.0f;
    m.m[0][2] = 0.0f;
    m.m[1][0] = 0.0f;
    m.m[1][2] = 0.0f;
    m.m[2][0] = 0.0f;
    m.m[2][1] = 0.0f;
    D_80025BFC->rotate(&m, D_slct_D018E0 * 0.01745329f, 'z');
    D_80025BFC->rotate(&m, angle * 0.01745329f, 'x');
    D_80025BFC->translate(&m, x, (*D_slct_B001B8)->unkF8, z);
    D_80025BFC->copy(&(*D_slct_B001B8)->unkFC, &m);
    D_80025BFC->copy(&(*D_slct_B001B8)->mtx, &(*D_slct_B001B8)->unkFC);
}
void func_slct_16A50(s32 i, s32 arg1) {
    D_slct_B0002C->unk14(D_slct_B001E8[i], 0x1B, arg1, 0);
    D_slct_B0002C->unk08(D_slct_B001E8[i]);
}
void func_slct_16ABC(void) {
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0x1E600000);
    D_80025C44->unk14(0x1E);
    D_80025C44->rect(0, 56, 188, 240, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->rect(264, 320, 188, 240, 1.0f, 0.0f, 0.0f, 1.0f);
    D_80025C44->rect(0, 56, 0, 52, 0.0f, 1.0f, 1.0f, 0.0f);
    D_80025C44->rect(264, 320, 0, 52, 1.0f, 0.0f, 1.0f, 0.0f);
    D_80025C44->unk10(0x1EE00000);
    D_80025C44->unk14(0x21);
    D_80025C44->rect(0, 42, 52, 188, 0.0f, 1.0f, 0.0f, 2.0f);
    D_80025C44->rect(278, 319, 52, 188, 1.0f, 0.0f, 0.0f, 2.0f);
    D_80025C44->unk14(0x22);
    D_80025C44->rect(56, 264, 202, 240, 0.0f, 13.0f, 0.0f, 1.0f);
    D_80025C44->rect(56, 264, 0, 37, 0.0f, 13.0f, 0.0f, 1.0f);
    D_80025C44->unk54();
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0x1E600000);
    D_80025C14->unk10(D_slct_D018EC);
    D_80025C14->unk10(D_slct_D018F0);
    D_80025C44->unk54();
}
void func_slct_16D94(void) {
    D_80025C14->unk1C(D_slct_B002D6, 3, 1, 0xB, 1, 0xC, 0, 0);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025C14->unk10(D_slct_B002D6);
    D_80025C14->unk10(D_slct_B002D4);
    D_80025C44->unk54();
}
void func_slct_16E78(void) {
    if (D_80025BE8->unk38(0) != 0) {
        D_slct_D0190C = 5;
        D_slct_D01910 = 3.0f;
        D_slct_B00040[0].unk4 = D_80025BE8->unk2C(0);
    } else {
        D_slct_D0190C = 6;
        D_slct_D01910 = 3.0f;
        D_slct_B00040[0].unk4 = D_80025BE8->unk2C(0);
    }
}
void func_slct_16F28(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D001E8);
}
s32 func_slct_16F54(void) {
    s32 file;

    D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
    file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
    if (file >= 0 && D_80025BE8->unk58(0, file, 0, 0x400, &D_8002CD98) == 0) {
        return 1;
    }
    return 0;
}
s32 func_slct_16FF4(s32 file) {
    s32 p;
    s32 i;
    s32 *cur;
    s32 *save;

    switch (D_80025BE8->unk54(0, file, 0, 0x400, &D_8002CD98)) {
        case 0:
            for (p = 0; p < 2; p++) {
                cur = D_8002CCB0[p];
                save = D_8002D01C[p];
                for (i = 0; i < 9; i++) {
                    if (save[i] == 0) {
                        D_slct_B00110[p][i] = D_slct_D0225C[i];
                        save[i] = D_slct_D02228[D_slct_D0225C[i]];
                    }
                    cur[i] = save[i];
                }
                D_80025CF0.unk7050[p] = D_8002CD98.unk2CC[p];
            }
            D_80025CF0.unk18 = D_8002CD98.unk2D0;
            D_80025CF0.unk1C = D_8002CD98.unk2D4;
            D_80025CF0.unk20 = D_8002CD98.unk2D8;
            D_80025CF0.unk178 = D_8002CD98.unk2DC;
            D_80025CF0.unk179 = D_8002CD98.unk2DD;
            D_80025CF0.unk17B = D_8002CD98.unk2DE;
            D_80025CF0.unk17C = D_8002CD98.unk2DF;
            return 1;
        case 17:
            D_slct_B00040[0].unk4 = 17;
        default:
            return 0;
    }
}
void func_slct_17240(void) {
    D_slct_D018D8 = D_slct_B001BC->lists->cursor;
    D_slct_D018DC = 1;
}
void func_slct_17268(void) {
    D_80025BE8->unk5C(0, D_slct_D018D8);
    D_slct_B002E0[0] = 0;
    D_slct_D018DC = 0;
    D_slct_D018D8 = -1;
}
void func_slct_172B4(void) {
    s32 i;
    s32 r;

    if (D_slct_B00040[0].unk6 != 0) {
        D_slct_B001BC->unk20 = 0;
        D_slct_B00040[0].unk4 = D_80025BE8->unk2C(0);
        D_slct_D018E8 = -1;
        if ((D_slct_B00040[0].unk4 & 1) && !(D_slct_B00040[0].unk4 & 8)) {
            for (i = 0; i < 16; i++) {
                if (D_80025BE8->unk40(0, i, &D_slct_B00008) != 0) {
                    D_80025C78->unkD8(0xC);
                    D_80025C18->sprintf(D_slct_B001BC->lists->items[i].text[D_80025CF0.unk174], "%s - %s", D_slct_B00008.unk11, D_slct_B00008.unkC);
                    D_slct_B001BC->lists->items[i].unk2 = 1;
                } else {
                    D_80025C78->unkE0(0xC);
                    D_80025C18->sprintf(D_slct_B001BC->lists->items[i].text[D_80025CF0.unk174], "%s", D_slct_D00F0C[D_80025CF0.unk174]);
                    D_slct_B001BC->lists->items[i].unk2 = 0;
                }
            }
            D_slct_B001BC->unk20 = 1;
            D_slct_B001BC->lists->cursor = D_slct_B00030->firstItem(D_slct_B001BC->lists);
            D_slct_B00040[0].unk6 = 0;
        }
    }
    if (D_slct_D018DC != 0 && (D_slct_B00040[0].unk4 & 1)) {
        func_slct_01964(D_slct_B002E0, 0, 1);
        r = D_slct_B00030->button(0, D_slct_B001BC->lists);
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                D_slct_D018DC = 0;
                return;
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B002E0[0] != 0) {
                    func_slct_17268();
                    D_slct_D018DC = 0;
                    D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk2 = 0;
                    D_80025C18->sprintf(D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].text[D_80025CF0.unk174], D_slct_D00F0C[D_80025CF0.unk174]);
                    D_slct_B001BC->lists->cursor = D_slct_B00030->firstItem(D_slct_B001BC->lists);
                    return;
                }
                D_slct_D018DC = 0;
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    } else {
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
        }
        r = D_slct_B00030->button(0, D_slct_B001BC->lists);
        if (r == 7) {
            if (D_slct_B00190[0][1] == 0) {
                D_slct_B00190[0][1] = 1;
                if (D_slct_B001BC->parent != NULL) {
                    D_slct_B001C8 = D_slct_D019D8[1];
                    D_slct_D018A8 = 2;
                    D_slct_D018AC = 0;
                }
            }
        } else {
            D_slct_B00190[0][1] = 0;
        }
        if (r == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B001BC->lists->cursor != -1) {
                    D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4]();
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    }
}
void func_slct_177A8(void) {
    char buf[256];
    s32 x;
    s32 pages;
    s32 free;
    s32 i;
    s32 x2;
    s32 y;

    free = 0;
    if (D_slct_B001BC->unk20 == 0) {
        D_80025C78->unkE0(0xC);
        D_80025C78->unkE0(0xAB);
        D_80025C00->unk04(1);
        D_80025C00->unk0C(30, 227, 255, 255);
        x = 160 - D_80025C00->unk18(D_slct_D01200[D_80025CF0.unk174]) / 2;
        D_80025C00->unk24(x, 120 - D_80025C00->unk1C() / 2, D_slct_D01200[D_80025CF0.unk174]);
        D_80025C00->unk04(12);
        D_80025C00->unk0C(255, 127, 30, 255);
        x = 160 - D_80025C00->unk18(D_slct_D0177C[D_80025CF0.unk174]) / 2;
        y = D_slct_B001BC->pos->y - D_80025C00->unk1C() * 17 - 34;
        D_80025C00->unk24(x, y, D_slct_D0177C[D_80025CF0.unk174]);
        D_slct_B00040[0].unk6 = 1;
        return;
    }
    D_80025C00->unk04(12);
    D_80025C00->unk0C(30, 227, 255, 255);
    D_80025C00->unk24(D_slct_B001BC->pos->x, D_slct_B001BC->pos->y + 13, D_slct_D01764[D_80025CF0.unk174]);
    D_80025C00->unk24((s32)(255.75 - D_80025C00->unk18("Pages") / 2), D_slct_B001BC->pos->y + 13, D_slct_D01770[D_80025CF0.unk174]);
    D_80025C00->unk28();
    D_80025C00->unk0C(210, 210, 210, 255);
    for (i = 0; i < 16; i++) {
        pages = 0;
        if (D_80025BE8->unk40(0, i, &D_slct_B00008) != 0) {
            pages = D_slct_B00008.size / 256;
            if (D_slct_B00008.size % 256) {
                pages++;
            }
        }
        D_80025C18->sprintf(buf, "%d", pages);
        D_80025C00->unk24((s32)(255.75 - D_80025C00->unk18(buf) / 2), D_slct_B001BC->pos->y - (D_80025C00->unk1C() + 2) * i, buf);
        D_80025C18->sprintf(buf, "%d.", i + 1);
        D_80025C00->unk24(D_slct_B001BC->pos->x - D_80025C00->unk18(buf) - 2, D_slct_B001BC->pos->y - (D_80025C00->unk1C() + 2) * i, buf);
        D_80025C00->unk28();
    }
    D_80025BE8->unk50(0, &free);
    free /= 256;
    D_80025C18->sprintf(buf, "%s %d", D_slct_D01794[D_80025CF0.unk174], free);
    x = 160 - D_80025C00->unk18(buf) / 2;
    x2 = D_80025C00->unk18(buf) / 2 + 160;
    D_80025C00->unk0C(30, 227, 255, 255);
    D_80025C00->unk24(x, 22, D_slct_D01794[D_80025CF0.unk174]);
    D_80025C00->unk0C(255, 255, 255, 255);
    if (free < 0 || free >= 124) {
        free = 0;
    }
    D_80025C18->sprintf(buf, "%d", free);
    D_80025C00->unk24(x2 - D_80025C00->unk18(buf), 22, buf);
    y = D_slct_B001BC->pos->y - D_80025C00->unk1C() * 17 - 34;
    if (D_slct_D018DC != 0) {
        D_80025C18->sprintf(buf, "%s  %s", D_slct_D017A0[D_80025CF0.unk174], "Yes No");
        x = 160 - D_80025C00->unk18(buf) / 2;
        x2 = D_80025C00->unk18(buf) / 2 + 160;
        D_80025C00->unk0C(255, 127, 30, 255);
        D_80025C00->unk24(x, y, D_slct_D017A0[D_80025CF0.unk174]);
        if (D_slct_B002E0[0] != 0) {
            D_80025C00->unk0C(251, 204, 30, 255);
        } else {
            D_80025C00->unk0C(210, 210, 210, 255);
        }
        D_80025C00->unk24(x2 - D_80025C00->unk18(D_slct_D017AC[D_80025CF0.unk174]), y, D_slct_D017B8[D_80025CF0.unk174][0]);
        if (D_slct_B002E0[0] == 0) {
            D_80025C00->unk0C(251, 204, 30, 255);
        } else {
            D_80025C00->unk0C(210, 210, 210, 255);
        }
        D_80025C00->unk24(x2 - D_80025C00->unk18(D_slct_D017B8[D_80025CF0.unk174][1]), y, D_slct_D017B8[D_80025CF0.unk174][1]);
        D_80025C00->unk28();
        return;
    }
    D_80025C00->unk0C(255, 127, 30, 255);
    D_80025C00->unk24(160 - D_80025C00->unk18(D_slct_D0177C[D_80025CF0.unk174]) / 2, y, D_slct_D0177C[D_80025CF0.unk174]);
    D_80025C00->unk0C(251, 204, 30, 255);
    x = 160 - D_80025C00->unk18(D_slct_D01788[D_80025CF0.unk174]) / 2;
    D_80025C00->unk24(x, y - D_80025C00->unk1C() - 2, D_slct_D01788[D_80025CF0.unk174]);
    D_80025C00->unk28();
}
void func_slct_181D0(void) {
    s32 i;
    s32 empty;

    func_slct_15EF4();
    D_80025C78->unkE0(0xDB);
    D_slct_B002A8 = 0;
    D_slct_B001C8 = NULL;
    D_slct_B001BC = &D_slct_D001E8;
    D_slct_B001BC->parent = &D_slct_D00074;
    D_slct_D018A8 = 0;
    D_slct_B002E0[0] = 0;
    func_slct_19084();
    empty = 1;
    for (i = 0; i < 16; i++) {
        if (D_80025BE8->unk40(0, i, &D_slct_B00008) != 0) {
            empty = 0;
            D_80025C18->sprintf(D_slct_B001BC->lists->items[i].text[D_80025CF0.unk174], "%s - %s", D_slct_B00008.unk11, D_slct_B00008.unkC);
            D_slct_B001BC->lists->items[i].unk2 = 1;
        } else {
            D_80025C18->sprintf(D_slct_B001BC->lists->items[i].text[D_80025CF0.unk174], "%s", D_slct_D00F0C[D_80025CF0.unk174]);
            D_slct_B001BC->lists->items[i].unk2 = 0;
        }
    }
    if (empty) {
        D_80025C78->unkE0(0xC);
    }
    func_slct_017E0();
    D_slct_B00190[0][0] = 1;
    D_slct_B001BC->lists->cursor = D_slct_B00030->firstItem(D_slct_B001BC->lists);
    D_80025C00->unk04(3);
}
void func_slct_1843C(void) {
    D_slct_D018E8 = -1;
}
// The folding term `(D_80025CF0.unk174 & 1) * 0` gives the language load a second reference, so
// the optimiser keeps the load ($v1) apart from the switch temporary ($v0) and the code generator
// copies one into the other; the assembler then deletes the copy and compares $v1, and the
// GameState address, with $v0 and $v1 both taken, lands in $a1 as in the ROM.
void func_slct_1844C(void) {
    s32 x;
    s32 i;
    s32 j;
    s32 ys[2];
    s32 w;
    s32 h;
    Mtx4F m;

    x = 0xAA;
    switch (D_80025CF0.unk174 + (D_80025CF0.unk174 & 1) * 0) {
        case 0:
            break;
        case 1:
            x = 0x94;
            break;
        case 2:
            x = 0x94;
            break;
    }
    if (D_80025CF0.unk24 == 1) {
        ys[0] = 0x2D;
    } else {
        ys[0] = 0xA4;
        ys[1] = 0x2D;
    }
    D_80025C00->unk04(1);
    D_80025C00->unk0C(255, 255, 255, 255);
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0xBE7C0000);
    D_80025BFC->identity(&m);
    D_80025BFC->unk7C(&m);
    for (i = 0; i < D_80025CF0.unk24; i++) {
        if (D_80025CF0.unk24 < 2 || D_slct_B00294[i] == 0) {
            switch (D_80025CF0.unk174) {
                case 0:
                    D_80025C44->unk14(0x5AC);
                    D_80025C20->size(0x5AC, 1, &w, &h, 0);
                    break;
                case 1:
                    D_80025C44->unk14(0x5A9);
                    D_80025C20->size(0x5A9, 1, &w, &h, 0);
                    break;
                case 2:
                    D_80025C44->unk14(0x5A8);
                    D_80025C20->size(0x5A8, 1, &w, &h, 0);
                    break;
            }
            D_80025C08->unk3C(1, 1, 1, 1);
            D_80025C44->rect(x, x + w - 1, ys[i], ys[i] + h - 1, 0.0f, 1.0f, 0.0f, 1.0f);
            for (j = 0; j < 3; j++) {
                func_slct_116E0(D_slct_D01954[D_80025CF0.unk138[i].unk0 - 1][j], 100, x + w + 4, ys[i] + h - j * 11 - 10);
            }
        }
    }
    D_80025C44->unk54();
}
void func_slct_18800(void) {
    s32 parent;
    s32 window;
    s32 panel;
    s32 out;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "selection");
    D_80025C64->unk08(parent, window);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "cam");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "dist", 0x11, -100.0f, 100.0f, &D_slct_B002F0, &out);
    D_80025C80->unk104(panel, "pit", 0x11, -180.0f, 180.0f, &D_slct_B002F8, &out);
    D_80025C80->unk104(panel, "hdg", 0x11, -180.0f, 180.0f, &D_slct_B002F4, &out);
    D_80025C80->unk104(panel, "rol", 0x11, -180.0f, 180.0f, &D_slct_B002FC, &out);
    D_80025C80->unk104(panel, "tgtx", 0x11, -100.0f, 100.0f, &D_slct_B00300.x, &out);
    D_80025C80->unk104(panel, "tgty", 0x11, -100.0f, 100.0f, &D_slct_B00300.y, &out);
    D_80025C80->unk104(panel, "tgtz", 0x11, -100.0f, 100.0f, &D_slct_B00300.z, &out);
    D_80025C80->unk104(panel, "fov", 0x11, 0.01f, 179.0f, &D_slct_D0191C, &out);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "car");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "xscale", 0x11, -10.0f, 10.0f, &D_slct_B0030C, &out);
    D_80025C80->unk104(panel, "yscale", 0x11, -10.0f, 10.0f, &D_slct_B00310, &out);
    D_80025C80->unk104(panel, "hdg", 0x11, -180.0f, 180.0f, &D_slct_B00314, &out);
    D_80025C80->unk104(panel, "offx", 0x11, -100.0f, 100.0f, &D_slct_B00318, &out);
    D_80025C80->unk104(panel, "offy", 0x11, -100.0f, 100.0f, &D_slct_B0031C, &out);
    D_80025C80->unk104(panel, "offz", 0x11, -100.0f, 100.0f, &D_slct_B00320, &out);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "cont");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "line width", 0x12, 0.0f, 10.0f, &D_slct_B00324, &out);
    D_80025C80->unk104(panel, "start xoff", 0x12, -100.0f, 100.0f, &D_slct_B00328, &out);
    D_80025C80->unk104(panel, "start yoff", 0x12, -100.0f, 100.0f, &D_slct_B0032C, &out);
    D_80025C80->unk104(panel, "end xoff2", 0x12, -100.0f, 100.0f, &D_slct_B00330, &out);
    D_80025C80->unk104(panel, "end yoff2", 0x12, -100.0f, 100.0f, &D_slct_B00334, &out);
    D_80025C80->unk104(panel, "font xoff", 0x12, -100.0f, 100.0f, &D_slct_B00338, &out);
    D_80025C80->unk104(panel, "font yoff", 0x12, -100.0f, 100.0f, &D_slct_B0033C, &out);
}






























Vec3F D_slct_D023D4 = { 28.676f, -137.876f, 110.134f };
Vec3F D_slct_D023E0 = { -113.016f, 163.534f, 234.881f };

s32 func_slct_18E98(void) {
    s32 file = 0;
    s32 pad[2];
    char names[16][16] = {
        "FILE ONE", "FILE TWO", "FILE THREE", "FILE FOUR",
        "FILE FIVE", "FILE SIX", "FILE SEVEN", "FILE EIGHT",
        "FILE NINE", "FILE TEN", "FILE ELEVEN", "FILE TWELVE",
        "FILE THIRTEEN", "FILE FOURTEEN", "FILE FIFTEEN", "FILE SIXTEEN",
    };
    char exts[16][16] = {
        "A", "B", "C", "D", "E", "F", "G", "H",
        "I", "J", "K", "L", "M", "N", "O", "P",
    };
    s32 i;

    for (i = 0; i < 16; i++) {
        D_80025BE8->unk3C(i + 5, i + 10);
        switch (D_80025BE8->unk48(0, (s32)names[i], (s32)exts[i], 0xA00, &file)) {
            case -1:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
                break;
            case 0:
                if (file >= 0) {
                    D_80025BE8->unk58(0, file, 0, 0x400, &D_8002CD98);
                }
                break;
        }
    }
    return file;
}
void func_slct_19020(void) {
    D_slct_D00254[1].unk2 = 1;
    D_slct_D00254[2].unk2 = 1;
}
void func_slct_19038(void) {
    D_slct_B00038 = 1;
    D_slct_D00254[1].unk2 = 0;
    D_slct_D00254[2].unk2 = 0;
    if (D_slct_B001BC->lists->cursor == 1 || D_slct_B001BC->lists->cursor == 2) {
        D_slct_B001BC->lists->cursor = 0;
    }
}
void func_slct_19084(void) {
    s32 i;

    D_slct_B00038 = 0;
    D_80025BE8->unk04();
    for (i = 0; i < 4; i++) {
        if (D_80025BE8->unk08(i) != 0) {
            D_slct_B00040[i].unk0 = 1;
            D_slct_B00040[i].unk2 = i;
            D_slct_B00040[i].unk4 = D_80025BE8->unk2C(i);
            D_slct_B00040[i].unk6 = 0;
        } else {
            D_slct_B00040[i].unk0 = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (D_slct_B00040[i].unk0 == 0) {
            break;
        }
        D_slct_B00038++;
    }
    D_80025BE8->unk30(func_slct_133E0);
}
void func_slct_19194(void) {
    D_slct_D018A8 = 0;
    if (D_slct_D0190C != 0) {
        D_slct_B001BC->unk20 = 0;
        switch (D_slct_D0190C) {
            case 3:
                if (D_slct_D01910 > 0.0f) {
                    D_slct_D01910 -= D_80025CF0.unk80;
                } else {
                    D_slct_D01910 = 0.0f;
                    D_slct_D0190C = 0;
                    func_slct_02E34();
                    func_slct_02E98(&D_slct_D00230);
                }
                break;
            case 4:
                if (D_slct_D01910 > 0.0f) {
                    D_slct_D01910 -= D_80025CF0.unk80;
                } else {
                    D_slct_D01910 = 0.0f;
                    func_slct_02E34();
                    func_slct_02E98(&D_slct_D00074);
                }
                break;
        }
    } else {
        if (D_slct_B001BC->lists->cursor != -1) {
            D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
        }
        if (D_slct_B00030->button(0, D_slct_B001BC->lists) == 8) {
            if (D_slct_B00190[0][0] == 0) {
                D_slct_B00190[0][0] = 1;
                if (D_slct_B001BC->lists->cursor != -1) {
                    D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
                    D_slct_D018A8 = 2;
                    D_slct_D018AC = 0;
                }
            }
        } else {
            D_slct_B00190[0][0] = 0;
        }
    }
}
void func_slct_19384(void) {
    s32 x;
    s32 y;
    char buf[64];
    s32 pad;
    s32 w;

    D_80025C00->unk0C(30, 227, 255, 255);
    if (D_80025CF0.unk174 == 0) {
        D_80025C00->unk04(1);
    } else {
        D_80025C00->unk04(11);
    }
    if (D_slct_D0190C != 0) {
        D_slct_B001BC->unk20 = 0;
        switch (D_slct_D0190C) {
            case 3:
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf, "%s", D_slct_D0120C[D_80025CF0.unk174]);
                    w = D_80025C00->unk18(buf);
                    D_80025C00->unk24(160 - w / 2, 120 - D_80025C00->unk1C() / 2, buf);
                } else if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf, "%s", D_slct_D01218[D_80025CF0.unk174]);
                    w = D_80025C00->unk18(buf);
                    D_80025C00->unk24(160 - w / 2, 120 - D_80025C00->unk1C() / 2, buf);
                }
                break;
            case 4:
                if (D_slct_D01910 > 1.5f) {
                    D_80025C18->sprintf(buf, "%s", D_slct_D0120C[D_80025CF0.unk174]);
                    w = D_80025C00->unk18(buf);
                    D_80025C00->unk24(160 - w / 2, 120 - D_80025C00->unk1C() / 2, buf);
                } else if (D_slct_D01910 < 1.5f && D_slct_D01910 > 0.0f) {
                    D_80025C18->sprintf(buf, "%s", D_slct_D01224[D_80025CF0.unk174]);
                    w = D_80025C00->unk18(buf);
                    D_80025C00->unk24(160 - w / 2, 120 - D_80025C00->unk1C() / 2, buf);
                }
                break;
        }
    } else {
        D_80025C78->unkE0(0xE);
        D_80025C78->unkE0(0xDB);
        D_80025C00->unk04(1);
        y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 5 + D_slct_B001BC->pos->y;
        D_80025C00->unk04(0);
        x = 160 - D_80025C00->unk18(D_slct_D01230[D_80025CF0.unk174]) / 2;
        D_80025C00->unk0C(255, 127, 30, 255);
        D_80025C00->unk24(x, y, D_slct_D01230[D_80025CF0.unk174]);
        if (D_80025CF0.unk174 == 0) {
            D_80025C00->unk04(1);
        } else {
            D_80025C00->unk04(11);
        }
        D_80025C00->unk0C(30, 227, 255, 255);
        y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 4 + D_slct_B001BC->pos->y;
        D_80025C00->unk24(160 - D_80025C00->unk18(D_slct_D0123C[D_80025CF0.unk174]) / 2, y, D_slct_D0123C[D_80025CF0.unk174]);
        y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 3 + D_slct_B001BC->pos->y;
        D_80025C00->unk24(160 - D_80025C00->unk18(D_slct_D01248[D_80025CF0.unk174]) / 2, y, D_slct_D01248[D_80025CF0.unk174]);
        y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 2 + D_slct_B001BC->pos->y;
        D_80025C00->unk24(160 - D_80025C00->unk18(D_slct_D01254[D_80025CF0.unk174]) / 2, y, D_slct_D01254[D_80025CF0.unk174]);
    }
}
void func_slct_19AA4(void) {
    s32 file;

    func_slct_15EF4();
    func_slct_017E0();
    func_slct_19084();
    D_slct_B001BC->unk20 = 1;
    if (D_slct_B00040[0].unk4 & 1) {
        D_80025BE8->unk3C(D_80025CF0.unk6FB8, D_80025CF0.unk6FBC);
        file = D_80025BE8->unk44(0, D_80025CF0.unk6FB0, D_80025CF0.unk6FB4);
        if (file >= 0) {
            D_slct_D018E4 = file;
            D_8002CC8C = file;
        } else {
            D_slct_D018E4 = -1;
            D_8002CC8C = -1;
        }
    } else {
        func_slct_19B9C();
    }
}
void func_slct_19B78(void) {
    D_slct_B001C8 = 0;
    func_slct_017E0();
}
void func_slct_19B9C(void) {
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00074);
}

void func_slct_19BC8(void) {
    static f32 D_slct_D025EC = 0.25f;

    if (D_slct_D025EC < -0.25f) {
        D_slct_D025EC = 0.25f;
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x04800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->unk10(D_slct_D018B8);
    D_80025C44->unk54();
    if (D_slct_D025EC > 0.0f) {
        D_80025C00->unk04(1);
        D_slct_B00030->text(270 - D_80025C00->unk18(D_slct_D00E7C[D_80025CF0.unk174]), 23, 1, 251, 204, 30, 255, D_slct_D00E7C[D_80025CF0.unk174], 1);
    }
    D_slct_D025EC -= D_80025CF0.unk80;
}
void func_slct_19D54(void) {
    s32 hw;

    func_slct_15EF4();
    D_80025C78->unkE0(0xC);
    D_80025C78->unkE0(0xDB);
    D_slct_B001BC->parent = &D_slct_D00BC4;
    D_slct_B001BC->lists->cursor = 0;
    D_slct_D018B8 = -1;
    D_slct_D018B8 = D_80025C14->unk04();
    switch (D_80025CF0.unk174) {
        case 0:
            uvFtAcquire('UVTX', 9);
            uvFtAcquire('UVTX', 8);
            uvFtAcquire('UVBT', 0x1A);
            D_80025C14->unk1C(D_slct_D018B8, 9, 0x1A, 0);
            break;
        case 1:
            uvFtAcquire('UVTX', 0x5A6);
            uvFtAcquire('UVTX', 8);
            uvFtAcquire('UVBT', 0x52);
            D_80025C14->unk1C(D_slct_D018B8, 9, 0x52, 0);
            break;
        case 2:
            uvFtAcquire('UVTX', 0x5A5);
            uvFtAcquire('UVTX', 0x5A4);
            uvFtAcquire('UVBT', 0x51);
            D_80025C14->unk1C(D_slct_D018B8, 9, 0x51, 0);
            break;
    }
    hw = D_80025C14->unk14(D_slct_D018B8) / 2;
    D_80025C14->unk1C(D_slct_D018B8, 2, 160 - hw, 120 - D_80025C14->unk18(D_slct_D018B8) / 2, 3, 1, 0);
}
void func_slct_19FB8(void) {
    s32 r;

    D_slct_D018A8 = 0;
    r = D_slct_B00030->button(0, D_slct_B001BC->lists);
    if (r == 7) {
        if (D_slct_B00190[0][1] == 0) {
            D_slct_B00190[0][1] = 1;
            if (D_slct_B001BC->parent != NULL) {
                D_slct_B001C8 = D_slct_D019D8[1];
                D_slct_B0017C = 1;
                D_slct_B00180 = 0;
            }
        }
    } else {
        D_slct_B00190[0][1] = 0;
    }
    if (r == 8) {
        if (D_slct_B00190[0][0] == 0) {
            D_slct_B00190[0][0] = 1;
            if (D_slct_B001BC->lists->cursor != -1) {
                D_slct_B001C8 = func_slct_159FC;
                D_slct_B0017C = 1;
                D_slct_B00180 = 1;
            }
        }
    } else {
        D_slct_B00190[0][0] = 0;
    }
}
void func_slct_1A0CC(void) {
    switch (D_80025CF0.unk174) {
        case 0:
            D_80025C08->unk74();
            uvFtRelease('UVTX', 9);
            uvFtRelease('UVTX', 8);
            uvFtRelease('UVBT', 0x1A);
            break;
        case 1:
            D_80025C08->unk74();
            uvFtRelease('UVTX', 0x5A6);
            uvFtRelease('UVTX', 8);
            uvFtRelease('UVBT', 0x52);
            break;
        case 2:
            D_80025C08->unk74();
            uvFtRelease('UVTX', 0x5A5);
            uvFtRelease('UVTX', 0x5A4);
            uvFtRelease('UVBT', 0x51);
            break;
    }
    D_80025C14->unk08(D_slct_D018B8);
    D_slct_D018B8 = -1;
}
void func_slct_1A208(void) {
}
void func_slct_1A210(void) {
    func_slct_15D9C();
    func_slct_02E34();
    func_slct_02E98(&D_slct_D00D20);
}
void func_slct_1A244(void) {
    static s32 D_slct_D025F0 = 0;
    static f32 D_slct_D025F4 = 0.5f;
    static s32 D_slct_D025F8[6] = { 0x3EC, 0x3FA, 0x3FB, 0x3EA, 0x3EB, 0x3EF };
    s32 x;
    s32 y;
    s32 h;
    s32 w;

    if (D_slct_D025F4 < 0.0f) {
        D_slct_D025F4 = 0.5f;
        if (++D_slct_D025F0 >= 6) {
            D_slct_D025F0 = 0;
        }
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x800000);
    D_80025C44->unk10(0x1E600000);
    switch (D_80025CF0.unk174) {
        case 0: D_80025C44->unk14(9); h = 0xB; w = 0x59; break;
        case 1: D_80025C44->unk14(0x5A6); h = 0xA; w = 0x49; break;
        case 2: D_80025C44->unk14(0x5A5); h = 0xB; w = 0x69; break;
    }
    switch (D_80025CF0.unk174) {
        case 0:
            x = 0x86;
            break;
        case 1:
            x = 0x92;
            break;
        case 2:
            x = 0x8B;
            break;
    }
    D_80025C44->rect(x, x + w, 0xCA, 0xCA + h, 0.0f, 1.0f, 0.0f, 1.0f);
    switch (D_80025CF0.unk174) {
        case 0:
            D_80025C44->unk14(8);
            break;
        case 1:
            D_80025C44->unk14(8);
            break;
        case 2:
            D_80025C44->unk14(0x5A4);
            break;
    }
    x = 0x22;
    y = 0x47;
    D_80025C44->rect(x, x + 8, y, y + 0x63, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->unk14(D_slct_D025F8[D_slct_D025F0]);
    switch (D_80025CF0.unk174) {
        case 0:
            x = 0x9F;
            y = 0x8C;
            break;
        case 1:
            x = 0xFF;
            y = 0x9C;
            break;
        case 2:
            x = 0xF9;
            y = 0x8F;
            break;
    }
    D_80025C44->rect(x, x + 0xF, y, y + 0xF, 0.0f, 1.0f, 0.0f, 1.0f);
    D_80025C44->unk54();
    D_slct_D025F4 -= D_80025D70;
}
void func_slct_1A5BC(s32 x, s32 y, s32 port) {
    s32 r;
    s32 lx;
    s32 aw;
    s32 w;

    D_80025C00->unk04(0);
    r = D_slct_B00030->leftRight(port, D_slct_B001BC);
    lx = x + 2;
    if (r == 2) {
        D_slct_B00030->text(lx, y, 0, 251, 204, 30, 255, ">", 1);
    } else {
        D_slct_B00030->text(lx, y, 0, 210, 210, 210, 255, ">", 1);
    }
    w = D_80025C00->unk18(D_slct_B001BC->lists->items[0].text[D_80025CF0.unk174]);
    aw = D_80025C00->unk18("<");
    lx = x - w - aw - 2;
    if (r == 1) {
        D_slct_B00030->text(lx, y, 0, 251, 204, 30, 255, "<", 1);
    } else {
        D_slct_B00030->text(lx, y, 0, 210, 210, 210, 255, "<", 1);
    }
}
void func_slct_1A7D0(void) {
    s32 r;

    D_slct_D018A8 = 0;
    D_80025C78->unkDC();
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xDB);
    D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
    r = D_slct_B00030->button(0, D_slct_B001BC->lists);
    if (r == 7) {
        if (D_slct_B00190[0][1] == 0) {
            D_slct_B00190[0][1] = 1;
            if (D_slct_B001BC->parent != NULL) {
                D_slct_B001C8 = D_slct_D019D8[1];
                D_slct_D018A8 = 2;
                D_slct_D018AC = 0;
                return;
            }
        }
    } else {
        D_slct_B00190[0][1] = 0;
    }
    if (r == 8) {
        if (D_slct_B00190[0][0] == 0) {
            D_slct_B00190[0][0] = 1;
            D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
            D_slct_D018A8 = 2;
            D_slct_D018AC = 0;
        }
    } else {
        D_slct_B00190[0][0] = 0;
    }
}
void func_slct_1A960(void) {
    s32 y;
    char buf[64];

    D_80025C00->unk0C(30, 227, 255, 255);
    if (D_80025CF0.unk174 == 0) {
        D_80025C00->unk04(1);
    } else {
        D_80025C00->unk04(11);
    }
    y = (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 4 + D_slct_B001BC->pos->y;
    D_80025C18->sprintf(buf, "%s", D_slct_D01260[D_80025CF0.unk174]);
    D_80025C00->unk24(160 - D_80025C00->unk18(buf) / 2, y, buf);
    y = y - D_80025C00->unk1C() - D_slct_B001BC->spacing;
    D_80025C18->sprintf(buf, "%s", D_slct_D0126C[D_80025CF0.unk174]);
    D_80025C00->unk24(160 - D_80025C00->unk18(buf) / 2, y, buf);
    y = y - D_80025C00->unk1C() - D_slct_B001BC->spacing;
    D_80025C18->sprintf(buf, "%s", D_slct_D01278[D_80025CF0.unk174]);
    D_80025C00->unk24(160 - D_80025C00->unk18(buf) / 2, y, buf);
}
f32 func_slct_1ABC8(s32 min, s32 sec, s32 hundredths) {
    return (min * 60 + sec) + hundredths / 100.0f;
}
void func_slct_1ABFC(void) {
    s32 old;

    old = D_80025CF0.unk174;
    D_80025CF0.unk174 = D_slct_B001BC->lists->cursor;
    if (old != D_80025CF0.unk174) {
        switch (old) {
            case 0:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x31);
                uvFtRelease('UVTX', 0x4A);
                uvFtRelease('UVTX', 6);
                uvFtRelease('UVTX', 0x3C);
                uvFtRelease('UVTX', 0x14);
                uvFtRelease('UVTX', 0x4B);
                uvFtRelease('UVTX', 0x1C);
                uvFtRelease('UVTX', 0x41);
                uvFtRelease('UVTX', 0x3F);
                uvFtRelease('UVTX', 0x44);
                uvFtRelease('UVTX', 0x15);
                uvFtRelease('UVTX', 0x18);
                uvFtRelease('UVTX', 0x56F);
                break;
            case 1:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x57C);
                uvFtRelease('UVTX', 0x5A1);
                uvFtRelease('UVTX', 0x58D);
                uvFtRelease('UVTX', 0x599);
                uvFtRelease('UVTX', 0x58F);
                uvFtRelease('UVTX', 0x5A3);
                uvFtRelease('UVTX', 0x595);
                uvFtRelease('UVTX', 0x59F);
                uvFtRelease('UVTX', 0x591);
                uvFtRelease('UVTX', 0x593);
                uvFtRelease('UVTX', 0x597);
                uvFtRelease('UVTX', 0x59D);
                uvFtRelease('UVTX', 0x44);
                break;
            case 2:
                D_80025C08->unk74();
                uvFtRelease('UVTX', 0x57B);
                uvFtRelease('UVTX', 0x5A0);
                uvFtRelease('UVTX', 0x58C);
                uvFtRelease('UVTX', 0x598);
                uvFtRelease('UVTX', 0x58E);
                uvFtRelease('UVTX', 0x5A2);
                uvFtRelease('UVTX', 0x594);
                uvFtRelease('UVTX', 0x59E);
                uvFtRelease('UVTX', 0x590);
                uvFtRelease('UVTX', 0x592);
                uvFtRelease('UVTX', 0x596);
                uvFtRelease('UVTX', 0x59C);
                uvFtRelease('UVTX', 0x44);
                break;
        }
        switch (D_80025CF0.unk174) {
            case 0:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x31);
                uvFtAcquire('UVTX', 0x4A);
                uvFtAcquire('UVTX', 6);
                uvFtAcquire('UVTX', 0x3C);
                uvFtAcquire('UVTX', 0x14);
                uvFtAcquire('UVTX', 0x4B);
                uvFtAcquire('UVTX', 0x1C);
                uvFtAcquire('UVTX', 0x41);
                uvFtAcquire('UVTX', 0x3F);
                uvFtAcquire('UVTX', 0x44);
                uvFtAcquire('UVTX', 0x15);
                uvFtAcquire('UVTX', 0x18);
                uvFtAcquire('UVTX', 0x56F);
                D_80025CF0.unk179 = 1;
                break;
            case 1:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x57C);
                uvFtAcquire('UVTX', 0x5A1);
                uvFtAcquire('UVTX', 0x58D);
                uvFtAcquire('UVTX', 0x599);
                uvFtAcquire('UVTX', 0x58F);
                uvFtAcquire('UVTX', 0x5A3);
                uvFtAcquire('UVTX', 0x595);
                uvFtAcquire('UVTX', 0x59F);
                uvFtAcquire('UVTX', 0x591);
                uvFtAcquire('UVTX', 0x593);
                uvFtAcquire('UVTX', 0x597);
                uvFtAcquire('UVTX', 0x59D);
                uvFtAcquire('UVTX', 0x44);
                D_80025CF0.unk179 = 0;
                break;
            case 2:
                D_80025C08->unk74();
                uvFtAcquire('UVTX', 0x57B);
                uvFtAcquire('UVTX', 0x5A0);
                uvFtAcquire('UVTX', 0x58C);
                uvFtAcquire('UVTX', 0x598);
                uvFtAcquire('UVTX', 0x58E);
                uvFtAcquire('UVTX', 0x5A2);
                uvFtAcquire('UVTX', 0x594);
                uvFtAcquire('UVTX', 0x59E);
                uvFtAcquire('UVTX', 0x590);
                uvFtAcquire('UVTX', 0x592);
                uvFtAcquire('UVTX', 0x596);
                uvFtAcquire('UVTX', 0x59C);
                uvFtAcquire('UVTX', 0x44);
                D_80025CF0.unk179 = 0;
                break;
        }
    }
    func_slct_02E98(D_slct_B001BC->parent);
}
void func_slct_1B11C(void) {
    D_80025CF0.unk174 = 1;
    D_80025CF0.unk179 = 1;
    func_slct_02E98(D_slct_B001BC->parent);
}
void func_slct_1B15C(void) {
    D_80025CF0.unk174 = 2;
    D_80025CF0.unk179 = 1;
    func_slct_02E98(D_slct_B001BC->parent);
}
void func_slct_1B19C(void) {
    D_slct_D018A8 = 0;
    D_slct_B00030->input(D_slct_B00190[0], 0, D_slct_B001BC->lists);
    if (D_slct_B00030->button(0, D_slct_B001BC->lists) == 8) {
        if (D_slct_B00190[0][0] == 0) {
            D_slct_B00190[0][0] = 1;
            D_slct_B001C8 = D_slct_D019D8[D_slct_B001BC->lists->items[D_slct_B001BC->lists->cursor].unk4];
            D_slct_D018A8 = 2;
            D_slct_D018AC = 0;
        }
    } else {
        D_slct_B00190[0][0] = 0;
    }
}
void func_slct_1B28C(void) {
    D_80025C00->unk04(1);
    D_slct_B00030->text(D_slct_B001BC->pos->x - D_80025C00->unk18("Language? Sprache? Langue?") / 2, (D_80025C00->unk1C() + D_slct_B001BC->spacing) * 2 + D_slct_B001BC->pos->y, 1, 30, 227, 255, 255, "Language? Sprache? Langue?", 1);
}
void func_slct_1B370(void) {
    D_80025C78->unkE0(0xE);
    D_80025C78->unkE0(0xDB);
    D_slct_B002A8 = 0;
    D_slct_B001C8 = NULL;
    D_slct_B001BC = &D_slct_D00DA4;
    D_slct_B001BC->lists->cursor = 0;
    if (D_slct_D018A4 != 0 && D_80025BE8->unk10(0, 0x1000) != 0) {
        D_slct_B001BC->parent = &D_slct_D001E8;
        D_slct_D018A4 = 0;
    } else {
        D_slct_B001BC->parent = &D_slct_D00074;
    }
    if (osTvType == 1) {
        func_slct_02E98(D_slct_B001BC->parent);
    }
    func_slct_017E0();
}

// the module descriptor: the interface table's size and the entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SlctInterface *);
} D_slct_D02610 = { 0x10, 0, func_slct_00000 };

// ted.o: the track editor (tedt): a free camera or a camera riding the track's centre line, and
// a GUI window to place, edit, save and load the .TED file's local lights, smackable objects,
// power-ups and letters
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// a point of the centre line of tdata.o: segment number and point index within it
typedef struct {
    s16 seg;
    s16 idx;
} TrackId;

// a track position of tdata.o
typedef struct {
    /* 0x00 */ TrackId id;
    /* 0x04 */ f32 dist;
    /* 0x08 */ f32 lat;
    /* 0x0C */ u16 frac;
} TrackPos; // size = 0x10

// a local light of the .TED file
typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ Vec3F dir;
    /* 0x18 */ Vec3F col;
    /* 0x24 */ f32 range;
    /* 0x28 */ u8 flag;
} TedLight; // size = 0x2C

// a smackable object of the .TED file
typedef struct {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 id;
    /* 0x02 */ u8 unk2;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ Vec3F pos;
    /* 0x14 */ Vec3F rot;
    /* 0x20 */ Vec3F scale;
} TedObject; // size = 0x2C

// a power-up or letter of the .TED file
typedef struct {
    /* 0x00 */ s32 type;
    /* 0x04 */ Vec3F pos;
} TedItem; // size = 0x10

typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ f32 rot[3];    // yaw, pitch, roll of the free camera
    /* 0x18 */ f32 ufoRot[3]; // yaw, pitch, roll on the track
    /* 0x24 */ Mtx4F mtx;
    /* 0x64 */ s32 chan;
    /* 0x68 */ s32 port;
    /* 0x6C */ s32 camMode; // 0: free camera, 1: ride the track
    /* 0x70 */ TrackPos ufoPos;
    /* 0x80 */ s32 type;
    /* 0x84 */ s32 sel;
    /* 0x88 */ s32 count;
    /* 0x8C */ u8 numLights;
    /* 0x90 */ s32 directional;
    /* 0x94 */ f32 light[4]; // red, green, blue, radius
    /* 0xA4 */ f32 dx;
    /* 0xA8 */ f32 dy;
    /* 0xAC */ f32 dz;
    /* 0xB0 */ u8 numObjects;
    /* 0xB4 */ s32 modelId;
    /* 0xB8 */ u8 numPowerups;
    /* 0xBC */ s32 powerupType;
    /* 0xC0 */ u8 numLetters;
    /* 0xC4 */ s32 letterType;
} TedState; // size = 0xC8

// uvgui_rom.o's objects, as far as this module uses them
typedef struct GuiField {
    /* 0x00 */ char name[30];
    /* 0x1E */ s16 inUse;
    /* 0x20 */ s16 flags;
    /* 0x24 */ f32 shown;
    /* 0x28 */ f32 value;
    /* 0x2C */ void *ptr;
    /* 0x30 */ f32 min;
    /* 0x34 */ f32 max;
    /* 0x38 */ s16 x0;
    /* 0x3A */ s16 x1;
    /* 0x3C */ s16 y0;
    /* 0x3E */ s16 y1;
    /* 0x40 */ void (*callback)();
    /* 0x44 */ char **labels;
} GuiField; // size = 0x48

typedef struct GuiItem {
    /* 0x00 */ char name[12];
    /* 0x0C */ s16 inUse;
    /* 0x0E */ s16 x0;
    /* 0x10 */ s16 x1;
    /* 0x12 */ s16 y0;
    /* 0x14 */ s16 y1;
    /* 0x16 */ s16 width;
    /* 0x18 */ s16 height;
    /* 0x1C */ void (*onHover)(struct GuiItem *);
    /* 0x20 */ void (*onPress1)(struct GuiItem *);
    /* 0x24 */ void (*onPress2)(struct GuiItem *);
    /* 0x28 */ GuiField *field;
    /* 0x2C */ void *slider;
    /* 0x30 */ void *conn;
} GuiItem; // size = 0x34

typedef struct GuiMenu {
    /* 0x000 */ char name[30];
    /* 0x01E */ s16 inUse;
    /* 0x020 */ s16 x0;
    /* 0x022 */ s16 x1;
    /* 0x024 */ s16 y0;
    /* 0x026 */ s16 y1;
    /* 0x028 */ GuiItem *items[80];
    /* 0x168 */ s16 count;
    /* 0x16A */ s16 sel;
} GuiMenu;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} TedInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x80];
    /* 0x80 */ f32 unk80; // frame time
    /* 0x84 */ u8 pad84[0x86 - 0x84];
    /* 0x86 */ s16 unk86; // paused
    /* 0x88 */ u8 pad88[0xE8 - 0x88];
    /* 0xE8 */ f32 unkE8;
} GameState;

// the host file interface handed out by misc.o slot 0xF0 (development builds)
typedef struct {
    void *unk00;
    s32 (*write)(s32 fd, void *buf, s32 size);
    s32 (*read)(s32 fd, void *buf, s32 size);
    s32 (*open)(char *name, s32 flags, s32 mode);
    void (*close)(s32 fd);
} HostIO;

// the scene's current level (scene.o slot 0x2C's object), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ char name[4];
    /* 0x08 */ s8 unk8;
} SceneLevel;

// interface table of pause.o (paus)
typedef struct {
    void *unk00[0x8 / 4];
    void (*update)(void);
    void (*draw)(void);
} PausInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*stick)(s32 port, s32 axis);
    s32 (*held)(s32 port, s32 button);
    u16 (*buttons)(s32 port);
} ContInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*setModel)(s32 obj, s32 model);
    void *unk18;
    void (*props)(s32 obj, ...);
    void (*getProps)(s32 obj, s32 prop, ...);
    void (*setMatrix)(s32 obj, s32, Mtx4F *m);
    void (*getMatrix)(s32 obj, s32, Mtx4F *m);
    void *unk2C[(0x3C - 0x2C) / 4];
    s32 (*alloc)(void);
    void (*free)(s32 obj);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*setIdentity)(Mtx4F *m);
    void *unk20;
    void (*unk24)(Mtx4F *m);
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
} FmtxInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    void *unk10[(0x24 - 0x10) / 4];
    void (*print)(s32 x, s32 y, char *str);
    void (*genDlist)(void);
} FontInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    void (*normal)(Vec3F *vd, Vec3F *va);
    void *unk0C[(0x1C - 0xC) / 4];
    void (*copy)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x84 - 0x40) / 4];
    s32 (*height)(void);
    s32 (*width)(void);
} GmgrInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(f32 r, f32 g, f32 b, f32 a);
} GeomInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(s32 flags);
    void (*unk10)(s32 flags);
    void (*unk14)(s32 tex);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*rect)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*addBar)(s32 screen, void *bar);
    void *unk0C[(0x40 - 0xC) / 4];
    s32 (*newItem)(void);
    GuiItem *(*getItem)(s16 id);
    void (*itemSetName)(GuiItem *item, char *name);
    void *unk4C[(0x5C - 0x4C) / 4];
    void (*itemSetCallback)(GuiItem *item, s16 kind, void (*callback)(GuiItem *));
    void (*itemSetField)(GuiItem *item, GuiField *field);
    void *unk64[(0x70 - 0x64) / 4];
    s32 (*newBar)(void);
    void *(*getBar)(s16 id);
    void (*barSetName)(void *bar, char *name);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*barAddMenu)(void *bar, GuiMenu *menu);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*newMenu)(void);
    GuiMenu *(*getMenu)(s16 id);
    void (*menuSetName)(GuiMenu *menu, char *name);
    void *unkA0[(0xA8 - 0xA0) / 4];
    void (*menuAddItem)(GuiMenu *menu, GuiItem *item);
    void *unkAC[(0xB8 - 0xAC) / 4];
    s32 (*newField)(void);
    void *unkBC;
    GuiField *(*getField)(s16 id);
    void (*fieldSetName)(GuiField *field, char *name);
    void (*fieldSetBounds)(GuiField *field, s16 x0, s16 x1, s16 y0, s16 y1);
    void *unkCC;
    void (*fieldSetCallback)(GuiField *field, void (*callback)(GuiField *));
    void (*fieldSetRange)(GuiField *field, f32 min, f32 max, f32 value, void *ptr);
    void (*fieldSetFlags)(GuiField *field, s16 flags);
} GuiInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x54 / 4];
    s32 (*unk54)(Vec3F *from, Vec3F *to, s32, s32, s32 obj, s32 terrain, void *hit);
} IsctInterface;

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

// interface table of cam.o (camm)
typedef struct {
    void *unk00;
    s32 (*unk04)(void);
    void *unk08[(0x28 - 0x8) / 4];
    void (*unk28)(s32 chan, Mtx4F *m);
    void *unk2C[(0x34 - 0x2C) / 4];
    f32 *unk34;
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x60 / 4];
    f32 (*wrap)(f32 angle);
    void *unk64[(0xF0 - 0x64) / 4];
    HostIO *(*hostOpen)(void);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneLevel *unk2C;
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 count, s32 *chans);
} ScrnInterface;

// interface table of smack.o (smak)
typedef struct {
    void *unk00[0x18 / 4];
    s32 (*model)(u8 id);
} SmakInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x8 / 4];
    void (*advance)(TrackPos *pos, f32 dist, s32);
    TrackId (*getPoint)(TrackPos *pos, Vec3F *p, Vec3F *up);
    void (*init)(TrackPos *pos);
    void *unk14[(0x44 - 0x14) / 4];
    void (*direction)(TrackPos *pos, f32 *heading, f32 *slope);
} TdtaInterface;

// a model table entry of powerup.o and letter.o
typedef struct {
    s32 model;
    s32 unk4;
    f32 r, g, b;
} ItemModel;

// interface table of powerup.o (pwup) and letter.o (lttr)
typedef struct {
    void *unk00[0x8 / 4];
    ItemModel *(*model)(s32 type);
} ItemInterface;

extern ContInterface *D_80025BE8; // uvcont_rom.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern IsctInterface *D_80025C6C; // uvisect_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern SmakInterface *D_80025CA4; // smack.o
extern TdtaInterface *D_80025CB0; // tdata.o
extern ItemInterface *D_80025CDC; // powerup.o
extern ItemInterface *D_80025CE0; // letter.o
extern GameState D_80025CF0;

extern int sprintf(char *s, const char *fmt, ...);


static s32 D_tedt_B00000;
static HostIO *D_tedt_B00004;
static PausInterface *D_tedt_B00008;
static TedState D_tedt_B00010;
static TedLight *D_tedt_B000D8;
static s32 *D_tedt_B000DC;
static TedObject *D_tedt_B000E0;
static s32 *D_tedt_B000E4;
static TedItem *D_tedt_B000E8;
static s32 *D_tedt_B000EC;
static TedItem *D_tedt_B000F0;
static s32 *D_tedt_B000F4;
static s32 D_tedt_B000F8; // window
static GuiMenu *D_tedt_B000FC; // main menu
static GuiMenu *D_tedt_B00100; // type menu
static GuiField *D_tedt_B00104; // id field
static GuiField *D_tedt_B00108; // type field

void func_tedt_00558(void);
void func_tedt_00718(void);
void func_tedt_007B8(void);
void func_tedt_00C18(void);
void func_tedt_01004(void);
void func_tedt_01338(void);
void func_tedt_01A8C(void);
void func_tedt_01C6C(void);
void func_tedt_02320(void);
void func_tedt_02E58(void);
void func_tedt_031A0(void);
void func_tedt_034E8(void);
void func_tedt_03830(void);
void func_tedt_03874(void);
void func_tedt_038B8(GuiField *field);
void func_tedt_03A58(GuiField *field);
void func_tedt_03C20(GuiField *field);
void func_tedt_03E90(GuiItem *item);
void func_tedt_03FC0(GuiItem *item);
void func_tedt_040B4(s32 idx);
void func_tedt_043A8(s32 fd);
void func_tedt_04468(s32 fd);
void func_tedt_0465C(GuiItem *item);
void func_tedt_047DC(GuiItem *item);
void func_tedt_04B18(GuiField *field);
void func_tedt_04B5C(GuiField *field);
void func_tedt_04BA0(GuiField *field);
void func_tedt_04BE4(GuiField *field);
void func_tedt_04C28(GuiField *field);
void func_tedt_04CDC(GuiField *field);
void func_tedt_04D20(GuiField *field);
void func_tedt_04D64(GuiField *field);
void func_tedt_04DA8(s32 idx);
void func_tedt_04F58(s32 fd);
void func_tedt_05018(s32 fd);
void func_tedt_051F0(GuiItem *item);
void func_tedt_05344(GuiItem *item);
void func_tedt_0561C(GuiItem *item);
void func_tedt_057C0(GuiField *field);
void func_tedt_05804(s32 idx);
void func_tedt_0590C(s32 fd);
void func_tedt_059BC(s32 fd);
void func_tedt_05B94(GuiItem *item);
void func_tedt_05C9C(GuiItem *item);
void func_tedt_05EE8(GuiItem *item);
void func_tedt_0607C(GuiField *field);
void func_tedt_06178(s32 idx);
void func_tedt_06280(s32 fd);
void func_tedt_06330(s32 fd);
void func_tedt_06508(GuiItem *item);
void func_tedt_06610(GuiItem *item);
void func_tedt_0685C(GuiItem *item);
void func_tedt_069F0(GuiField *field);
void func_tedt_06B04(s32 obj);
void func_tedt_06BD0(GuiMenu *menu);
void func_tedt_06C38(GuiItem *item);
void func_tedt_06C9C(GuiField *field);

// a menu item that opens a numeric field
#define GUI_FIELD(menu, name, flags, min, max, value, var, cb, label)          \
    item = D_80025C64->getItem(D_80025C64->newItem());                         \
    D_80025C64->itemSetName(item, name);                                       \
    D_80025C64->menuAddItem(menu, item);                                       \
    field = D_80025C64->getField(D_80025C64->newField());                      \
    D_80025C64->fieldSetFlags(field, flags);                                   \
    D_80025C64->fieldSetRange(field, min, max, value, var);                    \
    if (cb != NULL) {                                                          \
        D_80025C64->fieldSetCallback(field, cb);                               \
    }                                                                          \
    D_80025C64->fieldSetName(field, label);                                    \
    D_80025C64->itemSetField(item, field)

// a menu item that calls a function
#define GUI_BUTTON(menu, name, cb)                                             \
    item = D_80025C64->getItem(D_80025C64->newItem());                         \
    D_80025C64->itemSetName(item, name);                                       \
    D_80025C64->menuAddItem(menu, item);                                       \
    if (cb != NULL) {                                                          \
        D_80025C64->itemSetCallback(item, 3, cb);                              \
    }

void func_tedt_00000(TedInterface *iface) {
    s32 i;
    s32 id;
    TedLight *l;
    TedObject *o;
    TedItem *p;

    uvFtSetCurrent(iface);
    iface->unload = func_tedt_00558;
    iface->update = func_tedt_00718;
    iface->draw = func_tedt_01004;
    D_80025CDC = uvModuleGet('pwup');
    D_80025CE0 = uvModuleGet('lttr');
    D_80025BFC->setIdentity(&D_tedt_B00010.mtx);
    D_tedt_B00010.pos.z = 100.0f;
    D_tedt_B00010.dz = 0.0f;
    D_tedt_B00010.light[3] = 1.0f;
    D_tedt_B00010.dy = D_tedt_B00010.dz;
    D_tedt_B00010.type = 1;
    D_tedt_B00010.sel = -1;
    D_tedt_B00010.count = 0;
    D_tedt_B00010.numLights = 0;
    D_tedt_B00010.directional = 0;
    D_tedt_B00010.numObjects = 0;
    D_tedt_B00010.modelId = 0;
    D_tedt_B00010.numPowerups = 0;
    D_tedt_B00010.powerupType = 0;
    D_tedt_B00010.numLetters = 0;
    D_tedt_B00010.letterType = 0;
    D_tedt_B00010.camMode = 0;
    D_tedt_B00010.port = 0;
    D_tedt_B00010.pos.x = 0.0f;
    D_tedt_B00010.pos.y = 0.0f;
    D_tedt_B00010.rot[0] = 0.0f;
    D_tedt_B00010.rot[1] = 0.0f;
    D_tedt_B00010.rot[2] = 0.0f;
    D_tedt_B00010.ufoRot[0] = 0.0f;
    D_tedt_B00010.ufoRot[1] = 0.0f;
    D_tedt_B00010.ufoRot[2] = 0.0f;
    D_tedt_B00010.light[2] = D_tedt_B00010.light[3];
    D_tedt_B00010.light[1] = D_tedt_B00010.light[3];
    D_tedt_B00010.light[0] = D_tedt_B00010.light[3];
    D_tedt_B00010.dx = D_tedt_B00010.dy;
    D_tedt_B00010.chan = D_80025C7C->unk04();
    D_80025C88->setup(1, &D_tedt_B00010.chan);
    if (D_80025CB0 != NULL) {
        D_80025CB0->init(&D_tedt_B00010.ufoPos);
    }
    *D_80025C7C->unk34 = 10.0f;
    uvFtAcquire('UVMD', 0x34);
    for (i = 0; i < 4; i++) {
        id = D_80025CA4->model(i);
        if (id != -1) {
            uvFtAcquire('UVMD', id);
        }
    }
    for (i = 0; i < 13; i++) {
        uvFtAcquire('UVMD', D_80025CDC->model(i)->model);
    }
    for (i = 0; i < 6; i++) {
        uvFtAcquire('UVMD', D_80025CE0->model(i)->model);
    }
    D_tedt_B000D8 = _uvMemAllocAlign8(50 * sizeof(TedLight));
    D_tedt_B000DC = _uvMemAllocAlign8(50 * sizeof(s32));
    D_tedt_B000E0 = _uvMemAllocAlign8(100 * sizeof(TedObject));
    D_tedt_B000E4 = _uvMemAllocAlign8(100 * sizeof(s32));
    D_tedt_B000E8 = _uvMemAllocAlign8(30 * sizeof(TedItem));
    D_tedt_B000EC = _uvMemAllocAlign8(30 * sizeof(s32));
    D_tedt_B000F0 = _uvMemAllocAlign8(20 * sizeof(TedItem));
    D_tedt_B000F4 = _uvMemAllocAlign8(20 * sizeof(s32));
    for (i = 0; i < 50; i++) {
        D_tedt_B000DC[i] = -1;
        l = &D_tedt_B000D8[i];
        l->flag = 0;
        l->col.x = l->col.y = l->col.z = l->range = 1.0f;
        l->pos.x = l->pos.y = l->pos.z = 0.0f;
        l->dir.x = l->dir.y = l->dir.z = 0.0f;
    }
    for (i = 0; i < 100; i++) {
        D_tedt_B000E4[i] = -1;
        o = &D_tedt_B000E0[i];
        o->unk0 = 0;
        o->id = 0;
        o->unk2 = 0;
        o->unk4 = 0.0f;
        o->pos.x = o->pos.y = o->pos.z = 0.0f;
        o->rot.x = o->rot.y = o->rot.z = 0.0f;
        o->scale.x = o->scale.y = o->scale.z = 1.0f;
    }
    for (i = 0; i < 30; i++) {
        D_tedt_B000EC[i] = -1;
        p = &D_tedt_B000E8[i];
        p->type = 0;
        p->pos.x = p->pos.y = p->pos.z = 0.0f;
    }
    for (i = 0; i < 20; i++) {
        D_tedt_B000F4[i] = -1;
        p = &D_tedt_B000F0[i];
        p->type = 0;
        p->pos.x = p->pos.y = p->pos.z = 0.0f;
    }
    D_80025C74->unk1C(func_tedt_01A8C);
    D_80025C74->unk10(0);
    D_tedt_B00008 = uvModuleGet('paus');
}

void func_tedt_00558(void) {
    s32 i;

    uvModuleRelease('pwup');
    D_80025CDC = NULL;
    uvModuleRelease('lttr');
    D_80025CE0 = NULL;
    for (i = 0; i < 50; i++) {
        if (D_tedt_B000DC[i] != -1) {
            D_80025BEC->free(D_tedt_B000DC[i]);
        }
    }
    _uvMemFree(D_tedt_B000D8);
    _uvMemFree(D_tedt_B000DC);
    for (i = 0; i < 100; i++) {
        if (D_tedt_B000E4[i] != -1) {
            D_80025BEC->free(D_tedt_B000E4[i]);
        }
    }
    _uvMemFree(D_tedt_B000E0);
    _uvMemFree(D_tedt_B000E4);
    for (i = 0; i < 30; i++) {
        if (D_tedt_B000EC[i] != -1) {
            D_80025BEC->free(D_tedt_B000EC[i]);
        }
    }
    _uvMemFree(D_tedt_B000E8);
    _uvMemFree(D_tedt_B000EC);
    for (i = 0; i < 20; i++) {
        if (D_tedt_B000F4[i] != -1) {
            D_80025BEC->free(D_tedt_B000F4[i]);
        }
    }
    _uvMemFree(D_tedt_B000F0);
    _uvMemFree(D_tedt_B000F4);
}

void func_tedt_00718(void) {
    if (D_80025CF0.unk86 != 0) {
        D_tedt_B00008->update();
        return;
    }
    switch (D_tedt_B00010.camMode) {
        case 0:
            func_tedt_007B8();
            break;
        case 1:
            func_tedt_00C18();
            break;
    }
    D_80025C7C->unk28(D_tedt_B00010.chan, &D_tedt_B00010.mtx);
}

#define SIGN(x) (((x) >= 0) ? 1 : -1)

void func_tedt_007B8(void) {
    TedState *cam = &D_tedt_B00010;
    f32 side;
    f32 fwd;
    f32 up;
    f32 speed;
    f32 dx;
    f32 dy;
    Mtx4F m;
    s32 port;

    D_80025BFC->setIdentity(&m);
    port = cam->port;
    if (D_80025BE8->held(port, 0x10) != 0) {
        func_tedt_01338();
        return;
    }
    speed = D_80025CF0.unk80 * 20.0f;
    if (D_80025BE8->held(port, 0x2000) != 0) {
        speed *= 20.0f;
    }
    if (D_80025BE8->held(port, 0x20) != 0) {
        speed *= 40.0f;
    }
    up = fwd = side = 0.0f;
    if (D_80025C74->unk24() == 0) {
        dx = D_80025BE8->stick(port, 0);
        dy = D_80025BE8->stick(port, 1);
        dx *= dx * SIGN(dx);
        dy *= dy * SIGN(dy);
        cam->rot[0] -= 2.0f * (D_80025CF0.unk80 * dx);
        cam->rot[1] -= 2.0f * (D_80025CF0.unk80 * dy);
        cam->rot[0] = D_80025C80->wrap(cam->rot[0]);
        cam->rot[1] = D_80025C80->wrap(cam->rot[1]);
    }
    D_80025BFC->rotate(&m, cam->rot[0], 'z');
    D_80025BFC->rotate(&m, cam->rot[1], 'x');
    if (D_80025C74->unk24() == 0) {
        if (D_80025BE8->held(port, 0x8000) != 0) {
            fwd = speed;
        } else if (D_80025BE8->held(port, 0x4000) != 0) {
            fwd = -speed;
        }
        if (D_80025BE8->held(port, 2) != 0) {
            side = -speed;
        } else if (D_80025BE8->held(port, 1) != 0) {
            side = speed;
        }
        if (D_80025BE8->held(port, 8) != 0) {
            up = speed;
        } else if (D_80025BE8->held(port, 4) != 0) {
            up = -speed;
        }
    }
    D_80025BFC->translate(&m, side, fwd, up);
    m.m[3][0] += cam->pos.x;
    m.m[3][1] += cam->pos.y;
    m.m[3][2] += cam->pos.z;
    D_80025C04->copy(&cam->pos, (Vec3F *)m.m[3]);
    D_80025BFC->copy(&cam->mtx, &m);
    D_80025BE8->held(cam->port, 0x200);
}

void func_tedt_00C18(void) {
    TedState *cam = &D_tedt_B00010;
    Mtx4F m;
    s32 port;
    f32 fwd;
    f32 speed;
    f32 dx;
    f32 dy;

    if (D_80025CB0 != NULL) {
        D_80025BFC->setIdentity(&m);
        port = cam->port;
        fwd = 0.0f;
        speed = 20.0f;
        if (D_80025BE8->held(port, 0x20) != 0) {
            speed *= 40.0f;
        }
        if (D_80025BE8->held(port, 0x2000) != 0) {
            speed *= 20.0f;
        }
        speed *= D_80025CF0.unk80;
        if (D_80025C74->unk24() == 0) {
            if (D_80025BE8->held(port, 0x8000) != 0) {
                fwd = speed;
            } else if (D_80025BE8->held(port, 0x4000) != 0) {
                fwd = -speed;
            }
            D_80025CB0->advance(&cam->ufoPos, fwd, 0);
            D_80025CB0->getPoint(&cam->ufoPos, &cam->pos, NULL);
            D_80025CF0.unkE8 = cam->ufoPos.dist;
            dx = D_80025BE8->stick(port, 0);
            dy = D_80025BE8->stick(port, 1);
            dx *= dx * SIGN(dx);
            dy *= dy * SIGN(dy);
            cam->ufoRot[0] -= 2.0f * (D_80025CF0.unk80 * dx);
            cam->ufoRot[1] -= 2.0f * (D_80025CF0.unk80 * dy);
            cam->ufoRot[0] = D_80025C80->wrap(cam->ufoRot[0]);
            cam->ufoRot[1] = D_80025C80->wrap(cam->ufoRot[1]);
        }
        m.m[3][0] = cam->pos.x;
        m.m[3][1] = cam->pos.y;
        m.m[3][2] = cam->pos.z + 1.0f;
        if (D_80025C74->unk24() == 0) {
            D_80025CB0->direction(&cam->ufoPos, &cam->rot[0], &cam->rot[1]);
        }
        D_80025BFC->rotate(&m, cam->ufoRot[0] + cam->rot[0], 'z');
        D_80025BFC->rotate(&m, cam->ufoRot[1] + cam->rot[1], 'x');
        D_80025BFC->copy(&cam->mtx, &m);
        D_80025BE8->held(port, 0x200);
    }
}

void func_tedt_01004(void) {
    char pos[256];
    char dir[256];
    char sel[256];

    if (D_80025CF0.unk86 != 0) {
        D_tedt_B00008->draw();
    }
    sprintf(pos, "POS: %.2f %.2f %.2f   TD: %.2f", D_tedt_B00010.pos.x, D_tedt_B00010.pos.y, D_tedt_B00010.pos.z,
            D_tedt_B00010.ufoPos.dist);
    sprintf(dir, "DIR: %.4f %.4f %.4f   H: %.3f", D_tedt_B00010.mtx.m[1][0], D_tedt_B00010.mtx.m[1][1],
            D_tedt_B00010.mtx.m[1][2], D_tedt_B00010.rot[0]);
    D_80025C44->unk50();
    D_80025C44->unkC(0x04820FFF);
    D_80025C44->unk10(0x9B7C0000);
    D_80025C34->unkC(0.0f, 0.0f, 0.0f, 0.4f);
    D_80025C44->unk14(0xFFF);
    D_80025C44->rect(20, 300, 196, 220, 0.0f, 2.0f, 0.0f, 2.0f);
    D_80025C00->set(3);
    D_80025C00->color(0x80, 0xFF, 0, 0xFF);
    D_80025C00->scale(1.0, 1.0);
    D_80025C00->print(30, 210, pos);
    D_80025C00->print(30, 197, dir);
    if (D_tedt_B00010.type == 1 && D_tedt_B00010.sel >= 0) {
        D_80025C44->rect(20, 300, 30, 42, 0.0f, 2.0f, 0.0f, 2.0f);
        sprintf(sel, "POS: %.2f %.2f %.2f   RAD: %.2f", D_tedt_B000D8[D_tedt_B00010.sel].pos.x,
                D_tedt_B000D8[D_tedt_B00010.sel].pos.y, D_tedt_B000D8[D_tedt_B00010.sel].pos.z,
                D_tedt_B000D8[D_tedt_B00010.sel].range);
        D_80025C00->print(30, 32, sel);
    }
    D_80025C44->unk54();
    D_80025C00->genDlist();
}

void func_tedt_01338(void) {
    f32 dx;
    f32 dy;
    f32 side;
    f32 fwd;
    f32 up;
    f32 speed;
    Vec3F right;
    Vec3F ahead;
    Vec3F above;
    Vec3F pos;
    Vec3F rot;
    Vec3F scale;
    s32 sel;
    u32 buttons;

    if (D_tedt_B00010.sel >= 0 && D_80025C74->unk24() == 0) {
        sel = D_tedt_B00010.sel;
        switch (D_tedt_B00010.type) {
            case 1:
                D_80025C04->copy(&pos, &D_tedt_B000D8[sel].pos);
                scale.x = scale.y = scale.z = rot.x = rot.y = rot.z = 0.0f;
                break;
            case 2:
                D_80025C04->copy(&pos, &D_tedt_B000E0[sel].pos);
                D_80025C04->copy(&rot, &D_tedt_B000E0[sel].rot);
                D_80025C04->copy(&scale, &D_tedt_B000E0[sel].scale);
                break;
            case 3:
                D_80025C04->copy(&pos, &D_tedt_B000E8[sel].pos);
                scale.x = scale.y = scale.z = rot.x = rot.y = rot.z = 0.0f;
                break;
            case 4:
                D_80025C04->copy(&pos, &D_tedt_B000F0[sel].pos);
                scale.x = scale.y = scale.z = rot.x = rot.y = rot.z = 0.0f;
                break;
            case 7:
            case 8:
            default:
                return;
        }
        dx = D_80025BE8->stick(D_tedt_B00010.port, 0);
        dy = D_80025BE8->stick(D_tedt_B00010.port, 1);
        buttons = D_80025BE8->buttons(D_tedt_B00010.port);
        right.x = D_tedt_B00010.mtx.m[0][0];
        right.y = D_tedt_B00010.mtx.m[0][1];
        right.z = D_tedt_B00010.mtx.m[0][2];
        ahead.x = D_tedt_B00010.mtx.m[1][0];
        ahead.y = D_tedt_B00010.mtx.m[1][1];
        ahead.z = D_tedt_B00010.mtx.m[1][2];
        above.x = D_tedt_B00010.mtx.m[2][0];
        above.y = D_tedt_B00010.mtx.m[2][1];
        above.z = D_tedt_B00010.mtx.m[2][2];
        D_80025C04->normal(&right, &right);
        D_80025C04->normal(&ahead, &ahead);
        D_80025C04->normal(&above, &above);
        speed = D_80025CF0.unk80 * 4.0f;
        if (buttons & 0x2000) {
            speed *= 20.0f;
        }
        up = fwd = side = 0.0f;
        if (!(buttons & 0x20)) {
            dx *= dx * SIGN(dx);
            dy *= dy * SIGN(dy);
            rot.x += speed * 0.5f * dx;
            rot.y -= speed * 0.5f * dy;
            rot.x = D_80025C80->wrap(rot.x);
            rot.y = D_80025C80->wrap(rot.y);
            if (buttons & 2) {
                side = -speed;
            }
            if (buttons & 1) {
                side = speed;
            }
            if (buttons & 0x8000) {
                fwd = -speed;
            }
            if (buttons & 0x4000) {
                fwd = speed;
            }
            if (buttons & 4) {
                up = -speed;
            }
            if (buttons & 8) {
                up = speed;
            }
            pos.x += speed * (side * right.x + fwd * ahead.x + up * above.x);
            pos.y += speed * (side * right.y + fwd * ahead.y + up * above.y);
            pos.z += speed * (side * right.z + fwd * ahead.z + up * above.z);
        } else {
            if (buttons & 2) {
                scale.x -= 0.5f * speed;
            }
            if (buttons & 1) {
                scale.x += 0.5f * speed;
            }
            if (buttons & 0x4000) {
                scale.y += 0.5f * speed;
            }
            if (buttons & 0x8000) {
                scale.y -= 0.5f * speed;
            }
            if (buttons & 4) {
                scale.z -= 0.5f * speed;
            }
            if (buttons & 8) {
                scale.z += 0.5f * speed;
            }
            if (scale.x < 0.0f) {
                scale.x = 0.0f;
            }
            if (scale.y < 0.0f) {
                scale.y = 0.0f;
            }
            if (scale.z < 0.0f) {
                scale.z = 0.0f;
            }
        }
        switch (D_tedt_B00010.type) {
            case 1:
                D_80025C04->copy(&D_tedt_B000D8[sel].pos, &pos);
                break;
            case 2:
                D_80025C04->copy(&D_tedt_B000E0[sel].pos, &pos);
                D_80025C04->copy(&D_tedt_B000E0[sel].rot, &rot);
                D_80025C04->copy(&D_tedt_B000E0[sel].scale, &scale);
                break;
            case 3:
                D_80025C04->copy(&D_tedt_B000E8[sel].pos, &pos);
                break;
            case 4:
                D_80025C04->copy(&D_tedt_B000F0[sel].pos, &pos);
                break;
        }
    }
}

void func_tedt_01A8C(void) {
    s32 parent;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    D_tedt_B000F8 = (s32)D_80025C64->getBar(D_80025C64->newBar());
    D_80025C64->barSetName((void *)D_tedt_B000F8, "Task Editor");
    D_80025C64->addBar(parent, (void *)D_tedt_B000F8);
    D_tedt_B000FC = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->barAddMenu((void *)D_tedt_B000F8, D_tedt_B000FC);
    D_tedt_B00100 = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->barAddMenu((void *)D_tedt_B000F8, D_tedt_B00100);
    func_tedt_01C6C();
    switch (D_tedt_B00010.type) {
        case 1:
            func_tedt_02320();
            break;
        case 2:
            func_tedt_02E58();
            break;
        case 3:
            func_tedt_031A0();
            break;
        case 4:
            func_tedt_034E8();
            break;
        case 7:
            func_tedt_03830();
            break;
        case 8:
            func_tedt_03874();
            break;
    }
}

void func_tedt_01C6C(void) {
    GuiField *field;
    GuiItem *item;

    D_80025C64->menuSetName(D_tedt_B000FC, " Main ");
    func_tedt_06BD0(D_tedt_B000FC);
    if (D_80025CB0 != NULL) {
        item = D_80025C64->getItem(D_80025C64->newItem());
        D_80025C64->itemSetName(item, "CamMode");
        D_80025C64->menuAddItem(D_tedt_B000FC, item);
        field = D_80025C64->getField(D_80025C64->newField());
        D_80025C64->fieldSetFlags(field, 0x12);
        D_80025C64->fieldSetRange(field, 0.0f, 1.0f, D_tedt_B00010.camMode, &D_tedt_B00010.camMode);
        if (func_tedt_038B8 != NULL) {
            D_80025C64->fieldSetCallback(field, func_tedt_038B8);
        }
        D_80025C64->fieldSetName(field, "CamMode");
        D_80025C64->itemSetField(item, field);
    } else {
        D_tedt_B00010.camMode = 0;
    }
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "type");
    D_80025C64->menuAddItem(D_tedt_B000FC, item);
    if (D_tedt_B00010.camMode == 0) {
        D_tedt_B00108 = D_80025C64->getField(D_80025C64->newField());
        D_80025C64->fieldSetFlags(D_tedt_B00108, 0x12);
        D_80025C64->fieldSetRange(D_tedt_B00108, 1.0f, 4.0f, D_tedt_B00010.type, &D_tedt_B00010.type);
        if (func_tedt_03A58 != NULL) {
            D_80025C64->fieldSetCallback(D_tedt_B00108, func_tedt_03A58);
        }
        D_80025C64->fieldSetName(D_tedt_B00108, "type");
        D_80025C64->itemSetField(item, D_tedt_B00108);
    } else {
        D_tedt_B00108 = D_80025C64->getField(D_80025C64->newField());
        D_80025C64->fieldSetFlags(D_tedt_B00108, 0x12);
        D_80025C64->fieldSetRange(D_tedt_B00108, 7.0f, 8.0f, D_tedt_B00010.type, &D_tedt_B00010.type);
        if (func_tedt_03A58 != NULL) {
            D_80025C64->fieldSetCallback(D_tedt_B00108, func_tedt_03A58);
        }
        D_80025C64->fieldSetName(D_tedt_B00108, "type");
        D_80025C64->itemSetField(item, D_tedt_B00108);
    }
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, " ID ");
    D_80025C64->menuAddItem(D_tedt_B000FC, item);
    D_tedt_B00104 = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(D_tedt_B00104, 0x12);
    D_80025C64->fieldSetRange(D_tedt_B00104, -1.0f, D_tedt_B00010.count - 1.0f, D_tedt_B00010.sel,
                              &D_tedt_B00010.sel);
    if (func_tedt_03C20 != NULL) {
        D_80025C64->fieldSetCallback(D_tedt_B00104, func_tedt_03C20);
    }
    D_80025C64->fieldSetName(D_tedt_B00104, " ID ");
    D_80025C64->itemSetField(item, D_tedt_B00104);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "load");
    D_80025C64->menuAddItem(D_tedt_B000FC, item);
    if (func_tedt_03E90 != NULL) {
        D_80025C64->itemSetCallback(item, 3, func_tedt_03E90);
    }
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "save");
    D_80025C64->menuAddItem(D_tedt_B000FC, item);
    if (func_tedt_03FC0 != NULL) {
        D_80025C64->itemSetCallback(item, 3, func_tedt_03FC0);
    }
}

void func_tedt_02320(void) {
    GuiField *field;
    GuiItem *item;

    func_tedt_06BD0(D_tedt_B00100);
    if (D_tedt_B00010.camMode != 1) {
        D_80025C64->menuSetName(D_tedt_B00100, "LLight");
        GUI_BUTTON(D_tedt_B00100, "new", func_tedt_0465C)
        GUI_BUTTON(D_tedt_B00100, "delete", func_tedt_047DC)
        GUI_FIELD(D_tedt_B00100, "red", 0x11, 0.0f, 1.0f, D_tedt_B00010.light[0], &D_tedt_B00010.light[0], func_tedt_04B18, "red");
        GUI_FIELD(D_tedt_B00100, "green", 0x11, 0.0f, 1.0f, D_tedt_B00010.light[1], &D_tedt_B00010.light[1], func_tedt_04B5C,
                  "green");
        GUI_FIELD(D_tedt_B00100, "blue", 0x11, 0.0f, 1.0f, D_tedt_B00010.light[2], &D_tedt_B00010.light[2], func_tedt_04BA0,
                  "blue");
        GUI_FIELD(D_tedt_B00100, "rad", 0x11, 0.0f, 500.0f, D_tedt_B00010.light[3], &D_tedt_B00010.light[3], func_tedt_04BE4,
                  "rad");
        GUI_FIELD(D_tedt_B00100, "direct", 0x12, 0.0f, 1.0f, D_tedt_B00010.directional, &D_tedt_B00010.directional,
                  func_tedt_04C28, "directional");
        GUI_FIELD(D_tedt_B00100, "dx", 0x11, -1.0f, 1.0f, D_tedt_B00010.dx, &D_tedt_B00010.dx, func_tedt_04CDC, "dx");
        GUI_FIELD(D_tedt_B00100, "dy", 0x11, -1.0f, 1.0f, D_tedt_B00010.dy, &D_tedt_B00010.dy, func_tedt_04D20, "dy");
        GUI_FIELD(D_tedt_B00100, "dz", 0x11, -1.0f, 1.0f, D_tedt_B00010.dz, &D_tedt_B00010.dz, func_tedt_04D64, "dz");
    }
}

void func_tedt_02E58(void) {
    GuiField *field;
    GuiItem *item;

    D_80025C64->menuSetName(D_tedt_B00100, "Smack");
    func_tedt_06BD0(D_tedt_B00100);
    GUI_BUTTON(D_tedt_B00100, "new", func_tedt_051F0)
    GUI_BUTTON(D_tedt_B00100, "delete", func_tedt_05344)
    GUI_BUTTON(D_tedt_B00100, "plant", func_tedt_0561C)
    GUI_FIELD(D_tedt_B00100, "model id", 0x12, 0.0f, 3.0f, D_tedt_B00010.modelId, &D_tedt_B00010.modelId,
              func_tedt_057C0, "model id");
}

void func_tedt_031A0(void) {
    GuiField *field;
    GuiItem *item;

    D_80025C64->menuSetName(D_tedt_B00100, "PowerUp");
    func_tedt_06BD0(D_tedt_B00100);
    GUI_BUTTON(D_tedt_B00100, "new", func_tedt_05B94)
    GUI_BUTTON(D_tedt_B00100, "delete", func_tedt_05C9C)
    GUI_BUTTON(D_tedt_B00100, "plant", func_tedt_05EE8)
    GUI_FIELD(D_tedt_B00100, "type", 0x12, 0.0f, 12.0f, D_tedt_B00010.powerupType, &D_tedt_B00010.powerupType,
              func_tedt_0607C, "type");
}

void func_tedt_034E8(void) {
    GuiField *field;
    GuiItem *item;

    D_80025C64->menuSetName(D_tedt_B00100, "Letter");
    func_tedt_06BD0(D_tedt_B00100);
    GUI_BUTTON(D_tedt_B00100, "new", func_tedt_06508)
    GUI_BUTTON(D_tedt_B00100, "delete", func_tedt_06610)
    GUI_BUTTON(D_tedt_B00100, "plant", func_tedt_0685C)
    GUI_FIELD(D_tedt_B00100, "type", 0x12, 0.0f, 5.0f, D_tedt_B00010.letterType, &D_tedt_B00010.letterType,
              func_tedt_069F0, "type");
}

void func_tedt_03830(void) {
    D_80025C64->menuSetName(D_tedt_B00100, "EnvPln");
    func_tedt_06BD0(D_tedt_B00100);
}

void func_tedt_03874(void) {
    D_80025C64->menuSetName(D_tedt_B00100, "ChkPt");
    func_tedt_06BD0(D_tedt_B00100);
}

void func_tedt_038B8(GuiField *field) {
    char name[32];

    if (D_80025CB0 == NULL) {
        field->shown = 0.0f;
        D_tedt_B00010.camMode = 0;
    }
    switch (D_tedt_B00010.camMode) {
        case 0:
            sprintf(name, "UFO");
            D_tedt_B00010.type = 1;
            D_80025C64->fieldSetRange(D_tedt_B00108, 1.0f, 4.0f, D_tedt_B00010.type, &D_tedt_B00010.type);
            break;
        case 1:
            D_80025CB0->init(&D_tedt_B00010.ufoPos);
            D_80025CB0->getPoint(&D_tedt_B00010.ufoPos, &D_tedt_B00010.pos, NULL);
            D_80025CB0->direction(&D_tedt_B00010.ufoPos, &D_tedt_B00010.rot[0], &D_tedt_B00010.rot[1]);
            sprintf(name, "TRACK DIST");
            D_tedt_B00010.type = 7;
            D_80025C64->fieldSetRange(D_tedt_B00108, 7.0f, 8.0f, D_tedt_B00010.type, &D_tedt_B00010.type);
            break;
    }
    func_tedt_03A58(D_tedt_B00108);
    D_80025C64->fieldSetName(field, name);
}

void func_tedt_03A58(GuiField *field) {
    char name[32];

    D_tedt_B00010.light[3] = 1.0f;
    D_tedt_B00010.dz = 0.0f;
    D_tedt_B00010.dy = D_tedt_B00010.dz;
    D_tedt_B00010.directional = 0;
    D_tedt_B00010.modelId = 0;
    D_tedt_B00010.powerupType = 0;
    D_tedt_B00010.letterType = 0;
    D_tedt_B00010.sel = -1;
    D_tedt_B00010.light[2] = D_tedt_B00010.light[3];
    D_tedt_B00010.light[1] = D_tedt_B00010.light[3];
    D_tedt_B00010.light[0] = D_tedt_B00010.light[3];
    D_tedt_B00010.dx = D_tedt_B00010.dy;
    switch (D_tedt_B00010.type) {
        case 1:
            D_tedt_B00010.count = D_tedt_B00010.numLights;
            sprintf(name, "local light");
            break;
        case 2:
            D_tedt_B00010.count = D_tedt_B00010.numObjects;
            sprintf(name, "smackable");
            break;
        case 3:
            D_tedt_B00010.count = D_tedt_B00010.numPowerups;
            sprintf(name, "power up");
            break;
        case 4:
            D_tedt_B00010.count = D_tedt_B00010.numLetters;
            sprintf(name, "letter");
            break;
        case 7:
            D_tedt_B00010.count = 0;
            sprintf(name, "Env Plane");
            break;
        case 8:
            D_tedt_B00010.count = 0;
            sprintf(name, "Check Pt");
            break;
        default:
            return;
    }
    D_80025C64->fieldSetRange(D_tedt_B00104, -1.0f, D_tedt_B00010.count - 1, D_tedt_B00010.sel, &D_tedt_B00010.sel);
    func_tedt_03C20(D_tedt_B00104);
    D_80025C64->fieldSetName(field, name);
}

void func_tedt_03C20(GuiField *field) {
    switch (D_tedt_B00010.type) {
        case 1:
            if (D_tedt_B00010.sel < 0) {
                D_tedt_B00010.directional = 0;
                D_tedt_B00010.light[3] = 1.0f;
                D_tedt_B00010.dz = 0.0f;
                D_tedt_B00010.dy = D_tedt_B00010.dz;
                D_tedt_B00010.light[2] = D_tedt_B00010.light[3];
                D_tedt_B00010.light[1] = D_tedt_B00010.light[3];
                D_tedt_B00010.light[0] = D_tedt_B00010.light[3];
                D_tedt_B00010.dx = D_tedt_B00010.dy;
            } else {
                D_tedt_B00010.light[0] = D_tedt_B000D8[D_tedt_B00010.sel].col.x;
                D_tedt_B00010.light[1] = D_tedt_B000D8[D_tedt_B00010.sel].col.y;
                D_tedt_B00010.light[2] = D_tedt_B000D8[D_tedt_B00010.sel].col.z;
                D_tedt_B00010.light[3] = D_tedt_B000D8[D_tedt_B00010.sel].range;
                D_tedt_B00010.directional = D_tedt_B000D8[D_tedt_B00010.sel].flag;
                D_tedt_B00010.dx = D_tedt_B000D8[D_tedt_B00010.sel].dir.x;
                D_tedt_B00010.dy = D_tedt_B000D8[D_tedt_B00010.sel].dir.y;
                D_tedt_B00010.dz = D_tedt_B000D8[D_tedt_B00010.sel].dir.z;
                func_tedt_06B04(D_tedt_B000DC[D_tedt_B00010.sel]);
            }
            func_tedt_02320();
            break;
        case 2:
            if (D_tedt_B00010.sel < 0) {
                D_tedt_B00010.modelId = 0;
            } else {
                D_tedt_B00010.modelId = D_tedt_B000E0[D_tedt_B00010.sel].id;
                func_tedt_06B04(D_tedt_B000E4[D_tedt_B00010.sel]);
            }
            func_tedt_02E58();
            break;
        case 3:
            if (D_tedt_B00010.sel < 0) {
                D_tedt_B00010.powerupType = 0;
            } else {
                D_tedt_B00010.powerupType = D_tedt_B000E8[D_tedt_B00010.sel].type;
                func_tedt_06B04(D_tedt_B000EC[D_tedt_B00010.sel]);
            }
            func_tedt_031A0();
            break;
        case 4:
            if (D_tedt_B00010.sel < 0) {
                D_tedt_B00010.letterType = 0;
            } else {
                D_tedt_B00010.letterType = D_tedt_B000F0[D_tedt_B00010.sel].type;
                func_tedt_06B04(D_tedt_B000F4[D_tedt_B00010.sel]);
            }
            func_tedt_034E8();
            break;
        case 7:
            func_tedt_03830();
            break;
        case 8:
            func_tedt_03874();
            break;
    }
}

void func_tedt_03E90(GuiItem *item) {
    char name[128];
    u8 version;
    s32 fd;

    D_tedt_B00004 = D_80025C80->hostOpen();
    sprintf(name, "%s%4.4s.TED", "$WORKAREA/data/src/trackdata/", D_80025C84->unk2C->name);
    fd = D_tedt_B00004->open(name, 0, 0666);
    if (fd >= 0) {
        D_tedt_B00004->read(fd, &version, 1);
        if (version != 3) {
            D_tedt_B00004->close(fd);
            return;
        }
        func_tedt_04468(fd);
        func_tedt_05018(fd);
        func_tedt_059BC(fd);
        func_tedt_06330(fd);
        D_tedt_B00004->close(fd);
        func_tedt_03A58(D_tedt_B00108);
        func_tedt_01C6C();
    }
}

void func_tedt_03FC0(GuiItem *item) {
    s32 fd;
    u8 version;
    char name[128];

    D_tedt_B00004 = D_80025C80->hostOpen();
    version = 3;
    sprintf(name, "%s%4.4s.TED", "$WORKAREA/data/src/trackdata/", D_80025C84->unk2C->name);
    fd = D_tedt_B00004->open(name, 0x301, 0666);
    if (fd >= 0) {
        D_tedt_B00004->write(fd, &version, 1);
        func_tedt_043A8(fd);
        func_tedt_04F58(fd);
        func_tedt_0590C(fd);
        func_tedt_06280(fd);
        D_tedt_B00004->close(fd);
    }
}

void func_tedt_040B4(s32 idx) {
    static f32 D_tedt_D00000 = 0.0f; // light yaw
    static f32 D_tedt_D00004 = 0.0f; // light pitch
    Mtx4F m;
    TedLight *l;
    f32 sx;
    f32 sy;
    u32 buttons;

    l = &D_tedt_B000D8[idx];
    sx = D_80025BE8->stick(D_tedt_B00010.port, 0);
    sy = D_80025BE8->stick(D_tedt_B00010.port, 1);
    buttons = D_80025BE8->buttons(D_tedt_B00010.port);
    sx *= sx * SIGN(sx);
    sy *= sy * SIGN(sy);
    if (buttons & 0x10) {
        D_tedt_D00000 += 0.5f * sx;
        D_tedt_D00004 -= 0.5f * sy;
        D_tedt_D00000 = D_80025C80->wrap(D_tedt_D00000);
        D_tedt_D00004 = D_80025C80->wrap(D_tedt_D00004);
    }
    D_80025BFC->setIdentity(&m);
    D_80025BFC->rotate(&m, D_tedt_D00000, 'z');
    D_80025BFC->rotate(&m, D_tedt_D00004, 'x');
    m.m[3][0] = l->pos.x;
    m.m[3][1] = l->pos.y;
    m.m[3][2] = l->pos.z;
    if ((buttons & 0x10) && (buttons & 0x100)) {
        D_80025BFC->unk24(&m);
    }
    D_80025BFC->scale(&m, l->range, l->range, l->range);
    D_80025BEC->setMatrix(D_tedt_B000DC[idx], 0, &m);
    D_80025BEC->props(D_tedt_B000DC[idx], 7, (f64)l->range, 0);
    D_80025C08->unk3C(l->col.x, l->col.y, l->col.z, 0.5f);
}

void func_tedt_043A8(s32 fd) {
    s32 i;

    D_tedt_B00004->write(fd, &D_tedt_B00010.numLights, 1);
    for (i = 0; i < D_tedt_B00010.numLights; i++) {
        D_tedt_B00004->write(fd, &D_tedt_B000D8[i], sizeof(TedLight));
    }
}

void func_tedt_04468(s32 fd) {
    s32 i;
    s32 n;

    for (i = 0; i < 50; i++) {
        if (D_tedt_B000DC[i] != -1) {
            D_80025BEC->props(D_tedt_B000DC[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000DC[i]);
            D_tedt_B000DC[i] = -1;
        }
    }
    D_tedt_B00004->read(fd, &D_tedt_B00010.numLights, 1);
    for (i = 0, n = 0; i < D_tedt_B00010.numLights; i++) {
        D_tedt_B00004->read(fd, &D_tedt_B000D8[n], sizeof(TedLight));
        D_tedt_B000DC[n] = D_80025BEC->alloc();
        if (D_tedt_B000DC[n] != -1) {
            D_80025BEC->setModel(D_tedt_B000DC[n], 0x34);
            func_tedt_040B4(n);
            D_80025BEC->props(D_tedt_B000DC[n], 4, func_tedt_040B4, n, 0);
            n++;
        }
    }
}

void func_tedt_0465C(GuiItem *item) {
    TedLight *l;
    s32 obj;

    if (D_tedt_B00010.numLights < 50) {
        obj = D_80025BEC->alloc();
        if (obj != -1) {
            D_tedt_B00010.numLights++;
            D_tedt_B00010.count = D_tedt_B00010.numLights;
            D_tedt_B00010.sel = D_tedt_B00010.numLights - 1;
            D_tedt_B00010.dz = 0.0f;
            D_tedt_B00010.light[3] = 1.0f;
            D_tedt_B00010.dy = D_tedt_B00010.dz;
            D_tedt_B00010.directional = 0;
            D_tedt_B00010.light[2] = D_tedt_B00010.light[3];
            D_tedt_B00010.light[1] = D_tedt_B00010.light[3];
            D_tedt_B00010.light[0] = D_tedt_B00010.light[3];
            D_tedt_B00010.dx = D_tedt_B00010.dy;
            l = &D_tedt_B000D8[D_tedt_B00010.sel];
            D_tedt_B000DC[D_tedt_B00010.sel] = obj;
            l->flag = 0;
            l->dir.x = l->dir.y = l->dir.z = 0.0f;
            l->col.x = l->col.y = l->col.z = l->range = 1.0f;
            D_80025C04->copy(&l->pos, &D_tedt_B00010.pos);
            D_80025BEC->setModel(obj, 0x34);
            func_tedt_040B4(D_tedt_B00010.sel);
            D_80025BEC->props(obj, 4, func_tedt_040B4, D_tedt_B00010.sel, 0);
            func_tedt_06B04(obj);
            func_tedt_02320();
            func_tedt_01C6C();
        }
    }
}

// The frame is 8 bytes larger than four named locals give: two unused words (pad0, pad1).
// The dead store `dst = &D_tedt_B000D8[i]` before the free block decides the order of the
// strength-reduced increments at the loop bottom (the `i * 0x2C` step before the `i * 4` step;
// inferred: the optimiser now meets the `i * 0x2C` expression before the free block's `i * 4`).
void func_tedt_047DC(GuiItem *item) {
    TedLight *dst;
    TedLight *src;
    s32 i;
    s32 j;
    s32 pad0;
    s32 pad1;

    if (D_tedt_B00010.sel >= 0) {
        i = D_tedt_B00010.sel;
        j = i + 1;
        dst = &D_tedt_B000D8[i];
        if (D_tedt_B000DC[i] != -1) {
            D_80025BEC->props(D_tedt_B000DC[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000DC[i]);
            D_tedt_B000DC[i] = -1;
        }
        while (j < D_tedt_B00010.numLights) {
            dst = &D_tedt_B000D8[i];
            src = &D_tedt_B000D8[j];
            dst->col.x = src->col.x;
            dst->col.y = src->col.y;
            dst->col.z = src->col.z;
            dst->range = src->range;
            dst->flag = src->flag;
            D_tedt_B000DC[i] = D_tedt_B000DC[j];
            D_80025C04->copy(&dst->pos, &src->pos);
            D_80025C04->copy(&dst->dir, &src->dir);
            if (D_tedt_B000DC[i] != -1) {
                D_80025BEC->props(D_tedt_B000DC[i], 4, func_tedt_040B4, i, 0);
            }
            D_tedt_B000DC[j] = -1;
            i++;
            j++;
        }
        D_tedt_B00010.numLights--;
        D_tedt_B00010.count = D_tedt_B00010.numLights;
        if (D_tedt_B00010.sel >= D_tedt_B00010.numLights) {
            D_tedt_B00010.sel = D_tedt_B00010.numLights - 1;
        }
        if (D_tedt_B00010.sel < 0) {
            D_tedt_B00010.light[3] = 1.0f;
            D_tedt_B00010.dz = 0.0f;
            D_tedt_B00010.dy = D_tedt_B00010.dz;
            D_tedt_B00010.directional = 0;
            D_tedt_B00010.light[2] = D_tedt_B00010.light[3];
            D_tedt_B00010.light[1] = D_tedt_B00010.light[3];
            D_tedt_B00010.light[0] = D_tedt_B00010.light[3];
            D_tedt_B00010.dx = D_tedt_B00010.dy;
        } else {
            dst = &D_tedt_B000D8[D_tedt_B00010.sel];
            D_tedt_B00010.light[0] = dst->col.x;
            D_tedt_B00010.light[1] = dst->col.y;
            D_tedt_B00010.light[2] = dst->col.z;
            D_tedt_B00010.light[3] = dst->range;
            D_tedt_B00010.directional = dst->flag;
            D_tedt_B00010.dx = dst->dir.x;
            D_tedt_B00010.dy = dst->dir.y;
            D_tedt_B00010.dz = dst->dir.z;
            func_tedt_06B04(D_tedt_B000DC[D_tedt_B00010.sel]);
        }
        func_tedt_02320();
        func_tedt_01C6C();
    }
}

void func_tedt_04B18(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].col.x = D_tedt_B00010.light[0];
    }
}

void func_tedt_04B5C(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].col.y = D_tedt_B00010.light[1];
    }
}

void func_tedt_04BA0(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].col.z = D_tedt_B00010.light[2];
    }
}

void func_tedt_04BE4(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].range = D_tedt_B00010.light[3];
    }
}

void func_tedt_04C28(GuiField *field) {
    char name[32];

    switch (D_tedt_B00010.directional) {
        case 0:
            sprintf(name, "nondirectional");
            break;
        case 1:
            sprintf(name, "directional");
            break;
    }
    D_80025C64->fieldSetName(field, name);
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].flag = D_tedt_B00010.directional;
    }
}

void func_tedt_04CDC(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].dir.x = D_tedt_B00010.dx;
    }
}

void func_tedt_04D20(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].dir.y = D_tedt_B00010.dy;
    }
}

void func_tedt_04D64(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000D8[D_tedt_B00010.sel].dir.z = D_tedt_B00010.dz;
    }
}

void func_tedt_04DA8(s32 idx) {
    Mtx4F m;
    f32 max;
    TedObject *o;

    o = &D_tedt_B000E0[idx];
    D_80025BFC->setIdentity(&m);
    D_80025BFC->rotate(&m, o->rot.x, 'z');
    D_80025BFC->rotate(&m, o->rot.y, 'x');
    m.m[3][0] = o->pos.x;
    m.m[3][1] = o->pos.y;
    m.m[3][2] = o->pos.z;
    D_80025BFC->scale(&m, o->scale.x, o->scale.y, o->scale.z);
    max = o->scale.x;
    if (max < o->scale.y) {
        max = o->scale.y;
    }
    if (max < o->scale.z) {
        max = o->scale.z;
    }
    D_80025BEC->setModel(D_tedt_B000E4[idx], D_80025CA4->model(o->id));
    D_80025BEC->setMatrix(D_tedt_B000E4[idx], 0, &m);
    D_80025BEC->props(D_tedt_B000E4[idx], 1, (f64)max, 0);
}

void func_tedt_04F58(s32 fd) {
    s32 i;

    D_tedt_B00004->write(fd, &D_tedt_B00010.numObjects, 1);
    for (i = 0; i < D_tedt_B00010.numObjects; i++) {
        D_tedt_B00004->write(fd, &D_tedt_B000E0[i], sizeof(TedObject));
    }
}

void func_tedt_05018(s32 fd) {
    s32 i;
    s32 n;

    for (i = 0; i < 100; i++) {
        if (D_tedt_B000E4[i] != -1) {
            D_80025BEC->props(D_tedt_B000E4[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000E4[i]);
            D_tedt_B000E4[i] = -1;
        }
    }
    D_tedt_B00004->read(fd, &D_tedt_B00010.numObjects, 1);
    for (i = 0, n = 0; i < D_tedt_B00010.numObjects; i++) {
        D_tedt_B00004->read(fd, &D_tedt_B000E0[n], sizeof(TedObject));
        D_tedt_B000E4[n] = D_80025BEC->alloc();
        if (D_tedt_B000E4[n] != -1) {
            func_tedt_04DA8(n);
            D_80025BEC->props(D_tedt_B000E4[n], 4, func_tedt_04DA8, n, 0);
            n++;
        }
    }
}

void func_tedt_051F0(GuiItem *item) {
    TedObject *o;
    s32 obj;

    if (D_tedt_B00010.numObjects < 100) {
        obj = D_80025BEC->alloc();
        if (obj != -1) {
            D_tedt_B00010.modelId = 0;
            D_tedt_B00010.numObjects++;
            D_tedt_B00010.count = D_tedt_B00010.numObjects;
            D_tedt_B00010.sel = D_tedt_B00010.numObjects - 1;
            o = &D_tedt_B000E0[D_tedt_B00010.sel];
            D_tedt_B000E4[D_tedt_B00010.sel] = obj;
            o->unk0 = 0;
            o->id = 0;
            o->unk2 = 0;
            o->unk4 = 0.0f;
            D_80025C04->copy(&o->pos, &D_tedt_B00010.pos);
            o->rot.x = o->rot.y = o->rot.z = 0.0f;
            o->scale.x = o->scale.y = o->scale.z = 1.0f;
            func_tedt_04DA8(D_tedt_B00010.sel);
            D_80025BEC->props(obj, 4, func_tedt_04DA8, D_tedt_B00010.sel, 0);
            func_tedt_06B04(obj);
            func_tedt_01C6C();
            func_tedt_02E58();
        }
    }
}

// The dead store `dst = &D_tedt_B000E0[i]` before the free block orders the strength-reduced
// increments at the loop bottom, as in func_tedt_047DC.
void func_tedt_05344(GuiItem *item) {
    TedObject *dst;
    TedObject *src;
    s32 i;
    s32 j;

    if (D_tedt_B00010.sel >= 0) {
        i = D_tedt_B00010.sel;
        j = i + 1;
        dst = &D_tedt_B000E0[i];
        if (D_tedt_B000E4[i] != -1) {
            D_80025BEC->props(D_tedt_B000E4[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000E4[i]);
            D_tedt_B000E4[i] = -1;
        }
        while (j < D_tedt_B00010.numObjects) {
            dst = &D_tedt_B000E0[i];
            src = &D_tedt_B000E0[j];
            D_tedt_B000E4[i] = D_tedt_B000E4[j];
            dst->unk0 = src->unk0;
            dst->id = src->id;
            dst->unk2 = src->unk2;
            dst->unk4 = src->unk4;
            D_80025C04->copy(&dst->rot, &src->rot);
            D_80025C04->copy(&dst->scale, &src->scale);
            D_80025C04->copy(&dst->pos, &src->pos);
            if (D_tedt_B000E4[i] != -1) {
                D_80025BEC->props(D_tedt_B000E4[i], 4, func_tedt_04DA8, i, 0);
            }
            D_tedt_B000E4[j] = -1;
            i++;
            j++;
        }
        D_tedt_B00010.numObjects--;
        D_tedt_B00010.count = D_tedt_B00010.numObjects;
        if (D_tedt_B00010.sel >= D_tedt_B00010.numObjects) {
            D_tedt_B00010.sel = D_tedt_B00010.numObjects - 1;
        }
        if (D_tedt_B00010.sel < 0) {
            D_tedt_B00010.modelId = 0;
        } else {
            dst = &D_tedt_B000E0[D_tedt_B00010.sel];
            D_tedt_B00010.modelId = dst->id;
            func_tedt_06B04(D_tedt_B000E4[D_tedt_B00010.sel]);
        }
        func_tedt_01C6C();
        func_tedt_02E58();
    }
}

void func_tedt_0561C(GuiItem *item) {
    struct {
        u8 pad0[0x1C];
        f32 z;
        u8 pad20[0x5C - 0x20];
    } hit;
    TedObject *o;
    Vec3F from;
    Vec3F to;
    Mtx4F m;

    if (D_tedt_B00010.sel >= 0) {
        o = &D_tedt_B000E0[D_tedt_B00010.sel];
        if (D_tedt_B000E4[D_tedt_B00010.sel] >= 0) {
            D_80025C04->copy(&from, &o->pos);
            D_80025C04->copy(&to, &o->pos);
            to.z -= 100.0f;
            if (D_80025C6C->unk54(&from, &to, 0, 0xFF, D_tedt_B000E4[D_tedt_B00010.sel], D_80025C84->unk2C->unk8,
                                  &hit) != 0) {
                o->pos.z = hit.z;
                D_80025BFC->setIdentity(&m);
                m.m[3][0] = o->pos.x;
                m.m[3][1] = o->pos.y;
                m.m[3][2] = o->pos.z;
                D_80025BEC->setMatrix(D_tedt_B000E4[D_tedt_B00010.sel], 0, &m);
                func_tedt_06B04(D_tedt_B000E4[D_tedt_B00010.sel]);
            }
        }
    }
}

void func_tedt_057C0(GuiField *field) {
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000E0[D_tedt_B00010.sel].id = D_tedt_B00010.modelId;
    }
}

void func_tedt_05804(s32 idx) {
    Mtx4F m;
    TedItem *p;
    ItemModel *model;

    p = &D_tedt_B000E8[idx];
    D_80025BFC->setIdentity(&m);
    m.m[3][0] = p->pos.x;
    m.m[3][1] = p->pos.y;
    m.m[3][2] = p->pos.z;
    model = D_80025CDC->model(p->type);
    D_80025BEC->setModel(D_tedt_B000EC[idx], model->model);
    D_80025BEC->setMatrix(D_tedt_B000EC[idx], 0, &m);
    D_80025C08->unk3C(model->r, model->g, model->b, 1.0f);
}

void func_tedt_0590C(s32 fd) {
    s32 i;

    D_tedt_B00004->write(fd, &D_tedt_B00010.numPowerups, 1);
    for (i = 0; i < D_tedt_B00010.numPowerups; i++) {
        D_tedt_B00004->write(fd, &D_tedt_B000E8[i], sizeof(TedItem));
    }
}

void func_tedt_059BC(s32 fd) {
    s32 i;
    s32 n;

    for (i = 0; i < 30; i++) {
        if (D_tedt_B000EC[i] != -1) {
            D_80025BEC->props(D_tedt_B000EC[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000EC[i]);
            D_tedt_B000EC[i] = -1;
        }
    }
    D_tedt_B00004->read(fd, &D_tedt_B00010.numPowerups, 1);
    for (i = 0, n = 0; i < D_tedt_B00010.numPowerups; i++) {
        D_tedt_B00004->read(fd, &D_tedt_B000E8[n], sizeof(TedItem));
        D_tedt_B000EC[n] = D_80025BEC->alloc();
        if (D_tedt_B000EC[n] != -1) {
            func_tedt_05804(n);
            D_80025BEC->props(D_tedt_B000EC[n], 4, func_tedt_05804, n, 0);
            n++;
        }
    }
}

void func_tedt_05B94(GuiItem *item) {
    TedItem *p;
    s32 obj;

    if (D_tedt_B00010.numPowerups < 30) {
        obj = D_80025BEC->alloc();
        if (obj != -1) {
            D_tedt_B00010.powerupType = 0;
            D_tedt_B00010.numPowerups++;
            D_tedt_B00010.count = D_tedt_B00010.numPowerups;
            D_tedt_B00010.sel = D_tedt_B00010.numPowerups - 1;
            p = &D_tedt_B000E8[D_tedt_B00010.sel];
            D_tedt_B000EC[D_tedt_B00010.sel] = obj;
            p->type = 0;
            D_80025C04->copy(&p->pos, &D_tedt_B00010.pos);
            func_tedt_05804(D_tedt_B00010.sel);
            D_80025BEC->props(obj, 4, func_tedt_05804, D_tedt_B00010.sel, 0);
            func_tedt_06B04(obj);
            func_tedt_01C6C();
            func_tedt_031A0();
        }
    }
}

void func_tedt_05C9C(GuiItem *item) {
    TedItem *dst;
    TedItem *src;
    s32 i;
    s32 j;

    if (D_tedt_B00010.sel >= 0) {
        i = D_tedt_B00010.sel;
        j = i + 1;
        if (D_tedt_B000EC[i] != -1) {
            D_80025BEC->props(D_tedt_B000EC[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000EC[i]);
            D_tedt_B000EC[i] = -1;
        }
        while (j < D_tedt_B00010.numPowerups) {
            dst = &D_tedt_B000E8[i];
            src = &D_tedt_B000E8[j];
            D_tedt_B000EC[i] = D_tedt_B000EC[j];
            dst->type = src->type;
            D_80025C04->copy(&dst->pos, &src->pos);
            if (D_tedt_B000EC[i] != -1) {
                D_80025BEC->props(D_tedt_B000EC[i], 4, func_tedt_05804, i, 0);
            }
            D_tedt_B000EC[j] = -1;
            i++;
            j++;
        }
        D_tedt_B00010.numPowerups--;
        D_tedt_B00010.count = D_tedt_B00010.numPowerups;
        if (D_tedt_B00010.sel >= D_tedt_B00010.numPowerups) {
            D_tedt_B00010.sel = D_tedt_B00010.numPowerups - 1;
        }
        if (D_tedt_B00010.sel < 0) {
            D_tedt_B00010.powerupType = 0;
        } else {
            dst = &D_tedt_B000E8[D_tedt_B00010.sel];
            D_tedt_B00010.powerupType = dst->type;
            func_tedt_06B04(D_tedt_B000EC[D_tedt_B00010.sel]);
        }
        func_tedt_01C6C();
        func_tedt_031A0();
    }
}

void func_tedt_05EE8(GuiItem *item) {
    struct {
        u8 pad0[0x1C];
        f32 z;
        u8 pad20[0x5C - 0x20];
    } hit;
    TedItem *p;
    Vec3F from;
    Vec3F to;
    Mtx4F m;

    if (D_tedt_B00010.sel >= 0) {
        p = &D_tedt_B000E8[D_tedt_B00010.sel];
        if (D_tedt_B000EC[D_tedt_B00010.sel] >= 0) {
            D_80025C04->copy(&from, &p->pos);
            D_80025C04->copy(&to, &p->pos);
            to.z -= 100.0f;
            if (D_80025C6C->unk54(&from, &to, 0, 0xFF, D_tedt_B000EC[D_tedt_B00010.sel], D_80025C84->unk2C->unk8,
                                  &hit) != 0) {
                p->pos.z = hit.z;
                D_80025BFC->setIdentity(&m);
                m.m[3][0] = p->pos.x;
                m.m[3][1] = p->pos.y;
                m.m[3][2] = p->pos.z;
                D_80025BEC->setMatrix(D_tedt_B000EC[D_tedt_B00010.sel], 0, &m);
                func_tedt_06B04(D_tedt_B000EC[D_tedt_B00010.sel]);
            }
        }
    }
}

void func_tedt_0607C(GuiField *field) {
    char name[32];

    switch (D_tedt_B00010.powerupType) {
        case 0:
            sprintf(name, "Mine");
            break;
        case 1:
            sprintf(name, "Missile");
            break;
        case 2:
            sprintf(name, "Pick Pocket");
            break;
        case 3:
            sprintf(name, "Spring");
            break;
        case 4:
            sprintf(name, "Nitro");
            break;
    }
    D_80025C64->fieldSetName(field, name);
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000E8[D_tedt_B00010.sel].type = D_tedt_B00010.powerupType;
    }
}

void func_tedt_06178(s32 idx) {
    Mtx4F m;
    TedItem *p;
    ItemModel *model;

    p = &D_tedt_B000F0[idx];
    D_80025BFC->setIdentity(&m);
    m.m[3][0] = p->pos.x;
    m.m[3][1] = p->pos.y;
    m.m[3][2] = p->pos.z;
    model = D_80025CE0->model(p->type);
    D_80025BEC->setModel(D_tedt_B000F4[idx], model->model);
    D_80025BEC->setMatrix(D_tedt_B000F4[idx], 0, &m);
    D_80025C08->unk3C(model->r, model->g, model->b, 1.0f);
}

void func_tedt_06280(s32 fd) {
    s32 i;

    D_tedt_B00004->write(fd, &D_tedt_B00010.numLetters, 1);
    for (i = 0; i < D_tedt_B00010.numLetters; i++) {
        D_tedt_B00004->write(fd, &D_tedt_B000F0[i], sizeof(TedItem));
    }
}

void func_tedt_06330(s32 fd) {
    s32 i;
    s32 n;

    for (i = 0; i < 20; i++) {
        if (D_tedt_B000F4[i] != -1) {
            D_80025BEC->props(D_tedt_B000F4[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000F4[i]);
            D_tedt_B000F4[i] = -1;
        }
    }
    D_tedt_B00004->read(fd, &D_tedt_B00010.numLetters, 1);
    for (i = 0, n = 0; i < D_tedt_B00010.numLetters; i++) {
        D_tedt_B00004->read(fd, &D_tedt_B000F0[n], sizeof(TedItem));
        D_tedt_B000F4[n] = D_80025BEC->alloc();
        if (D_tedt_B000F4[n] != -1) {
            func_tedt_06178(n);
            D_80025BEC->props(D_tedt_B000F4[n], 4, func_tedt_06178, n, 0);
            n++;
        }
    }
}

void func_tedt_06508(GuiItem *item) {
    TedItem *p;
    s32 obj;

    if (D_tedt_B00010.numLetters < 20) {
        obj = D_80025BEC->alloc();
        if (obj != -1) {
            D_tedt_B00010.letterType = 0;
            D_tedt_B00010.numLetters++;
            D_tedt_B00010.count = D_tedt_B00010.numLetters;
            D_tedt_B00010.sel = D_tedt_B00010.numLetters - 1;
            p = &D_tedt_B000F0[D_tedt_B00010.sel];
            D_tedt_B000F4[D_tedt_B00010.sel] = obj;
            p->type = 0;
            D_80025C04->copy(&p->pos, &D_tedt_B00010.pos);
            func_tedt_06178(D_tedt_B00010.sel);
            D_80025BEC->props(obj, 4, func_tedt_06178, D_tedt_B00010.sel, 0);
            func_tedt_06B04(obj);
            func_tedt_01C6C();
            func_tedt_034E8();
        }
    }
}

void func_tedt_06610(GuiItem *item) {
    TedItem *dst;
    TedItem *src;
    s32 i;
    s32 j;

    if (D_tedt_B00010.sel >= 0) {
        i = D_tedt_B00010.sel;
        j = i + 1;
        if (D_tedt_B000F4[i] != -1) {
            D_80025BEC->props(D_tedt_B000F4[i], 4, NULL, 0, 0);
            D_80025BEC->free(D_tedt_B000F4[i]);
            D_tedt_B000F4[i] = -1;
        }
        while (j < D_tedt_B00010.numLetters) {
            dst = &D_tedt_B000F0[i];
            src = &D_tedt_B000F0[j];
            D_tedt_B000F4[i] = D_tedt_B000F4[j];
            dst->type = src->type;
            D_80025C04->copy(&dst->pos, &src->pos);
            if (D_tedt_B000F4[i] != -1) {
                D_80025BEC->props(D_tedt_B000F4[i], 4, func_tedt_06178, i, 0);
            }
            D_tedt_B000F4[j] = -1;
            i++;
            j++;
        }
        D_tedt_B00010.numLetters--;
        D_tedt_B00010.count = D_tedt_B00010.numLetters;
        if (D_tedt_B00010.sel >= D_tedt_B00010.numLetters) {
            D_tedt_B00010.sel = D_tedt_B00010.numLetters - 1;
        }
        if (D_tedt_B00010.sel < 0) {
            D_tedt_B00010.letterType = 0;
        } else {
            dst = &D_tedt_B000F0[D_tedt_B00010.sel];
            D_tedt_B00010.letterType = dst->type;
            func_tedt_06B04(D_tedt_B000F4[D_tedt_B00010.sel]);
        }
        func_tedt_01C6C();
        func_tedt_034E8();
    }
}

void func_tedt_0685C(GuiItem *item) {
    struct {
        u8 pad0[0x1C];
        f32 z;
        u8 pad20[0x5C - 0x20];
    } hit;
    TedItem *p;
    Vec3F from;
    Vec3F to;
    Mtx4F m;

    if (D_tedt_B00010.sel >= 0) {
        p = &D_tedt_B000F0[D_tedt_B00010.sel];
        if (D_tedt_B000F4[D_tedt_B00010.sel] >= 0) {
            D_80025C04->copy(&from, &p->pos);
            D_80025C04->copy(&to, &p->pos);
            to.z -= 100.0f;
            if (D_80025C6C->unk54(&from, &to, 0, 0xFF, D_tedt_B000F4[D_tedt_B00010.sel], D_80025C84->unk2C->unk8,
                                  &hit) != 0) {
                p->pos.z = hit.z;
                D_80025BFC->setIdentity(&m);
                m.m[3][0] = p->pos.x;
                m.m[3][1] = p->pos.y;
                m.m[3][2] = p->pos.z;
                D_80025BEC->setMatrix(D_tedt_B000F4[D_tedt_B00010.sel], 0, &m);
                func_tedt_06B04(D_tedt_B000F4[D_tedt_B00010.sel]);
            }
        }
    }
}

void func_tedt_069F0(GuiField *field) {
    char name[32];

    switch (D_tedt_B00010.letterType) {
        case 0:
            sprintf(name, "Red B");
            break;
        case 1:
            sprintf(name, "Green E");
            break;
        case 2:
            sprintf(name, "Blue E");
            break;
        case 3:
            sprintf(name, "Yellow T");
            break;
        case 4:
            sprintf(name, "Purple L");
            break;
        case 5:
            sprintf(name, "Cyan E");
            break;
    }
    D_80025C64->fieldSetName(field, name);
    if (D_tedt_B00010.sel >= 0) {
        D_tedt_B000F0[D_tedt_B00010.sel].type = D_tedt_B00010.letterType;
    }
}

void func_tedt_06B04(s32 obj) {
    f32 k;
    f32 dist;
    Mtx4F m;

    if (obj >= 0) {
        D_80025BEC->getProps(obj, 7, &dist, 0);
        D_80025BEC->getMatrix(obj, 0, &m);
        k = -6.0f * dist;
        D_tedt_B00010.pos.x = m.m[3][0] + D_tedt_B00010.mtx.m[1][0] * k;
        D_tedt_B00010.pos.y = m.m[3][1] + D_tedt_B00010.mtx.m[1][1] * k;
        D_tedt_B00010.pos.z = m.m[3][2] + D_tedt_B00010.mtx.m[1][2] * k;
        D_tedt_B00010.mtx.m[3][0] = D_tedt_B00010.pos.x;
        D_tedt_B00010.mtx.m[3][1] = D_tedt_B00010.pos.y;
        D_tedt_B00010.mtx.m[3][2] = D_tedt_B00010.pos.z;
    }
}

void func_tedt_06BD0(GuiMenu *menu) {
    s32 i;

    if (menu != NULL) {
        for (i = 0; i < 80; i++) {
            func_tedt_06C38(menu->items[i]);
            menu->items[i] = NULL;
        }
        menu->count = 0;
        menu->sel = -1;
    }
}

void func_tedt_06C38(GuiItem *item) {
    if (item != NULL) {
        func_tedt_06C9C(item->field);
        item->inUse = 0;
        item->x0 = 0;
        item->x1 = 65;
        item->y0 = 0;
        item->y1 = 12;
        item->onHover = NULL;
        item->onPress1 = NULL;
        item->onPress2 = NULL;
        item->field = NULL;
        item->slider = NULL;
        item->conn = NULL;
    }
}

void func_tedt_06C9C(GuiField *field) {
    if (field != NULL) {
        field->inUse = 0;
        field->flags = 0x11;
        field->ptr = NULL;
        field->labels = NULL;
        field->min = 1.0f;
        field->shown = field->value = 0.0f;
        field->max = -1.0f;
        D_80025C64->fieldSetBounds(field, (D_80025C08->width() - 180) / 2, (D_80025C08->width() + 180) / 2,
                                   (D_80025C08->height() - 40) / 2, (D_80025C08->height() + 40) / 2);
        field->callback = NULL;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TedInterface *);
} D_tedt_D00008 = { 0xC, 0, func_tedt_00000 };

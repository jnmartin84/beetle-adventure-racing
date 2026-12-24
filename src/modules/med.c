// med.o: the scene editor (medt): a model shown from an orbiting or free camera, with a GUI
// window to pick the model, texture, environment, terrain, texture animation and car, and to
// edit colours, fog, the far plane and a texture's colour-combiner and colour commands
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// the viewing camera: an orbit around `target` or a free camera
typedef struct {
    /* 0x00 */ s32 chan;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ Mtx4F mtx;
    /* 0x48 */ f32 yaw;
    /* 0x4C */ f32 pitch;
    /* 0x50 */ f32 dist;
    /* 0x54 */ Vec3F target;
    /* 0x60 */ Vec3F offset;
} MedCamera; // size = 0x6C

// the car shown in car mode, fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x248];
    /* 0x248 */ s32 lightCh;
} CarObj;

// the editor state block
typedef struct {
    /* 0x0000 */ s32 unk0[2];
    /* 0x0008 */ s32 ids[8]; // display objects showing the model
    /* 0x0028 */ s32 camMode; // 0: orbit, 1: free
    /* 0x002C */ s32 unk2C;
    /* 0x0030 */ MedCamera cam;
    /* 0x009C */ u8 pad9C[0x684 - 0x9C];
    /* 0x0684 */ Mtx4F carMtx;
    /* 0x06C4 */ u8 pad6C4[0x70C - 0x6C4];
    /* 0x070C */ f32 carRot[3];
    /* 0x0718 */ u8 pad718[0x730 - 0x718];
    /* 0x0730 */ f32 unk730;
    /* 0x0734 */ u8 pad734[0x760 - 0x734];
    /* 0x0760 */ f32 unk760;
    /* 0x0764 */ u8 pad764[0xA20 - 0x764];
    /* 0x0A20 */ f32 unkA20[6];
    /* 0x0A38 */ f32 unkA38[0x8F8 / 4];
    /* 0x1330 */ CarObj *car;
} MedState; // size = 0x1334

// a texture coordinate scroll of uvtexture_rom.o
typedef struct {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ f32 velx;
    /* 0x0C */ f32 vely;
    /* 0x10 */ f32 posx;
    /* 0x14 */ f32 posy;
} TexScroll;

// a texture of uvtexture_rom.o, fields used here
typedef struct {
    /* 0x00 */ Gfx *dl;
    /* 0x04 */ TexScroll *scroll[2];
    /* 0x0C */ u32 image;
    /* 0x10 */ u8 pad10[0x23 - 0x10];
    /* 0x23 */ u8 aclamp;
} TexObj;

// the texture being edited and the commands of its display list
typedef struct {
    /* 0x00 */ TexObj *tex;
    /* 0x04 */ f32 timer;
    /* 0x08 */ s32 texId;
    /* 0x0C */ f32 unkC[2];
    /* 0x14 */ f32 unk14[2];
    /* 0x1C */ f32 unk1C[2];
    /* 0x24 */ f32 unk24[2];
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ u32 unk30;
    /* 0x34 */ Gfx *unk34;
    /* 0x38 */ Gfx *combineCmd;
    /* 0x3C */ Gfx *primCmd;
    /* 0x40 */ Gfx *envCmd;
    /* 0x44 */ s32 unk44;
} TexEdit; // size = 0x48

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

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x80];
    /* 0x80 */ f32 unk80; // frame time
    /* 0x84 */ u8 pad84[0x86 - 0x84];
    /* 0x86 */ s16 unk86; // paused
    /* 0x88 */ u8 pad88[0x90 - 0x88];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ u8 pad94[0xE0 - 0x94];
    /* 0xE0 */ s32 unkE0; // car mode
} GameState;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} MedInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*stick)(s32 port, s32 axis);
    s32 (*held)(s32 port, s32 button);
} ContInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*setModel)(s32 obj, s32 model);
    void *unk18[(0x24 - 0x18) / 4];
    void (*setMatrix)(s32 obj, s32, Mtx4F *m);
    void *unk28[(0x3C - 0x28) / 4];
    s32 (*alloc)(void);
    void (*free)(s32 obj);
    void *unk44[(0x5C - 0x44) / 4];
    void (*setColors)(s32 obj, u32 ambient, u32 diffuse, u32 emissive);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*setIdentity)(Mtx4F *m);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void (*translate)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk30[(0x4C - 0x30) / 4];
    void (*mul)(Mtx4F *dst, Mtx4F *a, Mtx4F *b);
} FmtxInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*)(void));
    void *unk20;
    s32 (*unk24)(void);
    s32 *unk28;
} GguiInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00;
    s32 (*alloc)(void);
    void (*free)(s32 chan);
    void *unk0C[(0x20 - 0xC) / 4];
    void (*set)(s32 chan, s32 prop, ...);
    void *unk24;
    void (*setMatrix)(s32 chan, Mtx4F *m);
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x60 / 4];
    f32 (*wrap)(f32 angle);
    f32 (*clampPitch)(f32 angle);
    void *unk68[(0xD0 - 0x68) / 4];
    void (*setTexScroll)(s32 tex, char *name, f32 value);
    void *unkD4[(0x104 - 0xD4) / 4];
    GuiItem *(*addSlider)(GuiMenu *menu, char *name, s32 flags, f32 min, f32 max, void *var, GuiField **out);
} MiscInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 count, s32 *chans);
} ScrnInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
    void *unk40[(0x4C - 0x40) / 4];
    void (*fog)(s32 r, s32 g, s32 b, s32 a, s32 start, s32 end);
    void *unk50[(0x74 - 0x50) / 4];
    void (*unk74)(void);
} GmgrInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*color)(f32 r, f32 g, f32 b, f32 a);
    void (*rect)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvtseq_rom.o (TSEQ)
typedef struct {
    void *unk00;
    void (*setSeq)(s32 tseq, s32 seq);
    void (*set)(s32 tseq, s32 prop, ...);
    s32 (*alloc)(void);
    void (*free)(s32 tseq);
    s32 (*texture)(s32 tseq);
} TseqInterface;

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

// a light source of light.o
typedef struct {
    u8 pad0[0x2C];
} LightSrc;

// the scene's current level (scene.o slot 0x2C's object), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[8];
    /* 0x08 */ s8 terrain;
    /* 0x09 */ s8 env;
    /* 0x0A */ u8 padA[0x28 - 0xA];
    /* 0x28 */ LightSrc sun;
} SceneLevel;

// interface table of light.o (lght)
typedef struct {
    void *unk00[0x8 / 4];
    void (*set)(LightSrc *l, s32 ch, ...);
} LightInterface;


// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneLevel *unk2C;
} ScenInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x8 / 4];
    void (*set)(s32 env, ...);
    void (*get)(s32 env, s32 prop, ...);
    void *unk10[(0x18 - 0x10) / 4];
    void (*select)(s32 chan, s32 env);
} UenvInterface;

// interface table of uvvattr_rom.o (VATR)
typedef struct {
    void *unk00;
    void (*getColor)(s32 vattr, s32 mode, u8 *r, u8 *g, u8 *b, u8 *a);
    void (*setColor)(s32 vattr, s32 mode, s32 r, s32 g, s32 b, s32 a, s32);
    s32 (*find)(s32 max, s32 *out, ...);
} VatrInterface;

// interface table of uvtexanim_rom.o (TANM)
typedef struct {
    void *unk00;
    void (*start)(void);
    void (*stop)(void);
} TanmInterface;

// interface table of uvtexture_rom.o (TEXT)
typedef struct {
    void *unk00[0x20 / 4];
    u32 (*unk20)(void);
} TextInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00;
    void (*set)(s32 font);
    void (*scale)(f64 sx, f64 sy);
    void (*color)(s32 r, s32 g, s32 b, s32 a);
    void *unk10[(0x1C - 0x10) / 4];
    s32 (*height)(void);
    void *unk20;
    void (*print)(s32 x, s32 y, char *s);
    void (*flush)(void);
} FontInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0x10 / 4];
    void (*sprintf)(char *dst, char *fmt, ...);
    void (*strcpy)(char *dst, char *src);
} StrgInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x8 / 4];
    void (*setTerrain)(s32 chan, s32 id);
    void *unk0C[(0x24 - 0xC) / 4];
    f32 *(*getBounds)(s32 id); // minimum x, y, z, then maximum x, y, z
} TerrInterface;

// interface table of dledit.o (dled)
typedef struct {
    void (*unload)(void);
    Gfx *(*findCmd)(Gfx *dl, s32 cmd);
    void (*setTexture)(Gfx *dl, u32 addr);
    char *(*inputName)(s32 arg0, s32 alpha, s32 cycle, s32 slot);
    void (*setColor)(Gfx *dl, f32 *color, s32 cmd);
    void (*setCombine)(s32 *mode, Gfx *dl);
    void (*getColor)(Gfx *dl, f32 *color);
    void (*getCombine)(s32 *mode, Gfx *dl);
    Gfx *(*findWord)(Gfx *dl, u32 w0);
} DleditInterface;

// interface table of the car module (cara)
typedef struct {
    void *unk00;
    CarObj *(*create)(s32, s32 obj, s32 chan);
    void (*update)(CarObj *car);
    void *unk0C[(0x14 - 0xC) / 4];
    void (*set)(CarObj *car, s32 prop, ...);
    void *unk18;
    void (*setBrake)(CarObj *car, s32 on);
    void *unk20;
    void (*addGui)(void *bar);
    void (*draw)(CarObj *car);
} CaraInterface;

extern ContInterface *D_80025BE8; // uvcont_rom.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScrnInterface *D_80025C88; // scrn.o
extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern TseqInterface *D_80025C3C; // uvtseq_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern ScenInterface *D_80025C84; // scene.o
extern UenvInterface *D_80025BF8; // uvenv_rom.o
extern LightInterface *D_80025C8C; // light.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern TanmInterface *D_80025C48; // uvtexanim_rom.o
extern TextInterface *D_80025C20; // uvtexture_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern StrgInterface *D_80025C18; // uvstring_rom.o

extern int sprintf(char *s, const char *fmt, ...);

void uvFtSetPalette(s32 idx);
extern GameState D_80025CF0;

static s32 D_medt_B00000[2];
static MedState D_medt_B00008;

void func_medt_000DC(void);
void func_medt_00160(void);
void func_medt_0078C(void);
void func_medt_007AC(void);
void func_medt_007B4(MedCamera *cam);
void func_medt_008C0(MedCamera *cam);
void func_medt_008F0(MedCamera *cam);
void func_medt_00D18(MedCamera *cam);
void func_medt_01174(MedCamera *cam);
void func_medt_011B4(f32 k, u32 *out);
void func_medt_0144C(s32 color);
void func_medt_014C4(void);
void func_medt_01C10(void);
void func_medt_01EF8(void);
void func_medt_021A0(void);
void func_medt_023E0(void);
void func_medt_02920(void);
void func_medt_02C7C(void);
void func_medt_06420(void);
void func_medt_063D4(GuiItem *item);
void func_medt_04FB8(GuiField *field);
void func_medt_04FE0(GuiField *field);
void func_medt_0505C(GuiField *field);
void func_medt_05128(GuiField *field);
void func_medt_05168(GuiField *field);
void func_medt_051A8(GuiItem *item);
void func_medt_052C8(GuiField *field);
void func_medt_05338(GuiField *field);
void func_medt_053B4(GuiField *field);
void func_medt_05488(GuiField *field);
void func_medt_057A8(GuiField *field);
void func_medt_059E8(GuiField *field);
void func_medt_05DC4(GuiField *field);
void func_medt_05FEC(GuiField *field);
void func_medt_06204(GuiField *field);
void func_medt_06238(GuiField *field);
void func_medt_062BC(GuiItem *item);
void func_medt_063CC(GuiItem *item);

#define SIGN(x) (((x) >= 0) ? 1 : -1)

void func_medt_00000(MedInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_medt_000DC;
    iface->update = func_medt_00160;
    iface->draw = func_medt_0078C;
    i = 0;
    while (i < 8) {
        D_medt_B00008.ids[i++] = 0xFFFF;
    }
    func_medt_007B4(&D_medt_B00008.cam);
    func_medt_01EF8();
    D_80025C88->setup(1, &D_medt_B00008.cam.chan);
    func_medt_02C7C();
    D_80025C74->unk10(1);
    D_80025C74->unk28[3] = 2;
}

void func_medt_000DC(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_medt_B00008.ids[i] != 0xFFFF) {
            D_80025BEC->free(D_medt_B00008.ids[i]);
        }
    }
    func_medt_008C0(&D_medt_B00008.cam);
}

void func_medt_00160(void) {
    static f32 D_medt_B0133C; // model yaw
    static f32 D_medt_B01340; // model pitch
    static f32 D_medt_B01344; // model roll
    static f32 D_medt_B01348; // model x
    static f32 D_medt_B0134C; // model y
    static f32 D_medt_B01350; // model z
    f32 dx;
    f32 dy;
    Mtx4F m;
    f32 speed = 1.0f;
    f32 xoff[8] = { 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 4.0f };
    f32 yoff[8] = { 0.0f, 0.0f, 8.0f, 8.0f, 16.0f, 16.0f, 24.0f, 24.0f };
    s32 i;

    if (D_80025CF0.unk86 == 0) {
        if (D_80025BE8->held(0, 0x2000) != 0) {
            speed *= 20.0f;
        }
        if (D_80025BE8->held(0, 0x20) != 0) {
            speed *= 40.0f;
        }
        speed *= D_80025CF0.unk80;
        if (D_80025BE8->held(0, 0x10) != 0) {
            dx = D_80025BE8->stick(0, 0);
            dx *= 2.0f * (dx * SIGN(dx)) * D_80025CF0.unk80;
            dy = D_80025BE8->stick(0, 1);
            dy *= 2.0f * (dy * SIGN(dy)) * D_80025CF0.unk80;
            D_medt_B0133C -= dx;
            D_medt_B01340 -= dy;
            D_medt_B0133C = D_80025C80->wrap(D_medt_B0133C);
            D_medt_B01340 = D_80025C80->wrap(D_medt_B01340);
            if (D_80025BE8->held(0, 0x4000) != 0) {
                D_medt_B0134C += speed;
            } else if (D_80025BE8->held(0, 0x8000) != 0) {
                D_medt_B0134C -= speed;
            }
            if (D_80025BE8->held(0, 2) != 0) {
                D_medt_B01348 -= speed;
            } else if (D_80025BE8->held(0, 1) != 0) {
                D_medt_B01348 += speed;
            }
            if (D_80025BE8->held(0, 8) != 0) {
                D_medt_B01350 += speed;
            } else if (D_80025BE8->held(0, 4) != 0) {
                D_medt_B01350 -= speed;
            }
            if (D_80025BE8->held(0, 0x100) != 0) {
                D_medt_B01344 += speed * 0.1f;
            } else if (D_80025BE8->held(0, 0x200) != 0) {
                D_medt_B01344 -= speed * 0.1f;
            }
            D_medt_B01344 = D_80025C80->wrap(D_medt_B01344);
        }
        for (i = 0; i < 8; i++) {
            if (D_medt_B00008.ids[i] != 0xFFFF) {
                D_80025BFC->setIdentity(&m);
                D_80025BFC->rotate(&m, D_medt_B0133C, 'z');
                D_80025BFC->rotate(&m, -D_medt_B01340, 'x');
                D_80025BFC->rotate(&m, D_medt_B01344, 'y');
                m.m[3][0] = xoff[i] + D_medt_B01348;
                m.m[3][1] = yoff[i] + D_medt_B0134C;
                m.m[3][2] = D_medt_B01350;
                if (D_80025CF0.unk90 != 0) {
                    m.m[3][2] = D_medt_B01350 + 0.35f;
                }
                D_80025BEC->setMatrix(D_medt_B00008.ids[i], 0, &m);
                if (i == 0) {
                    D_80025BFC->copy(&D_medt_B00008.carMtx, &m);
                }
            }
        }
        D_medt_B00008.carRot[0] = D_medt_B0133C;
        D_medt_B00008.carRot[1] = D_medt_B01340;
        D_medt_B00008.carRot[2] = 0.0f;
        func_medt_01174(&D_medt_B00008.cam);
    }
    func_medt_023E0();
}

static TexEdit D_medt_B01358;
static s32 D_medt_B013A0[16]; // colour-combiner inputs of the texture's display list
static f32 D_medt_B013E0[4];  // primitive colour
static f32 D_medt_B013F0[4];  // environment colour
static s32 D_medt_B01400;     // model id
static s32 D_medt_B01404;     // environment id
static s32 D_medt_B01408;
static s32 D_medt_B0140C;     // colour mode
static s32 D_medt_B01410;
static f32 D_medt_B01414; // red
static f32 D_medt_B01418; // green
static f32 D_medt_B0141C; // blue
static f32 D_medt_B01420; // alpha
static f32 D_medt_B01424;
static f32 D_medt_B01428;
static char D_medt_B01430[0x20];
static s32 D_medt_B01450;
static f32 D_medt_B01458[3]; // light direction
static GuiItem *D_medt_B01464;
static GuiItem *D_medt_B01468;
static GuiItem *D_medt_B0146C;
static GuiItem *D_medt_B01470;
static GuiItem *D_medt_B01474;
static GuiItem *D_medt_B01478[16]; // colour-combiner input items
static GuiField *D_medt_B014B8; // fog field
static GuiField *D_medt_B014BC; // far plane field
static GuiField *D_medt_B014C0; // model id field
static void *D_medt_B014C4; // the editor's menu bar
static VatrInterface *D_medt_B014C8; // uvvattr_rom.o
static CaraInterface *D_medt_B014CC; // car module
static DleditInterface *D_medt_B014D0; // dledit.o

void func_medt_0078C(void) {
    func_medt_021A0();
}

void func_medt_007AC(void) {
}

void func_medt_007B4(MedCamera *cam) {
    cam->chan = D_80025C7C->alloc();
    D_80025C7C->set(cam->chan, 9, 1.2217304f, 6, 1.0f, 7, 3000.0f, 0);
    cam->yaw = 0.0f;
    cam->pitch = 0.7853982f;
    cam->dist = 10.0f;
    cam->target.x = 0.0f;
    cam->target.y = 0.0f;
    cam->target.z = 0.0f;
    cam->offset.x = 0.0f;
    cam->offset.y = 0.0f;
    cam->offset.z = 0.0f;
    D_80025BFC->setIdentity(&cam->mtx);
    cam->mtx.m[3][1] = -10.0f;
    cam->mtx.m[3][2] = 5.0f;
    func_medt_01174(cam);
}

void func_medt_008C0(MedCamera *cam) {
    D_80025C7C->free(cam->chan);
}

void func_medt_008F0(MedCamera *cam) {
    static f32 yaw = 0.0f;
    static f32 pitch = 0.0f;
    f32 side;
    f32 fwd;
    f32 up;
    f32 dx;
    f32 dy;
    Mtx4F m;
    f32 speed;

    speed = 20.0f;
    if (D_80025BE8->held(0, 0x2000) != 0) {
        speed *= 20.0f;
    }
    if (D_80025BE8->held(0, 0x20) != 0) {
        speed *= 40.0f;
    }
    speed *= D_80025CF0.unk80;
    D_80025BFC->setIdentity(&m);
    if (D_80025BE8->held(0, 0x4000) != 0) {
        fwd = -1.0f * speed;
    } else if (D_80025BE8->held(0, 0x8000) != 0) {
        fwd = speed;
    } else {
        fwd = 0.0f;
    }
    if (D_80025BE8->held(0, 2) != 0) {
        side = -1.0f * speed;
    } else if (D_80025BE8->held(0, 1) != 0) {
        side = speed;
    } else {
        side = 0.0f;
    }
    if (D_80025BE8->held(0, 8) != 0) {
        up = speed;
    } else if (D_80025BE8->held(0, 4) != 0) {
        up = -1.0f * speed;
    } else {
        up = 0.0f;
    }
    if (D_80025BE8->held(0, 0x10) != 0) {
        up = fwd = side = 0.0f;
    } else {
        dx = D_80025BE8->stick(0, 0);
        dy = D_80025BE8->stick(0, 1);
        dx *= dx * SIGN(dx);
        dy *= dy * SIGN(dy);
        yaw -= 2.0f * (D_80025CF0.unk80 * dx);
        pitch -= 2.0f * (D_80025CF0.unk80 * dy);
    }
    D_80025BFC->rotate(&m, yaw, 'z');
    D_80025BFC->rotate(&m, pitch, 'x');
    D_80025BFC->translate(&m, side, fwd, up);
    m.m[3][0] += cam->mtx.m[3][0];
    m.m[3][1] += cam->mtx.m[3][1];
    m.m[3][2] += cam->mtx.m[3][2];
    D_80025BFC->copy(&cam->mtx, &m);
    D_80025C7C->setMatrix(cam->chan, &cam->mtx);
}

s32 D_medt_D00048[14] = { 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0 };

void func_medt_00D18(MedCamera *cam) {
    f32 v;
    Mtx4F view;
    Mtx4F pos;
    f32 dyaw;
    f32 dpitch;
    f32 dx;
    f32 dy;
    f32 speed;

    speed = 1.0f;
    if (D_80025BE8->held(0, 0x2000) != 0) {
        speed *= 20.0f;
    }
    if (D_80025BE8->held(0, 0x20) != 0) {
        speed *= 40.0f;
    }
    if (D_80025BE8->held(0, 0x10) != 0) {
        speed = 0.0f;
    }
    dx = D_80025BE8->stick(0, 0);
    dy = D_80025BE8->stick(0, 1);
    dx *= dx * SIGN(dx);
    dy *= dy * SIGN(dy);
    dyaw = 2.0f * dx;
    dpitch = 2.0f * dy;
    if (speed != 0.0f) {
        cam->yaw += dyaw * D_80025CF0.unk80;
        cam->yaw = D_80025C80->wrap(cam->yaw);
        cam->pitch += dpitch * D_80025CF0.unk80;
        cam->pitch = D_80025C80->clampPitch(cam->pitch);
    }
    D_80025BFC->setIdentity(&view);
    D_80025BFC->translate(&view, cam->target.x, cam->target.y, cam->target.z);
    D_80025BFC->rotate(&view, cam->yaw, 'z');
    D_80025BFC->rotate(&view, -cam->pitch, 'x');
    D_80025BFC->translate(&view, 0.0f, -cam->dist, 0.0f);
    D_80025BFC->setIdentity(&pos);
    D_80025BFC->translate(&pos, cam->target.x, cam->target.y, cam->target.z);
    pos.m[3][0] += cam->offset.x;
    pos.m[3][1] += cam->offset.y;
    pos.m[3][2] += cam->offset.z;
    D_80025BFC->mul(&cam->mtx, &pos, &view);
    if (D_80025BE8->held(0, 8) != 0) {
        v = 10.0f;
    } else if (D_80025BE8->held(0, 4) != 0) {
        v = -10.0f;
    } else {
        v = 0.0f;
    }
    v *= speed;
    cam->offset.z += v * D_80025CF0.unk80;
    if (D_80025BE8->held(0, 0x8000) != 0) {
        v = -10.0f;
    } else if (D_80025BE8->held(0, 0x4000) != 0) {
        v = 10.0f;
    } else {
        v = 0.0f;
    }
    v *= speed;
    cam->dist += v * D_80025CF0.unk80;
    D_80025C7C->setMatrix(cam->chan, &cam->mtx);
}

void func_medt_01174(MedCamera *cam) {
    if (D_medt_B00008.camMode == 0) {
        func_medt_00D18(cam);
    } else {
        func_medt_008F0(cam);
    }
}

void func_medt_011B4(f32 k, u32 *out) {
    u8 r;
    u8 g;
    u8 b;
    u8 a;

    r = D_medt_B01414 * 255.0f * k;
    g = D_medt_B01418 * 255.0f * k;
    b = D_medt_B0141C * 255.0f * k;
    a = D_medt_B01420 * 255.0f * k;
    *out = (r << 24) | (g << 16) | (b << 8) | a;
}

void func_medt_0144C(s32 color) {
    D_medt_B01414 = ((color >> 24) & 0xFF) / 255.0f;
    D_medt_B01418 = ((color >> 16) & 0xFF) / 255.0f;
    D_medt_B0141C = ((color >> 8) & 0xFF) / 255.0f;
    D_medt_B01420 = (color & 0xFF) / 255.0f;
}

s32 D_medt_D00080 = 1;
s32 D_medt_D00084 = 1; // dobjs shown
s32 D_medt_D00088 = 1; // dobjs wanted
f32 D_medt_D0008C = 1.0f;
f32 D_medt_D00090 = 0.3f;
f32 D_medt_D00094 = 0.0f;
f32 D_medt_D00098 = 16.0f;
f32 D_medt_D0009C = 1.0f;
f32 D_medt_D000A0 = 1.0f;
s32 D_medt_D000A4 = -1;
s32 D_medt_D000A8 = -1;
s32 D_medt_D000AC = -1;
f32 D_medt_D000B0 = 0.0f;
Gfx D_medt_D000B8[2] = {
    { { 0xFA000000, 0xFFFFFFFF } },
    { { 0xDE010000, 0x00000000 } },
};
Gfx D_medt_D000C8[2] = {
    { { 0xFB000000, 0xFFFFFFFF } },
    { { 0xDE010000, 0x00000000 } },
};
u32 D_medt_D000D8 = 0x80800000; // dobj diffuse
u32 D_medt_D000DC = 0xFFFF0000; // dobj ambient
u32 D_medt_D000E0 = 0;          // dobj emissive
f32 D_medt_D000E4 = 0.5f;

void func_medt_014C4(void) {
    s32 k;
    s32 i;
    s32 j;
    s32 vattrs[128];
    s32 count;
    s32 models[8];
    s32 model;
    s32 n;
    s32 r;
    s32 g;
    s32 b;
    s32 lo;
    s32 hi;
    s32 a;

    lo = D_medt_B01424;
    hi = D_medt_B01428;
    if (D_medt_B0140C != -1) {
        if (D_medt_B00008.car != NULL) {
            if (D_medt_B0140C == 8) {
                D_80025C8C->set(&D_80025C84->unk2C->sun, D_medt_B00008.car->lightCh, 4, D_medt_B01414, D_medt_B01418,
                                D_medt_B0141C, 0);
            }
            if (D_medt_B0140C == 9) {
                D_80025C8C->set(&D_80025C84->unk2C->sun, D_medt_B00008.car->lightCh, 2, D_medt_B01414, D_medt_B01418,
                                D_medt_B0141C, 3, 1.0f, 0);
            }
        }
        if (D_medt_B0140C >= 0 && D_medt_B01404 != -1) {
            D_80025BF8->set(D_medt_B01404, D_medt_B0140C, D_medt_B01414, D_medt_B01418, D_medt_B0141C, 0);
            return;
        }
        switch (D_medt_B0140C) {
            case -3:
                func_medt_011B4(1.0f, &D_medt_D000DC);
                if (D_medt_D000E4 > 0.0f) {
                    func_medt_011B4(D_medt_D000E4, &D_medt_D000D8);
                }
                break;
            case -4:
                func_medt_011B4(1.0f, &D_medt_D000D8);
                if (D_medt_D000E4 > 0.0f) {
                    func_medt_011B4(1 / D_medt_D000E4, &D_medt_D000DC);
                }
                break;
            case -5:
                func_medt_011B4(1.0f, &D_medt_D000E0);
                break;
        }
        if (D_medt_B0140C < -2) {
            for (k = 0; k < D_medt_D00084; k++) {
                if (D_medt_B00008.ids[k] != 0xFFFF) {
                    D_80025BEC->setColors(D_medt_B00008.ids[k], D_medt_D000DC, D_medt_D000D8, D_medt_D000E0);
                }
            }
        }
        if (D_medt_B0140C == -2) {
            D_80025BF8->get(D_medt_B01404, 0xB, &count, models, 0);
            if (count > 0) {
            i = 0;
            do {
                model = models[i];
                if (uvFtGetData('UVMD', model) == NULL) {
                    uvFtAcquire('UVMD', model);
                }
                n = D_medt_B014C8->find(0x80, vattrs, 8, model, 4, 2, hi, 4, 5, lo, 0);
                if (n != 0) {
                    r = (u8)(D_medt_B01414 * 255.0f);
                    g = (u8)(D_medt_B01418 * 255.0f);
                    b = (u8)(D_medt_B0141C * 255.0f);
                    a = (u8)(D_medt_B01420 * 255.0f);
                    if (n > 0) {
                        j = 0;
                        do {
                            D_medt_B014C8->setColor(vattrs[j], 0x1E0, r, g, b, a, 0);
                        } while (++j != n);
                    }
                }
            } while (++i < count);
            }
        }
    }
}

// `0xB + i * 0` folds to the constant but counts as a reference to `i` before its loop: the
// longer live range lowers the counter's colouring priority below the strength-reduced
// `&models[i]`, which then takes s1 and the counter s2, as in the ROM.
void func_medt_01C10(void) {
    s32 hi;
    s32 lo;
    s32 count;
    s32 models[8];
    s32 model;
    s32 vattrs[128];
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 i;

    lo = D_medt_B01424;
    hi = D_medt_B01428;
    if (D_medt_B0140C != -1 && D_medt_B01404 != -1) {
        if (D_medt_B0140C >= 0) {
            D_80025BF8->get(D_medt_B01404, D_medt_B0140C, &D_medt_B01414, &D_medt_B01418, &D_medt_B0141C, 0);
            return;
        }
        if (D_medt_B0140C < -2) {
            switch (D_medt_B0140C) {
                case -3:
                    func_medt_0144C(D_medt_D000DC);
                    break;
                case -4:
                    func_medt_0144C(D_medt_D000D8);
                    break;
                case -5:
                    func_medt_0144C(D_medt_D000E0);
                    break;
            }
            return;
        }
        D_80025BF8->get(D_medt_B01404, 0xB + i * 0, &count, models, 0);
        for (i = 0; i < count; i++) {
            model = models[i];
            if (uvFtGetData('UVMD', model) == NULL) {
                uvFtAcquire('UVMD', model);
            }
            if (D_medt_B014C8->find(0x80, vattrs, 8, model, 4, 2, hi, 4, 5, lo, 0) != 0) {
                D_medt_B014C8->getColor(vattrs[0], 0x1E0, &r, &g, &b, &a);
                D_medt_B01414 = r / 255.0f;
                D_medt_B01418 = g / 255.0f;
                D_medt_B0141C = b / 255.0f;
                D_medt_B01420 = a / 255.0f;
                return;
            }
        }
    }
}

void func_medt_01EF8(void) {
    D_medt_B01400 = -1;
    D_medt_B01358.texId = -1;
    if (D_80025CF0.unkE0 == 0) {
        D_medt_B00008.camMode = 1;
    }
    D_medt_B01410 = -1;
    D_medt_B01404 = -1;
    D_medt_B0140C = -3;
    D_medt_B01408 = -1;
    D_medt_B01430[0] = 0;
    D_medt_B01414 = D_medt_B01418 = D_medt_B0141C = D_medt_B01420 = 0.0f;
    D_medt_B01424 = -32000.0f;
    D_medt_B01428 = 32000.0f;
    D_medt_B014C8 = uvModuleGet('VATR');
    if (D_80025CF0.unkE0 != 0) {
        D_medt_B014CC = uvModuleGet('cara');
    }
    D_medt_B014D0 = uvModuleGet('dled');
    uvFtAcquire('UVFT', 3);
    uvFtAcquire('UVTX', 0x1B6);
    uvFtAcquire('UVTX', 0x1B2);
    uvFtAcquire('UVTX', 0x1D);
    uvFtAcquire('UVTX', 0x1A5);
    uvFtAcquire('UVTX', 0x1A8);
    uvFtAcquire('UVTX', 0x1A4);
    D_80025C08->unk74();
    uvFtRelease('UVTR', D_80025C84->unk2C->terrain);
    uvFtRelease('UVEN', D_80025C84->unk2C->env);
    func_medt_01C10();
    D_medt_B00008.ids[0] = D_80025BEC->alloc();
    if (D_80025CF0.unkE0 != 0) {
        D_medt_B00008.car = D_medt_B014CC->create(0, D_medt_B00008.ids[0], D_medt_B00008.cam.chan);
        D_medt_B014CC->set(D_medt_B00008.car, 2, 1, 5, 1, 6, 1, 7, 1, 9, 0, 0);
    }
    D_80025C74->unk1C(func_medt_02C7C);
}

void func_medt_021A0(void) {
    s32 tex;
    void *data;

    D_80025C34->color(1.0f - D_medt_B01414, 1.0f - D_medt_B01418, 1.0f - D_medt_B0141C, 1.0f - D_medt_B01420);
    D_80025C34->rect(8, 8, 0x34, 0x2A);
    D_80025C34->color(D_medt_B01414, D_medt_B01418, D_medt_B0141C, D_medt_B01420);
    D_80025C34->rect(10, 10, 0x32, 0x28);
    if (D_medt_D000AC != -1) {
        tex = D_80025C3C->texture(D_medt_D000AC);
        data = uvFtGetData('UVTX', tex);
        if (D_medt_D000B0 != 0.0f) {
            D_80025C3C->set(D_medt_D000AC, 4, D_medt_D000B0, 0);
        }
        if (data == NULL) {
            uvFtAcquire('UVTX', tex);
        }
        D_80025C44->unk14(tex);
        D_80025C08->unk3C(1.0f, 1.0f, 1.0f, 1.0f);
        D_80025C44->rect(0x3C, 0x7C, 0xA, 0x4A, 0.0f, 1.0f, 0.0f, 1.0f);
    }
    if (D_medt_B01358.tex != NULL) {
        func_medt_02920();
    }
    if (D_80025CF0.unkE0 != 0) {
        D_medt_B014CC->draw(D_medt_B00008.car);
    }
}

void func_medt_023E0(void) {
    s32 i;
    f32 speed;
    s32 j;
    TexScroll *scroll[2];
    TexScroll *s;

    if (D_medt_D00088 != D_medt_D00084) {
        if (D_medt_D00088 < D_medt_D00084) {
            for (i = D_medt_D00088; i < D_medt_D00084; i++) {
                D_80025BEC->setModel(D_medt_B00008.ids[i], 0xFFFF);
            }
        } else {
            for (i = D_medt_D00084; i < D_medt_D00088; i++) {
                if (D_medt_B00008.ids[i] == 0xFFFF) {
                    D_medt_B00008.ids[i] = D_80025BEC->alloc();
                }
                D_80025BEC->setModel(D_medt_B00008.ids[i], D_medt_B01400);
                D_80025BEC->setColors(D_medt_B00008.ids[i], D_medt_D000DC, D_medt_D000D8, D_medt_D000E0);
            }
        }
        D_medt_D00084 = D_medt_D00088;
    }
    if (D_medt_B01464->inUse == 3 || D_medt_B01468->inUse == 3 || D_medt_B0146C->inUse == 3 ||
        D_medt_B01470->inUse == 3 || D_medt_B01474->inUse == 3) {
        func_medt_01C10();
    }
    D_medt_B00008.unkA38[0] = 0.0f;
    D_medt_B00008.unkA38[1] = 0.0f;
    D_medt_B00008.unk760 = D_medt_D00098;
    D_medt_B00008.unkA20[1] = D_medt_D00098;
    D_medt_B00008.unk730 = 45.0f * D_medt_D00094;
    if (D_80025CF0.unkE0 != 0) {
        D_medt_B014CC->set(D_medt_B00008.car, 0xE, D_medt_B00008.unk760, 0x11, D_medt_B00008.unkA20, 0x10,
                           D_medt_B00008.unkA38, 0x16, D_medt_B00008.unk730, 0);
        D_medt_B014CC->setBrake(D_medt_B00008.car, D_medt_B01450);
        speed = D_medt_D00098 * D_medt_D0009C * -0.17f;
        D_80025C80->setTexScroll(0x253, "v1", speed);
        D_80025C80->setTexScroll(0x254, "v1", speed);
        D_medt_B014CC->update(D_medt_B00008.car);
    }
    if (D_medt_B01358.timer > 0.0f) {
        D_medt_B01358.timer -= D_80025CF0.unk80;
    }
    if (D_medt_B01358.timer < 0.0f) {
        D_medt_B01358.timer = 0.0f;
        if (D_medt_B01358.unk30 != 0) {
            D_medt_B014D0->setTexture(D_medt_B01358.unk34, D_medt_B01358.unk30);
            D_medt_B01358.tex->image = D_medt_B01358.unk30;
            D_medt_B01358.unk30 = 0;
        }
    }
    D_80025C08->fog(0, 0, 0, 0, D_medt_D0008C * 255.0f, D_medt_D00090 * 255.0f);
    if (D_medt_B01358.tex != NULL) {
        scroll[0] = D_medt_B01358.tex->scroll[0];
        scroll[1] = D_medt_B01358.tex->scroll[1];
        for (j = 0; j < 2; j++) {
            s = scroll[j];
            if (s != NULL) {
                D_medt_B01358.unkC[j] = s->posx;
                D_medt_B01358.unk14[j] = s->posy;
                D_medt_B01358.unk1C[j] = s->velx;
                D_medt_B01358.unk24[j] = s->vely;
            } else {
                D_medt_B01358.unkC[j] = 0.0f;
                D_medt_B01358.unk14[j] = 0.0f;
                D_medt_B01358.unk1C[j] = 0.0f;
                D_medt_B01358.unk24[j] = 0.0f;
            }
        }
    }
    if (D_medt_D000A4 != D_medt_D000A8) {
        if (D_medt_D000AC == -1) {
            D_medt_D000AC = D_80025C3C->alloc();
        }
        if (D_medt_D000A4 != -1) {
            D_80025C3C->setSeq(D_medt_D000AC, D_medt_D000A4);
            if (uvFtGetData('UVTS', D_medt_D000A4) == NULL) {
                D_80025C3C->free(D_medt_D000AC);
                D_medt_D000AC = -1;
            }
        } else {
            D_80025C3C->free(D_medt_D000AC);
            D_medt_D000AC = -1;
        }
        D_medt_D000A8 = D_medt_D000A4;
    }
}

void func_medt_02920(void) {
    char line[80];
    char tmp[80];
    s32 h;
    s32 lineh;
    s32 y;
    s32 i;
    s32 j;
    s32 k;
    s32 bottom;
    s32 unused1; // three names the frame needs (declared, never used)
    s32 unused2;
    s32 unused3;

    if (D_80025C74->unk28[3] == 2) {
        D_80025C44->unk50();
        D_80025C00->set(3);
        D_80025C00->color(0, 0xFF, 0, 0xFF);
        D_80025C00->scale(1.0, 1.0);
        h = D_80025C00->height();
        lineh = h + 2;
        bottom = lineh * 4 + 2;
        D_80025C44->unk50();
        D_80025C44->unk14(0xFFF);
        D_80025C44->unkC(0x04820FFF);
        D_80025C44->unk10(0x9B7C0000);
        D_80025C34->color(0.0f, 0.0f, 0.0f, 0.6f);
        D_80025C44->rect(0x1C, 0x120, 0x30, 0x30 + bottom, 0.0f, 2.0f, 0.0f, 2.0f);
        D_80025C44->unk54();
        y = lineh * 3 + 0x32;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 2; j++) {
                line[0] = j ? 'A' : 'C';
                line[1] = '1' + i;
                line[2] = ' ';
                line[3] = '\0';
                for (k = 0; k < 4; k++) {
                    D_80025C18->strcpy(tmp, line);
                    D_80025C18->sprintf(line, "%s%s ", tmp,
                                        D_medt_B014D0->inputName(i, j, k, D_medt_B01478[(i << 3) | (j << 2) | k]->field->shown));
                }
                D_80025C00->print(0x1E, y, line);
                D_80025C00->flush();
                y -= lineh;
            }
        }
        D_80025C44->unk54();
    }
}

void func_medt_02C7C(void) {
    s32 parent;
    GuiItem *item;
    GuiMenu *panel;
    GuiField *field;
    s32 model;
    s32 env;
    s32 terrain;

    parent = (s32)(D_80025C74->unk28 + 4);
    D_80025C74->unk14();
    D_medt_B014C4 = D_80025C64->getBar(D_80025C64->newBar());
    D_80025C64->barSetName(D_medt_B014C4, "scene editor");
    D_80025C64->addBar(parent, D_medt_B014C4);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "gen");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    D_80025C80->addSlider(panel, "brakeon", 0x12, 0.0f, 1.0f, &D_medt_B01450, &field);
    D_80025C80->addSlider(panel, "motion part", 0x12, 0.0f, 1.0f, &D_medt_D00080, &field);
    D_80025C80->addSlider(panel, "dobjs", 0x12, 0.0f, 8.0f, &D_medt_D00088, &field);
    if (D_80025CF0.unkE0 == 0) {
        item = D_80025C64->getItem(D_80025C64->newItem());
        D_80025C64->itemSetName(item, "model id");
        D_80025C64->menuAddItem(panel, item);
        model = D_medt_B01400;
        D_medt_B01400 = -1;
        field = D_80025C64->getField(D_80025C64->newField());
        D_80025C64->fieldSetFlags(field, 2);
        D_80025C64->fieldSetName(field, "modelid");
        D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVMD') - 1, model, NULL);
        D_80025C64->fieldSetCallback(field, func_medt_057A8);
        D_80025C64->itemSetField(item, field);
        D_medt_B014C0 = field;
        func_medt_057A8(field);
    }
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "texture id");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(field, 2);
    D_80025C64->fieldSetName(field, "textureid");
    D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVTX') - 1, D_medt_B01358.texId, NULL);
    D_80025C64->fieldSetCallback(field, func_medt_05488);
    D_80025C64->itemSetField(item, field);

    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "environment");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(field, 2);
    D_80025C64->fieldSetName(field, "environment");
    D_80025C64->fieldSetCallback(field, func_medt_059E8);
    D_80025C64->itemSetField(item, field);
    if (D_medt_B01404 == -1) {
        env = D_80025CF0.unkE0 != 0 ? 8 : D_80025C84->unk2C->env;
        D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVEN') - 1, env, NULL);
    } else {
        D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVEN') - 1, D_medt_B01404, NULL);
    }
    func_medt_059E8(field);

    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "terra");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(field, 2);
    D_80025C64->fieldSetName(field, "terra");
    D_80025C64->fieldSetCallback(field, func_medt_05DC4);
    D_80025C64->itemSetField(item, field);
    if (D_medt_B01410 == -1) {
        terrain = D_80025CF0.unkE0 != 0 ? 0xD : D_80025C84->unk2C->terrain;
        D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVTR') - 1, terrain, NULL);
    } else {
        D_80025C64->fieldSetRange(field, 0.0f, uvFtGetCount('UVTR') - 1, D_medt_B01410, NULL);
    }
    func_medt_05DC4(field);

    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "texanim");
    D_80025C64->itemSetCallback(item, 3, func_medt_063D4);
    D_80025C64->menuAddItem(panel, item);
    D_80025C80->addSlider(panel, "tire steer", 0x11, -1.0f, 1.0f, &D_medt_D00094, &field);
    D_80025C80->addSlider(panel, "tire mph", 0x11, -220.0f, 220.0f, &D_medt_D00098, &field);
    D_80025C80->addSlider(panel, "rscale mph", 0x11, -10.0f, 10.0f, &D_medt_D0009C, &field);
    D_80025C80->addSlider(panel, "cscale mph", 0x11, -10.0f, 10.0f, &D_medt_D000A0, &field);
    D_80025C80->addSlider(panel, "cam mode", 0x12, 0.0f, 1.0f, &D_medt_B00008.camMode, &field);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "color");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "mode");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(field, 2);
    D_80025C64->fieldSetRange(field, 0.0f, 9.0f, 0.0f, NULL);
    D_80025C64->fieldSetCallback(field, func_medt_05FEC);
    D_80025C64->itemSetField(item, field);
    field->shown = 0.0f;
    func_medt_05FEC(field);
    D_80025C80->addSlider(panel, "ldir x", 0x11, -1.0f, 1.0f, &D_medt_B01458[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_06238);
    D_80025C80->addSlider(panel, "ldir y", 0x11, -1.0f, 1.0f, &D_medt_B01458[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_06238);
    D_80025C80->addSlider(panel, "ldir z", 0x11, -1.0f, 1.0f, &D_medt_B01458[2], &field);
    D_80025C64->fieldSetCallback(field, func_medt_06238);
    D_medt_B01464 = D_80025C80->addSlider(panel, "dif scale", 0x11, 0.0f, 1.0f, &D_medt_D000E4, &field);
    D_80025C64->fieldSetCallback(field, func_medt_06204);
    D_medt_B01468 = D_80025C80->addSlider(panel, "red", 0x11, 0.0f, 1.0f, &D_medt_B01414, &field);
    D_80025C64->fieldSetCallback(field, func_medt_06204);
    D_medt_B0146C = D_80025C80->addSlider(panel, "green", 0x11, 0.0f, 1.0f, &D_medt_B01418, &field);
    D_80025C64->fieldSetCallback(field, func_medt_06204);
    D_medt_B01470 = D_80025C80->addSlider(panel, "blue", 0x11, 0.0f, 1.0f, &D_medt_B0141C, &field);
    D_80025C64->fieldSetCallback(field, func_medt_06204);
    D_medt_B01474 = D_80025C80->addSlider(panel, "alpha", 0x11, 0.0f, 1.0f, &D_medt_B01420, &field);
    D_80025C64->fieldSetCallback(field, func_medt_06204);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "fog hack off");
    D_80025C64->itemSetCallback(item, 3, func_medt_051A8);
    D_80025C64->menuAddItem(panel, item);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "fog start");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_medt_B014B8 = field;
    D_80025C64->fieldSetFlags(field, 0x11);
    D_80025C64->fieldSetName(field, "fog start");
    D_80025C64->fieldSetRange(field, 0.0f, 1.0f, 1.0f, NULL);
    D_80025C64->fieldSetCallback(field, func_medt_052C8);
    D_80025C64->itemSetField(item, field);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "recolor");
    D_80025C64->itemSetCallback(item, 3, func_medt_063CC);
    D_80025C64->menuAddItem(panel, item);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "print out");
    D_80025C64->itemSetCallback(item, 3, func_medt_062BC);
    D_80025C64->menuAddItem(panel, item);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "farplane");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_medt_B014BC = field;
    D_80025C64->fieldSetFlags(field, 0x11);
    D_80025C64->fieldSetName(field, "farplane");
    D_80025C64->fieldSetRange(field, 0.1f, 10000.0f, 3000.0f, NULL);
    D_80025C64->fieldSetCallback(field, func_medt_05338);
    D_80025C64->itemSetField(item, field);
    item = D_80025C64->getItem(D_80025C64->newItem());
    D_80025C64->itemSetName(item, "texture xref");
    D_80025C64->menuAddItem(panel, item);
    field = D_80025C64->getField(D_80025C64->newField());
    D_80025C64->fieldSetFlags(field, 2);
    D_80025C64->fieldSetName(field, "texture xref");
    D_80025C64->fieldSetRange(field, -1.0f, 0.0f, -1.0f, NULL);
    D_80025C64->fieldSetCallback(field, func_medt_053B4);
    D_80025C64->itemSetField(item, field);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "comb 1");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    D_medt_B01478[0] = D_80025C80->addSlider(panel, "color a1", 0x12, 0.0f, 8.0f, &D_medt_B013A0[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[1] = D_80025C80->addSlider(panel, "color b1", 0x12, 0.0f, 8.0f, &D_medt_B013A0[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[2] = D_80025C80->addSlider(panel, "color c1", 0x12, 0.0f, 16.0f, &D_medt_B013A0[2], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[3] = D_80025C80->addSlider(panel, "color d1", 0x12, 0.0f, 7.0f, &D_medt_B013A0[3], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[4] = D_80025C80->addSlider(panel, "alpha a1", 0x12, 0.0f, 7.0f, &D_medt_B013A0[4], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[5] = D_80025C80->addSlider(panel, "alpha b1", 0x12, 0.0f, 7.0f, &D_medt_B013A0[5], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[6] = D_80025C80->addSlider(panel, "alpha c1", 0x12, 0.0f, 7.0f, &D_medt_B013A0[6], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[7] = D_80025C80->addSlider(panel, "alpha d1", 0x12, 0.0f, 7.0f, &D_medt_B013A0[7], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "comb 2");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    D_medt_B01478[8] = D_80025C80->addSlider(panel, "color a2", 0x12, 0.0f, 8.0f, &D_medt_B013A0[8], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[9] = D_80025C80->addSlider(panel, "color b2", 0x12, 0.0f, 8.0f, &D_medt_B013A0[9], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[10] = D_80025C80->addSlider(panel, "color c2", 0x12, 0.0f, 16.0f, &D_medt_B013A0[10], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[11] = D_80025C80->addSlider(panel, "color d2", 0x12, 0.0f, 7.0f, &D_medt_B013A0[11], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[12] = D_80025C80->addSlider(panel, "alpha a2", 0x12, 0.0f, 7.0f, &D_medt_B013A0[12], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[13] = D_80025C80->addSlider(panel, "alpha b2", 0x12, 0.0f, 7.0f, &D_medt_B013A0[13], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[14] = D_80025C80->addSlider(panel, "alpha c2", 0x12, 0.0f, 7.0f, &D_medt_B013A0[14], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);
    D_medt_B01478[15] = D_80025C80->addSlider(panel, "alpha d2", 0x12, 0.0f, 7.0f, &D_medt_B013A0[15], &field);
    D_80025C64->fieldSetCallback(field, func_medt_0505C);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "comb2");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    D_80025C80->addSlider(panel, "k4", 0x11, 0.0f, 1.0f, &D_medt_D0008C, &field);
    D_80025C80->addSlider(panel, "k5", 0x11, 0.0f, 1.0f, &D_medt_D00090, &field);
    D_80025C80->addSlider(panel, "prim r", 0x11, 0.0f, 1.0f, &D_medt_B013E0[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05128);
    D_80025C80->addSlider(panel, "prim g", 0x11, 0.0f, 1.0f, &D_medt_B013E0[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05128);
    D_80025C80->addSlider(panel, "prim b", 0x11, 0.0f, 1.0f, &D_medt_B013E0[2], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05128);
    D_80025C80->addSlider(panel, "prim a", 0x11, 0.0f, 1.0f, &D_medt_B013E0[3], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05128);
    D_80025C80->addSlider(panel, "env r", 0x11, 0.0f, 1.0f, &D_medt_B013F0[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05168);
    D_80025C80->addSlider(panel, "env g", 0x11, 0.0f, 1.0f, &D_medt_B013F0[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05168);
    D_80025C80->addSlider(panel, "env b", 0x11, 0.0f, 1.0f, &D_medt_B013F0[2], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05168);
    D_80025C80->addSlider(panel, "env a", 0x11, 0.0f, 1.0f, &D_medt_B013F0[3], &field);
    D_80025C64->fieldSetCallback(field, func_medt_05168);
    D_80025C80->addSlider(panel, "aclamp", 0x12, 0.0f, 255.0f, &D_medt_B01358.unk2C, &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FB8);

    panel = D_80025C64->getMenu(D_80025C64->newMenu());
    D_80025C64->menuSetName(panel, "tanim");
    D_80025C64->barAddMenu(D_medt_B014C4, panel);
    D_80025C80->addSlider(panel, "t1 posx", 0x11, 0.0f, 1.0f, &D_medt_B01358.unkC[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t1 posy", 0x11, 0.0f, 1.0f, &D_medt_B01358.unk14[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t1 velx", 0x11, -20.0f, 20.0f, &D_medt_B01358.unk1C[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t1 vely", 0x11, -20.0f, 20.0f, &D_medt_B01358.unk24[0], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t2 posx", 0x11, 0.0f, 1.0f, &D_medt_B01358.unkC[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t2 posy", 0x11, 0.0f, 1.0f, &D_medt_B01358.unk14[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t2 velx", 0x11, -20.0f, 20.0f, &D_medt_B01358.unk1C[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "t2 vely", 0x11, -20.0f, 20.0f, &D_medt_B01358.unk24[1], &field);
    D_80025C64->fieldSetCallback(field, func_medt_04FE0);
    D_80025C80->addSlider(panel, "tseq", 0x12, -1.0f, uvFtGetCount('UVTS') - 1, &D_medt_D000A4, &field);
    D_80025C80->addSlider(panel, "tseq rate", 0x11, 0.1f, 60.0f, &D_medt_D000B0, &field);
    if (D_80025CF0.unkE0 != 0) {
        D_medt_B014CC->addGui(D_medt_B014C4);
    }
}

void func_medt_04FB8(GuiField *field) {
    if (D_medt_B01358.tex != NULL) {
        D_medt_B01358.tex->aclamp = D_medt_B01358.unk2C;
    }
}

void func_medt_04FE0(GuiField *field) {
    TexScroll *t;
    TexScroll *scroll[2];
    s32 i;

    if (D_medt_B01358.tex != NULL) {
        scroll[0] = D_medt_B01358.tex->scroll[0];
        scroll[1] = D_medt_B01358.tex->scroll[1];
        for (i = 0; i < 2; i++) {
            t = scroll[i];
            if (t != NULL) {
                t->posx = D_medt_B01358.unkC[i];
                t->posy = D_medt_B01358.unk14[i];
                t->velx = D_medt_B01358.unk1C[i];
                t->vely = D_medt_B01358.unk24[i];
            }
        }
    }
}

void func_medt_0505C(GuiField *field) {
    s32 i;

    for (i = 0; i < 16; i++) {
        if (field == D_medt_B01478[i]->field) {
            break;
        }
    }
    if (i != 16) {
        D_80025C64->fieldSetName(field, D_medt_B014D0->inputName((i >> 3) & 1, (i >> 2) & 1, i & 3, field->shown));
        D_medt_B014D0->setCombine(D_medt_B013A0, D_medt_B01358.combineCmd);
    }
}

void func_medt_05128(GuiField *field) {
    D_medt_B014D0->setColor(D_medt_B01358.primCmd, D_medt_B013E0, 0xFA);
}

void func_medt_05168(GuiField *field) {
    D_medt_B014D0->setColor(D_medt_B01358.envCmd, D_medt_B013F0, 0xFB);
}

void func_medt_051A8(GuiItem *item) {
    f32 start;
    f32 end;
    char buf[32];
    s32 env;

    env = D_medt_B01404;
    if (env != -1) {
        D_80025BF8->get(env, 2, &start, &end, 0);
        if (start == 0.0f) {
            D_80025BF8->set(2, 0.0f, 0.0f, 0);
            start = 0.996f;
            sprintf(buf, "fog hack on ");
        } else {
            start = 0.0f;
            sprintf(buf, "fog hack off");
        }
        D_80025C64->itemSetName(item, buf);
        D_80025BF8->set(D_medt_B01404, 2, start, end, 0);
    }
}

void func_medt_052C8(GuiField *field) {
    s32 env;

    env = D_medt_B01404;
    if (env != -1) {
        D_80025BF8->set(env, 3, field->shown, 1.0f, 0);
    }
}

void func_medt_05338(GuiField *field) {
    f32 far;

    far = field->shown;
    D_80025BF8->set(D_medt_B01404, 7, far, 0);
    D_80025C7C->set(D_medt_B00008.cam.chan, 7, far, 0);
}

void func_medt_053B4(GuiField *field) {
    s32 id;
    s32 pal;
    char buf[32];

    id = field->shown;
    if (id == -1) {
        sprintf(buf, "NO PALETTE");
        pal = 0xFFFF;
    } else {
        sprintf(buf, "%d", id);
        pal = id;
    }
    D_80025C64->fieldSetName(field, buf);
    if (id != -1 && uvFtGetData('UVTP', pal) == NULL) {
        uvFtAcquire('UVTP', pal);
    }
    uvFtSetPalette(pal);
}

// `count + count * 0` folds to `count` but adds a counted reference inside the search loop, which
// raises the texture count's colouring priority above the texture-edit block's base address: the
// count takes s1 and the base s2, as in the ROM.
void func_medt_05488(GuiField *field) {
    s32 up;
    char buf[32];
    s32 id;
    s32 count;
    s32 start;
    Gfx *cmd;

    up = FALSE;
    id = field->shown;
    if (id != D_medt_B01358.texId) {
        count = uvFtGetCount('UVTX');
        start = id;
        if (D_medt_B01358.unk30 != 0) {
            D_medt_B014D0->setTexture(D_medt_B01358.unk34, D_medt_B01358.unk30);
            D_medt_B01358.tex->image = D_medt_B01358.unk30;
            D_medt_B01358.unk30 = 0;
        }
        if (D_medt_B01358.unk34 != NULL) {
            D_medt_B01358.tex->dl = D_medt_B01358.unk34;
            D_medt_B01358.unk34 = NULL;
        }
        if (D_medt_B01358.texId < id) {
            up = TRUE;
        }
        do {
            D_medt_B01358.tex = uvFtGetData('UVTX', id);
            if (D_medt_B01358.tex != NULL) {
                break;
            }
            if (up) {
                id++;
                if (id >= count + count * 0) {
                    id = 0;
                }
            } else {
                id--;
                if (id < 0) {
                    id = count - 1;
                }
            }
        } while (id != start);
        if (D_medt_B01358.tex == NULL) {
            sprintf(buf, "no txt loaded");
        } else {
            sprintf(buf, "%d", id);
        }
        D_80025C64->fieldSetName(field, buf);
        D_medt_B01358.texId = id;
        field->value = field->shown = id;
        if (D_medt_B01358.tex != NULL) {
            D_medt_B01358.unk30 = D_medt_B01358.tex->image;
            D_medt_B01358.tex->image = D_80025C20->unk20();
            D_medt_B01358.timer = 0.7f;
            D_medt_B01358.unk34 = D_medt_B01358.tex->dl;
            D_medt_B01358.unk2C = D_medt_B01358.tex->aclamp;
            D_medt_B014D0->setTexture(D_medt_B01358.unk34, D_medt_B01358.tex->image);
            D_medt_B01358.combineCmd = D_medt_B014D0->findCmd(D_medt_B01358.unk34, 0xFC);
            D_medt_B014D0->getCombine(D_medt_B013A0, D_medt_B01358.combineCmd);
            func_medt_06420();
            cmd = D_medt_B014D0->findCmd(D_medt_B01358.unk34, 0xFA);
            if (cmd == NULL) {
                cmd = D_medt_D000B8;
                D_medt_D000B8[1].words.w0 = 0xDE010000;
                D_medt_D000B8[1].words.w1 = (u32)D_medt_B01358.tex->dl + 0x80000000;
                D_medt_B01358.tex->dl = D_medt_D000B8;
            }
            D_medt_B01358.primCmd = cmd;
            D_medt_B014D0->getColor(cmd, D_medt_B013E0);
            cmd = D_medt_B014D0->findCmd(D_medt_B01358.unk34, 0xFB);
            if (cmd == NULL) {
                cmd = D_medt_D000C8;
                D_medt_D000C8[1].words.w0 = 0xDE010000;
                D_medt_D000C8[1].words.w1 = (u32)D_medt_B01358.tex->dl + 0x80000000;
                D_medt_B01358.tex->dl = D_medt_D000C8;
            }
            D_medt_B01358.envCmd = cmd;
            D_medt_B014D0->getColor(cmd, D_medt_B013F0);
        }
    }
}

void func_medt_057A8(GuiField *field) {
    s32 id;
    char buf[32];
    s32 i;

    id = field->shown;
    if (D_80025BE8->held(1, 0x200) != 0) {
        sprintf(buf, "%d", id);
        D_80025C64->fieldSetName(field, buf);
        D_medt_B01400 = id;
        return;
    }
    if (id != D_medt_B01400) {
        D_80025C48->stop();
        for (;;) {
            if (uvFtAcquire('UVMD', id) != NULL) {
                break;
            }
            id++;
            if (id >= uvFtGetCount('UVMD')) {
                id = 0;
            }
        }
        sprintf(buf, "%d", id);
        D_80025C64->fieldSetName(field, buf);
        for (i = 0; i < D_medt_D00084; i++) {
            if (D_medt_B00008.ids[i] == 0xFFFF) {
                D_medt_B00008.ids[i] = D_80025BEC->alloc();
            }
            D_80025BEC->setModel(D_medt_B00008.ids[i], id);
            D_80025BEC->setColors(D_medt_B00008.ids[i], D_medt_D000DC, D_medt_D000D8, D_medt_D000E0);
        }
        D_80025C08->unk74();
        if (D_medt_B01400 != -1) {
            uvFtRelease('UVMD', D_medt_B01400);
        }
        D_medt_B01400 = id;
        func_medt_063D4(0);
    }
}

void func_medt_059E8(GuiField *field) {
    s32 id;
    f32 fogStart;
    f32 fogEnd;
    f32 far;
    f32 c8r;
    f32 c8g;
    f32 c8b;
    f32 c9r;
    f32 c9g;
    f32 c9b;
    char buf[32];

    id = field->shown;
    if (id != D_medt_B01404) {
        D_80025C48->stop();
        if (uvFtAcquire('UVEN', id) == NULL) {
            sprintf(buf, "undefined %d", id);
            D_80025C64->fieldSetName(field, buf);
            D_80025C84->unk2C->env = -1;
            D_medt_B01404 = -1;
            return;
        }
        D_80025C84->unk2C->env = id;
        sprintf(buf, "%d", id);
        D_80025C64->fieldSetName(field, buf);
        func_medt_01C10();
        D_80025BF8->get(id, 3, &fogStart, &fogEnd, 0);
        if (D_medt_B014B8 != NULL) {
            D_80025C64->fieldSetRange(D_medt_B014B8, 0.0f, 1.0f, fogStart, NULL);
        }
        D_80025BF8->get(id, 7, &far, 0);
        if (D_medt_B014BC != NULL) {
            D_80025C64->fieldSetRange(D_medt_B014BC, 0.1f, 10000.0f, far, NULL);
        }
        if (D_medt_B00008.car != NULL) {
            D_80025BF8->get(id, 6, &D_medt_B01458[0], &D_medt_B01458[1], &D_medt_B01458[2], 8, &c8r, &c8g, &c8b, 9, &c9r,
                            &c9g, &c9b, 0);
            D_80025C8C->set(&D_80025C84->unk2C->sun, D_medt_B00008.car->lightCh, 1, D_medt_B01458[0], D_medt_B01458[1],
                            D_medt_B01458[2], 2, c9r, c9g, c9b, 3, 1.0f, 4, c8r, c8g, c8b, 0);
        }
        if (D_medt_B0140C >= 0) {
            D_80025BF8->get(id, D_medt_B0140C, &D_medt_B01414, &D_medt_B01418, &D_medt_B0141C, 0);
        }
        D_80025BF8->select(0, id);
        D_80025C08->unk74();
        if (D_medt_B01404 != -1) {
            uvFtRelease('UVEN', D_medt_B01404);
        }
        D_medt_B01404 = id;
        D_80025C7C->set(D_medt_B00008.cam.chan, 0xD, D_medt_B01404, 0);
        func_medt_063D4(0);
    }
}

void func_medt_05DC4(GuiField *field) {
    s32 id;
    MedCamera *cam;
    f32 *bounds;
    char buf[32];

    cam = &D_medt_B00008.cam;
    id = field->shown;
    if (id != D_medt_B01410) {
        D_80025C48->stop();
        D_80025C08->unk74();
        if (D_medt_B01410 != -1) {
            uvFtRelease('UVTR', D_medt_B01410);
        }
        if (uvFtAcquire('UVTR', id) == NULL) {
            D_80025C84->unk2C->terrain = -1;
            return;
        }
        D_80025C84->unk2C->terrain = id;
        sprintf(buf, "%d", id);
        D_80025C64->fieldSetName(field, buf);
        D_80025C1C->setTerrain(0, id);
        bounds = D_80025C1C->getBounds(id);
        if (bounds != NULL &&
            (cam->mtx.m[3][0] < bounds[0] || bounds[3] < cam->mtx.m[3][0] ||
             cam->mtx.m[3][1] < bounds[1] || bounds[4] < cam->mtx.m[3][1] ||
             cam->mtx.m[3][2] < bounds[1] || bounds[4] < cam->mtx.m[3][2])) {
            cam->mtx.m[3][0] = 0.5f * (bounds[3] - bounds[0]) + bounds[0];
            cam->mtx.m[3][1] = 0.5f * (bounds[4] - bounds[1]) + bounds[1];
            cam->mtx.m[3][2] = 0.5f * (bounds[5] - bounds[2]) + bounds[2] + 5.0f;
        }
        D_medt_B01410 = id;
        func_medt_063D4(0);
    }
}

void func_medt_05FEC(GuiField *field) {
    s32 id;

    id = field->shown;
    if (id != D_medt_B01408) {
        switch (id) {
            case 8:
                sprintf(D_medt_B01430, "bg color");
                D_medt_B0140C = 10;
                break;
            case 1:
                sprintf(D_medt_B01430, "vtx color");
                D_medt_B0140C = -2;
                break;
            case 2:
                sprintf(D_medt_B01430, "fog color");
                D_medt_B0140C = 1;
                break;
            case 3:
                sprintf(D_medt_B01430, "ambient light color");
                D_medt_B0140C = 8;
                break;
            case 4:
                sprintf(D_medt_B01430, "diffuse light color");
                D_medt_B0140C = 9;
                break;
            case 5:
                sprintf(D_medt_B01430, "lerp color");
                D_medt_B0140C = 5;
                break;
            case 6:
                sprintf(D_medt_B01430, "lerp coefficients");
                D_medt_B0140C = 4;
                break;
            case 0:
                sprintf(D_medt_B01430, "dobj ambient");
                D_medt_B0140C = -3;
                break;
            case 7:
                sprintf(D_medt_B01430, "dobj diffuse");
                D_medt_B0140C = -4;
                break;
            case 9:
                sprintf(D_medt_B01430, "dobj emissive");
                D_medt_B0140C = -5;
                break;
            default:
                sprintf(D_medt_B01430, "unknown");
                D_medt_B0140C = -1;
                break;
        }
        D_80025C64->fieldSetName(field, D_medt_B01430);
        func_medt_01C10();
        D_medt_B01408 = id;
    }
}

void func_medt_06204(GuiField *field) {
    if (D_medt_B0140C != -1) {
        func_medt_014C4();
    }
}

void func_medt_06238(GuiField *field) {
    if (D_medt_B00008.car != NULL) {
        D_80025C8C->set(&D_80025C84->unk2C->sun, D_medt_B00008.car->lightCh, 1, D_medt_B01458[0], D_medt_B01458[1],
                        D_medt_B01458[2], 0);
    }
}

void func_medt_062BC(GuiItem *item) {
    f32 c8r;
    f32 c8g;
    f32 c8b;
    f32 c9r;
    f32 c9g;
    f32 c9b;
    f32 c5r;
    f32 c5g;
    f32 c5b;
    f32 cAr;
    f32 cAg;
    f32 cAb;
    f32 fog;
    f32 unk3;
    f32 far;
    f32 c4r;
    f32 c4g;
    f32 c4b;
    f32 dummy;

    if (D_medt_B01404 != -1) {
        D_80025BF8->get(D_medt_B01404, 8, &c8r, &c8g, &c8b, 9, &c9r, &c9g, &c9b, 5, &c5r, &c5g, &c5b, 4, &c4r, &c4g, &c4b,
                        0xA, &cAr, &cAg, &cAb, 2, &fog, &dummy, 3, &unk3, &dummy, 7, &far, 0);
    }
}

void func_medt_063CC(GuiItem *item) {
}

void func_medt_063D4(GuiItem *item) {
    D_80025C48->stop();
    D_80025C48->start();
}

void func_medt_06418(void) {
}

void func_medt_06420(void) {
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            for (k = 0; k < 4; k++) {
                D_medt_B01478[(i << 3) | (j << 2) | k]->field->value = D_medt_B013A0[i * 8 + j * 4 + k];
                D_medt_B01478[(i << 3) | (j << 2) | k]->field->shown = D_medt_B013A0[i * 8 + j * 4 + k];
            }
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(MedInterface *);
} D_medt_D000E8 = { 0xC, 0, func_medt_00000 };

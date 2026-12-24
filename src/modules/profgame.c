// profgame.o: profiling game mode: one UFO camera per player looking at a grid of eight cars (prof)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s16 id;
} Camera;

typedef struct {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ Camera *cam;
} Ufo;

typedef struct {
    u8 pad0[0x408];
    s32 unk408;
} CarAnim;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*unk08)(void);
} ProfInterface;

typedef struct {
    Ufo *players[4];
    s32 count;
    CarAnim *anims[8];
    s32 objs[8];
} ProfState; // size = 0x54

typedef struct {
    u8 pad0[0x24];
    s32 unk24; // player count
} GameState;

// interface table of ufo.o (ufov)
typedef struct {
    void (*unk00)(void);
    Ufo *(*create)(s32 port, Vec3F *pos);
    void (*update)(Ufo *ufo);
} UfoInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00;
    CarAnim *(*unk04)(s32, s32 obj, Camera *cam);
    void (*unk08)(CarAnim *anim);
    void *unk0C[(0x14 - 0xC) / 4];
    void (*unk14)(CarAnim *anim, ...);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32 win);
} CaraInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x3C / 4];
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32, s32);
} UenvInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
} FmtxInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
} TerrInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 parent, s32 win);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32 win, char *title);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32 win, s32 child);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32 win, char *title);
} GuiInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18[(0x1C - 0x18) / 4];
    void (*unk1C)(void (*callback)(void));
    void *unk20[(0x28 - 0x20) / 4];
    s32 unk28;
} GguiInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    void (*unk104)(s32 win, char *label, s32, f32 min, f32 max, s32 *value, s32 *out);
} MiscInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*setup)(s32 layout, Camera **cams);
} ScrnInterface;

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern UenvInterface *D_80025BF8; // uvenv_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern MiscInterface *D_80025C80; // misc.o
extern ScrnInterface *D_80025C88; // scrn.o
extern GameState D_80025CF0;

static s32 D_prof_B00000;
static UfoInterface *D_prof_B00004;
static ProfState D_prof_B00008;
static CaraInterface *D_prof_B0005C;

s32 D_prof_D00000 = 1; // number of cars that animate

Vec3F D_prof_D00004 = { 0.0f, -10.0f, 3.5f };

f32 D_prof_D00010[8] = { 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 4.0f, 0.0f, 4.0f };

f32 D_prof_D00030[8] = { 0.0f, 0.0f, 8.0f, 8.0f, 16.0f, 16.0f, 24.0f, 24.0f };

void func_prof_002D8(void);
void func_prof_002E0(void);
void func_prof_003F8(void);
void func_prof_00400(void);

void func_prof_00000(ProfInterface *iface) {
    Camera *cams[4];
    Mtx4F mtx;
    Vec3F pos;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_prof_002D8;
    iface->update = func_prof_002E0;
    iface->unk08 = func_prof_003F8;
    pos = D_prof_D00004;
    D_prof_B00004 = uvModuleGet('ufov');
    D_prof_B00008.count = D_80025CF0.unk24;
    for (i = 0; i < D_prof_B00008.count; i++) {
        D_prof_B00008.players[i] = D_prof_B00004->create(i, &pos);
        cams[i] = D_prof_B00008.players[i]->cam;
        D_80025C1C->unk08(cams[i]->id, -1);
        D_80025BF8->unk18(cams[i]->id, 8);
    }
    D_80025C88->setup(D_80025CF0.unk24, cams);
    D_prof_B0005C = uvModuleGet('cara');
    D_80025C74->unk1C(func_prof_00400);
    D_80025C74->unk10(0);
    D_80025BFC->setIdentity(&mtx);
    for (i = 0; i < 8; i++) {
        D_prof_B00008.objs[i] = D_80025BEC->unk3C();
        mtx.m[3][0] = D_prof_D00010[i];
        mtx.m[3][1] = D_prof_D00030[i];
        mtx.m[3][2] = 0.0f;
        D_prof_B00008.anims[i] = D_prof_B0005C->unk04(0, D_prof_B00008.objs[i], D_prof_B00008.players[0]->cam);
        D_prof_B0005C->unk14(D_prof_B00008.anims[i], 2, 1, 5, 1, 6, 1, 7, 1, 9, 0, 15, &mtx, 0);
    }
}

void func_prof_002D8(void) {
}

void func_prof_002E0(void) {
    s32 i;

    for (i = 0; i < D_prof_B00008.count; i++) {
        D_prof_B00004->update(D_prof_B00008.players[i]);
    }
    for (i = 1; i < 8; i++) {
        D_prof_B00008.anims[i]->unk408 = D_prof_B00008.anims[0]->unk408;
    }
    for (i = 0; i < 8; i++) {
        D_prof_B0005C->unk14(D_prof_B00008.anims[i], 0x1B, i < D_prof_D00000, 0);
        D_prof_B0005C->unk08(D_prof_B00008.anims[i]);
    }
}

void func_prof_003F8(void) {
}

void func_prof_00400(void) {
    s32 parent;
    s32 win;
    s32 panel;
    s32 out;

    parent = D_80025C74->unk28 + 0x10;
    D_80025C74->unk14();
    win = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(win, "profile car");
    D_80025C64->unk08(parent, win);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "profile");
    D_80025C64->unk84(win, panel);
    D_80025C80->unk104(panel, "NUM CARS", 0x12, 0.0f, 8.0f, &D_prof_D00000, &out);
    D_prof_B0005C->unk24(win);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ProfInterface *);
} D_prof_D00050 = { 0xC, 0, func_prof_00000 };

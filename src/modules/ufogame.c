// ufogame.o: UFO test game mode (ufom)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    u8 pad0[4];
    f32 unk4;
    u8 pad8[0x28 - 0x8];
    s32 unk28;
} Ufo;

typedef struct {
    void (*f0)(void);
    void (*unload)(void);
    void (*f2)(void);
} UfogameInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // number of players
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8 pad2C[0x80 - 0x2C];
    /* 0x80 */ f32 unk80;
    /* 0x84 */ u8 pad84[0x90 - 0x84];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ u8 pad94[0xE8 - 0x94];
    /* 0xE8 */ f32 unkE8;
} GameState;

// interface table of ufo.o (ufov)
typedef struct {
    void (*unk00)(void);
    Ufo *(*create)(s32 player, Vec3F *pos);
    void (*destroy)(Ufo *ufo);
} UfoInterface;

// interface table of ai.o (aimd)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(Vec3F *pos, f32, f32);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(s32 window);
    void (*unk18)(void);
    void (*unk1C)(void);
    void (*unk20)(void);
    void (*unk24)(void);
} AiInterface;

typedef struct {
    u8 pad0[0x12];
    u8 unk12;
} SceneData;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneData *unk2C;
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, s32 *);
} ScrnInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void (*unk00)(void);
    void *unk04;
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(s32);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*unk1C)(void (*)(void));
    void (*unk20)(void);
    void (*unk24)(void);
    u8 *unk28;
} GguiInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
    void *unk0C[(0x40 - 0xC) / 4];
    s32 (*unk40)(void);
    s32 (*unk44)(s16);
    void (*unk48)(s32, char *);
    void *unk4C[(0x60 - 0x4C) / 4];
    void (*unk60)(s32, s32);
    void *unk64[(0x70 - 0x64) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32, char *);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
    void *unkA0[(0xA8 - 0xA0) / 4];
    void (*unkA8)(s32, s32);
    void *unkAC[(0xB8 - 0xAC) / 4];
    s32 (*unkB8)(void);
    void *unkBC;
    s32 (*unkC0)(s16);
    void (*unkC4)(s32, char *);
    void *unkC8[(0xD4 - 0xC8) / 4];
    void (*unkD4)(s32, f32, f32, f32, s32);
    void (*unkD8)(s32, s32);
} GuiInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32, f32);
    void *unk10[(0x120 - 0x10) / 4];
    void (*unk120)(s32);
    void (*unk124)(s32);
    void (*unk128)(s32, s32, f32);
} DynInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);

extern DynInterface *D_80025C54;  // uvdyn_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern AiInterface *D_80025CAC;   // ai.o
extern GameState D_80025CF0;

Vec3F D_ufom_D00000 = { 0.0f, 0.0f, 0.0f };

static s32 D_ufom_B00000;
static UfoInterface *D_ufom_B00004;
static struct {
    Ufo *ufos[4];
    s32 count;
} D_ufom_B00008;

void func_ufom_001FC(void);
void func_ufom_00204(void);
void func_ufom_00314(void);
void func_ufom_0031C(void);

void func_ufom_00000(UfogameInterface *iface) {
    s32 cams[4];
    s32 i;

    func_800019A8(iface);
    iface->f0 = func_ufom_001FC;
    iface->unload = func_ufom_00204;
    iface->f2 = func_ufom_00314;
    D_ufom_B00004 = func_80003520('ufov');
    D_ufom_B00008.count = D_80025CF0.unk24;
    if (D_80025CF0.unk28 != 0 && D_80025C84->unk2C->unk12 != 0) {
        D_80025CAC = func_80003520('aimd');
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk04(&D_ufom_D00000, 0.0f, 0.0f);
    }
    for (i = 0; i < D_ufom_B00008.count; i++) {
        D_ufom_B00008.ufos[i] = D_ufom_B00004->create(i, &D_ufom_D00000);
        cams[i] = D_ufom_B00008.ufos[i]->unk28;
    }
    D_80025C88->unk04(D_80025CF0.unk24, cams);
    D_80025C74->unk1C(func_ufom_0031C);
    D_80025C74->unk10(0);
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk128(D_80025CF0.unk90, 0, 1.0f);
        D_80025C54->unk120(D_80025CF0.unk90);
    }
}

void func_ufom_001FC(void) {
}

void func_ufom_00204(void) {
    s32 i;

    for (i = 0; i < D_ufom_B00008.count; i++) {
        D_ufom_B00004->destroy(D_ufom_B00008.ufos[i]);
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk0C();
    }
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk0C(0, D_80025CF0.unk80);
        D_80025C54->unk124(D_80025CF0.unk90);
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk24();
    }
    D_80025CF0.unkE8 = D_ufom_B00008.ufos[0]->unk4;
}

void func_ufom_00314(void) {
}

void func_ufom_0031C(void) {
    s32 parent;
    s32 window;
    s32 camera;
    s32 test;
    s32 slider;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "ufo");
    D_80025C64->unk08(parent, window);
    camera = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(camera, "camera");
    D_80025C64->unk84(window, camera);
    test = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(test, "test");
    D_80025C64->unkA8(camera, test);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkC4(slider, "test slider");
    D_80025C64->unkD4(slider, 15.0f, 120.0f, 40.0f, 0);
    D_80025C64->unk60(test, slider);
    if (D_80025CAC != NULL) {
        D_80025CAC->unk14(window);
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(UfogameInterface *);
    s32 unk8;
} D_ufom_D0000C = { 0xC, 0, func_ufom_00000, 0 };

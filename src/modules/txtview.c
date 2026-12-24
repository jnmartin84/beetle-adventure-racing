// txtview.o: debug texture viewer, a GUI window with a texture id slider, U/V scale and colour
// sliders, drawing the chosen texture on screen (txtv)
#include "common.h"
#include "kernel.h"

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
    void (*open)(s32 arg0);
} TxtviewInterface;

typedef struct {
    u8 pad0[0x24];
    f32 value;
} GuiSlider;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*)(void));
    void *unk20[(0x28 - 0x20) / 4];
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
    void *unkC8[(0xD0 - 0xC8) / 4];
    void (*unkD0)(s32, void (*)(GuiSlider *));
    void (*unkD4)(s32, f32 min, f32 max, f32 value, f32 *var);
    void (*unkD8)(s32, s32);
} GuiInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
    void (*unk10)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x5C - 0x18) / 4];
    void (*unk5C)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

extern int sprintf(char *s, const char *fmt, ...);

extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o

static s32 D_txtv_B00000;
static s32 D_txtv_B00004; // texture shown
static s32 D_txtv_B00008; // window open
static f32 D_txtv_B0000C; // U scale
static f32 D_txtv_B00010; // V scale
static f32 D_txtv_B00014; // red
static f32 D_txtv_B00018; // green
static f32 D_txtv_B0001C; // blue
static f32 D_txtv_B00020; // alpha
static s32 D_txtv_B00028[4]; // last textures shown, still held

void func_txtv_00000(TxtviewInterface *iface);
void func_txtv_000EC(void);
void func_txtv_00118(void);
void func_txtv_00148(void);
void func_txtv_00238(s32 arg0);
void func_txtv_00298(GuiSlider *slider);
void func_txtv_00420(void);

void func_txtv_00000(TxtviewInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_txtv_000EC;
    iface->update = func_txtv_00118;
    iface->draw = func_txtv_00148;
    iface->open = func_txtv_00238;
    // as1 breaks scheduling ties by source line: the store must carry the uvFtSetCurrent line
#line 105
    D_txtv_B00004 = 0;
#line 114
    D_txtv_B00008 = 0;
    D_txtv_B0000C = D_txtv_B00010 = 1.0f;
    D_txtv_B00014 = D_txtv_B00018 = D_txtv_B0001C = D_txtv_B00020 = 1.0f;
    D_txtv_B00028[0] = D_txtv_B00028[1] = D_txtv_B00028[2] = D_txtv_B00028[3] = -1;
    uvFtAcquire('UVTX', D_txtv_B00004);
}

void func_txtv_000EC(void) {
    uvFtRelease('UVTX', D_txtv_B00004);
}

void func_txtv_00118(void) {
    if (D_txtv_B00008 == 0) {
        func_txtv_00238(0);
    }
}

void func_txtv_00148(void) {
    if (D_txtv_B00004 >= 0) {
        D_80025C34->unk0C(D_txtv_B00014, D_txtv_B00018, D_txtv_B0001C, D_txtv_B00020);
        D_80025C34->unk10(0, 0, 319, 239);
        D_80025C44->unk10(0x1A240000);
        D_80025C44->unk14(D_txtv_B00004);
        D_80025C44->unk5C(20, 200, 20, 200, 0.0f, D_txtv_B0000C, 0.0f, D_txtv_B00010);
    }
}

void func_txtv_00238(s32 arg0) {
    D_80025C74->unk1C(func_txtv_00420);
    D_80025C74->unk10(1);
    D_txtv_B00008++;
}

void func_txtv_00298(GuiSlider *slider) {
    s32 id;
    char buf[8];

    id = slider->value;
    if (D_txtv_B00004 >= 0) {
        if (D_txtv_B00028[0] > 0) {
            uvFtRelease('UVTX', D_txtv_B00028[0]);
        }
        D_txtv_B00028[0] = D_txtv_B00028[1];
        D_txtv_B00028[1] = D_txtv_B00028[2];
        D_txtv_B00028[2] = D_txtv_B00028[3];
        D_txtv_B00028[3] = D_txtv_B00004;
    }
    if (D_txtv_B00004 < id) {
        while (uvFtAcquire('UVTX', id) == NULL) {
            id++;
        }
    } else {
        while (uvFtAcquire('UVTX', id) == NULL) {
            id--;
        }
    }
    D_txtv_B00004 = id;
    sprintf(buf, "%d", D_txtv_B00004);
    D_80025C64->unkD4((s32)slider, 0, uvFtGetCount('UVTX') - 1, D_txtv_B00004, NULL);
    D_80025C64->unkC4((s32)slider, buf);
}

void func_txtv_00420(void) {
    s32 parent;
    s32 window;
    s32 panel;
    s32 row;
    s32 last;
    s32 slider;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "texture viewer");
    D_80025C64->unk08(parent, window);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "texture viewer");
    D_80025C64->unk84(window, panel);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "texture id");
    D_80025C64->unkA8(panel, row);
    last = uvFtGetCount('UVTX') - 1;
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 2);
    D_80025C64->unkD4(slider, 0.0f, last, 0.0f, NULL);
    D_80025C64->unkD0(slider, func_txtv_00298);
    D_80025C64->unkC4(slider, "0");
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "U coordinate");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 2.0f, 0.0f, &D_txtv_B0000C);
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "V coordinate");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 2.0f, 0.0f, &D_txtv_B00010);
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "red");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 1.0f, 0.0f, &D_txtv_B00014);
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "green");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 1.0f, 0.0f, &D_txtv_B00018);
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "blue");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 1.0f, 0.0f, &D_txtv_B0001C);
    D_80025C64->unk60(row, slider);

    row = D_80025C64->unk44(D_80025C64->unk40());
    D_80025C64->unk48(row, "alpha");
    D_80025C64->unkA8(panel, row);
    slider = D_80025C64->unkC0(D_80025C64->unkB8());
    D_80025C64->unkD8(slider, 0x11);
    D_80025C64->unkD4(slider, 0.0f, 1.0f, 0.0f, &D_txtv_B00020);
    D_80025C64->unk60(row, slider);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TxtviewInterface *);
} D_txtv_D00000 = { 0x10, 0, func_txtv_00000 };

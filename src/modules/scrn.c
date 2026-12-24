// scrn.o: split-screen layouts, viewports and borders (scrn)
#include "common.h"
#include "kernel.h"

typedef struct {
    s16 x0, x1, y0, y1;
} ScreenRect;

typedef struct {
    s16 count;           // viewports
    s16 nrects;          // border rectangles
    s16 border;          // also draw layout 0's rectangles
    ScreenRect views[4]; // one per player
    ScreenRect rects[4];
} ScreenLayout; // size = 0x46

typedef struct {
    s32 cams[4];
    s16 count;
    s16 layout;
    f32 r, g, b; // clear colour
} ScreenState; // size = 0x20

typedef struct {
    void (*unload)(void);
    void (*setup)(s32 layout, s32 *cams);
    void (*reset)(void);
    void (*render)(void);
    void (*clear)(void);
    s32 (*getCams)(s32 *out);
    ScreenState *state;
    s32 *noBorders;
} ScrnInterface;

typedef struct {
    u8 pad0[0xDC];
    s32 unkDC;
} GameState;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(s32 cam);
    void *unk10[(0x18 - 0x10) / 4];
    void (*unk18)(s32 cam);
    void *unk1C;
    void (*unk20)(s32 cam, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32);
} CammInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(f32, f32, f32, f32);
    void (*unk10)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x58 / 4];
    void (*unk58)(s32, s32, s32, s32);
    void *unk5C[(0x84 - 0x5C) / 4];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;


extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern CammInterface *D_80025C7C; // cam.o
extern GameState D_80025CF0;

static s32 D_scrn_B00000;
static ScreenState D_scrn_B00008;
static s32 D_scrn_B00028;

ScreenLayout D_scrn_D00000[7] = {
    { 0, 4, 0,
      { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
      { { 0, 319, 0, 15 }, { 0, 319, 222, 239 }, { 0, 21, 16, 222 }, { 296, 319, 16, 222 } } },
    { 1, 0, 1,
      { { 22, 297, 16, 223 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
      { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 2, 1, 1,
      { { 22, 297, 119, 223 }, { 22, 297, 16, 120 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
      { { 22, 297, 119, 120 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 3, 3, 1,
      { { 22, 160, 119, 223 }, { 159, 297, 119, 223 }, { 22, 160, 16, 120 }, { 0, 0, 0, 0 } },
      { { 22, 297, 119, 120 }, { 159, 160, 16, 223 }, { 159, 297, 16, 119 }, { 0, 0, 0, 0 } } },
    { 4, 2, 1,
      { { 22, 160, 119, 223 }, { 159, 297, 119, 223 }, { 22, 160, 16, 120 }, { 159, 297, 16, 120 } },
      { { 22, 297, 119, 120 }, { 159, 160, 16, 223 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 1, 1, 0,
      { { 22, 297, 119, 223 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
      { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } },
    { 1, 4, 1,
      { { 22, 297, 46, 193 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
      { { 0, 319, 0, 45 }, { 0, 319, 192, 239 }, { 0, 21, 0, 239 }, { 296, 319, 0, 239 } } },
};

void func_scrn_00094(void);
void func_scrn_0009C(s32 layout, s32 *cams);
void func_scrn_001DC(void);
void func_scrn_001E8(ScreenLayout *l);
void func_scrn_0027C(void);
void func_scrn_00398(void);
s32 func_scrn_00474(s32 *out);

void func_scrn_00000(ScrnInterface *iface) {
    uvFtSetCurrent(iface);
    iface->getCams = func_scrn_00474;
    iface->unload = func_scrn_00094;
    iface->setup = func_scrn_0009C;
    iface->reset = func_scrn_001DC;
    iface->render = func_scrn_0027C;
    iface->clear = func_scrn_00398;
    iface->state = &D_scrn_B00008;
    iface->noBorders = &D_scrn_B00028;
    D_scrn_B00008.layout = 0;
    D_scrn_B00008.r = 0.0f;
    D_scrn_B00008.g = 0.0f;
    D_scrn_B00008.b = 0.0f;
}

void func_scrn_00094(void) {
}

void func_scrn_0009C(s32 layout, s32 *cams) {
    ScreenLayout *l;
    s32 i;
    s32 cam;

    D_scrn_B00008.layout = layout;
    l = &D_scrn_D00000[D_scrn_B00008.layout];
    D_scrn_B00008.count = 0;
    for (i = 0; i < l->count; i++) {
        cam = cams[i];
        D_scrn_B00008.cams[i] = cam;
        if (cam == 0) {
            break;
        }
        D_80025C7C->unk20(cam, 2, l->views[i].x0, 3, l->views[i].x1, 5, l->views[i].y0, 4,
                          l->views[i].y1, 1, (l->count >= 2) ? 1 : 0, 0);
        D_scrn_B00008.count++;
    }
}

void func_scrn_001DC(void) {
    D_scrn_B00008.layout = 0;
}

void func_scrn_001E8(ScreenLayout *l) {
    s32 i;

    if (D_scrn_B00028 == 0) {
        for (i = 0; i < l->nrects; i++) {
            D_80025C34->unk10(l->rects[i].x0, l->rects[i].y0, l->rects[i].x1, l->rects[i].y1);
        }
    }
}

void func_scrn_0027C(void) {
    s32 i;

    for (i = 0; i < D_scrn_B00008.count; i++) {
        D_80025C7C->unkC(D_scrn_B00008.cams[i]);
        if (D_80025CF0.unkDC != 0) {
            D_80025C34->unkC(1.0f, 1.0f, 1.0f, 1.0f);
            D_80025C34->unk10(0, 0, 320, 240);
        } else {
            D_80025C7C->unk18(D_scrn_B00008.cams[i]);
        }
    }
}

void func_scrn_00398(void) {
    ScreenLayout *l;
    s32 h;
    s32 w;

    l =&D_scrn_D00000[D_scrn_B00008.layout];
    D_80025C34->unkC(D_scrn_B00008.r, D_scrn_B00008.g, D_scrn_B00008.b, 1.0f);
    w = D_80025C08->unk88();
    h = D_80025C08->unk84();
    D_80025C08->unk58(0, w, 0, h);
    if (l->border != 0) {
        func_scrn_001E8(&D_scrn_D00000[0]);
    }
    func_scrn_001E8(l);
}

s32 func_scrn_00474(s32 *out) {
    s32 i;

    for (i = 0; i < D_scrn_B00008.count; i++) {
        out[i] = D_scrn_B00008.cams[i];
    }
    return D_scrn_B00008.count;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ScrnInterface *);
} D_scrn_D001EC = { 0x20, 0, func_scrn_00000 };

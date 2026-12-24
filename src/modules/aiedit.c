// aiedit.o: AI path editor: free cameras per player that fly along the track's AI path, with a GUI
// window for the camera and path settings (aied)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec3F pos;
    /* 0x1C */ u8 pad1C[0x28 - 0x1C];
    /* 0x28 */ s16 *channel;
} UfoView;

typedef struct {
    /* 0x00 */ s32 port;
    /* 0x04 */ Vec3F pos;
    /* 0x10 */ f32 dist;
    /* 0x14 */ f32 yaw;
    /* 0x18 */ f32 pitch;
    /* 0x1C */ s16 *channel;
} EditCam; // size = 0x20

typedef struct {
    /* 0x00 */ UfoView *views[4];
    /* 0x10 */ EditCam cams[4];
    /* 0x90 */ s32 count;
    /* 0x94 */ s32 mode; // 1: follow the cars
    /* 0x98 */ f32 curSeg;
    /* 0x9C */ s32 numSegs; // in the path
    /* 0xA0 */ s32 segs; // shown
    /* 0xA4 */ f32 updRate;
    /* 0xA8 */ f32 moveRate;
    /* 0xAC */ f32 rate;
    /* 0xB0 */ f32 farPlane;
} AiEdit;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} AieditInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // players
    /* 0x28 */ u8 pad28[0x80 - 0x28];
    /* 0x80 */ f32 unk80; // frame time
} GameState;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*unk0C)(s32 port, s32 axis);
    s32 (*unk10)(s32 port, s32 button);
    void *unk14;
    s32 (*unk18)(s32 port, s32 button);
} ContInterface;

// interface table of uvenv_rom.o (UENV)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32 env, ...);
    void *unk0C[(0x24 - 0xC) / 4];
    s32 (*unk24)(s32);
} UenvInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *mtx, f32 angle, s32 axis);
    void (*translate)(Mtx4F *mtx, f32 x, f32 y, f32 z);
} FmtxInterface;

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
} GuiInterface;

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
    void *unk00[0x20 / 4];
    void (*unk20)(s16 *channel, s32 prop, ...);
    void *unk24;
    void (*unk28)(s16 *channel, Mtx4F *mtx);
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x60 / 4];
    f32 (*unk60)(f32 angle);
    void *unk64[(0x104 - 0x64) / 4];
    void (*unk104)(s32 panel, char *name, s32 flags, f32 min, f32 max, void *var, s32 *out);
    void *unk108;
    void (*unk10C)(s32 panel, char *name, void (*)(s32));
} MiscInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*unk04)(s32 count, s16 **channels);
} ScrnInterface;

// interface table of ufoview (ufov)
typedef struct {
    void *unk00;
    UfoView *(*unk04)(s32 player, Vec3F *offset);
    void (*unk08)(UfoView *view);
} UfovInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32, s32 seg, s32 count);
    void *unk18;
    void (*unk1C)(void);
    void (*unk20)(void);
    void *unk24;
    s32 (*unk28)(void);
    void (*unk2C)(Vec3F *out, s32 seg);
    void (*unk30)(s32 seg, s32 count, f32 rate);
} TdtaInterface;

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern ContInterface *D_80025BE8; // uvcont_rom.o
extern UenvInterface *D_80025BF8; // uvenv_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScrnInterface *D_80025C88; // scrn.o
extern TdtaInterface *D_80025CB0; // tdata.o
extern GameState D_80025CF0;

Vec3F D_aied_D00000 = { 0.0f, 0.0f, 50.0f };

static s32 D_aied_B00000;
static UfovInterface *D_aied_B00004;
static AiEdit D_aied_B00008;

void func_aied_0022C(void);
void func_aied_00234(EditCam *c);
void func_aied_0084C(void);
void func_aied_0093C(void);
void func_aied_00944(s32 arg0);
void func_aied_0098C(s32 ch);
void func_aied_009E4(void);
void func_aied_00D6C(s32 arg0);
void func_aied_00D9C(s32 arg0);

void func_aied_00000(AieditInterface *iface) {
    s16 *channels[4];
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_aied_0022C;
    iface->update = func_aied_0084C;
    iface->draw = func_aied_0093C;
    D_aied_B00004 = uvModuleGet('ufov');
    D_aied_B00008.count = D_80025CF0.unk24;
    for (i = 0; i < D_aied_B00008.count; i++) {
        D_aied_B00008.views[i] = D_aied_B00004->unk04(i, &D_aied_D00000);
        channels[i] = D_aied_B00008.views[i]->channel;
        D_aied_B00008.cams[i].port = i;
        D_aied_B00008.cams[i].pos = D_aied_B00008.views[i]->pos;
        D_aied_B00008.cams[i].dist = 100.0f;
        D_aied_B00008.cams[i].yaw = 0.0f;
        D_aied_B00008.cams[i].pitch = 0.0f;
        D_aied_B00008.cams[i].channel = channels[i];
        func_aied_0098C(*channels[i]);
    }
    D_80025C88->unk04(D_80025CF0.unk24, channels);
    D_aied_B00008.numSegs = D_80025CB0->unk28();
    if (D_aied_B00008.numSegs >= 5) {
        D_aied_B00008.segs = 4;
    } else {
        D_aied_B00008.segs = D_aied_B00008.numSegs;
    }
    D_aied_B00008.rate = 0.0f;
    D_aied_B00008.updRate = 10.0f;
    D_aied_B00008.moveRate = 50.0f;
    D_aied_B00008.farPlane = 500.0f;
    D_aied_B00008.curSeg = 1.0f;
    D_80025C74->unk1C(func_aied_009E4);
    D_80025C74->unk10(0);
}

void func_aied_0022C(void) {
}

#define SIGN(x) (((x) >= 0) ? 1 : -1)
#define ABS(x) (((x) > 0) ? (x) : -(x))

void func_aied_00234(EditCam *c) {
    Mtx4F m;
    Vec3F pos;
    s32 port;
    f32 dx;
    f32 dy;
    f32 ax;
    f32 ay;

    port = c->port;
    D_80025BF8->unk08(D_80025BF8->unk24(0), 7, D_aied_B00008.farPlane, 13, 1, 3, 0.0f, 0.0f, 2, 0.0f, 0.0f, 0);
    D_80025C7C->unk20(D_aied_B00008.cams[0].channel, 7, D_aied_B00008.farPlane, 0);
    D_aied_B00008.rate = 0.0f;
    if (D_80025BE8->unk18(port, 8)) {
        D_aied_B00008.curSeg += 1.0f;
    }
    if (D_80025BE8->unk18(port, 4)) {
        D_aied_B00008.curSeg -= 1.0f;
    }
    if (!D_80025C74->unk24()) {
        dx = D_80025BE8->unk0C(port, 0);
        dx *= SIGN(dx) * dx * D_80025CF0.unk80;
        dy = D_80025BE8->unk0C(port, 1);
        dy *= SIGN(dy) * dy * D_80025CF0.unk80;
        if (D_80025BE8->unk10(port, 0x10)) {
            c->yaw += dx;
            c->yaw = D_80025C80->unk60(c->yaw);
            c->pitch += dy;
            c->pitch = D_80025C80->unk60(c->pitch);
            if (c->pitch > 0.0f) {
                c->pitch = 0.0f;
            }
            dx = dy = 0.0f;
        }
        ax = ABS(2.0f * dx);
        ay = ABS(dy);
        if (ay < ax) {
            dy = 0;
        } else {
            dx = 0;
        }
        D_aied_B00008.rate = dx * D_aied_B00008.updRate;
        D_aied_B00008.curSeg += dy * D_aied_B00008.moveRate;
    }
    if (D_aied_B00008.curSeg < 1.0f) {
        D_aied_B00008.curSeg = 1.0f;
    } else if (D_aied_B00008.numSegs - 2 < D_aied_B00008.curSeg) {
        D_aied_B00008.curSeg = D_aied_B00008.numSegs - 2;
    }
    if (D_80025BE8->unk18(port, 1)) {
        D_aied_B00008.segs++;
    }
    if (D_80025BE8->unk18(port, 2)) {
        D_aied_B00008.segs--;
    }
    if (D_aied_B00008.segs < 2) {
        D_aied_B00008.segs = 2;
    } else if (D_aied_B00008.segs > 40) {
        D_aied_B00008.segs = 40;
    }
    D_80025CB0->unk2C(&pos, D_aied_B00008.curSeg);
    c->pos.x = pos.x;
    c->pos.y = pos.y;
    c->pos.z = pos.z;
    if (D_80025BE8->unk10(port, 0x4000)) {
        c->dist += 30.0f * D_80025CF0.unk80;
    }
    if (D_80025BE8->unk10(port, 0x8000)) {
        c->dist -= 30.0f * D_80025CF0.unk80;
    }
    D_80025BFC->setIdentity(&m);
    D_80025BFC->rotate(&m, -1.5707963f, 'x');
    D_80025BFC->rotate(&m, -c->yaw, 'y');
    D_80025BFC->rotate(&m, -c->pitch, 'x');
    *(Vec3F *)m.m[3] = c->pos;
    D_80025BFC->translate(&m, 0.0f, -c->dist, 0.0f);
    D_80025C7C->unk28(c->channel, &m);
}

void func_aied_0084C(void) {
    s32 i;

    for (i = 0; i < D_aied_B00008.count; i++) {
        if (D_aied_B00008.mode == 1) {
            D_aied_B00004->unk08(D_aied_B00008.views[i]);
        } else {
            func_aied_00234(&D_aied_B00008.cams[i]);
        }
    }
    if (D_80025CB0 != NULL && D_aied_B00008.rate != 0.0f) {
        D_80025CB0->unk30(D_aied_B00008.curSeg, D_aied_B00008.segs, D_aied_B00008.rate);
    }
}

void func_aied_0093C(void) {
}

void func_aied_00944(s32 arg0) {
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk14(arg0, D_aied_B00008.curSeg, D_aied_B00008.segs);
    }
}

void func_aied_0098C(s32 ch) {
    s32 cb;

    D_80025BDC->unk04(ch, 6, &cb, 0);
    D_80025BE0->unk10(cb, func_aied_00944, 0, 200);
}

void func_aied_009E4(void) {
    s32 parent;
    s32 window;
    s32 out[2];
    s32 panel;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "a i   e d i t");
    D_80025C64->unk08(parent, window);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "camera");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "mode", 0x12, 0.0f, 1.0f, &D_aied_B00008.mode, out);
    D_80025C80->unk104(panel, "farplane", 0x11, 0.0f, 10000.0f, &D_aied_B00008.farPlane, out);
    if (D_80025CB0 != NULL) {
        panel = D_80025C64->unk98(D_80025C64->unk94());
        D_80025C64->unk9C(panel, "ai");
        D_80025C64->unk84(window, panel);
        D_80025C80->unk104(panel, "curseg", 0x11, 1.0f, D_aied_B00008.numSegs - 2, &D_aied_B00008.curSeg, out);
        D_80025C80->unk104(panel, "nsegs", 0x12, 2.0f,
                           (D_aied_B00008.numSegs - 1 < 40) ? D_aied_B00008.numSegs - 1 : 40,
                           &D_aied_B00008.segs, out);
        D_80025C80->unk104(panel, "updrate", 0x11, 0.01f, 100.0f, &D_aied_B00008.updRate, out);
        D_80025C80->unk104(panel, "moverate", 0x11, 1.0f, 1000.0f, &D_aied_B00008.moveRate, out);
        D_80025C80->unk10C(panel, "save", func_aied_00D6C);
        D_80025C80->unk10C(panel, "load", func_aied_00D9C);
    }
}

void func_aied_00D6C(s32 arg0) {
    D_80025CB0->unk1C();
}

void func_aied_00D9C(s32 arg0) {
    D_80025CB0->unk20();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(AieditInterface *);
} D_aied_D0000C = { 0xC, 0, func_aied_00000 };

// replay.o: race replays (rply): records the controller input of one or two players into the game
// state's replay buffer (run-length coded, with each frame's time), plays it back into the
// controller module, answers controller queries from the recorded state, and drives the replay
// camera from camera zones; replays can be saved to and loaded from the development host
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    Vec3F v;
    f32 w;
} Mtx4FRow;

typedef union {
    f32 m[4][4];
    Mtx4FRow row[4];
} Mtx4F;

typedef struct {
    /* 0x00 */ s8 x;
    /* 0x01 */ s8 y;
    /* 0x02 */ u16 buttons;
} ReplayInput; // size = 0x4

typedef struct {
    /* 0x0000 */ s32 count;      // input entries used
    /* 0x0004 */ s32 countSaved; // entries in the recording
    /* 0x0008 */ s32 frame;      // frames used
    /* 0x000C */ s32 frameSaved; // frames in the recording
    /* 0x0010 */ u8 repeat[3600]; // frames each entry lasts, minus one
    /* 0x0E20 */ ReplayInput inputs[2][1800];
    /* 0x4660 */ u8 frameTimes[9900]; // frame times in milliseconds
} Replay;

typedef struct {
    /* 0x000 */ u8 pad0[0x24];
    /* 0x024 */ s32 unk24; // players
    /* 0x028 */ u8 pad28[0x54];
    /* 0x07C */ f32 unk7C;
    /* 0x080 */ f32 unk80; // frame time
    /* 0x084 */ u8 pad84[0x2];
    /* 0x086 */ s16 unk86;
    /* 0x088 */ u8 pad88[0x14];
    /* 0x09C */ s16 unk9C; // replay state
    /* 0x09E */ u8 pad9E[0x6];
    /* 0x0A4 */ s32 unkA4;
    /* 0x0A8 */ u8 padA8[0xE8];
    /* 0x190 */ Replay replay;
} GameState;

// camera zone: inside the sphere the replay camera sits at pos, looking along dir
typedef struct CamZone {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ Vec3F dir;
    /* 0x18 */ f32 angle;
    /* 0x1C */ f32 radiusSq;
    /* 0x20 */ struct CamZone *next;
} CamZone; // size = 0x24

// no-camera zone
typedef struct NoCamZone {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ f32 radiusSq;
    /* 0x10 */ struct NoCamZone *next;
} NoCamZone; // size = 0x14

typedef struct {
    s32 button;
    s32 prevButton;
    f32 stick[3];
} ReplayController; // size = 0x14

typedef struct {
    s16 unk0;
    s16 unk2;
    f32 unk4;
    f32 unk8;
    s16 unkC;
} TrackPos; // size = 0x10

typedef struct {
    u8 pad0[0x34];
    s32 unk34;
    u8 pad38[0x388 - 0x38];
    Vec3F unk388;
} Car;

typedef struct {
    u8 pad0[0x4];
    f32 unk4;
    f32 unk8;
} CarMotion;

typedef struct {
    Mtx4F unk0;
    u8 pad40[0x4];
    f32 unk44;
    f32 unk48;
    f32 unk4C;
    u8 pad50[0x4];
    u8 unk54[0x1E8 - 0x54];
    Car *unk1E8;
    u8 pad1EC[0x214 - 0x1EC];
    CarMotion *unk214;
} Camera;

// the interface table this module fills (COMM header size 0x44)
typedef struct {
    void (*unload)(void);
    void (*addCamZone)(f32 x, f32 y, f32 z, f32 radius, f32 dx, f32 dy, f32 dz, f32 angle);
    void (*addNoCamZone)(f32 x, f32 y, f32 z, f32 radius);
    void (*setPause)(s32 pause);
    void (*start)(void);
    void (*stop)(void);
    void (*update)(void);
    s32 (*buttonPress)(s32 idx, s32 button);
    s32 (*getButton)(s32 idx);
    s32 (*getPrevButton)(s32 idx);
    s32 (*buttonCheck)(s32 idx, s32 mask);
    f32 (*getStick)(s32 idx, s32 axis);
    s32 (*camera)(Camera *cam);
    void (*addGui)(s32 parent);
    void (*save)(Replay *r);
    void (*load)(Replay *r);
    u8 *camMode;
} RplyInterface;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*getStick)(s32 idx, s32 axis);
    void *unk10;
    s32 (*getButton)(s32 idx);
    void *unk18[(0x24 - 0x18) / 4];
    void (*getInput)(s32 idx, u16 *button, s8 *x, s8 *y);
    void (*setInput)(s32 idx, u16 prevButton, u16 button, u8 x, s8 y);
    void *unk2C[(0x6C - 0x2C) / 4];
    void (*unk6C)(void);
} ContInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void (*unk00)(void);
    void (*set)(Vec3F *v, f32 x, f32 y, f32 z);
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    void *unk0C[(0x18 - 0xC) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *vd, Vec3F *va);
    void *unk20;
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk28[(0x34 - 0x28) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
} FvecInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *m);
} FmtxInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrt)(f32 x);
    void *unk08[(0x30 - 0x8) / 4];
    void (*seed)(s32 seed);
} MathInterface;

// interface table of uvtexanim_rom.o (TANM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unkC)(void *out, s32, s32, s32);
} TanmInterface;

// interface table of uvtseq_rom.o (TSEQ)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk8)(s32, s32, s32, s32);
} TseqInterface;

// interface table of uvfx_rom.o (FXFX)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, s32, s32, s32);
} FxfxInterface;

// file interface of the development host (misc.o slot 0xF0)
typedef struct {
    void *unk00;
    s32 (*write)(s32 fd, void *buf, s32 n);
    s32 (*read)(s32 fd, void *buf, s32 n);
    s32 (*open)(char *name, s32 flags, s32 mode);
    s32 (*close)(s32 fd);
} HostIO;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x8 / 4];
    f32 (*unk8)(f32, f32, f32);
    void *unk0C[(0x34 - 0xC) / 4];
    f32 (*unk34)(f32);
    void *unk38[(0xF0 - 0x38) / 4];
    HostIO *(*hostIO)(void);
    void *unkF4[(0x104 - 0xF4) / 4];
    void (*addSlider)(s32 win, char *name, s32 flags, f32 min, f32 max, f32 *value, s32);
    void *unk108[(0x11C - 0x108) / 4];
    void (*seed)(s32 seed);
} MiscInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x84 / 4];
    void (*unk84)(s32 parent, s32 win);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32 win, char *name);
} UguiInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*unk4)(void *, f32);
} GrphInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(Camera *cam, s32);
    void *unk14[(0x24 - 0x14) / 4];
    void (*unk24)(Camera *cam, f32);
    void (*unk28)(Camera *cam, Mtx4F *m);
} CammInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    char *unk2C;
} ScenInterface;

// interface table of tdata.o (tdta)
typedef struct {
    s32 unk0[5];
} TdtaResult; // size = 0x14

typedef struct {
    void *unk00[0x8 / 4];
    void (*unk8)(TrackPos *pos, f32 dist, s32);
    TdtaResult (*unkC)(TrackPos *pos, Vec3F *out, s32);
} TdtaInterface;

extern void uvFtSetCurrent(void *iface);
extern void *_uvMemAllocAlign8(s32 size);
extern int sprintf(char *buf, const char *fmt, ...);

extern ContInterface *D_80025BE8; // uvcont_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern TseqInterface *D_80025C3C; // uvtseq_rom.o
extern FxfxInterface *D_80025C40; // uvfx_rom.o
extern TanmInterface *D_80025C48; // uvtexanim_rom.o
extern UguiInterface *D_80025C64; // uvgui_rom.o
extern GrphInterface *D_80025C68; // uvgrph_rom.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern TdtaInterface *D_80025CB0; // tdata.o
extern GameState D_80025CF0;

static s32 D_rply_B00000;
static u8 D_rply_B00004; // camera mode: 0 zone, 1 track, 2 none
static ReplayController D_rply_B00008[4];
static TrackPos D_rply_B00058;
static u8 D_rply_B00068; // players

f32 D_rply_D00000 = 14.0f; // offset
f32 D_rply_D00004 = 2.0f;  // height
f32 D_rply_D00008 = 6.0f;  // dist track
f32 D_rply_D0000C = 0.0f;
CamZone *D_rply_D00010 = NULL;
NoCamZone *D_rply_D00014 = NULL;
s32 D_rply_D00018 = 0;
u8 D_rply_D0001C = 1; // start a new entry
u8 D_rply_D00020 = 0; // buffer full
s32 D_rply_D00024 = 0; // frames left in the current entry
u8 D_rply_D00028 = 0; // running
u8 D_rply_D0002C = 0; // paused

void func_rply_0017C(void);
void func_rply_0018C(f32 x, f32 y, f32 z, f32 radius, f32 dx, f32 dy, f32 dz, f32 angle);
void func_rply_00230(f32 x, f32 y, f32 z, f32 radius);
void func_rply_002A8(s32 pause);
void func_rply_002B4(void);
void func_rply_0031C(void);
void func_rply_00328(void);
void func_rply_00748(Replay *r);
void func_rply_0097C(Replay *r);
void func_rply_00C50(Replay *r);
void func_rply_00D84(Replay *r);
s32 func_rply_00F2C(s32 idx, s32 button);
s32 func_rply_00F78(s32 idx);
s32 func_rply_00F94(s32 idx);
s32 func_rply_00FB0(s32 idx, s32 mask);
f32 func_rply_00FE8(s32 idx, s32 axis);
s32 func_rply_0100C(Camera *cam);
CamZone *func_rply_0148C(Vec3F *pos, Vec3F *dir, f32 *dist);
s32 func_rply_0162C(Vec3F *pos);
void func_rply_016E8(s32 parent);
void func_rply_01840(Replay *r);
void func_rply_01968(Replay *r);

void func_rply_00000(RplyInterface *iface) {
    s32 i;
    s32 j;

    uvFtSetCurrent(iface);
    iface->unload = func_rply_0017C;
    iface->buttonCheck = func_rply_00FB0;
    iface->addCamZone = func_rply_0018C;
    iface->getStick = func_rply_00FE8;
    iface->addNoCamZone = func_rply_00230;
    iface->camera = func_rply_0100C;
    iface->setPause = func_rply_002A8;
    iface->addGui = func_rply_016E8;
    iface->start = func_rply_002B4;
    iface->save = func_rply_01840;
    iface->stop = func_rply_0031C;
    iface->load = func_rply_01968;
    iface->update = func_rply_00328;
    iface->buttonPress = func_rply_00F2C;
    iface->getButton = func_rply_00F78;
    iface->getPrevButton = func_rply_00F94;
    iface->camMode = &D_rply_B00004;
    if (D_80025CF0.unk9C == 2) {
        D_80025CF0.unk9C = 0;
    }
    D_rply_B00058.unk0 = 0;
    D_rply_B00058.unk2 = 0;
    D_rply_B00058.unkC = 0;
    D_rply_B00058.unk8 = 0.0f;
    D_rply_B00058.unk4 = 0.0f;
    D_rply_B00068 = D_80025CF0.unk24;
    D_rply_B00004 = 0;
    for (i = 0; i < 4; i++) {
        D_rply_B00008[i].prevButton = 0;
        D_rply_B00008[i].button = 0;
        for (j = 0; j < 3; j++) {
            D_rply_B00008[i].stick[j] = 0.0f;
        }
    }
}

void func_rply_0017C(void) {
}

void func_rply_00184(void) {
}

void func_rply_0018C(f32 x, f32 y, f32 z, f32 radius, f32 dx, f32 dy, f32 dz, f32 angle) {
    CamZone *zone;

    zone = _uvMemAllocAlign8(sizeof(CamZone));
    D_80025C04->set(&zone->pos, x, y, z);
    D_80025C04->set(&zone->dir, dx, dy, dz);
    zone->angle = angle;
    zone->radiusSq = radius * radius;
    zone->next = D_rply_D00010;
    D_rply_D00010 = zone;
}

void func_rply_00230(f32 x, f32 y, f32 z, f32 radius) {
    NoCamZone *zone;

    zone = _uvMemAllocAlign8(sizeof(NoCamZone));
    D_80025C04->set(&zone->pos, x, y, z);
    zone->radiusSq = radius * radius;
    zone->next = D_rply_D00014;
    D_rply_D00014 = zone;
}

void func_rply_002A8(s32 pause) {
    D_rply_D0002C = pause;
}

void func_rply_002B4(void) {
    D_80025CF0.replay.count = 0;
    D_80025CF0.replay.frame = 0;
    D_80025CF0.unk7C = 0.0f;
    D_80025C2C->seed(12345);
    D_80025C80->seed(12345);
    D_rply_D00028 = 1;
}

void func_rply_0031C(void) {
    D_rply_D00028 = 0;
}

void func_rply_00328(void) {
    s32 countSaved;
    s32 frameSaved;
    s32 i;
    s32 j;
    u8 tanm0[0x1C];
    u8 tanm1[0x1C];
    u8 tanm2[0x1C];

    countSaved = D_80025CF0.replay.count;
    frameSaved = D_80025CF0.replay.frame;
    for (i = 0; i < 4; i++) {
        D_rply_B00008[i].prevButton = D_rply_B00008[i].button;
        D_rply_B00008[i].button = D_80025BE8->getButton(i);
        for (j = 0; j < 3; j++) {
            D_rply_B00008[i].stick[j] = D_80025BE8->getStick(i, j);
        }
    }
    if (D_rply_D0002C != 0 && D_80025CF0.unk86 == 0) {
        D_80025CF0.unk86 = 1;
        D_80025C48->unkC(tanm0, 1, 1, 0);
        D_80025C3C->unk8(0, 6, 1, 0);
        D_80025C40->unk10(1, 21, 1, 0);
        D_80025BE8->unk6C();
    } else if (D_rply_D0002C == 0 && D_80025CF0.unk86 != 0) {
        D_80025CF0.unk86 = 0;
        D_80025C48->unkC(tanm1, 1, 0, 0);
        D_80025C3C->unk8(0, 6, 0, 0);
        D_80025C40->unk10(1, 21, 0, 0);
    }
    if (D_80025CF0.unk86 == 0 && D_rply_D00028 != 0) {
        if (D_80025CF0.unk9C == 2 && D_80025CF0.unkA4 != 2) {
            D_rply_D0002C = 1;
            D_80025CF0.unk86 = 1;
            D_80025C48->unkC(tanm2, 1, 1, 0);
            D_80025C3C->unk8(0, 6, 1, 0);
            D_80025C40->unk10(1, 21, 1, 0);
        } else if (D_rply_B00068 >= 3) {
            D_rply_D00028 = 0;
            D_80025CF0.unk9C = 0;
            D_rply_D00020 = 1;
        } else if (D_80025CF0.unk9C == 1) {
            if (D_rply_B00068 == 1) {
                func_rply_00C50(&D_80025CF0.replay);
            } else {
                func_rply_00D84(&D_80025CF0.replay);
            }
            if (frameSaved == D_80025CF0.replay.frameSaved) {
                D_80025CF0.unk9C = 2;
            }
            if (countSaved == D_80025CF0.replay.countSaved && D_rply_D00024 == 0) {
                D_80025CF0.unk9C = 2;
            }
            D_80025CF0.replay.frame++;
        } else if (D_rply_D00020 == 0) {
            if (D_80025CF0.replay.frame == 9900) {
                D_rply_D00020 = 1;
                return;
            }
            if (D_rply_B00068 == 1) {
                if (D_80025CF0.replay.count == 3600) {
                    D_rply_D00020 = 1;
                    return;
                }
                func_rply_00748(&D_80025CF0.replay);
            } else {
                if (D_80025CF0.replay.count == 1800) {
                    D_rply_D00020 = 1;
                    return;
                }
                func_rply_0097C(&D_80025CF0.replay);
            }
            D_80025CF0.replay.frameSaved = frameSaved;
            D_80025CF0.replay.countSaved = countSaved;
            D_80025CF0.replay.frame++;
        }
    }
}

void func_rply_00748(Replay *r) {
    s32 count;
    s32 frame;
    ReplayInput *in;
    u8 *rep;
    s8 x;
    s8 y;
    u16 buttons;
    s32 changed;

    count = r->count;
    frame = r->frame;
    in = &r->inputs[0][count];
    rep = &r->repeat[count];
    if (D_80025CF0.unk80 > 0.255f) {
        r->frameTimes[frame] = 255;
    } else {
        r->frameTimes[frame] = D_80025CF0.unk80 * 1000.0f;
    }
    if (r->frameTimes[frame] <= 0) {
        r->frameTimes[frame] = 1;
    }
    D_80025BE8->getInput(0, &buttons, &x, &y);
    buttons &= 0xEFFF;
    changed = FALSE;
    if (D_rply_D0001C == 0) {
        if (in->buttons == buttons && x == in->x && y == in->y) {
            if (++*rep == 255) {
                *rep = 254;
                changed = TRUE;
            }
        } else {
            changed = TRUE;
        }
    } else {
        in->buttons = buttons;
        in->x = x;
        in->y = y;
        *rep = 0;
        D_rply_D0001C = 0;
    }
    if (changed) {
        if (++r->count == 3600) {
            D_rply_D00020 = 1;
            return;
        }
        in++;
        rep++;
        in->buttons = buttons;
        in->x = x;
        in->y = y;
        *rep = 0;
    }
}

void func_rply_0097C(Replay *r) {
    s32 count;
    s32 frame;
    ReplayInput *in0;
    ReplayInput *in1;
    u8 *rep;
    s8 x[2];
    s8 y[2];
    u16 buttons[2];
    s32 changed;

    count = r->count;
    frame = r->frame;
    in0 = &r->inputs[0][count];
    in1 = &r->inputs[1][count];
    rep = &r->repeat[count];
    if (D_80025CF0.unk80 > 0.255f) {
        r->frameTimes[frame] = 255;
    } else {
        r->frameTimes[frame] = D_80025CF0.unk80 * 1000.0f;
    }
    if (r->frameTimes[frame] <= 0) {
        r->frameTimes[frame] = 1;
    }
    D_80025BE8->getInput(0, &buttons[0], &x[0], &y[0]);
    D_80025BE8->getInput(1, &buttons[1], &x[1], &y[1]);
    buttons[0] &= 0xEFFF;
    buttons[1] &= 0xEFFF;
    changed = FALSE;
    if (D_rply_D0001C == 0) {
        if (in0->buttons == buttons[0] && in1->buttons == buttons[1] && in0->x == x[0] &&
            in1->x == x[1] && in0->y == y[0] && in1->y == y[1]) {
            if (++*rep == 255) {
                *rep = 254;
                changed = TRUE;
            }
        } else {
            changed = TRUE;
        }
    } else {
        in0->buttons = buttons[0];
        in0->x = x[0];
        in0->y = y[0];
        in1->buttons = buttons[1];
        in1->x = x[1];
        in1->y = y[1];
        *rep = 0;
        D_rply_D0001C = 0;
    }
    if (changed) {
        if (++r->count == 1800) {
            D_rply_D00020 = 1;
            return;
        }
        in0++;
        in1++;
        rep++;
        in0->buttons = buttons[0];
        in0->x = x[0];
        in0->y = y[0];
        in1->buttons = buttons[1];
        in1->x = x[1];
        in1->y = y[1];
        *rep = 0;
    }
}

// The zero terms `r->countSaved * 0` (a load times zero, which emits nothing) keep each arm's
// own `in` computation: without them the `+ 0xE20` moves to the join, and with only the frame-0
// arm spelled differently the arms' `r + count * 4` becomes a register of its own. The frame-0
// store and `in` share one line, which orders the assembler's schedule as in the ROM.
void func_rply_00C50(Replay *r) {
    ReplayInput *in;
    u8 *rep;
    s32 frame;
    s32 count;
    u16 prev;
    u16 buttons;
    s8 x;
    s8 y;

    count = r->count;
    frame = r->frame;
    rep = &r->repeat[count];
    if (frame != 0) {
        if (D_rply_D00024 == *rep) {
            in = &r->inputs[0][count + r->countSaved * 0];
            prev = in[-1].buttons;
        } else {
            in = &r->inputs[0][count + r->countSaved * 0];
            prev = in->buttons;
        }
        D_rply_D00024--;
    } else {
        prev = 0;
        D_rply_D00024 = *rep - 1; in = &r->inputs[0][count];
    }
    buttons = in->buttons;
    x = in->x;
    y = in->y;
    if (D_rply_D00024 < 0) {
        r->count++;
        rep++;
        D_rply_D00024 = *rep;
    }
    D_80025CF0.unk80 = r->frameTimes[frame] / 1000.0f;
    D_80025BE8->setInput(0, prev, buttons, x, y);
}

// The same form as func_rply_00C50; the empty block before the decrement adds one block to the
// ranges live across it, which puts `r + count * 4` before `in0` and `in1` and `rep` before the
// loaded D_rply_D00024 in the register allocator's order (the ROM's v0, v1, a0 and a2, a3).
void func_rply_00D84(Replay *r) {
    ReplayInput *in0;
    ReplayInput *in1;
    u8 *rep;
    s32 frame;
    s32 count;
    u16 prev[2];
    u16 buttons[2];
    u8 x[2];
    s8 y[2];

    count = r->count;
    frame = r->frame;
    rep = &r->repeat[count];
    if (frame != 0) {
        if (D_rply_D00024 == *rep) {
            in0 = &r->inputs[0][count + r->countSaved * 0];
            in1 = &r->inputs[1][count + r->countSaved * 0];
            prev[0] = in0[-1].buttons;
            prev[1] = in1[-1].buttons;
        } else {
            in0 = &r->inputs[0][count + r->countSaved * 0];
            in1 = &r->inputs[1][count + r->countSaved * 0];
            prev[0] = in0->buttons;
            prev[1] = in1->buttons;
        }
        do {
        } while (0);
        D_rply_D00024--;
    } else {
        prev[0] = 0;
        prev[1] = 0;
        D_rply_D00024 = *rep - 1; in0 = &r->inputs[0][count]; in1 = &r->inputs[1][count];
    }
    buttons[0] = in0->buttons;
    buttons[1] = in1->buttons;
    x[0] = in0->x;
    x[1] = in1->x;
    y[0] = in0->y;
    y[1] = in1->y;
    if (D_rply_D00024 < 0) {
        r->count++;
        rep++;
        D_rply_D00024 = *rep;
    }
    D_80025CF0.unk80 = r->frameTimes[frame] / 1000.0f;
    D_80025BE8->setInput(0, prev[0], buttons[0], x[0], y[0]);
    D_80025BE8->setInput(1, prev[1], buttons[1], x[1], y[1]);
}

s32 func_rply_00F2C(s32 idx, s32 button) {
    if ((D_rply_B00008[idx].button & button) && !(D_rply_B00008[idx].prevButton & button)) {
        return 1;
    }
    return 0;
}

s32 func_rply_00F78(s32 idx) {
    return D_rply_B00008[idx].button;
}

s32 func_rply_00F94(s32 idx) {
    return D_rply_B00008[idx].prevButton;
}

s32 func_rply_00FB0(s32 idx, s32 mask) {
    return (D_rply_B00008[idx].button & mask) ? 1 : 0;
}

f32 func_rply_00FE8(s32 idx, s32 axis) {
    return D_rply_B00008[idx].stick[axis];
}

s32 func_rply_0100C(Camera *cam) {
    Car *car;
    CarMotion *motion;
    TrackPos pos;
    Mtx4F m;
    CamZone *zone;
    s32 mode;
    f32 speed;
    s32 pad;
    f32 zoom;
    f32 dist;

    if (D_rply_D00018 > 0) {
        D_rply_D00018--;
    } else {
        D_rply_D00018 = 0;
    }
    car = cam->unk1E8;
    motion = cam->unk214;
    D_80025BFC->identity(&m);
    if (D_80025CB0 == NULL || func_rply_0162C(&car->unk388) != 0) {
        if (D_rply_B00004 != 2) {
            D_rply_B00004 = 2;
            D_rply_D00018 = 0;
            D_80025C7C->unk10(cam, -1);
        }
        return 0;
    }
    zone = func_rply_0148C(&car->unk388, &m.row[1].v, &dist);
    if (zone == NULL) {
        mode = 0;
        if (D_rply_D00018 != 0) {
            if (D_rply_B00004 == 2) {
                mode = 1;
            } else if (D_rply_B00004 == 1) {
                mode = 2;
            }
        }
        speed = (motion->unk8 > 0.0f) ? motion->unk8 : -motion->unk8;
        if ((speed > 2.0f && mode == 0) || mode == 1) {
            if (D_rply_B00004 != 2) {
                D_rply_B00004 = 2;
                D_rply_D00018 = 30;
                D_80025C7C->unk10(cam, -1);
            }
            return 0;
        }
        if (D_rply_B00004 != 1) {
            D_rply_B00004 = 1;
            D_rply_D00018 = 30;
            D_rply_D0000C = motion->unk4;
            D_80025C7C->unk24(cam, 1.0f);
        } else {
            D_rply_D0000C = D_80025C80->unk8(motion->unk4, D_rply_D0000C, D_rply_D00008);
        }
        D_80025CB0->unk8(&D_rply_B00058, D_rply_D0000C - D_rply_B00058.unk4, 0);
        pos = D_rply_B00058;
        D_80025CB0->unk8(&pos, D_rply_D00000, 0);
        D_80025CB0->unkC(&pos, &m.row[3].v, 0);
        m.row[3].v.z += D_rply_D00004;
        D_80025C04->sub(&m.row[1].v, &car->unk388, &m.row[3].v);
        D_80025C04->normal(&m.row[1].v, &m.row[1].v);
    } else {
        D_rply_B00004 = 0;
        D_rply_D00018 = 0;
        D_80025C04->copy(&m.row[3].v, &zone->pos);
        if (dist < cam->unk44) {
            dist = cam->unk44;
        } else if (cam->unk48 < dist) {
            dist = cam->unk48;
        }
        cam->unk4C = dist;
        zoom = D_80025C68->unk4(cam->unk54, cam->unk4C);
        D_80025C7C->unk24(cam, zoom);
    }
    car->unk34 = 1;
    D_80025C04->cross(&m.row[0].v, &m.row[1].v, &m.row[2].v);
    D_80025C04->normal(&m.row[0].v, &m.row[0].v);
    D_80025C04->cross(&m.row[2].v, &m.row[0].v, &m.row[1].v);
    D_80025C04->normal(&m.row[2].v, &m.row[2].v);
    D_80025C7C->unk28(cam, &m);
    return 1;
}

CamZone *func_rply_0148C(Vec3F *pos, Vec3F *dir, f32 *dist) {
    Vec3F d;
    f32 lenSq;
    f32 len;
    CamZone *zone;

    for (zone = D_rply_D00010; zone != NULL; zone = zone->next) {
        D_80025C04->sub(&d, pos, &zone->pos);
        lenSq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (lenSq < zone->radiusSq) {
            len = D_80025C2C->sqrt(lenSq);
            if (len > 0.0f) {
                d.x /= len;
                d.y /= len;
                d.z /= len;
            }
            if (D_80025C80->unk34(D_80025C04->dot(&zone->dir, &d)) < zone->angle) {
                *dir = d;
                *dist = len;
                return zone;
            }
        }
    }
    return NULL;
}

s32 func_rply_0162C(Vec3F *pos) {
    NoCamZone *zone;
    Vec3F d;
    f32 lenSq;
    s32 pad;

    for (zone = D_rply_D00014; zone != NULL; zone = zone->next) {
        D_80025C04->sub(&d, pos, &zone->pos);
        lenSq = d.x * d.x + d.y * d.y + d.z * d.z;
        if (lenSq < zone->radiusSq) {
            return 1;
        }
    }
    return 0;
}

void func_rply_016E8(s32 parent) {
    s32 win;

    win = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(win, "replay");
    D_80025C64->unk84(parent, win);
    D_80025C80->addSlider(win, "dist track", 0x11, 0.0f, 100.0f, &D_rply_D00008, 0);
    D_80025C80->addSlider(win, "offset", 0x11, -50.0f, 50.0f, &D_rply_D00000, 0);
    D_80025C80->addSlider(win, "height", 0x11, -50.0f, 50.0f, &D_rply_D00004, 0);
}

void func_rply_01840(Replay *r) {
    HostIO *io;
    u8 version;
    char name[128];
    s32 fd;

    io = D_80025C80->hostIO();
    version = 2;
    sprintf(name, "%s%4.4s.REPLAY", "$WORKAREA/data/src/replaydata/", D_80025C84->unk2C + 4);
    fd = io->open(name, 0x301, 0666);
    if (fd >= 0) {
        io->write(fd, &version, 1);
        io->write(fd, &r->countSaved, 4);
        io->write(fd, &r->frameSaved, 4);
        io->write(fd, r->repeat, r->countSaved);
        io->write(fd, r->inputs, r->countSaved * 4);
        io->write(fd, r->frameTimes, r->frameSaved);
        io->close(fd);
    }
}

void func_rply_01968(Replay *r) {
    HostIO *io;
    u8 version;
    char name[128];
    s32 fd;

    io = D_80025C80->hostIO();
    sprintf(name, "%s%4.4s.REPLAY", "$WORKAREA/data/src/replaydata/", D_80025C84->unk2C + 4);
    fd = io->open(name, 0, 0666);
    if (fd >= 0) {
        io->read(fd, &version, 1);
        if (version != 2) {
            io->close(fd);
            return;
        }
        r->count = 0;
        r->frame = 0;
        io->read(fd, &r->countSaved, 4);
        io->read(fd, &r->frameSaved, 4);
        io->read(fd, r->repeat, r->countSaved);
        io->read(fd, r->inputs, r->countSaved * 4);
        io->read(fd, r->frameTimes, r->frameSaved);
        io->close(fd);
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(RplyInterface *);
} D_rply_D00030 = { 0x44, 0, func_rply_00000 };

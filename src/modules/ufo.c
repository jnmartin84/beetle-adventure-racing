// ufo.o: free-flying UFO camera object for the UFO test mode (ufov)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec3F pos;
    /* 0x1C */ f32 yaw;
    /* 0x20 */ f32 pitch;
    /* 0x24 */ f32 roll;
    /* 0x28 */ s32 cam;
    /* 0x2C */ s32 port;
    /* 0x30 */ f32 unk30;
} Ufo; // size = 0x34

typedef struct {
    void (*f0)(void);
    Ufo *(*create)(s32 port, Vec3F *pos);
    void (*update)(Ufo *ufo);
} UfoInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x80];
    /* 0x80 */ f32 unk80; // frame time
} GameState;

// interface table of uvcont_rom.o (CONT)
typedef struct {
    void *unk00[0xC / 4];
    f32 (*stick)(s32 port, s32 axis);
    s32 (*button)(s32 port, s32 mask);
} ContInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*setIdentity)(Mtx4F *mtx);
    void (*unk20)(void);
    void (*unk24)(Mtx4F *mtx);
    void (*rotate)(Mtx4F *mtx, f32 angle, s32 axis);
    void (*translate)(Mtx4F *mtx, f32 x, f32 y, f32 z);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x1C / 4];
    void (*copy)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of cam.o (camm)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(void);
    void *unk08[(0x28 - 0x8) / 4];
    void (*setMatrix)(s32 cam, Mtx4F *mtx);
} CamInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x60 / 4];
    f32 (*wrapAngle)(f32 angle);
} MiscInterface;

// interface table of tdata.o (tdta)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(Ufo *ufo, f32, Vec3F *pos);
    void (*unk0C)(void);
    void (*unk10)(Ufo *ufo);
} TdataInterface;

extern void func_800019A8(void *iface);
extern void *_uvMemAllocAlign8(s32 size);
extern void uvMemSet(void *vAddr, u8 value, u32 nbytes);

extern ContInterface *D_80025BE8;  // uvcont_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern CamInterface *D_80025C7C;   // cam.o
extern MiscInterface *D_80025C80;  // misc.o
extern TdataInterface *D_80025CB0; // tdata.o
extern GameState D_80025CF0;

s32 D_ufov_D00000 = 0;
s32 D_ufov_D00004 = 0;

static u8 D_ufov_B00000[0x20];

void func_ufov_00058(void);
Ufo *func_ufov_00060(s32 port, Vec3F *pos);
void func_ufov_00138(Ufo *ufo);

void func_ufov_00000(void) {
}

void func_ufov_00008(void) {
}

void func_ufov_00010(UfoInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_ufov_00058;
    iface->create = func_ufov_00060;
    iface->update = func_ufov_00138;
}

void func_ufov_00058(void) {
}

Ufo *func_ufov_00060(s32 port, Vec3F *pos) {
    Ufo *ufo;

    ufo = _uvMemAllocAlign8(sizeof(Ufo));
    uvMemSet(ufo, 0, sizeof(Ufo));
    ufo->port = port;
    ufo->yaw = 0.0f;
    ufo->pitch = 0.0f;
    ufo->roll = 0.0f;
    ufo->pos = *pos;
    ufo->unk30 = 0.0f;
    ufo->cam = D_80025C7C->create();
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk10(ufo);
        D_80025CB0->unk08(ufo, 0.0f, pos);
    }
    return ufo;
}

void func_ufov_00138(Ufo *ufo) {
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dt;
    f32 yaw;
    f32 pitch;
    f32 speed;
    Mtx4F mtx;
    s32 port;

    speed = 20.0f;
    port = ufo->port;
    dt = D_80025CF0.unk80;
    D_80025BFC->setIdentity(&mtx);
    if (D_80025BE8->button(port, 0x2000)) {
        speed *= speed;
    }
    if (D_80025BE8->button(port, 0x20)) {
        speed *= 40.0f;
    }
    speed *= dt;
    yaw = D_80025BE8->stick(port, 0);
    yaw *= 2.0f * (yaw * (yaw >= 0.0f ? 1 : -1) * D_80025CF0.unk80);
    pitch = D_80025BE8->stick(port, 1);
    pitch *= 2.0f * (pitch * (pitch >= 0.0f ? 1 : -1) * D_80025CF0.unk80);
    ufo->yaw -= yaw;
    ufo->pitch -= pitch;
    ufo->yaw = D_80025C80->wrapAngle(ufo->yaw);
    ufo->pitch = D_80025C80->wrapAngle(ufo->pitch);
    D_80025BFC->rotate(&mtx, ufo->yaw, 'z');
    D_80025BFC->rotate(&mtx, ufo->pitch, 'x');
    if (D_80025BE8->button(port, 0x4000)) {
        dy = -1.0f;
    } else if (D_80025BE8->button(port, 0x8000)) {
        dy = 1.0f;
    } else {
        dy = 0.0f;
    }
    if (D_80025BE8->button(port, 2)) {
        dx = -1.0f;
    } else if (D_80025BE8->button(port, 1)) {
        dx = 1.0f;
    } else {
        dx = 0.0f;
    }
    if (D_80025BE8->button(port, 8)) {
        dz = 1.0f;
    } else if (D_80025BE8->button(port, 4)) {
        dz = -1.0f;
    } else {
        dz = 0.0f;
    }
    dx *= speed;
    dy *= speed;
    dz *= speed;
    D_80025BFC->translate(&mtx, dx, dy, dz);
    mtx.m[3][0] += ufo->pos.x;
    mtx.m[3][1] += ufo->pos.y;
    mtx.m[3][2] += ufo->pos.z;
    D_80025C04->copy(&ufo->pos, (Vec3F *)mtx.m[3]);
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk08(ufo, 0.0f, &ufo->pos);
    }
    D_80025BE8->button(port, 0x20);
    if (D_80025BE8->button(port, 0x20)) {
        D_80025BFC->unk24(&mtx);
    }
    D_80025C7C->setMatrix(ufo->cam, &mtx);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(UfoInterface *);
} D_ufov_D00008 = { 0xC, 0, func_ufov_00010 };

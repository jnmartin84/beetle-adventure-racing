// expl.o: explosions (expl)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    s32 fx; // particle effect, -1 when unused
    Vec3F pos;
    f32 radius;
} Explosion; // size = 0x14

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

typedef struct {
    void (*unload)(void);
    void (*spawn)(Vec3F *pos, f32 radius);
    void (*update)(void);
    s32 (*nearest)(Vec3F *pos, f32 *dist);
} ExplInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x3C / 4];
    void (*unk3C)(f32 r, f32 g, f32 b, f32 a);
} GmgrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    s32 (*unk08)(s32);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*props)(s32 fx, ...);
    void (*get)(s32 fx, s32 prop, void *out, s32);
    void (*unk1C)(void);
    void (*unk20)(void);
    void (*unk24)(void);
    void (*unk28)(s32 fx);
} UpfxInterface;

// interface table of snd.o (sndm)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(SoundHandle *handle, s32, s32, f32 volume, f32);
    void *unk0C[(0x48 - 0x0C) / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x70 - 0x4C) / 4];
    void (*unk70)(SoundHandle *handle);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *handle);
} SndInterface;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);

extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern UpfxInterface *D_80025C70; // uvpfx_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern s32 D_80025D14;

static u8 D_expl_B00000[8];
static Explosion D_expl_B00008[20];
static SoundHandle D_expl_B00198;

void func_expl_000AC(void);
void func_expl_0011C(Vec3F *pos, f32 radius);
void func_expl_002D0(void);
s32 func_expl_00370(Vec3F *pos, f32 *dist);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the 'UVPX' tag load after
// the second table address, so the acquisition carries the second store's line (the first #line);
// the second #line restores the real numbering.
void func_expl_00000(ExplInterface *iface) {
    s32 i;

    func_800019A8(iface);
    iface->unload = func_expl_000AC;
    iface->spawn = func_expl_0011C;
    iface->update = func_expl_002D0;
    iface->nearest = func_expl_00370;
#line 92
    uvFtAcquire('UVPX', 3);
#line 98
    for (i = 0; i < 20; i++) {
        D_expl_B00008[i].fx = -1;
    }
    D_80025C78->unkCC(&D_expl_B00198);
}

void func_expl_000AC(void) {
    D_80025C78->unk70(&D_expl_B00198);
}

void func_expl_000E0(void) {
    D_80025C08->unk3C(1.0f, 1.0f, 1.0f, 1.0f);
}

void func_expl_0011C(Vec3F *pos, f32 radius) {
    Explosion *e;
    s32 i;

    for (i = 0; i < 20; i++) {
        e = &D_expl_B00008[i];
        if (e->fx < 0) {
            break;
        }
    }
    if (i == 20) {
        return;
    }
    e->fx = D_80025C70->unk08(3);
    if (e->fx < 0) {
        return;
    }
    e->radius = radius;
    e->pos.x = pos->x;
    e->pos.y = pos->y;
    e->pos.z = pos->z;
    pos = &e->pos;
    D_80025C70->props(e->fx, 0x1010, pos->x, pos->y, pos->z, 0x1003, radius, radius, radius, 0x1028,
                      func_expl_000E0, 0, 0x1026, (D_80025D14 >= 2) ? 1 : 0, 0);
    D_80025C70->unk28(e->fx);
    D_80025C78->unk08(&D_expl_B00198, 0x3E, 0x7FFF, D_80025C78->unk48(), 1.0f);
}

void func_expl_002D0(void) {
    s32 i;
    Explosion *e;
    s32 state;

    for (i = 0; i < 20; i++) {
        e = &D_expl_B00008[i];
        if (e->fx < 0) {
            continue;
        }
        D_80025C70->get(e->fx, 0x1011, &state, 0);
        if (state == 0) {
            e->fx = -1;
        }
    }
}

s32 func_expl_00370(Vec3F *pos, f32 *dist) {
    Explosion *e;
    Explosion *end;
    s32 found;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d;
    f32 len;

    found = 0;
    *dist = 0.0f;
    for (e = D_expl_B00008, end = &D_expl_B00008[20]; e != end; e++) {
        if (e->fx >= 0) {
            dx = pos->x - e->pos.x;
            dy = pos->y - e->pos.y;
            dz = pos->z - e->pos.z;
            len = D_80025C2C->sqrtF(dx * dx + dy * dy + dz * dz);
            if (len < e->radius) {
                d = 0.0f;
            } else {
                d = len - e->radius;
            }
            if (found) {
                if (d < *dist) {
                    *dist = d;
                }
            } else {
                *dist = d;
            }
            found = 1;
        }
    }
    return found;
}

struct {
    s32 unk0;
    void (*entry)(ExplInterface *);
    s32 unk8;
    s32 unkC;
} D_expl_D00000 = { 0x100000, func_expl_00000, 0, 0 };

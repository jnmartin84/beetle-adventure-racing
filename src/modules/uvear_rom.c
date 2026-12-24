// uvear_rom.o: engine audio listeners ("ears", AEAR): a pool of listeners, each with a position,
// a facing direction and a velocity that is either set directly or derived from the position
// change between updates; func_AEAR_0077C picks the listener nearest to a point. New in Beetle
// (Pilotwings 64 has a single listener in its audio code).
#include "common.h"

typedef union {
    float m[4][4];
} Mtx4F;

typedef struct {
    union {
        struct { f32 x, y, z; };
        f32 f[3];
    };
} Vec3F;

typedef struct {
    Vec3F pos;     // 0x00
    Vec3F dir;     // 0x0C
    Vec3F lastPos; // 0x18
    Vec3F lastDir; // 0x24
    Vec3F vel;     // 0x30
    f32 unk3C;
    f64 lastTime;  // 0x40: -1.0 until the first update
} Ear; // size 0x48

// FVEC module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[6];
    void (*copy)(Vec3F* dst, Vec3F* src);
    void* unk20[5];
    void (*sub)(Vec3F* dst, Vec3F* a, Vec3F* b);
    void (*scale)(Vec3F* dst, Vec3F* src, f32 s);
} FvecInterface;

// interface table this module fills (COMM header size 0x28)
typedef struct {
    void (*unk00)(void);
    void (*setPos)(u16, Vec3F);
    void (*getPos)(u16, Vec3F*);
    void (*setDir)(u16, Vec3F);
    void (*getDir)(u16, Vec3F*);
    void (*setMatrix)(u16, Mtx4F*);
    void (*setVel)(u16, Vec3F);
    void (*getVel)(u16, Vec3F*);
    void (*update)(u16);
    s32 (*nearest)(s32, Vec3F*);
} AearInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern u16* uvParamGet(s32 id);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);
extern void uvClkReset(s32 clkId);
extern f64 uvClkGetSec(s32 clkId);

static u16 D_AEAR_B00000;          // listener count
static Ear* D_AEAR_B00004;         // listeners
static f64 D_AEAR_B00008;          // time of the last update
static s32 D_AEAR_B00010[4];       // derive the velocity from the position change
static FvecInterface* D_AEAR_B00020;

void func_AEAR_0018C(void);
void func_AEAR_001BC(u16 id);
void func_AEAR_00230(u16 id, Vec3F pos);
void func_AEAR_00290(u16 id, Vec3F* pos);
void func_AEAR_002E0(u16 id, Vec3F dir);
void func_AEAR_00340(u16 id, Vec3F* dir);
void func_AEAR_00390(u16 id, Mtx4F* m);
void func_AEAR_00424(u16 id, Vec3F vel);
void func_AEAR_00494(u16 id, Vec3F* vel);
void func_AEAR_004E4(u16 id);
f32 func_AEAR_006D4(Vec3F* a, Vec3F* b);
s32 func_AEAR_0077C(s32 count, Vec3F* pos);

// IDO's assembler breaks scheduling ties by source line: the argument of uvParamGet(5) lands in
// the ROM's slot (after the third table store) only when the call carries that store's line; the
// second #line restores real numbering.
void func_AEAR_00000(AearInterface* iface) {
    u16* cfg;
    u16 i;

    uvFtSetCurrent(iface);
    iface->unk00 = func_AEAR_0018C;
    iface->setPos = func_AEAR_00230;
    iface->getPos = func_AEAR_00290;
    iface->setDir = func_AEAR_002E0;
    iface->getDir = func_AEAR_00340;
    iface->setMatrix = func_AEAR_00390;
    iface->setVel = func_AEAR_00424;
    iface->getVel = func_AEAR_00494;
    iface->update = func_AEAR_004E4;
    iface->nearest = func_AEAR_0077C;
#line 90
    cfg = uvParamGet(5);
#line 101
    if (cfg == NULL) {
        D_AEAR_B00000 = 4;
    } else if (*cfg != 0) {
        D_AEAR_B00000 = *cfg;
    } else {
        D_AEAR_B00000 = 4;
    }
    D_AEAR_B00004 = _uvMemAllocAlign8(D_AEAR_B00000 * sizeof(Ear));
    for (i = 0; i < D_AEAR_B00000; i++) {
        func_AEAR_001BC(i);
        D_AEAR_B00010[i] = 1;
    }
    uvClkReset(0x6A);
    D_AEAR_B00008 = uvClkGetSec(0x6A);
    D_AEAR_B00020 = uvModuleGet('FVEC');
}

void func_AEAR_0018C(void) {
    _uvMemFree(D_AEAR_B00004);
    uvModuleRelease('FVEC');
}

void func_AEAR_001BC(u16 id) {
    Ear* ear = &D_AEAR_B00004[id];

    ear->pos.x = 0.0f;
    ear->pos.y = 0.0f;
    ear->pos.z = 0.0f;
    ear->dir.x = 0.0f;
    ear->dir.y = 0.0f;
    ear->dir.z = 0.0f;
    ear->lastPos.x = 0.0f;
    ear->lastPos.y = 0.0f;
    ear->lastPos.z = 0.0f;
    ear->lastDir.x = 0.0f;
    ear->lastDir.y = 0.0f;
    ear->lastDir.z = 0.0f;
    ear->vel.x = 0.0f;
    ear->vel.y = 0.0f;
    ear->vel.z = 0.0f;
    ear->lastTime = -1.0;
}

void func_AEAR_00230(u16 id, Vec3F pos) {
    if (id < D_AEAR_B00000) {
        D_AEAR_B00004[id].pos = pos;
    }
}

void func_AEAR_00290(u16 id, Vec3F* pos) {
    if (id < D_AEAR_B00000) {
        *pos = D_AEAR_B00004[id].pos;
    }
}

void func_AEAR_002E0(u16 id, Vec3F dir) {
    if (id < D_AEAR_B00000) {
        D_AEAR_B00004[id].dir = dir;
    }
}

void func_AEAR_00340(u16 id, Vec3F* dir) {
    if (id < D_AEAR_B00000) {
        *dir = D_AEAR_B00004[id].dir;
    }
}

void func_AEAR_00390(u16 id, Mtx4F* m) {
    if (id < D_AEAR_B00000) {
        D_AEAR_B00004[id].dir.x = m->m[0][0];
        D_AEAR_B00004[id].dir.y = m->m[0][1];
        D_AEAR_B00004[id].dir.z = m->m[0][2];
        D_AEAR_B00004[id].pos.x = m->m[3][0];
        D_AEAR_B00004[id].pos.y = m->m[3][1];
        D_AEAR_B00004[id].pos.z = m->m[3][2];
    }
}

void func_AEAR_00424(u16 id, Vec3F vel) {
    if (id < D_AEAR_B00000) {
        D_AEAR_B00010[id] = 0;
        D_AEAR_B00004[id].vel = vel;
    }
}

void func_AEAR_00494(u16 id, Vec3F* vel) {
    if (id < D_AEAR_B00000) {
        *vel = D_AEAR_B00004[id].vel;
    }
}

void func_AEAR_004E4(u16 id) {
    Vec3F pos;
    Vec3F dir;
    Vec3F vel;
    f32 dt;

    if (id < D_AEAR_B00000) {
        D_AEAR_B00008 = uvClkGetSec(0x6A);
        if (D_AEAR_B00008 != D_AEAR_B00004[id].lastTime) {
            D_AEAR_B00020->copy(&pos, &D_AEAR_B00004[id].pos);
            D_AEAR_B00020->copy(&dir, &D_AEAR_B00004[id].dir);
            if (D_AEAR_B00010[id] != 0) {
                dt = D_AEAR_B00008 - D_AEAR_B00004[id].lastTime;
                D_AEAR_B00020->sub(&vel, &pos, &D_AEAR_B00004[id].lastPos);
                D_AEAR_B00020->scale(&vel, &vel, 1.0f / dt);
            } else {
                D_AEAR_B00020->copy(&vel, &D_AEAR_B00004[id].vel);
            }
            D_AEAR_B00020->copy(&D_AEAR_B00004[id].lastPos, &pos);
            D_AEAR_B00020->copy(&D_AEAR_B00004[id].lastDir, &dir);
            D_AEAR_B00020->copy(&D_AEAR_B00004[id].vel, &vel);
            D_AEAR_B00004[id].lastTime = D_AEAR_B00008;
        }
    }
}

// largest per-axis distance between two points
f32 func_AEAR_006D4(Vec3F* a, Vec3F* b) {
    f32 d;
    f32 max;

    max = (b->x < a->x) ? a->x - b->x : -(a->x - b->x);
    d = (b->y < a->y) ? a->y - b->y : -(a->y - b->y);
    if (!(d < max)) {
        max = d;
    }
    d = (b->z < a->z) ? a->z - b->z : -(a->z - b->z);
    if (!(d < max)) {
        max = d;
    }
    return max;
}

// index of the listener nearest to pos, among the first count
s32 func_AEAR_0077C(s32 count, Vec3F* pos) {
    s32 i;
    s32 best;
    f32 bestDist;
    f32 d;

    bestDist = 200000.0f;
    best = 0;
    for (i = 0; i < count; i++) {
        d = func_AEAR_006D4(pos, &D_AEAR_B00004[i].pos);
        if (d < bestDist) {
            bestDist = d;
            best = i;
        }
    }
    return best;
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(AearInterface*);
} D_AEAR_D00000 = { 0x28, 0, func_AEAR_00000 };

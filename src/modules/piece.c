// piece.o: shattering objects into pieces that fly apart, spin, bounce on the ground and expire
// (piec)
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// one flying piece: one part of a copy of the shattered object's model
typedef struct {
    /* 0x00 */ u32 unk0; // 0xFFFF when unused
    /* 0x04 */ s32 part;
    /* 0x08 */ s32 obj; // 0xFFFF when unused
    /* 0x0C */ f32 scale;
    /* 0x10 */ f32 life;
    /* 0x14 */ f32 height;
    /* 0x18 */ f32 minHeight;
    /* 0x1C */ Vec3F vel;
    /* 0x28 */ Vec3F spin;
    /* 0x34 */ u8 unk34;
} Piece; // size = 0x38

// the pieces of one shattered object
typedef struct {
    /* 0x00 */ Piece *pieces;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 drag;
    /* 0x0C */ f32 ground;
    /* 0x10 */ u8 active;
    /* 0x11 */ u8 dropOut; // remove a piece once it falls below its minimum height
    /* 0x12 */ u8 mode;
    /* 0x13 */ u8 fastest;
    /* 0x14 */ s32 frames;
    /* 0x18 */ f32 maxSpeed;
    /* 0x1C */ f32 time;
} PieceSet; // size = 0x20

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    s32 (*shatter)(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel);
    void (*props)(s32 unused, ...);
    s32 (*shatterTerrain)(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel);
} PieceInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x7C];
    /* 0x7C */ f32 unk7C; // current time
    /* 0x80 */ f32 unk80; // frame time
} GameState;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void *unk18;
    void (*unk1C)(s32 obj, s32 prop, ...);
    void (*unk20)(s32 obj, s32 prop, ...);
    void (*unk24)(s32 obj, s32 part, Mtx4F *m);
    void (*unk28)(s32 obj, s32 part, Mtx4F *m);
    void (*unk2C)(s32 obj, s32 flags);
    void *unk30[(0x3C - 0x30) / 4];
    s32 (*unk3C)(void);
    void (*unk40)(s32 obj);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x28 - 0x10) / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void *unk2C;
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    f32 (*length)(Vec3F *v);
    void *unk10[(0x1C - 0x10) / 4];
    void (*copy)(Vec3F *vd, Vec3F *va);
    void *unk20[(0x38 - 0x20) / 4];
    void (*scale)(Vec3F *vd, Vec3F *va, f32 s);
} FvecInterface;

// interface table of uvmodel_rom.o (MODL)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32 model, s32 what, ...);
    void *unk1C[(0x34 - 0x1C) / 4];
    void (*unk34)(void);
    Mtx4F *(*unk38)(void);
    void (*unk3C)(Mtx4F *m);
    void (*unk40)(void);
} ModlInterface;

// what uvterra_rom.o's slot 0xA4 returns for a terrain object
typedef struct {
    /* 0x00 */ u16 model;
    /* 0x02 */ u8 pad2[0x14 - 0x2];
    /* 0x14 */ f32 floor;
    /* 0x18 */ u8 pad18[0x1C - 0x18];
    /* 0x1C */ u32 unk1C;
    /* 0x20 */ u8 pad20[0x40 - 0x20];
    /* 0x40 */ s32 flags;
} TerrObject;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x80 / 4];
    void (*unk80)(s32 obj, s32 part, Mtx4F *m);
    void *unk84;
    void (*unk88)(s32 obj, s32 model);
    void *unk8C[(0xA4 - 0x8C) / 4];
    TerrObject *(*unkA4)(s32 obj);
} TerrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*randF)(void);
} MathInterface;

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern ModlInterface *D_80025C10; // uvmodel_rom.o
extern TerrInterface *D_80025C1C; // uvterra_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern GameState D_80025CF0;

s32 D_piec_D00000 = 1;     // property 1: pieces drop out below their minimum height
s32 D_piec_D00004 = 0;     // property 2: bounce on the shattered object's floor
s32 D_piec_D00008 = 1;     // property 5: mode
f32 D_piec_D0000C = 10.0f; // property 3: life
f32 D_piec_D00010 = -9.8f; // property 6: gravity
f32 D_piec_D00014 = 0.0f;  // property 4: drag

static s32 D_piec_B00000[2];
static PieceSet D_piec_B00008[5];
static Piece D_piec_B000A8[32];
static s32 D_piec_B007A8[2];

void func_piec_000CC(PieceSet *set, s32 idx);
void func_piec_00F48(void);
void func_piec_00F50(s32 unused, ...);
s32 func_piec_01104(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel);

// pad is an unused named word: the ROM's frame is 0x28 bytes with the set spilled above the
// oldest set.
PieceSet *func_piec_00000(s32 count) {
    s32 pad;
    PieceSet *set;
    PieceSet *oldest;
    s32 i;

    oldest = D_piec_B00008;
    for (i = 0; i < 5; i++) {
        set = D_piec_B00008 + i;
        if (set->active == 0) {
            break;
        }
        if (set->time < oldest->time) {
            oldest = set;
        }
    }
    if (i == 5) {
        func_piec_000CC(oldest, 0);
        set = oldest;
    }
    set->time = D_80025CF0.unk7C;
    set->count = count;
    set->active = count;
    set->pieces = _uvMemAlloc(count * sizeof(Piece), 4);
    if (0) {
        _uvDebugPrintf("  sys_create: with %d pieces at 0x%x\n", count, set);
    }
    return set;
}

// pad0 and pad1 are unused named words (the ROM's frame is 0x30 bytes). The ROM compares the
// sentinel held in a register as the first operand; only a local holding it does that here.
void func_piec_000CC(PieceSet *set, s32 idx) {
    s32 pad0;
    s32 pad1;
    Piece *p;
    s32 obj;
    s32 i;
    Piece *q;
    s32 none;

    none = 0xFFFF;
    p = &set->pieces[idx];
    obj = p->obj;
    if (0) {
        _uvDebugPrintf("  in sys_pieceremove [%d] oid = 0x%x\n", idx, obj);
    }
    if (none != obj) {
        if ((p->unk34 == 1 && p->part == 2) || p->unk34 == 0) {
            D_80025BEC->unk40(obj);
            for (i = 0; i < set->count; i++) {
                if (i != idx) {
                    q = &set->pieces[i];
                    if (q->obj == p->obj) {
                        q->obj = 0xFFFF;
                        q->unk0 = 0xFFFF;
                        set->active--;
                    }
                }
            }
        }
    }
    p->unk0 = 0xFFFF;
    p->obj = 0xFFFF;
    if (--set->active == 0) {
        _uvMemFree(set->pieces);
    }
    if (0) {
        _uvDebugPrintf("exiting remove\n");
    }
}

// d is declared after the matrix and holds both the time step of a piece and its depth below the
// ground, as in the ROM's frame and float registers.
void func_piec_001F4(PieceSet *set) {
    f32 dt;
    f32 yaw;
    s32 i;
    Piece *p;
    Mtx4F m;
    f32 d;

    dt = D_80025CF0.unk80;
    for (i = 0; i < set->count; i++) {
        p = &set->pieces[i];
        if (p->obj == 0xFFFF) {
            continue;
        }
        if (i == 0 && set->mode == 3) {
            D_80025BEC->unk20(p->obj, 7, &yaw, 0);
            D_80025BEC->unk1C(p->obj, 7, (f64)(set->maxSpeed * dt + yaw), 0);
        }
        if (set->drag != 0.0f) {
            if (p->vel.x > 0.0f) {
                p->vel.x -= set->drag * dt;
            } else {
                p->vel.x += set->drag * dt;
            }
            if (p->vel.y > 0.0f) {
                p->vel.y -= set->drag * dt;
            } else {
                p->vel.y += set->drag * dt;
            }
            if (p->vel.z > 0.0f) {
                p->vel.z -= set->drag * dt;
            } else {
                p->vel.z += set->drag * dt;
            }
        }
        p->vel.z += dt * D_piec_D00010;
        D_80025BEC->unk28(p->obj, p->part, &m);
        if (p->unk34 == 0 && i != 0) {
            d = dt / p->scale;
        } else {
            d = dt;
        }
        m.m[3][0] += p->vel.x * d;
        m.m[3][1] += p->vel.y * d;
        m.m[3][2] += p->vel.z * d;
        p->height += p->vel.z * dt;
        if (set->ground != 2140143616.0f) {
            if (i == 0) {
                d = m.m[3][2] - set->ground;
            } else {
                d = m.m[3][2] * p->scale - set->ground;
            }
            if (d < 0.0f) {
                if (i > 0) {
                    d /= p->scale;
                }
                m.m[3][2] += -1.5f * d;
                p->spin.x *= -0.8f;
                p->spin.y *= -0.8f;
                if (p->vel.z < 0.0f) {
                    p->vel.z *= -0.5f;
                }
                p->vel.x *= 0.5f;
                p->vel.y *= 0.5f;
                p->spin.z *= 0.5f;
                if (i == set->fastest) {
                    set->maxSpeed *= 0.5f;
                }
            }
        }
        D_80025BFC->rotate(&m, p->spin.x * dt, 'x');
        D_80025BFC->rotate(&m, p->spin.y * dt, 'y');
        D_80025BFC->rotate(&m, p->spin.z * dt, 'z');
        D_80025BEC->unk24(p->obj, p->part, &m);
        p->life -= dt;
        if (p->life <= 0.0f) {
            func_piec_000CC(set, i);
        }
        if (set->dropOut && p->height < p->minHeight) {
            func_piec_000CC(set, i);
        }
    }
    set->frames++;
}

void func_piec_00670(void) {
    s32 i;

    if (0) {
        _uvDebugPrintf("=== in update ====\n");
    }
    for (i = 0; i < 5; i++) {
        if (D_piec_B00008[i].active != 0) {
            func_piec_001F4(D_piec_B00008 + i);
        }
    }
    if (0) {
        _uvDebugPrintf("exiting update\n");
    }
}

// The frame (0x138 bytes, the loop's offset spilled at sp+0x7C) needs exactly these named locals in
// this order; the z spin jitter reuses sy (a separate sz moved the spill 4 bytes lower).
void func_piec_006E0(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, f32 floor) {
    PieceSet *set;
    Piece *p;
    s32 count;
    s32 prev;
    s32 i;
    s32 parent;
    s32 j;
    f32 scale;
    s32 n;
    f32 ground;
    f32 inv;
    Vec3F dir;
    Vec3F rnd;
    Vec3F center;
    f32 len;
    f32 rx;
    f32 ry;
    Vec3F base;
    Mtx4F m;
    f32 rz;
    f32 sx;
    f32 sy;

    ground = 0.0f;
    D_80025C10->unk18(model, 4, &count, 9, &scale, 0);
    set = func_piec_00000(count);
    if (set == NULL) {
        return;
    }
    D_80025BEC->unk2C(obj, 0x82);
    D_80025BEC->unk1C(obj, 3, 0, 0);
    if (vel != NULL) {
        D_80025C04->copy(&base, vel);
    } else {
        base.x = base.y = base.z = 0.0f;
    }
    D_80025C04->length(&base);
    inv = 1.0f / scale;
    D_80025C10->unk34();
    prev = -1;
    for (i = 0; i < count; i++) {
        p = &set->pieces[i];
        p->obj = obj;
        D_80025C10->unk18(model, 7, i, &parent, 0);
        if (prev >= parent) {
            n = prev - parent + 1;
        } else {
            n = 0;
        }
        prev = parent;
        for (j = 0; j < n; j++) {
            D_80025C10->unk40();
        }
        D_80025BEC->unk28(obj, i, &m);
        if (i == 0) {
            ground = m.m[3][2];
        }
        D_80025C10->unk3C(&m);
        D_80025BFC->copy(&m, D_80025C10->unk38());
        if (i == 0) {
            D_80025BEC->unk24(p->obj, 0, &m);
        }
        if (i > 0) {
            m.m[3][0] *= inv;
            m.m[3][1] *= inv;
            m.m[3][2] *= inv;
        }
        D_80025BFC->scale(&m, inv, inv, inv);
        if (i > 0) {
            D_80025BEC->unk24(p->obj, i, &m);
        }
        D_80025C04->copy(&dir, (Vec3F *)m.m[3]);
        if (i == 0) {
            D_80025C04->scale(&center, &dir, inv);
            dir.x = dir.y = dir.z = 0.0f;
        } else {
            dir.x -= center.x;
            dir.y -= center.y;
            dir.z -= center.z;
        }
        if (D_80025C04->normal(&rnd, &dir) == 0) {
            rnd.x = rnd.y = rnd.z = 0.0f;
        }
        rx = D_80025C2C->randF() - 0.5f;
        rnd.x += 2.0f * rx * 0.3f;
        ry = D_80025C2C->randF() - 0.5f;
        rnd.y += 2.0f * ry * 0.3f;
        rz = D_80025C2C->randF() - 0.5f;
        rnd.z += 2.0f * rz * 0.3f;
        p->vel.x = speed * rnd.x + base.x;
        p->vel.y = speed * rnd.y + base.y;
        p->vel.z = speed * rnd.z + base.z;
        len = D_80025C04->length(&p->vel);
        if (set->maxSpeed < len) {
            set->maxSpeed = len;
            set->fastest = i;
        }
        sx = D_80025C2C->randF() - 0.5f;
        p->spin.x = 2.0f * sx * spin;
        sy = D_80025C2C->randF() - 0.5f;
        p->spin.y = 2.0f * sy * spin;
        sy = D_80025C2C->randF() - 0.5f;
        p->spin.z = 2.0f * sy * spin;
        p->part = i;
        p->unk34 = 0;
        p->scale = scale;
        p->life = D_piec_D0000C;
        p->height = 0.0f;
        if (D_piec_D00000) {
            p->minHeight = -floor;
        } else {
            p->minHeight = -1000000.0f;
        }
    }
    if (D_piec_D00004) {
        set->ground = ground;
    } else {
        set->ground = 2140143616.0f;
    }
    set->drag = D_piec_D00014;
    set->dropOut = D_piec_D00000;
    set->mode = D_piec_D00008;
    set->frames = 0;
}

s32 func_piec_00CD8(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel) {
    s32 copy;
    s32 n;
    s32 count;
    s32 curModel;
    s32 i;
    f32 floor;
    Mtx4F m;

    if (0) {
        _uvDebugPrintf("in shatter_create\n");
    }
    copy = -1;
    if (model != -1) {
        D_80025BEC->unk20(obj, 8, &curModel, 7, &floor, 0);
        D_80025C10->unk18(model, 4, &count, 0);
        copy = D_80025BEC->unk3C();
        D_80025BEC->unk14(copy, model);
        if (curModel == model) {
            n = count;
        } else {
            n = 1;
        }
        for (i = 0; i < n; i++) {
            D_80025BEC->unk28(obj, i, &m);
            D_80025BEC->unk24(copy, i, &m);
        }
        func_piec_006E0(copy, model, vel, speed, spin, floor);
    }
    if (newModel != -1) {
        D_80025BEC->unk14(obj, newModel);
    } else {
        D_80025BEC->unk2C(obj, 0);
    }
    return copy;
}

void func_piec_00E90(PieceInterface *iface) {
    s32 i;

    uvFtSetCurrent(iface);
    iface->unload = func_piec_00F48;
    iface->update = func_piec_00670;
    iface->shatter = func_piec_00CD8;
    iface->props = func_piec_00F50;
    iface->shatterTerrain = func_piec_01104;
    if (0) {
        _uvDebugPrintf("in module init\n");
    }
    for (i = 0; i < 32; i++) {
        D_piec_B000A8[i].obj = 0xFFFF;
        D_piec_B000A8[i].unk0 = 0xFFFF;
    }
    // one physical line: the unrolled copies must carry the loop header's source line
    for (i = 0; i < 5; i++) D_piec_B00008[i].active = 0;
}


void func_piec_00F48(void) {
}

void func_piec_00F50(s32 unused, ...) {
    va_list ap;
    s16 tag;

    va_start(ap, unused);
    while (1) {
        tag = va_arg(ap, s32);
        switch (tag) {
            case 0:
            default:
                return;
            case 1:
                D_piec_D00000 = va_arg(ap, s32);
                break;
            case 2:
                D_piec_D00004 = va_arg(ap, s32);
                break;
            case 5:
                D_piec_D00008 = va_arg(ap, s32);
                break;
            case 3:
                D_piec_D0000C = va_arg(ap, f64);
                break;
            case 6:
                D_piec_D00010 = va_arg(ap, f64);
                break;
            case 4:
                D_piec_D00014 = va_arg(ap, f64);
                break;
        }
    }
}

s32 func_piec_01104(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel) {
    s32 copy;
    s32 n;
    s32 count;
    s32 i;
    s32 curModel;
    f32 floor;
    Mtx4F m;
    TerrObject *t;

    copy = -1;
    t = D_80025C1C->unkA4(obj);
    curModel = t->model;
    floor = t->floor;
    if (model != -1) {
        D_80025C10->unk18(model, 4, &count, 0);
        copy = D_80025BEC->unk3C();
        D_80025BEC->unk14(copy, model);
        if (curModel == model) {
            n = count;
        } else {
            n = 1;
        }
        for (i = 0; i < n; i++) {
            D_80025C1C->unk80(obj, i, &m);
            D_80025BEC->unk24(copy, i, &m);
        }
        func_piec_006E0(copy, model, vel, speed, spin, floor);
    }
    t->flags &= ~1;
    if (newModel != -1) {
        D_80025C1C->unk88(obj, newModel);
    } else {
        t->unk1C = -1;
    }
    return copy;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(PieceInterface *);
} D_piec_D00018 = { 0x14, 0, func_piec_00E90 };

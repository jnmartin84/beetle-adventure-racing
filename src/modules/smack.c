// smack.o: smackable scenery: objects that a car knocks flying or shatters, then tumble, bounce
// and settle (smak)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// one object that was hit
typedef struct Smack {
    /* 0x00 */ Vec3F vel;
    /* 0x0C */ Vec3F spin;
    /* 0x18 */ Vec3F pos;
    /* 0x24 */ f32 radius;
    /* 0x28 */ s32 id;
    /* 0x2C */ s32 obj;
    /* 0x30 */ f32 time;
    /* 0x34 */ s32 model;
    /* 0x38 */ u8 isDobj; // 1: a display object, 0: a terrain object
    /* 0x39 */ u8 active;
    /* 0x3A */ u8 hit;
    /* 0x3B */ u8 done;
} Smack; // size = 0x3C

// how a model reacts to being hit
typedef struct {
    /* 0x00 */ f32 minSpeed;
    /* 0x04 */ f32 shatterSpeed;
    /* 0x08 */ f32 velScale;
    /* 0x0C */ f32 velZ;
    /* 0x10 */ f32 pieceSpeed;
    /* 0x14 */ f32 pieceSpeedScale;
    /* 0x18 */ f32 pieceSpin;
    /* 0x1C */ f32 pieceSpinScale;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 fxScale;
    /* 0x28 */ u8 explode;
    /* 0x2C */ s32 pieceModel;
    /* 0x30 */ s32 newModel;
    /* 0x34 */ s32 fx;
    /* 0x38 */ s32 (*callback)(Smack *s, f32 speed, Vec3F *vel, void *car);
} SmackInfo;

// the model file ('UVMD')
typedef struct {
    /* 0x00 */ u8 pad0[0x5];
    /* 0x05 */ u8 flags;
    /* 0x06 */ u8 pad6[0x20 - 0x6];
    /* 0x20 */ SmackInfo *smack;
} ModelData;

typedef struct {
    /* 0x00 */ void *src;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u32 unk10;
    /* 0x14 */ Vec3F pos;
    /* 0x20 */ Vec3F point;
    /* 0x2C */ f32 t;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ Vec3F normal;
    /* 0x40 */ Vec3F unk40;
    /* 0x4C */ u16 unk4C;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ s32 surface;
    /* 0x54 */ void *owner;
} IsctHit; // size = 0x58

// what uvterra_rom.o's slot 0xA4 returns for a terrain object
typedef struct {
    /* 0x00 */ u16 model;
    /* 0x02 */ u8 pad2[0x14 - 0x2];
    /* 0x14 */ f32 floor;
    /* 0x18 */ u8 pad18[0x1C - 0x18];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 pad20[0x40 - 0x20];
    /* 0x40 */ s32 flags;
} TerrObject;

typedef struct {
    /* 0x00 */ u8 pad0[0x8];
    /* 0x08 */ s8 unk8;
} Scene;

typedef struct {
    void (*unload)(void);
    s32 (*create)(u8 type, Mtx4F *m);
    void (*update)(void);
    s32 (*gotHit)(Smack *s, Vec3F *vel, void *car);
    Smack *(*isSmackObj)(s32 obj);
    Smack *(*isSmackTerr)(s32 obj);
    s32 (*model)(u8 type);
} SmackInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // players
    /* 0x28 */ u8 pad28[0x80 - 0x28];
    /* 0x80 */ f32 unk80;
} GameState;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    s32 (*unk18)(s32 obj);
    void (*unk1C)(s32 obj, s32 prop, ...);
    void (*unk20)(s32 obj, s32 prop, ...);
    void (*unk24)(s32 obj, s32 part, Mtx4F *m);
    void (*unk28)(s32 obj, s32 part, Mtx4F *m);
    void *unk2C[(0x3C - 0x2C) / 4];
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x28 / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    f32 (*length)(Vec3F *v);
    void *unk10[(0x18 - 0x10) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void (*copy)(Vec3F *vd, Vec3F *va);
    void *unk20[(0x28 - 0x20) / 4];
    void (*add)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk2C[(0x38 - 0x2C) / 4];
    void (*scale)(Vec3F *vd, Vec3F *va, f32 s);
} FvecInterface;

// interface table of uvterra_rom.o (TERR)
typedef struct {
    void *unk00[0x80 / 4];
    void (*unk80)(s32 obj, s32 part, Mtx4F *m);
    s32 (*unk84)(s32 obj);
    void *unk88[(0xA4 - 0x88) / 4];
    TerrObject *(*unkA4)(s32 obj);
} TerrInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00[0x34 / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvisect_rom.o (isct)
typedef struct {
    void *unk00[0x54 / 4];
    s32 (*unk54)(Vec3F *a, Vec3F *b, s32, s32, s32 obj, s32 group, IsctHit *hit);
} IsctInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*unk08)(s32 fx);
    void *unk0C;
    void (*unk10)(s32 fx, Mtx4F *m);
    void (*props)(s32 fx, ...);
    void *unk18[(0x28 - 0x18) / 4];
    void (*unk28)(s32 fx);
} UpfxInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xD8 / 4];
    void (*reflect)(Vec3F *v, Vec3F *n, f32 k);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    Scene *unk2C;
} ScenInterface;

// interface table of piece.o (piec)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*shatter)(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel);
    void (*props)(s32 unused, ...);
    s32 (*shatterTerrain)(s32 obj, s32 model, Vec3F *vel, f32 speed, f32 spin, s32 newModel);
} PiecInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32 model, f32 speed, Vec3F *pos);
} CaudInterface;

// interface table of expl.o (expl)
typedef struct {
    void *unk00;
    void (*spawn)(Vec3F *pos, f32 radius);
} ExplInterface;

// interface table of rumble.o (rumb)
typedef struct {
    void *unk00;
    void (*unk04)(s32 port, f32 level, f32 strength, f32 duration);
} RumbInterface;

// the car that hit an object, field used here
typedef struct {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ s32 port;
} Car;

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern TerrInterface *D_80025C1C;  // uvterra_rom.o
extern MathInterface *D_80025C2C;  // uvmath_rom.o
extern IsctInterface *D_80025C6C;  // uvisect_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern PiecInterface *D_80025CA8;  // piece.o
extern CaudInterface *D_80025CC4;  // caraudio.o
extern ExplInterface *D_80025CD0;  // expl.o
extern RumbInterface *D_80025CE8;  // rumble.o
extern GameState D_80025CF0;

s16 D_smak_D00000[4] = { 0xB, 0x3D, 0x32, 0x116 }; // model of each smackable type
f32 D_smak_D00008 = 0.0f; // time left before model 0x80 reacts again
f32 D_smak_D0000C = 0.0f; // time left before model 0xF6 reacts again

static s32 D_smak_B00000[2];
static Smack D_smak_B00008[8];
static s32 D_smak_B001E8;

void func_smak_000E0(void);
s32 func_smak_000E8(u8 type, Mtx4F *m);
void func_smak_00290(void);
s32 func_smak_0038C(Smack *s, Vec3F *vel, Car *car);
Smack *func_smak_00780(s32 obj);
Smack *func_smak_00824(s32 obj);
void func_smak_0095C(Smack *s);
void func_smak_00E00(Smack *s);
void func_smak_00FB4(Smack *s, f32 speed, Vec3F *vel);
void func_smak_01240(Smack *s, f32 speed, Vec3F *vel);
s32 func_smak_01540(u8 type);

void func_smak_00000(SmackInterface *iface) {
    s32 i;
    s32 n;

    uvFtSetCurrent(iface);
    iface->isSmackTerr = func_smak_00824;
    iface->unload = func_smak_000E0;
    iface->model = func_smak_01540;
    iface->create = func_smak_000E8;
    iface->update = func_smak_00290;
    iface->gotHit = func_smak_0038C;
    iface->isSmackObj = func_smak_00780;
    n = D_80025CF0.unk24 * 2;
    if (n < 8) {
        D_smak_B001E8 = 8;
    } else {
        D_smak_B001E8 = n;
    }
    for (i = 0; i < D_smak_B001E8; i++) {
        D_smak_B00008[i].active = 0;
    }
}

void func_smak_000E0(void) {
}

#define MAX(a, b) (((a) > (b)) ? (a) : (b))

s32 func_smak_000E8(u8 type, Mtx4F *m) {
    s32 obj;
    s32 model;
    f32 scale;

    obj = D_80025BEC->unk3C();
    if (obj < 0) {
        return 0;
    }
    if (type >= 4) {
        return 0;
    }
    model = D_smak_D00000[type];
    uvFtAcquire('UVMD', model);
    scale = D_80025C04->length((Vec3F *)m->m[0]);
    scale = MAX(D_80025C04->length((Vec3F *)m->m[1]), scale);
    scale = MAX(D_80025C04->length((Vec3F *)m->m[2]), scale);
    D_80025BEC->unk14(obj, model);
    D_80025BEC->unk24(obj, 0, m);
    D_80025BEC->unk1C(obj, 1, (f64)scale, 0);
    return obj;
}

// The ROM reads the active flag before testing the done flag, and each path through the loop
// recomputes the loop bound, which the continue statements give.
void func_smak_00290(void) {
    s32 i;
    Smack *s;
    u8 active;

    for (i = 0; i < D_smak_B001E8; i++) {
        s = &D_smak_B00008[i];
        active = s->active;
        if (s->done) {
            func_smak_0095C(s);
            continue;
        }
        if (!active || !s->isDobj) {
            continue;
        }
        func_smak_00E00(s);
    }
    if (0) {
        _uvDebugPrintf("active smacks: ");
        for (i = 0; i < D_smak_B001E8; i++) {
            _uvDebugPrintf("%d ", D_smak_B00008[i].active);
        }
        _uvDebugPrintf("\n");
    }
    D_smak_D00008 -= D_80025CF0.unk80;
    D_smak_D0000C -= D_80025CF0.unk80;
}

s32 func_smak_0038C(Smack *s, Vec3F *vel, Car *car) {
    f32 speed;
    ModelData *md;
    SmackInfo *info;

    if (s == NULL) {
        return 0;
    }
    if (!s->active) {
        return 0;
    }
    if (s->hit) {
        if (0) {
            _uvDebugPrintf("multi hit model %d\n", s->model);
        }
        return 1;
    }
    md = uvFtGetData('UVMD', s->model);
    if (md == NULL || md->smack == NULL) {
        return 0;
    }
    info = md->smack;
    speed = D_80025C04->length(vel);
    if (speed < info->minSpeed) {
        s->done = 1;
        return 0;
    }
    if (s->model == 0x80) {
        if (D_smak_D00008 > 0.0f || speed < 2.2352f) {
            return 1;
        }
        D_smak_D00008 = info->unk20;
    }
    if (s->model == 0xF6) {
        if (D_smak_D0000C > 0.0f || speed < 2.2352f) {
            return 1;
        }
        D_smak_D0000C = info->unk20;
    }
    D_80025CC4->unk18(s->model, speed, &s->pos);
    if (!s->hit) {
        if (info->callback != NULL && info->callback(s, speed, vel, car)) {
            s->done = 1;
            return 1;
        }
        if (car != NULL) {
            D_80025CE8->unk04(car->port, 0.5f, 0.3f, 0.0f);
        }
        if (info->shatterSpeed < speed) {
            func_smak_01240(s, speed, vel);
        } else {
            func_smak_00FB4(s, speed, vel);
        }
    }
    s->hit = 1;
    if (info->newModel != 0) {
        if (s->isDobj) {
            return 2;
        }
        return 3;
    }
    return 1;
}

Smack *func_smak_0062C(s32 model, s32 id) {
    s32 pad;
    Smack *found;
    Smack *oldest;
    Smack *free;
    ModelData *md;
    Smack *s;
    s32 i;

    found = NULL;
    oldest = NULL;
    free = NULL;
    md = uvFtGetData('UVMD', model);
    if (md != NULL && (md->flags & 0x80)) {
        for (i = 0; i < D_smak_B001E8; i++) {
            s = &D_smak_B00008[i];
            if (s->active && id == s->id) {
                if (0) {
                    _uvDebugPrintf("issmack twice with no gothit\n");
                }
                return s;
            }
        }
        for (i = 0; i < D_smak_B001E8; i++) {
            s = &D_smak_B00008[i];
            if (!s->active) {
                free = s;
                break;
            }
            if (oldest == NULL) {
                oldest = s;
            } else if (s->time < oldest->time) {
                oldest = s;
            }
        }
        if (free != NULL) {
            found = free;
        } else {
            found = oldest;
        }
    }
    if (found != NULL) {
        found->active = 1;
        found->model = model;
        found->time = D_80025CF0.unk80;
        found->id = id;
        found->hit = 0;
    }
    return found;
}

Smack *func_smak_00780(s32 obj) {
    Smack *s;
    Mtx4F m;

    s = func_smak_0062C(D_80025BEC->unk18(obj), obj);
    if (s != NULL && !s->hit) {
        s->isDobj = 1;
        s->obj = obj;
        D_80025BEC->unk28(obj, 0, &m);
        s->pos = *(Vec3F *)m.m[3];
    }
    return s;
}

Smack *func_smak_00824(s32 obj) {
    s32 pad;
    Mtx4F m;
    s32 model;
    Smack *s;
    TerrObject *t;
    ModelData *md;

    model = D_80025C1C->unk84(obj);
    s = func_smak_0062C(model, obj);
    if (s != NULL && !s->hit) {
        s->isDobj = 0;
        s->obj = obj;
        D_80025C1C->unk80(obj, 0, &m);
        s->pos = *(Vec3F *)m.m[3];
        md = uvFtGetData('UVMD', model);
        if (md->smack->minSpeed < md->smack->shatterSpeed) {
            t = D_80025C1C->unkA4(obj);
            s->obj = D_80025BEC->unk3C();
            s->isDobj = 1;
            if (0) {
                _uvDebugPrintf("change sobj to a dobj 0x%x\n", s->obj);
            }
            D_80025BEC->unk14(s->obj, model);
            t->flags = 0;
            t->unk1C = -1;
        }
    }
    return s;
}

void func_smak_0095C(Smack *s) {
    if (s->active) {
        s->obj = -1;
        s->active = 0;
    }
}

s32 func_smak_0097C(Smack *s, Vec3F *from, Vec3F *to, Mtx4F *m) {
    Vec3F a;
    Vec3F b;
    Vec3F dir;
    Vec3F up;
    IsctHit hit;
    f32 dt;
    f32 k;
    f32 d;
    f32 ad;
    f32 h;

    dt = D_80025CF0.unk80;
    up.x = up.y = 0.0f;
    up.z = 1.0f;
    D_80025C04->copy(&a, from);
    D_80025C04->copy(&b, to);
    D_80025C04->copy(&dir, &s->vel);
    D_80025C04->normal(&dir, &dir);
    D_80025C04->scale(&dir, &dir, s->radius);
    D_80025C04->add(&a, &a, &dir);
    D_80025C04->add(&b, &b, &dir);
    if (!s->isDobj) {
        return -1;
    }
    if (D_80025C6C->unk54(from, &b, 0, 9, s->obj, D_80025C84->unk2C->unk8, &hit) == 0) {
        return 0;
    }
    s->spin.x *= -0.8f;
    s->spin.y *= -0.8f;
    s->spin.z *= -0.5f;
    d = D_80025C04->dot(&up, &hit.normal);
    D_80025C04->scale(&dir, &dir, hit.t * dt);
    D_80025C04->add(&a, from, &dir);
    ad = (d > 0.0f) ? d : -d;
    if (ad > 0.75f && (h = s->vel.x * s->vel.x + s->vel.y * s->vel.y) < 0.5f) {
        m->m[3][0] = hit.pos.x;
        m->m[3][1] = hit.pos.y;
        // spelled 0.50f: the ROM materialises this constant again instead of reusing the 0.5f
        m->m[3][2] = s->radius * 0.50f + hit.pos.z;
        D_80025BFC->rotate(m, s->spin.x * dt, 'x');
        D_80025BFC->rotate(m, s->spin.y * dt, 'y');
        D_80025BFC->rotate(m, s->spin.z * dt, 'z');
        D_80025BEC->unk24(s->obj, 0, m);
        func_smak_0095C(s);
        return 1;
    }
    D_80025C80->reflect(&s->vel, &hit.normal, 0.4f);
    D_80025C04->copy(&dir, &s->vel);
    D_80025C04->scale(&dir, &dir, (1.0f - hit.t) * dt);
    D_80025C04->add(&b, &a, &dir);
    m->m[3][0] = a.x;
    m->m[3][1] = a.y;
    m->m[3][2] = a.z;
    D_80025BFC->rotate(m, s->spin.x * dt, 'x');
    D_80025BFC->rotate(m, s->spin.y * dt, 'y');
    D_80025BFC->rotate(m, s->spin.z * dt, 'z');
    D_80025BEC->unk24(s->obj, 0, m);
    return 1;
}

void func_smak_00E00(Smack *s) {
    Mtx4F m;
    Vec3F from;
    Vec3F to;
    f32 dt;

    dt = D_80025CF0.unk80;
    D_80025BEC->unk28(s->obj, 0, &m);
    D_80025C04->copy(&from, (Vec3F *)m.m[3]);
    m.m[3][0] += s->vel.x * dt;
    m.m[3][1] += s->vel.y * dt;
    m.m[3][2] += s->vel.z * dt;
    D_80025C04->copy(&to, (Vec3F *)m.m[3]);
    if (func_smak_0097C(s, &from, &to, &m) == 0) {
        D_80025BFC->rotate(&m, s->spin.x * dt, 'x');
        D_80025BFC->rotate(&m, s->spin.y * dt, 'y');
        D_80025BFC->rotate(&m, s->spin.z * dt, 'z');
        D_80025BEC->unk24(s->obj, 0, &m);
    }
    s->vel.z += -9.8f * dt;
    D_80025C04->copy(&s->pos, &from);
}

#define FABS(x) ((0.0f < (x)) ? (x) : -(x))
#define RAND2() (2.0f * (D_80025C2C->randF() - 0.5f))

void func_smak_00FB4(Smack *s, f32 speed, Vec3F *vel) {
    Mtx4F m;
    Vec3F v;
    f32 aspeed;

    aspeed = FABS(speed);
    D_80025BEC->unk28(s->obj, 0, &m);
    D_80025C04->scale(&v, vel, 1.5f);
    D_80025C04->copy(&s->vel, &v);
    s->vel.z += 0.3f * aspeed;
    if (speed > 8.0f || m.m[2][2] < 0.5f) {
        s->spin.x = FABS(RAND2()) * 0.5f * aspeed;
        s->spin.y = FABS(RAND2()) * 0.5f * aspeed;
    }
    s->spin.z = FABS(RAND2()) * 0.5f * aspeed;
    if (0) {
        _uvDebugPrintf("gothit smackable. Using vel = %f %f %f\n", s->vel.x, s->vel.y, s->vel.z);
    }
}

// k holds the velocity scale: the ROM loads it as a float before storing the piece life.
void func_smak_01240(Smack *s, f32 speed, Vec3F *vel) {
    ModelData *md;
    f32 life;
    f32 pieceSpeed;
    f32 pieceSpin;
    Vec3F v;
    Mtx4F m;
    SmackInfo *info;
    f32 k;
    f32 scale;
    TerrObject *t;
    s32 fx;
    f32 size;

    if (!s->active) {
        return;
    }
    md = uvFtGetData('UVMD', s->model);
    if (md == NULL) {
        return;
    }
    if (md->smack == NULL) {
        return;
    }
    info = md->smack;
    if (s->isDobj) {
        D_80025BEC->unk28(s->obj, 0, &m);
        D_80025BEC->unk20(s->obj, 7, &scale, 0);
    } else {
        t = D_80025C1C->unkA4(s->obj);
        D_80025C1C->unk80(s->obj, 0, &m);
        scale = t->floor;
    }
    if (info->fx != -1) {
        fx = D_80025C70->unk08(info->fx);
        if (fx != -1) {
            size = info->fxScale * scale;
            D_80025C70->unk10(fx, &m);
            D_80025C70->props(fx, 0x1003, (f64)size, (f64)size, (f64)size, 0);
            D_80025C70->unk28(fx);
        }
    }
    if (info->explode) {
        D_80025CD0->spawn((Vec3F *)m.m[3], info->fxScale * scale);
    }
    k = info->velScale;
    life = info->unk20;
    D_80025C04->scale(&v, vel, k);
    v.z += info->velZ;
    D_80025CA8->props(0, 3, (f64)life, 1, 0, 5, 3, 2, 0, 0);
    pieceSpeed = info->pieceSpeed + info->pieceSpeedScale * speed;
    pieceSpin = info->pieceSpin + info->pieceSpinScale * speed;
    if (s->isDobj) {
        D_80025CA8->shatter(s->obj, info->pieceModel, &v, pieceSpeed, pieceSpin, info->newModel);
    } else {
        D_80025CA8->shatterTerrain(s->obj, info->pieceModel, &v, pieceSpeed, pieceSpin, info->newModel);
    }
    s->done = 1;
}

s32 func_smak_01540(u8 type) {
    if (type >= 4) {
        return 0;
    }
    return D_smak_D00000[type];
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SmackInterface *);
} D_smak_D00010 = { 0x1C, 0, func_smak_00000 };

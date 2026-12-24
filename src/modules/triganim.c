// triganim.o: triggered scenery animations (doors, bridges, lifts) that start when a car passes a
// distance along the track or enters a sphere, with their sounds, particle effects and dynamic
// joints, plus hooks that swap or hide a model once the leader passes a distance (trig)
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

// one triggered animation
typedef struct Trig {
    /* 0x00 */ s32 obj;
    /* 0x04 */ s32 anim;
    /* 0x08 */ SoundHandle *snd;
    /* 0x0C */ Vec3F unkC;
    /* 0x18 */ Vec3F pos;
    /* 0x24 */ s16 state; // 0: idle, 1: playing, negative: waiting for the trigger
    /* 0x26 */ u8 unk26; // move the model's second part onto the first each frame
    /* 0x27 */ u8 mode; // 0: once, 1: repeat count times, 2: back and forth count times
    /* 0x28 */ s16 count;
    /* 0x2A */ s16 iter;
    /* 0x2C */ u8 remove; // free the object when finished
    /* 0x2D */ u8 rearm; // wait for the trigger again when finished
    /* 0x2E */ s16 dir;
    /* 0x30 */ f32 t;
    /* 0x34 */ f32 speed;
    /* 0x38 */ u8 type; // 0: distance along the track, 1: sphere
    /* 0x3C */ union {
        u32 dist; // hundredths
        f32 *sphere; // x, y, z, radius
    } param;
    /* 0x40 */ s32 fx;
    /* 0x44 */ f32 fxTime;
    /* 0x48 */ s32 dyn[5];
    /* 0x5C */ s32 joint[5];
    /* 0x70 */ u8 attached;
    /* 0x74 */ struct Trig *next;
} Trig; // size = 0x78

// a model that is removed, shown or moved when the leader passes a distance
typedef struct Hook {
    /* 0x00 */ Mtx4F m0;
    /* 0x40 */ Mtx4F m1;
    /* 0x80 */ f32 dist;
    /* 0x84 */ s32 obj;
    /* 0x88 */ s32 done;
    /* 0x8C */ s32 type;
    /* 0x90 */ struct Hook *next;
} Hook; // size = 0x94

typedef struct {
    void (*unload)(void);
    Trig *(*create)(s32 model, s32 anim, Mtx4F *m, f32 speed, u8 type, void *param, SoundHandle *snd);
    void (*update)(void);
    void (*props)(Trig *t, ...);
    void (*joints)(Trig *t, ...);
    void (*fixPart)(s32 obj);
    Hook *(*hook)(Mtx4F *m0, Mtx4F *m1, f32 dist, s32 model, s32 type);
    void (*updateHooks)(f32 dist);
} TrigInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s32 unk24; // players
    /* 0x28 */ u8 pad28[0x80 - 0x28];
    /* 0x80 */ f32 unk80; // frame time
    /* 0x84 */ u8 pad84[0x86 - 0x84];
    /* 0x86 */ s16 unk86;
    /* 0x88 */ u8 pad88[0x90 - 0x88];
    /* 0x90 */ s32 unk90;
    /* 0x94 */ u8 pad94[0xE8 - 0x94];
    /* 0xE8 */ f32 unkE8;
} GameState;

typedef struct {
    /* 0x000 */ u8 pad0[0x104];
    /* 0x104 */ f32 dist;
} Car;

typedef struct {
    /* 0x00 */ Car *car;
    /* 0x04 */ u8 pad4[0x18 - 0x4];
    /* 0x18 */ s32 obj;
} Player;

// interface table of plyr.o (plyr)
typedef struct {
    void *unk00[0x18 / 4];
    Player *(*unk18)(s32 i);
} PlyrInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(s32 obj, s32 part, Mtx4F *m);
    void (*unk28)(s32 obj, s32 part, Mtx4F *m);
    void *unk2C;
    void (*unk30)(s32 obj, s32 flags);
    void *unk34;
    void (*unk38)(s32 obj, s32 flags);
    s32 (*unk3C)(void);
    void (*unk40)(s32 obj);
} DobjInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void *unk00[0x50 / 4];
    void (*unk50)(u8 voice, ...);
} EmitInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0xC / 4];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void *unk10[(0x1C - 0x10) / 4];
    void (*identity)(Mtx4F *m);
} FmtxInterface;

// interface table of uvjanim_rom.o (JANM)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32 obj, s32 anim, f32 t);
} JanmInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0x13C / 4];
    s32 (*unk13C)(void);
    void *unk140;
    void (*unk144)(s32 body);
    void (*unk148)(s32 body, s32 prop, f32 value);
    void *unk14C[(0x15C - 0x14C) / 4];
    void (*unk15C)(s32 body, s32 prop, Mtx4F *m);
    void *unk160[(0x168 - 0x160) / 4];
    void (*unk168)(s32 body, s32);
    void *unk16C;
    void (*unk170)(s32 body, s32 obj, s32 joint);
    void *unk174;
    void (*unk178)(s32 body, f32 dt);
} UdynInterface;

// interface table of uvpfx_rom.o (UPFX)
typedef struct {
    void *unk00[0x28 / 4];
    void (*unk28)(s32 fx);
} UpfxInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x48 / 4];
    f32 (*unk48)(void);
    void *unk4C[(0x6C - 0x4C) / 4];
    u8 (*unk6C)(SoundHandle *h, s32 sound, s32, s32);
    void (*unk70)(SoundHandle *h);
    void (*unk74)(SoundHandle *h);
    void *unk78[(0x80 - 0x78) / 4];
    void (*unk80)(SoundHandle *h, Mtx4F *m);
    void (*unk84)(SoundHandle *h, f32 volume);
    void (*unk88)(SoundHandle *h, f32 pitch);
    void (*unk8C)(SoundHandle *h, f32);
    void *unk90;
    s32 (*unk94)(SoundHandle *h);
    void *unk98[(0xBC - 0x98) / 4];
    s32 (*unkBC)(s32 sound);
    void *unkC0[(0xCC - 0xC0) / 4];
    void (*unkCC)(SoundHandle *h);
    void *unkD0[(0xE8 - 0xD0) / 4];
    s32 (*unkE8)(SoundHandle *h);
} SndInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0xEC / 4];
    void (*unkEC)(Mtx4F *m, s32 obj, s32 joint, s32);
} MiscInterface;

extern DobjInterface *D_80025BEC;  // uvdobj_rom.o
extern EmitInterface *D_80025BF4;  // uvemitter_rom.o
extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern JanmInterface *D_80025C24;  // uvjanim_rom.o
extern UdynInterface *D_80025C54;  // uvdyn_rom.o
extern UpfxInterface *D_80025C70;  // uvpfx_rom.o
extern SndInterface *D_80025C78;   // snd.o
extern MiscInterface *D_80025C80;  // misc.o
extern GameState D_80025CF0;

s32 D_trig_D00000 = 0;
s32 D_trig_D00004 = 1;

static s32 D_trig_B00000; // unused
static Trig *D_trig_B00004;
static Hook *D_trig_B00008;
static SoundHandle D_trig_B00010;

void func_trig_00090(void);
Trig *func_trig_00098(s32 model, s32 anim, Mtx4F *m, f32 speed, u8 type, void *param, SoundHandle *snd);
void func_trig_00374(Trig *t);
void func_trig_00624(void);
void func_trig_007D4(Trig *t, ...);
s32 func_trig_00A68(Trig *t);
void func_trig_00F7C(Trig *t, ...);
void func_trig_010D4(Trig *t);
void func_trig_01204(Trig *t);
s32 func_trig_01274(Trig *t);
void func_trig_014B8(s32 obj);
void func_trig_0154C(Trig *t);
Hook *func_trig_01554(Mtx4F *m0, Mtx4F *m1, f32 dist, s32 model, s32 type);
void func_trig_016D4(f32 dist);

void func_trig_00000(TrigInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_trig_00090;
    iface->create = func_trig_00098;
    iface->update = func_trig_00624;
    iface->props = func_trig_007D4;
    iface->joints = func_trig_00F7C;
    iface->fixPart = func_trig_014B8;
    iface->hook = func_trig_01554;
    iface->updateHooks = func_trig_016D4;
    D_trig_B00004 = NULL;
    D_trig_B00008 = NULL;
}

void func_trig_00090(void) {
}

Trig *func_trig_00098(s32 model, s32 anim, Mtx4F *m, f32 speed, u8 type, void *param, SoundHandle *snd) {
    s32 i;
    s32 obj;
    Trig *t;

    if (model < 0) {
        return NULL;
    }
    if (anim < 0) {
        return NULL;
    }
    obj = D_80025BEC->unk3C();
    if (obj < 0) {
        return NULL;
    }
    uvFtAcquire('UVAN', anim);
    uvFtAcquire('UVMD', model);
    t = _uvMemAllocAlign8(sizeof(Trig));
    t->next = D_trig_B00004;
    D_trig_B00004 = t;
    t->obj = obj;
    t->anim = anim;
    t->unkC.x = 0.0f;
    t->unkC.y = 0.0f;
    t->unkC.z = 0.0f;
    t->pos = *(Vec3F *)m->m[3];
    t->state = -1;
    t->unk26 = 0;
    t->mode = 0;
    t->count = -1;
    t->iter = 0;
    t->remove = 0;
    t->rearm = 0;
    t->dir = 1;
    t->t = 0.0f;
    // statement order matters here: type must be used before the loop so that its value is kept
    // in a register from the top of the block, and speed must be stored before the effect
    t->speed = speed;
    t->fx = -1;
    t->attached = 0;
    t->type = type;
    t->fxTime = 0.0f;
    for (i = 0; i < 5; i++) {
        t->dyn[i] = 0;
        t->joint[i] = -1;
    }
    switch (type) {
        case 0:
            t->param.dist = *(f32 *)param * 100.0f;
            break;
        case 1:
            t->param.sphere = param;
            break;
    }
    D_80025BEC->unk14(t->obj, model);
    D_80025BEC->unk24(t->obj, 0, m);
    D_80025BEC->unk38(t->obj, 2);
    D_80025C24->unk10(t->obj, t->anim, 0.0f);
    t->snd = snd;
    if (snd != NULL) {
        D_80025C78->unk80(snd, m);
        D_80025C78->unk84(snd, 0.0f);
    }
    return t;
}

void func_trig_00374(Trig *t) {
    Mtx4F m;
    s32 sound;
    f32 rate;
    s32 flags;

    if (t->snd != NULL) {
        D_80025BEC->unk28(t->obj, 0, &m);
        D_80025C78->unk80(t->snd, &m);
        sound = D_80025C78->unk94(t->snd);
        flags = D_80025C78->unkE8(t->snd);
        rate = (f32)D_80025C78->unkBC(sound) / 22050.0f;
        if (rate < 0.0001f) {
            rate = 0.0001f;
        } else if (rate > 2.0f) {
            rate = 2.0f;
        }
        D_80025C78->unk88(t->snd, rate);
        if (sound == 0x15) {
            m.m[3][2] = 125.0f;
            D_80025C78->unk80(t->snd, &m);
            D_80025C78->unk84(t->snd, D_80025C78->unk48());
        } else if (sound == 0x33 || sound == 0x5B || sound == 0x4E || sound == 0xC3 || sound == 0x3F || sound == 0x51) {
            if (D_trig_D00000 == 0) {
                D_80025C78->unk84(t->snd, D_80025C78->unk48());
            } else {
                D_80025C78->unk84(t->snd, 0.1f);
            }
        } else {
            D_80025C78->unk84(t->snd, D_80025C78->unk48() * 0.8f);
        }
        if (D_80025CF0.unk86 == 0) {
            D_80025C78->unk74(t->snd);
            if (flags & 0x20) {
                t->snd = NULL;
            }
        } else {
            D_80025C78->unk84(t->snd, 0.1f);
        }
    }
}

void func_trig_00624(void) {
    Trig *t;
    f32 prev;
    s32 fired;

    for (t = D_trig_B00004; t != NULL; t = t->next) {
        if (t->state == 0) {
            continue;
        }
        if (t->state < 0 && func_trig_01274(t)) {
            D_80025BEC->unk30(t->obj, 2);
            t->state = 1;
        }
        if (t->state <= 0) {
            continue;
        }
        prev = t->t;
        if (!func_trig_00A68(t)) {
            continue;
        }
        fired = 0;
        if (t->fx >= 0 && t->dir == 1 &&
            ((prev <= t->fxTime && t->fxTime < t->t) || (t->t < prev && t->fxTime < t->t) ||
             (t->t < prev && prev < t->fxTime))) {
            D_80025C70->unk28(t->fx);
            fired = 1;
        }
        D_80025C24->unk10(t->obj, t->anim, t->t);
        if (t->unk26) {
            func_trig_014B8(t->obj);
            func_trig_0154C(t);
        }
        if (t->fx == -1 || fired) {
            func_trig_00374(t);
        }
        func_trig_010D4(t);
    }
}

void func_trig_007D4(Trig *t, ...) {
    va_list ap;
    s16 tag;

    if (t != NULL) {
        va_start(ap, t);
        while (1) {
            tag = va_arg(ap, s32);
            switch (tag) {
                case 0:
                default:
                    return;
                case 1:
                    t->mode = va_arg(ap, s32);
                    if (t->mode == 1 || t->mode == 2) {
                        t->count = va_arg(ap, s32);
                        t->iter = 0;
                    }
                    break;
                case 2:
                    t->unk26 = va_arg(ap, s32);
                    if (t->unk26) {
                        D_80025C24->unk10(t->obj, t->anim, t->t);
                        func_trig_014B8(t->obj);
                        func_trig_0154C(t);
                    }
                    break;
                case 3:
                    t->t = va_arg(ap, f64);
                    break;
                case 4:
                    if (va_arg(ap, s32)) {
                        D_80025BEC->unk30(t->obj, 2);
                    }
                    break;
                case 5:
                    t->remove = va_arg(ap, s32);
                    break;
                case 6:
                    t->rearm = va_arg(ap, s32);
                    break;
                case 7:
                    t->fx = va_arg(ap, s32);
                    t->fxTime = va_arg(ap, f64);
                    break;
            }
        }
    }
}

s32 func_trig_00A68(Trig *t) {
    s32 done;
    s32 sound;
    s32 pad;
    Mtx4F m;

    done = 0;
    t->t += t->speed * D_80025CF0.unk80 * (f32)t->dir;
    switch (t->mode) {
        case 0:
            if (t->t > 1.0f) {
                t->state = 0;
                t->t = 0.0f;
                if (t->rearm) {
                    t->state = -2;
                    t->iter = 0;
                    return 0;
                }
                if (t->remove) {
                    func_trig_01204(t);
                }
                return 0;
            }
            break;
        case 1:
            if (t->t > 1.0f) {
                done = 1;
                t->t = 0.0f;
            }
            if (t->count >= 0 && done) {
                t->iter++;
                if (t->iter >= t->count) {
                    t->state = 0;
                    if (t->rearm) {
                        t->state = -2;
                        t->iter = 0;
                        return 0;
                    }
                    if (t->remove) {
                        func_trig_01204(t);
                    }
                    return 0;
                }
            }
            break;
        case 2:
            sound = D_80025C78->unk94(t->snd);
            if (sound == 0x24 && ((t->t > 0.38f && t->dir == 1) || (t->t < 0.62f && t->dir == -1)) &&
                D_trig_D00004 != 0) {
                D_trig_D00004 = 0;
                D_80025C78->unkCC(&D_trig_B00010);
                D_80025BF4->unk50(D_80025C78->unk6C(&D_trig_B00010, 0x25, 7000, 0x38), 1, 1.0f, 2, 80.0f, 0);
                D_80025C78->unk84(&D_trig_B00010, 0.9f);
                D_80025C78->unk8C(&D_trig_B00010, 0.0f);
                D_80025C78->unk88(&D_trig_B00010, 0.5f);
                D_80025BEC->unk28(t->obj, 0, &m);
                D_80025C78->unk80(&D_trig_B00010, &m);
                D_80025C78->unk74(&D_trig_B00010);
            }
            if (t->t > 1.0f) {
                if (sound == 0x24) {
                    D_trig_D00004 = 1;
                }
                if (sound == 0x3F) {
                    D_trig_D00000 = 1;
                }
                t->dir = -1;
                t->t = 1.0f;
                done = 1;
            } else if (t->t < 0.0f) {
                if (sound == 0x24) {
                    D_trig_D00004 = 1;
                }
                if (sound == 0x3F) {
                    D_trig_D00000 = 1;
                    D_80025C78->unk84(t->snd, 0.1f);
                }
                t->dir = 1;
                t->t = 0.0f;
                done = 1;
            }
            if (sound == 0x3F) {
                if (t->t > 0.76f) {
                    D_trig_D00000 = 1;
                }
                if (t->t < 0.003f) {
                    D_trig_D00000 = 1;
                }
                if (t->t > 0.0003f && t->t <= 0.75f) {
                    D_trig_D00000 = 0;
                }
            }
            if (t->count >= 0 && done) {
                t->iter++;
                if (t->iter >= t->count) {
                    t->state = 0;
                    if (t->rearm) {
                        t->state = -2;
                        t->iter = 0;
                        return 0;
                    }
                    if (t->remove) {
                        func_trig_01204(t);
                    }
                    return 0;
                }
            }
            break;
    }
    return 1;
}

void func_trig_00F7C(Trig *t, ...) {
    va_list ap;
    s32 i;
    s16 joint;

    if (t == NULL) {
        return;
    }
    va_start(ap, t);
    t->attached = 0;
    for (i = 0; i < 5; i++) {
        if (t->dyn[i] != 0) {
            break;
        }
        joint = va_arg(ap, s32);
        if (joint == -1) {
            break;
        }
        t->joint[i] = joint;
        t->dyn[i] = D_80025C54->unk13C();
        D_80025C54->unk170(t->dyn[i], t->obj, joint);
        D_80025C54->unk148(t->dyn[i], 9, 1.0f);
        D_80025C54->unk168(t->dyn[i], D_80025CF0.unk90);
    }
}

void func_trig_010D4(Trig *t) {
    Mtx4F m;
    s32 i;
    u8 attached;

    attached = t->attached;
    t->attached = 1;
    for (i = 0; i < 5; i++) {
        if (t->joint[i] == -1 || t->dyn[i] == 0) {
            break;
        }
        D_80025C80->unkEC(&m, t->obj, t->joint[i], 1);
        D_80025C54->unk15C(t->dyn[i], 3, &m);
        if (!attached) {
            D_80025C54->unk144(t->dyn[i]);
        }
        D_80025C54->unk178(t->dyn[i], D_80025CF0.unk80);
    }
}

void func_trig_01204(Trig *t) {
    D_80025BEC->unk40(t->obj);
    t->obj = -1;
    if (t->snd != NULL) {
        D_80025C78->unk70(t->snd);
    }
    t->snd = NULL;
}

s32 func_trig_01274(Trig *t) {
    PlyrInterface *plyr;
    s32 i;
    f32 best;
    s32 hit;
    f32 *s;
    Player *p;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 r;
    Mtx4F m;

    plyr = uvModuleGetLoaded('plyr');
    hit = 0;
    if (t->type == 0) {
        best = -32000.0f;
        if (plyr == NULL) {
            best = D_80025CF0.unkE8;
        } else {
            for (i = 0; i < D_80025CF0.unk24; i++) {
                p = plyr->unk18(i);
                if (p == NULL) {
                    continue;
                }
                if (best < p->car->dist) {
                    best = p->car->dist;
                }
            }
        }
        if (t->param.dist * 0.01f < best) {
            hit = 1;
        }
    } else if (t->type == 1) {
        s = t->param.sphere;
        if (plyr != NULL) {
            for (i = 0; i < D_80025CF0.unk24; i++) {
                p = plyr->unk18(i);
                if (p == NULL) {
                    continue;
                }
                D_80025BEC->unk28(p->obj, 0, &m);
                dx = s[0] - m.m[3][0];
                dy = s[1] - m.m[3][1];
                dz = s[2] - m.m[3][2];
                r = s[3];
                if (dx * dx + dy * dy + dz * dz < r * r) {
                    hit = 1;
                    break;
                }
            }
        }
    }
    if (hit && t->state == -2) {
        hit = 0;
        t->state = 1;
    }
    return hit;
}

void func_trig_014B8(s32 obj) {
    Mtx4F m1;
    Mtx4F m0;

    D_80025BFC->identity(&m0);
    D_80025BEC->unk28(obj, 1, &m1);
    D_80025BEC->unk24(obj, 0, &m1);
    D_80025BEC->unk24(obj, 1, &m0);
}

void func_trig_0154C(Trig *t) {
}

Hook *func_trig_01554(Mtx4F *m0, Mtx4F *m1, f32 dist, s32 model, s32 type) {
    Hook *h;
    s32 obj;

    if (model < 0) {
        return NULL;
    }
    obj = D_80025BEC->unk3C();
    if (obj < 0) {
        return NULL;
    }
    uvFtAcquire('UVMD', model);
    h = _uvMemAllocAlign8(sizeof(Hook));
    h->next = D_trig_B00008;
    D_trig_B00008 = h;
    h->obj = obj;
    h->dist = dist;
    h->type = type;
    h->done = 0;
    D_80025BFC->copy(&h->m0, m0);
    D_80025BFC->copy(&h->m1, m1);
    D_80025BEC->unk14(h->obj, model);
    D_80025BEC->unk24(h->obj, 0, m0);
    if (type == 2 || type == 0) {
        D_80025BEC->unk30(h->obj, 3);
    }
    if (type == 1) {
        D_80025BEC->unk38(h->obj, 3);
    }
    return h;
}

void func_trig_016D4(f32 dist) {
    Hook *h;

    for (h = D_trig_B00008; h != NULL; h = h->next) {
        if (h->done != 0) {
            continue;
        }
        switch (h->type) {
            case 0:
                if (h->dist < dist) {
                    h->done = 1;
                    D_80025BEC->unk40(h->obj);
                }
                break;
            case 1:
                if (h->dist < dist) {
                    h->done = 1;
                    D_80025BEC->unk30(h->obj, 3);
                }
                break;
            case 2:
                if (h->dist < dist) {
                    h->done = 1;
                    D_80025BEC->unk24(h->obj, 0, &h->m1);
                }
                break;
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TrigInterface *);
} D_trig_D00008 = { 0x20, 0, func_trig_00000 };

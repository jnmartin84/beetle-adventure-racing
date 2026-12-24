// envsnd.o: ambient environment sound emitters (esnd)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

// two words passed by value: the stub stores both argument registers to their home slots
typedef struct {
    s32 a;
    s32 b;
} Pair;

typedef struct {
    /* 0x00 */ u8 type;
    /* 0x01 */ u8 voice;
    /* 0x04 */ f32 volume;
    /* 0x08 */ u8 pad8[4];
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 radius;
    /* 0x20 */ s32 radius2;
    /* 0x24 */ u8 playing;
} EnvSound; // size = 0x28

typedef struct {
    s32 unk0;
    s32 unk4;
} SoundHandle;

typedef struct {
    u8 pad0[0x618];
    Vec3F pos;
} Player;

typedef struct {
    u8 pad0[0xC];
    s32 unkC;
} View;

typedef struct {
    Player *player;
    View *view;
} Viewer;

typedef struct {
    void (*unload)(void);
    void (*init)(s32 count, EnvSound *list);
    void (*update)(Viewer *viewer);
    void (*f3)(Pair p);
} EnvsndInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24; // D_80025D14
    /* 0x28 */ u8 pad28[0x44 - 0x28];
    /* 0x44 */ s32 unk44; // D_80025D34
    /* 0x48 */ u8 pad48[0x86 - 0x48];
    /* 0x86 */ s16 unk86;
} GameState;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x40 / 4];
    void (*unk40)(s32);
    void (*unk44)(void);
    f32 (*unk48)(void);
    void *unk4C[(0x64 - 0x4C) / 4];
    u8 (*unk64)(SoundHandle *handle, s32 type, s32, f32 volume, f32, f32, Vec3F *pos);
    void (*unk68)(void);
    void (*unk6C)(void);
    void (*unk70)(SoundHandle *handle);
    void *unk74[(0xCC - 0x74) / 4];
    void (*unkCC)(SoundHandle *handle);
} SndInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x18 / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
} FvecInterface;

extern void func_800019A8(void *iface);

extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern GameState D_80025CF0;

static s32 D_esnd_B00000;
static EnvSound *D_esnd_B00004;
static s32 D_esnd_B00008;
static SoundHandle D_esnd_B00010[94];
static u8 D_esnd_B00300[96];

void func_esnd_00054(void);
void func_esnd_0005C(s32 count, EnvSound *list);
void func_esnd_00250(Viewer *viewer);
void func_esnd_00444(Pair p);

void func_esnd_00000(EnvsndInterface *iface) {
    func_800019A8(iface);
    iface->unload = func_esnd_00054;
    iface->init = func_esnd_0005C;
    iface->update = func_esnd_00250;
    iface->f3 = func_esnd_00444;
}

void func_esnd_00054(void) {
}

void func_esnd_0005C(s32 count, EnvSound *list) {
    s32 i;
    s32 n; /* never read: assigning the first bound read to it puts that read in v0 */

    D_esnd_B00008 = count;
    D_esnd_B00004 = list;
    /* The empty block lengthens the live range of &D_esnd_B00008, lowering its register
     * priority below &D_80025C78's, so the two addresses take s4 and s3 as in the ROM. */
    do {} while (0);
    i = 0;
    if ((n = D_esnd_B00008) > 0) {
        do {
            D_80025C78->unkCC(&D_esnd_B00010[i]);
            list[i].radius2 = list[i].radius * list[i].radius;
        } while (++i < D_esnd_B00008);
    }
}

s32 func_esnd_00114(EnvSound *e, Vec3F *pos) {
    Vec3F d;
    s32 ret;
    f32 dist2;

    d.x = pos->x - e->pos.x;
    d.y = pos->y - e->pos.y;
    d.z = pos->z - e->pos.z;
    dist2 = D_80025C04->dot(&d, &d);
    if (dist2 < e->radius2) {
        ret = 1;
        if (e->type == 0x18 && pos->z < 290.0f) {
            ret = 0;
        }
        if (D_80025CF0.unk44 == 10) {
            if (e->type == 0x48 || e->type == 0x49 || e->type == 0x4A || e->type == 0x4B) {
                if (pos->z > 28.7f || pos->z < 19.0f) {
                    ret = 0;
                }
            }
        }
    } else {
        ret = 0;
    }
    return ret;
}

void func_esnd_00250(Viewer *viewer) {
    s32 i;
    EnvSound *e;
    Vec3F pos;
    s32 flag;
    u8 voice;

    flag = viewer->view->unkC;
    if (D_80025CF0.unk86 != 0) {
        return;
    }
    D_80025C78->unk40(D_80025CF0.unk1C);
    pos.x = viewer->player->pos.x;
    pos.y = viewer->player->pos.y;
    pos.z = viewer->player->pos.z;
    e = D_esnd_B00004;
    for (i = 0; i < D_esnd_B00008; i++, e++) {
        if (flag == 0) {
            D_esnd_B00300[i] = 0;
        }
        if (func_esnd_00114(e, &pos)) {
            D_esnd_B00300[i] = 1;
        }
        if (flag + 1 == D_80025CF0.unk24) {
            if (D_esnd_B00300[i]) {
                if (!e->playing) {
                    voice = D_80025C78->unk64(&D_esnd_B00010[i], e->type, 25000, D_80025C78->unk48() * e->volume,
                                              e->unk18, e->radius, &e->pos);
                    if (voice != 0xFF) {
                        e->playing = 1;
                        e->voice = voice;
                    }
                }
            } else if (e->playing) {
                e->playing = 0;
                D_80025C78->unk70(&D_esnd_B00010[i]);
            }
        }
    }
}

void func_esnd_00444(Pair p) {
}

struct {
    s32 unk0;
    void (*entry)(EnvsndInterface *);
    s32 unk8;
    s32 unkC;
} D_esnd_D00000 = { 0x100000, func_esnd_00000, 0, 0 };

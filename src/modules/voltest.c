// voltest.o: volume tests, "is this player inside that volume" (volt)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    Vec3F n;
    u8 padC[0x18 - 0xC];
    f32 d;
} Plane; // size = 0x1C

typedef struct {
    s32 nplanes;
    Plane *planes;
    Vec3F center;
    f32 radius;
} Hull; // size = 0x18

typedef struct {
    s32 count;
    Hull *hulls;
} Volume;

typedef struct VolTest {
    Volume *vol;
    s8 player[4];  // per player: -1 unknown, 0 outside, 1 inside
    s8 camera[4];
    s8 object[8];
    struct VolTest *next;
} VolTest; // size = 0x18

typedef struct {
    void (*f0)(void);
    VolTest *(*create)(s32 id);
    void (*reset)(void);
    s32 (*test)(VolTest *v, s32 kind, s32 idx);
} VoltestInterface;

typedef struct {
    u8 pad0[8];
    s32 obj;
} CarAnim;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x40 / 4];
    s32 (*unk40)(CarAnim **out);
} CaraInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*unk14)(u8 **out);
} ScrnInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x28 / 4];
    void (*unk28)(s32 obj, s32, Mtx4F *mtx);
} DobjInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);

extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern ScrnInterface *D_80025C88; // scrn.o

static s32 D_volt_B00000;
static VolTest *D_volt_B00004;
static CaraInterface *D_volt_B00008;

void func_volt_0006C(void);
VolTest *func_volt_00074(s32 id);
void func_volt_00128(void);
s32 func_volt_00194(VolTest *v, s32 kind, s32 idx);
void func_volt_00264(VolTest *v, s32 idx);
void func_volt_002FC(VolTest *v, s32 idx);
void func_volt_00394(VolTest *v, s32 idx);
s32 func_volt_0044C(Volume *vol, Vec3F *p);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the 'cara' tag load before
// the table addresses are completed, which needs the lookup to carry a line no later than the
// func_800019A8 call's (the first #line); the second #line restores the real numbering.
void func_volt_00000(VoltestInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_volt_0006C;
    iface->create = func_volt_00074;
    iface->reset = func_volt_00128;
    iface->test = func_volt_00194;
#line 93
    D_volt_B00008 = func_80003520('cara');
#line 101
    D_volt_B00004 = NULL;
}

void func_volt_0006C(void) {
}

VolTest *func_volt_00074(s32 id) {
    VolTest *v;
    s32 i;

    v = _uvMemAllocAlign8(sizeof(VolTest));
    if (v == NULL) {
        return NULL;
    }
    v->next = D_volt_B00004;
    D_volt_B00004 = v;
    v->vol = uvFtAcquire('UVVL', id);
    for (i = 0; i < 4; i++) {
        v->player[i] = -1;
        v->camera[i] = -1;
    }
    for (i = 0; i < 8; i++) {
        v->object[i] = -1;
    }
    return v;
}

void func_volt_00128(void) {
    VolTest *v;
    s32 i;

    for (v = D_volt_B00004; v != NULL; v = v->next) {
        for (i = 0; i < 4; i++) {
            v->player[i] = -1;
            v->camera[i] = -1;
        }
        for (i = 0; i < 8; i++) {
            v->object[i] = -1;
        }
    }
}

s32 func_volt_00194(VolTest *v, s32 kind, s32 idx) {
    if (v == NULL) {
        return 0;
    }
    switch (kind) {
        case 0:
            if (v->player[idx] == -1) {
                func_volt_00264(v, idx);
            }
            return v->player[idx];
        case 1:
            if (v->camera[idx] == -1) {
                func_volt_002FC(v, idx);
            }
            return v->camera[idx];
        case 2:
            if (v->object[idx] == -1) {
                func_volt_00394(v, idx);
            }
            return v->object[idx];
    }
    return 0;
}

void func_volt_00264(VolTest *v, s32 idx) {
    u8 *players[4];
    s32 n;

    n = D_80025C88->unk14(players);
    if (idx < 0 || idx >= n) {
        v->player[idx] = 0;
    } else if (func_volt_0044C(v->vol, (Vec3F *)(players[idx] + 0x1D8))) {
        v->player[idx] = 1;
    } else {
        v->player[idx] = 0;
    }
}

void func_volt_002FC(VolTest *v, s32 idx) {
    u8 *players[4];
    s32 n;

    n = D_80025C88->unk14(players);
    if (idx < 0 || idx >= n) {
        v->camera[idx] = 0;
    } else if (func_volt_0044C(v->vol, (Vec3F *)(players[idx] + 0x184))) {
        v->camera[idx] = 1;
    } else {
        v->camera[idx] = 0;
    }
}

void func_volt_00394(VolTest *v, s32 idx) {
    CarAnim *cars[8];
    Mtx4F mtx;
    s32 n;

    n = D_volt_B00008->unk40(cars);
    if (idx < 0 || idx >= n) {
        v->object[idx] = 0;
    } else {
        D_80025BEC->unk28(cars[idx]->obj, 0, &mtx);
        if (func_volt_0044C(v->vol, (Vec3F *)mtx.m[3])) {
            v->object[idx] = 1;
        } else {
            v->object[idx] = 0;
        }
    }
}

s32 func_volt_0044C(Volume *vol, Vec3F *p) {
    s32 i;
    s32 j;
    s32 inside;
    Hull *h;
    Plane *pl;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d;

    for (i = 0; i < vol->count; i++) {
        h = &vol->hulls[i];
        dx = p->x - h->center.x;
        dy = p->y - h->center.y;
        dz = p->z - h->center.z;
        if (dx * dx + dy * dy + dz * dz > h->radius * h->radius) {
            continue;
        }
        inside = TRUE;
        for (j = 0; j < h->nplanes; j++) {
            pl = &h->planes[j];
            d = pl->n.x * p->x + pl->n.y * p->y + pl->n.z * p->z + pl->d;
            if (d > 0.0f) {
                inside = FALSE;
                break;
            }
        }
        if (inside) {
            return TRUE;
        }
    }
    return FALSE;
}

struct {
    s32 unk0;
    void (*entry)(VoltestInterface *);
    s32 unk8;
    s32 unkC;
} D_volt_D00000 = { 0x100000, func_volt_00000, 0, 0 };

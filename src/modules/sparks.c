// sparks.o: collision sparks (spar)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    s32 obj;  // display object
    s32 life; // frames left, -1 when unused
    Vec3F pos;
} Spark; // size = 0x14

typedef struct {
    void (*unload)(void);
    void (*init)(s32 arg0);
    void (*reset)(void);
    Spark *(*spawn)(Vec3F *pos);
    s32 (*callback)(Spark *spark, void *mtx);
} SparksInterface;

// interface table of uvdobj_rom.o (DOBJ)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(s32 obj, s32 model);
    void (*unk18)(void);
    void (*unk1C)(void);
    void (*unk20)(void);
    void (*unk24)(s32 obj, s32, void *mtx);
    void (*unk28)(void);
    void (*unk2C)(void);
    void (*unk30)(s32 obj, s32);
    void (*unk34)(void);
    void (*unk38)(s32 obj, s32);
    s32 (*unk3C)(void);
} DobjInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, s32, s32 *, s32);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, s32 (*)(Spark *, void *), s32, s32);
} CbckInterface;

// interface table of caraudio.o (caud)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
} CaudInterface;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void uvFtRelease(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void *addr);

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern DobjInterface *D_80025BEC; // uvdobj_rom.o
extern CaudInterface *D_80025CC4; // caraudio.o

s32 D_spar_D00000 = 0;

static s32 D_spar_B00000;
static Spark *D_spar_B00004;

void func_spar_00160(void);
void func_spar_00194(s32 arg0);
void func_spar_001EC(void);
Spark *func_spar_0027C(Vec3F *pos);
s32 func_spar_00360(Spark *spark, void *mtx);
void func_spar_00400(Spark *spark);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the allocation size
// between the second and third table stores, so the allocation carries the second store's line
// (the first #line); the second #line restores the real numbering.
void func_spar_00000(SparksInterface *iface) {
    s32 i;

    func_800019A8(iface);
    iface->unload = func_spar_00160;
    iface->init = func_spar_00194;
    iface->reset = func_spar_001EC;
    iface->spawn = func_spar_0027C;
    iface->callback = func_spar_00360;
#line 87
    D_spar_B00004 = _uvMemAllocAlign8(4 * sizeof(Spark));
#line 94
    uvFtAcquire('UVMD', 0x47);
    for (i = 0; i < 4; i++) {
        D_spar_B00004[i].obj = D_80025BEC->unk3C();
        D_spar_B00004[i].life = -1;
        if (D_spar_B00004[i].obj == 0xFFFF) {
            return;
        }
        D_80025BEC->unk14(D_spar_B00004[i].obj, 0x47);
        D_80025BEC->unk38(D_spar_B00004[i].obj, 2);
        D_80025BEC->unk38(D_spar_B00004[i].obj, 1);
    }
}

void func_spar_00160(void) {
    uvFtRelease('UVMD', 0x47);
    _uvMemFree(D_spar_B00004);
}

void func_spar_00194(s32 arg0) {
    s32 channel;

    D_80025BDC->unk04(arg0, 6, &channel, 0);
    D_80025BE0->unk10(channel, func_spar_00360, 0, 0x2E);
}

void func_spar_001EC(void) {
    s32 i;

    for (i = 0; i < 4; i++) {
        D_spar_B00004[i].life = -1;
        D_80025BEC->unk38(D_spar_B00004[i].obj, 2);
    }
}

Spark *func_spar_0027C(Vec3F *pos) {
    Spark *spark; s32 i;

    for (i = 0; i < 4; i++) {
        if (D_spar_B00004[i].life < 0) {
            break;
        }
    }
    if (i == 4) {
        return NULL;
    }
    spark = &D_spar_B00004[i];
    spark->life = 5;
    spark->pos.x = pos->x;
    spark->pos.y = pos->y;
    spark->pos.z = pos->z;
    if (D_spar_D00000 != 0) {
        D_spar_D00000--;
    }
    if (D_spar_D00000 == 0) {
        D_80025CC4->unk10(i);
        D_spar_D00000 = 10;
    }
    return spark;
}

s32 func_spar_00360(Spark *spark, void *mtx) {
    if (spark == NULL) {
        return 0;
    }
    if (spark->life < 0) {
        func_spar_00400(spark);
        return 0;
    }
    D_80025BEC->unk30(spark->obj, 2);
    D_80025BEC->unk24(spark->obj, 0, mtx);
    spark->life--;
    return 1;
}

void func_spar_00400(Spark *spark) {
    spark->life = -1;
    D_80025BEC->unk38(spark->obj, 2);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SparksInterface *);
    s32 unk8;
} D_spar_D00004 = { 0x14, 0, func_spar_00000, 0 };

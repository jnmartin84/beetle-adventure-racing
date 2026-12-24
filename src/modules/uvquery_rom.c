// uvquery_rom.o: engine query results (QERY): pools of up to D_QERY_D00000 hits (an id, a
// distance and a point each), sorted by distance with the unused entries (distance 2.0) dropped
// from the end, plus a few query settings read and written through tag lists. New in Beetle
// (Pilotwings 64 has no counterpart).
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    union {
        struct { f32 x, y, z; };
        f32 f[3];
    };
} Vec3F;

// interface table this module fills (COMM header size 0x48)
typedef struct {
    void (*unk00)(void);
    f32* (*getDists)(void);
    s32* (*getIds)(void);
    Vec3F* (*getPoints)(void);
    s32 (*unk10)(void);
    s32* (*getCountPtr)(void);
    s32* (*unk18)(void);
    void* (*unk1C)(void);
    void (*sort)(void);
    void* (*unk24)(void);
    void (*set)(s32, ...);
    void (*get)(s32, ...);
    void (*unk30)(void*, s32);
    void (*unk34)(s32, u16);
    s32 (*unk38)(void);
    s32* (*unk3C)(void);
    s32 (*unk40)(void);
    u16 (*unk44)(void);
} QeryInterface;

extern void uvFtSetCurrent(void* iface);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);

static s32* D_QERY_B00000;   // hit ids
static f32* D_QERY_B00004;   // hit distances (2.0 = unused)
static Vec3F* D_QERY_B00008; // hit points
static s32 D_QERY_B0000C;    // hit count
static s32 D_QERY_B00010;
static void* D_QERY_B00014;
static s32 D_QERY_B00018;
static void* D_QERY_B0001C;
static void* D_QERY_B00020;
static s32 D_QERY_B00024;
static s32 D_QERY_B00028;
static s32 D_QERY_B0002C;
static u16 D_QERY_B00030;

void func_QERY_001AC(void);
f32* func_QERY_00200(void);
s32* func_QERY_0020C(void);
Vec3F* func_QERY_00218(void);
s32 func_QERY_00224(void);
s32* func_QERY_00270(void);
s32* func_QERY_0027C(void);
void* func_QERY_00288(void);
void func_QERY_00294(void);
void* func_QERY_004CC(void);
void func_QERY_004F4(s32 arg0, ...);
void func_QERY_00558(s32 arg0, ...);
void func_QERY_005C0(void* arg0, s32 arg1);
void func_QERY_005D4(s32 arg0, u16 arg1);
s32 func_QERY_005EC(void);
s32* func_QERY_005F8(void);
s32 func_QERY_00604(void);
u16 func_QERY_00610(void);

s32 D_QERY_D00000 = 100; // pool size

void func_QERY_00000(QeryInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_QERY_001AC;
    iface->set = func_QERY_004F4;
    iface->getDists = func_QERY_00200;
    iface->get = func_QERY_00558;
    iface->getIds = func_QERY_0020C;
    iface->unk30 = func_QERY_005C0;
    iface->getPoints = func_QERY_00218;
    iface->unk34 = func_QERY_005D4;
    iface->unk10 = func_QERY_00224;
    iface->unk38 = func_QERY_005EC;
    iface->getCountPtr = func_QERY_00270;
    iface->unk3C = func_QERY_005F8;
    iface->unk18 = func_QERY_0027C;
    iface->unk40 = func_QERY_00604;
    iface->unk1C = func_QERY_00288;
    iface->unk44 = func_QERY_00610;
    iface->sort = func_QERY_00294;
    iface->unk24 = func_QERY_004CC;
    D_QERY_B00000 = _uvMemAllocAlign8(D_QERY_D00000 * sizeof(s32));
    D_QERY_B00004 = _uvMemAllocAlign8(D_QERY_D00000 * sizeof(f32));
    D_QERY_B00008 = _uvMemAllocAlign8(D_QERY_D00000 * sizeof(Vec3F));
    D_QERY_B00014 = _uvMemAllocAlign8(D_QERY_D00000 * 4);
    D_QERY_B0001C = _uvMemAllocAlign8(D_QERY_D00000 * 0x78);
    D_QERY_B00020 = NULL;
    D_QERY_B00024 = 0;
    D_QERY_B0002C = 0;
    D_QERY_B00030 = 0;
}

void func_QERY_001AC(void) {
    _uvMemFree(D_QERY_B00000);
    _uvMemFree(D_QERY_B00004);
    _uvMemFree(D_QERY_B00008);
    _uvMemFree(D_QERY_B00014);
    _uvMemFree(D_QERY_B0001C);
}

f32* func_QERY_00200(void) {
    return D_QERY_B00004;
}

s32* func_QERY_0020C(void) {
    return D_QERY_B00000;
}

Vec3F* func_QERY_00218(void) {
    return D_QERY_B00008;
}

s32 func_QERY_00224(void) {
    if (D_QERY_B00020 != NULL) {
        return (D_QERY_B00024 < D_QERY_D00000) ? D_QERY_B00024 : D_QERY_D00000;
    }
    return D_QERY_D00000;
}

s32* func_QERY_00270(void) {
    return &D_QERY_B0000C;
}

s32* func_QERY_0027C(void) {
    return &D_QERY_B00010;
}

void* func_QERY_00288(void) {
    return D_QERY_B00014;
}

// sorts the hits by distance and drops the unused ones (distance 2.0) from the end; the first
// loop has an empty body
void func_QERY_00294(void) {
    s32 i;
    s32 j;
    s32 id;
    f32 dist;
    f32 x;
    f32 y;
    f32 z;

    if (D_QERY_B0000C >= D_QERY_D00000) {
        return;
    }
    for (i = 0; i < D_QERY_B0000C; i++) {
        if (D_QERY_B00004[i] == 2.0f) {
            continue;
        }
        for (j = i + 1; j < D_QERY_B0000C; j++) {
        }
    }
    for (i = 0; i < D_QERY_B0000C; i++) {
        for (j = i; j < D_QERY_B0000C; j++) {
            if (D_QERY_B00004[j] < D_QERY_B00004[i]) {
                id = D_QERY_B00000[i];
                dist = D_QERY_B00004[i];
                x = D_QERY_B00008[i].x;
                y = D_QERY_B00008[i].y;
                z = D_QERY_B00008[i].z;
                D_QERY_B00000[i] = D_QERY_B00000[j];
                D_QERY_B00004[i] = D_QERY_B00004[j];
                D_QERY_B00008[i].x = D_QERY_B00008[j].x;
                D_QERY_B00008[i].y = D_QERY_B00008[j].y;
                D_QERY_B00008[i].z = D_QERY_B00008[j].z;
                D_QERY_B00000[j] = id;
                D_QERY_B00004[j] = dist;
                D_QERY_B00008[j].x = x;
                D_QERY_B00008[j].y = y;
                D_QERY_B00008[j].z = z;
            }
        }
    }
    while (D_QERY_B0000C != 0) {
        if (D_QERY_B00004[D_QERY_B0000C - 1] != 2.0f) {
            break;
        }
        D_QERY_B0000C--;
    }
}

void* func_QERY_004CC(void) {
    if (D_QERY_B00020 != NULL) {
        return D_QERY_B00020;
    }
    return D_QERY_B0001C;
}

void func_QERY_004F4(s32 arg0, ...) {
    va_list ap;
    s32 tag;

    va_start(ap, arg0);
    for (;;) {
        tag = va_arg(ap, s32);
        if (tag == 0) {
            break;
        }
        switch (tag) {
            case 1:
                D_QERY_B00018 = va_arg(ap, s32);
                break;
            default:
                return;
        }
    }
}

void func_QERY_00558(s32 arg0, ...) {
    va_list ap;
    s32 tag;

    va_start(ap, arg0);
    for (;;) {
        tag = va_arg(ap, s32);
        if (tag == 0) {
            break;
        }
        switch (tag) {
            case 1:
                *va_arg(ap, s32*) = D_QERY_B00018;
                break;
            default:
                return;
        }
    }
}

void func_QERY_005C0(void* arg0, s32 arg1) {
    D_QERY_B00020 = arg0;
    D_QERY_B00024 = arg1;
}

void func_QERY_005D4(s32 arg0, u16 arg1) {
    D_QERY_B0002C = arg0;
    D_QERY_B00030 = arg1;
}

s32 func_QERY_005EC(void) {
    return D_QERY_B0002C;
}

s32* func_QERY_005F8(void) {
    return &D_QERY_B00028;
}

s32 func_QERY_00604(void) {
    return D_QERY_B00028;
}

u16 func_QERY_00610(void) {
    return D_QERY_B00030;
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(QeryInterface*);
} D_QERY_D00004 = { 0x48, 0, func_QERY_00000 };

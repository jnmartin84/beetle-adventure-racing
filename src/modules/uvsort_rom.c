// uvsort_rom.o: engine draw sorting (SORT): buckets of draw callbacks, ordered by bucket id and,
// inside a bucket, by decreasing key (or kept in insertion order); every view channel that
// enables sorting gets one callback per bucket that sorts it and runs its entries. New in
// Beetle (Pilotwings 64 has no counterpart).
// The whole module is C.
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef void (*CbFunc)(s32);
typedef void (*SortFunc)(s32, s32);

typedef struct {
    SortFunc fn;
    s32 arg;
    f32 key;
    u8 order; // index of the entry drawn in this position
} SortItem; // size 0x10

typedef struct {
    f32 unk00;
    f32 unk04;
    u8 id;
    u8 used;
    u8 flags;       // bit 0: keep insertion order, bit 1: sorted
    u8 next;        // bucket order: element i of the bucket list lives in bucket i
    SortItem* items;
    u16 count;
} SortBucket; // size 0x14

// CBCK module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[3];
    s32 (*add)(s32, CbFunc, CbFunc, s32);
    void* unk14;
    s32 (*find)(s32, CbFunc, u8);
} CbckInterface;

// CHAN module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*get)(s32, ...);
} ChanInterface;

// GMGR module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[3];
    s32 (*unk10)(s32);
} GmgrInterface;

// interface table this module fills (COMM header size 0x18)
typedef struct {
    void (*unk00)(void);
    s32 (*create)(u8);
    void (*unk08)(s32);
    void (*enable)(s32);
    void (*add)(s32, SortFunc, s32, f32);
    void (*set)(s32, ...);
} SortInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern s32* uvParamGet(s32 id);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);

static CbckInterface* D_SORT_B00000;
static ChanInterface* D_SORT_B00004;
static GmgrInterface* D_SORT_B00008;
static s32 D_SORT_B0000C; // entries per bucket
static s32 D_SORT_B00010; // bucket count
static SortBucket* D_SORT_B00014;
static s32 D_SORT_B00018; // channels with sorting enabled (bit per channel)
static s32 D_SORT_B0001C; // channel count

void func_SORT_00000(SortInterface* iface);
void func_SORT_00238(s32 arg0);
void func_SORT_00240(void);
s32 func_SORT_00308(u8 id);
void func_SORT_00594(s32 arg0);
void func_SORT_0059C(s32 chanId);
void func_SORT_006F8(s32 arg0);
void func_SORT_00750(s32 arg0);
void func_SORT_00834(s32 bucketId, SortFunc fn, s32 arg, f32 key);
void func_SORT_00898(SortBucket* bucket);
void func_SORT_00B24(s32 bucketId, ...);

s32 D_SORT_D00000 = -1; // bucket drawn next (position in the bucket order), -1 before a frame

void func_SORT_00000(SortInterface* iface) {
    s32* cfg;
    s32 i;

    uvFtSetCurrent(iface);
    iface->set = func_SORT_00B24;
    iface->unk00 = func_SORT_00240;
    iface->create = func_SORT_00308;
    iface->unk08 = func_SORT_00594;
    iface->enable = func_SORT_0059C;
    iface->add = func_SORT_00834;
#line 102 // the 'CHAN' lookup takes the line of the last table store (iface->add)
    D_SORT_B00004 = uvModuleGet('CHAN');
#line 106
    D_SORT_B00000 = uvModuleGet('CBCK');
    D_SORT_B00008 = uvModuleGet('GMGR');
    cfg = uvParamGet(16);
    if (cfg == NULL) {
        D_SORT_B00010 = 4;
        D_SORT_B0000C = 50;
    } else {
        if (cfg[0] != 0) {
            D_SORT_B00010 = cfg[0];
        } else {
            D_SORT_B00010 = 4;
        }
        // An empty test that reads the bucket count: the read survives to code motion, which
        // makes the allocation's later read of the count partially redundant (the ROM reloads it
        // here and keeps the null path's 4 in a register), and is then deleted.
        if (D_SORT_B00010 > 0) {
        }
        if (cfg[1] != 0) {
            D_SORT_B0000C = cfg[1];
        } else {
            D_SORT_B0000C = 50;
        }
    }
    D_SORT_B00014 = _uvMemAllocAlign8(D_SORT_B00010 * sizeof(SortBucket));
    for (i = 0; i < D_SORT_B00010; i++) {
        D_SORT_B00014[i].items = _uvMemAllocAlign8(D_SORT_B0000C * sizeof(SortItem));
        D_SORT_B00014[i].used = FALSE;
        D_SORT_B00014[i].next = 0xFF;
    }
    D_SORT_B00004->get(0, 13, &D_SORT_B0001C, 0);
    D_SORT_B00000->add(D_SORT_B00008->unk10(1), func_SORT_00238, NULL, 0);
}

void func_SORT_00238(s32 arg0) {
}

void func_SORT_00240(void) {
    s32 i;

    for (i = 0; i < D_SORT_B00010; i++) {
        _uvMemFree(D_SORT_B00014[i].items);
    }
    _uvMemFree(D_SORT_B00014);
    uvModuleRelease('CHAN');
    D_SORT_B00004 = NULL;
    uvModuleRelease('CBCK');
    D_SORT_B00000 = NULL;
    uvModuleRelease('GMGR');
    D_SORT_B00008 = NULL;
}

// the channel test shifts the mask left instead of right (Beetle's code)
s32 func_SORT_00308(u8 id) {
    s32 i;
    s32 j;
    u8 slot;
    s32 cb;

    slot = 0xFF;
    for (i = 0; i < D_SORT_B00010; i++) {
        if (D_SORT_B00014[i].used == FALSE) {
            D_SORT_B00014[i].used = TRUE;
            slot = i;
            D_SORT_B00014[i].id = id;
            D_SORT_B00014[i].unk00 = 0.0f;
            D_SORT_B00014[i].unk04 = 0.0f;
            D_SORT_B00014[i].flags = 0;
            break;
        }
        if (id == D_SORT_B00014[i].id) {
            return -1;
        }
    }
    if (slot == 0xFF) {
        return -1;
    }
    for (i = 0; i < D_SORT_B00010; i++) {
        if (D_SORT_B00014[i].next == 0xFF || id < D_SORT_B00014[D_SORT_B00014[i].next].id) {
            for (j = D_SORT_B00010 - 2; j >= i; j--) {
                D_SORT_B00014[j + 1].next = D_SORT_B00014[j].next;
            }
            D_SORT_B00014[i].next = slot;
            break;
        }
    }
    for (i = 0; i < D_SORT_B0001C; i++) {
        if ((D_SORT_B00018 << i) & 1) {
            D_SORT_B00004->get(i, 6, &cb, 0);
            if (D_SORT_B00000->find(cb, func_SORT_00750, id) != 0) {
            } else {
                D_SORT_B00000->add(cb, func_SORT_00750, NULL, id);
            }
        }
    }
    return slot;
}

void func_SORT_00594(s32 arg0) {
}

void func_SORT_0059C(s32 chanId) {
    s32 cb;
    s32 i;

    D_SORT_B00004->get(chanId, 6, &cb, 0);
    D_SORT_B00000->add(cb, func_SORT_006F8, NULL, 1);
    for (i = 0; i < D_SORT_B00010; i++) {
        if (D_SORT_B00014[i].used) {
            if (D_SORT_B00000->find(cb, func_SORT_00750, D_SORT_B00014[i].id) != 0) {
                continue;
            }
            D_SORT_B00000->add(cb, func_SORT_00750, NULL, D_SORT_B00014[i].id);
        }
    }
    D_SORT_B00018 |= 1 << chanId;
}

void func_SORT_006F8(s32 arg0) {
    s32 i;

    D_SORT_D00000 = 0;
    for (i = 0; i < D_SORT_B00010; i++) {
        D_SORT_B00014[i].count = 0;
    }
}

void func_SORT_00750(s32 arg0) {
    SortBucket* bucket;
    SortItem* items;
    SortItem* item;
    s32 i;

    if (D_SORT_D00000 != -1) {
        bucket = &D_SORT_B00014[D_SORT_B00014[D_SORT_D00000].next];
        func_SORT_00898(bucket);
        items = bucket->items;
        for (i = 0; i < bucket->count; i++) {
            item = &items[items[i].order];
            item->fn(arg0, item->arg);
        }
        D_SORT_D00000++;
    }
}

void func_SORT_00834(s32 bucketId, SortFunc fn, s32 arg, f32 key) {
    SortBucket* bucket = &D_SORT_B00014[bucketId];
    SortItem* item = &bucket->items[bucket->count];

    if (D_SORT_B0000C != bucket->count) {
        item->fn = fn;
        item->arg = arg;
        item->key = key;
        bucket->flags &= ~2;
        bucket->count++;
    }
}

// selection by largest key: each pick is marked by negating its key, then the keys are restored
void func_SORT_00898(SortBucket* bucket) {
    SortItem* items = bucket->items;
    s32 count = bucket->count;
    s32 i;
    s32 j;
    f32 max;

    if (bucket->flags & 2) {
        return;
    }
    if (bucket->flags & 1) {
        for (i = 0; i < count; i++) {
            items[i].order = i;
        }
        bucket->flags |= 2;
        return;
    }
    for (i = 0; i < count; i++) {
        max = -1000000.0f;
        for (j = 0; j < count; j++) {
            if (max < items[j].key) {
                items[i].order = j;
                max = items[j].key;
            }
        }
        items[items[i].order].key = -items[items[i].order].key;
    }
    for (i = 0; i < count; i++) {
        if (items[i].key < 0.0f) {
            items[i].key = -items[i].key;
        }
    }
    bucket->flags |= 2;
}

void func_SORT_00B24(s32 bucketId, ...) {
    va_list ap;
    s32 tag;

    va_start(ap, bucketId);
    while ((tag = va_arg(ap, s32)) != 0) {
        switch (tag) {
            case 1:
                if (va_arg(ap, s32)) {
                    D_SORT_B00014[bucketId].flags |= 1;
                } else {
                    D_SORT_B00014[bucketId].flags &= ~1;
                }
                break;
        }
    }
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SortInterface*);
} D_SORT_D00004 = { 0x18, 0, func_SORT_00000 };

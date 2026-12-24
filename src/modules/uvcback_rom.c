// uvcback_rom.o: engine callback lists (CBCK). A list is a count followed by that many
// {function, priority} slots; callbacks are added by priority or in front of another callback,
// removed, looked up, and all called with one argument. New in Beetle (Pilotwings 64 has no
// counterpart).
#include "common.h"

typedef void (*CbFunc)(s32);

typedef struct {
    CbFunc fn;
    s32 prio;
} CbEntry;

typedef struct {
    s32 count;
    CbEntry e[1]; // count slots
} CbList;

// interface table this module fills (COMM header size 0x1C)
typedef struct {
    void (*unk00)(void);
    CbList* (*create)(s32);
    void (*destroy)(CbList*);
    void (*call)(CbList*, s32);
    s32 (*add)(CbList*, CbFunc, CbFunc, s32);
    s32 (*remove)(CbList*, CbFunc);
    s32 (*find)(CbList*, CbFunc, u8);
} CbckInterface;

extern void uvFtSetCurrent(void* iface);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);
extern void uvMemSet(void* vAddr, u8 value, u32 nbytes);

void func_CBCK_00078(void);
CbList* func_CBCK_00080(s32 count);
void func_CBCK_000D0(CbList* list);
void func_CBCK_000F0(CbList* list, s32 arg);
s32 func_CBCK_0016C(CbList* list, CbFunc fn, CbFunc before, s32 prio);
s32 func_CBCK_00320(CbList* list, CbFunc fn);
s32 func_CBCK_003C8(CbList* list, CbFunc fn, u8 prio);

void func_CBCK_00000(CbckInterface* iface) {
    uvFtSetCurrent(iface);
    iface->remove = func_CBCK_00320;
    iface->unk00 = func_CBCK_00078;
    iface->find = func_CBCK_003C8;
    iface->create = func_CBCK_00080;
    iface->destroy = func_CBCK_000D0;
    iface->call = func_CBCK_000F0;
    iface->add = func_CBCK_0016C;
}

void func_CBCK_00078(void) {
}

CbList* func_CBCK_00080(s32 count) {
    CbList* list;
    s32 size;

    size = count * sizeof(CbEntry) + 4;
    list = _uvMemAllocAlign8(size);
    uvMemSet(list, 0, size);
    list->count = count;
    return list;
}

void func_CBCK_000D0(CbList* list) {
    _uvMemFree(list);
}

void func_CBCK_000F0(CbList* list, s32 arg) {
    s32 i;

    if (list != NULL) {
        for (i = 0; i < list->count; i++) {
            if (list->e[i].fn != NULL) {
                list->e[i].fn(arg);
            }
        }
    }
}

// with `before` set, every slot holding `before` gets the new callback inserted in front of it,
// and the scan goes on over the moved entry, so the list fills up with copies (Beetle's code)
s32 func_CBCK_0016C(CbList* list, CbFunc fn, CbFunc before, s32 prio) {
    s32 i;
    s32 j;
    CbEntry* ent;

    if (list == NULL) {
        return -1;
    }
    if (list->e[list->count - 1].fn != NULL) {
        return -1;
    }
    if (before == NULL && prio == 0) {
        for (i = 0; i < list->count; i++) {
            if (list->e[i].fn == NULL) {
                list->e[i].fn = fn;
                list->e[i].prio = 0;
                break;
            }
        }
    } else if (before != NULL) {
        for (i = 0; i < list->count; i++) {
            if (before == list->e[i].fn) {
                ent = &list->e[i];
                for (j = list->count - 2; j >= i; j--) {
                    list->e[j + 1] = list->e[j];
                }
                ent->fn = fn;
                ent->prio = 0;
            }
        }
    } else {
        for (i = 0; i < list->count; i++) {
            ent = &list->e[i];
            if (prio < list->e[i].prio || ent->fn == NULL) {
                for (j = list->count - 2; j >= i; j--) {
                    list->e[j + 1] = list->e[j];
                }
                ent->fn = fn;
                ent->prio = prio;
                break;
            }
        }
    }
    return 0;
}

s32 func_CBCK_00320(CbList* list, CbFunc fn) {
    s32 i;
    s32 j;
    CbEntry* ent;

    if (list == NULL) {
        return -1;
    }
    for (i = 0; i < list->count; i++) {
        ent = &list->e[i];
        if (fn == ent->fn) {
            for (j = i + 1; j < list->count; j++) {
                list->e[j - 1] = list->e[j];
            }
            list->e[list->count - 1].fn = NULL;
        }
    }
    return 0;
}

s32 func_CBCK_003C8(CbList* list, CbFunc fn, u8 prio) {
    s32 i;
    CbEntry* ent;

    if (list == NULL) {
        return -1;
    }
    for (i = 0; i < list->count; i++) {
        ent = &list->e[i];
        if (fn == ent->fn && ent->prio == prio) {
            return 1;
        }
    }
    return 0;
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(CbckInterface*);
} D_CBCK_D00000 = { 0x1C, 0, func_CBCK_00000 };

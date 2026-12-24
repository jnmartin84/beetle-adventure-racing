// memory.c: the kernel heap, from the end of the boot segment's .bss to 0x80400000. Free blocks
// form a list sorted by address ({next, size} headers); an allocated block is preceded by one word
// holding its size in words (low 20 bits) and its alignment padding (bits 20-23).
#include "common.h"

// This file defines _uvMemAddFree and _uvMemFree in the old (K&R) style and calls them with
// more arguments than kernel.h's prototypes allow: _uvMemFree takes a second argument and
// passes it on to _uvMemAddFree together with the block's header address, and _uvMemAddFree
// ignores both. MEASURED: those two call arguments are what give the header address register
// a2 and the alignment pad register a3 in the ROM's _uvMemFree (the optimiser prefers an
// argument register for a value passed in it, and the second argument occupies a1 from entry to
// the call); with the one-argument call they come out in a2 and a1. kernel.h's prototypes are
// renamed out of the way while it is included, and the functions are declared here without
// prototypes.
#define _uvMemFree _uvMemFree_kernel_h
#define _uvMemAddFree _uvMemAddFree_kernel_h
#include "kernel.h"
#undef _uvMemFree
#undef _uvMemAddFree
void _uvMemAddFree();
void _uvMemFree();

u32 D_8001F7A0 = 0; // free blocks
u32 D_8001F7A4 = 0; // most free blocks seen
s32 D_8001F7A8 = 0; // allocations
s32 D_8001F7AC = 0; // frees
s32 D_8001F7B0 = 0; // free blocks summed over allocations
s32 D_8001F7B4 = 0; // free blocks summed over frees
s32 D_8001F7B8 = 0; // blocks searched by the last allocation
s32 D_8001F7BC = 0; // blocks searched, total

uvMemBlock* gMemFreeList;

extern u8 boot_BSS_END[];
extern u8 D_8001F7D0;
extern s32 D_8002F7D8;
extern s32 D_8002F7DC;

void uvMemInit(void) {
    uvMemHeapReset();
    if ((D_8002F7D8 != 0) || (D_8001F7D0 != 0)) {
        uvMemFillFree(D_8001F7D0);
        uvMemFillStack(D_8001F7D0);
    }
}

void uvMemHeapReset(void) {
    gMemFreeList = (uvMemBlock*)boot_BSS_END;
    gMemFreeList->next = NULL;
    gMemFreeList->size = 0x80400000 - (u32)boot_BSS_END;
    D_8001F7A0 = 1;
    D_8001F7A4 = 1;
}

void uvMemHeapWalk(void) {
    uvMemBlock* b;

    for (b = gMemFreeList; b != NULL; b = b->next) {
    }
}

void uvMemFillStack(s32 fill) {
    u8* p;

    p = (u8*)&p - 0x30;
    uvMemSet(gAppThreadStack, fill, p - gAppThreadStack);
}

void uvMemFillFree(s32 arg0) {
    uvMemBlock* b;
    u8 fill = arg0;

    for (b = gMemFreeList; b != NULL; b = b->next) {
        uvMemSet((u8*)b + 8, fill, b->size - 8);
    }
}

void _uvMemAddFree(block) uvMemBlock* block; {
    uvMemBlock* prev;
    uvMemBlock* cur;
    s32 size;

    prev = NULL;
    size = block->size;
    if (gMemFreeList == NULL) {
        gMemFreeList = block;
        D_8001F7A0++;
        return;
    }
    cur = gMemFreeList;
    while ((cur != NULL) && (cur < block)) {
        prev = cur;
        cur = cur->next;
    }
    if ((prev != NULL) && ((u8*)prev + prev->size == (u8*)block) && ((u8*)block + size == (u8*)cur)) {
        prev->size += size;
        prev->size += cur->size;
        prev->next = cur->next;
        D_8001F7A0--;
        return;
    }
    if ((prev != NULL) && ((u8*)prev + prev->size == (u8*)block)) {
        prev->size += size;
        return;
    }
    if ((u8*)block + size == (u8*)cur) {
        block->next = cur->next;
        block->size = size + cur->size;
        if (prev != NULL) {
            prev->next = block;
            return;
        }
        gMemFreeList = block;
        return;
    }
    block->next = cur;
    if (prev != NULL) {
        prev->next = block;
    } else {
        gMemFreeList = block;
    }
    D_8001F7A0++;
    if (D_8001F7A4 < D_8001F7A0) {
        D_8001F7A4 = D_8001F7A0;
    }
}

// Takes [addr, addr + size) out of the free block that contains it; the leftover gaps of 8 bytes
// or less are returned through padBefore and padAfter. Every unusual spelling below is a
// zero-cost lever for the optimiser (MEASURED one at a time):
// - `+ G * 0` (a load through memory times zero, folded away) keeps `after` and `blk` from being
//   substituted by their expressions: `after` stays one register range computed once, and `blk`
//   is a variable of its own (in arm 2 the assembler forwards the requested end into every use of
//   `blk` except the one in the branch target, which leaves the ROM's copy).
// - `cur = blk;` in arm 2 is a dead store (removed later), but before that it makes `addr - cur`
//   unavailable there, so arm 2 reads the variable `before` (the ROM's copy into a3) while every
//   other use reads the subtraction itself.
// - The empty `do {} while (0);` starts a basic block, which adds a block to the requested end's
//   range and lowers its priority below `before` and `after`, so it is coloured after them (a2).
s32 uvMemReserve(u8* addr, s32 size, u32* padBefore, u32* padAfter) {
    uvMemBlock* prev;
    uvMemBlock* cur;
    u8* end;
    u8* reqEnd;
    u32 before;
    u32 after;
    s32 origSize;
    uvMemBlock* next;
    uvMemBlock* blk;

    cur = gMemFreeList;
    origSize = size;
    size = (size + 3) & ~3;
    prev = NULL;
    while (cur != NULL) {
        if ((cur->next == NULL) || (addr < (u8*)cur->next)) {
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    end = (u8*)cur + cur->size;
    reqEnd = addr + size;
    if ((end < addr) || (reqEnd < (u8*)cur)) {
        return -1;
    }
    if (end < reqEnd) {
        return -1;
    }
    do {} while (0);
    before = addr - (u8*)cur;
    after = end - addr - size + D_8001F7AC * 0;
    if ((before >= 9) && (after >= 9)) {
        blk = (uvMemBlock*)(reqEnd + D_8001F7A4 * 0);
        blk->next = NULL;
        blk->size = after;
        cur->size = before;
        blk->next = cur->next;
        cur->next = blk;
        *padBefore = 0;
        *padAfter = 0;
        D_8001F7A0++;
    } else if ((before < 8) && (after >= 9)) {
        blk = (uvMemBlock*)(reqEnd + D_8001F7A4 * 0);
        next = cur->next;
        blk->size = after;
        blk->next = next;
        if (prev == NULL) {
            gMemFreeList = (uvMemBlock*)reqEnd;
        } else {
            prev->next = blk;
        }
        cur = blk;
        *padBefore = before;
        *padAfter = 0;
    } else if ((before >= 9) && (after < 8)) {
        cur->size = before;
        *padBefore = 0;
        *padAfter = after;
    } else {
        if (prev == NULL) {
            gMemFreeList = NULL;
        } else {
            prev->next = cur->next;
        }
        *padBefore = before;
        *padAfter = after;
    }
    if (D_8002F7D8 != 0) {
        uvMemSet(addr, 0, origSize);
    }
    return 0;
}

void uvMemReset(s32 fill) {
    uvMemHeapReset();
    D_8001F7A0 = 1;
    D_8001F7A4 = 1;
    D_8001F7A8 = 0;
    D_8001F7AC = 0;
    D_8001F7B0 = 0;
    D_8001F7B4 = 0;
    D_8001F7B8 = 0;
    D_8001F7BC = 0;
    if ((fill != 0) || (D_8002F7D8 != 0) || (D_8001F7D0 != 0)) {
        uvMemFillFree(D_8001F7D0);
        uvMemFillStack(D_8001F7D0);
    }
}

void* _uvMemAllocAlign8(s32 size) {
    return _uvMemAlloc(size, 8);
}

// Bytes from `addr` up to the next multiple of `align` (0 when already aligned). The ROM tests
// the difference and selects 0 or the difference with a branch to the join, the shape of one
// conditional expression; writing the difference into the variable first and clearing it with
// an `if` gives a branch-likely instead.
#define ALIGN_PAD(addr, align) (((align) == (align) - ((addr) & ((align) - 1))) ? 0 : (align) - ((addr) & ((align) - 1)))

// First fit. The size parameter itself becomes the rounded request (held in s0 across the
// _uvMemAddFree call), `origSize` keeps the caller's size for the clearing at the end, and the
// search loop's alignment pad is its own variable `p` (the one after the loop is `pad`).
void* _uvMemAlloc(s32 size, s32 alignment) {
    s32 origSize;
    s32 bestSize;
    s32 pad;
    s32 found;
    uvMemBlock* prev;
    uvMemBlock* bestPrev;
    uvMemBlock* cur;
    uvMemBlock* rest;
    uvMemBlock* best;
    s32 p;

    origSize = size;
    bestSize = -1;
    found = 0;
    prev = NULL;
    bestPrev = NULL;
    if ((size <= 0) || (size >= 0x800000)) {
        return NULL;
    }
    cur = gMemFreeList;
    size = (size + 7) & ~3;
    D_8001F7B8 = 0;
    while (cur != NULL) {
        p = ALIGN_PAD((u32)cur + 4, alignment);
        if (p + size < cur->size) {
            bestSize = cur->size;
            bestPrev = prev;
            found = 1;
            best = cur;
            break;
        }
        prev = cur;
        D_8001F7B8++;
        cur = cur->next;
    }
    D_8001F7BC += D_8001F7B8;
    if ((found == 0) || (bestSize < (u32)size) || (bestSize == -1)) {
        D_8002F7DC = 1;
        return NULL;
    }
    pad = ALIGN_PAD((u32)best + 4, alignment);
    size += pad;
    if (bestPrev == NULL) {
        gMemFreeList = best->next;
    } else {
        bestPrev->next = best->next;
    }
    rest = (uvMemBlock*)((u8*)best + size);
    D_8001F7A0--;
    if (size + 8 < best->size) {
        rest->next = NULL;
        rest->size = best->size - size;
        bestSize = size;
        _uvMemAddFree(rest);
    }
    best = (uvMemBlock*)((u8*)best + pad);
    *(u32*)best = (bestSize / 4) | ((pad >> 2) << 20);
    D_8001F7B0 += D_8001F7A0;
    D_8001F7A8++;
    if (D_8002F7D8 != 0) {
        uvMemSet((u32*)best + 1, 0, origSize);
    }
    return (u32*)best + 1;
}

// The pad is shifted in place (`pad = (pad * 4) >> 20`) so the shift is computed before the size
// test instead of being substituted into the block address; the size is scaled in place for the
// same reason. See the note at the top of the file for `extra` and the extra call arguments.
void _uvMemFree(ptr, extra) void* ptr; s32 extra; {
    u32 hdr;
    u32 pad;
    s32 size;
    uvMemBlock* block;

    hdr = (u32)ptr - 4;
    if (ptr != NULL) {
        pad = ((u32*)ptr)[-1] & 0xF00000;
        pad = (pad * 4) >> 20;
        size = ((u32*)ptr)[-1] & 0xFFFFF;
        size *= 4;
        if ((size >= 0) && (size <= 0x800000)) {
            block = (uvMemBlock*)(hdr - pad);
            block->next = NULL;
            block->size = size;
            _uvMemAddFree(block, extra, hdr);
            D_8001F7B4 += D_8001F7A0;
            D_8001F7AC++;
        }
    }
}

void uvMemFreeRange(void) {
    uvMemBlock* b;
    u32 total;
    u32 max;
    u32 min;

    total = 0;
    max = 0;
    min = -1;
    for (b = gMemFreeList; b != NULL; b = b->next) {
        if (b->size < min) {
            min = b->size;
        }
        if (max < b->size) {
            max = b->size;
        }
        total += b->size;
    }
}

u32 uvMemFreeTotal(void) {
    uvMemBlock* b;
    u32 total;

    total = 0;
    for (b = gMemFreeList; b != NULL; b = b->next) {
        total += b->size;
    }
    return total;
}

void* _uvMemAllocAlign16(s32 size) {
    return _uvMemAlloc(size, 16);
}

void _uvMemFree16(void* ptr) {
    _uvMemFree(ptr);
}

const char D_80021040[] = "Null free head\n";

// module.c: loader of the relocatable code modules (FORM MODU).
// A module is found by its COMM tag, loaded into the heap (interface table, then text, rodata,
// data, bss), relocated from its RELA chunk, and entered with the allocation's address.
#include "common.h"
#include "kernel.h"

u32* gModuleTags;       // COMM tag of every 'UVMO' file table entry
u32* gModuleIfaceSizes; // COMM word 0 of every entry
s16 gModuleCount;

void uvModuleInit(void) {
    s32 i;
    s32 fileIdx;
    void* data;
    u32 size;
    uvModuleComm comm;

    gModuleCount = uvFtGetCount(TAG_UVMO);
    gModuleTags = _uvMemAllocAlign8(gModuleCount * 4);
    gModuleIfaceSizes = _uvMemAllocAlign8(gModuleCount * 4);
    for (i = 0; i < gModuleCount; i++) {
        data = (void*)uvFtGetRomAddr(TAG_UVMO, i);
        if (data != NULL) {
            fileIdx = uvFileReadHeader((s32)data);
            uvFile_80224170(fileIdx, &size, &data, TAG_COMM, 0);
            _uvMediaCopy(&comm, data, size);
            uvFile_80223F30(fileIdx);
            gModuleTags[i] = comm.tag;
            gModuleIfaceSizes[i] = comm.ifaceSize;
        } else {
            gModuleTags[i] = 0;
            gModuleIfaceSizes[i] = 0;
        }
    }
}

s32 uvModuleFind(u32 tag) {
    s32 i;

    for (i = 0; i < gModuleCount; i++) {
        if (tag == gModuleTags[i]) {
            return i;
        }
    }
    return -1;
}

void* uvModuleGetLoaded(u32 tag) {
    s32 idx = uvModuleFind(tag);

    if (idx == -1) {
        return NULL;
    }
    return uvFtGetData(TAG_UVMO, idx);
}

void* uvModuleGet(u32 tag) {
    s32 idx = uvModuleFind(tag);

    if (idx == -1) {
        return NULL;
    }
    return uvModuleGetByIndex(idx);
}

void* uvModuleGetByIndex(s32 idx) {
    return uvFtAcquire(TAG_UVMO, idx);
}

void* uvModuleLoad(u32 romAddr) {
    s32 fileIdx;
    u32 tag;
    u32 size;
    void* chunk;
    u8* code;
    u32 dataSize;
    void* alloc;
    uvModuleComm comm;
    void (*entry)(void*);
    uvModuleComm* c;

    c = &comm;
    fileIdx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(fileIdx, &size, &chunk, 1)) != 0) {
        switch (tag) {
        case TAG_COMM:
            _uvMediaCopy(c, chunk, sizeof(comm));
            _uvMemFree(chunk);
            break;
        case TAG_CODE:
            alloc = _uvMemAllocAlign16(c->ifaceSize + size + c->bssSize);
            code = (u8*)alloc + c->ifaceSize;
            _uvMediaCopy(code, chunk, size);
            _uvMemFree(chunk);
            break;
        case TAG_RELA:
            c->rela = chunk;
            break;
        default:
            _uvMemFree(chunk);
            break;
        }
    }
    uvFile_80223F30(fileIdx);
    dataSize = c->textSize + c->rodataSize + c->dataSize;
    uvMemSet(code + dataSize, 0, c->bssSize);
    uvModuleRelocate(code, c);
    osWritebackDCache(code, c->bssSize + dataSize);
    osInvalDCache(code, c->bssSize + dataSize);
    osInvalICache(code, c->bssSize + dataSize);
    entry = (void (*)(void*))(c->entry + code);
    _uvMemFree(c->rela);
    entry(alloc);
    return alloc;
}

void uvModuleRelease(u32 tag) {
    uvFtRelease(TAG_UVMO, uvModuleFind(tag));
}

// A relocation word: bits 28-31 target section, 26-27 site section, 22-25 type, 0-21 offset in
// halfwords. Each case ends in `continue`, so the loop bound is recomputed on every path; the two
// masks `(hiIns & 0xFFFF) << 16` and `addr & 0xFFFF` produce no instruction but are part of the
// match.
void uvModuleRelocate(u8* base, uvModuleComm* comm) {
    u32 target;
    s32 i;
    u32 targetSec;
    u32 siteSec;
    u32 type;
    u32 offset;
    u8* site;
    u32* hiSite;
    u32 hiPending;
    u32* loSite;
    u32 hiIns;
    u32 lo;
    u32 addr;

    hiPending = 0;
    if (comm->relaCount > 0) {
        i = 0;
        do {
            targetSec = *(u32*)((u8*)comm->rela + i) >> 28;
            siteSec = *(u32*)((u8*)comm->rela + i) & 0x0C000000;
            siteSec >>= 26;
            type = *(u32*)((u8*)comm->rela + i) & 0x03C00000;
            type >>= 22;
            offset = *(u32*)((u8*)comm->rela + i) & 0x3FFFFF;
            offset *= 2;
            switch (targetSec) {
            case 0:
                target = (u32)base;
                break;
            case 1:
                target = (u32)base + comm->textSize;
                break;
            case 2:
                target = (u32)base + comm->textSize + comm->rodataSize;
                break;
            case 3:
                target = (u32)base + comm->textSize + comm->rodataSize + comm->dataSize;
                break;
            }
            switch (siteSec) {
            case 0:
                site = base;
                break;
            case 1:
                site = comm->textSize + base + comm->rodataSize;
                break;
            case 2:
                site = comm->textSize + base;
                break;
            }
            switch (type) {
            case 0:
                hiPending = 1;
                hiSite = (u32*)(site + offset);
                continue;
            case 1:
                loSite = (u32*)(site + offset);
                hiIns = *hiSite;
                lo = *loSite;
                lo &= 0xFFFF;
                addr = ((hiIns & 0xFFFF) << 16) + lo + target;
                if (addr & 0x8000) {
                    addr += 0x10000;
                }
                if (lo & 0x8000) {
                    addr -= 0x10000;
                }
                hiIns = (hiIns & 0xFFFF0000) | ((addr >> 16) & 0xFFFF);
                if (hiPending == 1) {
                    *hiSite = hiIns;
                }
                hiPending = 0;
                ((u16*)loSite)[1] = addr & 0xFFFF;
                continue;
            case 3:
            case 4:
                continue;
            case 2:
                *(u32*)(site + offset) += (target & 0x0FFFFFFF) >> 2;
                continue;
            case 5:
            case 6:
                *(u32*)(site + offset) += target;
                continue;
            }
            continue;
        } while ((i += 4) < comm->relaCount * 4);
    }
}

u32 uvModuleFindByAddr(u32 addr, s32* idxOut) {
    u32 best;
    s32 bestIdx;
    s32 i;
    u32 data;

    best = 0;
    bestIdx = -1;
    for (i = 0; i < uvFtGetCount(TAG_UVMO); i++) {
        data = (u32)uvFtGetData(TAG_UVMO, i);
        if ((data < addr) && (best < data)) {
            bestIdx = i;
            best = data;
        }
    }
    if (idxOut != NULL) {
        *idxOut = bestIdx;
    }
    if (bestIdx == -1) {
        return 0;
    }
    return gModuleTags[bestIdx];
}

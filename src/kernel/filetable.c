// filetable.c: the FORM UVFT file table at ROM 0x237D0. Each asset class (four-character tag) has
// a list of entries: ROM address, loaded data, reference count. Loading a 'UVMO' entry runs the
// module loader; other classes are loaded by the module whose tag is the class tag.
#include "common.h"

// uvFtInit passes the file table's ROM address (a u8 array symbol) to uvFileReadHeader with no
// conversion. MEASURED: through kernel.h's prototype (an s32 parameter) the argument is a
// converted copy of the address, which keeps the address out of a0 (the ROM loads it straight
// into a0 and also subtracts it there); without a prototype in scope it is the same value as the
// subtraction's operand and takes a0. kernel.h's prototype is renamed out of the way while it is
// included, and the function is declared here without one.
#define uvFileReadHeader uvFileReadHeader_kernel_h
#include "kernel.h"
#undef uvFileReadHeader
s32 uvFileReadHeader();


u16 gFtClassCount;
uvFtEntry* gFtCurrentEntry; // entry being loaded while a module's entry function runs
s32 D_8002D9A8;
s32 D_8002D9AC;
u8* D_8002D9B0;
uvFtClass* gFtClasses;
s32 D_8002D9B8;
uvFtPalette* D_8002D9BC;

// ROM positions: the file table and its end, the base of its offsets (the first code module, where
// the file table ends) and the end of the files (linker script symbols)
extern u8 uvft_ROM_START[];
extern u8 uvft_ROM_END[];
extern u8 files_ROM_START[];
extern u8 files_ROM_END[];

void mio0_decompress(void* src, void* dst);

// Reads the file table: counts the classes and their entries, allocates the class array with the
// entry array behind it, and fills both. D_8002D9B8 is a debug flag. The empty test in the entry
// loop and the empty do-while emit no code but decide the register assignment (MEASURED);
// INFERRED: they and the dead `tag`/`count` reads are the remains of
// compiled-out debug prints.
void uvFtInit(void) {
    s32 fileIdx;
    u32 tag;
    s32 count;
    u16 total;
    u32 size;
    u32* data;
    s32 i;
    s32 j;
    uvFtEntry* e;
    u32* src;
    uvFtEntry* entry;

    D_8002D9BC = NULL;
    D_8002D9A8 = files_ROM_END - files_ROM_START;
    D_8002D9AC = uvft_ROM_END - uvft_ROM_START;
    D_8002D9B0 = files_ROM_END;
    fileIdx = uvFileReadHeader(uvft_ROM_START);
    gFtClassCount = 0;
    total = 0;
    while (uvFtReadBlock(fileIdx, &size, (void**)&data, 2) != 0) {
        gFtClassCount++;
        total += size / 4;
    }
    gFtClasses = _uvMemAllocAlign8(gFtClassCount * sizeof(uvFtClass) + total * sizeof(uvFtEntry));
    uvFile_8022427C(fileIdx);
    entry = (uvFtEntry*)((u8*)gFtClasses + gFtClassCount * sizeof(uvFtClass));
    for (i = 0; i < gFtClassCount; i++) {
        gFtClasses[i].tag = uvFtReadBlock(fileIdx, &size, (void**)&data, 1);
        do {
        } while (0);
        e = entry;
        gFtClasses[i].count = size / 4;
        gFtClasses[i].entries = entry;
        src = data;
        for (j = 0; j < gFtClasses[i].count; j++) {
            if (*src == -1) {
                e->romAddr = 0;
            } else {
                e->romAddr = *src + (u32)files_ROM_START;
            }
            e->data = NULL;
            e->unkC = 0;
            e->refs = 0;
            src++;
            e++;
            if (D_8002D9B8 != 0) {
            }
        }
        entry += gFtClasses[i].count;
        _uvMemFree(data);
    }
    uvFile_80223F30(fileIdx);
    if (D_8002D9B8 != 0) {
        for (i = 0; i < gFtClassCount; i++) {
            tag = gFtClasses[i].tag;
            count = gFtClasses[i].count;
        }
    }
}

u16 uvFtGetRefCount(u32 tag, s32 idx) {
    s32 cls = uvFtFindClass(tag);

    if (cls == -1) {
        return 0;
    }
    if (uvFtCheckIndex(cls, idx) == -1) {
        return 0;
    }
    return *(u16*)((u8*)&gFtClasses[cls].entries[idx] + 0xA);
}

u16 uvFtGetCount(u32 tag) {
    s32 cls = uvFtFindClass(tag);

    if (cls == -1) {
        return 0;
    }
    return gFtClasses[cls].count;
}

u32 uvFtGetRomAddr(u32 tag, s32 idx) {
    s32 cls = uvFtFindClass(tag);

    if (cls == -1) {
        return 0;
    }
    if (uvFtCheckIndex(cls, idx) == -1) {
        return 0;
    }
    return gFtClasses[cls].entries[idx].romAddr;
}

void* uvFtGetData(u32 tag, s32 idx) {
    s32 cls = uvFtFindClass(tag);

    if (cls == -1) {
        return NULL;
    }
    if (uvFtCheckIndex(cls, idx) == -1) {
        return NULL;
    }
    return gFtClasses[cls].entries[idx].data;
}

s32 uvFtGetEntryUnkC(u32 tag, s32 idx) {
    s32 cls = uvFtFindClass(tag);

    if (cls == -1) {
        return 0;
    }
    if (uvFtCheckIndex(cls, idx) == -1) {
        return 0;
    }
    return gFtClasses[cls].entries[idx].unkC;
}

void* uvFtLoad(u32 tag, s32 idx) {
    s32 cls;
    uvFtEntry* e;
    s32 i;

    cls = uvFtFindClass(tag);
    if (cls == -1) {
        return NULL;
    }
    e = &gFtClasses[cls].entries[idx];
    if (e->romAddr == 0) {
        e->data = NULL;
        return NULL;
    }
    if ((tag == TAG_UVTX) && (D_8002D9BC != NULL)) {
        for (i = 0; i < D_8002D9BC->count; i++) {
            if (idx == D_8002D9BC->indices[i]) {
                return e->data = uvFtAcquire(TAG_UVTX, D_8002D9BC->values[i]);
            }
        }
    }
    if (tag == TAG_UVMO) {
        gFtCurrentEntry = e;
        e->data = uvModuleLoad(e->romAddr);
        gFtCurrentEntry = NULL;
    } else if (gFtClasses[cls].tag != 0xFFFF) {
        e->data = ((void* (*)(u32))((void**)uvModuleGet(gFtClasses[cls].tag))[1])(e->romAddr);
        uvModuleRelease(gFtClasses[cls].tag);
    } else {
        e->data = (void*)e->romAddr;
    }
    return e->data;
}

void uvFtSetCurrent(void* data) {
    gFtCurrentEntry->data = data;
}

void* uvFtAcquire(u32 tag, s32 idx) {
    uvFtEntry* e;
    s32 cls;

    cls = uvFtFindClass(tag);
    if (cls == -1) {
        return NULL;
    }
    if (uvFtCheckIndex(cls, idx) == -1) {
        return NULL;
    }
    e = &gFtClasses[cls].entries[idx];
    if (++e->refs == 1) {
        e->data = uvFtLoad(tag, idx);
    }
    return e->data;
}

void uvFtRelease(u32 tag, s32 idx) {
    uvFtEntry* e;
    s32 cls;
    s32 i;

    cls = uvFtFindClass(tag);
    if ((cls != -1) && (uvFtCheckIndex(cls, idx) != -1)) {
        e = &gFtClasses[cls].entries[idx];
        if (e->refs != 0) {
            gFtClasses[cls].entries[idx].refs--;
            if (gFtClasses[cls].entries[idx].refs == 0) {
                if ((tag == TAG_UVTX) && (D_8002D9BC != NULL)) {
                    for (i = 0; i < D_8002D9BC->count; i++) {
                        if (idx == D_8002D9BC->indices[i]) {
                            uvFtRelease(TAG_UVTX, D_8002D9BC->values[i]);
                            e->data = NULL;
                            e->unkC = 0;
                            return;
                        }
                    }
                }
                if (e->data != NULL) {
                    uvFtUnload(tag, e->data);
                }
                e->data = NULL;
                e->unkC = 0;
            }
        }
    }
}

void uvFtUnload(u32 tag, void* data) {
    s32 cls = uvFtFindClass(tag);

    if (cls != -1) {
        if (tag == TAG_UVMO) {
            ((void (*)(void))((void**)data)[0])();
            _uvMemFree16(data);
            return;
        }
        ((void (*)(void*))((void**)uvModuleGet(gFtClasses[cls].tag))[2])(data);
        uvModuleRelease(gFtClasses[cls].tag);
    }
}

void uvFtResetRefs(void) {
    s32 i;
    s32 j;

    for (i = 0; i < gFtClassCount; i++) {
        for (j = 0; j < gFtClasses[i].count; j++) {
            gFtClasses[i].entries[j].refs = 0;
        }
    }
}

u32 uvFtReadBlock(s32 fileIdx, u32* sizeOut, void** dataOut, s32 flags) {
    u32 tag;
    void* buf;
    u32 usize;
    void* out;

    tag = uvFileReadBlock(fileIdx, sizeOut, dataOut);
    if (tag != 0) {
        buf = _uvMemAllocAlign8(*sizeOut);
        _uvMediaCopy(buf, *dataOut, *sizeOut);
        *dataOut = buf;
    }
    if (tag == TAG_GZIP) {
        tag = uvMemRead(buf, 4);
        usize = uvMemRead((u8*)buf + 4, 4);
        if (!(flags & 2)) {
            out = _uvMemAllocAlign8(usize);
            mio0_decompress((u8*)buf + 8, out);
            _uvMemFree(buf);
            *dataOut = out;
        }
        *sizeOut = usize;
    }
    return tag;
}

void uvFtReadValue(void* dst, u8** src, u32 size) {
    u64 v;

    if (size <= 8) {
        v = uvMemRead(*src, size);
        *src += size;
        switch (size) {
        case 1:
            *(u8*)dst = v;
            return;
        case 2:
            *(u16*)dst = v;
            return;
        case 4:
            *(u32*)dst = v;
            return;
        case 8:
            *(u64*)dst = v;
            return;
        }
    } else {
        _uvMediaCopy(dst, *src, size);
        *src += size;
    }
}

s32 uvFtFindClass(u32 tag) {
    static s32 D_8001F790 = 0; // index found last time

    if (tag == gFtClasses[D_8001F790].tag) {
        return D_8001F790;
    }
    for (D_8001F790 = 0; D_8001F790 < gFtClassCount; D_8001F790++) {
        if (tag == gFtClasses[D_8001F790].tag) {
            return D_8001F790;
        }
    }
    return -1;
}

s32 uvFtFindClass2(u32 tag) {
    static s32 D_8001F794 = 0; // index found last time

    if (tag == gFtClasses[D_8001F794].tag) {
        return D_8001F794;
    }
    for (D_8001F794 = 0; D_8001F794 < gFtClassCount; D_8001F794++) {
        if (tag == gFtClasses[D_8001F794].tag) {
            return D_8001F794;
        }
    }
    return -1;
}

s32 uvFtCheckIndex(s32 cls, s32 idx) {
    if ((idx < 0) || (idx >= gFtClasses[cls].count)) {
        return -1;
    }
    return 0;
}

u8* uvFtGetClassRomStart(s32 cls) {
    s32 i;
    s32 j;
    u32 addr;

    for (i = cls; i < gFtClassCount; i++) {
        for (j = 0; j < gFtClasses[i].count; j++) {
            addr = gFtClasses[i].entries[j].romAddr;
            if (addr != 0) {
                return (u8*)addr;
            }
        }
    }
    return files_ROM_END;
}

void uvFtGetClassSizes(u32* tags, s32* sizes, s32* countOut, s32 max) {
    s32 i;

    for (i = 0; i < gFtClassCount; i++) {
        if (i >= max) {
            *countOut = max;
            return;
        }
        tags[i] = gFtClasses[i].tag;
        sizes[i] = uvFtGetClassRomStart(i + 1) - uvFtGetClassRomStart(i);
    }
    *countOut = i;
}

void uvFtGetClassMem(u32* tags, s32* mem, s32* countOut, s32 max) {
    s32 j;
    s32 i;

    for (i = 0; i < gFtClassCount; i++) {
        if (i >= max) {
            *countOut = max;
            return;
        }
        tags[i] = gFtClasses[i].tag;
        for (j = 0, mem[i] = 0; j < gFtClasses[i].count; j++) {
            mem[i] += gFtClasses[i].entries[j].unkC;
        }
    }
    *countOut = i;
}

void uvFtFindByAddr(u32* tagOut, s32* idxOut, s32* offsetOut, u32 addr) {
    u32 best;
    s32 i;
    s32 j;
    u32 data;
    s32 bestOffset;
    s32 bestCls;
    s32 bestIdx;

    best = 0x80000000;
    for (i = 0; i < gFtClassCount; i++) {
        for (j = 0; j < gFtClasses[i].count; j++) {
            data = (u32)gFtClasses[i].entries[j].data;
            if ((data < addr) && (best < data)) {
                bestCls = i;
                bestIdx = j;
                best = data;
                bestOffset = addr - data;
            }
        }
    }
    if (best != 0x80000000) {
        *tagOut = gFtClasses[bestCls].tag;
        *idxOut = bestIdx;
        *offsetOut = bestOffset;
        return;
    }
    *tagOut = TAG_CODE;
    *idxOut = 0;
    *offsetOut = addr - best;
}

void uvFtSetPalette(s32 idx) {
    if (idx == 0xFFFF) {
        D_8002D9BC = NULL;
    } else {
        D_8002D9BC = uvFtGetData(TAG_UVTP, idx);
    }
    if (D_8002D9BC != NULL) {
    }
}

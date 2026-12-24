// filesystem.c: Pilotwings 64's kernel filesystem (src/kernel/filesystem.c of Pilotwings64Decomp,
// MIT; see docs/THIRD_PARTY.md), with Beetle's changes: ten open files instead of one, an address
// getter, 'PAD ' chunks skipped, no GZIP handling here (filetable.c does it) and no debug strings.
#include "common.h"
#include "kernel.h"
#include "macros.h"

uvFileState D_8002D9C0[10];

s32 uvFileReadHeader(s32 addr) {
    uvFileState* ptr;
    s32 idx;

    ptr = D_8002D9C0;
    for (idx = 0; idx != ARRAY_COUNT(D_8002D9C0); idx++) {
        if (ptr->address == 0) {
            break;
        }
        ptr++;
    }
    if (idx == ARRAY_COUNT(D_8002D9C0)) {
        *(s32*)0 = 0;
        return -1;
    }
    ptr->address = addr;
    ptr->length = (u32)uvMemRead((void*)(addr + 4), 4) + 8;
    ptr->tag = (u32)uvMemRead((void*)(addr + 8), 4);
    uvFile_8022427C(idx);
    return idx;
}

void uvFile_80223F30(s32 idx) {
    if ((idx >= 0) && (idx < ARRAY_COUNT(D_8002D9C0))) {
        D_8002D9C0[idx].address = 0;
    }
}

u32 uvFileGetCurAddress(s32 idx) {
    return D_8002D9C0[idx].address;
}

u32 uvFileGetCurLength(s32 idx) {
    return D_8002D9C0[idx].length;
}

u32 uvFileGetCurTag(s32 idx) {
    return D_8002D9C0[idx].tag;
}

u32 uvFileReadBlock(s32 idx, u32* sizeOut, void** arg2) {
    uvFileState* dataInfo;
    u32 tag;
    u32 tmpSize;

    if (sizeOut == NULL) {
        sizeOut = &tmpSize;
    }
    dataInfo = &D_8002D9C0[idx];
    if (dataInfo->offset >= dataInfo->length) {
        return 0;
    }
    do {
        tag = (u32)uvMemRead((void*)(dataInfo->address + dataInfo->offset), 4);
        *sizeOut = (u32)uvMemRead((void*)(dataInfo->address + dataInfo->offset + 4), 4);
        *arg2 = (void*)(dataInfo->address + dataInfo->offset + 8);
        dataInfo->offset += *sizeOut + 8;
    } while (tag == TAG_PAD);
    return tag;
}

u32 uvFile_80224170(s32 idx, void* arg1, void** arg2, u32 tag, s32 count) {
    uvFileState* sp30;
    s32 n;
    u32 outTag;
    u32 offsetTemp;

    sp30 = &D_8002D9C0[idx];
    n = 0;
    offsetTemp = sp30->offset;
    uvFile_8022427C(idx);

    while ((outTag = uvFileReadBlock(idx, (u32*)arg1, arg2))) {
        if (outTag == tag) {
            if (n++ >= count) {
                break;
            }
        }
    }
    sp30->offset = offsetTemp;
    return outTag;
}

void uvFile_8022427C(s32 idx) {
    D_8002D9C0[idx].offset = 0xC;
}

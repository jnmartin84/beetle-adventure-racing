// uvjanimld_rom.o: loader of the file table's 'UVAN' class (joint animations). The COMM chunk holds
// the animation header and a list of parts; each part has keys (a frame number with flag bits, and
// optional rotation, translation and scale), and a frame-to-key table when one is allocated.
// Pilotwings 64's uvJanimLoad (src/kernel/anim.c, Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md)
// is the older form of this loader.
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z, w;
} AnimQuat; // size = 0x10

typedef struct {
    f32 x, y, z;
} AnimVec3; // size = 0xC

typedef struct AnimPart {
    struct AnimPart* next;
    u16 unk4;
    u16 keyCount;
    u8* frameKeys;          // key index of every frame
    u16* keyFrames;         // frame number of every key
    AnimVec3* translations;
    AnimVec3* scales;
    AnimQuat* rotations;
    u8* unk1C;
} AnimPart; // size = 0x20

typedef struct {
    u16 unk0;
    u16 frameCount;
    u16 unk4;
    u16 unk6;
    u8 unk8;
    u8 partCount;
    AnimPart* parts;
} ParsedUVAN; // size = 0x10

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVAN* (*load)(s32 romAddr);
    void (*release)(ParsedUVAN* anim);
} JanimLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVAN_00048(void);
ParsedUVAN* uvJanimLoad(s32 romAddr);
void func_UVAN_00610(ParsedUVAN* anim);

void func_UVAN_00000(JanimLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = uvJanimLoad;
    iface->unk00 = func_UVAN_00048;
    iface->release = func_UVAN_00610;
}

void func_UVAN_00048(void) {
}

ParsedUVAN* uvJanimLoad(s32 romAddr) {
    ParsedUVAN* anim;
    AnimPart* newPart;
    AnimPart* part;
    u32 size;
    void* src;
    void* buf;
    s32 idx;
    s32 p;
    u32 tag;
    s32 i;
    u8* ptr;
    s32 f;
    u8 flags;
    s32 hasRot;
    s32 hasTrans;
    s32 hasScale;
    u16 key;

    part = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ptr = buf;
                anim = (ParsedUVAN*)_uvMemAllocAlign8(sizeof(ParsedUVAN));
                uvFtReadValue(&anim->unk0, &ptr, sizeof(anim->unk0));
                uvFtReadValue(&anim->frameCount, &ptr, sizeof(anim->frameCount));
                uvFtReadValue(&anim->unk4, &ptr, sizeof(anim->unk4));
                uvFtReadValue(&anim->unk8, &ptr, sizeof(anim->unk8));
                uvFtReadValue(&anim->partCount, &ptr, sizeof(anim->partCount));
                anim->unk6 = anim->frameCount / anim->unk4;
                for (p = 0; p < anim->partCount; p++) {
                    // everything below reads the list tail, not the new allocation: the two hold the
                    // same value, but reading newPart gives the saved registers another priority order
                    // (MEASURED: 81 words differ)
                    newPart = (AnimPart*)_uvMemAllocAlign8(sizeof(AnimPart));
                    if (part != NULL) {
                        part->next = newPart;
                        part = newPart;
                    } else {
                        anim->parts = newPart;
                        part = newPart;
                    }
                    uvFtReadValue(&part->keyCount, &ptr, sizeof(part->keyCount));
                    uvFtReadValue(&part->unk4, &ptr, sizeof(part->unk4));
                    uvFtReadValue(&flags, &ptr, sizeof(flags));
                    part->translations = NULL;
                    part->next = NULL;
                    part->rotations = NULL;
                    part->scales = NULL;
                    part->frameKeys = NULL;
                    part->unk1C = NULL;
                    part->keyFrames = (u16*)_uvMemAllocAlign8(part->keyCount * sizeof(u16));
                    if (flags & 1) {
                        part->rotations = (AnimQuat*)_uvMemAllocAlign8(part->keyCount * sizeof(AnimQuat));
                        part->unk1C = (u8*)_uvMemAllocAlign8(part->keyCount * sizeof(u8));
                    }
                    if (flags & 2) {
                        part->translations = (AnimVec3*)_uvMemAllocAlign8(part->keyCount * sizeof(AnimVec3));
                    }
                    if (flags & 4) {
                        part->scales = (AnimVec3*)_uvMemAllocAlign8(part->keyCount * sizeof(AnimVec3));
                    }
                    for (i = 0; i < part->keyCount; i++) {
                        uvFtReadValue(&key, &ptr, sizeof(key));
                        if (part->unk1C != NULL) {
                            part->unk1C[i] = (key & 0x8000) != 0;
                        }
                        hasRot = (key & 0x4000) != 0;
                        hasTrans = (key & 0x2000) != 0;
                        hasScale = (key & 0x1000) != 0;
                        part->keyFrames[i] = key & 0xFFF;
                        if (hasRot) {
                            uvFtReadValue(&part->rotations[i].x, &ptr, sizeof(f32));
                            uvFtReadValue(&part->rotations[i].y, &ptr, sizeof(f32));
                            uvFtReadValue(&part->rotations[i].z, &ptr, sizeof(f32));
                            uvFtReadValue(&part->rotations[i].w, &ptr, sizeof(f32));
                        } else if (part->rotations != NULL) {
                            part->rotations[i].x = 0.0f;
                            part->rotations[i].y = 0.0f;
                            part->rotations[i].z = 0.0f;
                            part->rotations[i].w = 1.0f;
                        }
                        if (hasTrans) {
                            uvFtReadValue(&part->translations[i].x, &ptr, sizeof(f32));
                            uvFtReadValue(&part->translations[i].y, &ptr, sizeof(f32));
                            uvFtReadValue(&part->translations[i].z, &ptr, sizeof(f32));
                        } else if (part->translations != NULL) {
                            part->translations[i].x = 0.0f;
                            part->translations[i].y = 0.0f;
                            part->translations[i].z = 0.0f;
                        }
                        if (hasScale) {
                            uvFtReadValue(&part->scales[i].x, &ptr, sizeof(f32));
                            uvFtReadValue(&part->scales[i].y, &ptr, sizeof(f32));
                            uvFtReadValue(&part->scales[i].z, &ptr, sizeof(f32));
                        } else if (part->scales != NULL) {
                            part->scales[i].x = 1.0f;
                            part->scales[i].y = 1.0f;
                            part->scales[i].z = 1.0f;
                        }
                    }
                    if (part->frameKeys != NULL) {
                        f = 0;
                        i = 0;
                        for (; f < anim->frameCount; f++) {
                            while (f >= part->keyFrames[i + 1] && i + 1 < part->keyCount) {
                                i++;
                            }
                            part->frameKeys[f] = i;
                        }
                    }
                }
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return anim;
}

void func_UVAN_00610(ParsedUVAN* anim) {
    AnimPart** parts;
    s32 i;
    AnimPart* part;
    ParsedUVAN* a = anim;

    parts = (AnimPart**)_uvMemAllocAlign8(anim->partCount * sizeof(AnimPart*));
    part = NULL;
    for (i = 0; i < a->partCount; i++) {
        if (part != NULL) {
            part = part->next;
        } else {
            part = anim->parts;
        }
        parts[i] = part;
    }
    for (i = 0; i < a->partCount; i++) {
        part = parts[i];
        if (part->scales != NULL) {
            _uvMemFree(part->scales);
        }
        if (part->translations != NULL) {
            _uvMemFree(part->translations);
        }
        if (part->rotations != NULL) {
            _uvMemFree(part->unk1C);
            _uvMemFree(part->rotations);
        }
        _uvMemFree(part->keyFrames);
        _uvMemFree(part);
    }
    _uvMemFree(parts);
    _uvMemFree(anim);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(JanimLoaderInterface*);
} D_UVAN_D00000 = { 0xC, 0, func_UVAN_00000 };

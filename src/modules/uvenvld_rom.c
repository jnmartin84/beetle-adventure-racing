// uvenvld_rom.o: loader of the file table's 'UVEN' class (environments). _uvParseUVEN is
// Pilotwings 64's function of the same name (src/kernel/texture.c, Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) reworked for Beetle's 0x60-byte environment: the fixed part is read first,
// every listed model is acquired from the file table, and a fogged environment gets a 0x200-byte
// table built by the environment module (UENV).
#include "common.h"
#include "kernel.h"

// Pilotwings 64 uvEnvModel
typedef struct {
    u16 modelId;
    u8 flag;
} uvEnvModel; // size = 0x4

typedef struct {
    u8 unk0[0x1D];
    u8 fogEnabled;
    u8 unk1E[0x30 - 0x1E];
    uvEnvModel* modelTable;
    u8 modelCount;
    s32 unk38;
    f32 unk3C;
    f32 unk40;
    void* fogTable;
    u8 unk48[0x5C - 0x48];
    s32 unk5C;
} ParsedUVEN; // size = 0x60

// interface table of the environment module (tag UENV)
typedef struct {
    void (*unk00)(void);
    void (*buildFogTable)(f32, f32, void* table, ParsedUVEN* env);
} UenvInterface;

// interface table the loader allocates in front of this module (COMM header size 0xC)
typedef struct {
    void (*unk00)(void);
    ParsedUVEN* (*load)(s32 romAddr);
    void (*release)(ParsedUVEN* env);
} EnvLoaderInterface;

void uvFtReadValue(void* dst, u8** src, u32 size);

void func_UVEN_00048(void);
ParsedUVEN* func_UVEN_00050(s32 romAddr);
ParsedUVEN* _uvParseUVEN(u8* src);
void func_UVEN_0026C(ParsedUVEN* env);

void func_UVEN_00000(EnvLoaderInterface* iface) {
    uvFtSetCurrent(iface);
    iface->load = func_UVEN_00050;
    iface->unk00 = func_UVEN_00048;
    iface->release = func_UVEN_0026C;
}

void func_UVEN_00048(void) {
}

ParsedUVEN* func_UVEN_00050(s32 romAddr) {
    s32 idx;
    u32 tag;
    u32 size;
    void* src;
    void* buf;
    ParsedUVEN* ret;

    ret = NULL;
    idx = uvFileReadHeader(romAddr);
    while ((tag = uvFtReadBlock(idx, &size, &src, 1)) != 0) {
        switch (tag) {
            case 'COMM':
                buf = src;
                ret = _uvParseUVEN(buf);
                _uvMemFree(buf);
                break;
            default:
                break;
        }
    }
    uvFile_80223F30(idx);
    return ret;
}

ParsedUVEN* _uvParseUVEN(u8* src) {
    ParsedUVEN* uven;
    s32 i;
    UenvInterface* env;

    uven = (ParsedUVEN*)_uvMemAllocAlign8(sizeof(ParsedUVEN));
    uvFtReadValue(uven, &src, sizeof(ParsedUVEN));
    uven->unk38 = 0;
    uven->unk5C = 0;
    if (uven->modelCount > 0) {
        uven->modelTable = (uvEnvModel*)_uvMemAllocAlign8(uven->modelCount * sizeof(uvEnvModel));
    } else {
        uven->modelTable = NULL;
    }
    for (i = 0; i < uven->modelCount; i++) {
        uvFtReadValue(&uven->modelTable[i].modelId, &src, sizeof(uven->modelTable[i].modelId));
        uvFtAcquire('UVMD', uven->modelTable[i].modelId);
        uvFtReadValue(&uven->modelTable[i].flag, &src, sizeof(uven->modelTable[i].flag));
    }
    if (uven->fogEnabled == 0) {
        uven->fogTable = NULL;
    } else {
        env = uvModuleGet('UENV');
        uven->fogTable = _uvMemAlloc(0x200, 8);
        env->buildFogTable(uven->unk3C, uven->unk40, uven->fogTable, uven);
        uvModuleRelease('UENV');
    }
    return uven;
}

// the loop condition reads the environment through a second variable: the ROM keeps the parameter
// in two saved registers (MEASURED: one variable leaves 44 of 45 words differing; the copy read in
// the loop body instead is merged by copy propagation)
void func_UVEN_0026C(ParsedUVEN* env) {
    s32 i;
    ParsedUVEN* uven = env;

    if (env->fogTable != NULL) {
        _uvMemFree(env->fogTable);
    }
    if (env->modelCount != 0) {
        for (i = 0; i < uven->modelCount; i++) {
            uvFtRelease('UVMD', env->modelTable[i].modelId);
        }
        _uvMemFree(env->modelTable);
    }
    _uvMemFree(env);
}

// module descriptor: interface size 0xC, entry function
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(EnvLoaderInterface*);
} D_UVEN_D00000 = { 0xC, 0, func_UVEN_00000 };

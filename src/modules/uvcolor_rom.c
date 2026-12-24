// uvcolor_rom.o: engine colour module (COLR): scene and texture tinting in RGB and HSV.
// Most functions are unchanged from Pilotwings 64's src/kernel/code_8170.c
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md); the Pilotwings 64 name of each
// address-named function is given in a comment above it.
#include "common.h"
#include "macros.h"

// the parts of the level objects (UVCT contour, UVMD model, UVTX texture) this module reads
typedef struct {
    Vtx* vtxTable;
    u16 vtxCount;
    u8 pad6[0x28 - 0x6];
    f32 unk28;
} ColorUVCT;

typedef struct {
    u8 pad0[0x14];
    f32 unk14;
    Vtx* vtxTable;
    u16 vtxCount;
} ColorUVMD;

typedef struct {
    u8 pad0[0xD];
    u8 unkD;
    u8 padE[0x14 - 0xE];
    u16 size;
    u8 pad16[0x22 - 0x16];
    u8 unk22;
    u8 pad23[0x28 - 0x23];
    f32 unk28;
    void* unk2C;
} ColorUVTX;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0x74];
    void (*waitForMesg)(void);
} GfxManagerInterface;

// interface table the loader allocates in front of this module (COMM header size 0x20)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, f32, f32, f32);
    void (*unk08)(s32);
    void (*unk0C)(s32, f32, f32, f32);
    void (*dbColorModel)(s32, f32, f32, f32, f32);
} ColorInterface;

extern void func_800019A8(void* iface);
extern GfxManagerInterface* func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern s32 func_80001654(s32 tag);
extern void* func_80001724(s32 tag, s32 index);

s32 D_COLR_D00000 = -1; // Pilotwings 64 D_80248DD4

static f32 D_COLR_B00000; // Pilotwings 64 D_80263748
static f32 D_COLR_B00004;
static f32 D_COLR_B00008;
static f32 D_COLR_B0000C;
static f32 D_COLR_B00010;
static f32 D_COLR_B00014;
static f32 D_COLR_B00018;
static f32 D_COLR_B0001C;
static f32 D_COLR_B00020;
static f32 D_COLR_B00024;
static f32 D_COLR_B00028;
static f32 D_COLR_B0002C; // Pilotwings 64 D_80263774
static GfxManagerInterface* D_COLR_B00030;

void func_COLR_00000(ColorInterface* iface);
void func_COLR_00070(void);
void func_COLR_00094(s32 arg0, f32 arg1, f32 arg2, f32 arg3);
void func_COLR_00120(s32 arg0);
void func_COLR_00520(s32 arg0, f32 arg1, f32 arg2, f32 arg3);
void uvDbColorModel(s32 modelId, f32 arg1, f32 arg2, f32 arg3, f32 arg4);
void func_COLR_005FC(s32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6);
void func_COLR_00950(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4);
void func_COLR_01110(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4);
void func_COLR_01488(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6);
void func_COLR_02B10(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6);
void func_COLR_04354(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);
void func_COLR_04C54(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9);
void func_COLR_065E4(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9);
void func_COLR_08044(f32 arg0, f32 arg1, f32 arg2, f32* arg3, f32* arg4, f32* arg5);
void func_COLR_081D0(f32 arg0, f32 arg1, f32 arg2, f32* arg3, f32* arg4, f32* arg5);
void func_COLR_083F0(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7);

// IDO's assembler breaks instruction-scheduling ties by source line number. The ROM issues the
// GMGR tag load right after the first table address, so the lookup call must carry the line
// number of the first table store: the first #line gives it that number, the second restores
// the file's real numbering.
void func_COLR_00000(ColorInterface* iface) {
    func_800019A8(iface);
    iface->unk00 = func_COLR_00070;
    iface->unk04 = func_COLR_00094;
    iface->unk08 = func_COLR_00120;
    iface->unk0C = func_COLR_00520;
    iface->dbColorModel = uvDbColorModel;
#line 96
    D_COLR_B00030 = func_80003520('GMGR');
#line 104
}

void func_COLR_00070(void) {
    func_80003760('GMGR');
}

// Pilotwings 64 func_8020F5A4
void func_COLR_00094(s32 arg0, f32 arg1, f32 arg2, f32 arg3) {
    if (arg0 == 1) {
        func_COLR_005FC(arg0, D_COLR_B0000C, D_COLR_B00010, D_COLR_B00014, arg1, arg2, arg3);
    } else {
        func_COLR_005FC(arg0, D_COLR_B00000, D_COLR_B00004, D_COLR_B00008, arg1, arg2, arg3);
    }
}

// Pilotwings 64 func_8020F630
void func_COLR_00120(s32 arg0) {
    f32 var_fv1;
    f32 var_fa0;
    f32 var_fa1;
    s32 i;
    s32 count;

    D_COLR_B00030->waitForMesg();

    count = func_80001654('UVCT');
    for (i = 0; i < count; i++) {
        ColorUVCT* uvct = func_80001724('UVCT', i);
        if (uvct == NULL) {
            continue;
        }
        if (uvct->unk28 != 0.0f) {
            if (arg0 == 0) {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B00000) * uvct->unk28);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00004) * uvct->unk28);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00008) * uvct->unk28);
                func_COLR_00950(uvct->vtxTable, uvct->vtxCount, var_fv1, var_fa0, var_fa1);
            } else {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B0000C) * uvct->unk28);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00010) * uvct->unk28);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00014) * uvct->unk28);
                func_COLR_01110(uvct->vtxTable, uvct->vtxCount, var_fv1, var_fa0, var_fa1);
            }
        }
    }

    count = func_80001654('UVMD');
    for (i = 0; i < count; i++) {
        ColorUVMD* uvmd = func_80001724('UVMD', i);
        if (uvmd == NULL) {
            continue;
        }
        if (uvmd->unk14 != 0.0f) {
            if (arg0 == 0) {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B00000) * uvmd->unk14);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00004) * uvmd->unk14);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00008) * uvmd->unk14);
                func_COLR_00950(uvmd->vtxTable, uvmd->vtxCount, var_fv1, var_fa0, var_fa1);
            } else {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B0000C) * uvmd->unk14);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00010) * uvmd->unk14);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00014) * uvmd->unk14);
                func_COLR_01110(uvmd->vtxTable, uvmd->vtxCount, var_fv1, var_fa0, var_fa1);
            }
        }
    }

    count = func_80001654('UVTX');
    for (i = 0; i < count; i++) {
        ColorUVTX* uvtx = func_80001724('UVTX', i);
        if (uvtx == NULL) {
            continue;
        }
        if (uvtx->unk28 != 0.0f) {
            if (arg0 == 0) {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B00000) * uvtx->unk28);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00004) * uvtx->unk28);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00008) * uvtx->unk28);
                func_COLR_02B10(uvtx->unk22, uvtx->unkD, uvtx->size, uvtx->unk2C, var_fv1, var_fa0, var_fa1);
            } else {
                var_fv1 = 1.0f - ((1.0f - D_COLR_B0000C) * uvtx->unk28);
                var_fa0 = 1.0f - ((1.0f - D_COLR_B00010) * uvtx->unk28);
                var_fa1 = 1.0f - ((1.0f - D_COLR_B00014) * uvtx->unk28);
                func_COLR_01488(uvtx->unk22, uvtx->unkD, uvtx->size, uvtx->unk2C, var_fv1, var_fa0, var_fa1);
            }
        }
    }
}

// Pilotwings 64 func_8020F99C
void func_COLR_00520(s32 arg0, f32 arg1, f32 arg2, f32 arg3) {
    if (arg0 == 1) {
        D_COLR_B0000C = arg1;
        D_COLR_B00010 = arg2;
        D_COLR_B00014 = arg3;
    } else {
        D_COLR_B00000 = arg1;
        D_COLR_B00004 = arg2;
        D_COLR_B00008 = arg3;
    }
}

void uvDbColorModel(s32 modelId, f32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    ColorUVMD* uvmd;

    uvmd = func_80001724('UVMD', modelId);
    if (uvmd != NULL) {
        D_COLR_B00030->waitForMesg();
        func_COLR_04354(uvmd->vtxTable, uvmd->vtxCount, arg1, arg2, arg3, arg4, arg4, arg4);
    }
}

// Pilotwings 64 func_8020F298
void func_COLR_005FC(s32 arg0, f32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6) {
    f32 temp_fa0;
    f32 temp_fv1;
    f32 temp_fv0;
    s32 i;
    s32 count;

    D_COLR_B00018 = arg1;
    D_COLR_B0001C = arg2;
    D_COLR_B00020 = arg3;
    D_COLR_B00024 = arg4;
    D_COLR_B00028 = arg5;
    D_COLR_B0002C = arg6;
    D_COLR_D00000 = 0;
    D_COLR_B00030->waitForMesg();

    count = func_80001654('UVCT');
    for (i = 0; i < count; i++) {
        ColorUVCT* uvct = func_80001724('UVCT', i);
        if (uvct == NULL) {
            continue;
        }
        if (uvct->unk28 != 0.0f) {
            temp_fv0 = 1.0f - (uvct->unk28 * arg4);
            temp_fv1 = 1.0f - (uvct->unk28 * arg5);
            temp_fa0 = 1.0f - (uvct->unk28 * arg6);
            if (arg0 == 0) {
                func_COLR_04354(uvct->vtxTable, uvct->vtxCount, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            } else {
                func_COLR_083F0(uvct->vtxTable, uvct->vtxCount, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            }
        }
    }

    count = func_80001654('UVMD');
    for (i = 0; i < count; i++) {
        ColorUVMD* uvmd = func_80001724('UVMD', i);
        if (uvmd == NULL) {
            continue;
        }
        if (uvmd->unk14 != 0.0f) {
            temp_fv0 = 1.0f - (uvmd->unk14 * arg4);
            temp_fv1 = 1.0f - (uvmd->unk14 * arg5);
            temp_fa0 = 1.0f - (uvmd->unk14 * arg6);
            if (arg0 == 0) {
                func_COLR_04354(uvmd->vtxTable, uvmd->vtxCount, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            } else {
                func_COLR_083F0(uvmd->vtxTable, uvmd->vtxCount, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            }
        }
    }

    count = func_80001654('UVTX');
    for (i = 0; i < count; i++) {
        ColorUVTX* uvtx = func_80001724('UVTX', i);
        if (uvtx == NULL) {
            continue;
        }
        if (uvtx->unk28 != 0.0f) {
            temp_fv0 = 1.0f - (uvtx->unk28 * arg4);
            temp_fv1 = 1.0f - (uvtx->unk28 * arg5);
            temp_fa0 = 1.0f - (uvtx->unk28 * arg6);
            if (arg0 == 0) {
                func_COLR_065E4(uvtx->unk22, uvtx->unkD, uvtx->size, uvtx->unk2C, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            } else {
                func_COLR_04C54(uvtx->unk22, uvtx->unkD, uvtx->size, uvtx->unk2C, arg1, arg2, arg3, temp_fv0, temp_fv1, temp_fa0);
            }
        }
    }
}

// Pilotwings 64 func_8020E760
void func_COLR_00950(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    s32 i;
    Vtx* temp_a3;
    f32 temp_fa0;
    f32 var_fv0;

    for (i = 0; i < arg1; i++) {
        temp_a3 = &arg0[i];
        temp_fa0 = temp_a3->v.cn[0];
        if (temp_a3->v.flag != 0) {
            var_fv0 = arg2 * temp_fa0;
        } else {
            var_fv0 = arg2 * arg2 * arg2 * temp_fa0;
        }
        temp_a3->v.cn[0] = var_fv0;
        temp_fa0 = temp_a3->v.cn[1];
        if (temp_a3->v.flag != 0) {
            var_fv0 = arg3 * temp_fa0;
        } else {
            var_fv0 = arg3 * arg3 * arg3 * temp_fa0;
        }
        temp_a3->v.cn[1] = var_fv0;
        temp_fa0 = temp_a3->v.cn[2];
        if (temp_a3->v.flag != 0) {
            var_fv0 = arg4 * temp_fa0;
        } else {
            var_fv0 = arg4 * arg4 * arg4 * temp_fa0;
        }
        temp_a3->v.cn[2] = var_fv0;
    }
}

// Pilotwings 64 func_8020EF20
void func_COLR_01110(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4) {
    s32 i;
    Vtx* temp_s0;
    f32 spBC;
    f32 spB8;
    f32 spB4;
    f32 var_fa0;
    f32 var_fa1;
    f32 var_fv0;
    f32 spA4;
    f32 spA0;
    f32 sp9C;

    for (i = 0; i < arg1; i++) {
        temp_s0 = &arg0[i];

        func_COLR_08044(temp_s0->v.cn[0] / 255.0f, temp_s0->v.cn[1] / 255.0f, temp_s0->v.cn[2] / 255.0f, &spBC, &spB8, &spB4);
        if (temp_s0->v.flag != 0) {
            var_fa0 = arg2 * spBC;
            var_fa1 = arg3 * spB8;
            var_fv0 = arg4 * spB4;
        } else {
            var_fa0 = arg2 * spBC;
            var_fa1 = arg3 * spB8;
            var_fv0 = arg4 * arg4 * arg4 * spB4;
        }
        func_COLR_081D0(var_fa0, var_fa1, var_fv0, &spA4, &spA0, &sp9C);
        temp_s0->v.cn[0] = spA4 * 255.0f;
        temp_s0->v.cn[1] = spA0 * 255.0f;
        temp_s0->v.cn[2] = sp9C * 255.0f;
    }
}

// Pilotwings 64 func_8020D0D8
void func_COLR_01488(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6) {
    s32 i;
    f32 sp90;
    f32 sp8C;
    f32 sp88;
    u16* var_s0;
    u8* var_v0;
    f32 temp_fv1;
    f32 temp_fa0;
    s32 pad;
    f32 sp70;
    f32 sp6C;
    f32 sp68;
    s32 pad2[2];

    switch (arg0) {
    case 4:
        var_s0 = arg3;
        for (i = 0; i < arg2 / 2; i++) {
            func_COLR_08044(((s32)(var_s0[i] & 0xF800) >> 0xB) / 31.0f, ((s32)(var_s0[i] & 0x7C0) >> 6) / 31.0f, ((s32)(var_s0[i] & 0x3E) >> 1) / 31.0f, &sp90,
                          &sp8C, &sp88);
            func_COLR_081D0(arg4 * sp90, arg5 * sp8C, arg6 * sp88, &sp70, &sp6C, &sp68);
            sp70 *= 31.0f;
            sp6C *= 31.0f;
            sp68 *= 31.0f;
            var_s0[i] = ((s32)sp70 << 11) | ((s32)sp6C << 6) | ((s32)sp68 << 1) | (var_s0[i] & 1);
        }
        break;
    case 2:
        switch (arg1) {
        case 4:
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_v0[i] & 0xE) >> 1;
                var_v0[i] = (var_v0[i] & 0xF1) | (((s32)(arg6 * temp_fa0)) << 1);
                temp_fa0 = (var_v0[i] & 0xE0) >> 5;
                var_v0[i] = (((s32)(arg6 * temp_fa0)) << 5) | (var_v0[i] & 0x1F);
            }
            break;
        case 8:
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_v0[i] & 0xF0) >> 4;
                var_v0[i] = ((((s32)(arg6 * temp_fa0)) & 0xF) << 4) | (var_v0[i] & 0xF);
            }
            break;
        case 16:
            var_s0 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = (var_s0[i] & 0xFF00) >> 8;
                var_s0[i] = ((((s32)(arg6 * temp_fa0)) & 0xFF) << 8) | (var_s0[i] & 0xFF);
            }
            break;
        }
        break;
    case 1:
        switch (arg1) {
        case 4:
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_v0[i] & 0xF;
                var_v0[i] = (var_v0[i] & 0xF0) | (((s32)(arg6 * temp_fa0)) & 0xF);
                temp_fa0 = (var_v0[i] & 0xF0) >> 4;
                var_v0[i] = ((((s32)(arg6 * temp_fa0)) & 0xF) << 4) | (var_v0[i] & 0xF);
            }
            break;
        case 8:
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_v0[i];
                var_v0[i] = arg6 * temp_fa0;
            }
            break;
        case 16:
            var_s0 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = var_s0[i];
                var_s0[i] = arg6 * temp_fa0;
            }
            break;
        }
        break;
    }
}

// Pilotwings 64 func_8020B894
void func_COLR_02B10(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6) {
    f32 var_fv1;
    u16* var_a1;
    u8* var_a0;
    s32 i;
    f32 r;
    f32 g;
    f32 b;
    f32 temp_fa0;

    if (arg5 < arg4) {
        if (arg6 < arg4) {
            var_fv1 = arg4;
        } else {
            var_fv1 = arg6;
        }
    } else {
        if (arg6 < arg5) {
            var_fv1 = arg5;
        } else {
            var_fv1 = arg6;
        }
    }
    switch (arg0) {
    case 4:
        var_a1 = arg3;
        for (i = 0; i < arg2 / 2; i++) {
            r = (var_a1[i] & 0xF800) >> 11;
            g = (var_a1[i] & 0x7C0) >> 6;
            b = (var_a1[i] & 0x3E) >> 1;
            var_a1[i] = ((s32)(r * arg4) << 11) | ((s32)(g * arg5) << 6) | ((s32)(b * arg6) << 1) | (var_a1[i] & 1);
        }
        break;
    case 2:
        switch (arg1) {
        case 4:
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_a0[i] & 0xE) >> 1;
                var_a0[i] = (var_a0[i] & 0xF1) | (((s32)(var_fv1 * temp_fa0)) << 1);
                temp_fa0 = (var_a0[i] & 0xE0) >> 5;
                var_a0[i] = (((s32)(var_fv1 * temp_fa0)) << 5) | (var_a0[i] & 0x1F);
            }
            break;
        case 8:
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_a0[i] & 0xF0) >> 4;
                var_a0[i] = ((((s32)(var_fv1 * temp_fa0)) & 0xF) << 4) | (var_a0[i] & 0xF);
            }
            break;
        case 16:
            var_a1 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = (var_a1[i] & 0xFF00) >> 8;
                var_a1[i] = ((((s32)(var_fv1 * temp_fa0)) & 0xFF) << 8) | (var_a1[i] & 0xFF);
            }
            break;
        }
        break;
    case 1:
        switch (arg1) {
        case 4:
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_a0[i] & 0xF;
                var_a0[i] = (var_a0[i] & 0xF0) | (((s32)(var_fv1 * temp_fa0)) & 0xF);
                temp_fa0 = (var_a0[i] & 0xF0) >> 4;
                var_a0[i] = ((((s32)(var_fv1 * temp_fa0)) & 0xF) << 4) | (var_a0[i] & 0xF);
            }
            break;
        case 8:
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_a0[i];
                var_a0[i] = var_fv1 * temp_fa0;
            }
            break;
        case 16:
            var_a1 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = var_a1[i];
                var_a1[i] = var_fv1 * temp_fa0;
            }
            break;
        }
        break;
    }
}

// Pilotwings 64 func_8020ABAC
void func_COLR_04354(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    s32 i;
    f32 temp_ft4;
    f32 temp_ft5;
    f32 temp_fs3;
    f32 temp_fs5;
    f32 sp40;
    f32 sp3C;
    Vtx* temp_a3;
    f32 temp_fa0;
    f32 var_fv0;

    temp_ft4 = arg5 * arg5 * arg5;
    temp_ft5 = arg6 * arg6 * arg6;
    temp_fs3 = arg7 * arg7 * arg7;
    temp_fs5 = (1.0f - temp_ft4) * 255.0f * arg2;
    sp40 = (1.0f - temp_ft5) * 255.0f * arg3;
    sp3C = (1.0f - temp_fs3) * 255.0f * arg4;
    arg2 = arg2 * ((1.0f - arg5) * 255.0f);
    arg3 = arg3 * ((1.0f - arg6) * 255.0f);
    arg4 = arg4 * ((1.0f - arg7) * 255.0f);

    for (i = 0; i < arg1; i++) {
        temp_a3 = &arg0[i];
        temp_fa0 = temp_a3->v.cn[0];
        if (temp_a3->v.flag != 0) {
            var_fv0 = (arg5 * temp_fa0) + arg2;
        } else {
            var_fv0 = (temp_ft4 * temp_fa0) + temp_fs5;
        }
        temp_a3->v.cn[0] = var_fv0;
        temp_fa0 = temp_a3->v.cn[1];
        if (temp_a3->v.flag != 0) {
            var_fv0 = (arg6 * temp_fa0) + arg3;
        } else {
            var_fv0 = (temp_ft5 * temp_fa0) + sp40;
        }
        temp_a3->v.cn[1] = var_fv0;
        temp_fa0 = temp_a3->v.cn[2];
        if (temp_a3->v.flag != 0) {
            var_fv0 = (arg7 * temp_fa0) + arg4;
        } else {
            var_fv0 = (temp_fs3 * temp_fa0) + sp3C;
        }
        temp_a3->v.cn[2] = var_fv0;
    }
}

// Pilotwings 64 func_8020921C
void func_COLR_04C54(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9) {
    s32 i;
    f32 spB0;
    f32 spAC;
    f32 spA8;
    f32 sp50;
    f32 sp4C;
    f32 sp48;
    u16* var_s0;
    u8* var_v0;
    f32 temp_fv1;
    f32 temp_fa0;
    s32 pad;
    f32 sp84;
    f32 sp80;
    f32 sp7C;
    f32 sp78;
    s32 pad2[2];

    switch (arg0) {
    case 4:
        var_s0 = arg3;
        sp50 = (1.0f - arg7) * arg4;
        sp4C = (1.0f - arg8) * arg5;
        sp48 = (1.0f - arg9) * arg6;
        for (i = 0; i < arg2 / 2; i++) {
            func_COLR_08044((f32)((s32)(var_s0[i] & 0xF800) >> 0xB) / 31.0f, (f32)((s32)(var_s0[i] & 0x7C0) >> 6) / 31.0f,
                          (f32)((s32)(var_s0[i] & 0x3E) >> 1) / 31.0f, &spB0, &spAC, &spA8);
            func_COLR_081D0((arg7 * spB0) + sp50, (arg8 * spAC) + sp4C, (arg9 * spA8) + sp48, &sp80, &sp7C, &sp78);
            sp80 *= 31.0f;
            sp7C *= 31.0f;
            sp78 *= 31.0f;
            var_s0[i] = ((s32)sp80 << 11) | ((s32)sp7C << 6) | ((s32)sp78 << 1) | (var_s0[i] & 1);
        }
        break;
    case 2:
        switch (arg1) {
        case 4:
            temp_fv1 = (1.0f - arg9) * arg6 * 7.0f;
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_v0[i] & 0xE) >> 1;
                var_v0[i] = (var_v0[i] & 0xF1) | (((s32)((arg9 * temp_fa0) + temp_fv1)) << 1);
                temp_fa0 = (var_v0[i] & 0xE0) >> 5;
                //! @bug sp84 uninitialised!
                var_v0[i] = (((s32)((arg9 * temp_fa0) + sp84)) << 5) | (var_v0[i] & 0x1F);
            }
            break;
        case 8:
            temp_fv1 = (1.0f - arg9) * arg6 * 15.0f;
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_v0[i] & 0xF0) >> 4;
                var_v0[i] = ((((s32)((arg9 * temp_fa0) + temp_fv1)) & 0xF) << 4) | (var_v0[i] & 0xF);
            }
            break;
        case 16:
            temp_fv1 = (1.0f - arg9) * arg6 * 255.0f;
            var_s0 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = (var_s0[i] & 0xFF00) >> 8;
                var_s0[i] = ((((s32)((arg9 * temp_fa0) + temp_fv1)) & 0xFF) << 8) | (var_s0[i] & 0xFF);
            }
            break;
        //! @bug The inner switch is not closed here, so "case 1" below belongs to the switch on
        //! arg1 and the one-channel path is unreachable (Pilotwings 64 closes it correctly).
    case 1:
        switch (arg1) {
        case 4:
            temp_fv1 = (1.0f - arg9) * arg6 * 15.0f;
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_v0[i] & 0xF;
                var_v0[i] = (var_v0[i] & 0xF0) | (((s32)((arg9 * temp_fa0) + temp_fv1)) & 0xF);
                temp_fa0 = (var_v0[i] & 0xF0) >> 4;
                var_v0[i] = ((((s32)((arg9 * temp_fa0) + temp_fv1)) & 0xF) << 4) | (var_v0[i] & 0xF);
            }
            break;
        case 8:
            temp_fv1 = (1.0f - arg9) * arg6 * 255.0f;
            var_v0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_v0[i];
                var_v0[i] = (arg9 * temp_fa0) + temp_fv1;
            }
            break;
        case 16:
            temp_fv1 = (1.0f - arg9) * arg6 * 65535.0f;
            var_s0 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = var_s0[i];
                var_s0[i] = (arg9 * temp_fa0) + temp_fv1;
            }
            break;
        }
        break;
        }
        break;
    }
}

// Pilotwings 64 func_802077BC
void func_COLR_065E4(s32 arg0, s32 arg1, s32 arg2, void* arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7, f32 arg8, f32 arg9) {
    u8* var_a0;
    u16* var_a1;
    f32 var_fv0;
    f32 var_fv1;
    s32 i;
    f32 temp_fa0;
    f32 r;
    f32 g;
    f32 b;

    if (arg5 < arg4) {
        if (arg6 < arg4) {
            var_fv0 = arg4;
            var_fv1 = arg7;
        } else {
            var_fv0 = arg6;
            var_fv1 = arg9;
        }
    } else {
        if (arg6 < arg5) {
            var_fv0 = arg5;
            var_fv1 = arg8;
        } else {
            var_fv0 = arg6;
            var_fv1 = arg9;
        }
    }

    switch (arg0) {
    case 4:
        arg4 *= (1.0f - arg7) * 31.0f;
        arg5 *= (1.0f - arg8) * 31.0f;
        arg6 *= (1.0f - arg9) * 31.0f;
        var_a1 = arg3;
        for (i = 0; i < arg2 / 2; i++) {
            r = ((var_a1[i] & 0xF800) >> 11);
            g = ((var_a1[i] & 0x7C0) >> 6);
            b = ((var_a1[i] & 0x3E) >> 1);
            var_a1[i] = ((s32)((arg7 * r) + arg4) << 11) | ((s32)((arg8 * g) + arg5) << 6) | ((s32)((arg9 * b) + arg6) << 1) | (var_a1[i] & 1);
        }
        break;
    case 2:
        switch (arg1) {
        case 4:
            var_fv0 *= (1.0f - var_fv1) * 7.0f;
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_a0[i] & 0xE) >> 1;
                var_a0[i] = (var_a0[i] & 0xF1) | ((s32)((var_fv1 * temp_fa0) + var_fv0) << 1);
                temp_fa0 = (var_a0[i] & 0xE0) >> 5;
                var_a0[i] = ((s32)((var_fv1 * temp_fa0) + var_fv0) << 5) | (var_a0[i] & 0x1F);
            }
            break;
        case 8:
            var_fv0 *= (1.0f - var_fv1) * 15.0f;
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_a0[i] & 0xF0) >> 4;
                var_a0[i] = (((s32)((var_fv1 * temp_fa0) + var_fv0) & 0xF) << 4) | (var_a0[i] & 0xF);
            }
            break;
        case 16:
            var_fv0 *= (1.0f - var_fv1) * 255.0f;
            var_a1 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = (var_a1[i] & 0xFF00) >> 8;
                var_a1[i] = (((s32)((var_fv1 * temp_fa0) + var_fv0) & 0xFF) << 8) | (var_a1[i] & 0xFF);
            }
            break;
        }
        break;
    case 1:
        switch (arg1) {
        case 4:
            var_fv0 *= (1.0f - var_fv1) * 15.0f;
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = (var_a0[i] & 0xF);
                var_a0[i] = (var_a0[i] & 0xF0) | ((s32)((var_fv1 * temp_fa0) + var_fv0) & 0xF);
                temp_fa0 = (var_a0[i] & 0xF0) >> 4;
                var_a0[i] = (((s32)((var_fv1 * temp_fa0) + var_fv0) & 0xF) << 4) | (var_a0[i] & 0xF);
            }
            break;
        case 8:
            var_fv0 *= (1.0f - var_fv1) * 255.0f;
            var_a0 = arg3;
            for (i = 0; i < arg2; i++) {
                temp_fa0 = var_a0[i];
                var_a0[i] = (var_fv1 * temp_fa0) + var_fv0;
            }
            break;
        case 16:
            var_fv0 *= (1.0f - var_fv1) * 65535.0f;
            var_a1 = arg3;
            for (i = 0; i < arg2 / 2; i++) {
                temp_fa0 = var_a1[i];
                var_a1[i] = (var_fv1 * temp_fa0) + var_fv0;
            }
            break;
        }
        break;
    }
}

// Pilotwings 64 func_80207630: RGB to HSV
void func_COLR_08044(f32 arg0, f32 arg1, f32 arg2, f32* arg3, f32* arg4, f32* arg5) {
    f32 var_fv0;
    f32 var_fv1;

    var_fv0 = arg0;
    var_fv1 = arg0;
    if (arg0 < arg1) {
        var_fv0 = arg1;
    }
    if (arg1 < arg0) {
        var_fv1 = arg1;
    }
    if (var_fv0 < arg2) {
        var_fv0 = arg2;
    }
    if (arg2 < var_fv1) {
        var_fv1 = arg2;
    }
    *arg5 = var_fv0;
    if (var_fv0 == var_fv1) {
        *arg4 = 0.0f;
        *arg3 = -1.0f;
        return;
    }

    *arg4 = (var_fv0 - var_fv1) / var_fv0;
    if (arg0 == var_fv0) {
        *arg3 = ((var_fv0 - arg2) / (var_fv0 - var_fv1)) - ((var_fv0 - arg1) / (var_fv0 - var_fv1));
    } else if (arg1 == var_fv0) {
        *arg3 = ((var_fv0 - arg0) / (var_fv0 - var_fv1)) - ((var_fv0 - arg2) / (var_fv0 - var_fv1)) + 2.0f;
    } else if (arg2 == var_fv0) {
        *arg3 = ((var_fv0 - arg1) / (var_fv0 - var_fv1)) - ((var_fv0 - arg0) / (var_fv0 - var_fv1)) + 4.0f;
    }
    *arg3 *= 60.0f;

    if (*arg3 < 0.0f) {
        *arg3 += 360.0f;
    }
    *arg3 /= 360.0f;
}

// Pilotwings 64 func_80207410: HSV to RGB
void func_COLR_081D0(f32 arg0, f32 arg1, f32 arg2, f32* arg3, f32* arg4, f32* arg5) {
    s32 temp_ft3;
    f32 temp_ft1;

    if (arg1 <= 0.0001f) {
        *arg3 = arg2;
        *arg4 = arg2;
        *arg5 = arg2;
        return;
    }
    if (arg0 < 0.0f) {
        arg0 += 1.0f;
    }
    if (arg0 == 1.0f) {
        arg0 = 0;
    }

    arg0 *= 6.0f;
    temp_ft3 = (s32)arg0;
    temp_ft1 = arg0 - temp_ft3;

    switch (temp_ft3) {
    case 0:
        *arg3 = arg2;
        *arg4 = (1.0f - (arg1 * (1.0f - temp_ft1))) * arg2;
        *arg5 = (1.0f - arg1) * arg2;
        break;
    case 1:
        *arg3 = (1.0f - (arg1 * temp_ft1)) * arg2;
        *arg4 = arg2;
        *arg5 = (1.0f - arg1) * arg2;
        break;
    case 2:
        *arg3 = (1.0f - arg1) * arg2;
        *arg4 = arg2;
        *arg5 = (1.0f - (arg1 * (1.0f - temp_ft1))) * arg2;
        break;
    case 3:
        *arg3 = (1.0f - arg1) * arg2;
        *arg4 = (1.0f - (arg1 * temp_ft1)) * arg2;
        *arg5 = arg2;
        break;
    case 4:
        *arg3 = (1.0f - (arg1 * (1.0f - temp_ft1))) * arg2;
        *arg4 = (1.0f - arg1) * arg2;
        *arg5 = arg2;
        break;
    case 5:
        *arg3 = arg2;
        *arg4 = (1.0f - arg1) * arg2;
        *arg5 = (1.0f - (arg1 * temp_ft1)) * arg2;
        break;
    default:
        break;
    }
}

// Pilotwings 64 func_8020B4AC
void func_COLR_083F0(Vtx* arg0, s32 arg1, f32 arg2, f32 arg3, f32 arg4, f32 arg5, f32 arg6, f32 arg7) {
    s32 i;
    Vtx* temp_s0;
    f32 spBC;
    f32 spB8;
    f32 spB4;
    f32 var_fa0;
    f32 var_fa1;
    f32 var_fv0;
    f32 spA4;
    f32 spA0;
    f32 sp9C;
    f32 sp98;
    f32 sp94;
    f32 sp90;
    f32 temp_fs4;
    s32 pad;

    temp_fs4 = arg7 * arg7 * arg7;
    sp98 = (1.0f - arg5) * arg2;
    sp90 = (1.0f - arg6) * arg3;
    sp94 = (1.0f - temp_fs4) * arg4;
    arg2 = (1.0f - arg5) * arg2;
    arg3 = (1.0f - arg6) * arg3;
    arg4 = (1.0f - arg7) * arg4;
    for (i = 0; i < arg1; i++) {
        temp_s0 = &arg0[i];

        func_COLR_08044(temp_s0->v.cn[0] / 255.0f, temp_s0->v.cn[1] / 255.0f, temp_s0->v.cn[2] / 255.0f, &spBC, &spB8, &spB4);
        if (temp_s0->v.flag != 0) {
            var_fa0 = (arg5 * spBC) + arg2;
            var_fa1 = (arg6 * spB8) + arg3;
            var_fv0 = (arg7 * spB4) + arg4;
        } else {
            var_fa0 = (arg5 * spBC) + sp98;
            var_fa1 = (arg6 * spB8) + sp90;
            var_fv0 = (temp_fs4 * spB4) + sp94;
        }
        func_COLR_081D0(var_fa0, var_fa1, var_fv0, &spA4, &spA0, &sp9C);
        temp_s0->v.cn[0] = spA4 * 255.0f;
        temp_s0->v.cn[1] = spA0 * 255.0f;
        temp_s0->v.cn[2] = sp9C * 255.0f;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ColorInterface*);
    s32 unk8;
} D_COLR_D00004 = { 0x14, 0, func_COLR_00000, 0 };

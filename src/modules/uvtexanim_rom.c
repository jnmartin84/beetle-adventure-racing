// uvtexanim_rom.o: engine texture animation (TANM): collects the scroll animations of every
// loaded texture and advances them once per frame from a GMGR callback list (wrap, ping-pong,
// once or frozen per axis); func_TANM_00640 edits one animation through a tag list. New in
// Beetle (Pilotwings 64 has no counterpart).
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 unk00;
    f32 unk04;
    f32 speedU; // 0x08
    f32 speedV; // 0x0C
    f32 u;      // 0x10
    f32 v;      // 0x14
    u8 modeU;   // 0x18: 0 wrap, 1 once, 2 ping-pong, 3 frozen
    u8 modeV;
    u8 active;
} TexAnim;

// loaded texture ('UVTX' file table entry), as far as this module uses it
typedef struct {
    s32 unk00;
    TexAnim* anim0;
    TexAnim* anim1;
} TexData;

typedef void (*CbFunc)(s32);

// GMGR module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[3];
    void* (*unk10)(s32);
    void* unk14[8];
    f32 (*unk34)(void);
} GmgrInterface;

// CBCK module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void* unk04[3];
    s32 (*add)(void*, CbFunc, CbFunc, s32);
} CbckInterface;

// interface table this module fills (COMM header size 0x10)
typedef struct {
    void (*unk00)(void);
    void (*build)(void);
    void (*clear)(void);
    void (*set)(TexAnim*, ...);
} TanmInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern s32 uvFtGetRefCount(u32 tag, s32 idx);
extern u16 uvFtGetCount(u32 tag);
extern void* uvFtGetData(u32 tag, s32 idx);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);

static GmgrInterface* D_TANM_B00000;
static CbckInterface* D_TANM_B00004;
static void* D_TANM_B00008; // TEXT
static TexAnim** D_TANM_B0000C;
static s32 D_TANM_B00010;
static u8 D_TANM_B00014; // 1: paused

void func_TANM_000DC(void);
void func_TANM_00118(void);
void func_TANM_002A0(void);
void func_TANM_002DC(s32 arg0);
void func_TANM_00640(TexAnim* anim, ...);

// IDO's assembler breaks scheduling ties by source line: the 'GMGR' tag load lands in the ROM's
// slot only when the lookup carries the second table store's line; the second #line restores
// real numbering.
void func_TANM_00000(TanmInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_TANM_000DC;
    iface->build = func_TANM_00118;
    iface->clear = func_TANM_002A0;
    iface->set = func_TANM_00640;
#line 81
    D_TANM_B00000 = uvModuleGet('GMGR');
#line 87
    D_TANM_B00004 = uvModuleGet('CBCK');
    D_TANM_B00008 = uvModuleGet('TEXT');
    D_TANM_B0000C = NULL;
    D_TANM_B00010 = 0;
    D_TANM_B00004->add(D_TANM_B00000->unk10(1), func_TANM_002DC, NULL, 0);
}

void func_TANM_000DC(void) {
    uvModuleRelease('GMGR');
    uvModuleRelease('CBCK');
    uvModuleRelease('TEXT');
}

void func_TANM_00118(void) {
    s32 count;
    s32 i;
    TexData* tex;

    if (D_TANM_B0000C != NULL) {
        return;
    }
    count = uvFtGetCount('UVTX');
    D_TANM_B00010 = 0;
    for (i = 0; i < count; i++) {
        if (uvFtGetRefCount('UVTX', i) != 0) {
            tex = uvFtGetData('UVTX', i);
            if (tex != NULL) {
                if (tex->anim0 != NULL) {
                    D_TANM_B00010++;
                }
                if (tex->anim1 != NULL) {
                    D_TANM_B00010++;
                }
            }
        }
    }
    if (D_TANM_B00010 == 0) {
        return;
    }
    D_TANM_B0000C = _uvMemAllocAlign8(D_TANM_B00010 * sizeof(TexAnim*));
    D_TANM_B00010 = 0;
    for (i = 0; i < count; i++) {
        if (uvFtGetRefCount('UVTX', i) != 0) {
            tex = uvFtGetData('UVTX', i);
            if (tex != NULL) {
                if (tex->anim0 != NULL) {
                    D_TANM_B0000C[D_TANM_B00010] = tex->anim0;
                    D_TANM_B00010++;
                }
                if (tex->anim1 != NULL) {
                    D_TANM_B0000C[D_TANM_B00010] = tex->anim1;
                    D_TANM_B00010++;
                }
            }
        }
    }
    D_TANM_B00014 = 0;
}

void func_TANM_002A0(void) {
    if (D_TANM_B0000C != NULL) {
        _uvMemFree(D_TANM_B0000C);
    }
    D_TANM_B0000C = NULL;
    D_TANM_B00010 = 0;
}

void func_TANM_002DC(s32 arg0) {
    f32 dt;
    s32 i;
    TexAnim* anim;

    dt = D_TANM_B00000->unk34();
    if (D_TANM_B00014 == 1) {
        return;
    }
    for (i = 0; i < D_TANM_B00010; i++) {
        anim = D_TANM_B0000C[i];
        if (!anim->active) {
            continue;
        }
        if (anim->modeU != 3) {
            anim->u += anim->speedU * dt;
        }
        if (anim->modeU == 0) {
            if (0.0f < anim->speedU && 1.0f <= anim->u) {
                anim->u -= 1.0f;
            }
            if (anim->speedU < 0.0f && anim->u <= 0) {
                anim->u += 1.0f;
            }
        } else if (anim->modeU == 2) {
            if (1.0f <= anim->u) {
                anim->u = 0.999f;
                anim->speedU = -anim->speedU;
            } else if (anim->u <= 0) {
                anim->u = 0.001f;
                anim->speedU = -anim->speedU;
            }
        } else if (anim->modeU == 1) {
            if (0.0f < anim->speedU && 1.0f <= anim->u) {
                anim->u = 1.0f;
                anim->active = FALSE;
            }
            if (anim->speedU < 0.0f && anim->u <= 0) {
                anim->u = 0;
                anim->active = FALSE;
            }
        }
        if (anim->modeV != 3) {
            anim->v += anim->speedV * dt;
        }
        if (anim->modeV == 0) {
            if (0.0f < anim->speedV && 1.0f <= anim->v) {
                anim->v -= 1.0f;
            }
            if (anim->speedV < 0.0f && anim->v <= 0) {
                anim->v += 1.0f;
            }
        } else if (anim->modeV == 2) {
            if (1.0f <= anim->v) {
                anim->v = 0.999f;
                anim->speedV = -anim->speedV;
            } else if (anim->v <= 0) {
                anim->v = 0.001f;
                anim->speedV = -anim->speedV;
            }
        } else if (anim->modeV == 1) {
            if (0.0f < anim->speedV && 1.0f <= anim->v) {
                anim->v = 1.0f;
                anim->active = FALSE;
            }
            if (anim->speedV < 0.0f && anim->v <= 0) {
                anim->v = 0;
                anim->active = FALSE;
            }
        }
    }
}

// the animation pointer is used through a local copy: va_start takes the parameter's address, and
// the ROM keeps the pointer in a register (MEASURED: 101 words with the copy after va_start, 186
// without a copy); `clamped` is set and never used
void func_TANM_00640(TexAnim* arg0, ...) {
    TexAnim* anim;
    va_list ap;
    s16 tag;
    s32 clamped;

    anim = arg0;
    va_start(ap, arg0);
    for (;;) {
        tag = va_arg(ap, s32);
        switch (tag) {
            case 0:
                return;
            case 1:
                D_TANM_B00014 = (s16)va_arg(ap, s32);
                break;
            case 2:
                anim->unk00 = va_arg(ap, f64);
                anim->unk04 = va_arg(ap, f64);
                break;
            case 3:
                anim->speedU = va_arg(ap, f64);
                anim->speedV = va_arg(ap, f64);
                break;
            case 5:
                clamped = FALSE;
                anim->u = va_arg(ap, f64);
                anim->v = va_arg(ap, f64);
                if (1.0f < anim->u) {
                    anim->u = 1.0f;
                    clamped = TRUE;
                }
                if (anim->u < 0.0f) {
                    clamped = TRUE;
                    anim->u = 0.0f;
                }
                if (1.0f < anim->v) {
                    anim->v = 1.0f;
                    clamped = TRUE;
                }
                if (anim->v < 0.0f) {
                    clamped = TRUE;
                    anim->v = 0.0f;
                }
                if (clamped) {
                }
                break;
            case 4:
                anim->active = va_arg(ap, s32);
                break;
            case 6:
                anim->modeU = va_arg(ap, s32);
                anim->modeV = va_arg(ap, s32);
                break;
            default:
                return;
        }
    }
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TanmInterface*);
} D_TANM_D00000 = { 0x10, 0, func_TANM_00000 };

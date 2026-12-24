// uvtseq_rom.o: engine texture sequences (TSEQ): flip-book texture animations played from UVTS
// files, advanced once per frame from a GMGR callback list. uvSeqModel, uvSeqProps,
// uvSeqFindFree, uvSeqUpdateAll, uvSeqUpdate and uvSeqGetTextureId are Pilotwings 64's
// src/kernel/fx_seq.c functions (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md); Beetle
// sizes the pool at run time, loads the sequences through the file table, numbers the modes
// differently and adds a pause flag.
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    u16 textureId;
    f32 frameTime;
} uvSeqFrame; // size = 0x8

#define UVSQ_MODE_ONESHOT 0
#define UVSQ_MODE_REPEAT  1
#define UVSQ_MODE_STROBE  2

typedef struct ParsedUVSQ {
    u8 frameCount;
    uvSeqFrame* frameTable;
    u8 mode;
    u8 reverse;
    f32 framerate;
} ParsedUVSQ; // size = 0x10

typedef struct uvSeqState {
    u8 active;
    u8 used;
    u8 currFrame;
    f32 frameTime;
    ParsedUVSQ uvsq;
} uvSeqState; // size = 0x18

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
    s32 (*remove)(void*, CbFunc);
} CbckInterface;

// interface table this module fills (COMM header size 0x28)
typedef struct {
    void (*unk00)(void);
    void (*model)(s32, s32);
    void (*props)(s32, ...);
    s32 (*findFree)(void);
    void (*free)(s32);
    u16 (*getTextureId)(s32);
    u8 (*getFrameCount)(s32);
    u16 (*getTextureIdAt)(s32, s32);
    u8 (*isActive)(s32);
    f32 (*getFrameFraction)(s32);
} TseqInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern s32* uvParamGet(s32 id);
extern void* uvFtGetData(u32 tag, s32 idx);
extern void* uvFtAcquire(u32 tag, s32 idx);
extern void* _uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void* addr);
extern void uvMemSet(void* vAddr, u8 value, u32 nbytes);
extern void _uvMediaCopy(void* vAddr, void* devAddr, u32 nbytes);

static uvSeqState* D_TSEQ_B00000;
static s32 D_TSEQ_B00004; // sequence count
static s32 D_TSEQ_B00008;
static u8 D_TSEQ_B0000C; // 1: paused
static GmgrInterface* D_TSEQ_B00010;
static CbckInterface* D_TSEQ_B00014;

void func_TSEQ_0026C(void);
void uvSeqModel(s32 seqId, s32 index);
void uvSeqProps(s32 seqId, ...);
s32 uvSeqFindFree(void);
void func_TSEQ_00620(s32 seqId);
void func_TSEQ_00668(s32 arg0);
void uvSeqUpdateAll(void);
void uvSeqUpdate(s32 seqId);
u16 uvSeqGetTextureId(s32 seqId);
u8 func_TSEQ_0096C(s32 seqId);
u16 func_TSEQ_0098C(s32 seqId, s32 offset);
u8 func_TSEQ_009F0(s32 seqId);
f32 func_TSEQ_00A10(s32 seqId);

void func_TSEQ_00000(TseqInterface* iface) {
    s32* cfg;
    s32 i;

    uvFtSetCurrent(iface);
    iface->unk00 = func_TSEQ_0026C;
    iface->model = uvSeqModel;
    iface->props = uvSeqProps;
    iface->findFree = uvSeqFindFree;
    iface->free = func_TSEQ_00620;
    iface->getTextureId = uvSeqGetTextureId;
    iface->getFrameCount = func_TSEQ_0096C;
    iface->getTextureIdAt = func_TSEQ_0098C;
    iface->isActive = func_TSEQ_009F0;
    iface->getFrameFraction = func_TSEQ_00A10;
    cfg = uvParamGet(12);
    if (cfg == NULL) {
        D_TSEQ_B00004 = 20;
        D_TSEQ_B00008 = 16;
    } else {
        if (cfg[0] != 0) {
            D_TSEQ_B00004 = cfg[0];
        } else {
            D_TSEQ_B00004 = 20;
        }
        if (cfg[1] != 0) {
            D_TSEQ_B00008 = cfg[1];
        } else {
            D_TSEQ_B00008 = 16;
        }
    }
    D_TSEQ_B00010 = uvModuleGet('GMGR');
    D_TSEQ_B00014 = uvModuleGet('CBCK');
    D_TSEQ_B00000 = _uvMemAllocAlign8(D_TSEQ_B00004 * sizeof(uvSeqState));
    uvMemSet(D_TSEQ_B00000, 0, D_TSEQ_B00004 * sizeof(uvSeqState));
    for (i = 0; i < D_TSEQ_B00004; i++) {
        D_TSEQ_B00000[i].active = FALSE;
        D_TSEQ_B00000[i].used = FALSE;
        D_TSEQ_B00000[i].currFrame = 0;
        D_TSEQ_B00000[i].frameTime = 0;
        D_TSEQ_B00000[i].uvsq.frameCount = 0;
        D_TSEQ_B00000[i].uvsq.frameTable = NULL;
        D_TSEQ_B00000[i].uvsq.mode = UVSQ_MODE_REPEAT;
        D_TSEQ_B00000[i].uvsq.reverse = FALSE;
        D_TSEQ_B00000[i].uvsq.framerate = 1.0f;
    }
    D_TSEQ_B00014->add(D_TSEQ_B00010->unk10(1), func_TSEQ_00668, NULL, 0);
    D_TSEQ_B0000C = 0;
}

// releases six modules although the entry only looked up two (Beetle's code)
void func_TSEQ_0026C(void) {
    s32 i;

    D_TSEQ_B00014->remove(D_TSEQ_B00010->unk10(1), func_TSEQ_00668);
    for (i = 0; i < D_TSEQ_B00004; i++) {
        _uvMemFree(D_TSEQ_B00000[i].uvsq.frameTable);
    }
    _uvMemFree(D_TSEQ_B00000);
    uvModuleRelease('STAT');
    uvModuleRelease('GMGR');
    uvModuleRelease('MATH');
    uvModuleRelease('MODL');
    uvModuleRelease('CHAN');
    uvModuleRelease('CBCK');
}

void uvSeqModel(s32 seqId, s32 index) {
    uvSeqState* seq;
    ParsedUVSQ* uvsq;

    seq = &D_TSEQ_B00000[seqId];
    if (index == 0xFF) {
        seq->active = FALSE;
        return;
    }
    uvsq = uvFtGetData('UVTS', index);
    if (uvsq == NULL) {
        uvsq = uvFtAcquire('UVTS', index);
        if (uvsq == NULL) {
            return;
        }
    }
    seq->active = TRUE;
    if (uvsq->reverse == TRUE) {
        seq->currFrame = uvsq->frameCount - 1;
    } else {
        seq->currFrame = 0;
    }
    if (uvsq->frameCount != 0) {
        seq->frameTime = uvsq->frameTable[seq->currFrame].frameTime;
    }
    _uvMediaCopy(&seq->uvsq, uvsq, sizeof(ParsedUVSQ));
}

void uvSeqProps(s32 seqId, ...) {
    uvSeqState* seq;
    s32 currFrame;
    s32 propId;
    ParsedUVSQ* uvsq;
    va_list args;

    seq = &D_TSEQ_B00000[seqId];
    uvsq = &seq->uvsq;
    if ((seq == NULL) || (uvsq == NULL)) {
        return;
    }
    va_start(args, seqId);
    while (TRUE) {
        propId = va_arg(args, s32);
        switch (propId) {
            case 0:
                return;
            case 1:
                seq->active = va_arg(args, s32);
                break;
            case 3:
                currFrame = va_arg(args, s32);
                if (currFrame >= uvsq->frameCount) {
                } else {
                    seq->currFrame = currFrame;
                }
                break;
            case 2:
                uvsq->mode = va_arg(args, s32);
                break;
            case 5:
                uvsq->reverse = va_arg(args, s32);
                seq->currFrame = uvsq->frameCount - 1;
                break;
            case 4:
                uvsq->framerate = va_arg(args, f64);
                break;
            case 6:
                D_TSEQ_B0000C = va_arg(args, s32);
                break;
            default:
                break;
        }
    }
}

s32 uvSeqFindFree(void) {
    s32 i;

    for (i = 0; i < D_TSEQ_B00004; i++) {
        if (D_TSEQ_B00000[i].used == FALSE) {
            D_TSEQ_B00000[i].used = TRUE;
            D_TSEQ_B00000[i].active = TRUE;
            return i;
        }
    }
    return 0xFF;
}

void func_TSEQ_00620(s32 seqId) {
    if (seqId >= 0 && seqId < D_TSEQ_B00004) {
        D_TSEQ_B00000[seqId].active = FALSE;
        D_TSEQ_B00000[seqId].used = FALSE;
    }
}

void func_TSEQ_00668(s32 arg0) {
    uvSeqUpdateAll();
}

void uvSeqUpdateAll(void) {
    s32 i;

    if (D_TSEQ_B0000C == 1) {
        return;
    }
    for (i = 0; i < D_TSEQ_B00004; i++) {
        if (D_TSEQ_B00000[i].active != FALSE) {
            uvSeqUpdate(i);
        }
    }
}

void uvSeqUpdate(s32 seqId) {
    uvSeqState* seq;
    ParsedUVSQ* uvsq;

    seq = &D_TSEQ_B00000[seqId];
    uvsq = &seq->uvsq;
    seq->frameTime -= uvsq->framerate * D_TSEQ_B00010->unk34();

    if (seq->frameTime > 0.0f) {
        return;
    }

    while (seq->frameTime <= 0.0f) {
        switch (uvsq->mode) {
            case UVSQ_MODE_REPEAT:
                if (uvsq->reverse == FALSE) {
                    seq->currFrame = (seq->currFrame + 1) % uvsq->frameCount;
                } else {
                    seq->currFrame = ((seq->currFrame + uvsq->frameCount) - 1) % uvsq->frameCount;
                }
                break;
            case UVSQ_MODE_ONESHOT:
                if (uvsq->reverse == FALSE) {
                    seq->currFrame++;
                    if (seq->currFrame + 1 == uvsq->frameCount) {
                        seq->active = FALSE;
                        return;
                    }
                } else {
                    if (seq->currFrame == 0) {
                        seq->active = FALSE;
                        return;
                    }
                    seq->currFrame--;
                }
                break;
            case UVSQ_MODE_STROBE:
                if (uvsq->reverse == FALSE) {
                    seq->currFrame++;
                    if (seq->currFrame + 1 == uvsq->frameCount) {
                        uvsq->reverse = TRUE;
                    }
                } else {
                    seq->currFrame--;
                    if (seq->currFrame == 0) {
                        uvsq->reverse = FALSE;
                    }
                }
                break;
            default:
                break;
        }
        seq->frameTime += uvsq->frameTable[seq->currFrame].frameTime;
    }
}

u16 uvSeqGetTextureId(s32 seqId) {
    uvSeqState* seq = &D_TSEQ_B00000[seqId];
    return seq->uvsq.frameTable[seq->currFrame].textureId;
}

u8 func_TSEQ_0096C(s32 seqId) {
    uvSeqState* seq = &D_TSEQ_B00000[seqId];
    return seq->uvsq.frameCount;
}

u16 func_TSEQ_0098C(s32 seqId, s32 offset) {
    uvSeqState* seq = &D_TSEQ_B00000[seqId];
    offset = (seq->currFrame + offset) % seq->uvsq.frameCount;
    return seq->uvsq.frameTable[offset].textureId;
}

u8 func_TSEQ_009F0(s32 seqId) {
    uvSeqState* seq = &D_TSEQ_B00000[seqId];
    return seq->active;
}

f32 func_TSEQ_00A10(s32 seqId) {
    uvSeqState* seq = &D_TSEQ_B00000[seqId];
    return seq->frameTime / seq->uvsq.frameTable[seq->currFrame].frameTime;
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(TseqInterface*);
} D_TSEQ_D00000 = { 0x28, 0, func_TSEQ_00000 };

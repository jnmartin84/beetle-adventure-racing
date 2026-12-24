// uvaudiomgr_rom.o: engine audio manager (AMGR). The audio thread, frame handler and sample DMA
// callback follow Pilotwings 64's src/kernel/audio_manager.c (amCreateAudioMgr, __amMain,
// __amHandleFrameMsg, __amHandleDoneMsg, __amDMA, __amDmaNew, __clearAudioDMA; Pilotwings64Decomp,
// MIT; see docs/THIRD_PARTY.md), itself the libultra sample audio manager. Beetle sizes every
// buffer at run time from a configuration block (func_80003B64(2)) and adds a callback pair.
#include "common.h"

#define OS_SC_RETRACE_MSG 1
#define OS_SC_DONE_MSG 2
#define OS_SC_PRE_NMI_MSG 4
#define OS_SC_NEEDS_RDP 0x0001

// scheduler types (the libultra sample scheduler, final-ROM layout)
typedef struct OSScTask_s {
    struct OSScTask_s *next;
    u32 state;
    u32 flags;
    void *framebuffer;
    OSTask list;
    OSMesgQueue *msgQ;
    OSMesg msg;
} OSScTask;

typedef struct {
    short type;
    char misc[30];
} OSScMsg;

typedef struct {
    struct OSScClient_s *next;
    OSMesgQueue *msgQ;
} OSScClient;

typedef union {
    struct {
        short type;
    } gen;
    struct {
        short type;
        struct AudioInfo_s *info;
    } done;
    OSScMsg app;
} AudioMsg;

typedef struct AudioInfo_s {
    short *data;
    short frameSamples;
    OSScTask task;
    AudioMsg msg;
} AudioInfo;

typedef struct {
    Acmd *ACMDList[2];
    AudioInfo *audioInfo[3];
    OSThread thread;
    OSMesgQueue audioFrameMsgQ;
    OSMesg audioFrameMsgBuf[8];
    OSMesgQueue audioReplyMsgQ;
    OSMesg audioReplyMsgBuf[8];
    ALGlobals g;
} AMAudioMgr;

typedef struct {
    ALLink node;
    u32 startAddr;
    u32 lastFrame;
    char *ptr;
} AMDMABuffer;

typedef struct {
    u8 initialized;
    AMDMABuffer *firstUsed;
    AMDMABuffer *firstFree;
} AMDMAState;

// audio configuration block returned by func_80003B64(2)
typedef struct {
    u16 numDmaBuffers;
    u16 dmaBufferLength;
    u16 maxACMDSize;
    s32 heapSize;
    void *heap;
    u16 maxVoices;
    u16 maxUpdates;
    u16 unk14;
    s32 outputRate;
    u16 callbackRate1;
    u16 callbackRate2;
} AudioConfig;

// CBCK module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(s32);
    void (*unk08)(s32);
    void (*unk0C)(s32, s32);
} CbckInterface;

// interface table this module fills (COMM header size 0x44)
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    s32 (*unk10)(s32);
    void (*unk14)(f32);
    void (*unk18)(f32 *);
    void (*unk1C)(f32);
    void (*unk20)(f32 *);
    void (*unk24)(s32);
    void (*unk28)(s32 *);
    void (*unk2C)(f32);
    void (*unk30)(f32 *);
    s32 (*unk34)(void);
    void (*unk38)(s32, s32, s32);
    s32 (*unk3C)(s32, s32);
    void (*unk40)(void);
} AmgrInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern AudioConfig *func_80003B64(s32 id);
extern void *_uvMemAllocAlign8(s32 size);
extern void uvMemSet(void *dst, u8 value, u32 size);
extern void func_800031A8(void *ptr);
extern void func_8000110C(s32 arg0);
extern void func_80004958(s32 arg0, s32 arg1);
extern OSMesgQueue *func_800042DC(void *sched); // _uvScGetCmdQ
extern void _uvScAddClient(void *sched, OSScClient *c, OSMesgQueue *msgQ);
extern void *D_8002F4F8; // scheduler instance
extern s32 D_80000300;   // osTvType
extern u8 D_80019CE0[];  // rspboot text start
extern u8 D_80019DB0[];  // rspboot text end
extern u8 D_8001E810[];  // aspMain text start
extern u8 D_80022910[];  // aspMain data start

s32 func_AMGR_00000(void);
void func_AMGR_0000C(AmgrInterface *iface);
void func_AMGR_005A8(ALSynConfig *c, OSPri priority);
void func_AMGR_008C0(void);
void func_AMGR_00980(void);
void func_AMGR_00A7C(void *arg);
u32 func_AMGR_00C50(AudioInfo *info, AudioInfo *lastInfo);
void func_AMGR_00E7C(AudioInfo *info);
s32 func_AMGR_00E84(s32 addr, s32 len, void *state);
ALDMAproc func_AMGR_0100C(AMDMAState **state);
void func_AMGR_01044(void);
void func_AMGR_01160(void);
void func_AMGR_01168(void);
s32 func_AMGR_01170(s32 which);
void func_AMGR_011A8(f32 arg0);
void func_AMGR_011B4(f32 *arg0);
void func_AMGR_011C4(f32 arg0);
void func_AMGR_011D0(f32 *arg0);
void func_AMGR_011E0(s32 arg0);
void func_AMGR_011EC(s32 *arg0);
void func_AMGR_011FC(f32 arg0);
void func_AMGR_01208(f32 *arg0);
s32 func_AMGR_01218(void);
void func_AMGR_01228(s32 section, s32 field, s32 value);
s32 func_AMGR_0129C(s32 section, s32 field);
void func_AMGR_012E4(void);

s32 D_AMGR_D00000 = 0;    // nextDMA
s32 D_AMGR_D00004 = 0;    // curAcmdList
s32 D_AMGR_D00008 = 0;
s32 *D_AMGR_D0000C = NULL; // effect reference
s32 D_AMGR_D00010[] = {
    8, 5200,
    0, 1600, 9830, -9830, 12000, 0, 0, 0,
    64, 3600, 9830, -9830, 18000, 0, 0, 0x5000,
    656, 2048, 16384, -16384, 21500, 0, 0, 0,
    720, 1648, 8192, -8192, 22000, 0, 0, 0,
    2592, 4512, 16384, -16384, 24010, 0, 0, 0x6000,
    2656, 3808, 8192, -8192, 28080, 0, 0, 0,
    3808, 4288, 8192, -8192, 30000, 0, 0, 0,
    0, 4784, 0, 0, 32000, 0, 0, 0,
};

static OSScClient D_AMGR_B00000;
static u64 D_AMGR_B00008[0x800]; // audio thread stack
static AMAudioMgr D_AMGR_B04008;
static AMDMAState D_AMGR_B04290;
static AMDMABuffer *D_AMGR_B0429C;
static u32 D_AMGR_B042A0; // audFrameCt
static s32 D_AMGR_B042A4; // minFrameSize
static s32 D_AMGR_B042A8; // frameSize
static s32 D_AMGR_B042AC; // maxFrameSize
static OSIoMesg *D_AMGR_B042B0;
static OSMesgQueue D_AMGR_B042B8; // audDMAMessageQ
static OSMesg *D_AMGR_B042D0;
static OSMesgQueue D_AMGR_B042D8;
static OSMesg D_AMGR_B042F0[1];
static u16 D_AMGR_B042F4; // number of DMA buffers
static u16 D_AMGR_B042F6; // number of DMA messages
static u16 D_AMGR_B042F8; // DMA buffer length
static u16 D_AMGR_B042FA; // maximum audio command list length
static s32 D_AMGR_B042FC; // heap size
static void *D_AMGR_B04300; // heap
static u16 D_AMGR_B04304; // voices
static u16 D_AMGR_B04306; // updates
static u16 D_AMGR_B04308;
static s32 D_AMGR_B0430C; // output rate
static u16 D_AMGR_B04310;
static u16 D_AMGR_B04312;
static f32 D_AMGR_B04314;
static f32 D_AMGR_B04318;
static s32 D_AMGR_B0431C;
static f32 D_AMGR_B04320;
static ALHeap D_AMGR_B04328;
static ALSynConfig D_AMGR_B04338;
static u16 D_AMGR_B0435C;
static s32 D_AMGR_B04360;
static s32 D_AMGR_B04364;
static s32 D_AMGR_B04368;
static CbckInterface *D_AMGR_B0436C;

s32 func_AMGR_00000(void) {
    return D_AMGR_B042FC;
}

void func_AMGR_0000C(AmgrInterface *iface) {
    AudioConfig *cfg;

    func_800019A8(iface);
    iface->unk00 = func_AMGR_008C0;
    iface->unk28 = func_AMGR_011EC;
    iface->unk04 = func_AMGR_00000;
    iface->unk2C = func_AMGR_011FC;
    iface->unk08 = func_AMGR_01160;
    iface->unk30 = func_AMGR_01208;
    iface->unk0C = func_AMGR_01168;
    iface->unk34 = func_AMGR_01218;
    iface->unk10 = func_AMGR_01170;
    iface->unk38 = func_AMGR_01228;
    iface->unk14 = func_AMGR_011A8;
    iface->unk3C = func_AMGR_0129C;
    iface->unk18 = func_AMGR_011B4;
    iface->unk40 = func_AMGR_012E4;
    iface->unk1C = func_AMGR_011C4;
    iface->unk20 = func_AMGR_011D0;
    iface->unk24 = func_AMGR_011E0;
    D_AMGR_B04314 = 1.0f;
    D_AMGR_B04318 = 1.0f;
    D_AMGR_B0431C = 2;
    D_AMGR_B04320 = 0.0f;
    cfg = func_80003B64(2);
    if (cfg == NULL) {
        D_AMGR_B042F4 = 0x10;
        D_AMGR_B042F8 = 0x800;
        D_AMGR_B042FA = 1000;
        D_AMGR_B04306 = 0x100;
        D_AMGR_B04308 = 0x100;
        D_AMGR_B04304 = 0x10;
        D_AMGR_B0430C = 22050;
        D_AMGR_B04310 = 10;
        D_AMGR_B04312 = 10;
        D_AMGR_B042FC = 0;
        D_AMGR_B04300 = NULL;
    } else {
        if (cfg->numDmaBuffers != 0) {
            D_AMGR_B042F4 = cfg->numDmaBuffers;
        } else {
            D_AMGR_B042F4 = 0x10;
        }
        if (cfg->dmaBufferLength != 0) {
            D_AMGR_B042F8 = cfg->dmaBufferLength;
        } else {
            D_AMGR_B042F8 = 0x800;
        }
        if (cfg->maxACMDSize != 0) {
            D_AMGR_B042FA = cfg->maxACMDSize;
        } else {
            D_AMGR_B042FA = 1000;
        }
        if (cfg->maxUpdates != 0) {
            D_AMGR_B04306 = cfg->maxUpdates;
        } else {
            D_AMGR_B04306 = 0x100;
        }
        if (cfg->unk14 != 0) {
            D_AMGR_B04308 = cfg->unk14;
        } else {
            D_AMGR_B04308 = 0x100;
        }
        if (cfg->maxVoices != 0) {
            D_AMGR_B04304 = cfg->maxVoices;
        } else {
            D_AMGR_B04304 = 0x10;
        }
        if (cfg->outputRate != 0) {
            D_AMGR_B0430C = cfg->outputRate;
        } else {
            D_AMGR_B0430C = 22050;
        }
        if (cfg->callbackRate1 != 0) {
            D_AMGR_B04310 = cfg->callbackRate1;
        } else {
            D_AMGR_B04310 = 10;
        }
        if (cfg->callbackRate2 != 0) {
            D_AMGR_B04312 = cfg->callbackRate2;
        } else {
            D_AMGR_B04312 = 10;
        }
        D_AMGR_B042FC = cfg->heapSize;
        D_AMGR_B04300 = cfg->heap;
    }
    func_AMGR_00980();
    if (D_AMGR_B04300 == NULL) {
        if (D_AMGR_B042FC == 0) {
            D_AMGR_B042FC = D_AMGR_B042F4 * D_AMGR_B042F8 + 2 * D_AMGR_B042FA * sizeof(Acmd) +
                            3 * D_AMGR_B042AC * 4 + D_AMGR_B04306 * 28 + D_AMGR_B04304 * 532 + 0x322C;
        }
        D_AMGR_B0435C |= 1;
        D_AMGR_B04300 = _uvMemAllocAlign8(D_AMGR_B042FC);
    }
    D_AMGR_B042F6 = (s32)((u32)D_AMGR_B042F4 * 1.5);
    D_AMGR_B0429C = _uvMemAllocAlign8(D_AMGR_B042F4 * sizeof(AMDMABuffer));
    uvMemSet(D_AMGR_B0429C, 0, D_AMGR_B042F4 * sizeof(AMDMABuffer));
    D_AMGR_B042B0 = _uvMemAllocAlign8(D_AMGR_B042F6 * sizeof(OSIoMesg));
    uvMemSet(D_AMGR_B042B0, 0, D_AMGR_B042F6 * sizeof(OSIoMesg));
    D_AMGR_B042D0 = _uvMemAllocAlign8(D_AMGR_B042F6 * sizeof(OSMesg));
    uvMemSet(D_AMGR_B042D0, 0, D_AMGR_B042F6 * sizeof(OSMesg));
    uvMemSet(D_AMGR_B04300, 0, D_AMGR_B042FC);
    alHeapInit(&D_AMGR_B04328, D_AMGR_B04300, D_AMGR_B042FC);
    D_AMGR_B04338.heap = &D_AMGR_B04328;
    func_AMGR_005A8(&D_AMGR_B04338, 110);
    osSendMesg(&D_AMGR_B042D8, NULL, OS_MESG_BLOCK);
    if (D_AMGR_B04310 > 0 || D_AMGR_B04312 > 0) {
        D_AMGR_B0436C = func_80003520('CBCK');
        D_AMGR_B04364 = D_AMGR_B0436C->unk04(D_AMGR_B04310);
        D_AMGR_B04368 = D_AMGR_B0436C->unk04(D_AMGR_B04312);
    }
}

// Pilotwings 64 amCreateAudioMgr
void func_AMGR_005A8(ALSynConfig *c, OSPri priority) {
    s32 i;

    c->maxVVoices = D_AMGR_B04304;
    c->maxPVoices = D_AMGR_B04304;
    c->maxUpdates = D_AMGR_B04306;
    c->dmaproc = NULL;
    c->maxFXbusses = 8;
    c->fxType = AL_FX_CUSTOM;
    c->outputRate = 0;
    if (c->fxType == AL_FX_CUSTOM) {
        c->params = D_AMGR_D00010;
    }
    c->dmaproc = func_AMGR_0100C;
    c->outputRate = osAiSetFrequency(D_AMGR_B0430C);
    alInit(&D_AMGR_B04008.g, c);
    D_AMGR_D0000C = alSynGetFXRef(&D_AMGR_B04008.g.drvr, 0, 0);
    D_AMGR_B0429C[0].node.prev = NULL;
    D_AMGR_B0429C[0].node.next = NULL;
    for (i = 0; i < D_AMGR_B042F4 - 1; i++) {
        alLink(&D_AMGR_B0429C[i + 1].node, &D_AMGR_B0429C[i].node);
        D_AMGR_B0429C[i].ptr = alHeapAlloc(c->heap, 1, D_AMGR_B042F8);
    }
    D_AMGR_B0429C[i].ptr = alHeapAlloc(c->heap, 1, D_AMGR_B042F8);

    for (i = 0; i < 2; i++) {
        D_AMGR_B04008.ACMDList[i] = alHeapAlloc(c->heap, 1, D_AMGR_B042FA * sizeof(Acmd));
    }

    for (i = 0; i < 3; i++) {
        D_AMGR_B04008.audioInfo[i] = alHeapAlloc(c->heap, 1, sizeof(AudioInfo));
        D_AMGR_B04008.audioInfo[i]->msg.done.type = OS_SC_DONE_MSG;
        D_AMGR_B04008.audioInfo[i]->msg.done.info = D_AMGR_B04008.audioInfo[i];
        D_AMGR_B04008.audioInfo[i]->data = alHeapAlloc(c->heap, 1, D_AMGR_B042AC * 4);
    }
    osCreateMesgQueue(&D_AMGR_B04008.audioReplyMsgQ, D_AMGR_B04008.audioReplyMsgBuf, 8);
    osCreateMesgQueue(&D_AMGR_B04008.audioFrameMsgQ, D_AMGR_B04008.audioFrameMsgBuf, 8);
    osCreateMesgQueue(&D_AMGR_B042B8, D_AMGR_B042D0, D_AMGR_B042F6);
    osCreateMesgQueue(&D_AMGR_B042D8, D_AMGR_B042F0, 1);
    osCreateThread(&D_AMGR_B04008.thread, 3, func_AMGR_00A7C, NULL, &D_AMGR_B00008[0x7FE], priority);
    osStartThread(&D_AMGR_B04008.thread);
}

void func_AMGR_008C0(void) {
    osDestroyThread(&D_AMGR_B04008.thread);
    alClose(&D_AMGR_B04008.g);
    if (D_AMGR_B0435C & 1) {
        func_800031A8(D_AMGR_B04300);
    }
    func_800031A8(D_AMGR_B0429C);
    func_800031A8(D_AMGR_B042B0);
    func_800031A8(D_AMGR_B042D0);
    D_AMGR_B0436C->unk08(D_AMGR_B04364);
    D_AMGR_B0436C->unk08(D_AMGR_B04368);
    func_80003760('CBCK');
    D_AMGR_B04360 = 1;
}

void func_AMGR_00980(void) {
    s32 outputRate;
    f32 fsize;

    outputRate = osAiSetFrequency(D_AMGR_B0430C);
    switch (D_80000300) {
        case OS_TV_PAL:
            fsize = ((f32)outputRate * 1) / 50.0f;
            break;
        case OS_TV_NTSC:
        case OS_TV_MPAL:
            fsize = ((f32)outputRate * 1) / 60.0f;
            break;
    }
    D_AMGR_B042A8 = (s32)fsize;
    if (D_AMGR_B042A8 < fsize) {
        D_AMGR_B042A8++;
    }
    if (D_AMGR_B042A8 & 0xF) {
        D_AMGR_B042A8 = (D_AMGR_B042A8 & ~0xF) + 0x10;
    }
    D_AMGR_B042A4 = D_AMGR_B042A8 - 16;
    D_AMGR_B042AC = D_AMGR_B042A8 + 0x100 + 16;
}

// Pilotwings 64 __amMain
void func_AMGR_00A7C(void *arg) {
    s32 done = FALSE;
    u32 ret;
    AudioMsg *msg = NULL;
    AudioInfo *lastInfo = NULL;

    osRecvMesg(&D_AMGR_B042D8, (OSMesg *)&msg, OS_MESG_BLOCK);
    _uvScAddClient(D_8002F4F8, &D_AMGR_B00000, &D_AMGR_B04008.audioFrameMsgQ);
    while (!done) {
        osRecvMesg(&D_AMGR_B04008.audioFrameMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
        if (D_AMGR_B04360 != 0) {
            continue;
        }
        func_80004958(0, 0x29);
        switch (msg->gen.type) {
            case OS_SC_PRE_NMI_MSG:
                break;
            case OS_SC_RETRACE_MSG:
                ret = func_AMGR_00C50(D_AMGR_B04008.audioInfo[D_AMGR_B042A0 % 3], lastInfo);
                if (D_AMGR_B04364 != 0) {
                    D_AMGR_B0436C->unk0C(D_AMGR_B04364, 0);
                }
                if (ret != 0) {
                    osRecvMesg(&D_AMGR_B04008.audioReplyMsgQ, (OSMesg *)&msg, OS_MESG_BLOCK);
                    func_AMGR_00E7C(msg->done.info);
                    lastInfo = msg->done.info;
                }
                if (D_AMGR_B04368 != 0) {
                    D_AMGR_B0436C->unk0C(D_AMGR_B04368, 0);
                }
                break;
            case 10:
                done = TRUE;
                break;
        }
    }
    alClose(&D_AMGR_B04008.g);
}

// Pilotwings 64 __amHandleFrameMsg
u32 func_AMGR_00C50(AudioInfo *info, AudioInfo *lastInfo) {
    s16 *audioPtr;
    Acmd *acmdPtr;
    s32 cmdLen;
    OSScTask *task;

    func_8000110C(1);
    func_AMGR_01044();
    audioPtr = (s16 *)osVirtualToPhysical(info->data);
    if (lastInfo != NULL) {
        osAiSetNextBuffer(lastInfo->data, lastInfo->frameSamples << 2);
    }
    info->frameSamples = ((D_AMGR_B042A8 - (osAiGetLength() >> 2) + 0x100) + 16) & ~0xF;
    if (info->frameSamples < D_AMGR_B042A4) {
        info->frameSamples = D_AMGR_B042A4;
    }
    if (info->frameSamples > D_AMGR_B042AC) {
        info->frameSamples = D_AMGR_B042AC;
    }
    if (audioPtr == NULL) {
        *(s32 *)NULL = 0;
    }
    alHeapCheck(&D_AMGR_B04328);
    acmdPtr = alAudioFrame(D_AMGR_B04008.ACMDList[D_AMGR_D00004], &cmdLen, audioPtr, info->frameSamples);
    alHeapCheck(&D_AMGR_B04328);
    if (cmdLen == 0) {
        return 0;
    }
    info->task.next = NULL;
    info->task.msgQ = &D_AMGR_B04008.audioReplyMsgQ;
    info->task.msg = &info->msg;
    info->task.flags = OS_SC_NEEDS_RDP;

    task = &info->task;
    task->list.t.data_ptr = (u64 *)D_AMGR_B04008.ACMDList[D_AMGR_D00004];
    task->list.t.data_size = (acmdPtr - D_AMGR_B04008.ACMDList[D_AMGR_D00004]) * sizeof(Acmd);
    task->list.t.type = M_AUDTASK;
    task->list.t.ucode_boot = (u64 *)D_80019CE0;
    task->list.t.ucode_boot_size = (s32)D_80019DB0 - (s32)D_80019CE0;
    task->list.t.flags = 0;
    task->list.t.ucode = (u64 *)D_8001E810;
    task->list.t.ucode_data = (u64 *)D_80022910;
    task->list.t.ucode_data_size = SP_UCODE_DATA_SIZE;
    task->list.t.yield_data_ptr = NULL;
    task->list.t.yield_data_size = 0;
    task->list.t.dram_stack_size = 0;
    task->list.t.dram_stack = NULL;
    func_80004958(0, 0x2C);
    func_8000110C(0);
    osSendMesg(func_800042DC(D_8002F4F8), &info->task, OS_MESG_BLOCK);
    D_AMGR_D00004 ^= 1;
    return 1;
}

// Pilotwings 64 __amHandleDoneMsg, emptied
void func_AMGR_00E7C(AudioInfo *info) {
}

// Pilotwings 64 __amDMA
s32 func_AMGR_00E84(s32 addr, s32 len, void *state) {
    void *foundBuffer;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *lastDmaPtr;
    s32 delta;
    s32 addrEnd;
    s32 buffEnd;

    dmaPtr = D_AMGR_B04290.firstUsed;
    lastDmaPtr = NULL;

    addrEnd = addr + len;

    while (dmaPtr) {
        buffEnd = dmaPtr->startAddr + D_AMGR_B042F8;
        if ((u32)addr < dmaPtr->startAddr) {
            break;
        }

        if (buffEnd >= addrEnd) {
            dmaPtr->lastFrame = D_AMGR_B042A0;
            foundBuffer = dmaPtr->ptr + addr - dmaPtr->startAddr;
            return osVirtualToPhysical(foundBuffer);
        }
        lastDmaPtr = dmaPtr;
        dmaPtr = (AMDMABuffer *)dmaPtr->node.next;
    }

    dmaPtr = D_AMGR_B04290.firstFree;

    D_AMGR_B04290.firstFree = (AMDMABuffer *)dmaPtr->node.next;
    alUnlink(&dmaPtr->node);
    if (lastDmaPtr != NULL) {
        alLink(&dmaPtr->node, &lastDmaPtr->node);
    } else if (D_AMGR_B04290.firstUsed != NULL) {
        lastDmaPtr = D_AMGR_B04290.firstUsed;
        D_AMGR_B04290.firstUsed = dmaPtr;
        dmaPtr->node.next = &lastDmaPtr->node;
        dmaPtr->node.prev = NULL;
        lastDmaPtr->node.prev = &dmaPtr->node;
    } else {
        D_AMGR_B04290.firstUsed = dmaPtr;
        dmaPtr->node.next = NULL;
        dmaPtr->node.prev = NULL;
    }

    foundBuffer = dmaPtr->ptr;
    delta = addr & 1;
    addr -= delta;
    dmaPtr->startAddr = addr;
    dmaPtr->lastFrame = D_AMGR_B042A0;
    osPiStartDma(&D_AMGR_B042B0[D_AMGR_D00000++], OS_MESG_PRI_HIGH, OS_READ, addr, foundBuffer, D_AMGR_B042F8,
                 &D_AMGR_B042B8);
    return osVirtualToPhysical(foundBuffer) + delta;
}

// Pilotwings 64 __amDmaNew
ALDMAproc func_AMGR_0100C(AMDMAState **state) {
    if (D_AMGR_B04290.initialized == 0) {
        D_AMGR_B04290.firstUsed = NULL;
        D_AMGR_B04290.firstFree = D_AMGR_B0429C;
        D_AMGR_B04290.initialized = 1;
    }
    *state = &D_AMGR_B04290;
    return func_AMGR_00E84;
}

// Pilotwings 64 __clearAudioDMA
void func_AMGR_01044(void) {
    s32 i;
    OSIoMesg *iomsg = NULL;
    AMDMABuffer *dmaPtr;
    AMDMABuffer *nextPtr;

    for (i = 0; i < D_AMGR_D00000; i++) {
        osRecvMesg(&D_AMGR_B042B8, (OSMesg *)&iomsg, OS_MESG_NOBLOCK);
    }

    dmaPtr = D_AMGR_B04290.firstUsed;
    while (dmaPtr) {
        nextPtr = (AMDMABuffer *)dmaPtr->node.next;

        if (dmaPtr->lastFrame + 2 < D_AMGR_B042A0) {
            if (D_AMGR_B04290.firstUsed == dmaPtr) {
                D_AMGR_B04290.firstUsed = (AMDMABuffer *)dmaPtr->node.next;
            }
            alUnlink(&dmaPtr->node);
            if (D_AMGR_B04290.firstFree) {
                alLink(&dmaPtr->node, &D_AMGR_B04290.firstFree->node);
            } else {
                D_AMGR_B04290.firstFree = dmaPtr;
                dmaPtr->node.next = 0;
                dmaPtr->node.prev = 0;
            }
        }
        dmaPtr = nextPtr;
    }

    D_AMGR_D00000 = 0;
    D_AMGR_B042A0++;
}

void func_AMGR_01160(void) {
}

void func_AMGR_01168(void) {
}

s32 func_AMGR_01170(s32 which) {
    switch (which) {
        case 1:
            return D_AMGR_B04364;
        case 2:
            return D_AMGR_B04368;
    }
    return 0;
}

void func_AMGR_011A8(f32 arg0) {
    D_AMGR_B04314 = arg0;
}

void func_AMGR_011B4(f32 *arg0) {
    *arg0 = D_AMGR_B04314;
}

void func_AMGR_011C4(f32 arg0) {
    D_AMGR_B04318 = arg0;
}

void func_AMGR_011D0(f32 *arg0) {
    *arg0 = D_AMGR_B04318;
}

void func_AMGR_011E0(s32 arg0) {
    D_AMGR_B0431C = arg0;
}

void func_AMGR_011EC(s32 *arg0) {
    *arg0 = D_AMGR_B0431C;
}

void func_AMGR_011FC(f32 arg0) {
    D_AMGR_B04320 = arg0;
}

void func_AMGR_01208(f32 *arg0) {
    *arg0 = D_AMGR_B04320;
}

s32 func_AMGR_01218(void) {
    s32 *fx = D_AMGR_D0000C;

    return *fx;
}

void func_AMGR_01228(s32 section, s32 field, s32 value) {
    if (section >= 0 && section < 8 && field >= 0 && field < 8) {
        alSynSetFXParam(&D_AMGR_B04008.g.drvr, D_AMGR_D0000C, (section * 8) + field + 2, &value);
    }
}

s32 func_AMGR_0129C(s32 section, s32 field) {
    s32 *fx = D_AMGR_D0000C;

    if (section >= 0 && section < 8 && field >= 0 && field < 8) {
        return fx[(section * 8) + field + 2];
    }
    return -1;
}

void func_AMGR_012E4(void) {
    D_AMGR_B04360 = 1;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(AmgrInterface *);
} D_AMGR_D00118 = { 0x44, 0, func_AMGR_0000C };

#ifndef KERNEL_H
#define KERNEL_H

// Paradigm "UltraVision" game kernel in the boot segment (src/kernel). Several translation units
// are the Pilotwings 64 kernel's (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md): clocks,
// filesystem, the copy and read helpers in media.c, and most of sched.c.

#include "common.h"
#include <PR/sched.h>

// Four-character tags of the file table (FORM UVFT) and of module containers (FORM MODU)
#define TAG_UVMO 0x55564D4F // 'UVMO': code modules
#define TAG_UVTX 0x55565458 // 'UVTX': textures
#define TAG_UVTP 0x55565450 // 'UVTP': texture palette table
#define TAG_UVFT 0x55564654 // 'UVFT': fonts (also the file table's own FORM type)
#define TAG_COMM 0x434F4D4D // 'COMM'
#define TAG_CODE 0x434F4445 // 'CODE'
#define TAG_RELA 0x52454C41 // 'RELA'
#define TAG_GZIP 0x475A4950 // 'GZIP'
#define TAG_PAD  0x50414420 // 'PAD '

// timer.c
typedef struct {
    f64 last;    // duration of the last start/stop interval
    f64 start;   // clock at start, -1.0 when stopped
    f64 pausedAt;
    f64 total;   // sum of the intervals
    s32 tag;
    s32 count;   // number of intervals
    u8 paused;
    u8 used;
} uvTimer; // size = 0x30

s32 uvTimerAlloc(s32 tag);
void uvTimerFree(s32 id);
void uvTimerStart(s32 id);
void uvTimerStop(s32 id);
void uvTimerAddCount(s32 id, s32 n);
void uvTimerReset(s32 id);
void uvTimerGet(s32 id, ...);
void uvTimerInit(void);
void uvTimerPause(s32 id, s32 pause);
void uvTimerPauseAll(s32 pause);

// clocks.c
#define UV_CLK_WRAP_SECS 93.875101696
#define UV_CLK_TICK_FREQ 45751932.284543216

#define UV_CLKID_SCHED 105
#define UV_CLKID_FRAME 106
#define UV_CLKID_TIMER 107

typedef struct uvClockState {
    u32 wraps; // number of times the count register has wrapped
    u32 ticks; // count register at the last reset
} uvClockState_t;

void uvClkInit(void);
void uvClkUpdate(void);
f64 uvClkGetSec(s32 clkId);
void uvClkReset(s32 clkId);

// filetable.c
typedef struct {
    u32 romAddr; // 0 when the entry is empty
    void* data;  // loaded data (or module interface table)
    s32 refs;
    s32 unkC;
} uvFtEntry; // size = 0x10

typedef struct {
    u32 tag;
    u16 count;
    uvFtEntry* entries;
} uvFtClass; // size = 0xC

// texture palette table ('UVTP' entry): texture idx indices[i] is replaced by texture values[i]
typedef struct {
    u16 count;
    u16* indices;
    u16* values;
} uvFtPalette;

void uvFtInit(void);
u16 uvFtGetCount(u32 tag);
s32 uvFtFindClass(u32 tag);
s32 uvFtCheckIndex(s32 cls, s32 idx);
void uvFtUnload(u32 tag, void* data);
u32 uvFtGetRomAddr(u32 tag, s32 idx);
void* uvFtGetData(u32 tag, s32 idx);
void* uvFtLoad(u32 tag, s32 idx);
void uvFtSetCurrent(void* data);
void* uvFtAcquire(u32 tag, s32 idx);
void uvFtRelease(u32 tag, s32 idx);
u32 uvFtReadBlock(s32 fileIdx, u32* sizeOut, void** dataOut, s32 flags);

// filesystem.c: open IFF-style files in ROM (or RAM), read chunk by chunk
typedef struct {
    u32 address;
    u32 tag;
    u32 length;
    u32 offset;
} uvFileState;

s32 uvFileReadHeader(s32 addr);
void uvFile_80223F30(s32 idx);
u32 uvFileGetCurAddress(s32 idx);
u32 uvFileGetCurLength(s32 idx);
u32 uvFileGetCurTag(s32 idx);
u32 uvFileReadBlock(s32 idx, u32* sizeOut, void** arg2);
u32 uvFile_80224170(s32 idx, void* arg1, void** arg2, u32 tag, s32 count);
void uvFile_8022427C(s32 idx);

// media.c
void _uvMediaCopy(void* vAddr, void* devAddr, u32 nbytes);
void uvMemSet(void* vAddr, u8 value, u32 nbytes);
u64 uvMemRead(void* vAddr, u32 nbytes);

// memory.c
typedef struct uvMemBlock {
    struct uvMemBlock* next;
    u32 size; // bytes, header included
} uvMemBlock;

extern u8 gAppThreadStack[0x3000];

void uvMemInit(void);
void uvMemHeapReset(void);
void uvMemFillStack(s32 fill);
void uvMemFillFree(s32 fill);
void _uvMemAddFree(uvMemBlock* block);
s32 uvMemReserve(u8* addr, s32 size, u32* padBefore, u32* padAfter);
void uvMemReset(s32 fill);
void* _uvMemAlloc(s32 size, s32 alignment);
void* _uvMemAllocAlign8(s32 size);
void* _uvMemAllocAlign16(s32 size);
void _uvMemFree(void* addr);
void _uvMemFree16(void* addr);

// module.c: relocatable code modules (FORM MODU)
typedef struct {
    u32 ifaceSize;  // bytes the loader allocates in front of the code for the interface table
    u32 entry;      // entry point offset in text
    u32 textSize;
    u32 rodataSize;
    u32 dataSize;
    u32 bssSize;
    s32 relaCount;
    u32 tag;
    u32* rela;      // COMM word 8 in the ROM; the loader stores the RELA chunk's address here
} uvModuleComm;

extern u32* gModuleTags;
extern u32* gModuleIfaceSizes;
extern s16 gModuleCount;

void uvModuleInit(void);
s32 uvModuleFind(u32 tag);
void* uvModuleGetLoaded(u32 tag);
void* uvModuleGet(u32 tag);
void* uvModuleGetByIndex(s32 idx);
void* uvModuleLoad(u32 romAddr);
void uvModuleRelease(u32 tag);
void uvModuleRelocate(u8* base, uvModuleComm* comm);
u32 uvModuleFindByAddr(u32 addr, s32* idxOut);

// sched.c
typedef struct {
    f64 time;
    s32 type;
    s32 status;
} uvSchedEvent; // size = 0x10

typedef struct {
    uvSchedEvent events[30];
} uvSchedEventRing; // size = 0x1E0

// libultra's OSSched without the doAudio field
typedef struct {
    OSScMsg retraceMsg;
    OSScMsg prenmiMsg;
    OSMesgQueue interruptQ;
    OSMesg intBuf[OS_SC_MAX_MESGS];
    OSMesgQueue cmdQ;
    OSMesg cmdMsgBuf[OS_SC_MAX_MESGS];
    OSThread thread;
    OSScClient* clientList;
    OSScTask* audioListHead;
    OSScTask* gfxListHead;
    OSScTask* audioListTail;
    OSScTask* gfxListTail;
    OSScTask* curRSPTask;
    OSScTask* curRDPTask;
    u32 frameCount;
} uvSched; // size = 0x280

void uvSetVideoMode(void);
void _uvScAddClient(uvSched* sc, OSScClient* client, OSMesgQueue* mq);
OSMesgQueue* _uvScGetCmdQ(uvSched* sc);

// system.c
void _uvDebugPrintf(char* fmt, ...);
void _uvDMA(void* vAddr, u32 devAddr, u32 nbytes);
void uvWaitForMesg(u8 type);

#endif

// system.c: kernel start-up (bootproc, the kernel, application and fault threads), kernel
// re-initialisation between game modes, cartridge DMA, controller start-up and the fault screen
// (a backtrace drawn straight into both frame buffers). Thread_Kernel, bootproc, _uvDMA,
// uvWaitForMesg and uvContMesgInit are Pilotwings 64's (src/kernel/system.c of Pilotwings64Decomp,
// MIT; see docs/THIRD_PARTY.md) without debug strings.
#include "common.h"
#include "kernel.h"
#include "macros.h"

u8 D_8001F7D0 = 0; // byte the heap and stack are filled with on a kernel reset
s32 D_8001F7D4 = 0; // set by the fault thread
s32 D_8001F7D8 = 0; // id of the faulted thread
s32 D_8001F7DC = 1; // first uvSysInit
u16 D_8001F7E0[16] = {
    0xF6DE, 0x2492, 0xE54E, 0xE59E, 0xB792, 0xF39E, 0xF3DE, 0xE492,
    0xF7DE, 0xF792, 0xF7DA, 0x93DE, 0xF24E, 0x27DE, 0xF3CE, 0xF3C8,
}; // 3x5 glyphs of the hexadecimal digits
u16 D_8001F800[14] = {
    0xF6DE, 0xB6DE, 0xE924, 0x0000, 0xF6DE, 0xF348, 0x0000,
    0xBFDA, 0xF3CE, 0xBFDA, 0xF6DE, 0xF7EA, 0xB524, 0x0000,
}; // 3x5 glyphs of the fault banner, 0 = new line

u8 gFaultThreadStack[0x70];
u8 D_8002F570[0x10];
OSMesgQueue D_8002F580;
OSMesg D_8002F598;
OSThread gFaultThread;
u32 D_8002F750;
u8 gKernelThreadStack[0x70];
u8 D_8002F7C8[0x10];
s32 D_8002F7D8; // fill the heap on a kernel reset and on allocation
s32 D_8002F7DC; // set when an allocation fails
OSIoMesg gPiDmaBlockReq;
OSMesg gPiDmaBuf[1];
OSMesgQueue gPiDmaQ;
OSMesg gSiContBuf[3];
OSMesgQueue gSiContQ;
OSMesg gPiMgrCmdBuf[0x1C];
OSMesgQueue gPiMgrCmdQ;
s32 D_8002F8C8;
OSThread gAppThread;
OSThread gKernelThread;
OSContStatus gSiContStatus[4];

extern s32 D_8001F630;

s32 osPiRawReadIo(u32 devAddr, u32* data);
void _uvScClearClients(void);
void app_entrypoint(void);
void Thread_Kernel(void* arg);
void Thread_Fault(void* arg);
void Thread_App();
void uvFaultDrawChar(s32 x, s32 y, s32 glyph, u16 fg, u16 bg);
void uvFaultDrawDigit(s32 x, s32 y, s32 digit, u16 fg, u16 bg);
void uvFaultDrawHex(u32 value, s32 x, s32 y);
void uvFaultDrawAddr(u32 addr, s32 y);

void uvSysInit(void) {
    if (D_8001F7DC != 0) {
        uvMemInit();
        uvSetVideoMode();
        uvClkInit();
        uvTimerInit();
        uvFtInit();
        uvModuleInit();
        D_8001F7DC = 0;
        if (D_8002F8C8 != 0) {
            *(s32*)0 = 0;
        }
    } else {
        _uvScClearClients();
        uvMemReset(0);
        uvFtInit();
        uvModuleInit();
        uvTimerInit();
    }
}

void uvSys_80004BE0(void) {
}

void uvWaitForMesg(u8 type) {
    switch (type) {
    case 0:
        osRecvMesg(&gPiDmaQ, NULL, OS_MESG_BLOCK);
        return;
    }
}

void bootproc(void* arg0) {
    u32 devAddr;
    s32 pad;
    u8 sp38[0x40];
    s32 i;

    osInitialize();
    osAiSetFrequency(22050);
    devAddr = 0xFFB000;
    for (i = 0; i < ARRAY_COUNT(sp38); i += 4) {
        osPiRawReadIo(devAddr, (u32*)&sp38[i]);
        devAddr += 4;
    }
    osCreateThread(&gKernelThread, 1, Thread_Kernel, sp38, gKernelThreadStack + sizeof(gKernelThreadStack), 0xC);
    osStartThread(&gKernelThread);
}

// Each glyph bit is a 2 by 2 block in both frame buffers. The `(s32)color` stores give the
// colour its own copy for the pixel loops (the ROM's `or v0, s6`), and the bit counter is
// incremented after the test, not inside it.
void uvFaultDrawChar(s32 x, s32 y, s32 glyph, u16 fg, u16 bg) {
    s32 row;
    s32 col;
    s32 i;
    s32 j;
    s32 bit;
    s32 px;
    u16 color;

    bit = 0;
    for (row = 0; row != 14; row += 2) {
        for (col = 0, px = x; col != 10; col += 2, px += 2) {
            if ((col == 0) || (row == 0) || (col == 8) || (row == 12)) {
                color = bg;
            } else {
                if ((1 << (15 - bit)) & glyph) {
                    color = fg;
                } else {
                    color = bg;
                }
                bit++;
            }
            for (i = 0; i != 2; i++) {
                for (j = 0; j != 2; j++) {
                    ((u16*)0x80200000)[(px + i) + (row + j + y) * 320] = (s32)color;
                    ((u16*)0x801DA800)[(px + i) + (row + j + y) * 320] = (s32)color;
                }
            }
        }
    }
}

void uvFaultDrawDigit(s32 x, s32 y, s32 digit, u16 fg, u16 bg) {
    uvFaultDrawChar(x, y, D_8001F7E0[digit], fg, bg);
}

void uvFaultDrawBanner(s32 x, s32 y) {
    s16 px;
    s16 i;
    u16 glyph;

    px = x;
    for (i = 0; i < 13; i++) {
        px += 10;
        glyph = D_8001F800[i];
        if (glyph == 0) {
            px = x;
            y += 16;
        } else {
            uvFaultDrawChar(px, (s16)y, glyph, 0xFFFF, 1);
        }
    }
}

void uvFaultDrawHex(u32 value, s32 x, s32 y) {
    s16 yy;
    s16 i;

    yy = y;
    for (i = 0; i < 8; i++) {
        uvFaultDrawDigit((s16)(i * 10 + x), yy, (value >> (28 - i * 4)) & 0xF, 0xFFFF, 1);
    }
}

void uvFaultDrawAddr(u32 addr, s32 y) {
    u32 tag;
    s32 idx;

    tag = uvModuleFindByAddr(addr, &idx);
    if (tag != 0) {
        uvFaultDrawHex(tag, 20, y);
        addr -= (u32)uvModuleGetLoaded(tag);
        addr -= gModuleIfaceSizes[idx];
    } else {
        addr = addr - 0x80000450;
    }
    uvFaultDrawHex(addr, 120, y);
    osWritebackDCacheAll();
}

void uvFaultBacktrace(u32* pc, u8* sp, s32 y) {
    static s32 D_8001F81C = 0; // depth
    u32* p;
    u32 ins;
    u32 op;
    s32 pad;
    u32 ra;

    if (D_8001F81C < 13) {
        ra = 0;
        uvFaultDrawAddr((u32)pc, y);
        p = pc;
        while ((u32)p < 0x80400000) {
            ins = *p++;
            op = ins & 0xFFFF0000;
            if (0x8FBF0000 == op) {
                ra = *(u32*)(sp + (s16)(ins & 0xFFFF));
            }
            if (op == 0x27BD0000) {
                if ((s16)(ins & 0xFFFF) < 0) {
                    break;
                }
                sp += (s16)(ins & 0xFFFF);
            }
            if (op == 0xAFBF0000) {
                break;
            }
            if ((ins == 0x03E00008) && (D_8001F81C == 0) && (ra == 0)) {
                ra = D_8002F750;
            }
            if (ins == 0x42000018) {
                break;
            }
        }
        if (ra != 0) {
            D_8001F81C++;
            uvFaultBacktrace((u32*)(ra - 4), sp, y + 16);
            D_8001F81C--;
        }
    }
}

// defined after uvFaultBacktrace so that its function-scope depth counter keeps its .data place
u8 gSiContPattern = 0;

void Thread_Fault(void* arg) {
    s32 pad;
    OSMesg msg;
    OSThread* t;

    msg = NULL;
    osCreateMesgQueue(&D_8002F580, &D_8002F598, 1);
    osSetEventMesg(OS_EVENT_FAULT, &D_8002F580, (OSMesg)0x10);
    while (1) {
        osRecvMesg(&D_8002F580, &msg, OS_MESG_BLOCK);
        t = __osGetCurrFaultedThread();
        if (t->state != OS_STATE_STOPPED) {
            osStopThread(t);
        }
        D_8001F7D8 = t->id;
        D_8001F7D4 = 1;
    }
}

void Thread_App() {
    app_entrypoint();
}

void Thread_Kernel(void* arg) {
    osCreatePiManager(OS_PRIORITY_PIMGR, &gPiMgrCmdQ, gPiMgrCmdBuf, ARRAY_COUNT(gPiMgrCmdBuf));
    osCreateMesgQueue(&gPiDmaQ, gPiDmaBuf, 1);
    osCreateThread(&gFaultThread, 0, Thread_Fault, NULL, gFaultThreadStack + sizeof(gFaultThreadStack), 0xFA);
    osStartThread(&gFaultThread);
    osCreateThread(&gAppThread, 6, Thread_App, arg, gAppThreadStack + D_8001F630 - 0x10, 0xA);
    osStartThread(&gAppThread);
    osSetThreadPri(NULL, 0);
    while (1) {
    }
}

void _uvDebugPrintf(char* fmt, ...) {
}

void _uvDMA(void* vAddr, u32 devAddr, u32 nbytes) {
    s32 dest = (s32)vAddr;

    if (dest % 8) {
        return;
    }
    if ((s32)devAddr % 2) {
        return;
    }
    if (0x400000 < nbytes) {
        return;
    }
    if (nbytes & 1) {
        nbytes = (nbytes + 1) & ~1;
    }
    osWritebackDCache((void*)dest, (s32)nbytes);
    osPiStartDma((OSIoMesg*)&gPiDmaBlockReq, 0, 0, devAddr, (void*)dest, nbytes, &gPiDmaQ);
    osInvalDCache((void*)dest, (s32)nbytes);
    uvWaitForMesg(0);
}

u8 uvContMesgInit(OSMesgQueue** qOut, OSContStatus** statusOut) {
    OSMesg mesgBuf[2];
    OSMesgQueue mq;
    OSTimer timer;
    OSMesg dummy;

    *statusOut = gSiContStatus;
    if (gSiContPattern == 0) {
        osCreateMesgQueue(&mq, mesgBuf, ARRAY_COUNT(mesgBuf));
        osSetTimer(&timer, 10000, 0, &mq, mesgBuf);
        osRecvMesg(&mq, &dummy, OS_MESG_BLOCK);
        osCreateMesgQueue(&gSiContQ, gSiContBuf, ARRAY_COUNT(gSiContBuf));
        osSetEventMesg(OS_EVENT_SI, &gSiContQ, (OSMesg)0x33333333);
        osContInit(&gSiContQ, &gSiContPattern, *statusOut);
    }
    *qOut = &gSiContQ;
    return gSiContPattern;
}

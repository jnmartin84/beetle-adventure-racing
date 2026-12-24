// sched.c: the RCP task scheduler. Most of it is Pilotwings 64's (src/kernel/sched.c of
// Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md) without debug strings; Beetle adds the video
// mode setup (in Pilotwings 64's system.c), a flush, client removal and frame pacing.
#include "common.h"
#include "kernel.h"

#define VIDEO_MSG 666
#define RSP_DONE_MSG 667
#define RDP_DONE_MSG 668
#define PRE_NMI_MSG 669

s32 D_8001F7C0 = 0; // frames per swap requested
s32 D_8001F7C4 = 0; // retraces since the last swap

uvSchedEventRing D_8002DAE0[5]; // CPU events per ring
uvSchedEventRing D_8002E440[5]; // RCP events per ring
s32 D_8002EDA0[5];
s32 D_8002EDB8[5];
f64 D_8002EDD0[5];
OSScTask* D_8002EDF8;    // audio task
OSScTask* D_8002EE00[2]; // graphics tasks
OSScTask* D_8002EE08;    // graphics task whose frame buffer is waiting to be shown
OSMesgQueue D_8002EE10;
OSMesg D_8002EE28[8];
u8 gSchedStack[0x400];
u8 D_8002F248[8];
u8 D_8002F250; // retraces until the next swap
u8 gSchedRspStatus;
u8 gSchedRdpStatus;
u8 D_8002F253; // yield requested
u8 D_8002F254; // graphics task yielded
u8 D_8002F255;
u8 D_8002F256;
u8 D_8002F257; // retraces the RDP has been busy
u8 D_8002F258; // retraces the RSP has been busy
s32 D_8002F25C;
s32 D_8002F260;
s32 D_8002F264;
s32 D_8002F268;
s32 D_8002F26C; // do not swap buffers
s32 gSchedRingIdx;
s32 gNmiAsserted;
uvSched gSchedInst;
uvSched* gSchedPtr;

void _uvScCreateScheduler(uvSched* sc, void* stack, s32 priority, u8 mode, u8 numFields);
void _uvScMain(void* arg0);
void _uvScHandleRetrace(void);
void _uvScHandleRSP(void);
void _uvScHandleRDP(void);
void _uvScHandleNMI(void);
void _uvScRunGfx(void);
void _uvScRunAud(void);
void _uvScDoneAud(void);
void _uvScDoneGfx(void);
void _uvScDlistRecover(void);
void _uvScLogCpuEvent(s32 arg0);
void _uvScLogIntoRing(void);
void uvSc_8022C34C(void);
void uvSc_8022C3C0(u8 arg0, s32 arg1);

void uvSetVideoMode(void) {
    s32 viMode;

    osCreateMesgQueue(&D_8002EE10, D_8002EE28, 10);
    switch (osTvType) {
    case OS_TV_PAL:
        viMode = OS_VI_PAL_LAN1;
        break;
    case OS_TV_NTSC:
        viMode = OS_VI_NTSC_LAN1;
        break;
    case OS_TV_MPAL:
        viMode = OS_VI_MPAL_LAN1;
        break;
    default:
        viMode = OS_VI_PAL_LAN1;
        break;
    }
    gSchedPtr = &gSchedInst;
    _uvScCreateScheduler(gSchedPtr, gSchedStack + sizeof(gSchedStack), OS_PRIORITY_APPMAX, viMode, 1);
}

void _uvScFlush(void) {
    OSMesg msg;

    while (osRecvMesg(&gSchedPtr->interruptQ, &msg, OS_MESG_NOBLOCK) != -1) {
    }
    D_8002F258 = D_8002F257 = 0;
    D_8002EE00[0] = D_8002EE00[1] = D_8002EDF8 = NULL;
    gSchedRspStatus = gSchedRdpStatus = D_8002F254 = D_8002F253 = 0;
}

void _uvScDoneGfx(void) {
    OSScTask* scTask = D_8002EE00[D_8002F256];

    if (gNmiAsserted == 0) {
        if (scTask == NULL) {
            _uvScLogIntoRing();
            return;
        }
        if (D_8002F254 == 0) {
            if ((gSchedRspStatus == 'g') || (gSchedRdpStatus != 0)) {
            } else {
                uvSc_8022C3C0(0, 0x32);
                osSendMesg(scTask->msgQ, scTask->msg, OS_MESG_BLOCK);
                if (D_8001F7C4 < D_8001F7C0) {
                    D_8002F250 = D_8001F7C0 - D_8001F7C4 + 1;
                } else {
                    D_8002F250 = 1;
                    if (D_8002F26C == 0) {
                        osViSwapBuffer(scTask->framebuffer);
                    }
                }
                D_8002EE08 = D_8002EE00[D_8002F256];
                D_8002EE00[D_8002F256] = NULL;
            }
        }
    }
}

void _uvScDoneAud(void) {
    if (D_8002EDF8 == NULL) {
        return;
    }
    uvSc_8022C3C0(1, 0x2C);
    if (gNmiAsserted == 0) {
        osSendMesg(D_8002EDF8->msgQ, D_8002EDF8->msg, OS_MESG_BLOCK);
    }
    D_8002EDF8 = NULL;
    if (D_8002EE00[D_8002F256] != 0) {
        _uvScRunGfx();
    }
}

void _uvScRunAud(void) {
    if (gNmiAsserted == 0) {
        if (D_8002EDF8 == NULL) {
            return;
        }
        gSchedRspStatus = 'a';
        uvSc_8022C3C0(1, 0x29);
        osWritebackDCacheAll();
        osSpTaskLoad(&D_8002EDF8->list);
        osSpTaskStartGo(&D_8002EDF8->list);
    }
}

void _uvScRunGfx(void) {
    OSScTask* scTask;

    scTask = D_8002EE00[D_8002F256];
    if ((gNmiAsserted == 0) || (D_8002F254 != 0)) {
        if (scTask == NULL) {
            return;
        }
        if ((gSchedRspStatus != 'g') && ((D_8002F254 != 0) || (gSchedRdpStatus != 'g'))) {
            if (osViGetCurrentFramebuffer() == osViGetNextFramebuffer()) {
                gSchedRspStatus = 'g';
                if (D_8002F254 == 0) {
                    D_8002F25C += 1;
                    gSchedRdpStatus = 'g';
                }
                uvSc_8022C3C0(1, 0x2A);
                D_8002F254 = D_8002F253 = 0;
                osWritebackDCacheAll();
                osSpTaskLoad(&scTask->list);
                osSpTaskStartGo(&scTask->list);
            }
        }
    }
}

void _uvScDlistRecover(void) {
    IO_WRITE(SP_STATUS_REG, 0x2902);
    if (gSchedRspStatus != 0) {
        osSendMesg(&gSchedPtr->interruptQ, (OSMesg)RSP_DONE_MSG, OS_MESG_NOBLOCK);
    }
    if (gSchedRdpStatus != 0) {
        osSendMesg(&gSchedPtr->interruptQ, (OSMesg)RDP_DONE_MSG, OS_MESG_NOBLOCK);
    }
}

void _uvScCreateScheduler(uvSched* sc, void* stack, s32 priority, u8 mode, u8 numFields) {
    gSchedPtr = sc;
    ((OSScTask*)D_8002EE00)->state = 0;
    ((OSScTask*)D_8002EE00)->next = 0;
    D_8002EDF8 = 0;
    D_8002F250 = 0;
    gSchedRspStatus = 0;
    gSchedRdpStatus = 0;
    D_8002F253 = 0;
    D_8002F254 = 0;
    D_8002F255 = 0;
    D_8002F256 = 0;
    D_8002F257 = 0;
    D_8002F258 = 0;
    D_8002F25C = 0;
    gSchedRingIdx = 0;
    D_8002F260 = 0;
    gNmiAsserted = 0;
    D_8002F264 = 1;
    D_8002F268 = 1;

    if ((sc && sc) != 0) { } // fakematch (Pilotwings 64)

    sc->clientList = 0;
    sc->curRSPTask = 0;
    sc->curRDPTask = 0;
    sc->frameCount = 0;
    sc->audioListHead = 0;
    sc->gfxListHead = 0;
    sc->audioListTail = (OSScTask*)&sc->audioListHead;
    sc->gfxListTail = (OSScTask*)&sc->gfxListHead;
    sc->retraceMsg.type = OS_SC_RETRACE_MSG;
    sc->prenmiMsg.type = OS_SC_PRE_NMI_MSG;

    osCreateMesgQueue(&sc->interruptQ, sc->intBuf, OS_SC_MAX_MESGS);
    osCreateMesgQueue(&sc->cmdQ, sc->cmdMsgBuf, OS_SC_MAX_MESGS);
    osCreateViManager(OS_PRIORITY_VIMGR);
    osViSetMode(&osViModeTable[mode]);
    osViBlack(TRUE);
    osViSwapBuffer((void*)0x100000);
    osViSetSpecialFeatures(OS_VI_GAMMA_DITHER_ON | OS_VI_DITHER_FILTER_ON);
    osSetEventMesg(OS_EVENT_SP, &sc->interruptQ, (OSMesg)RSP_DONE_MSG);
    osSetEventMesg(OS_EVENT_DP, &sc->interruptQ, (OSMesg)RDP_DONE_MSG);
    osSetEventMesg(OS_EVENT_PRENMI, &sc->interruptQ, (OSMesg)PRE_NMI_MSG);
    osViSetEvent(&sc->interruptQ, (OSMesg)VIDEO_MSG, (u32)numFields);

    osCreateThread(&sc->thread, 4, _uvScMain, (void*)sc, stack, priority);
    osStartThread(&sc->thread);

    uvClkReset(UV_CLKID_SCHED);
    uvSc_8022C34C();
}

void _uvScClearClients(void) {
    gSchedPtr->clientList = NULL;
}

void _uvScAddClient(uvSched* sc, OSScClient* client, OSMesgQueue* mq) {
    client->msgQ = mq;
    client->next = sc->clientList;
    sc->clientList = (OSScClient*)client;
}

void _uvScRemoveClient(uvSched* sc, OSScClient* client) {
    OSScClient* cur;
    OSScClient* prev;

    cur = sc->clientList;
    prev = (OSScClient*)&cur;
    while (cur != NULL) {
        if (cur == client) {
            prev->next = client->next;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

OSMesgQueue* _uvScGetCmdQ(uvSched* s) {
    return &s->cmdQ;
}

void _uvScMain(void* arg0) {
    OSMesg msg;
    msg = NULL;

    while (1) {
        osRecvMesg(&gSchedPtr->interruptQ, &msg, OS_MESG_BLOCK);

        switch ((int)msg) {
        case VIDEO_MSG:
            _uvScHandleRetrace();
            break;
        case RSP_DONE_MSG:
            _uvScHandleRSP();
            break;
        case RDP_DONE_MSG:
            _uvScHandleRDP();
            break;
        case PRE_NMI_MSG:
            _uvScHandleNMI();
            break;
        default:
            break;
        }
    }
}

void _uvScHandleRetrace(void) {
    OSScTask* msg;
    u32 taskType;
    OSScClient* var_s0;

    msg = NULL;
    uvClkUpdate();
    if (gNmiAsserted == 0) {
        D_8002F264 = 1;
        if (gSchedRspStatus) {
            D_8002F258 += 1;
        } else {
            D_8002F258 = 0;
        }

        if (gSchedRdpStatus) {
            D_8002F257 += 1;
        } else {
            D_8002F257 = 0;
        }
        if (D_8002F258 >= 51) {
            _uvScLogIntoRing();
            _uvScDlistRecover();
            return;
        }
        if ((D_8002F258 + 50) < D_8002F257) {
            D_8002F257 = 0;
            _uvScLogIntoRing();
            osSendMesg(&gSchedPtr->interruptQ, (OSMesg)RDP_DONE_MSG, OS_MESG_NOBLOCK);
            return;
        }
        D_8001F7C4 += 1;
        if (gSchedRspStatus == 'a') {
            return;
        }
        if (D_8002F250 != 0) {
            if (D_8002F250 == 2) {
                if (D_8002F26C == 0) {
                    osViSwapBuffer(D_8002EE08->framebuffer);
                }
                D_8002EE08 = NULL;
            }
            D_8002F250 -= 1;
            if (!D_8002F250) {
                uvSc_8022C34C();
                D_8002F256 ^= 1;
                D_8001F7C4 = 0;
            }
        }

        while (osRecvMesg(&gSchedPtr->cmdQ, (OSMesg*)&msg, OS_MESG_NOBLOCK) != -1) {
            if (msg == NULL) {
                break;
            }
            taskType = msg->list.t.type;
            if (taskType == M_GFXTASK) {
                D_8002EE00[D_8002F255] = msg;
                D_8002F255 ^= 1;
            } else if (taskType == M_AUDTASK) {
                D_8002EDF8 = msg;
            }
        }

        if (D_8002EDF8 != NULL) {
            if (gSchedRspStatus == 'g') {
                if (D_8002F253 != 0) {
                    _uvScDlistRecover();
                    return;
                }
                D_8002F253 = 1;
                uvSc_8022C3C0(1, 0x31);
                osSpTaskYield();
            } else {
                _uvScRunAud();
            }
        } else if (D_8002EE00[D_8002F256] != NULL) {
            _uvScRunGfx();
        }
        var_s0 = gSchedPtr->clientList;
        while (var_s0 != NULL) {
            osSendMesg(var_s0->msgQ, gSchedPtr, OS_MESG_NOBLOCK);
            var_s0 = var_s0->next;
        }
    }
}

void _uvScHandleRSP(void) {
    if (gSchedRspStatus == 0) {
        return;
    }

    D_8002F258 = 0;
    if (gSchedRspStatus == 'a') {
        gSchedRspStatus = 0;
        _uvScDoneAud();
        return;
    }

    gSchedRspStatus = 0;
    if (D_8002F253 != 0) {
        if (osSpTaskYielded(&D_8002EE00[D_8002F256]->list) != 0) {
            D_8002F254 = 1;
            uvSc_8022C3C0(1, 0x2D);
            if (gNmiAsserted != 0) {
                D_8002EDF8 = 0;
                D_8002F253 = 0;
                _uvScRunGfx();
                return;
            }

        } else {
            uvSc_8022C3C0(1, 0x2B);
        }

        D_8002F253 = 0;
        if (D_8002EDF8 != 0) {
            _uvScRunAud();
        }
    } else {
        uvSc_8022C3C0(1, 0x2B);
    }

    if ((gSchedRspStatus != 'g') && (gSchedRdpStatus == 0)) {
        _uvScDoneGfx();
    }
}

void _uvScHandleRDP(void) {
    gSchedRdpStatus = 0;
    D_8002F257 = 0;
    uvSc_8022C3C0(1, 0x30);
    if ((gSchedRspStatus != 'g') && (D_8002F254 == 0)) {
        _uvScDoneGfx();
    }
}

void _uvScHandleNMI(void) {
    void** cont;

    gNmiAsserted = 1;
    osViBlack(1);
    cont = uvModuleGetLoaded('CONT');
    if (cont != NULL) {
        ((void (*)(void))cont[0x68 / 4])();
    }
}

void uvSc_8022BEB8(s32 arg0) {
    D_8002F268 = arg0;
}

void _uvScLogCpuEvent(s32 arg0) {
}

void _uvScLogIntoRing(void) {
}

void uvSc_8022C34C(void) {
    gSchedRingIdx = gSchedRingIdx + 1;
    if (gSchedRingIdx >= 5) {
        gSchedRingIdx = 0;
    }
    D_8002EDD0[gSchedRingIdx] = uvClkGetSec(UV_CLKID_SCHED);
    D_8002EDB8[gSchedRingIdx] = 0;
    D_8002EDA0[gSchedRingIdx] = 0;
}

void uvSc_8022C3C0(u8 arg0, s32 arg1) {
    uvSchedEvent* var_v0;
    u32 idx;

    if (D_8002F268) {
        idx = gSchedRingIdx;
        if ((D_8002EDA0[idx] < 30) && (D_8002EDB8[idx] < 30)) {
            if (arg0 == 0) {
                var_v0 = D_8002DAE0[idx].events;
                var_v0 = &var_v0[D_8002EDA0[idx]++];
            } else {
                var_v0 = D_8002E440[idx].events;
                var_v0 = &var_v0[D_8002EDB8[idx]++];
            }
            var_v0->time = uvClkGetSec(UV_CLKID_SCHED);
            var_v0->type = arg1;
            var_v0->status = (gSchedRspStatus << 0x18) | (gSchedRdpStatus << 0x10) | (D_8002F253 << 1) | D_8002F254;
        }
    }
}

void uvSc_80004A78(s32 arg0) {
    D_8001F7C0 = arg0;
}

f64 uvDbg_80231C10(void) {
    s32 sp4;
    s32 sp0;

    sp4 = (gSchedRingIdx + 1) % 5;
    sp0 = (gSchedRingIdx + 2) % 5;
    return D_8002EDD0[sp0] - D_8002EDD0[sp4];
}

void _uvAssertMsg(const char* expr, const char* filename, int line) {
}

void uvSc_80004B2C(s32 arg0) {
    D_8002F26C = arg0;
}

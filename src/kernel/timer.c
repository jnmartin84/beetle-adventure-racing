// timer.c: forty profiling timers measured with clock UV_CLKID_TIMER; in mode 2 a running timer
// also masks interrupts.
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

OSIntMask D_8001F770 = 1; // interrupt mask saved by the first running timer in mode 2 (1 = none saved)
s32 D_8001F774 = 0;
s32 D_8001F778 = 0;
s32 D_8001F77C = 0;
s32 D_8001F780 = 0; // mode: 0 off, 1 timing, 2 timing with interrupts masked

uvTimer D_8002D1B0[40];
s32 D_8002D930; // nesting depth of running timers while interrupts are masked

s32 uvTimerAlloc(s32 tag) {
    s32 i;
    uvTimer* t;

    for (i = 0; i < 40; i++) {
        t = &D_8002D1B0[i];
        if (t->used == 0) {
            t->used = 1;
            t->tag = tag;
            return i;
        }
    }
    return -1;
}

void uvTimerFree(s32 id) {
    uvTimerReset(id);
}

void uvTimerStart(s32 id) {
    if (D_8001F780 != 0) {
        if (D_8002D1B0[id].paused == 0) {
            D_8002D1B0[id].used = 1;
            if (D_8001F780 == 2) {
                if (D_8001F770 == 1) {
                    D_8001F770 = osSetIntMask(OS_IM_NONE);
                    D_8002D930 = 0;
                } else {
                    D_8002D930++;
                }
            }
            D_8002D1B0[id].start = uvClkGetSec(UV_CLKID_TIMER);
        }
    }
}

void uvTimerStop(s32 id) {
    f64 now;
    f64 d;

    if (D_8001F780 != 0) {
        now = uvClkGetSec(UV_CLKID_TIMER);
        if (D_8002D930 > 0) {
            D_8002D930--;
        } else if (D_8001F770 != 1) {
            osSetIntMask(D_8001F770);
            D_8001F770 = 1;
        }
        if (D_8002D1B0[id].paused == 0) {
            if (D_8002D1B0[id].start == -1.0) {
                if (D_8002D1B0[id].tag != 0) {
                }
            } else {
                d = now - D_8002D1B0[id].start;
                D_8002D1B0[id].start = -1.0;
                D_8002D1B0[id].last = d;
                D_8002D1B0[id].count++;
                D_8002D1B0[id].total += d;
            }
        }
    }
}

void uvTimerAddCount(s32 id, s32 n) {
    D_8002D1B0[id].count += n;
}

void uvTimerReset(s32 id) {
    uvTimer* t = &D_8002D1B0[id];

    t->count = 0;
    t->paused = 0;
    t->used = 0;
    t->tag = 0;
    t->total = 0.0;
    t->last = 0.0;
    t->pausedAt = 0.0;
    t->start = -1.0;
}

void uvTimerGet(s32 id, ...) {
    uvTimer* t;
    u32 type;
    f64* out;
    va_list args;

    t = &D_8002D1B0[id];
    va_start(args, id);
    while (TRUE) {
        type = va_arg(args, s32);
        switch (type) {
        case 0:
            return;
        case 1:
            out = va_arg(args, f64*);
            if (t->count != 0) {
                *out = t->total / t->count;
            } else {
                *out = 0.0;
            }
            break;
        case 2:
            *va_arg(args, f64*) = t->total;
            break;
        case 3:
            *va_arg(args, f64*) = t->last;
            break;
        case 4:
            *va_arg(args, s32*) = t->count;
            break;
        default:
            return;
        }
    }
}

void uvTimerInit(void) {
    s32 i;

    if (D_8001F770 != 1) {
        osSetIntMask(D_8001F770);
        D_8001F770 = 1;
        D_8002D930 = 0;
    }
    for (i = 0; i < 40; i++) {
        uvTimerReset(i);
    }
    uvClkReset(UV_CLKID_TIMER);
}

void uvTimer_80001038(s32 arg0) {
}

void uvTimerPause(s32 id, s32 pause) {
    f64 now;
    uvTimer* t = &D_8002D1B0[id];

    if (t->start != -1.0) {
        if (pause && !t->paused) {
            t->pausedAt = uvClkGetSec(UV_CLKID_TIMER);
        }
        if (!pause && t->paused) {
            now = uvClkGetSec(UV_CLKID_TIMER);
            t->start = t->start + (now - t->pausedAt);
        }
    }
    t->paused = pause;
}

void uvTimer_80001104(void) {
}

void uvTimerPauseAll(s32 pause) {
    s32 i;

    for (i = 0; i < 40; i++) {
        uvTimerPause(i, pause);
    }
}

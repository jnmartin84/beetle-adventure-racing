// clocks.c: Pilotwings 64's kernel clocks (src/kernel/clocks.c of Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md). Beetle keeps two banks of clock states: ids 0-2 and ids 100-107.
#include "common.h"
#include "kernel.h"

u32 gClockTicks;
s32 gClockWraps;
uvClockState_t gClockState[3];
uvClockState_t gClockState100[8];

uvClockState_t* uvClkGetState(s32 clkId) {
    if (clkId >= 100) {
        return &gClockState100[clkId - 100];
    }
    if (clkId >= 3) {
        return NULL;
    }
    return &gClockState[clkId];
}

void uvClkInit(void) {
    gClockTicks = osGetCount();
    gClockWraps = 0;
}

void uvClkUpdate(void) {
    u32 count = osGetCount();
    if ((gClockTicks > 0xF0000000) && (count < 0x10000000)) {
        gClockWraps += 1;
    }
    gClockTicks = count;
}

f64 uvClkGetSec(s32 clkId) {
    uvClockState_t* clock;
    f64 secsFromWraps;
    f64 secsFromTicks;

    clock = uvClkGetState(clkId);
    if (clock == NULL) {
        return 0.0;
    }

    uvClkUpdate();
    secsFromWraps = gClockWraps - clock->wraps;
    secsFromWraps *= UV_CLK_WRAP_SECS;
    secsFromTicks = ((f64)gClockTicks - clock->ticks) / UV_CLK_TICK_FREQ;

    return secsFromWraps + secsFromTicks;
}

void uvClkReset(s32 clkId) {
    uvClockState_t* clock;

    uvClkUpdate();
    clock = uvClkGetState(clkId);
    if (clock != NULL) {
        clock->ticks = gClockTicks;
        clock->wraps = gClockWraps;
    }
}

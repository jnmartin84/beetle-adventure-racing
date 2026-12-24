// uvgrph_rom.o: engine graphs (grph): piecewise-linear curves of up to 20 points, evaluated,
// inverted over a range, and edited (point insertion and removal). func_grph_00080 is Pilotwings
// 64's func_80313F08 from src/app/code_9A960.c (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md) with the blend terms written the other way round.
//
#include "common.h"

#define GRAPH_MAX_POINTS 20

typedef struct {
    f32 x;
    f32 y;
} GraphPoint;

typedef struct {
    s32 count;
    GraphPoint pts[GRAPH_MAX_POINTS];
} Graph;

// interface table this module fills (COMM header size 0x1C)
typedef struct {
    void (*unk00)(void);
    f32 (*eval)(Graph*, f32);
    void (*unk08)(s32, Graph*);
    s32 (*insert)(Graph*, s32);
    s32 (*remove)(Graph*, s32);
    f32 (*invert)(Graph*, f32);
    f32 (*invertRange)(Graph*, f32, f32, f32);
} GrphInterface;

extern void uvFtSetCurrent(void* iface);

void func_grph_00078(void);
f32 func_grph_00080(Graph* g, f32 x);
void func_grph_00148(s32 arg0, Graph* g);
s32 func_grph_00194(Graph* g, s32 idx);
s32 func_grph_002AC(Graph* g, s32 idx);
f32 func_grph_0033C(Graph* g, f32 y);
f32 func_grph_00370(Graph* g, f32 y, f32 x0, f32 x1);

void func_grph_00000(GrphInterface* iface) {
    uvFtSetCurrent(iface);
    iface->invert = func_grph_0033C;
    iface->unk00 = func_grph_00078;
    iface->invertRange = func_grph_00370;
    iface->eval = func_grph_00080;
    iface->unk08 = func_grph_00148;
    iface->insert = func_grph_00194;
    iface->remove = func_grph_002AC;
}

void func_grph_00078(void) {
}

f32 func_grph_00080(Graph* g, f32 x) {
    GraphPoint* prev;
    GraphPoint* cur;
    f32 t;
    s32 i;

    if (x <= g->pts[0].x) {
        return g->pts[0].y;
    }
    if (g->pts[g->count - 1].x <= x) {
        return g->pts[g->count - 1].y;
    }
    for (i = 1; i < g->count - 1; i++) {
        if (x < g->pts[i].x) {
            break;
        }
    }
    prev = &g->pts[i - 1];
    cur = &g->pts[i];
    t = (x - prev->x) / (cur->x - prev->x);
    return (prev->y * (1.0f - t)) + (cur->y * t);
}

// clamps the point count; the loop over the points has an empty body
void func_grph_00148(s32 arg0, Graph* g) {
    s32 i;

    if (g->count < 0) {
        g->count = 0;
    } else if (g->count > GRAPH_MAX_POINTS) {
        g->count = GRAPH_MAX_POINTS;
    }
    for (i = 0; i < g->count; i++) {
    }
}

// inserts a point after idx (midway to the next one, or one step further at the end) and returns
// the new point's index
// Insert a point after idx. The empty `do {} while (0);` after the count increment ends the
// optimiser's block there, so the count loaded for the test no longer shares a block with `j`
// and `j` takes v0 as in the ROM; the new point's x is written before its y (the code
// generator's float temporaries then come out in the ROM's order).
s32 func_grph_00194(Graph* g, s32 idx) {
    f32 dx;
    s32 i;
    s32 j;

    if (idx < 0) {
        return idx;
    }
    if (g->count >= GRAPH_MAX_POINTS) {
        return idx;
    }
    g->count++;
    do {} while (0);
    j = idx + 1;
    for (i = g->count - 1; i > j; i--) {
        g->pts[i].x = g->pts[i - 1].x;
        g->pts[i].y = g->pts[i - 1].y;
    }
    if (j == g->count - 1) {
        dx = g->pts[idx].x - g->pts[idx - 1].x;
        g->pts[j].x = g->pts[j - 1].x + dx;
        g->pts[j].y = g->pts[j - 1].y;
    } else {
        g->pts[j].x = (g->pts[idx].x + g->pts[idx + 2].x) * 0.5f;
        g->pts[j].y = (g->pts[idx].y + g->pts[idx + 2].y) * 0.5f;
    }
    idx++;
    if (idx > g->count - 1) {
        idx = g->count - 1;
    }
    return idx;
}

// removes point idx (a graph keeps at least two points) and returns the previous index
s32 func_grph_002AC(Graph* g, s32 idx) {
    s32 i;

    if (g->count < 3) {
        return idx;
    }
    if (idx < 0 || idx > g->count - 1) {
        return idx;
    }
    for (i = idx; i < g->count - 1; i++) {
        g->pts[i].x = g->pts[i + 1].x;
        g->pts[i].y = g->pts[i + 1].y;
    }
    g->count--;
    idx--;
    if (idx < 0) {
        idx = 0;
    }
    return idx;
}

f32 func_grph_0033C(Graph* g, f32 y) {
    return func_grph_00370(g, y, 0.0f, 0.0f);
}

// inverse lookup: the x at which the curve reaches y, searched between the points inside
// (x0, x1) (all points when x0 == x1)
// last can be read uninitialised, so it lives in a stack home; IDO gives named locals frame
// slots top-down in declaration order up to the last one that needs a home, and the ROM's slot
// (0x14 in a 0x30 frame) makes last the seventh local declared
f32 func_grph_00370(Graph* g, f32 y, f32 x0, f32 x1) {
    s32 i;
    s32 imin;
    s32 imax;
    f32 min;
    f32 max;
    s32 first;
    s32 last;
    GraphPoint* prev;
    GraphPoint* cur;
    f32 t;

    if (x0 == x1) {
        first = 0;
        last = g->count - 1;
    } else {
        first = -1;
        for (i = 0; i < g->count; i++) {
            if (first == -1 && x0 < g->pts[i].x) {
                first = i;
            }
            if (g->pts[i].x < x1) {
                last = i;
            }
        }
    }
    if (first == -1 || last - first < 0) {
        return 0.0f;
    }
    min = max = g->pts[first].y;
    imin = imax = first;
    for (i = first + 1; i <= last; i++) {
        if (g->pts[i].y < min) {
            min = g->pts[i].y;
            imin = i;
        }
        if (max < g->pts[i].y) {
            max = g->pts[i].y;
            imax = i;
        }
    }
    if (max <= y) {
        return g->pts[imax].x;
    }
    if (y <= min) {
        return g->pts[imin].x;
    }
    if (imin < imax) {
        for (i = first + 1; i <= last - 1; i++) {
            if (y < g->pts[i].y) {
                break;
            }
        }
        prev = &g->pts[i - 1];
        cur = &g->pts[i];
    } else {
        for (i = first + 1; i <= last - 1; i++) {
            if (g->pts[i].y < y) {
                break;
            }
        }
        prev = &g->pts[i];
        cur = &g->pts[i - 1];
    }
    t = (y - prev->y) / (cur->y - prev->y);
    return (prev->x * (1.0f - t)) + (cur->x * t);
}

// module descriptor: 8 bytes; IDO pads .data to 16
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GrphInterface*);
} D_grph_D00000 = { 0x1C, 0, func_grph_00000 };

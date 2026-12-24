// dledit.o: display-list editing helpers: find a command, patch a texture image address, encode
// and decode colour-combiner and colour commands, combiner input names (dled)
#include "common.h"
#include "kernel.h"

typedef struct {
    void (*unload)(void);
    Gfx *(*findCmd)(Gfx *dl, s32 cmd);
    void (*setTexture)(Gfx *dl, u32 addr);
    char *(*inputName)(s32 arg0, s32 alpha, s32 cycle, s32 slot);
    void (*setColor)(Gfx *dl, f32 *color, s32 cmd);
    void (*setCombine)(s32 *mode, Gfx *dl);
    void (*getColor)(Gfx *dl, f32 *color);
    void (*getCombine)(s32 *mode, Gfx *dl);
    Gfx *(*findWord)(Gfx *dl, u32 w0);
} DleditInterface;

static s32 D_dled_B00000;

char *D_dled_D00000[22] = {
    "COMBINED", "TEXEL0", "TEXEL1", "PRIMITIVE", "SHADE", "ENVIRON", "KEYCENTER", "KEYSCALE",
    "ACOMBINED", "ATEXEL0", "ATEXEL1", "APRIMITIVE", "ASHADE", "AENVIRON", "LODFRACT", "PRIMLOD",
    "NOISE", "K4", "K5", "1", "0", "UNDEFINED",
};

s32 D_dled_D00058[3][9] = {
    { 0, 1, 2, 3, 4, 5, 19, 16, 20 },
    { 0, 1, 2, 3, 4, 5, 6, 17, 20 },
    { 0, 1, 2, 3, 4, 5, 7, 8, 9 },
};

s32 D_dled_D000C4[17] = {
    0, 1, 2, 3, 4, 5, 19, 20, 21, 10, 11, 12, 13, 14, 15, 18, 20,
};

s32 D_dled_D00108[4][8] = {
    { 8, 9, 10, 11, 12, 13, 19, 20 },
    { 8, 9, 10, 11, 12, 13, 19, 20 },
    { 14, 9, 10, 11, 12, 13, 15, 20 },
    { 8, 9, 10, 11, 12, 13, 19, 20 },
};

void func_dled_00090(void);
Gfx *func_dled_00098(Gfx *dl, s32 cmd);
void func_dled_000C8(Gfx *dl, u32 addr);
char *func_dled_00100(s32 arg0, s32 alpha, s32 cycle, s32 slot);
void func_dled_00174(Gfx *dl, f32 *color, s32 cmd);
void func_dled_001F8(s32 *mode, Gfx *dl);
void func_dled_0030C(Gfx *dl, f32 *color);
void func_dled_003D4(s32 *mode, Gfx *dl);
Gfx *func_dled_004FC(Gfx *dl, u32 w0);

void func_dled_00000(DleditInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_dled_00090;
    iface->findCmd = func_dled_00098;
    iface->setTexture = func_dled_000C8;
    iface->inputName = func_dled_00100;
    iface->setColor = func_dled_00174;
    iface->setCombine = func_dled_001F8;
    iface->getColor = func_dled_0030C;
    iface->getCombine = func_dled_003D4;
    iface->findWord = func_dled_004FC;
}

void func_dled_00090(void) {
}

// the end test compares the command byte, sign-extended, with 0xDF, so it never ends the search
Gfx *func_dled_00098(Gfx *dl, s32 cmd) {
    s32 c;

    while (TRUE) {
        c = dl->texture.cmd;
        if (c == cmd) {
            return dl;
        }
        dl++;
        if ((s8)c == G_ENDDL) {
            return NULL;
        }
    }
}

void func_dled_000C8(Gfx *dl, u32 addr) {
    Gfx *g;

    g = func_dled_00098(dl, G_SETTIMG);
    if (g != NULL) {
        g->words.w1 = (u32)OS_PHYSICAL_TO_K0(addr);
    }
}

char *func_dled_00100(s32 arg0, s32 alpha, s32 cycle, s32 slot) {
    s32 idx;

    if (slot >= 9) {
        idx = D_dled_D000C4[slot];
    } else if (alpha != 0) {
        idx = D_dled_D00108[cycle][slot];
    } else {
        idx = D_dled_D00058[cycle][slot];
    }
    return D_dled_D00000[idx];
}

void func_dled_00174(Gfx *dl, f32 *color, s32 cmd) {
    if (dl != NULL) {
        DPRGBColor(dl, cmd, (s32)(255.0f * color[0]), (s32)(255.0f * color[1]), (s32)(255.0f * color[2]),
                   (s32)(color[3] * 255.0f));
    }
}

void func_dled_001F8(s32 *mode, Gfx *dl) {
    if (dl != NULL) {
        dl->words.w0 = _SHIFTL(G_SETCOMBINE, 24, 8) |
                       _SHIFTL(GCCc0w0(mode[0], mode[2], mode[4], mode[6]) | GCCc1w0(mode[8], mode[10]), 0, 24);
        dl->words.w1 = (unsigned int)(GCCc0w1(mode[1], mode[3], mode[5], mode[7]) |
                                      GCCc1w1(mode[9], mode[12], mode[14], mode[11], mode[13], mode[15]));
    }
}

void func_dled_0030C(Gfx *dl, f32 *color) {
    u32 w1;

    if (dl != NULL) {
        w1 = dl->words.w1;
        color[0] = ((w1 >> 24) & 0xFF) / 255.0f;
        color[1] = ((w1 >> 16) & 0xFF) / 255.0f;
        color[2] = ((w1 >> 8) & 0xFF) / 255.0f;
        color[3] = (w1 & 0xFF) / 255.0f;
    }
}

void func_dled_003D4(s32 *mode, Gfx *dl) {
    u32 w0;
    u32 w1;
    s32 i;

    if (dl != NULL) {
        w0 = dl->words.w0;
        w1 = dl->words.w1;
        mode[0] = (w0 >> 20) & 0xF;
        mode[1] = (w1 >> 28) & 0xF;
        mode[2] = (w0 >> 15) & 0x1F;
        mode[3] = (w1 >> 15) & 7;
        mode[4] = (w0 >> 12) & 7;
        mode[5] = (w1 >> 12) & 7;
        mode[6] = (w0 >> 9) & 7;
        mode[7] = (w1 >> 9) & 7;
        mode[8] = (w0 >> 5) & 0xF;
        mode[9] = (w1 >> 24) & 0xF;
        mode[10] = w0 & 0x1F;
        mode[11] = (w1 >> 6) & 7;
        mode[12] = (w1 >> 21) & 7;
        mode[13] = (w1 >> 3) & 7;
        mode[14] = (w1 >> 18) & 7;
        mode[15] = w1 & 7;
    }
    for (i = 0; i < 2; i++) {
        if (mode[i * 8 + 0] >= 9) {
            mode[i * 8 + 0] = 8;
        }
        if (mode[i * 8 + 1] >= 9) {
            mode[i * 8 + 1] = 8;
        }
        if (mode[i * 8 + 2] >= 17) {
            mode[i * 8 + 2] = 16;
        }
    }
}

Gfx *func_dled_004FC(Gfx *dl, u32 w0) {
    u32 w;
    s32 c;

    while (TRUE) {
        c = dl->texture.cmd;
        w = dl->words.w0;
        if (w == w0) {
            return dl;
        }
        dl++;
        if ((s8)c == G_ENDDL) {
            return NULL;
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(DleditInterface *);
} D_dled_D00188 = { 0x24, 0, func_dled_00000 };

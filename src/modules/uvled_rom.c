// uvled_rom.o: engine LED text module (ULED): seven- and fourteen-segment debug text drawn with
// display lists. Unchanged in substance from Pilotwings 64's src/kernel/debug.c LED functions
// (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md), with the matrix and display-list calls going
// through the FMTX and GMGR interface tables. The Pilotwings 64 name of each address-named
// function is given in a comment above it.
#include "common.h"
#include "macros.h"

// Beetle's matrices are plain arrays (see uvmodel_rom.c)
typedef f32 Mtx4F[4][4];

// interface table of the float matrix module (tag FMTX)
typedef struct {
    u8 pad0[0x1C];
    void (*setIdentity)(Mtx4F m);
    u8 pad20[0x58 - 0x20];
    void (*setOrtho)(Mtx4F m, f32 left, f32 right, f32 bottom, f32 top);
    u8 pad5C[0x68 - 0x5C];
    void (*viewLoad)(Mtx4F m, s32 arg1);
    u8 pad6C[0x74 - 0x6C];
    void (*projPush)(Mtx4F m);
} FmtxInterface;

// interface table of the graphics manager module (tag GMGR)
typedef struct {
    u8 pad0[0xC];
    void (*displayList)(Gfx* dl);
    u8 pad10[0x84 - 0x10];
    s32 (*getHeight)(void);
    s32 (*getWidth)(void);
} GfxManagerInterface;

// interface table the loader allocates in front of this module (COMM header size 0x24)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(char*);
    void (*unk08)(s32);
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*setPos)(s16, s16);
    void (*setScale)(f32, f32);
    void (*setColor)(u8, u8, u8, u8);
    void (*printf)(char*, ...);
} LedInterface;

extern void func_800019A8(void* iface);
extern void* func_80003520(s32 tag);
extern void func_80003760(s32 tag);

static s16 D_ULED_B00000; // Pilotwings 64 D_802C8020
static s16 D_ULED_B00002;
static f32 D_ULED_B00004;
static f32 D_ULED_B00008;
static s16 D_ULED_B0000C;
static s16 D_ULED_B0000E;
static s32 D_ULED_B00010; // Pilotwings 64 D_802C8030
static FmtxInterface* D_ULED_B00014;
static GfxManagerInterface* D_ULED_B00018;

// 50 chars supported ['*'-'Z'], u16 per char
static u16 D_ULED_D00000[] = {
    0x0FC0, 0x0840, 0x0000, 0x0040, 0x2000, 0x0500, 0x003F, 0x0006, 0x006D, 0x004F, 0x0056, 0x005B, 0x007B, 0x000E, 0x007F, 0x005F, 0x3000,
    0x0000, 0x0600, 0x0041, 0x0180, 0x0000, 0x0000, 0x007E, 0x047B, 0x0039, 0x01B0, 0x0079, 0x0078, 0x0239, 0x0076, 0x0809, 0x0027, 0x0E00,
    0x0031, 0x04B6, 0x02B6, 0x003F, 0x007C, 0x023F, 0x027C, 0x005B, 0x0808, 0x0037, 0x0286, 0x0336, 0x0780, 0x0580, 0x0509, 0x0000,
};

static u8 D_ULED_D00064[] = {
    0x3F, 0x06, 0x6D, 0x4F, 0x56, 0x5B, 0x7B, 0x0E, 0x7F, 0x5F, 0x7E, 0x73, 0x39, 0x67, 0x79, 0x78, 0x00, 0x00, 0x00, 0x00,
};

static Vtx_t D_ULED_D00078[] = {
    {   { 2, 2, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 8, 2, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 8, 6, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 8, 8, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 8, 12, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 2, 12, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 2, 8, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 2, 6, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 10, 7, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 0, 7, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 0, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 10, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    { { 10, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 0, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
};

static Vtx_t D_ULED_D00158[] = {
    {  { 0, 13, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 0, 1, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 1, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 9, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 10, 1, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    { { 10, 13, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 9, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 1, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 4, 7, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 5, 6, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 6, 7, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 5, 8, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 4, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {   { 6, 0, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 4, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
};

static Vtx_t D_ULED_D00248[] = {
    { { 6, 14, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
};

static Vtx_t D_ULED_D00258[] = {
    { { 4, 12, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    { { 6, 12, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    { { 6, 10, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    { { 4, 10, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 4, 2, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 6, 2, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 4, 4, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
    {  { 6, 4, 0 }, 0, { 0, 0 }, { 0x00, 0xFF, 0x00, 0xFF } },
};

static Gfx D_ULED_D002D8[] = {
    gsSPVertex(D_ULED_D00078, ARRAY_COUNT(D_ULED_D00078), 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D002E8[] = {
    gsSPVertex(D_ULED_D00158, ARRAY_COUNT(D_ULED_D00158), 0),
    gsSPVertex(D_ULED_D00248, ARRAY_COUNT(D_ULED_D00248), 15),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00300[] = {
    gsSPVertex(D_ULED_D00258, ARRAY_COUNT(D_ULED_D00258), 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00310[] = {
    gsSP1Triangle(10, 11, 1, 0),
    gsSP1Triangle(10, 1, 0, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00328[] = {
    gsSP1Triangle(11, 8, 2, 0),
    gsSP1Triangle(11, 2, 1, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00340[] = {
    gsSP1Triangle(8, 12, 4, 0),
    gsSP1Triangle(8, 4, 3, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00358[] = {
    gsSP1Triangle(12, 13, 5, 0),
    gsSP1Triangle(12, 5, 4, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00370[] = {
    gsSP1Triangle(13, 9, 6, 0),
    gsSP1Triangle(13, 6, 5, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00388[] = {
    gsSP1Triangle(9, 10, 0, 0),
    gsSP1Triangle(9, 0, 7, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D003A0[] = {
    gsSP1Triangle(6, 9, 7, 0), gsSP1Triangle(2, 6, 7, 0), gsSP1Triangle(2, 3, 6, 0), gsSP1Triangle(2, 8, 3, 0), gsSPEndDisplayList(),
};

static Gfx D_ULED_D003C8[] = {
    gsSP1Triangle(0, 9, 11, 0),
    gsSP1Triangle(0, 11, 7, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D003E0[] = {
    gsSP1Triangle(2, 9, 11, 0),
    gsSP1Triangle(2, 11, 1, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D003F8[] = {
    gsSP1Triangle(4, 11, 9, 0),
    gsSP1Triangle(4, 9, 3, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00410[] = {
    gsSP1Triangle(6, 11, 9, 0),
    gsSP1Triangle(6, 9, 5, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00428[] = {
    gsSP1Triangle(12, 13, 15, 0),
    gsSP1Triangle(12, 15, 14, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00440[] = {
    gsSP1Triangle(0, 2, 1, 0),
    gsSP1Triangle(0, 3, 2, 0),
    gsSPEndDisplayList(),
};

static Gfx D_ULED_D00458[] = {
    gsSP1Triangle(4, 5, 7, 0),
    gsSP1Triangle(4, 7, 6, 0),
    gsSPEndDisplayList(),
};

static Gfx* D_ULED_D00470[] = {
    D_ULED_D00310, D_ULED_D00328, D_ULED_D00340, D_ULED_D00358, D_ULED_D00370, D_ULED_D00388, D_ULED_D003A0,
    D_ULED_D003C8, D_ULED_D003E0, D_ULED_D003F8, D_ULED_D00410, D_ULED_D00428, D_ULED_D00440, D_ULED_D00458,
};

void func_ULED_00118(void);
void func_ULED_00148(char* str);
void func_ULED_002E0(s32 arg0);
void func_ULED_00300(s32 arg0);
void func_ULED_00320(s32 arg0);
void func_ULED_00340(s16 arg0, s16 arg1);
void func_ULED_0035C(f32 arg0, f32 arg1);
void func_ULED_00410(u8 r, u8 g, u8 b, u8 a);
void func_ULED_004C8(s32 arg0, u16 arg1);
void func_ULED_007A4(f32 arg0);
void func_ULED_00B2C(u16 arg0);
void func_ULED_00C04(char ch);
void func_ULED_00DFC(char* fmt, s32 arg1, ...);

void func_ULED_00000(LedInterface* iface) {
    func_800019A8(iface);
    iface->unk00 = func_ULED_00118;
    iface->unk04 = func_ULED_00148;
    iface->unk08 = func_ULED_002E0;
    iface->unk0C = func_ULED_00300;
    iface->unk10 = func_ULED_00320;
    iface->setPos = func_ULED_00340;
    iface->setScale = func_ULED_0035C;
    iface->setColor = func_ULED_00410;
    iface->printf = func_ULED_00DFC;
    // IDO's assembler breaks scheduling ties by source line: the FMTX lookup carries the line of
    // the first table store (the recipe of uvcolor_rom.c and uvfmtx_rom.c)
#line 240
    D_ULED_B00014 = func_80003520('FMTX');
#line 254
    D_ULED_B00018 = func_80003520('GMGR');
    D_ULED_B00004 = 0.0f;
    D_ULED_B00008 = 0.0f;
    D_ULED_B0000C = 12;
    D_ULED_B0000E = 16;
    D_ULED_B00000 = 0;
    D_ULED_B00002 = D_ULED_B00018->getHeight() - D_ULED_B0000E;
    D_ULED_B00010 = 0;
}

void func_ULED_00118(void) {
    func_80003760('FMTX');
    func_80003760('GMGR');
}

void func_ULED_00148(char* str) {
    Mtx4F sp88;
    Mtx4F sp48;
    u16 i;
    char ch;

    D_ULED_B00010 = 0;
    D_ULED_B00014->setOrtho(sp88, 0.0f, D_ULED_B00018->getWidth(), 0.0f, D_ULED_B00018->getHeight());
    D_ULED_B00014->projPush(sp88);
    D_ULED_B00014->setIdentity(sp48);
    sp48[0][0] = D_ULED_B00004;
    sp48[1][1] = D_ULED_B00008;
    sp48[3][0] = D_ULED_B00000;
    sp48[3][1] = D_ULED_B00002;
    i = 0;
    while ((ch = str[i]) != 0) {
        D_ULED_B00014->viewLoad(sp48, 2);
        func_ULED_00C04(ch);
        sp48[3][0] += D_ULED_B0000C;
        i++;
    }
}

void func_ULED_002E0(s32 arg0) {
    func_ULED_004C8(arg0, 10);
}

void func_ULED_00300(s32 arg0) {
    func_ULED_004C8(arg0, 2);
}

void func_ULED_00320(s32 arg0) {
    func_ULED_004C8(arg0, 16);
}

// Pilotwings 64 uvDbg_80233878
void func_ULED_00340(s16 arg0, s16 arg1) {
    D_ULED_B00000 = arg0;
    D_ULED_B00002 = arg1;
}

// Pilotwings 64 uvDbg_802338A8. The multipliers are integers: 10.0 in both places makes IDO keep
// the constant in a register (MEASURED: 44 differing words).
void func_ULED_0035C(f32 arg0, f32 arg1) {
    D_ULED_B00004 = (f32)(arg0 / 10.0);
    D_ULED_B00008 = (f32)(arg1 / 14.0);
    D_ULED_B0000C = (s16)((D_ULED_B00004 + 0.25) * 10);
    D_ULED_B0000E = (s16)((D_ULED_B00008 + 0.25) * 14);
}

// Pilotwings 64 uvDbg_802339B0
void func_ULED_00410(u8 r, u8 g, u8 b, u8 a) {
    s32 idx;
    for (idx = 0; idx < 0x26; idx++) {
        D_ULED_D00078[idx].cn[0] = r;
        D_ULED_D00078[idx].cn[1] = g;
        D_ULED_D00078[idx].cn[2] = b;
        D_ULED_D00078[idx].cn[3] = a;
    }
}

// Pilotwings 64 uvDbg_80233A40
void func_ULED_004C8(s32 arg0, u16 arg1) {
    Mtx4F sp70;
    Mtx4F sp30;
    s32 sp2C;
    u16 sp2A;
    u16 sp28;
    u16 sp26;

    D_ULED_B00010 = 0;
    D_ULED_B00014->setOrtho(sp70, 0.0f, D_ULED_B00018->getWidth(), 0.0f, D_ULED_B00018->getHeight());
    D_ULED_B00014->projPush(sp70);
    D_ULED_B00014->setIdentity(sp30);
    sp30[0][0] = D_ULED_B00004;
    sp30[1][1] = D_ULED_B00008;
    if (arg0 < 0) {
        sp26 = 1;
        arg0 = -arg0;
    } else {
        sp26 = 0;
    }
    sp28 = 0;
    sp2C = 1;
    if (arg0 != 0) {
        while (arg0 >= sp2C) {
            sp2C *= arg1;
            sp28 += 1;
        }
    } else {
        sp28 = 1;
    }
    sp30[3][0] = (f32)(D_ULED_B00000 + ((sp28 + sp26) * D_ULED_B0000C));
    sp30[3][1] = (f32)D_ULED_B00002;

    for (sp2C = 0; sp2C < sp28; sp2C++) {
        sp2A = (u16)(arg0 % arg1);
        D_ULED_B00014->viewLoad(sp30, 2);
        func_ULED_00B2C(sp2A);
        sp30[3][0] -= (f32)D_ULED_B0000C;
        arg0 = (s32)(arg0 - sp2A) / arg1;
    }
    // "if (sp26 != 0)" gives the flag a register and moves the frame (MEASURED)
    if (sp26) {
        D_ULED_B00014->viewLoad(sp30, 2);
        D_ULED_B00018->displayList(D_ULED_D003A0);
    }
    D_ULED_B00000 += D_ULED_B0000C * sp28;
}

void func_ULED_007A4(f32 arg0) {
    Mtx4F spC0;
    Mtx4F sp80;
    s32 sp7C;
    u16 sp7A;
    u16 sp78;
    s32 whole;
    u16 sp72;
    f32 frac;

    D_ULED_B00010 = 0;
    D_ULED_B00014->setOrtho(spC0, 0.0f, D_ULED_B00018->getWidth(), 0.0f, D_ULED_B00018->getHeight());
    D_ULED_B00014->projPush(spC0);
    D_ULED_B00014->setIdentity(sp80);
    sp80[0][0] = D_ULED_B00004;
    sp80[1][1] = D_ULED_B00008;
    if (arg0 < 0.0f) {
        sp72 = 1;
        arg0 = -arg0;
    } else {
        sp72 = 0;
    }
    whole = arg0;
    sp78 = 0;
    sp7C = 1;
    if (whole != 0) {
        while (whole >= sp7C) {
            sp7C *= 10;
            sp78 += 1;
        }
    } else {
        sp78 = 1;
    }
    sp80[3][0] = (f32)(D_ULED_B00000 + ((sp78 + sp72 + 2) * D_ULED_B0000C));
    sp80[3][1] = (f32)D_ULED_B00002;
    frac = arg0 - whole;
    for (sp7C = 0; sp7C < 2; sp7C++) {
        frac *= 10.0f;
        sp7A = (s32)frac;
        frac -= sp7A;
        D_ULED_B00014->viewLoad(sp80, 2);
        func_ULED_00B2C(sp7A);
        sp80[3][0] -= (f32)D_ULED_B0000C;
    }
    for (sp7C = 0; sp7C < sp78; sp7C++) {
        sp7A = (u16)(whole % 10);
        D_ULED_B00014->viewLoad(sp80, 2);
        func_ULED_00B2C(sp7A);
        sp80[3][0] -= (f32)D_ULED_B0000C;
        whole = (s32)(whole - sp7A) / 10;
    }
    if (sp72) {
        D_ULED_B00014->viewLoad(sp80, 2);
        D_ULED_B00018->displayList(D_ULED_D003A0);
    }
    D_ULED_B00000 += D_ULED_B0000C * sp78;
}

// Pilotwings 64 uvDbg_80233D04
void func_ULED_00B2C(u16 arg0) {
    u8 sp1F;
    u8 idx;

    sp1F = D_ULED_D00064[arg0];
    if (D_ULED_B00010 != 1) {
        D_ULED_B00018->displayList(D_ULED_D002D8);
    }

    for (idx = 0; idx < 7; idx++) {
        if ((1 << idx) & sp1F) {
            D_ULED_B00018->displayList(D_ULED_D00470[idx]);
        }
    }
}

// Pilotwings 64 uvDbg_80233DB8
void func_ULED_00C04(char ch) {
    u16 sp1E;
    u16 idx;

    if (ch >= 'a') {
        ch -= 0x20;
    }
    if ((ch >= '*') && (ch <= 'Z')) {
        ch -= '*';
    } else {
        return;
    }
    sp1E = D_ULED_D00000[(int)ch];

    if (D_ULED_B00010 != 1) {
        D_ULED_B00018->displayList(D_ULED_D002D8);
    }
    for (idx = 0; idx < 7; idx++) {
        if ((1 << idx) & sp1E) {
            D_ULED_B00018->displayList(D_ULED_D00470[idx]);
        }
    }

    if (D_ULED_B00010 != 2) {
        D_ULED_B00018->displayList(D_ULED_D002E8);
    }
    for (idx = 7; idx < 12; idx++) {
        if ((1 << idx) & sp1E) {
            D_ULED_B00018->displayList(D_ULED_D00470[idx]);
        }
    }

    if (D_ULED_B00010 != 3) {
        D_ULED_B00018->displayList(D_ULED_D00300);
    }
    for (idx = 12; idx < 14; idx++) {
        if ((1 << idx) & sp1E) {
            D_ULED_B00018->displayList(D_ULED_D00470[idx]);
        }
    }
}

// Pilotwings 64 uvDbg_80233FC8
void func_ULED_00DFC(char* fmt, s32 arg1, ...) {
    s32* spB4;
    s32 idx;
    s32 base;
    char ch;
    Mtx4F sp68;
    Mtx4F sp28;
    u8* sp24;
    s32 sp20;

    D_ULED_B00010 = 0;
    D_ULED_B00014->setOrtho(sp68, 0.0f, D_ULED_B00018->getWidth(), 0.0f, D_ULED_B00018->getHeight());
    D_ULED_B00014->projPush(sp68);
    D_ULED_B00014->setIdentity(sp28);
    sp28[0][0] = D_ULED_B00004;
    sp28[1][1] = D_ULED_B00008;
    sp28[3][0] = (f32)D_ULED_B00000;
    sp28[3][1] = (f32)D_ULED_B00002;
    spB4 = &arg1;
    idx = 0;
    ch = fmt[idx];
    while (ch != 0) {
        D_ULED_B00014->viewLoad(sp28, 2);
        if (ch == '%') {
            idx++;
            ch = fmt[idx];
            base = 0;
            if (ch == 'x') {
                base = 16;
            } else if (ch == 'd') {
                base = 10;
            } else if (ch == 'b') {
                base = 2;
            } else if (ch == 'f') {
            } else if (ch == 's') {
                sp24 = (u8*)*spB4;
                sp20 = 0;
                sp28[0][0] = D_ULED_B00004;
                sp28[1][1] = D_ULED_B00008;
                while (sp24[sp20] != 0) {
                    D_ULED_B00014->viewLoad(sp28, 2);
                    sp28[3][0] += (f32)D_ULED_B0000C;
                    func_ULED_00C04(sp24[sp20]);
                    sp20 += 1;
                }
                sp28[3][0] -= (f32)D_ULED_B0000C;
            }
            if (base != 0) {
                D_ULED_B00000 = (s16)(sp28[3][0] - (f32)D_ULED_B0000C);
                D_ULED_B00002 = (s16)sp28[3][1];
                func_ULED_004C8(*spB4, base);
                sp28[3][0] = (f32)D_ULED_B00000;
                sp28[3][1] = (f32)D_ULED_B00002;
            }
            spB4 += 1;
        } else if (ch == '\n') {
            sp28[3][0] = (f32)-D_ULED_B0000C;
            sp28[3][1] -= (f32)D_ULED_B0000E;
            D_ULED_B00002 += D_ULED_B0000E;
        } else {
            func_ULED_00C04(ch);
        }
        idx += 1;
        ch = fmt[idx];
        sp28[3][0] += (f32)D_ULED_B0000C;
    }
    D_ULED_B00000 = (s16)sp28[3][0];
    D_ULED_B00002 = (s16)sp28[3][1];
}

// module descriptor: 8 bytes (it ends the 0x4B0-byte .data section)
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(LedInterface*);
} D_ULED_D004A8 = { 0x24, 0, func_ULED_00000 };

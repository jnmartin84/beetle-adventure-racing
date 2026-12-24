// cbars.o: colour bars test screen (cbar)
#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
    void (*draw)(void);
} CbarsInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x58 / 4];
    void (*unk58)(s32, s32, s32, s32);
    void *unk5C[(0x84 - 0x5C) / 4];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*color)(f32 r, f32 g, f32 b, f32 a);
    void (*rect)(s32 x0, s32 y0, s32 x1, s32 y1);
} GeomInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void (*unk00)(void);
    void *unk04;
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(s32);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*unk1C)(void *);
} GguiInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, s32);
} ScrnInterface;

extern void func_800019A8(void *iface);

extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern ScrnInterface *D_80025C88; // scrn.o

static u8 D_cbar_B00000[0x10];

void func_cbar_000E4(void);
void func_cbar_000EC(void);
void func_cbar_000F4(void);
void func_cbar_00114(void);

void func_cbar_00000(CbarsInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_cbar_000E4;
    iface->f1 = func_cbar_000EC;
    iface->draw = func_cbar_000F4;
    D_80025C08->unk58(0, D_80025C08->unk88(), 0, D_80025C08->unk84());
    D_80025C74->unk10(0);
    D_80025C74->unk1C(D_80025C74->unk04);
    D_80025C88->unk04(0, 0);
}

void func_cbar_000E4(void) {
}

void func_cbar_000EC(void) {
}

void func_cbar_000F4(void) {
    func_cbar_00114();
}

// the SMPTE-style pattern (y up): seven bars over the upper 70%, a strip of reverse bars, a grey ramp
void func_cbar_00114(void) {
    s32 i;
    f32 r;
    f32 g;
    f32 b;
    f32 x;
    f32 y0;
    f32 y1;

    D_80025C08->unk58(0x16, 0x129, 0x10, 0xDF);

    x = 22.0f;
    y0 = 223.0f - 207.0f * 0.7f;
    y1 = 223.0f;
    for (i = 0; i < 7; i++) {
        switch (i) {
            case 0:
                r = 1.0f;
                g = 1.0f;
                b = 1.0f;
                break;
            case 1:
                r = 1.0f;
                g = 1.0f;
                b = 0.0f;
                break;
            case 2:
                r = 0.0f;
                g = 1.0f;
                b = 1.0f;
                break;
            case 3:
                r = 0.0f;
                g = 1.0f;
                b = 0.0f;
                break;
            case 4:
                r = 1.0f;
                g = 0.0f;
                b = 1.0f;
                break;
            case 5:
                r = 1.0f;
                g = 0.0f;
                b = 0.0f;
                break;
            case 6:
                r = 0.0f;
                g = 0.0f;
                b = 1.0f;
                break;
        }
        D_80025C34->color(r, g, b, 1.0f);
        D_80025C34->rect((s16)x, (s16)y0, (s16)x + 276.0f / 7, (s16)y1);
        x += 276.0f / 7;
    }

    x = 22.0f;
    y1 = y0;
    y0 = 67.0f;
    for (i = 0; i < 7; i++) {
        switch (i) {
            case 0:
                r = 0.0f;
                g = 0.0f;
                b = 1.0f;
                break;
            case 1:
                r = 0.0f;
                g = 0.0f;
                b = 0.0f;
                break;
            case 2:
                r = 1.0f;
                g = 0.0f;
                b = 1.0f;
                break;
            case 3:
                r = 0.0f;
                g = 0.0f;
                b = 0.0f;
                break;
            case 4:
                r = 0.0f;
                g = 1.0f;
                b = 1.0f;
                break;
            case 5:
                r = 0.0f;
                g = 0.0f;
                b = 0.0f;
                break;
            case 6:
                r = 1.0f;
                g = 1.0f;
                b = 1.0f;
                break;
        }
        D_80025C34->color(r, g, b, 1.0f);
        D_80025C34->rect((s16)x, (s16)y0, (s16)x + 276.0f / 7, (s16)y1);
        x += 276.0f / 7;
    }

    y1 = y0;
    x = 22.0f;
    y0 = 16.0f;
    for (i = 0; i < 28; i++) {
        r = i / 27.0f;
        D_80025C34->color(r, r, r, 1.0f);
        D_80025C34->rect((s16)x, (s16)y0, (s16)x + 276.0f / 28, (s16)y1);
        x += 276.0f / 28;
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(CbarsInterface *);
    s32 unk8;
} D_cbar_D00000 = { 0xC, 0, func_cbar_00000, 0 };

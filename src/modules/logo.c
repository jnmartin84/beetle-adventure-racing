// logo.o: fading logo screen (logo)
#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
    void (*draw)(void);
} LogoInterface;

// interface table of uvsprt_rom.o (SPRT)
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*draw)(s32 sprite);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*props)(s32 sprite, ...);
} SprtInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x58 / 4];
    void (*unk58)(s32, s32, s32, s32);
    void *unk5C[(0x84 - 0x5C) / 4];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void *unk14[(0x50 - 0x14) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void (*unk00)(void);
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
} MathInterface;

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

typedef struct {
    s32 sprite;
    s32 frame;
} LogoState;

extern void func_800019A8(void *iface);
extern void *uvFtAcquire(u32 tag, s32 idx);

extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o
extern SprtInterface *D_80025C14; // uvsprt_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern ScrnInterface *D_80025C88; // scrn.o

u8 D_logo_D00000 = 1;

static u8 D_logo_B00000[8];
static LogoState D_logo_B00008;

void func_logo_00174(void);
void func_logo_0017C(void);
void func_logo_00184(void);

void func_logo_00000(LogoInterface *iface) {
    func_800019A8(iface);
    iface->f0 = func_logo_00174;
    iface->f1 = func_logo_0017C;
    iface->draw = func_logo_00184;
    D_logo_B00008.sprite = D_80025C14->unk04();
    D_logo_B00008.frame = 0;
    uvFtAcquire('UVBT', 0x28);
    D_80025C14->props(D_logo_B00008.sprite, 9, 0x28, 2, 0, 0, 3, 1, 7, 0, 0, 0, 0xFF, 0);
    D_80025C08->unk58(0, D_80025C08->unk88(), 0, D_80025C08->unk84());
    D_80025C74->unk10(0);
    D_80025C74->unk1C(D_80025C74->unk04);
    D_80025C88->unk04(0, 0);
}

void func_logo_00174(void) {
}

void func_logo_0017C(void) {
}

void func_logo_00184(void) {
    f32 s;
    s32 alpha;

    if (D_logo_B00008.frame < 90) {
        D_logo_B00008.frame++;
        s = D_80025C2C->sinF((D_logo_B00008.frame * 1.5707963f) / 90.0f);
        alpha = 255.0f * s;
    } else {
        alpha = 0xFF;
    }
    D_80025C44->unk50();
    D_80025C44->unk0C(0x4800000);
    D_80025C44->unk10(0x600000);
    D_80025C14->props(D_logo_B00008.sprite, 7, alpha, alpha, alpha, 0xFF, 0);
    D_80025C14->draw(D_logo_B00008.sprite);
    D_80025C44->unk54();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(LogoInterface *);
    s32 unk8;
} D_logo_D00004 = { 0xC, 0, func_logo_00000, 0 };

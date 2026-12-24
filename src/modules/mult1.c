// mult1.o: multiplayer (battle) arena 1 script (mp01). mult2, mult3 and mult4 are the same code.
#include "common.h"

typedef struct {
    void (*unload)(void);
    void (*f1)(void);
} Mult1Interface;

// interface table of tdata.o (tdta)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*unk1C)(void);
    void (*unk20)(void);
    void (*unk24)(void);
} TdataInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);

extern TdataInterface *D_80025CB0; // tdata.o
extern void *D_80025CD8;           // battle.o
extern void *D_80025CDC;           // powerup.o
extern void *D_80025CE0;           // letter.o
extern void *D_80025CE4;           // weapon.o
extern s32 D_80025D94;

void func_mp01_000D4(void);
void func_mp01_00124(void);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the 'lttr' tag load before
// both table addresses are completed, which needs the first lookup to carry a line no later than
// the func_800019A8 call's (the first #line); the second #line restores the real numbering.
void func_mp01_00000(Mult1Interface *iface) {
    func_800019A8(iface);
    iface->unload = func_mp01_000D4;
    iface->f1 = func_mp01_00124;
#line 41
    D_80025CE0 = func_80003520('lttr');
#line 47
    D_80025CDC = func_80003520('pwup');
    D_80025CE4 = func_80003520('wpon');
    D_80025CD8 = func_80003520('batl');
    D_80025CB0 = func_80003520('tdta');
    if (D_80025D94 != 10) {
        D_80025CB0->unk24();
    }
    func_80003760('tdta');
    D_80025CB0 = NULL;
}

void func_mp01_000D4(void) {
    func_80003760('lttr');
    func_80003760('pwup');
    func_80003760('wpon');
    D_80025CE0 = NULL;
    D_80025CE4 = NULL;
    D_80025CDC = NULL;
}

void func_mp01_00124(void) {
}

struct {
    s32 unk0;
    void (*entry)(Mult1Interface *);
    s32 unk8;
    s32 unkC;
} D_mp01_D00000 = { 0x80000, func_mp01_00000, 0, 0 };

static u8 D_mp01_B00000[0x10];

// track7.o: track 7 script (tk07), the bonus track
#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Track7Interface;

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
extern s32 D_80025D94;
extern char *D_80025DE0;

void func_tk07_00094(void);
void func_tk07_0009C(void);

// IDO's assembler breaks scheduling ties by source line: the ROM issues the string's address load
// before both table addresses are completed, which needs that store to carry a line no later than
// the func_800019A8 call's (the first #line); the second #line restores the real numbering.
void func_tk07_00000(Track7Interface *iface) {
    func_800019A8(iface);
    iface->f0 = func_tk07_00094;
    iface->f1 = func_tk07_0009C;
#line 38
    D_80025DE0 = "BONUS";
#line 44
    D_80025CB0 = func_80003520('tdta');
    if (D_80025D94 != 10) {
        D_80025CB0->unk24();
    }
    func_80003760('tdta');
    D_80025CB0 = NULL;
}

void func_tk07_00094(void) {
}

void func_tk07_0009C(void) {
}

struct {
    s32 unk0;
    void (*entry)(Track7Interface *);
    s32 unk8;
    s32 unkC;
} D_tk07_D00000 = { 0x80000, func_tk07_00000, 0, 0 };

static u8 D_tk07_B00000[0x10];

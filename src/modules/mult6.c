// mult6.o: multiplayer (battle) arena 6 script (mp06)
#include "common.h"

typedef struct {
    void (*f0)(void);
    void (*f1)(void);
} Mult6Interface;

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

// interface table of voltest.o (volt)
typedef struct {
    void (*unk00)(void);
    void *(*unk04)(s32);
} VoltInterface;

// interface table of env.o (envm)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*unk1C)(void *, s32);
} EnvInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);

extern TdataInterface *D_80025CB0; // tdata.o
extern EnvInterface *D_80025CB8;   // env.o
extern VoltInterface *D_80025CD4;  // voltest.o
extern void *D_80025CD8;           // battle.o
extern void *D_80025CDC;           // powerup.o
extern void *D_80025CE0;           // letter.o
extern void *D_80025CE4;           // weapon.o
extern s32 D_80025D94;

void func_mp06_0011C(void);
void func_mp06_00124(void);

void func_mp06_00000(Mult6Interface *iface) {
    func_800019A8(iface);
    iface->f0 = func_mp06_0011C;
    iface->f1 = func_mp06_00124;
    D_80025CE0 = func_80003520('lttr');
    D_80025CDC = func_80003520('pwup');
    D_80025CE4 = func_80003520('wpon');
    D_80025CD8 = func_80003520('batl');
    D_80025CB0 = func_80003520('tdta');
    D_80025CD4 = func_80003520('volt');
    D_80025CB8->unk1C(D_80025CD4->unk04(0x27), 1);
    if (D_80025D94 != 10) {
        D_80025CB0->unk24();
    }
    func_80003760('tdta');
    D_80025CB0 = NULL;
}

void func_mp06_0011C(void) {
}

void func_mp06_00124(void) {
}

struct {
    s32 unk0;
    void (*entry)(Mult6Interface *);
    s32 unk8;
    s32 unkC;
} D_mp06_D00000 = { 0x80000, func_mp06_00000, 0, 0 };

static u8 D_mp06_B00000[0x10];

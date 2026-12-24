// app.c: the application entry point (game state defaults, main loop, mode changes) and the
// "no controller" screen. Its .bss holds the application thread's stack, the module interface
// pointers every module reads and the game state block.
#include "common.h"
#include "kernel.h"

// the parts of module interface tables the kernel calls
typedef struct {
    void* unk0;
    s32 (*unk4)(void);
    s32 (*unk8)(s32);
    u8 padC[0x6C - 0xC];
    void (*unk6C)(void);
} ContIface; // 'CONT'

typedef struct {
    void* unk0;
    void (*unk4)(s32);
    void* unk8;
    void (*unkC)(s32, s32, s32, s32);
    void* unk10;
    void* unk14;
    s32 (*unk18)(char*);
    void* unk1C;
    void* unk20;
    void (*unk24)(s32, s32, char*);
    void (*unk28)(void);
} FontIface; // 'FONT'

typedef struct {
    void* unk0;
    void (*unk4)(void);
    u8 pad8[0x20 - 0x8];
    void (*unk20)(void);
    u8 pad24[0x38 - 0x24];
    void (*unk38)(s32);
    u8 pad3C[0x50 - 0x3C];
    void (*unk50)(s32, s32, s32);
    void* unk54;
    void (*unk58)(s32, s32, s32, s32);
    u8 pad5C[0x74 - 0x5C];
    void (*unk74)(void);
} GfxIface; // 'GMGR'

typedef struct {
    void* unk0;
    s32 (*unk4)(void);
    void (*unk8)(s32);
    void (*unkC)(s32);
} GameIface; // 'game'

typedef struct {
    s16 unk0;
    s16 unk2;
    u8 unk4;
} GameState138; // size = 6

typedef struct {
    /* 0x0000 */ s32 unk0;
    /* 0x0004 */ s32 unk4;
    /* 0x0008 */ s32 unk8; // game mode requested
    /* 0x000C */ s32 unkC;
    /* 0x0010 */ s32 unk10;
    /* 0x0014 */ s32 unk14;
    /* 0x0018 */ s32 unk18;
    /* 0x001C */ s32 unk1C;
    /* 0x0020 */ s32 unk20;
    /* 0x0024 */ s32 unk24;
    /* 0x0028 */ s32 unk28;
    /* 0x002C */ u8 pad2C[0x4];
    /* 0x0030 */ f32 unk30;
    /* 0x0034 */ u8 pad34[0x10];
    /* 0x0044 */ s32 unk44;
    /* 0x0048 */ s32 unk48;
    /* 0x004C */ s32 unk4C;
    /* 0x0050 */ s32 unk50;
    /* 0x0054 */ u8 pad54[0x4];
    /* 0x0058 */ s32 unk58;
    /* 0x005C */ s32 unk5C;
    /* 0x0060 */ s32 unk60;
    /* 0x0064 */ s32 unk64;
    /* 0x0068 */ s32 unk68;
    /* 0x006C */ u8 pad6C[0x10];
    /* 0x007C */ f32 unk7C;
    /* 0x0080 */ f32 unk80;
    /* 0x0084 */ s16 unk84;
    /* 0x0086 */ s16 unk86;
    /* 0x0088 */ u8 pad88[0xC];
    /* 0x0094 */ s32 unk94;
    /* 0x0098 */ u8 pad98[0x4];
    /* 0x009C */ s16 unk9C;
    /* 0x009E */ u8 pad9E[0x2];
    /* 0x00A0 */ s32 unkA0;
    /* 0x00A4 */ s32 unkA4; // current game mode
    /* 0x00A8 */ s32 unkA8;
    /* 0x00AC */ s32 unkAC;
    /* 0x00B0 */ s32 unkB0;
    /* 0x00B4 */ u8 padB4[0x4];
    /* 0x00B8 */ s32 unkB8;
    /* 0x00BC */ s32 unkBC;
    /* 0x00C0 */ s32 unkC0;
    /* 0x00C4 */ s32 unkC4;
    /* 0x00C8 */ s32 unkC8;
    /* 0x00CC */ s32 unkCC;
    /* 0x00D0 */ u8 padD0[0x68];
    /* 0x0138 */ GameState138 unk138[4];
    /* 0x0150 */ char unk150[16];
    /* 0x0160 */ u8 unk160;
    /* 0x0161 */ u8 pad161[0xF];
    /* 0x0170 */ s32 unk170;
    /* 0x0174 */ s32 unk174;
    /* 0x0178 */ u8 unk178;
    /* 0x0179 */ u8 unk179;
    /* 0x017A */ u8 unk17A;
    /* 0x017B */ u8 unk17B;
    /* 0x017C */ u8 unk17C;
    /* 0x017D */ u8 unk17D;
    /* 0x017E */ u8 unk17E;
    /* 0x017F */ u8 unk17F;
    /* 0x0180 */ s32 unk180;
    /* 0x0184 */ s32 unk184;
    /* 0x0188 */ u8 pad188[0x4];
    /* 0x018C */ s32 unk18C;
    /* 0x0190 */ u8 pad190[0x6E9C - 0x190];
    /* 0x6E9C */ s32 unk6E9C;
    /* 0x6EA0 */ u8 pad6EA0[0xA];
    /* 0x6EAA */ u8 unk6EAA;
    /* 0x6EAB */ u8 pad6EAB;
    /* 0x6EAC */ s16 unk6EAC;
    /* 0x6EAE */ s16 unk6EAE;
    /* 0x6EB0 */ char unk6EB0[16];
    /* 0x6EC0 */ s16 unk6EC0[8];
    /* 0x6ED0 */ u8 pad6ED0[0x6F74 - 0x6ED0];
    /* 0x6F74 */ s32 unk6F74;
    /* 0x6F78 */ s32 unk6F78[4];
    /* 0x6F88 */ u8 pad6F88[0x18];
    /* 0x6FA0 */ f32 unk6FA0;
    /* 0x6FA4 */ u8 pad6FA4[0xC];
    /* 0x6FB0 */ char* unk6FB0; // game name
    /* 0x6FB4 */ char* unk6FB4;
    /* 0x6FB8 */ s16 unk6FB8;
    /* 0x6FBA */ u8 pad6FBA[0x2];
    /* 0x6FBC */ s32 unk6FBC; // 'NNSE', the game code
    /* 0x6FC0 */ u8 pad6FC0[0x7050 - 0x6FC0];
    /* 0x7050 */ s32 unk7050;
    /* 0x7054 */ s32 unk7054;
    /* 0x7058 */ s32 unk7058;
    /* 0x705C */ s32 unk705C;
    /* 0x7060 */ u8 unk7060;
    /* 0x7061 */ u8 pad7061[0x3];
    /* 0x7064 */ s32 unk7064[4];
    /* 0x7074 */ s32 unk7074[4];
    /* 0x7084 */ s32 unk7084[8];
    /* 0x70A4 */ u8 pad70A4[0x74B0 - 0x70A4];
} GameState; // size = 0x74B0

s32 D_8001F630 = 0x3000; // size of the application thread's stack

u8 D_80022BD0[8];
u8 gAppThreadStack[0x3000];

// module interface tables
void* D_80025BD8;
void* D_80025BDC;
void* D_80025BE0;
void* D_80025BE4;
ContIface* D_80025BE8;
void* D_80025BEC;
void* D_80025BF0;
void* D_80025BF4;
void* D_80025BF8;
void* D_80025BFC;
FontIface* D_80025C00;
void* D_80025C04;
GfxIface* D_80025C08;
void* D_80025C0C;
void* D_80025C10;
void* D_80025C14;
void* D_80025C18;
void* D_80025C1C;
void* D_80025C20;
void* D_80025C24;
void* D_80025C28;
void* D_80025C2C;
void* D_80025C30;
void* D_80025C34;
void* D_80025C38;
void* D_80025C3C;
void* D_80025C40;
void* D_80025C44;
void* D_80025C48;
void* D_80025C4C;
void* D_80025C50;
void* D_80025C54;
void* D_80025C58;
void* D_80025C5C;
void* D_80025C60;
void* D_80025C64;
void* D_80025C68;
void* D_80025C6C;
void* D_80025C70;
void* D_80025C74;
void* D_80025C78;
void* D_80025C7C;
void* D_80025C80;
void* D_80025C84;
void* D_80025C88;
void* D_80025C8C;
void* D_80025C90;
void* D_80025C94;
void* D_80025C98;
void* D_80025C9C;
void* D_80025CA0;
void* D_80025CA4;
void* D_80025CA8;
void* D_80025CAC;
void* D_80025CB0;
void* D_80025CB4;
void* D_80025CB8;
void* D_80025CBC;
void* D_80025CC0;
void* D_80025CC4;
void* D_80025CC8;
void* D_80025CCC;
void* D_80025CD0;
void* D_80025CD4;
void* D_80025CD8;
void* D_80025CDC;
void* D_80025CE0;
void* D_80025CE4;
void* D_80025CE8;

GameState D_80025CF0;
s32 D_8002D1A0;
GameIface* D_8002D1A4; // interface of the 'game' module
s32 D_8002D1A8;

extern s32 D_8001F7D4;
extern s32 D_8001F7D8;

void appChangeMode(s32 mode);
void appNoController(void);
void _uvScClearClients(void);
void uvSysInit(void);
u16 uvFtGetRefCount(u32 tag, s32 idx);

void app_entrypoint(void) {
    s16 i;

    D_80025CF0.unk6EAA = 0;
    D_80025CF0.unk160 = 0;
    D_80025CF0.unk170 = 0;
    D_80025CF0.unk6FA0 = 0.01f;
    D_80025CF0.unk7C = 0.0f;
    D_80025CF0.unkA4 = -1;
    D_80025CF0.unk86 = 0;
    D_80025CF0.unk0 = 0;
    D_80025CF0.unk18C = 1;
    D_80025CF0.unk4 = 500;
    D_80025CF0.unkC4 = 1;
    D_80025CF0.unk80 = 0.1f;
    D_80025CF0.unk30 = 300.0f;
    D_80025CF0.unk1C = 8;
    D_80025CF0.unk18 = 8;
    D_80025CF0.unk20 = 8;
    D_80025CF0.unk24 = 1;
    D_80025CF0.unk44 = 0;
    D_80025CF0.unk9C = 0;
    D_80025CF0.unkA0 = 0;
    D_80025CF0.unkA8 = 1;
    D_80025CF0.unkAC = 0;
    D_80025CF0.unk94 = 0;
    D_80025CF0.unkB0 = 0;
    D_80025CF0.unk6E9C = 0;
    D_80025CF0.unk4C = 0;
    D_80025CF0.unk48 = 3;
    D_80025CF0.unk58 = 0;
    D_80025CF0.unk5C = 0;
    D_80025CF0.unk64 = 1;
    D_80025CF0.unk60 = 1;
    D_80025CF0.unk68 = 1;
    D_80025CF0.unkCC = 1;
    D_80025CF0.unk28 = 7;
    D_80025CF0.unkC0 = 1;
    D_80025CF0.unkC8 = 0;
    D_80025CF0.unkBC = 1;
    D_80025CF0.unk50 = 0;
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk138[i].unk2 = i;
        D_80025CF0.unk138[i].unk0 = (i % 3) + 1;
        D_80025CF0.unk138[i].unk4 = 1;
    }
    for (i = 0; i < 16; i++) {
        D_80025CF0.unk150[i] = ' ';
        D_80025CF0.unk6EB0[i] = ' ';
    }
    D_80025CF0.unk150[15] = 0;
    D_80025CF0.unk6EB0[15] = 0;
    D_80025CF0.unk174 = 0;
    D_80025CF0.unk180 = 0;
    D_80025CF0.unk184 = 3;
    D_80025CF0.unk84 = 1;
    D_80025CF0.unk178 = 0;
    D_80025CF0.unk179 = 1;
    D_80025CF0.unk17A = 1;
    D_80025CF0.unk17B = 1;
    D_80025CF0.unk17C = 1;
    D_80025CF0.unk17E = 0;
    D_80025CF0.unk17F = 0;
    D_80025CF0.unk6F74 = 1;
    D_80025CF0.unk6EAC = 0;
    D_80025CF0.unk6EAE = 0;
    D_80025CF0.unkC = 0;
    D_80025CF0.unk14 = 0;
    D_80025CF0.unk10 = 0;
    D_80025CF0.unk7050 = 0;
    D_80025CF0.unk7054 = 0;
    D_80025CF0.unk7058 = 0;
    D_80025CF0.unk705C = 0;
    D_80025CF0.unk7060 = 1;
    D_80025CF0.unk6FB8 = 0x3639;
    D_80025CF0.unk6FBC = 0x4E4E5345;
    D_80025CF0.unk6FB0 = "BEETLE RACING";
    D_80025CF0.unk6FB4 = "";
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk6F78[i] = i * 25 + 25;
    }
    for (i = 0; i < 8; i++) {
        D_80025CF0.unk6EC0[i] = 0;
    }
    D_80025CF0.unk17D = 1;
    D_80025CF0.unk44 = 5;
    appChangeMode(14);
    if (D_80025BE8->unk8(0) == 0) {
        appNoController();
    }
    D_80025C08->unk38(D_80025CF0.unk58);
    for (i = 0; i < 8; i++) {
        D_80025CF0.unk7084[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        D_80025CF0.unk7064[i] = 0;
        D_80025CF0.unk7074[i] = 0;
    }
    D_80025CF0.unkBC = 0;
    D_80025CF0.unkB8 = 0;
    D_80025CF0.unk18C = 0;
    while (D_80025BE8->unk4() != 0) {
        D_8002D1A4->unk4();
        if (D_8001F7D4 != 0) {
            D_8001F7D4 = 0;
            D_8001F7D8 = 0;
            D_80025CF0.unk8 = D_80025CF0.unkA4;
        }
        if (D_80025CF0.unk8 != -1) {
            appChangeMode(D_80025CF0.unk8);
        }
    }
}

char* D_8001F634[4] = { "NO CONTROLLER IN", "CONTROLLER SOCKET 1", "PLEASE POWER OFF AND", "ATTACH A CONTROLLER" };

// Library functions that only the modules call: listing them here makes the boot link keep them.
void* D_8001F644[] = {
    NULL,
    NULL,
    NULL,
    alAudioFrame,
    alBnkfNew,
    alCSPDelete,
    alCSPGetChlFXMix,
    alCSPGetChlPan,
    alCSPGetChlPriority,
    alCSPGetChlProgram,
    alCSPGetChlVol,
    alCSPGetState,
    alCSPGetTempo,
    alCSPNew,
    alCSPPlay,
    alCSPSendMidi,
    alCSPSetBank,
    alCSPSetChlFXMix,
    alCSPSetChlPan,
    alCSPSetChlPriority,
    alCSPSetChlProgram,
    alCSPSetChlVol,
    alCSPSetSeq,
    alCSPSetTempo,
    alCSPSetVol,
    alCSPStop,
    alCSeqGetTicks,
    alCSeqNew,
    alCSeqNewMarker,
    alCSeqSetLoc,
    alCSeqTicksToSec,
    alClose,
    alHeapCheck,
    alHeapDBAlloc,
    alHeapInit,
    alInit,
    alLink,
    alSeqFileNew,
    alSndpAllocate,
    alSndpDeallocate,
    alSndpDelete,
    alSndpGetState,
    alSndpNew,
    alSndpPlay,
    alSndpPlayAt,
    alSndpSetFXMix,
    alSndpSetPan,
    alSndpSetPitch,
    alSndpSetSound,
    alSndpSetVol,
    alSndpStop,
    alSynGetFXRef,
    alSynSetFXParam,
    alUnlink,
    osAiGetLength,
    osAiSetNextBuffer,
    osContGetQuery,
    osContGetReadData,
    osContSetCh,
    osContStartQuery,
    osContStartReadData,
    osMotorInit,
    osPfsAllocateFile,
    osPfsDeleteFile,
    osPfsFileState,
    osPfsFindFile,
    osPfsFreeBlocks,
    osPfsInitPak,
    osPfsNumFiles,
    osPfsReadWriteFile,
    osPfsRepairId,
    _uvScAddClient,
    _uvScGetCmdQ,
    sprintf,
    sqrtf,
};

void appChangeMode(s32 mode) {
    s32 i;
    s32 n;
    s32 idx;
    f32 start;

    if (D_80025C08 != NULL) {
        D_80025C08->unk74();
        if (D_80025CF0.unkA4 != -1) {
            D_8002D1A4->unkC(D_80025CF0.unkA4);
        }
        n = uvFtGetRefCount(TAG_UVMO, uvModuleFind('MIDI'));
        for (i = 0; i < n; i++) {
            uvModuleRelease('MIDI');
        }
        n = uvFtGetRefCount(TAG_UVMO, uvModuleFind('EMIT'));
        for (i = 0; i < n; i++) {
            uvModuleRelease('EMIT');
        }
        n = uvFtGetRefCount(TAG_UVMO, uvModuleFind('AMGR'));
        for (i = 0; i < n; i++) {
            uvModuleRelease('AMGR');
        }
        D_80025BE8->unk6C();
        _uvScClearClients();
        start = uvClkGetSec(UV_CLKID_FRAME);
        while ((start + 0.2f) < uvClkGetSec(UV_CLKID_FRAME)) {
        }
    }
    D_80025CF0.unkA4 = mode;
    D_80025CF0.unk8 = -1;
    uvSysInit();
    D_80025C98 = 0;
    D_80025C9C = 0;
    D_80025C94 = 0;
    D_80025CAC = 0;
    D_80025CCC = 0;
    D_80025CB0 = 0;
    D_80025CD4 = 0;
    D_80025CD8 = 0;
    D_80025CDC = 0;
    D_80025CE0 = 0;
    D_80025CE4 = 0;
    D_80025CB4 = 0;
    D_80025CE8 = 0;
    D_8002D1A4 = uvModuleGet('game');
    D_8002D1A4->unk8(mode);
}

void appNoController(void) {
    s32 i;

    uvFtAcquire(TAG_UVFT, 1);
    while (TRUE) {
        D_80025C00->unk4(5);
        D_80025C00->unkC(0, 100, 200, 255);
        D_80025C08->unk4();
        D_80025C08->unk58(0, 319, 0, 239);
        D_80025C08->unk50(0, 0, 0);
        for (i = 0; i < 4; i++) {
            D_80025C00->unk24(160 - D_80025C00->unk18(D_8001F634[i]) / 2, 150 - i * 20, D_8001F634[i]);
        }
        D_80025C00->unk28();
        D_80025C08->unk20();
    }
}

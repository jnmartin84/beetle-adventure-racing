// uvgfxmgr_rom.o: engine graphics manager module (GMGR): frame and display-list buffers, the
// graphics task, viewports, clear and fill helpers. Beetle's version of the frame half of Pilotwings
// 64's src/kernel/graphics.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md): func_GMGR_007F8 is
// uvGfxBegin, func_GMGR_00B24 uvGfxEnd, func_GMGR_019F4 uvGfxClipRect, func_GMGR_01C5C
// uvGfxViewport, func_GMGR_01004 uvGfxGetFrameTime, func_GMGR_01048 uvGfxEnableGamma.
#include "common.h"
#include "kernel.h"

typedef struct {
    /* 0x00 */ s16 unk0; // clamped x0
    /* 0x02 */ s16 unk2; // clamped x1
    /* 0x04 */ s16 unk4; // clamped y0
    /* 0x06 */ s16 unk6; // clamped y1
    /* 0x08 */ s16 x0;
    /* 0x0A */ s16 x1;
    /* 0x0C */ s16 y0;
    /* 0x0E */ s16 y1;
    /* 0x10 */ Vp vp;
} uvGfxViewport; // size = 0x20

// graphics configuration, uvParamGet(1)
typedef struct {
    /* 0x00 */ void* framebuffers[3];
    /* 0x0C */ u16 noZBuffer;
    /* 0x0E */ u16 fbCount;
    /* 0x10 */ u16 width;
    /* 0x12 */ u16 height;
    /* 0x14 */ u16 unk14;
    /* 0x16 */ u16 unk16;
    /* 0x18 */ s32 dlistLen;
    /* 0x1C */ Gfx* dlists[2];
} GfxParams;

// interface table of the callback module (tag CBCK)
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(s32);
    void (*unk08)(s32);
    void (*unk0C)(s32, s32);
} CallbackInterface;

// interface table this module fills (COMM header size 0x98)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    Gfx** (*unk08)(void);
    void (*unk0C)(Gfx*);
    s32 (*unk10)(s32);
    void* (*unk14)(void*);
    void* (*unk18)(void*);
    void (*unk1C)(s32);
    void (*unk20)(void);
    void (*unk24)(u16);
    void (*unk28)(s32);
    s32 (*unk2C)(void);
    void (*unk30)(f32);
    f32 (*unk34)(void);
    void (*unk38)(s32);
    void (*unk3C)(f32, f32, f32, f32);
    void (*unk40)(s16, s16, s16, s16);
    void (*unk44)(f32, f32, f32, f32);
    void (*unk48)(s16, s16, s16, s16);
    void (*unk4C)(s32, s32, s32, s32, s32, s32);
    void (*unk50)(u8, u8, u8);
    void (*unk54)(void);
    void (*unk58)(s32, s32, s32, s32);
    void (*unk5C)(s32);
    void (*unk60)(s16);
    void (*unk64)(void);
    void* (*unk68)(void);
    void* (*unk6C)(void);
    void* (*unk70)(void);
    void (*unk74)(void);
    void (*unk78)(s32);
    void (*unk7C)(s32);
    void (*unk80)(s32);
    u16 (*unk84)(void);
    u16 (*unk88)(void);
    void (*unk8C)(void);
    void (*unk90)(s32);
    void (*unk94)(s32);
} GfxManagerInterface;

typedef void (*GfxCallback)(void*, void*);

extern uvSched* gSchedPtr;
extern GfxParams* uvParamGet(s32 id);
extern u8 D_80019CE0[]; // rspboot text start
extern u8 D_80019DB0[]; // rspboot text end, F3DEX2 text start
extern u8 D_800218B0[]; // F3DEX2 data start
// F3DEX2 text start: the same address as the rspboot text end, but a symbol of its own (the task
// setup loads it again rather than reusing the boot end), named by its address like D_80019DB0
extern u8 func_80019DB0[];
extern void uvSc_8022C3C0(u8 arg0, s32 arg1);

static void* D_GMGR_B00000;               // yield data buffer
static void* D_GMGR_B00004;               // RSP DRAM stack
static uvGfxViewport D_GMGR_B00008[10];
static s16 D_GMGR_B00148;                 // view x0
static s16 D_GMGR_B0014A;                 // view x1
static s16 D_GMGR_B0014C;                 // view y0
static s16 D_GMGR_B0014E;                 // view y1
static u8* D_GMGR_B00150;                 // task output buffer
static u8* D_GMGR_B00154;                 // output buffer start (16-byte aligned)
static u8* D_GMGR_B00158;                 // output buffer end
static Gfx* D_GMGR_B0015C;                // display list head
static f32 D_GMGR_B00160[3];              // frame time per framebuffer
static u16 D_GMGR_B0016C;                 // framebuffer count
static void* D_GMGR_B00170[3];            // framebuffers
static void* D_GMGR_B0017C;               // framebuffer being drawn
static u16 D_GMGR_B00180;                 // no depth buffer
static u16 D_GMGR_B00182;                 // screen width
static u16 D_GMGR_B00184;                 // screen height
static u16 D_GMGR_B00186;
static u16 D_GMGR_B00188;
static s32 D_GMGR_B0018C;                 // display list length
static s32 D_GMGR_B00190;                 // viewport count
static Gfx* D_GMGR_B00198[2];             // display lists
static u16 D_GMGR_B001A0;                 // display list index of the frame in flight
static u16 D_GMGR_B001A2;                 // display list index
static u16 D_GMGR_B001A4;                 // framebuffer index of the frame in flight
static u16 D_GMGR_B001A6;                 // framebuffer index
static s32 D_GMGR_B001A8;                 // display list length of the frame
static s32 D_GMGR_B001B0[2];              // task pending per display list
static s32 D_GMGR_B001B8;
static s32 D_GMGR_B001BC;                 // sync needed
static f32 D_GMGR_B001C0;                 // fixed frame time
static OSScTask* D_GMGR_B001C4;
static OSScTask D_GMGR_B001C8[3];
static OSMesg D_GMGR_B002D0[10];
static OSMesgQueue D_GMGR_B002F8;
static OSMesg D_GMGR_B00310[10];
static OSMesgQueue D_GMGR_B00338;
static OSScClient D_GMGR_B00350;
static GfxCallback D_GMGR_B00358;
static GfxCallback D_GMGR_B0035C;
static s32 D_GMGR_B00360;
static s32 D_GMGR_B00364;
static CallbackInterface* D_GMGR_B00368;

static void* D_GMGR_D00000 = NULL; // depth buffer
static s32 D_GMGR_D00004 = 0;
static OSMesg D_GMGR_D00008[4] = { 0 };

// coverage view: fills the screen with the coverage values of the frame
static Gfx D_GMGR_D00018[] = {
    gsDPPipeSync(),
    gsDPSetCycleType(G_CYC_1CYCLE),
    gsDPSetBlendColor(255, 255, 255, 255),
    gsDPSetPrimDepth(0xFFFF, 0xFFFF),
    gsDPSetDepthSource(G_ZS_PRIM),
    gsDPSetRenderMode(G_RM_VISCVG, G_RM_VISCVG2),
    gsDPFillRectangle(0, 0, 319, 239),
    gsSPEndDisplayList(),
};

void func_GMGR_00794(void);
void func_GMGR_007F8(void);
Gfx** func_GMGR_00A88(void);
void func_GMGR_00A94(Gfx* dl);
s32 func_GMGR_00AB8(s32 id);
GfxCallback func_GMGR_00AF0(GfxCallback cb);
GfxCallback func_GMGR_00B04(GfxCallback cb);
void func_GMGR_00B18(s32 arg0);
void func_GMGR_00B24(void);
void func_GMGR_00F20(u16 arg0);
void func_GMGR_00F58(s32 arg0);
s32 func_GMGR_00F64(void);
void func_GMGR_00FF8(f32 sec);
f32 func_GMGR_01004(void);
void func_GMGR_01048(s32 enable);
void func_GMGR_0107C(f32 r, f32 g, f32 b, f32 a);
void func_GMGR_01370(s16 r, s16 g, s16 b, s16 a);
void func_GMGR_01430(f32 r, f32 g, f32 b, f32 a);
void func_GMGR_016AC(s16 r, s16 g, s16 b, s16 a);
void func_GMGR_01714(s32 k0, s32 k1, s32 k2, s32 k3, s32 k4, s32 k5);
void func_GMGR_01788(u8 r, u8 g, u8 b);
void func_GMGR_01914(void);
void func_GMGR_019F4(uvGfxViewport* vp, s32 x0, s32 x1, s32 y0, s32 y1);
void func_GMGR_01BD4(s32 x0, s32 x1, s32 y0, s32 y1);
void func_GMGR_01C5C(s32 vpId);
void func_GMGR_01D94(s16 scale);
void func_GMGR_01DC4(void);
void* func_GMGR_0204C(void);
void* func_GMGR_02058(void);
void* func_GMGR_02074(void);
void func_GMGR_02090(void);
void func_GMGR_020C8(s32 arg0);
void func_GMGR_02198(s32 height);
void func_GMGR_021A4(s32 width);
u16 func_GMGR_021B0(void);
u16 func_GMGR_021BC(void);
void func_GMGR_021C8(void);
void func_GMGR_021F4(s32 enable);
void func_GMGR_02234(s32 z);

// IDO's assembler breaks scheduling ties by source line: the first allocation's argument loads
// land before the last group of table stores only when the call carries a line earlier than that
// group's first store (iface->unk44); it takes the first table store's line, and the second #line
// restores the real numbering.
void func_GMGR_00000(GfxManagerInterface* iface) {
    GfxParams* params;
    s32 i;
    u32 padBefore;
    u32 padAfter;

    uvFtSetCurrent(iface);
    iface->unk04 = func_GMGR_007F8;
    iface->unk08 = func_GMGR_00A88;
    iface->unk0C = func_GMGR_00A94;
    iface->unk10 = func_GMGR_00AB8;
    iface->unk14 = func_GMGR_00AF0;
    iface->unk18 = func_GMGR_00B04;
    iface->unk1C = func_GMGR_00B18;
    iface->unk20 = func_GMGR_00B24;
    iface->unk24 = func_GMGR_00F20;
    iface->unk00 = func_GMGR_00794;
    iface->unk28 = func_GMGR_00F58;
    iface->unk50 = func_GMGR_01788;
    iface->unk2C = func_GMGR_00F64;
    iface->unk78 = func_GMGR_020C8;
    iface->unk54 = func_GMGR_01914;
    iface->unk30 = func_GMGR_00FF8;
    iface->unk7C = func_GMGR_02198;
    iface->unk58 = func_GMGR_01BD4;
    iface->unk34 = func_GMGR_01004;
    iface->unk80 = func_GMGR_021A4;
    iface->unk5C = func_GMGR_01C5C;
    iface->unk38 = func_GMGR_01048;
    iface->unk84 = func_GMGR_021B0;
    iface->unk60 = func_GMGR_01D94;
    iface->unk3C = func_GMGR_0107C;
    iface->unk88 = func_GMGR_021BC;
    iface->unk64 = func_GMGR_01DC4;
    iface->unk40 = func_GMGR_01370;
    iface->unk8C = func_GMGR_021C8;
    iface->unk68 = func_GMGR_0204C;
    iface->unk44 = func_GMGR_01430;
    iface->unk90 = func_GMGR_021F4;
    iface->unk6C = func_GMGR_02058;
    iface->unk48 = func_GMGR_016AC;
    iface->unk94 = func_GMGR_02234;
    iface->unk70 = func_GMGR_02074;
    iface->unk4C = func_GMGR_01714;
    iface->unk74 = func_GMGR_02090;
#line 208
    D_GMGR_B00004 = _uvMemAlloc(0x400, 0x10);
#line 249
    D_GMGR_B00150 = (u8*)0x800FDF80;
    uvMemReserve(D_GMGR_B00150, 0x2080, &padBefore, &padAfter);
    D_GMGR_B00000 = _uvMemAlloc(0xC00, 0x10);
    params = uvParamGet(1);
    if (params == NULL) {
        D_GMGR_B00182 = 320;
        D_GMGR_B00184 = 240;
        D_GMGR_B00186 = 10;
        D_GMGR_B00188 = 10;
        D_GMGR_B0016C = 2;
        D_GMGR_B00170[0] = NULL;
        D_GMGR_B00170[1] = NULL;
        D_GMGR_B00180 = 0;
        D_GMGR_B0018C = 4200;
        D_GMGR_B00198[0] = NULL;
        D_GMGR_B00198[1] = NULL;
    } else {
        D_GMGR_B00182 = (params->width != 0) ? params->width : 320;
        D_GMGR_B00184 = (params->height != 0) ? params->height : 240;
        D_GMGR_B00186 = (params->unk14 != 0) ? params->unk14 : 10;
        D_GMGR_B00188 = (params->unk16 != 0) ? params->unk16 : 10;
        D_GMGR_B0016C = (params->fbCount != 0) ? params->fbCount : 2;
        D_GMGR_B00180 = (params->noZBuffer != 0) ? params->noZBuffer : 0;
        D_GMGR_B0018C = (params->dlistLen != 0) ? params->dlistLen : 4200;
        for (i = 0; i < D_GMGR_B0016C; i++) {
            D_GMGR_B00170[i] = (params->framebuffers[i] != NULL) ? params->framebuffers[i] : NULL;
        }
        for (i = 0; i < 2; i++) {
            D_GMGR_B00198[i] = (params->dlists[i] != NULL) ? params->dlists[i] : NULL;
        }
    }
    D_GMGR_B00170[0] = (void*)(0x80200000 - D_GMGR_B00182 * 2 * D_GMGR_B00184);
    D_GMGR_B00170[1] = (void*)0x80200000;
    uvMemReserve(D_GMGR_B00170[0], D_GMGR_B00182 * 4 * D_GMGR_B00184, &padBefore, &padAfter);
    if (D_GMGR_B00180 == 0) {
        D_GMGR_D00000 = (u8*)0x80400000 - D_GMGR_B00182 * 2 * D_GMGR_B00184;
        uvMemReserve(D_GMGR_D00000, D_GMGR_B00182 * 2 * D_GMGR_B00184, &padBefore, &padAfter);
    }
    for (i = 0; i < 2; i++) {
        if (D_GMGR_B00198[i] == NULL) {
            D_GMGR_B00198[0] = (Gfx*)0x80300000;
            D_GMGR_B00198[1] = D_GMGR_B00198[0] + D_GMGR_B0018C;
            uvMemReserve(D_GMGR_B00198[0], D_GMGR_B0018C * 8, &padBefore, &padAfter);
            uvMemReserve(D_GMGR_B00198[1], D_GMGR_B0018C * 8, &padBefore, &padAfter);
        }
    }
    D_GMGR_B00368 = uvModuleGet('CBCK');
    D_GMGR_B00360 = D_GMGR_B00368->unk04(D_GMGR_B00186);
    D_GMGR_B00364 = D_GMGR_B00368->unk04(D_GMGR_B00188);
    D_GMGR_B001A2 = 0;
    D_GMGR_B001A0 = 1;
    D_GMGR_B0015C = D_GMGR_B00198[D_GMGR_B001A2];
    D_GMGR_B001C4 = &D_GMGR_B001C8[D_GMGR_B001A2];
    D_GMGR_B001B0[0] = 0;
    D_GMGR_B001B0[1] = 0;
    D_GMGR_B001B8 = 0;
    D_GMGR_B00160[0] = D_GMGR_B00160[1] = D_GMGR_B00160[2] = 0.0f;
    osCreateMesgQueue(&D_GMGR_B002F8, D_GMGR_B002D0, 10);
    osCreateMesgQueue(&D_GMGR_B00338, D_GMGR_B00310, 10);
    _uvScAddClient(gSchedPtr, &D_GMGR_B00350, &D_GMGR_B00338);
    if ((u32)D_GMGR_B00150 & 0xF) {
        D_GMGR_B00154 = D_GMGR_B00150 + 8;
    } else {
        D_GMGR_B00154 = D_GMGR_B00150;
    }
    D_GMGR_B00158 = D_GMGR_B00154 + 0x2080;
    if (osViGetCurrentFramebuffer() == (void*)0x100000) {
        uvMemSet(D_GMGR_B00170[1], 0, D_GMGR_B00182 * 2 * D_GMGR_B00184);
        osViBlack(FALSE);
        osViSwapBuffer(D_GMGR_B00170[1]);
        D_GMGR_B001A6 = 0;
        D_GMGR_B001A4 = 1;
    } else if (osViGetCurrentFramebuffer() == D_GMGR_B00170[0]) {
        D_GMGR_B001A6 = 1;
        D_GMGR_B001A4 = 0;
    } else {
        D_GMGR_B001A6 = 0;
        D_GMGR_B001A4 = 1;
    }
    D_GMGR_B0017C = D_GMGR_B00170[D_GMGR_B001A6];
    D_GMGR_D00004 = 0;
}

void func_GMGR_00794(void) {
    func_GMGR_02090();
    D_GMGR_B00368->unk08(D_GMGR_B00360);
    D_GMGR_B00368->unk08(D_GMGR_B00364);
    uvModuleRelease('CBCK');
}

// Pilotwings 64 uvGfxBegin
void func_GMGR_007F8(void) {
    void* fb;

    if (D_GMGR_B001B8 == 1) {
        fb = D_GMGR_B00170[D_GMGR_B001A4];
        if (D_GMGR_B0035C != NULL) {
            D_GMGR_B0035C(fb, D_GMGR_D00000);
            osWritebackDCache(fb, D_GMGR_B00182 * D_GMGR_B00184 * 2);
        }
        D_GMGR_B00160[D_GMGR_B001A6] = uvClkGetSec(0x67);
        uvClkReset(0x67);
        uvSc_8022C3C0(0, 0x2A);
        D_GMGR_B001A0 = D_GMGR_B001A2;
        D_GMGR_B001A2++;
        if (D_GMGR_B001A2 >= 2) {
            D_GMGR_B001A2 = 0;
        }
        D_GMGR_B001A4 = D_GMGR_B001A6;
        D_GMGR_B001A6++;
        if (D_GMGR_B001A6 >= D_GMGR_B0016C) {
            D_GMGR_B001A6 = 0;
        }
        D_GMGR_B001B0[D_GMGR_B001A2] = 1;
        D_GMGR_B001C4 = &D_GMGR_B001C8[D_GMGR_B001A2];
        D_GMGR_B0017C = D_GMGR_B00170[D_GMGR_B001A6];
        D_GMGR_B0015C = D_GMGR_B00198[D_GMGR_B001A2];
    }
    gSPSegment(D_GMGR_B0015C++, 0x00, 0x00000000);
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetColorImage(D_GMGR_B0015C++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_GMGR_B00182, osVirtualToPhysical(D_GMGR_B0017C));
    gDPSetDepthImage(D_GMGR_B0015C++, osVirtualToPhysical(D_GMGR_D00000));
    gDPPipeSync(D_GMGR_B0015C++);
    D_GMGR_B00190 = 0;
    if (D_GMGR_B00360 != 0) {
        D_GMGR_B00368->unk0C(D_GMGR_B00360, 0);
    }
}

Gfx** func_GMGR_00A88(void) {
    return &D_GMGR_B0015C;
}

void func_GMGR_00A94(Gfx* dl) {
    gSPDisplayList(D_GMGR_B0015C++, dl);
}

s32 func_GMGR_00AB8(s32 id) {
    switch (id) {
    case 1:
        return D_GMGR_B00360;
    case 2:
        return D_GMGR_B00364;
    default:
        return 0;
    }
}

GfxCallback func_GMGR_00AF0(GfxCallback cb) {
    GfxCallback old = D_GMGR_B0035C;

    D_GMGR_B0035C = cb;
    return old;
}

GfxCallback func_GMGR_00B04(GfxCallback cb) {
    GfxCallback old = D_GMGR_B00358;

    D_GMGR_B00358 = cb;
    return old;
}

void func_GMGR_00B18(s32 arg0) {
    D_GMGR_D00004 = arg0;
}

// Pilotwings 64 uvGfxEnd
void func_GMGR_00B24(void) {
    OSTask* task;
    OSScTask* scTask;

    gDPFullSync(D_GMGR_B0015C++);
    gSPEndDisplayList(D_GMGR_B0015C++);
    D_GMGR_B001A8 = D_GMGR_B0015C - D_GMGR_B00198[D_GMGR_B001A2];
    scTask = &D_GMGR_B001C8[D_GMGR_B001A2];
    if (D_GMGR_D00004 == 1) {
        scTask->framebuffer = D_GMGR_D00000;
    } else {
        scTask->framebuffer = D_GMGR_B00170[D_GMGR_B001A6];
    }
    scTask->next = NULL;
    scTask->msgQ = &D_GMGR_B002F8;
    scTask->msg = &D_GMGR_D00008[D_GMGR_B001A6];
    scTask->flags = OS_SC_SWAPBUFFER | OS_SC_PARALLEL_TASK | OS_SC_NEEDS_RSP | OS_SC_NEEDS_RDP;
    task = &scTask->list;
    task->t.type = M_GFXTASK;
    task->t.flags = 0;
    task->t.ucode_boot = (u64*)D_80019CE0;
    task->t.ucode_boot_size = (u32)D_80019DB0 - (u32)D_80019CE0;
    task->t.ucode_size = SP_UCODE_SIZE;
    task->t.ucode_data_size = SP_UCODE_DATA_SIZE;
    task->t.dram_stack = D_GMGR_B00004;
    task->t.dram_stack_size = SP_DRAM_STACK_SIZE8;
    task->t.data_ptr = (u64*)D_GMGR_B00198[D_GMGR_B001A2];
    task->t.data_size = D_GMGR_B001A8 * sizeof(Gfx);
    task->t.yield_data_ptr = D_GMGR_B00000;
    task->t.yield_data_size = OS_YIELD_DATA_SIZE;
    task->t.ucode = (u64*)func_80019DB0;
    task->t.ucode_data = (u64*)D_800218B0;
    task->t.output_buff = (u64*)D_GMGR_B00154;
    task->t.output_buff_size = (u64*)D_GMGR_B00158;
    uvSc_8022C3C0(0, 0x2B);
    if (D_GMGR_B00358 != NULL) {
        D_GMGR_B00358(D_GMGR_B00170[D_GMGR_B001A6], D_GMGR_D00000);
        osWritebackDCache(D_GMGR_B00170[D_GMGR_B001A6], D_GMGR_B00182 * D_GMGR_B00184 * 2);
    }
    osWritebackDCacheAll();
    osSendMesg(_uvScGetCmdQ(gSchedPtr), scTask, OS_MESG_BLOCK);
    if (D_GMGR_B00364 != 0) {
        D_GMGR_B00368->unk0C(D_GMGR_B00364, 0);
    }
    if (D_GMGR_B001B8 == 0) {
        void* fb;

        if (D_GMGR_B001BC != 0) {
            func_GMGR_00F20(0);
        }
        D_GMGR_B001BC = 1;
        fb = D_GMGR_B00170[D_GMGR_B001A4];
        if (D_GMGR_B0035C != NULL) {
            D_GMGR_B0035C(fb, D_GMGR_D00000);
            osWritebackDCache(fb, D_GMGR_B00182 * D_GMGR_B00184 * 2);
        }
        D_GMGR_B00160[D_GMGR_B001A6] = uvClkGetSec(0x67);
        uvClkReset(0x67);
        uvSc_8022C3C0(0, 0x2A);
        D_GMGR_B001A0 = D_GMGR_B001A2;
        D_GMGR_B001A2++;
        if (D_GMGR_B001A2 >= 2) {
            D_GMGR_B001A2 = 0;
        }
        D_GMGR_B001A4 = D_GMGR_B001A6;
        D_GMGR_B001A6++;
        if (D_GMGR_B001A6 >= D_GMGR_B0016C) {
            D_GMGR_B001A6 = 0;
        }
        D_GMGR_B0017C = D_GMGR_B00170[D_GMGR_B001A6];
        D_GMGR_B0015C = D_GMGR_B00198[D_GMGR_B001A2];
    }
}

void func_GMGR_00F20(u16 arg0) {
    if (arg0 == 0) {
        osRecvMesg(&D_GMGR_B002F8, NULL, OS_MESG_BLOCK);
    }
}

void func_GMGR_00F58(s32 arg0) {
    D_GMGR_B001B8 = arg0;
}

s32 func_GMGR_00F64(void) {
    if ((D_GMGR_B001B0[D_GMGR_B001A0] != 0) && (osRecvMesg(&D_GMGR_B002F8, NULL, OS_MESG_NOBLOCK) == 0)) {
        D_GMGR_B001B0[D_GMGR_B001A0] = 0;
    }
    D_GMGR_B001BC = 1;
    return D_GMGR_B001B0[D_GMGR_B001A0] == 0;
}

void func_GMGR_00FF8(f32 sec) {
    D_GMGR_B001C0 = sec;
}

// Pilotwings 64 uvGfxGetFrameTime
f32 func_GMGR_01004(void) {
    if (D_GMGR_B001C0 > 0.0f) {
        return D_GMGR_B001C0;
    }
    return D_GMGR_B00160[D_GMGR_B001A0];
}

// Pilotwings 64 uvGfxEnableGamma
void func_GMGR_01048(s32 enable) {
    if (enable != FALSE) {
        osViSetSpecialFeatures(OS_VI_GAMMA_ON);
    } else {
        osViSetSpecialFeatures(OS_VI_GAMMA_OFF);
    }
}

void func_GMGR_0107C(f32 r, f32 g, f32 b, f32 a) {
    u8 ri;
    u8 gi;
    u8 bi;
    u8 ai;

    ri = r * 255.0f;
    gi = g * 255.0f;
    bi = b * 255.0f;
    ai = a * 255.0f;
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetPrimColor(D_GMGR_B0015C++, 0, 0, ri, gi, bi, ai);
    gDPSetFillColor(D_GMGR_B0015C++, GPACK_RGBA5551(ri, gi, bi, ai) << 16 | GPACK_RGBA5551(ri, gi, bi, ai));
}

void func_GMGR_01370(s16 r, s16 g, s16 b, s16 a) {
    gDPSetPrimColor(D_GMGR_B0015C++, 0, 0, r, g, b, a);
    gDPSetFillColor(D_GMGR_B0015C++, GPACK_RGBA5551(r, g, b, a) << 16 | GPACK_RGBA5551(r, g, b, a));
}

void func_GMGR_01430(f32 r, f32 g, f32 b, f32 a) {
    gDPSetEnvColor(D_GMGR_B0015C++, (u8)(r * 255.0f), (u8)(g * 255.0f), (u8)(b * 255.0f), (u8)(a * 255.0f));
}

void func_GMGR_016AC(s16 r, s16 g, s16 b, s16 a) {
    gDPSetEnvColor(D_GMGR_B0015C++, r, g, b, a);
}

void func_GMGR_01714(s32 k0, s32 k1, s32 k2, s32 k3, s32 k4, s32 k5) {
    gDPSetConvert(D_GMGR_B0015C++, k0, k1, k2, k3, k4, k5);
}

// Pilotwings 64 uvGfxClearScreen
void func_GMGR_01788(u8 r, u8 g, u8 b) {
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetCycleType(D_GMGR_B0015C++, G_CYC_FILL);
    gDPSetFillColor(D_GMGR_B0015C++, GPACK_RGBA5551(r, g, b, 1) << 16 | GPACK_RGBA5551(r, g, b, 1));
    gDPFillRectangle(D_GMGR_B0015C++, D_GMGR_B00148, D_GMGR_B00184 - D_GMGR_B0014E, D_GMGR_B0014A,
                     D_GMGR_B00184 - D_GMGR_B0014C);
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetCycleType(D_GMGR_B0015C++, G_CYC_2CYCLE);
    gDPSetFillColor(D_GMGR_B0015C++, 0x10001);
}

void func_GMGR_01914(void) {
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetCycleType(D_GMGR_B0015C++, G_CYC_FILL);
    gDPSetFillColor(D_GMGR_B0015C++, 0);
    gDPFillRectangle(D_GMGR_B0015C++, 0, D_GMGR_B00182, 0, D_GMGR_B00184);
    gDPPipeSync(D_GMGR_B0015C++);
    gDPSetCycleType(D_GMGR_B0015C++, G_CYC_2CYCLE);
    gDPSetFillColor(D_GMGR_B0015C++, 0x10001);
}

// Pilotwings 64 uvGfxClipRect
void func_GMGR_019F4(uvGfxViewport* vp, s32 x0, s32 x1, s32 y0, s32 y1) {
    s32 var_a2;
    s32 var_a3;

    vp->x0 = x0;
    vp->x1 = x1;
    vp->y0 = y0;
    vp->y1 = y1;
    if (vp->x0 < 0) {
        vp->x0 = 0;
    } else if (vp->x0 > D_GMGR_B00182) {
        vp->x0 = D_GMGR_B00182;
    }

    if (vp->x1 < 0) {
        vp->x1 = 0;
    } else if (vp->x1 > D_GMGR_B00182) {
        vp->x1 = D_GMGR_B00182;
    }

    if (vp->y1 < 0) {
        vp->y1 = 0;
    } else if (vp->y1 > D_GMGR_B00184) {
        vp->y1 = D_GMGR_B00184;
    }

    if (vp->y0 < 0) {
        vp->y0 = 0;
    } else if (vp->y0 > D_GMGR_B00184) {
        vp->y0 = D_GMGR_B00184;
    }

    vp->unk0 = vp->x0;
    if (vp->unk0 < 0) {
        vp->unk0 = 0;
    }
    vp->unk2 = vp->x1;
    if (vp->unk2 > D_GMGR_B00182 - 1) {
        vp->unk2 = D_GMGR_B00182 - 1;
    }
    vp->unk4 = vp->y0;
    if (vp->unk4 < 0) {
        vp->unk4 = 0;
    }
    vp->unk6 = vp->y1;
    if (vp->unk6 > D_GMGR_B00184 - 1) {
        vp->unk6 = D_GMGR_B00184 - 1;
    }

    var_a2 = vp->unk2 - vp->unk0;
    var_a3 = vp->unk6 - vp->unk4;

    vp->vp.vp.vscale[0] = (var_a2 << 1);
    vp->vp.vp.vscale[1] = (var_a3 << 1);
    vp->vp.vp.vscale[2] = 0x1FF;
    vp->vp.vp.vscale[3] = 0;
    vp->vp.vp.vtrans[0] = (u16)((vp->unk0 + (var_a2 >> 1)) & 0xFFFF) << 2;
    vp->vp.vp.vtrans[1] = (u16)(((D_GMGR_B00184 - vp->unk4) - (var_a3 >> 1)) & 0xFFFF) << 2;
    vp->vp.vp.vtrans[2] = 0x1FF;
    vp->vp.vp.vtrans[3] = 0;
    D_GMGR_B00148 = vp->x0;
    D_GMGR_B0014A = vp->x1;
    D_GMGR_B0014C = vp->y0;
    D_GMGR_B0014E = vp->y1;
}

void func_GMGR_01BD4(s32 x0, s32 x1, s32 y0, s32 y1) {
    uvGfxViewport* vp = &D_GMGR_B00008[D_GMGR_B00190];

    if (D_GMGR_B00190 < 11) {
        func_GMGR_019F4(vp, x0, x1, y0, y1);
        func_GMGR_01C5C(D_GMGR_B00190);
        D_GMGR_B00190++;
    }
}

// Pilotwings 64 uvGfxViewport
void func_GMGR_01C5C(s32 vpId) {
    uvGfxViewport* vp;

    vp = &D_GMGR_B00008[vpId];
    gSPViewport(D_GMGR_B0015C++, OS_PHYSICAL_TO_K0(&vp->vp));
    gDPSetScissor(D_GMGR_B0015C++, G_SC_NON_INTERLACE, vp->x0, D_GMGR_B00184 - vp->y1, vp->x1, D_GMGR_B00184 - vp->y0);
    D_GMGR_B00148 = vp->x0;
    D_GMGR_B0014A = vp->x1;
    D_GMGR_B0014C = vp->y0;
    D_GMGR_B0014E = vp->y1;
}

void func_GMGR_01D94(s16 scale) {
    gSPPerspNormalize(D_GMGR_B0015C++, scale);
}

void func_GMGR_01DC4(void) {
    uvGfxViewport* vp;

    if ((D_GMGR_D00000 != NULL) && (D_GMGR_B0017C != NULL)) {
        vp = &D_GMGR_B00008[D_GMGR_B00190 - 1];
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetRenderMode(D_GMGR_B0015C++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetCycleType(D_GMGR_B0015C++, G_CYC_FILL);
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetFillColor(D_GMGR_B0015C++, GPACK_ZDZ(G_MAXFBZ, 0) << 16 | GPACK_ZDZ(G_MAXFBZ, 0));
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetColorImage(D_GMGR_B0015C++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_GMGR_B00182, osVirtualToPhysical(D_GMGR_D00000));
        gDPPipeSync(D_GMGR_B0015C++);
        gDPFillRectangle(D_GMGR_B0015C++, vp->x0, D_GMGR_B00184 - vp->y1, vp->x1, D_GMGR_B00184 - vp->y0);
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetColorImage(D_GMGR_B0015C++, G_IM_FMT_RGBA, G_IM_SIZ_16b, D_GMGR_B00182, osVirtualToPhysical(D_GMGR_B0017C));
        gDPPipeSync(D_GMGR_B0015C++);
        gDPSetCycleType(D_GMGR_B0015C++, G_CYC_2CYCLE);
        gDPPipeSync(D_GMGR_B0015C++);
    }
}

void* func_GMGR_0204C(void) {
    return D_GMGR_D00000;
}

void* func_GMGR_02058(void) {
    return D_GMGR_B00170[D_GMGR_B001A6];
}

void* func_GMGR_02074(void) {
    return D_GMGR_B00170[D_GMGR_B001A4];
}

// Pilotwings 64 uvGfxWaitForMesg
void func_GMGR_02090(void) {
    if (D_GMGR_B001BC != FALSE) {
        func_GMGR_00F20(0);
        D_GMGR_B001BC = FALSE;
    }
}

// Pilotwings 64 uvCopyFrameBuf
void func_GMGR_020C8(s32 fb_id) {
    u8* src;
    u8* dst;

    if (fb_id >= 0 && fb_id < 2) {
        if (fb_id != 0) {
            src = D_GMGR_B00170[D_GMGR_B001A6];
            dst = D_GMGR_B00170[D_GMGR_B001A4];
        } else {
            src = D_GMGR_B00170[D_GMGR_B001A4];
            dst = D_GMGR_B00170[D_GMGR_B001A6];
        }
        func_GMGR_02090();
        _uvMediaCopy(dst, src, D_GMGR_B00182 * D_GMGR_B00184 * 2);
        osWritebackDCacheAll();
    }
}

void func_GMGR_02198(s32 height) {
    D_GMGR_B00184 = height;
}

void func_GMGR_021A4(s32 width) {
    D_GMGR_B00182 = width;
}

u16 func_GMGR_021B0(void) {
    return D_GMGR_B00184;
}

u16 func_GMGR_021BC(void) {
    return D_GMGR_B00182;
}

void func_GMGR_021C8(void) {
    gSPDisplayList(D_GMGR_B0015C++, D_GMGR_D00018);
}

void func_GMGR_021F4(s32 enable) {
    gDPSetDepthSource(D_GMGR_B0015C++, enable ? G_ZS_PRIM : G_ZS_PIXEL);
}

void func_GMGR_02234(s32 z) {
    gDPSetPrimDepth(D_GMGR_B0015C++, z, 0);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GfxManagerInterface*);
} D_GMGR_D00058 = { 0x98, 0, func_GMGR_00000 };

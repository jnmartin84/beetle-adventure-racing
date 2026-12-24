// uvcont_rom.o: engine controller module (CONT): controller polling, Controller Pak files and
// Rumble Pak. uvIOUpdate, uvControllerCheckInserted, uvControllerGetStick,
// uvControllerButtonCheck, uvControllerGetButton, uvControllerButtonPress and
// uvControllerButtonRelease are Pilotwings 64's src/kernel/controller.c functions of those names;
// the stick correction (func_CONT_00B5C) is the body of its src/kernel/system.c uvReadController
// and the per-controller record its ControllerInfo (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md), grown by Beetle's Controller Pak and Rumble Pak support.
#include "common.h"
#include "macros.h"

#define CONT_MAX 4

// Pilotwings 64 ControllerInfo, reshaped: raw stick bytes in front, u16 buttons, pak state
typedef struct {
    /* 0x00 */ u8 stickX;
    /* 0x01 */ u8 stickY;
    /* 0x04 */ f32 stickAxes[3];
    /* 0x10 */ u16 button;
    /* 0x12 */ u16 prevButton;
    /* 0x14 */ u16 status;  // OSContStatus.status
    /* 0x16 */ u8 pak;      // 1 Controller Pak, 2 Rumble Pak, 4 other device, 8 error
    /* 0x17 */ u8 errno;    // OSContStatus.errno
} ControllerInfo;

// Controller Pak file description returned to callers (func_CONT_00D5C)
typedef struct {
    /* 0x00 */ u32 fileSize;
    /* 0x04 */ u32 gameCode;
    /* 0x08 */ u32 companyCode;
    /* 0x0C */ char extName[5];
    /* 0x11 */ char gameName[17];
} ContPakFile;

// interface table the loader allocates in front of this module (COMM header size 0x70)
typedef struct {
    void* unk00;
    void* unk04;
    void* unk08;
    void* unk0C;
    void* unk10;
    void* unk14;
    void* unk18;
    void* unk1C;
    void* unk20;
    void* unk24;
    void* unk28;
    void* unk2C;
    void* unk30;
    void* unk34;
    void* unk38;
    void* unk3C;
    void* unk40;
    void* unk44;
    void* unk48;
    void* unk4C;
    void* unk50;
    void* unk54;
    void* unk58;
    void* unk5C;
    void* unk60;
    void* unk64;
    void* unk68;
    void* unk6C;
} ContInterface;

extern void func_800019A8(void* iface);
extern void func_800026B0(void* dst, void* src, u32 nbytes); // Pilotwings 64 _uvMediaCopy
extern void func_800031A8(void* ptr);
extern void* _uvMemAllocAlign8(s32 size);
extern u8 func_80005484(OSMesgQueue** mq, OSContStatus** status);
extern s32 D_8002F274;

// the retail library's Rumble Pak object is the 2.0J revision (see the Makefile); its header
// spells start and stop as macros over __osMotorAccess
extern s32 __osMotorAccess(OSPfs* pfs, s32 flag);
#define osMotorStart(x) __osMotorAccess((x), 1)
#define osMotorStop(x) __osMotorAccess((x), 0)

static ControllerInfo D_CONT_B00000[CONT_MAX];
static OSContPad D_CONT_B00060[CONT_MAX];
static OSPfs D_CONT_B00078[CONT_MAX];
static OSPfsState D_CONT_B00218;
static OSContStatus* D_CONT_B00238;
static OSMesgQueue* D_CONT_B0023C;
static OSMesg D_CONT_B00240;
static u8 D_CONT_B00244;
static void (*D_CONT_B00248)(s32 contIdx, u8 connected);
static char D_CONT_B00250[16];
static char D_CONT_B00260[4];
static void (*D_CONT_B00264)(s32 contIdx, u16 prevPak, u8 pak);
static u16 D_CONT_B00268;
static u32 D_CONT_B0026C;
static s32 D_CONT_B00270;

void func_CONT_002B8(void);
s32 uvIOUpdate(void);
s32 uvControllerCheckInserted(s32 contIdx);
f32 uvControllerGetStick(s32 contIdx, s32 axis);
s32 uvControllerButtonCheck(s32 contIdx, s32 mask);
u16 uvControllerGetButton(s32 contIdx);
s32 uvControllerButtonPress(s32 contIdx, s32 mask);
s32 uvControllerButtonRelease(s32 contIdx, s32 mask);
void func_CONT_0072C(s32 contIdx, u16 prevButton, u16 button, f32 x, f32 y);
void func_CONT_00768(s32 contIdx, u16* button, u8* x, u8* y);
void func_CONT_0079C(s32 contIdx, u16 prevButton, u16 button, s8 x, s8 y);
u8 func_CONT_00800(s32 contIdx);
void func_CONT_0081C(void (*cb)(s32, u16, u8));
void func_CONT_00828(void (*cb)(s32, u8));
u8 func_CONT_00834(u8 c);
u8 func_CONT_00974(u8 c);
void func_CONT_009F4(s32 contIdx);
void func_CONT_00A98(s32 contIdx);
void func_CONT_00B5C(s8 stickX, s8 stickY, f32* outX, f32* outY);
s32 func_CONT_00C90(s32 contIdx);
void func_CONT_00D48(s32 companyCode, u32 gameCode);
s32 func_CONT_00D5C(s32 contIdx, s32 fileNo, ContPakFile* out);
s32 func_CONT_00E4C(s32 contIdx, u8* name, u8* ext);
s32 func_CONT_00EF0(s32 contIdx, u8* name, u8* ext, s32 size, s32* fileNo);
s32 func_CONT_00F94(s32 contIdx, s32* maxFiles, s32* usedFiles);
s32 func_CONT_00FDC(s32 contIdx, s32* bytesFree);
s32 func_CONT_01024(s32 contIdx, s32 fileNo, s32 offset, s32 size, u8* data);
s32 func_CONT_01148(s32 contIdx, s32 fileNo, s32 offset, s32 size, u8* data);
s32 func_CONT_011FC(s32 contIdx, s32 fileNo);
void func_CONT_0128C(s32 contIdx);
void func_CONT_013E8(char* dst, u8* src, s32 n);
void func_CONT_01478(char* dst, u8* src, s32 n);
void func_CONT_01518(s32 contIdx);
s32 func_CONT_01520(s32 contIdx);
s32 func_CONT_015D8(s32 contIdx);
s32 func_CONT_01658(s32 contIdx);
void func_CONT_01720(void);
void func_CONT_01760(s32 contIdx);
void func_CONT_0183C(s32 contIdx);

void func_CONT_00000(ContInterface* iface) {
    s32 i;

    func_800019A8(iface);
    iface->unk04 = uvIOUpdate;
    iface->unk08 = uvControllerCheckInserted;
    iface->unk0C = uvControllerGetStick;
    iface->unk10 = uvControllerButtonCheck;
    iface->unk14 = uvControllerGetButton;
    iface->unk18 = uvControllerButtonPress;
    iface->unk1C = uvControllerButtonRelease;
    iface->unk20 = func_CONT_0072C;
    iface->unk24 = func_CONT_00768;
    iface->unk00 = func_CONT_002B8;
    iface->unk28 = func_CONT_0079C;
    iface->unk50 = func_CONT_00FDC;
    iface->unk2C = func_CONT_00800;
    iface->unk54 = func_CONT_01024;
    iface->unk30 = func_CONT_0081C;
    iface->unk58 = func_CONT_01148;
    iface->unk34 = func_CONT_00828;
    iface->unk5C = func_CONT_011FC;
    iface->unk38 = func_CONT_00C90;
    iface->unk60 = func_CONT_01520;
    iface->unk3C = func_CONT_00D48;
    iface->unk64 = func_CONT_015D8;
    iface->unk40 = func_CONT_00D5C;
    iface->unk68 = func_CONT_01658;
    iface->unk44 = func_CONT_00E4C;
    iface->unk6C = func_CONT_01720;
    iface->unk48 = func_CONT_00EF0;
    iface->unk4C = func_CONT_00F94;
    // IDO's assembler breaks scheduling ties by source line: the boot controller setup call
    // carries the line of the first table store (the recipe of uvcolor_rom.c and uvfmtx_rom.c)
#line 139
    D_CONT_B00244 = func_80005484(&D_CONT_B0023C, &D_CONT_B00238);
#line 172
    osContStartQuery(D_CONT_B0023C);
    osRecvMesg(D_CONT_B0023C, &D_CONT_B00240, OS_MESG_BLOCK);
    osContGetQuery(D_CONT_B00238);
    for (i = 0; i < CONT_MAX; i++) {
        if (D_CONT_B00238[i].errno == 0) {
            D_CONT_B00244 |= 1 << i;
        } else {
            D_CONT_B00244 &= ~(1 << i);
            D_CONT_B00000[i].pak = 0;
            continue;
        }
        D_CONT_B00270 = i;
        func_CONT_009F4(i);
        if (D_CONT_B00238[i].status & CONT_CARD_ON) {
            func_CONT_0128C(i);
            func_CONT_01760(i);
        }
    }
    osContSetCh(CONT_MAX);
}

void func_CONT_002B8(void) {
    func_CONT_01720();
}

s32 uvIOUpdate(void) {
    static s32 D_CONT_D00000 = 0; // frames until the next status query
    s32 i;
    s32 prevPak;

    if (osContStartReadData(D_CONT_B0023C) != 0) {
        return 1;
    }
    osRecvMesg(D_CONT_B0023C, &D_CONT_B00240, OS_MESG_BLOCK);
    osContGetReadData(D_CONT_B00060);
    if (--D_CONT_D00000 < 0 || D_8002F274 != 0) {
        osContStartQuery(D_CONT_B0023C);
        osRecvMesg(D_CONT_B0023C, &D_CONT_B00240, OS_MESG_BLOCK);
        osContGetQuery(D_CONT_B00238);
        D_CONT_D00000 = 30;
    }
    if (D_8002F274 != 0) {
        func_CONT_01720();
    }
    for (i = 0; i < D_CONT_B00270 + 1; i++) {
        if (D_CONT_B00238[i].errno != D_CONT_B00000[i].errno) {
            if (D_CONT_B00238[i].errno == 0) {
                D_CONT_B00244 |= 1 << i;
                func_CONT_009F4(i);
                func_CONT_0128C(i);
                func_CONT_01760(i);
            } else {
                D_CONT_B00244 &= ~(1 << i);
                D_CONT_B00000[i].pak = 0;
            }
            if (D_CONT_B00248 != NULL) {
                D_CONT_B00248(i, (D_CONT_B00244 >> i) & 1);
            }
            D_CONT_B00000[i].errno = D_CONT_B00238[i].errno;
        }
        if (!((D_CONT_B00244 >> i) & 1)) {
            continue;
        }
        if (D_CONT_B00238[i].status != D_CONT_B00000[i].status) {
            prevPak = D_CONT_B00000[i].pak;
            switch (D_CONT_B00238[i].status) {
                case CONT_CARD_ON:
                    func_CONT_0128C(i);
                    func_CONT_01760(i);
                    if (D_CONT_B00264 != NULL) {
                        D_CONT_B00264(i, prevPak, D_CONT_B00000[i].pak);
                    }
                    break;
                case CONT_CARD_PULL:
                    D_CONT_B00000[i].pak = 0;
                    if (D_CONT_B00264 != NULL) {
                        D_CONT_B00264(i, prevPak, 0);
                    }
                    break;
            }
        }
        func_CONT_00A98(i);
        if (!(D_CONT_B00238[i].type & CONT_JOYPORT)) {
            continue;
        }
        if (!(D_CONT_B00238[i].status & CONT_CARD_ON)) {
            continue;
        }
        if (D_CONT_B00000[i].pak && !(D_CONT_B00000[i].pak & 8)) {
            if (D_CONT_B00000[i].pak & 1) {
                func_CONT_01518(i);
            }
            if (D_CONT_B00000[i].pak & 2) {
                func_CONT_0183C(i);
            }
        }
    }
    return 1;
}

s32 uvControllerCheckInserted(s32 contIdx) {
    return (D_CONT_B00244 >> contIdx) & 1;
}

f32 uvControllerGetStick(s32 contIdx, s32 axis) {
    return D_CONT_B00000[contIdx].stickAxes[axis];
}

s32 uvControllerButtonCheck(s32 contIdx, s32 mask) {
    return (D_CONT_B00000[contIdx].button & mask) ? 1 : 0;
}

u16 uvControllerGetButton(s32 contIdx) {
    return D_CONT_B00000[contIdx].button;
}

s32 uvControllerButtonPress(s32 contIdx, s32 mask) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    if ((info->button & mask) && !(info->prevButton & mask)) {
        return 1;
    }
    return 0;
}

s32 uvControllerButtonRelease(s32 contIdx, s32 mask) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    if (!(info->button & mask) && (info->prevButton & mask)) {
        return 1;
    }
    return 0;
}

void func_CONT_0072C(s32 contIdx, u16 prevButton, u16 button, f32 x, f32 y) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    info->prevButton = prevButton;
    info->button = button;
    info->stickAxes[0] = x;
    info->stickAxes[1] = y;
}

void func_CONT_00768(s32 contIdx, u16* button, u8* x, u8* y) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    *x = info->stickX;
    *y = info->stickY;
    *button = info->button;
}

void func_CONT_0079C(s32 contIdx, u16 prevButton, u16 button, s8 x, s8 y) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    info->prevButton = prevButton;
    info->button = button;
    func_CONT_00B5C(x, y, &info->stickAxes[0], &info->stickAxes[1]);
}

u8 func_CONT_00800(s32 contIdx) {
    return D_CONT_B00000[contIdx].pak;
}

void func_CONT_0081C(void (*cb)(s32, u16, u8)) {
    D_CONT_B00264 = cb;
}

void func_CONT_00828(void (*cb)(s32, u8)) {
    D_CONT_B00248 = cb;
}

static u8 D_CONT_D00004[] = { '!', '"', '#', '\'', '*', '+', ',', '-', '.', '/', ':', '=', '?', '@' };

// ASCII to the Controller Pak character code
u8 func_CONT_00834(u8 c) {
    s32 i;

    if (c < ' ') {
        return 0;
    }
    if (c == ' ') {
        return 15;
    }
    if (c < '0') {
        for (i = 0; i < ARRAY_COUNT(D_CONT_D00004); i++) {
            if (c == D_CONT_D00004[i]) {
                return D_CONT_D00004[i] + 0x34;
            }
        }
        return ' ';
    }
    if (c <= '9') {
        return c - 0x20;
    }
    if (c <= 'Z') {
        return c - 0x27;
    }
    return 0x3B;
}

// Controller Pak character code to ASCII
u8 func_CONT_00974(u8 c) {
    if (c < 15) {
        return '-';
    }
    if (c == 15) {
        return ' ';
    }
    if (c < 0x1A) {
        return c + 0x20;
    }
    if (c < 0x34) {
        return c + 0x27;
    }
    if (c < 0x42) {
        return D_CONT_D00004[c - 0x34];
    }
    return '-';
}

void func_CONT_009F4(s32 contIdx) {
    s32 i;

    for (i = 0; i < 3; i++) {
        D_CONT_B00000[contIdx].stickAxes[i] = 0.0f;
    }
    D_CONT_B00000[contIdx].button = 0;
    D_CONT_B00000[contIdx].prevButton = 0;
    D_CONT_B00000[contIdx].pak = 0;
    D_CONT_B00000[contIdx].status = D_CONT_B00238[contIdx].status;
    D_CONT_B00000[contIdx].errno = D_CONT_B00238[contIdx].errno;
    D_CONT_B00060[contIdx].button = 0;
    D_CONT_B00060[contIdx].stick_x = 0;
    D_CONT_B00060[contIdx].stick_y = 0;
    D_CONT_B00060[contIdx].errno = 0;
}

void func_CONT_00A98(s32 contIdx) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    func_CONT_00B5C(D_CONT_B00060[contIdx].stick_x, D_CONT_B00060[contIdx].stick_y, &info->stickAxes[0],
                    &info->stickAxes[1]);
    info->prevButton = info->button;
    info->button = D_CONT_B00060[contIdx].button;
    info->stickX = D_CONT_B00060[contIdx].stick_x;
    info->stickY = D_CONT_B00060[contIdx].stick_y;
    info->status = D_CONT_B00238[contIdx].status;
    info->errno = D_CONT_B00238[contIdx].errno;
}

void func_CONT_00B5C(s8 stickX, s8 stickY, f32* outX, f32* outY) {
    if (stickX < 0) {
        if (stickX < -68) {
            stickX = -68;
        } else if (stickX > -7) {
            stickX = -7;
        }
        *outX = (f32)(stickX + 7) / 61.0f;
    } else {
        if (stickX > 68) {
            stickX = 68;
        } else if (stickX < 7) {
            stickX = 7;
        }
        *outX = (f32)(stickX - 7) / 61.0f;
    }

    if (stickY < 0) {
        if (stickY < -70) {
            stickY = -70;
        } else if (stickY > -7) {
            stickY = -7;
        }
        *outY = (f32)(stickY + 7) / 63.0f;
    } else {
        if (stickY > 70) {
            stickY = 70;
        } else if (stickY < 7) {
            stickY = 7;
        }
        *outY = (f32)(stickY - 7) / 63.0f;
    }
}

s32 func_CONT_00C90(s32 contIdx) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    if (!(info->pak & 1)) {
        return 0;
    }
    osPfsInitPak(D_CONT_B0023C, &D_CONT_B00078[contIdx], contIdx);
    if (osPfsRepairId(&D_CONT_B00078[contIdx]) == 0) {
        osPfsInitPak(D_CONT_B0023C, &D_CONT_B00078[contIdx], contIdx);
        info->pak = 1;
        return 1;
    }
    return 0;
}

void func_CONT_00D48(s32 companyCode, u32 gameCode) {
    D_CONT_B00268 = companyCode;
    D_CONT_B0026C = gameCode;
}

s32 func_CONT_00D5C(s32 contIdx, s32 fileNo, ContPakFile* out) {
    if (!(D_CONT_B00000[contIdx].pak & 1)) {
        return 0;
    }
    if (D_CONT_B00000[contIdx].pak & 8) {
        return 0;
    }
    if (osPfsFileState(&D_CONT_B00078[contIdx], fileNo, &D_CONT_B00218) == 0) {
        out->companyCode = D_CONT_B00218.company_code;
        out->gameCode = D_CONT_B00218.game_code;
        out->fileSize = D_CONT_B00218.file_size;
        func_CONT_01478(out->gameName, (u8*)D_CONT_B00218.game_name, 16);
        func_CONT_01478(out->extName, (u8*)D_CONT_B00218.ext_name, 4);
        out->gameName[16] = 0;
        out->extName[4] = 0;
        return 1;
    }
    return 0;
}

s32 func_CONT_00E4C(s32 contIdx, u8* name, u8* ext) {
    s32 fileNo;

    func_CONT_013E8(D_CONT_B00250, name, 16);
    func_CONT_013E8(D_CONT_B00260, ext, 4);
    if (osPfsFindFile(&D_CONT_B00078[contIdx], D_CONT_B00268, D_CONT_B0026C, (u8*)D_CONT_B00250,
                      (u8*)D_CONT_B00260, &fileNo) == 0) {
        return fileNo;
    }
    return -1;
}

s32 func_CONT_00EF0(s32 contIdx, u8* name, u8* ext, s32 size, s32* fileNo) {
    func_CONT_013E8(D_CONT_B00250, name, 16);
    func_CONT_013E8(D_CONT_B00260, ext, 4);
    return osPfsAllocateFile(&D_CONT_B00078[contIdx], D_CONT_B00268, D_CONT_B0026C, (u8*)D_CONT_B00250,
                             (u8*)D_CONT_B00260, size, fileNo);
}

s32 func_CONT_00F94(s32 contIdx, s32* maxFiles, s32* usedFiles) {
    if (osPfsNumFiles(&D_CONT_B00078[contIdx], maxFiles, usedFiles) == 0) {
        return 1;
    }
    return 0;
}

s32 func_CONT_00FDC(s32 contIdx, s32* bytesFree) {
    if (osPfsFreeBlocks(&D_CONT_B00078[contIdx], bytesFree) == 0) {
        return 1;
    }
    return 0;
}

s32 func_CONT_01024(s32 contIdx, s32 fileNo, s32 offset, s32 size, u8* data) {
    s32 alignedSize;
    s32 ret;
    u8* buf;

    if (size % 32) {
        alignedSize = (size / 32) * 32 + 32;
    } else {
        alignedSize = size;
    }
    offset = (offset / 32) * 32;
    if (alignedSize != size) {
        buf = _uvMemAllocAlign8(alignedSize);
    } else {
        buf = data;
    }
    ret = osPfsReadWriteFile(&D_CONT_B00078[contIdx], fileNo, PFS_READ, offset, size, buf);
    if (ret == 0 && buf != NULL && alignedSize != size) {
        func_800026B0(data, buf, size);
    }
    if (alignedSize != size && buf != NULL) {
        func_800031A8(buf);
    }
    return ret;
}

s32 func_CONT_01148(s32 contIdx, s32 fileNo, s32 offset, s32 size, u8* data) {
    if (size % 32) {
        size = (size / 32) * 32 + 32;
    }
    offset = (offset / 32) * 32;
    return osPfsReadWriteFile(&D_CONT_B00078[contIdx], fileNo, PFS_WRITE, offset, size, data);
}

s32 func_CONT_011FC(s32 contIdx, s32 fileNo) {
    ContPakFile file;

    if (func_CONT_00D5C(contIdx, fileNo, &file) == 0) {
        return 0;
    }
    if (osPfsDeleteFile(&D_CONT_B00078[contIdx], D_CONT_B00218.company_code, D_CONT_B00218.game_code,
                        (u8*)D_CONT_B00218.game_name, (u8*)D_CONT_B00218.ext_name) == 0) {
        return 1;
    }
    return 0;
}

void func_CONT_0128C(s32 contIdx) {
    osContStartQuery(D_CONT_B0023C);
    osRecvMesg(D_CONT_B0023C, &D_CONT_B00240, OS_MESG_BLOCK);
    osContGetQuery(D_CONT_B00238);
    switch (osPfsInitPak(D_CONT_B0023C, &D_CONT_B00078[contIdx], contIdx)) {
        case 0:
            D_CONT_B00000[contIdx].pak = 1;
            break;
        case PFS_ERR_NOPACK:
            D_CONT_B00000[contIdx].pak = 0;
            break;
        case PFS_ERR_DEVICE:
            D_CONT_B00000[contIdx].pak = 4;
            break;
        case PFS_ERR_ID_FATAL:
            D_CONT_B00000[contIdx].pak = 9;
            break;
        case PFS_ERR_CONTRFAIL:
            D_CONT_B00000[contIdx].pak = 0x20;
            break;
        case PFS_ERR_NEW_PACK:
            D_CONT_B00000[contIdx].pak = 0x11;
            break;
    }
}

void func_CONT_013E8(char* dst, u8* src, s32 n) {
    s32 i;
    s32 end = 0;

    for (i = 0; i < n; i++) {
        if (src[i] == 0) {
            end = 1;
        }
        if (end) {
            dst[i] = 0;
        } else {
            dst[i] = func_CONT_00834(src[i]);
        }
    }
}

void func_CONT_01478(char* dst, u8* src, s32 n) {
    s32 i;
    s32 end = 0;

    for (i = 0; i < n; i++) {
        if (src[i] == 0) {
            end = 1;
        }
        if (end) {
            dst[i] = 0;
        } else {
            dst[i] = func_CONT_00974(src[i]);
        }
    }
    dst[n] = 0;
}

void func_CONT_01518(s32 contIdx) {
}

s32 func_CONT_01520(s32 contIdx) {
    if (!(D_CONT_B00000[contIdx].pak & 2)) {
        return 0;
    }
    if (D_CONT_B00000[contIdx].pak & 8) {
        return 0;
    }
    if (D_8002F274 != 0) {
        return 0;
    }
    if (osMotorStart(&D_CONT_B00078[contIdx]) == 0) {
        return 1;
    }
    D_CONT_B00000[contIdx].pak |= 8;
    return 0;
}

s32 func_CONT_015D8(s32 contIdx) {
    if (!(D_CONT_B00000[contIdx].pak & 2)) {
        return 0;
    }
    if (D_CONT_B00000[contIdx].pak & 8) {
        return 0;
    }
    osMotorStop(&D_CONT_B00078[contIdx]);
    return 1;
}

s32 func_CONT_01658(s32 contIdx) {
    OSPfs* pfs;

    if (!(D_CONT_B00000[contIdx].pak & 2)) {
        return 0;
    }
    pfs = &D_CONT_B00078[contIdx];
    osPfsInitPak(D_CONT_B0023C, pfs, contIdx);
    osMotorInit(D_CONT_B0023C, pfs, contIdx);
    osMotorStop(pfs);
    osMotorStop(pfs);
    osMotorStop(pfs);
    osMotorStop(pfs);
    return 1;
}

void func_CONT_01720(void) {
    s32 i;

    for (i = 0; i < CONT_MAX; i++) {
        func_CONT_01658(i);
    }
}

void func_CONT_01760(s32 contIdx) {
    ControllerInfo* info = &D_CONT_B00000[contIdx];

    if (!(info->pak & 1) || (info->pak & 8)) {
        switch (osMotorInit(D_CONT_B0023C, &D_CONT_B00078[contIdx], contIdx)) {
            case 0:
                info->pak = 2;
                break;
            case PFS_ERR_NOPACK:
                info->pak = 0;
                break;
            case PFS_ERR_DEVICE:
                if (!(info->pak & 1)) {
                    info->pak = 4;
                }
                break;
            case PFS_ERR_CONTRFAIL:
                info->pak = 10;
                break;
        }
    }
}

void func_CONT_0183C(s32 contIdx) {
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(ContInterface*);
} D_CONT_D00014 = { 0x70, 0, func_CONT_00000 };

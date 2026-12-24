// filerom.o: read-only "files" (TED edits, AI paths, replays) stored in ROM as 'UVRW' entries (filr)
#include "common.h"
#include "kernel.h"

typedef struct {
    void (*unload)(void);
    s32 (*unk04)(s32, s32, s32);
    s32 (*read)(s32 fd, u8 *dst, s32 size);
    s32 (*open)(char *path, s32, s32);
    s32 (*close)(s32 fd);
} FileromInterface;

typedef struct {
    s32 kind; // index into D_filr_D00000 (file name extension)
    u32 tag;  // four characters after the last '/'
    s32 idx;  // 'UVRW' file table index
} RomFile;

// interface table of uvufileld_rom.o (UVRW)
typedef struct {
    void *unk00[0xC / 4];
    void (*setRomOffsetMode)(s32 on);
} UfileLoaderInterface;

// interface table of uvstring_rom.o (STRG)
typedef struct {
    void *unk00[0xC / 4];
    s32 (*unkC)(char *a, char *b);
} StrgInterface;

extern StrgInterface *D_80025C18; // uvstring_rom.o

static s32 D_filr_B00000;
static u8 *D_filr_B00004; // ROM address of the open file
static s32 D_filr_B00008;
static s32 D_filr_B0000C; // read offset in the file
static struct {
    s32 size;
    s32 pos;
    u8 buf[0x1000];
} D_filr_B00010;

char *D_filr_D00000[3] = { "TED", "AIPATH", "REPLAY" };

RomFile D_filr_D0000C[23] = {
    { 0, 'ENGL', 6 },    { 0, 'ALPS', 2 },    { 0, 'DSRT', 4 },    { 0, 'JUNG', 8 },
    { 0, 'WKWD', 0x15 }, { 0, 'TRK6', 0x13 }, { 0, 'TRK7', 0x14 }, { 0, 'MLT1', 9 },
    { 0, 'MLT2', 0xA },  { 0, 'MLT3', 0xB },  { 0, 'MLT4', 0xC },  { 0, 'MLT5', 0xD },
    { 0, 'MLT6', 0xE },  { 0, 'MLT7', 0xF },  { 0, 'MLT8', 0x10 }, { 0, 'MLT9', 0x11 },
    { 1, 'ENGL', 5 },    { 2, 'ENGL', 0x17 }, { 2, 'ALPS', 1 },    { 2, 'DSRT', 3 },
    { 2, 'JUNG', 7 },    { 2, 'WKWD', 0x18 }, { 2, 'TRK6', 0x12 },
};

void func_filr_00060(void);
s32 func_filr_00068(s32 arg0, s32 arg1, s32 arg2);
s32 func_filr_0007C(s32 fd, u8 *dst, s32 size);
u8 *func_filr_00230(u8 *str, u8 c);
s32 func_filr_00270(char *path);
s32 func_filr_00308(char *path);
s32 func_filr_00364(char *path, s32 arg1, s32 arg2);
s32 func_filr_00494(s32 fd);

void func_filr_00000(FileromInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_filr_00060;
    iface->unk04 = func_filr_00068;
    iface->read = func_filr_0007C;
    iface->open = func_filr_00364;
    iface->close = func_filr_00494;
}

void func_filr_00060(void) {
}

s32 func_filr_00068(s32 arg0, s32 arg1, s32 arg2) {
    return 0;
}

s32 func_filr_0007C(s32 fd, u8 *dst, s32 size) {
    s32 n;
    s32 rem;

    n = 0;
    if (D_filr_B00004 == NULL) {
        return 0;
    }
    if (D_filr_B00010.size != 0) {
        if (D_filr_B00010.size - D_filr_B00010.pos > size) {
            n = size;
        } else {
            n = D_filr_B00010.size - D_filr_B00010.pos;
        }
        _uvMediaCopy(dst, &D_filr_B00010.buf[D_filr_B00010.pos], n);
        D_filr_B00010.pos += n;
    }
    if (n == size) {
        return 0;
    }
    if (D_filr_B00010.size != 0 && D_filr_B00010.size != D_filr_B00010.pos) {
        return 1;
    }
    while (n < size) {
        rem = size - n;
        if (rem > 0x1000) {
            _uvMediaCopy(dst + n, D_filr_B00004 + D_filr_B0000C, 0x1000);
            n += 0x1000;
            D_filr_B0000C += 0x1000;
        } else {
            _uvMediaCopy(D_filr_B00010.buf, D_filr_B00004 + D_filr_B0000C, 0x1000);
            D_filr_B00010.pos = size - n;
            D_filr_B0000C += 0x1000;
            D_filr_B00010.size = 0x1000;
            if (D_filr_B00010.pos > D_filr_B00010.size) {
                return 1;
            }
            _uvMediaCopy(dst + n, D_filr_B00010.buf, D_filr_B00010.pos);
            n += D_filr_B00010.pos;
        }
    }
    return 0;
}

u8 *func_filr_00230(u8 *str, u8 c) {
    u8 *p;
    s32 i;
    s32 ch;

    p = str;
    i = 0;
    ch = str[0];
    while (ch != 0) {
        if (c - ch == 0) {
            p = &str[i + 1];
        }
        i++;
        ch = str[i];
    }
    return p;
}

s32 func_filr_00270(char *path) {
    char *ext;
    s32 i;

    ext = (char *)func_filr_00230((u8 *)path, '.');
    for (i = 0; i < 3; i++) {
        if (D_80025C18->unkC(D_filr_D00000[i], ext) == 0) {
            return i;
        }
    }
    return -1;
}

s32 func_filr_00308(char *path) {
    u8 *p;

    p = func_filr_00230((u8 *)path, '/');
    if (p[4] != '.') {
        return -1;
    }
    return (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

s32 func_filr_00364(char *path, s32 arg1, s32 arg2) {
    s32 i;
    s32 tag;
    s32 kind;
    RomFile *f;
    s32 n;
    s32 *pidx;

    if (D_filr_B00004 != NULL) {
        return -1;
    }
    kind = func_filr_00270(path);
    tag = func_filr_00308(path);
    n = 23;
    pidx = &D_filr_B00008;
    D_filr_B00008 = -1;
    for (i = 0, f = D_filr_D0000C; i < n; i++, f++) {
        if (kind == f->kind && tag == f->tag) {
            *pidx = f->idx;
            break;
        }
    }
    if (D_filr_B00008 == -1) {
        return -1;
    }
    ((UfileLoaderInterface *)uvModuleGet('UVRW'))->setRomOffsetMode(1);
    D_filr_B00004 = uvFtAcquire('UVRW', D_filr_B00008);
    uvModuleRelease('UVRW');
    D_filr_B00010.size = 0;
    D_filr_B00010.pos = 0;
    D_filr_B0000C = 0;
    if (D_filr_B00004 == NULL) {
        return -1;
    }
    return 0;
}

s32 func_filr_00494(s32 fd) {
    if (D_filr_B00004 == NULL) {
        return -1;
    }
    D_filr_B00004 = NULL;
    return 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FileromInterface *);
} D_filr_D00120 = { 0x14, 0, func_filr_00000 };

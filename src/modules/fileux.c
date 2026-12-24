// fileux.o: files on the development host, read and written through the host I/O channel in
// 256-byte packets (filu). The host write and read calls are empty stubs in the retail build.
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

extern void osSyncPrintf(const char *fmt, ...);

typedef struct {
    s32 count; // bytes in buf
    s32 pos;   // read position in buf
    s32 mode;  // 0 writing, 1 reading
    u8 buf[0x100];
} HostFile; // size = 0x10C

typedef struct {
    void (*unload)(void);
    s32 (*write)(s32 fd, u8 *src, s32 nbytes);
    s32 (*read)(s32 fd, u8 *dst, s32 nbytes);
    s32 (*open)(char *path, s32 mask, s32 cmask);
    s32 (*close)(s32 fd);
} FileuxInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x74 / 4];
    void (*unk74)(void);
} GmgrInterface;

extern GmgrInterface *D_80025C08; // uvgfxmgr_rom.o

static s32 D_filu_B00000[2];
static u8 D_filu_B00008[0x200];
static HostFile *D_filu_B00208[20];

void func_filu_00060(void);
s32 func_filu_0014C(s32 cmd, ...);
s32 func_filu_005A0(s32 fd, u8 *src, s32 nbytes);
s32 func_filu_00768(s32 fd, u8 *dst, s32 nbytes);
s32 func_filu_00970(char *path, s32 mask, s32 cmask);
s32 func_filu_009EC(s32 fd);

void func_filu_00000(FileuxInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_filu_00060;
    iface->write = func_filu_005A0;
    iface->read = func_filu_00768;
    iface->open = func_filu_00970;
    iface->close = func_filu_009EC;
}

void func_filu_00060(void) {
}

void func_filu_00068(void) {
}

s32 func_filu_00070(char *s) {
    s32 n;

    n = 0;
    while (s[n] != 0) {
        n++;
    }
    return n;
}

void func_filu_000A0(u8 **dst, void *src, s32 n) {
    s32 i;
    u8 *s = src;

    for (i = 0; i < n; i++) {
        (*dst)[i] = s[i];
    }
    *dst += n;
}

void func_filu_00138(u8 *buf, s32 n) {
}

s32 func_filu_00144(void) {
    return 1;
}

// Host command: sends one 256-byte packet (the command word, then its arguments) and reads the
// host's reply. The debug prints of the development build are dead here, but several sat under
// real conditions whose tests the optimiser deletes only after the decisions they shaped: the
// test on i after the synchronisation loop gives both loop exits one block (one store of i), the
// inner test in case 'R' keeps the `flag` branch with an empty arm, and the empty test on name
// in case 'O' gives name a third reference (round 16).
s32 func_filu_0014C(s32 cmd, ...) {
    u8 buf[0x100];
    u8 *p;
    char *name;
    u8 *data;
    s32 fd;
    s32 i;
    s32 ret; // the path pointer, then its length, then the host's reply
    s32 mask;
    s32 pad40; // a frame word the ROM has, not yet explained
    s32 nbytes;
    s32 offset;
    s32 whence;
    s32 flag;
    s32 n;
    va_list ap;

    D_80025C08->unk74();
    p = buf;
    for (i = 0; i < 0x100; i++) {
        buf[i] = i;
    }
    func_filu_00138(buf, 0x100);
    if (!func_filu_00144()) {
        return -1;
    }
    for (i = 0; i < 0x100; i++) {
        if (D_filu_B00008[i] != 0xFF - i) {
            break;
        }
    }
    if (i < 0x100) {
        if (0) {
            for (i = 0; i < 0x100; i++) {
                osSyncPrintf(" %02x", D_filu_B00008[i]);
            }
            osSyncPrintf("\n");
            osSyncPrintf("=================================================================\n");
        }
    } else {
        if (0) {
            osSyncPrintf("all synced up\n");
        }
    }
    _uvMediaCopy(buf, &cmd, 4);
    p += 4;
    va_start(ap, cmd);
    switch (cmd) {
        case 'O':
            // ret carries the path into func_filu_00070 (its a0 argument hint is what puts
            // every case's reply in a0) and is then reused, so the copy in name survives
            ret = va_arg(ap, s32);
            mask = va_arg(ap, s32);
            name = (char *)ret;
            if (name) {
            }
            ret = func_filu_00070(name);
            func_filu_000A0(&p, name, ret);
            *p = 0;
            p++;
            func_filu_000A0(&p, &mask, 4);
            if (mask & 0x100) {
                i = va_arg(ap, s32);
                func_filu_000A0(&p, &i, 4);
            } else {
                i = 0;
            }
            if (0) {
                osSyncPrintf("requesting open [%s] mask [0x%x] cmask [0x%x]\n", name, mask, i);
            }
            func_filu_00138(buf, 0x100);
            func_filu_00144();
            if (0) {
                osSyncPrintf("result fd = %d\n", *(s32 *)D_filu_B00008);
            }
            ret = *(s32 *)D_filu_B00008;
            return ret;
        case 'R':
            fd = va_arg(ap, s32);
            data = va_arg(ap, u8 *);
            nbytes = va_arg(ap, s32);
            flag = va_arg(ap, s32);
            if (0) {
                osSyncPrintf("requesting read fd: %d buf: 0x%x  nbytes: %d\n", fd, data, nbytes);
            }
            func_filu_000A0(&p, &fd, 4);
            func_filu_000A0(&p, &nbytes, 4);
            func_filu_00138(buf, 0x100);
            func_filu_00144();
            if (flag) {
                if (nbytes) {
                    if (0) {
                        osSyncPrintf("number of bytes read by host: %d\n", *(s32 *)D_filu_B00008);
                    }
                }
            }
            if (0) {
                osSyncPrintf("send acknowledge to host\n");
            }
            buf[0] = 6;
            func_filu_00138(buf, 0x100);
            for (i = 0; i < nbytes; i += n) {
                if (nbytes - i < 0x100) {
                    n = nbytes - i;
                } else {
                    n = 0x100;
                }
                func_filu_00144();
                if (0) {
                    osSyncPrintf("reading %d bytes at offset %d\n", n, i);
                }
                _uvMediaCopy(data + i, D_filu_B00008, n);
            }
            return nbytes;
        case 'W':
            fd = va_arg(ap, s32);
            data = va_arg(ap, u8 *);
            nbytes = va_arg(ap, s32);
            if (0) {
                osSyncPrintf("requesting write of fd: %d  buf: 0x%x nbytes:%d\n", fd, data, nbytes);
            }
            func_filu_000A0(&p, &fd, 4);
            func_filu_000A0(&p, &nbytes, 4);
            func_filu_00138(buf, 0x100);
            func_filu_00144();
            i = nbytes;
            if (nbytes & 7) {
                i = nbytes - nbytes % 8 + 8;
            }
            if (0) {
                osSyncPrintf("sending buffer with %d bytes\n", i);
            }
            func_filu_00138(data, i);
            func_filu_00144();
            ret = *(s32 *)D_filu_B00008;
            return ret;
        case 'C':
            fd = va_arg(ap, s32);
            if (0) {
                osSyncPrintf("requesting close of fd: %d\n", fd);
            }
            func_filu_000A0(&p, &fd, 4);
            func_filu_00138(buf, 0x100);
            func_filu_00144();
            ret = *(s32 *)D_filu_B00008;
            return ret;
        case 'L':
            fd = va_arg(ap, s32);
            offset = va_arg(ap, s32);
            whence = va_arg(ap, s32);
            if (0) {
                osSyncPrintf("requesting lseek fd: %d  offs: %d  whence: %d\n", fd, offset, whence);
            }
            func_filu_000A0(&p, &fd, 4);
            func_filu_000A0(&p, &offset, 4);
            func_filu_000A0(&p, &whence, 4);
            func_filu_00138(buf, 0x100);
            func_filu_00144();
            ret = *(s32 *)D_filu_B00008;
            return ret;
    }
    return -1;
}

s32 func_filu_005A0(s32 fd, u8 *src, s32 nbytes) {
    s32 n;
    HostFile *f;
    s32 rem;

    n = 0;
    if (fd < 20 && fd >= 0) {
        f = D_filu_B00208[fd];
    } else {
        f = NULL;
    }
    if (f != NULL && (f->count == 0 || f->mode == 0)) {
        f->mode = 0;
        if (f->count > 0) {
            if (0x100 - f->count < nbytes) {
                n = 0x100 - f->count;
            } else {
                n = nbytes;
            }
            _uvMediaCopy(f->buf + f->count, src, n);
            f->count += n;
            if (f->count == 0x100) {
                func_filu_0014C('W', fd, f->buf, 0x100);
                f->count = 0;
            }
        }
        if (n == nbytes) {
            return 0;
        }
        if (f->count != 0) {
            return 1;
        }
        while (n < nbytes) {
            if (nbytes - n > 0x100) {
                n += func_filu_0014C('W', fd, src + n, 0x100);
            } else {
                _uvMediaCopy(f->buf, src + n, nbytes - n);
                f->count = nbytes - n;
                n = nbytes;
            }
        }
    } else {
        while (n < nbytes) {
            rem = nbytes - n;
            n += func_filu_0014C('W', fd, src + n, (rem < 0x100) ? rem : 0x100);
        }
        if (n != nbytes) {
            return 1;
        }
    }
    return 0;
}

s32 func_filu_00768(s32 fd, u8 *dst, s32 nbytes) {
    s32 n;
    HostFile *f;
    s32 rem;

    n = 0;
    if (fd < 20 && fd >= 0) {
        f = D_filu_B00208[fd];
    } else {
        f = NULL;
    }
    if (f != NULL && (f->count == 0 || f->mode != 0)) {
        f->mode = 1;
        if (f->count != 0) {
            if (nbytes < f->count - f->pos) {
                n = nbytes;
            } else {
                n = f->count - f->pos;
            }
            _uvMediaCopy(dst, f->buf + f->pos, n);
            f->pos += n;
        }
        if (n == nbytes) {
            return 0;
        }
        if (f->count != 0 && f->count != f->pos) {
            return 1;
        }
        while (n < nbytes) {
            rem = nbytes - n;
            if (rem > 0x100) {
                n += func_filu_0014C('R', fd, dst + n, 0x100, 1);
            } else {
                f->count = func_filu_0014C('R', fd, f->buf, 0x100, 0);
                f->pos = rem;
                if (f->count < rem) {
                    return 1;
                }
                _uvMediaCopy(dst + n, f->buf, f->pos);
                n += f->pos;
            }
        }
    } else {
        while (n < nbytes) {
            rem = nbytes - n;
            n += func_filu_0014C('R', fd, dst + n, (rem < 0x100) ? rem : 0x100, 1);
        }
        if (n != nbytes) {
            return 1;
        }
    }
    return 0;
}

s32 func_filu_00970(char *path, s32 mask, s32 cmask) {
    s32 fd;

    fd = func_filu_0014C('O', path, mask, cmask);
    if (fd < 0) {
        return fd;
    }
    if (fd < 20) {
        D_filu_B00208[fd] = _uvMemAllocAlign8(sizeof(HostFile));
        if (D_filu_B00208[fd] != NULL) {
            D_filu_B00208[fd]->count = 0;
        }
    }
    return fd;
}

s32 func_filu_009EC(s32 fd) {
    HostFile *f;

    if (fd < 0) {
        return -1;
    }
    if (fd < 20 && (f = D_filu_B00208[fd]) != NULL) {
        if (f->count != 0 && f->mode == 0) {
            func_filu_0014C('W', fd, f->buf, f->count);
        }
        _uvMemFree(f);
        D_filu_B00208[fd] = NULL;
    }
    if (func_filu_0014C('C', fd) < 0) {
        return -1;
    }
    return 0;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FileuxInterface *);
} D_filu_D00000 = { 0x14, 0, func_filu_00000 };

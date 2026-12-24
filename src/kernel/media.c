// media.c: copies and reads from cartridge or RAM. _uvMediaCopy, uvMemSet and uvMemRead are
// Pilotwings 64's (src/kernel/memory.c of Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md);
// Beetle's copy also handles a source that is only 2-aligned, and has no debug strings.
#include "common.h"
#include "kernel.h"

void _uvMediaCopy(void* vAddr, void* devAddr, u32 nbytes) {
    s32 i;
    u8* alignCeil;
    s32 alignDiff;
    s32 srcMisalign;
    u8* srcAligned;
    u8 buf[12];
    s32 pad;
    u8* dst;
    u8* src;

    dst = vAddr;
    src = devAddr;
    if ((u32)src & 0x80000000) {
        for (i = 0; (u32)i < nbytes; i++) {
            dst[i] = src[i];
        }
        return;
    }

    while (nbytes > 0x1000) {
        _uvMediaCopy(dst, src, 0x1000);
        nbytes -= 0x1000;
        dst += 0x1000;
        src += 0x1000;
    }

    if (nbytes != 0) {
        if (((s32)src | (s32)dst | nbytes) & 1) {
            *(u16*)(1) = 0;
            return;
        }
        if ((s32)dst & 7) {
            alignCeil = (u8*)((s32)(dst + 7) & ~7);
            alignDiff = alignCeil - dst;
            if ((nbytes != (u32)alignDiff) != 0) {
                _uvDMA(alignCeil, (u32)(src + alignDiff), nbytes - alignDiff);
            }
            srcMisalign = (s32)src & 2;
            srcAligned = src - srcMisalign;
            osPiReadIo((u32)srcAligned, (u32*)&buf[0]);
            osPiReadIo((u32)(srcAligned + 4), (u32*)&buf[4]);
            if (srcMisalign != 0) {
                osPiReadIo((u32)(srcAligned + 8), (u32*)&buf[8]);
            }
            for (i = 0; i < alignDiff && (u32)i < nbytes; i++) {
                dst[i] = buf[i + srcMisalign];
            }
        } else {
            _uvDMA(dst, (u32)src, nbytes);
        }
    }
}

void uvMemSet(void* vAddr, u8 value, u32 nbytes) {
    s32 count = 0;
    u8* dest = vAddr;
    while (count < nbytes) {
        dest[count++] = value;
    }
}

u64 uvMemRead(void* vAddr, u32 nbytes) {
    u64 out;
    u64 temp1;
    s64 temp2;
    u8* src;

    src = vAddr;
    if ((nbytes != 1) && (nbytes != 2) && (nbytes != 4) && (nbytes != 8)) {
        out = 0;
    } else if ((u32)src & 0x80000000) {
        out = src[0];
        if (nbytes >= 2U) {
            temp1 = out << 8;
            out = temp1 | src[1];
        }
        if (nbytes >= 3U) {
            temp1 = out << 16;
            out = temp1 | (src[2] << 8) | src[3];
        }
        if (nbytes >= 5U) {
            temp1 = out << 32;
            out = temp1 | (src[4] << 0x18) | (src[5] << 0x10) | (src[6] << 8) | src[7];
        }
    } else {
        _uvMediaCopy(&temp2, src, nbytes);
        out = uvMemRead((u8*)&temp2, nbytes);
    }
    return out;
}

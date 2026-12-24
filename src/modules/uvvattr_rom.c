// uvvattr_rom.o: engine vertex attribute module (VATR): read and write the attributes of one
// vertex of a terrain block (UVCT) or a model (UVMD), and query the vertices whose attributes
// pass a list of tests.
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

// a vertex id: bit 31 set for a terrain block (UVCT), bits 16-30 the file index, bits 0-15 the
// vertex index
#define VATR_UVCT 0x80000000

// a triangle of a terrain block: three vertex indices
typedef struct {
    u16 i0;
    u16 i1;
    u16 i2;
    u16 pad;
} CtTri;

// graphics state of a terrain block (UVCT)
typedef struct {
    u8 pad0[4];
    u32 texture; // 0x04: texture id in the low 12 bits (0xFFF: none)
    Gfx *dl;     // 0x08
    u8 padC[0xC];
    CtTri *tris; // 0x18
    u8 pad1C[0x20];
} CtState; // size 0x3C

// UVCT asset
typedef struct {
    Vtx_t *vtx;        // 0x00
    u16 vtxCount;      // 0x04
    u8 pad6[2];
    CtState *states;   // 0x08
    u16 stateCount;    // 0x0C
} Ct;

// graphics state of a model part
typedef struct {
    u8 pad0[4];
    u32 texture; // 0x04
    Gfx *dl;     // 0x08
    u8 padC[0xC];
} MdState; // size 0x18

typedef struct {
    MdState *states; // 0x00
    u8 stateCount;   // 0x04
    u8 pad5[0x27];
} MdPart; // size 0x2C

typedef struct {
    MdPart *parts; // 0x00
    u8 pad4[4];
    u8 partCount;  // 0x08
    u8 pad9[3];
} MdLod; // size 0xC

// UVMD asset
typedef struct {
    MdLod *lods;    // 0x00
    u8 lodCount;    // 0x04
    u8 pad5[0x13];
    Vtx_t *vtx;     // 0x18
    u16 vtxCount;   // 0x1C
} Md;

// terrain cell of a UVTR asset
typedef struct {
    u8 pad0[0x40];
    Ct *ct;     // 0x40
    u16 ctIdx;  // 0x44
    u8 pad46[0x46];
} TrCell; // size 0x8C

// UVTR asset
typedef struct {
    u8 pad0[0x28];
    TrCell *cells; // 0x28
} Tr;

// interface table of the TEXT module (uvtexture_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    s32 (*unk04)(s32 texture);
} TextInterface;

// interface table this module fills (COMM header size 0x14)
typedef struct {
    void *unk00;
    void *unk04;
    void *unk08;
    void *unk0C;
    void *unk10;
} VattrInterface;

static TextInterface *D_VATR_B00000;

void func_VATR_00070(void);
void func_VATR_00094(u32 id, s32 flags, ...);
void func_VATR_00314(u32 id, s32 flags, ...);
s32 func_VATR_00514(s32 max, u32 *out, s32 flags, ...);
s32 func_VATR_0093C(Vtx_t *vtx, s32 attr, s32 cmp, s32 value);
s32 func_VATR_00CA8(Md *md, Vtx_t *vtx, s32 attr, s32 cmp, s32 value);
s32 func_VATR_00F40(Ct *ct, Vtx_t *vtx, s32 attr, s32 cmp, s32 value);
s32 func_VATR_01138(u32 vtx, Gfx *dl);
void func_VATR_011B4(s32 tr, u32 tri, u32 *v0, u32 *v1, u32 *v2);

void func_VATR_00000(VattrInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_VATR_00070;
    iface->unk04 = func_VATR_00094;
    iface->unk08 = func_VATR_00314;
    iface->unk0C = func_VATR_00514;
    iface->unk10 = func_VATR_011B4;
    // IDO's assembler breaks scheduling ties by source line: the lookup carries a line before the
    // first table store (the uvFtSetCurrent call's); the first store's line leaves 2 words off
#line 103
    D_VATR_B00000 = uvModuleGet('TEXT');
#line 114
}

void func_VATR_00070(void) {
    uvModuleRelease('TEXT');
}

void func_VATR_00094(u32 id, s32 flags, ...) {
    Vtx_t v;
    Ct *ct;
    Md *md;
    va_list ap;
    s16 *sp;
    u8 *bp;

    va_start(ap, flags);
    if (id & VATR_UVCT) {
        ct = uvFtGetData('UVCT', (id & 0x7FFF0000) >> 16);
        v = ct->vtx[id & 0xFFFF];
    } else {
        md = uvFtGetData('UVMD', (id & 0x7FFF0000) >> 16);
        v = md->vtx[id & 0xFFFF];
    }
    if (flags & 1) {
        *va_arg(ap, s16 *) = v.ob[0];
    }
    if (flags & 2) {
        *va_arg(ap, s16 *) = v.ob[1];
    }
    if (flags & 4) {
        *va_arg(ap, s16 *) = v.ob[2];
    }
    if (flags & 8) {
        *va_arg(ap, s16 *) = v.tc[0];
    }
    if (flags & 0x10) {
        *va_arg(ap, s16 *) = v.tc[1];
    }
    if (flags & 0x20) {
        *va_arg(ap, u8 *) = v.cn[0];
    }
    if (flags & 0x40) {
        *va_arg(ap, u8 *) = v.cn[1];
    }
    if (flags & 0x80) {
        *va_arg(ap, u8 *) = v.cn[2];
    }
    if (flags & 0x100) {
        *va_arg(ap, u8 *) = v.cn[3];
    }
}

void func_VATR_00314(u32 id, s32 flags, ...) {
    Vtx_t *v;
    Ct *ct;
    Md *md;
    va_list ap;

    va_start(ap, flags);
    if (id & VATR_UVCT) {
        ct = uvFtGetData('UVCT', (id & 0x7FFF0000) >> 16);
        v = &ct->vtx[id & 0xFFFF];
    } else {
        md = uvFtGetData('UVMD', (id & 0x7FFF0000) >> 16);
        v = &md->vtx[id & 0xFFFF];
    }
    if (flags & 1) {
        v->ob[0] = va_arg(ap, s32);
    }
    if (flags & 2) {
        v->ob[1] = va_arg(ap, s32);
    }
    if (flags & 4) {
        v->ob[2] = va_arg(ap, s32);
    }
    if (flags & 8) {
        v->tc[0] = va_arg(ap, s32);
    }
    if (flags & 0x10) {
        v->tc[1] = va_arg(ap, s32);
    }
    if (flags & 0x20) {
        v->cn[0] = va_arg(ap, s32);
    }
    if (flags & 0x40) {
        v->cn[1] = va_arg(ap, s32);
    }
    if (flags & 0x80) {
        v->cn[2] = va_arg(ap, s32);
    }
    if (flags & 0x100) {
        v->cn[3] = va_arg(ap, s32);
    }
}

s32 func_VATR_00514(s32 max, u32 *out, s32 flags, ...) {
    s32 i;
    s32 j;
    s32 k;
    s32 file;
    s32 start;
    s32 end;
    s32 count;
    s32 n;
    s32 matched;
    s32 attrs[32];
    s32 cmps[32];
    s32 values[32];
    s32 attr;
    Vtx_t *vtx;
    void *data;
    va_list ap;

    va_start(ap, flags);
    count = 0;
    n = 0;
    file = 0xFFFF;
    if (flags & 0xC) {
        file = va_arg(ap, s32);
    }
    for (;;) {
        attr = va_arg(ap, s32);
        if (attr == 0) {
            break;
        }
        j = va_arg(ap, s32);
        k = va_arg(ap, s32);
        attrs[n] = attr;
        cmps[n] = j;
        values[n++] = k;
        if (n >= 32) {
            n--;
        }
    }
    if (flags & 4) {
        end = start = file;
    } else if (flags & 1) {
        start = 0;
        end = uvFtGetCount('UVCT') - 1;
    } else {
        start = 0;
        end = -1;
    }
    for (i = start; i <= end; i++) {
        data = uvFtGetData('UVCT', i);
        if (data == NULL) {
            continue;
        }
        for (j = 0; j < ((Ct *)data)->vtxCount; j++) {
            vtx = &((Ct *)data)->vtx[j];
            matched = 0;
            if (n > 0) {
                k = 0;
                do {
                    if (attrs[k] & 0x600) {
                        matched += func_VATR_00F40(data, vtx, attrs[k], cmps[k], values[k]);
                    } else {
                        matched += func_VATR_0093C(vtx, attrs[k], cmps[k], values[k]);
                    }
                    k++;
                } while (k != n);
            }
            if (matched == n) {
                if (count >= max) {
                    count--;
                }
                out[count++] = (i << 16) | VATR_UVCT | j;
            }
        }
    }
    if (flags & 8) {
        end = start = file;
    } else if (flags & 2) {
        start = 0;
        end = uvFtGetCount('UVMD') - 1;
    } else {
        start = 0;
        end = -1;
    }
    for (i = start; i <= end; i++) {
        data = uvFtGetData('UVMD', i);
        if (data == NULL) {
            continue;
        }
        for (j = 0; j < ((Md *)data)->vtxCount; j++) {
            vtx = &((Md *)data)->vtx[j];
            matched = 0;
            if (n > 0) {
                k = 0;
                do {
                    if (attrs[k] & 0x600) {
                        matched += func_VATR_00CA8(data, vtx, attrs[k], cmps[k], values[k]);
                    } else {
                        matched += func_VATR_0093C(vtx, attrs[k], cmps[k], values[k]);
                    }
                    k++;
                } while (k != n);
            }
            if (matched == n) {
                if (count >= max) {
                    count--;
                }
                out[count++] = (i << 16) | j;
            }
        }
    }
    return count;
}

s32 func_VATR_0093C(Vtx_t *vtx, s32 attr, s32 cmp, s32 value) {
    s32 x;

    if (attr & 1) {
        x = vtx->ob[0];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 2) {
        x = vtx->ob[1];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 4) {
        x = vtx->ob[2];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 8) {
        x = vtx->tc[0];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 0x10) {
        x = vtx->tc[1];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 0x20) {
        x = vtx->cn[0];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 0x40) {
        x = vtx->cn[1];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 0x80) {
        x = vtx->cn[2];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    if (attr & 0x100) {
        x = vtx->cn[3];
        if ((cmp & 2) && x < value) {
            return 1;
        }
        if ((cmp & 4) && x > value) {
            return 1;
        }
        if ((cmp & 1) && x == value) {
            return 1;
        }
    }
    return 0;
}

s32 func_VATR_00CA8(Md *md, Vtx_t *vtx, s32 attr, s32 cmp, s32 value) {
    s32 i;
    s32 j;
    s32 k;
    MdPart *part;
    MdState *state;
    MdLod *lod;
    s32 tex;
    s32 x;

    for (i = 0; i < md->lodCount; i++) {
        lod = &md->lods[i];
        for (j = 0; j < lod->partCount; j++) {
            part = &lod->parts[j];
            for (k = 0; k < part->stateCount; k++) {
                state = &part->states[k];
                tex = state->texture & 0xFFF;
                if (attr & 0x200) {
                    if (tex == 0xFFF) {
                        continue;
                    }
                    x = D_VATR_B00000->unk04(tex);
                    if ((cmp & 1) && x != value) {
                        continue;
                    }
                    if ((cmp & 2) && x > value) {
                        continue;
                    }
                    if ((cmp & 4) && x < value) {
                        continue;
                    }
                }
                if (attr & 0x400) {
                    if ((cmp & 1) && tex != value) {
                        continue;
                    }
                    if ((cmp & 2) && tex > value) {
                        continue;
                    }
                    if ((cmp & 4) && tex < value) {
                        continue;
                    }
                }
                if (func_VATR_01138((u32)vtx, state->dl) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 func_VATR_00F40(Ct *ct, Vtx_t *vtx, s32 attr, s32 cmp, s32 value) {
    s32 i;
    CtState *state;
    s32 tex;
    s32 x;

    for (i = 0; i < ct->stateCount; i++) {
        state = &ct->states[i];
        tex = state->texture & 0xFFF;
        if (attr & 0x200) {
            if (tex == 0xFFF) {
                continue;
            }
            x = D_VATR_B00000->unk04(tex);
            if ((cmp & 1) && x != value) {
                continue;
            }
            if ((cmp & 2) && x > value) {
                continue;
            }
            if ((cmp & 4) && x < value) {
                continue;
            }
        }
        if (attr & 0x400) {
            if ((cmp & 1) && tex != value) {
                continue;
            }
            if ((cmp & 2) && tex > value) {
                continue;
            }
            if ((cmp & 4) && tex < value) {
                continue;
            }
        }
        if (func_VATR_01138((u32)vtx, state->dl) != 0) {
            return 1;
        }
    }
    return 0;
}

// Display-list vertex search. The dead block `{ u32 g; g = vtx; }` makes the optimiser number
// `vtx` first; this leaf is coloured in that order, so `vtx` keeps its arrival register a0.
s32 func_VATR_01138(u32 vtx, Gfx *dl) {
    u32 cmd;
    u32 w0;
    u32 addr;

    { u32 g; g = vtx; }
    while ((cmd = (dl->words.w0 & 0xFF000000) >> 24) != 0xB8) {
        w0 = dl->words.w0;
        addr = dl->words.w1;
        dl++;
        if (cmd == 4 && (vtx & 0x7FFFFFFF) >= addr && (vtx & 0x7FFFFFFF) < (w0 & 0xFFFF) + addr) {
            return 1;
        }
    }
    return 0;
}

void func_VATR_011B4(s32 tr, u32 tri, u32 *v0, u32 *v1, u32 *v2) {
    Tr *t;
    TrCell *cell;
    CtState *state;
    CtTri *p;
    u32 idx;

    if (tri != 0xFFFFFFFF) {
        t = uvFtGetData('UVTR', tr);
        if (t != NULL) {
            cell = &t->cells[(tri >> 22) & 0x3FF];
            state = &cell->ct->states[(tri >> 12) & 0x3FF];
            idx = cell->ctIdx;
            p = &state->tris[tri & 0xFFF];
            *v0 = (idx << 16) | VATR_UVCT | p->i0;
            *v1 = (idx << 16) | VATR_UVCT | p->i1;
            *v2 = (idx << 16) | VATR_UVCT | p->i2;
        }
    }
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(VattrInterface *);
} D_VATR_D00000 = { 0x14, 0, func_VATR_00000 };

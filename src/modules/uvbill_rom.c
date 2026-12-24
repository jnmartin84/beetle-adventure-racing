// uvbill_rom.o: engine billboard module (BILL). Keeps a table of billboards (a textured quad with
// a matrix, scale, colour and texture rotation), queues the visible ones for drawing every frame,
// draws them through the DGEO module and answers sphere and segment queries.
//
#include "common.h"
#include "kernel.h"
#include "compiler/ido/stdarg.h"

typedef struct {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    f32 x, y, z;
} Vec3F;

// a billboard
typedef struct {
    u8 type;        // 0x00: 1..3 (2: faces the camera around the vertical axis, 3: fully)
    u8 used;        // 0x01
    u8 visible;     // 0x02
    u8 active;      // 0x03
    u8 center;      // 0x04: quad centred vertically
    u8 flipS;       // 0x05
    u8 flipT;       // 0x06
    u8 pad7;
    u16 texSeq;     // 0x08: texture sequence (0xFF: none)
    u16 texture;    // 0x0A: texture (0xFFF: none)
    f32 radius;     // 0x0C
    f32 angle;      // 0x10: texture rotation, degrees
    f32 sx;         // 0x14
    f32 sy;         // 0x18
    f32 sz;         // 0x1C
    f32 farDist;    // 0x20
    u8 r;           // 0x24
    u8 g;           // 0x25
    u8 b;           // 0x26
    u8 a;           // 0x27
    s32 flags;      // 0x28
    s16 geom;       // 0x2C: cached DGEO geometry + 1
    u8 pad2E[2];
    Mtx4F mtx;      // 0x30: translation at 0x60
    void (*preDraw)(void);  // 0x70
    void (*postDraw)(void); // 0x74
} Billboard; // size 0x78

// UVTX texture header, as far as this module uses it
typedef struct {
    u8 pad0[0x1C];
    u16 width;  // 0x1C
    u16 height; // 0x1E
} Texture;

// interface table of the STAT module (uvgfxstate_rom.o), as far as this module uses it
typedef struct {
    void *unk00[3];
    void (*set)(u32 state);
    void (*unk10)(u32 state);
    void (*texture)(s32 id);
    void *unk18[14];
    void (*push)(void);
    void (*pop)(void);
} StatInterface;

// interface table of the FMTX module (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void *unk00[3];
    void (*copy)(Mtx4F *dst, Mtx4F *src);
    void (*unk10)(Mtx4F *dst, Mtx4F *src);
    void *unk14[2];
    void (*identity)(Mtx4F *m);
    void *unk20[4];
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[14];
    void (*push)(Mtx4F *m);
    void (*pop)(void);
} FmtxInterface;

// interface table of the CHAN module (uvchannel_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void (*get)(s32 id, ...);
    void *unk08[9];
    s32 (*visible)(s32 id, f32 x, f32 y, f32 z, f32 r);
} ChanInterface;

// interface table of the MATH module (uvmath_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
    f32 (*sinF)(f32);
    f32 (*cosF)(f32);
} MathInterface;

// interface table of the ISCT module (uvintersect_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    s32 (*sphere)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 cx, f32 cy, f32 cz, f32 r, f32 *t);
    void *unk08[3];
    void (*point)(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, f32 t, f32 cx, f32 cy, f32 cz, Vec3F *out);
} IsctInterface;

// interface table of the DGEO module (uvdgeom_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    s32 (*vertex)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void (*reuse)(s32 geom, s32 count, s32 z);
    void (*begin)(void);
    void *unk10[4];
    void (*end)(void);
} DgeoInterface;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void *unk00[4];
    s32 (*unk10)(s32);
} GmgrInterface;

// interface table of the CBCK module (uvcback_rom.o), as far as this module uses it
typedef struct {
    void *unk00[4];
    void (*add)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of the TSEQ module, as far as this module uses it
typedef struct {
    void *unk00[5];
    s32 (*texture)(s32 seq);
} TseqInterface;

// interface table of the TERR module, as far as this module uses it
typedef struct {
    void *unk00[43];
    void (*addDraw)(s32 chan, s32 kind, f32 x, f32 y, void (*draw)(s32, Billboard *), Billboard *bb, f32 dist);
} TerrInterface;

// interface table this module fills (COMM header size 0x24)
typedef struct {
    void *unk00;
    void *unk04;
    void *unk08;
    void *unk0C;
    void *unk10;
    void *unk14;
    void *unk18;
    void *unk1C;
    void *unk20;
} BillInterface;

extern void *uvParamGet(s32 id);

static s32 D_BILL_B00000;
static StatInterface *D_BILL_B00004;
static FmtxInterface *D_BILL_B00008;
static ChanInterface *D_BILL_B0000C;
static MathInterface *D_BILL_B00010;
static IsctInterface *D_BILL_B00014;
static DgeoInterface *D_BILL_B00018;
static GmgrInterface *D_BILL_B0001C;
static CbckInterface *D_BILL_B00020;
static TseqInterface *D_BILL_B00024;
static TerrInterface *D_BILL_B00028;

static Billboard *D_BILL_D00000 = NULL;
static s32 *D_BILL_D00004 = NULL;
static Vec3F *D_BILL_D00008 = NULL;
static f32 *D_BILL_D0000C = NULL;

void func_BILL_00000(BillInterface *iface);
void func_BILL_002C0(s32 chan);
void func_BILL_00318(void);
void func_BILL_003B4(s32 chan, Billboard *bb);
void func_BILL_00D9C(s32 arg0);
void func_BILL_00DEC(s32 chan);
s32 func_BILL_010B8(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 mask, s32 **ids, f32 **dists,
                    Vec3F **points);
s32 func_BILL_01388(s32 id, f32 x, f32 y, f32 z, f32 r);
s32 func_BILL_01418(f32 x, f32 y, f32 z, f32 r, s32 mask, s32 **ids);
void func_BILL_0154C(s32 id, Mtx4F *m);
void func_BILL_015A4(s32 id, ...);
s32 func_BILL_01E40(void);
void func_BILL_01F5C(s32 id);

// The empty `do {} while (0);` (an extra block, where a compiled-out debug statement would sit)
// lowers the priority of the address of D_BILL_B00000 below the cost of a saved register: every
// use then reaches it with its own lui/lw, as in the ROM (without it the address is held in s0).
void func_BILL_00000(BillInterface *iface) {
    s32 *cfg;

    uvFtSetCurrent(iface);
    iface->unk00 = func_BILL_00318;
    iface->unk04 = func_BILL_002C0;
    iface->unk08 = func_BILL_010B8;
    iface->unk0C = func_BILL_01388;
    iface->unk10 = func_BILL_01418;
    iface->unk14 = func_BILL_0154C;
    iface->unk18 = func_BILL_015A4;
    iface->unk1C = func_BILL_01E40;
    iface->unk20 = func_BILL_01F5C;
    cfg = uvParamGet(13);
    if (cfg == NULL) {
        D_BILL_B00000 = 100;
    } else if (cfg[0] != 0) {
        D_BILL_B00000 = cfg[0];
    } else {
        D_BILL_B00000 = 100;
    }
    D_BILL_D00000 = _uvMemAllocAlign8(D_BILL_B00000 * sizeof(Billboard));
    D_BILL_D00004 = _uvMemAllocAlign8(D_BILL_B00000 * sizeof(s32));
    D_BILL_D00008 = _uvMemAllocAlign8(D_BILL_B00000 * sizeof(Vec3F));
    D_BILL_D0000C = _uvMemAllocAlign8(D_BILL_B00000 * sizeof(f32));
    do {} while (0);
    uvMemSet(D_BILL_D00000, 0, D_BILL_B00000 * sizeof(Billboard));
    uvMemSet(D_BILL_D00004, 0, D_BILL_B00000 * sizeof(s32));
    uvMemSet(D_BILL_D00008, 0, D_BILL_B00000 * sizeof(Vec3F));
    uvMemSet(D_BILL_D0000C, 0, D_BILL_B00000 * sizeof(f32));
    D_BILL_B00004 = uvModuleGet('STAT');
    D_BILL_B0000C = uvModuleGet('CHAN');
    D_BILL_B00008 = uvModuleGet('FMTX');
    D_BILL_B00010 = uvModuleGet('MATH');
    D_BILL_B00024 = uvModuleGet('TSEQ');
    D_BILL_B00018 = uvModuleGet('DGEO');
    D_BILL_B0001C = uvModuleGet('GMGR');
    D_BILL_B00020 = uvModuleGet('CBCK');
    D_BILL_B00028 = uvModuleGet('TERR');
    D_BILL_B00020->add(D_BILL_B0001C->unk10(1), func_BILL_00D9C, 0, 0);
}

void func_BILL_002C0(s32 chan) {
    s32 handle;

    D_BILL_B0000C->get(chan, 6, &handle, 0);
    D_BILL_B00020->add(handle, func_BILL_00DEC, 0, 50);
}

void func_BILL_00318(void) {
    _uvMemFree(D_BILL_D0000C);
    _uvMemFree(D_BILL_D00008);
    _uvMemFree(D_BILL_D00004);
    _uvMemFree(D_BILL_D00000);
    uvModuleRelease('STAT');
    uvModuleRelease('CHAN');
    uvModuleRelease('FMTX');
    uvModuleRelease('MATH');
    uvModuleRelease('TSEQ');
    uvModuleRelease('DGEO');
    uvModuleRelease('CBCK');
}

// draw callback: the texture-coordinate block is Pilotwings 64's uvFx_8021DD30 (kernel fx.c):
// its sp8C copy of the texture pointer (`img2`, dead here but a frame word), the width and height
// read again for the second corner of each pair, and the corner rotation; the flips swap through
// one `tmp`, the lower corner read first
void func_BILL_003B4(s32 chan, Billboard *bb) {
    s32 tex;
    u16 s0;
    u16 t0;
    u16 s1;
    u16 t1;
    u16 s2;
    u16 t2;
    u16 s3;
    u16 t3;
    u16 tmp;
    s16 z0;
    s16 z1;
    f32 hw;
    f32 hh;
    f32 sn;
    f32 cs;
    f32 a;
    Mtx4F m;
    Texture *img;
    Texture *img2;

    if (bb->a == 0) {
        return;
    }
    D_BILL_B00004->push();
    D_BILL_B00004->set(0x04E20FFF);
    D_BILL_B00004->unk10(0x99140000);
    if (bb->preDraw != NULL) {
        bb->preDraw();
    }
    if (!bb->visible) {
        if (bb->postDraw != NULL) {
            bb->postDraw();
        }
        D_BILL_B00004->pop();
        return;
    }
    if (bb->texSeq != 0xFF) {
        tex = D_BILL_B00024->texture(bb->texSeq);
    } else if (bb->texture != 0xFFF) {
        tex = bb->texture;
    } else {
        tex = 0xFFF;
    }
    if (tex != 0xFFF) {
        img = uvFtGetData('UVTX', tex);
    } else {
        img = NULL;
    }
    if (tex != 0xFFF && img != NULL) {
        img2 = img;
        D_BILL_B00004->texture(tex);
        if (bb->angle == 0.0f) {
            s0 = 0;
            t0 = 0;
            s1 = img->width << 5;
            t1 = 0;
            s2 = img->width << 5;
            t2 = img->height << 5;
            s3 = 0;
            t3 = img->height << 5;
        } else {
            a = bb->angle * 0.0174533f;
            sn = D_BILL_B00010->sinF(a);
            cs = D_BILL_B00010->cosF(a);
            hw = (u32)img->width * 16.0f;
            hh = (u32)img->height * 16.0f;
            s0 = -hw * cs + hh * sn + hw;
            t0 = (-hw * sn - hh * cs) + hh;
            s1 = hw * cs + hh * sn + hw;
            t1 = (hw * sn - hh * cs) + hh;
            s2 = (hw * cs - hh * sn) + hw;
            t2 = hw * sn + hh * cs + hh;
            s3 = (-hw * cs - hh * sn) + hw;
            t3 = -hw * sn + hh * cs + hh;
        }
        if (bb->flipS) {
            tmp = s0;
            s0 = s2;
            s2 = tmp;
            tmp = s1;
            s1 = s3;
            s3 = tmp;
        }
        if (bb->flipT) {
            tmp = t0;
            t0 = t2;
            t2 = tmp;
            tmp = t1;
            t1 = t3;
            t3 = tmp;
        }
    }
    if (bb->a < 0xFF) {
        D_BILL_B00004->set(0x04800000);
    }
    D_BILL_B00008->copy(&m, &bb->mtx);
    D_BILL_B00008->scale(&m, bb->sx, bb->sy, bb->sz);
    D_BILL_B00008->push(&m);
    D_BILL_B00018->begin();
    if (bb->center) {
        z0 = -1;
        z1 = 1;
    } else {
        z0 = 0;
        z1 = 2;
    }
    if (bb->geom != 0) {
        D_BILL_B00018->reuse(bb->geom - 1, 4, z0);
    } else {
        bb->geom = D_BILL_B00018->vertex(-1, 0, z0, s0, t0, bb->r, bb->g, bb->b, bb->a) + 1;
        D_BILL_B00018->vertex(1, 0, z0, s1, t1, bb->r, bb->g, bb->b, bb->a);
        D_BILL_B00018->vertex(1, 0, z1, s2, t2, bb->r, bb->g, bb->b, bb->a);
        D_BILL_B00018->vertex(-1, 0, z1, s3, t3, bb->r, bb->g, bb->b, bb->a);
    }
    D_BILL_B00018->end();
    D_BILL_B00008->pop();
    if (bb->postDraw != NULL) {
        bb->postDraw();
    }
    D_BILL_B00004->pop();
}

void func_BILL_00D9C(s32 arg0) {
    s32 i;
    Billboard *bb;

    for (i = 0; i < D_BILL_B00000; i++) {
        bb = &D_BILL_D00000[i];
        bb->geom = 0;
    }
}

void func_BILL_00DEC(s32 chan) {
    Billboard *bb;
    s32 i;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dxy; // unused: keeps the ROM's frame
    f32 dist;
    f32 len;
    f32 inv;
    Mtx4F view;
    Vec3F pos;

    for (i = 0; i < D_BILL_B00000; i++) {
        bb = &D_BILL_D00000[i];
        if (!bb->active) {
            continue;
        }
        D_BILL_B0000C->get(chan, 7, &pos, 3, &view, 0);
        dx = bb->mtx.m[3][0] - pos.x;
        dy = bb->mtx.m[3][1] - pos.y;
        dz = bb->mtx.m[3][2] - pos.z;
        dist = D_BILL_B00010->sqrtF(dx * dx + dy * dy + dz * dz);
        if (bb->farDist < dist) {
            continue;
        }
        if (D_BILL_B0000C->visible(chan, dx, dy, dz, bb->radius) == 0) {
            continue;
        }
        if (bb->type == 3) {
            D_BILL_B00008->unk10(&bb->mtx, &view);
        } else if (bb->type == 2) {
            len = D_BILL_B00010->sqrtF(dx * dx + dy * dy);
            if (len != 0.0f) {
                inv = 1.0f / len;
            } else {
                inv = 1.0f;
            }
            bb->mtx.m[0][2] = 0.0f;
            bb->mtx.m[1][2] = 0.0f;
            bb->mtx.m[2][0] = 0.0f;
            bb->mtx.m[1][1] = dy * inv;
            bb->mtx.m[0][0] = -(dy * inv);
            bb->mtx.m[0][1] = dx * inv;
            // the folding index ghost gives dx * inv a third reference, so the optimiser colours it
            // before dy * inv (f0 and f2 as in the ROM) at no instruction cost
            bb->mtx.m[1][(s32)(dx * inv) * 0] = dx * inv;
            bb->mtx.m[2][1] = 0.0f;
            bb->mtx.m[2][2] = 1.0f;
        }
        D_BILL_B00028->addDraw(chan, 1, bb->mtx.m[3][0], bb->mtx.m[3][1], func_BILL_003B4, bb, dist);
    }
}

s32 func_BILL_010B8(f32 x0, f32 y0, f32 z0, f32 x1, f32 y1, f32 z1, s32 mask, s32 **ids, f32 **dists,
                    Vec3F **points) {
    s32 i;
    s32 n;
    Billboard *bb;
    f32 t;

    *ids = D_BILL_D00004;
    *dists = D_BILL_D0000C;
    *points = D_BILL_D00008;
    n = 0;
    if (x0 == x1 && y0 == y1 && z0 == z1) {
        n = func_BILL_01418(x0, y0, z0, 0.0f, mask, ids);
        if (n > 0) {
            D_BILL_D00008[0].x = D_BILL_D00008[0].y = D_BILL_D00008[0].z = D_BILL_D0000C[0] = 0.0f;
            *dists = D_BILL_D0000C;
            *points = D_BILL_D00008;
            return n;
        }
    }
    for (i = 0; i < D_BILL_B00000; i++) {
        bb = &D_BILL_D00000[i];
        if (!bb->active) {
            continue;
        }
        if (mask != 0 && !(bb->flags & mask)) {
            continue;
        }
        if (D_BILL_B00014->sphere(x0, y0, z0, x1, y1, z1, bb->mtx.m[3][0], bb->mtx.m[3][1], bb->mtx.m[3][2],
                                  bb->radius, &t) == 0) {
            continue;
        }
        D_BILL_B00014->point(x0, y0, z0, x1, y1, z1, t, bb->mtx.m[3][0], bb->mtx.m[3][1], bb->mtx.m[3][2],
                             &D_BILL_D00008[n]);
        D_BILL_D00004[n] = i;
        D_BILL_D0000C[n] = t;
        n++;
    }
    return n;
}

s32 func_BILL_01388(s32 id, f32 x, f32 y, f32 z, f32 r) {
    Billboard *bb;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 rr;

    bb = &D_BILL_D00000[id];
    dx = x - bb->mtx.m[3][0];
    dy = y - bb->mtx.m[3][1];
    dz = z - bb->mtx.m[3][2];
    rr = bb->radius + r;
    if (dx * dx + dy * dy + dz * dz <= rr * rr) {
        return 1;
    }
    return 0;
}

s32 func_BILL_01418(f32 x, f32 y, f32 z, f32 r, s32 mask, s32 **ids) {
    s32 i;
    s32 n;
    Billboard *bb;

    n = 0;
    for (i = 0; i < D_BILL_B00000; i++) {
        bb = &D_BILL_D00000[i];
        if (!bb->active) {
            continue;
        }
        if (mask != 0 && !(bb->flags & mask)) {
            continue;
        }
        if (func_BILL_01388(i, x, y, z, r) == 0) {
            continue;
        }
        D_BILL_D00004[n] = i;
        n++;
    }
    *ids = D_BILL_D00004;
    return n;
}

void func_BILL_0154C(s32 id, Mtx4F *m) {
    if (id >= 0 && id < D_BILL_B00000) {
        // integer address arithmetic: with &D_BILL_D00000[id].mtx the index is evaluated before
        // the table pointer (a different temporary order)
        D_BILL_B00008->copy((Mtx4F *)((s32)D_BILL_D00000 + id * sizeof(Billboard) + 0x30), m);
    }
}

// The two `v += ... * 0` statements in case 6 compile to nothing. Each reference to `h * bb->sx`
// and `h - bb->sx` in two statements makes them common subexpressions live in the block of the
// first sqrtF call, where $f0 (h), $f2 (sx) and $f12 (the argument) are taken: they are coloured
// $f14 and $f16, so the 255.0f constant, live in every block of the loop, takes $f18 as in the
// ROM (and the code generator's float scratch registers are $f4 to $f10). The terms fold away and
// the two values are never computed.
void func_BILL_015A4(s32 id, ...) {
    Billboard *bb;
    f32 h;
    s32 v;
    va_list ap;

    if (id < 0 || id >= D_BILL_B00000) {
        return;
    }
    bb = &D_BILL_D00000[id];
    va_start(ap, id);
    for (;;) {
        v = va_arg(ap, s32);
        switch (v) {
            case 0:
                return;
            case 1:
                bb->mtx.m[3][0] = va_arg(ap, f64);
                bb->mtx.m[3][1] = va_arg(ap, f64);
                bb->mtx.m[3][2] = va_arg(ap, f64);
                break;
            case 2:
                bb->active = va_arg(ap, s32);
                break;
            case 3:
                v = va_arg(ap, s32);
                if (v > 0 && v < 4) {
                    bb->type = v;
                }
                break;
            case 4:
                bb->texSeq = va_arg(ap, s32);
                break;
            case 5:
                bb->texture = va_arg(ap, s32);
                break;
            case 6:
                bb->center = va_arg(ap, s32);
                if (bb->center) {
                    h = bb->sz;
                } else {
                    h = bb->sz * 2.0f;
                }
                v += (s32)(h * bb->sx + h * bb->sx) * 0 + (s32)(h - bb->sx + (h - bb->sx)) * 0;
                v += (s32)(h * bb->sx + h * bb->sx) * 0 + (s32)(h - bb->sx + (h - bb->sx)) * 0;
                bb->radius = D_BILL_B00010->sqrtF(bb->sx * bb->sx + h * h);
                break;
            case 7:
                bb->sx = va_arg(ap, f64);
                bb->sy = va_arg(ap, f64);
                bb->sz = va_arg(ap, f64);
                if (bb->center) {
                    h = bb->sz;
                } else {
                    h = bb->sz * 2.0f;
                }
                bb->radius = D_BILL_B00010->sqrtF(bb->sx * bb->sx + h * h);
                break;
            case 9:
                bb->flags = va_arg(ap, s32);
                break;
            case 8:
                h = va_arg(ap, f64);
                bb->r = h * 255.0f;
                h = va_arg(ap, f64);
                bb->g = h * 255.0f;
                h = va_arg(ap, f64);
                bb->b = h * 255.0f;
                h = va_arg(ap, f64);
                bb->a = h * 255.0f;
                break;
            case 10:
                bb->farDist = va_arg(ap, f64);
                break;
            case 11:
                bb->angle = va_arg(ap, f64);
                break;
            case 12:
                h = va_arg(ap, f64);
                bb->a = h * 255.0f;
                break;
            case 13:
                bb->visible = va_arg(ap, s32);
                break;
            case 14:
                bb->flipS = va_arg(ap, s32);
                break;
            case 15:
                bb->flipT = va_arg(ap, s32);
                break;
            default:
                return;
        }
    }
}

s32 func_BILL_01E40(void) {
    s32 i;
    Billboard *bb;

    for (i = 0; i < D_BILL_B00000; i++) {
        bb = &D_BILL_D00000[i];
        if (!bb->used) {
            bb->type = 2;
            bb->used = 1;
            bb->active = 1;
            bb->texture = 0xFFF;
            bb->texSeq = 0xFF;
            bb->r = bb->g = bb->b = bb->a = 0xFF;
            bb->center = 0;
            bb->flags = 0;
            bb->sx = bb->sy = bb->sz = 1.0f;
            bb->radius = D_BILL_B00010->sqrtF(5.0f);
            bb->flipS = 0;
            bb->flipT = 0;
            bb->angle = 0.0f;
            bb->farDist = 100000.0f; // before visible: the constant load schedules as in the ROM
            bb->visible = 1;
            bb->geom = 0;
            bb->postDraw = NULL;
            bb->preDraw = NULL;
            D_BILL_B00008->identity(&bb->mtx);
            return i;
        }
    }
    return 0xFFFF;
}

void func_BILL_01F5C(s32 id) {
    if (id >= 0 && id < D_BILL_B00000) {
        if (D_BILL_D00000[id].used) {
            D_BILL_D00000[id].active = 0;
            D_BILL_D00000[id].used = 0;
        }
    }
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(BillInterface *);
} D_BILL_D00010 = { 0x24, 0, func_BILL_00000 };

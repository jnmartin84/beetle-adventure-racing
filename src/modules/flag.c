// flag.o: cloth flags: a grid of points pushed by a gusting wind, held together by springs,
// shaded by the angle of each point's normal to the wind and drawn as a textured grid (flag)
#include "common.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    s32 m[16];
} MtxL;

typedef struct Flag {
    /* 0x00 */ u8 flipU;
    /* 0x01 */ u8 flipV;
    /* 0x04 */ s32 cols;
    /* 0x08 */ s32 rows;
    /* 0x0C */ f32 height;
    /* 0x10 */ f32 width;
    /* 0x14 */ f32 dx;
    /* 0x18 */ f32 dy;
    /* 0x1C */ f32 scale;
    /* 0x20 */ u8 r;
    /* 0x21 */ u8 g;
    /* 0x22 */ u8 b;
    /* 0x24 */ s32 texture;
    /* 0x28 */ Vec3F pos;
    /* 0x34 */ Vec3F *normals;
    /* 0x38 */ Vec3F wind;
    /* 0x44 */ Vec3F *verts;
    /* 0x48 */ struct Flag *next;
} Flag; // size = 0x4C

// a graph of the module uvgrph_rom.o: count, then (x, y) points
typedef struct {
    s32 count;
    f32 pts[20][2];
} Graph;

// the texture file ('UVTX'), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ u16 width;
    /* 0x1E */ u16 height;
} Texture;

typedef struct {
    void (*unload)(void);
    Flag *(*create)(Vec3F pos, f32 width, f32 height, s32 nx, s32 ny, f32 r, f32 g, f32 b, s32 flipU,
                    s32 flipV, s32 texture);
    void (*destroy)(Flag *f);
    void (*update)(void);
    void (*attach)(s32 chan);
    void (*gui)(s32 window);
    s32 *hidden;
} FlagInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x80];
    /* 0x80 */ f32 unk80; // frame time
} GameState;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32 ch, s32 prop, void *out, s32);
    void *unk08[(0x2C - 0x8) / 4];
    s32 (*unk2C)(s32 ch, f32 x, f32 y, f32 z, f32 radius);
} ChanInterface;

// interface table of uvcback_rom.o (CBCK)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*toFixed)(MtxL *dst, Mtx4F *src);
    void *unk0C[(0x1C - 0xC) / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[(0x68 - 0x20) / 4];
    void (*push)(MtxL *m, s32 flags);
    void *unk6C;
    void (*pop)(void);
} FmtxInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    void *unk0C[(0x18 - 0xC) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void *unk1C[(0x24 - 0x1C) / 4];
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk28[(0x34 - 0x28) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
} FvecInterface;

// interface table of uvmath_rom.o (MATH)
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
    void *unk08[(0x34 - 0x8) / 4];
    f32 (*randF)(void);
} MathInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    // uvVtx returns s16: the return register defined by the call is what moves the row count
    // reloaded after it from $v0 to $v1 in func_flag_00D54
    s16 (*vtx)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08[(0x10 - 0x8) / 4];
    void (*unk10)(void);
    void *unk14[(0x1C - 0x14) / 4];
    void (*unk1C)(s32 rows, s32 cols, s32, s32);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void (*unk14)(s32);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x84 / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
} GuiInterface;

// interface table of uvgrph_rom.o (grph)
typedef struct {
    void *unk00;
    f32 (*eval)(Graph *g, f32 x);
} GrphInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x8 / 4];
    f32 (*approach)(f32 target, f32 cur, f32 rate);
    void *unk0C[(0x104 - 0xC) / 4];
    void (*slider)(s32 win, char *label, s32, f32 min, f32 max, void *value, s32 *out);
    void (*graph)(s32 win, char *label, char *ylabel, char *xlabel, Graph *g, s32, s32);
} MiscInterface;

extern void uvFtSetCurrent(void *data);
extern void *uvFtAcquire(u32 tag, s32 idx);
extern void *uvFtGetData(u32 tag, s32 idx);
extern void *_uvMemAllocAlign8(s32 size);
extern void _uvMemFree(void *addr);
// flag.o's own prototype: with the kernel header's u32 count the size passed to the allocator and
// to uvMemSet are two common subexpressions (two spill slots, a frame 8 bytes larger than the ROM's)
extern void uvMemSet(void *vAddr, u8 value, s32 nbytes);

extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern CbckInterface *D_80025BE0; // uvcback_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern FvecInterface *D_80025C04; // uvfvec_rom.o
extern MathInterface *D_80025C2C; // uvmath_rom.o
extern DgeoInterface *D_80025C38; // uvdgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GrphInterface *D_80025C68; // uvgrph_rom.o
extern MiscInterface *D_80025C80; // misc.o
extern GameState D_80025CF0;

f32 D_flag_D00000 = 60.0f; // maximum wind
f32 D_flag_D00004 = 45.0f; // minimum wind
f32 D_flag_D00008 = 2.0f;  // time between wind changes
f32 D_flag_D0000C = 200.0f; // gravity
f32 D_flag_D00010 = 1.05f; // maximum stretch of a spring
f32 D_flag_D00014 = 0.95f; // minimum stretch of a spring
f32 D_flag_D00018 = 0.9f;  // randomness of the wind
Graph D_flag_D0001C = { 7,
                        {
                            { -0.8f, 30.0f },
                            { -0.2f, 40.0f },
                            { -0.1f, 60.0f },
                            { 0.0f, 187.0f },
                            { 0.1f, 243.0f },
                            { 0.5f, 255.0f },
                            { 0.8f, 255.0f },
                        } }; // shade by the cosine of the normal to the wind

static s32 D_flag_B00000;
static s32 D_flag_B00004; // flags hidden
static struct {
    Flag *head;
    s32 unk4[6];
} D_flag_B00008;

void func_flag_00078(void);
Flag *func_flag_00080(Vec3F pos, f32 width, f32 height, s32 nx, s32 ny, f32 r, f32 g, f32 b, s32 flipU,
                      s32 flipV, s32 texture);
void func_flag_004A4(Flag *f);
void func_flag_00D10(void);
void func_flag_012FC(s32 chan);
void func_flag_01354(s32 window);
void func_flag_01198(s32 chan);
void func_flag_008F4(Flag *f);
void func_flag_00D54(Vec3F *eye, Flag *f);

void func_flag_00000(FlagInterface *iface) {
    uvFtSetCurrent(iface);
    iface->gui = func_flag_01354;
    iface->unload = func_flag_00078;
    iface->create = func_flag_00080;
    iface->destroy = func_flag_004A4;
    iface->update = func_flag_00D10;
    iface->attach = func_flag_012FC;
    iface->hidden = &D_flag_B00004;
}

void func_flag_00078(void) {
}

Flag *func_flag_00080(Vec3F pos, f32 width, f32 height, s32 nx, s32 ny, f32 r, f32 g, f32 b, s32 flipU,
                      s32 flipV, s32 texture) {
    Flag *f;
    Flag *p;
    s32 n;
    s32 i;
    s32 j;
    Vec3F *v;

    f = _uvMemAllocAlign8(sizeof(Flag));
    f->cols = nx + 1;
    f->rows = ny + 1;
    f->height = height;
    f->width = width;
    f->dx = width / nx;
    f->dy = height / ny;
    f->pos = pos;
    f->scale = 100.0f / ((f->dx < f->dy) ? f->dx : f->dy);
    f->r = r * 255.0f;
    f->g = g * 255.0f;
    f->b = b * 255.0f;
    f->flipU = flipU;
    f->flipV = flipV;
    n = f->cols * f->rows;
    f->texture = texture;
    f->dx *= f->scale;
    f->dy *= f->scale;
    if (texture != 0xFFF) {
        uvFtAcquire('UVTX', texture);
    }
    f->verts = _uvMemAllocAlign8(n * sizeof(Vec3F));
    uvMemSet(f->verts, 0, n * sizeof(Vec3F));
    f->wind.x = 0.0f;
    f->wind.y = 0.0f;
    f->wind.z = 1.0f;
    f->normals = _uvMemAllocAlign8(n * sizeof(Vec3F));
    uvMemSet(f->normals, 0, n * sizeof(Vec3F));
    for (i = 0; i < f->cols; i++) {
        for (j = 0; j < f->rows; j++) {
            v = &f->verts[i + j * f->cols];
            v->x = 0.0f;
            v->y = i * f->dx;
            v->z = f->height - j * f->dy;
        }
    }
    f->next = NULL;
    if (D_flag_B00008.head == NULL) {
        D_flag_B00008.head = f;
    } else {
        for (p = D_flag_B00008.head; p->next != NULL; p = p->next) {
        }
        p->next = f;
    }
    return f;
}

// The walk reads cur->next directly: a named next pointer swaps the $v0/$v1 allocation.
void func_flag_004A4(Flag *f) {
    Flag *cur;
    Flag *prev;

    cur = D_flag_B00008.head;
    prev = NULL;
    while (cur->next != NULL && cur != f) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == f) {
        if (prev == NULL) {
            D_flag_B00008.head = cur;
        } else {
            prev->next = cur->next;
        }
        _uvMemFree(f);
    }
}


void func_flag_00520(Vec3F *a, Vec3F *b, f32 rest) {
    f32 max;
    f32 min;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 d2;
    f32 d;
    f32 k;

    max = rest * D_flag_D00010;
    min = rest * D_flag_D00014;
    dx = a->x - b->x;
    dy = a->y - b->y;
    dz = a->z - b->z;
    d2 = dx * dx + dy * dy + dz * dz;
    if (max * max < d2) {
        d = D_80025C2C->sqrtF(d2);
        k = (d - max) / d;
        dx *= k;
        dy *= k;
        dz *= k;
        b->x += dx;
        b->y += dy;
        b->z += dz;
    } else if (min * min < d2) {
        d = D_80025C2C->sqrtF(d2);
        k = (min - d) / d;
        dx *= k;
        dy *= k;
        dz *= k;
        b->x += dx;
        b->y += dy;
        b->z += dz;
    }
}

void func_flag_006B4(void) {
}

void func_flag_006BC(f32 *wx, f32 *wy) {
    static f32 D_flag_B00024;
    static f32 D_flag_B00028;
    static f32 D_flag_B0002C;
    static f32 D_flag_B00030;
    static f32 D_flag_B00034;
    static f32 D_flag_B00038;

    D_flag_B00034 -= D_80025CF0.unk80;
    if (D_flag_B00034 < 0.0f) {
        D_flag_B0002C = (0.5f - D_80025C2C->randF()) * (D_flag_D00000 - D_flag_D00004);
        D_flag_B00030 = (0.5f - D_80025C2C->randF()) * (D_flag_D00000 - D_flag_D00004);
        if (D_flag_B0002C > 0.0f) {
            D_flag_B0002C += D_flag_D00004;
        } else {
            D_flag_B0002C -= D_flag_D00004;
        }
        if (D_flag_B00030 > 0.0f) {
            D_flag_B00030 += D_flag_D00004;
        } else {
            D_flag_B00030 -= D_flag_D00004;
        }
        D_flag_B00034 += (0.5f + D_80025C2C->randF()) * D_flag_D00008;
        D_flag_B00038 = 1.0f;
    }
    D_flag_B00038 -= D_80025CF0.unk80;
    if (D_flag_B00038 != 0.0f) {
        D_flag_B00024 = D_80025C80->approach(D_flag_B0002C, D_flag_B00024, 1.0f);
        D_flag_B00028 = D_80025C80->approach(D_flag_B00030, D_flag_B00028, 1.0f);
    } else {
        D_flag_B00024 = D_flag_B0002C;
        D_flag_B00028 = D_flag_B00030;
    }
    *wx = D_flag_B00024;
    *wy = D_flag_B00028;
}

// The constraint loop names its two neighbours with the normal loop's variables (`right` for the
// next column, `down` for the next row). Those extra webs decide the third loop's colouring: `right`
// and `down` cost more as caller-saved registers, so the row count minus one takes $a2, `right`
// $a3, `left` $s7, the column counter $fp, and the normal pointer is spilled, as in the ROM. The
// third loop computes `down` before `up`.
void func_flag_008F4(Flag *f) {
    s32 i;
    s32 j;
    f32 grav;
    Vec3F *n;
    Vec3F a;
    Vec3F b;
    Vec3F *v;
    Vec3F *left;
    Vec3F *right;
    Vec3F *up;
    Vec3F *down;
    f32 s;
    s32 pad1; // unused; keeps the ROM's frame
    f32 wx;
    f32 wy;

    s = f->scale;
    grav = f->dy * (f->rows - 1);
    grav *= 1.f / s * D_flag_D0000C * D_80025CF0.unk80;
    func_flag_006BC(&wx, &wy);
    for (i = 1; i < f->cols; i++) {
        for (j = 0; j < f->rows; j++) {
            v = &f->verts[i + j * f->cols];
            v->x += ((1.0f - D_flag_D00018) + D_80025C2C->randF() * D_flag_D00018) * wx;
            v->y += ((1.0f - D_flag_D00018) + D_80025C2C->randF() * D_flag_D00018) * wy;
            v->z -= grav;
        }
    }
    for (i = 0; i < f->cols; i++) {
        for (j = 0; j < f->rows; j++) {
            v = &f->verts[i + j * f->cols];
            if (i < f->cols - 1) {
                right = &f->verts[i + j * f->cols + 1];
                func_flag_00520(v, right, f->dx);
            }
            if (i != 0 && j < f->rows - 1) {
                down = &f->verts[i + (j + 1) * f->cols];
                func_flag_00520(v, down, f->dy);
            }
        }
    }
    for (i = 0; i < f->cols; i++) {
        for (j = 0; j < f->rows; j++) {
            v = &f->verts[i + j * f->cols];
            n = &f->normals[i + j * f->cols];
            right = (i < f->cols - 1) ? &f->verts[i + j * f->cols + 1] : v;
            left = (i > 0) ? &f->verts[i + j * f->cols - 1] : v;
            down = (j < f->rows - 1) ? &f->verts[i + (j + 1) * f->cols] : v;
            up = (j > 0) ? &f->verts[i + (j - 1) * f->cols] : v;
            D_80025C04->sub(&a, left, right);
            D_80025C04->sub(&b, up, down);
            D_80025C04->cross(n, &a, &b);
            D_80025C04->normal(n, n);
        }
    }
}

void func_flag_00D10(void) {
    Flag *f;

    for (f = D_flag_B00008.head; f != NULL; f = f->next) {
        func_flag_008F4(f);
    }
}

void func_flag_00D54(Vec3F *eye, Flag *f) {
    s32 i;
    s32 j;
    Vec3F wind;
    Vec3F dir;
    Vec3F *n;
    Vec3F *p;
    Texture *tex;
    Mtx4F m;
    f32 s;
    f32 w;
    f32 texH;
    f32 du;
    f32 dv;
    f32 u;
    f32 v;
    f32 d;
    s32 shade;
    MtxL mf;

    if (f->texture == -1) {
        D_80025C44->unk0C(0xFFF);
        texH = du = dv = 0.0f;
    } else {
        D_80025C44->unk14(f->texture);
        tex = uvFtGetData('UVTX', f->texture);
        w = (u32)tex->width * 32.0f;
        texH = (u32)tex->height * 32.0f;
        du = w / (f->cols - 1);
        dv = texH / (f->rows - 1);
        if (f->flipU) {
            du *= 2.0f;
        }
        if (f->flipV) {
            dv *= 2.0f;
        }
    }
    wind = f->wind;
    D_80025C04->sub(&dir, eye, &f->pos);
    D_80025C04->normal(&dir, &dir);
    D_80025BFC->identity(&m);
    s = 1.0f / f->scale;
    m.m[0][0] *= s;
    m.m[1][1] *= s;
    m.m[2][2] *= s;
    m.m[3][0] = f->pos.x;
    m.m[3][1] = f->pos.y;
    m.m[3][2] = f->pos.z;
    D_80025C38->unk10();
    D_80025BFC->toFixed(&mf, &m);
    D_80025BFC->push(&mf, 3);
    u = 0.0f;
    for (i = 0; i < f->cols; i++) {
        v = f->flipV ? -texH : 0.0f;
        for (j = 0; j < f->rows; j++) {
            p = &f->verts[i + j * f->cols];
            n = &f->normals[i + j * f->cols];
            d = D_80025C04->dot(n, &wind);
            if (D_80025C04->dot(&dir, n) < 0.0f) {
                d = -d;
            }
            shade = D_80025C68->eval(&D_flag_D0001C, d);
            D_80025C38->vtx(p->x, p->y, p->z, u, v, shade, shade, shade, 0xFF);
            v += dv;
        }
        u += du;
    }
    D_80025C38->unk1C(f->rows, f->cols, 0, 0);
    D_80025BFC->pop();
}

void func_flag_01198(s32 chan) {
    Flag *f;
    Vec3F eye;

    f = D_flag_B00008.head;
    if (D_flag_B00004 != 0) {
        return;
    }
    D_80025BDC->unk04(chan, 7, &eye, 0);
    if (D_flag_B00008.head != NULL) {
        D_80025C44->unk50();
        D_80025C44->unk0C(0x620000);
        D_80025C44->unk10(0xAF9C0000);
    }
    for (; f != NULL; f = f->next) {
        if (D_80025BDC->unk2C(chan, f->pos.x - eye.x, f->pos.y - eye.y, f->pos.z - eye.z, f->width + f->height)) {
            func_flag_00D54(&eye, f);
        }
    }
    if (D_flag_B00008.head != NULL) {
        D_80025C44->unk54();
    }
}

void func_flag_012FC(s32 chan) {
    s32 cb;

    D_80025BDC->unk04(chan, 6, &cb, 0);
    D_80025BE0->unk10(cb, func_flag_01198, 0, 0x3D);
}

void func_flag_01354(s32 window) {
    s32 panel;

    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "flag");
    D_80025C64->unk84(window, panel);
    D_80025C80->slider(panel, "maxwind", 0x11, 0.0f, 300.0f, &D_flag_D00000, NULL);
    D_80025C80->slider(panel, "minwind", 0x11, 0.0f, 300.0f, &D_flag_D00004, NULL);
    D_80025C80->slider(panel, "windchange", 0x11, 0.0f, 60.0f, &D_flag_D00008, NULL);
    D_80025C80->slider(panel, "grav dist", 0x11, 0.0f, 400.0f, &D_flag_D0000C, NULL);
    D_80025C80->slider(panel, "elast min", 0x11, 0.0f, 2.0f, &D_flag_D00014, NULL);
    D_80025C80->slider(panel, "elast max", 0x11, 0.0f, 2.0f, &D_flag_D00010, NULL);
    D_80025C80->slider(panel, "randomness", 0x11, 0.0f, 1.0f, &D_flag_D00018, NULL);
    D_80025C80->graph(panel, "shade normal", "shade", "nrm", &D_flag_D0001C, 0, 0);
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(FlagInterface *);
} D_flag_D000C0 = { 0x1C, 0, func_flag_00000 };

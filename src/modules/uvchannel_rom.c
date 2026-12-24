// uvchannel_rom.o: engine view channels (CHAN): a pool of cameras, each with a projection, a
// view matrix, a viewport and a frustum used for visibility tests. Beetle's replacement for
// Pilotwings 64's src/kernel/chan.c (Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md), with
// property access through tag lists (func_CHAN_00288 reads, func_CHAN_005DC writes).
//
#include "common.h"
#include "compiler/ido/stdarg.h"

typedef union {
    float m[4][4];
} Mtx4F;

typedef struct {
    union {
        struct { f32 x, y, z; };
        f32 f[3];
    };
} Vec3F;

typedef struct {
    u8 flags;           // bit 0: allocated
    u8 mode;            // bit 1: active, bit 2: keep the geometry mode
    u8 clipRatio;       // 1..6
    Mtx4F proj;         // 0x004
    Mtx4F camera;       // 0x044
    Mtx4F view;         // 0x084: inverse of camera
    Vec3F pos;          // 0x0C4
    Vec3F up;           // 0x0D0
    f32 left;           // 0x0DC
    f32 right;
    f32 bottom;
    f32 top;
    f32 near;
    f32 far;            // 0x0F0
    Vec3F points[6];        // 0x0F4: frustum corners in camera space
    Vec3F worldPoints[6];   // 0x13C
    Vec3F normals[6];       // 0x184: frustum planes in camera space
    Vec3F worldNormals[6];  // 0x1CC
    u16 x0;             // 0x214
    u16 x1;
    u16 y0;
    u16 y1;
    s32 cbHandle;       // 0x21C
    void (*unk220)(s32);
    void (*unk224)(s32);
} Channel; // size 0x228

// CBCK module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    s32 (*unk04)(s32);
    void (*unk08)(s32);
    void (*unk0C)(s32, s32);
    void (*unk10)(s32, void (*)(s32), s32, s32);
    void (*unk14)(s32, void (*)(s32));
} CbckInterface;

// FMTX module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*unk04)(f32, f32, f32);
    void (*unk08)(Mtx4F *, Mtx4F *);
    void (*copy)(Mtx4F *, Mtx4F *);
    void *unk10;
    void *unk14;
    void *unk18;
    void (*identity)(Mtx4F *);
    void *unk20;
    void *unk24;
    void (*rotate)(Mtx4F *, f32, char);
    void *unk2C;
    void *unk30;
    void *unk34;
    void (*invert)(Mtx4F *, Mtx4F *);
    void *unk3C;
    void *unk40;
    void *unk44;
    void (*localToWorld)(Mtx4F *, Vec3F *, Vec3F *);
    void *unk4C;
    void (*frustum)(Mtx4F *, f32, f32, f32, f32, f32, f32);
    void (*ortho)(Mtx4F *, f32, f32, f32, f32, f32, f32);
    void *unk58;
    void *unk5C;
    void *unk60;
    void *unk64;
    void *unk68;
    void *unk6C;
    void (*unk70)(void);
    void (*unk74)(Mtx4F *);
    void *unk78;
    void (*unk7C)(Mtx4F *);
} FmtxInterface;

// FVEC module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04;
    s32 (*normal)(Vec3F *, Vec3F *);
    void *unk0C;
    void *unk10;
    void *unk14;
    void *unk18;
    void (*copy)(Vec3F *, Vec3F *);
    void *unk20;
    void (*cross)(Vec3F *, Vec3F *, Vec3F *);
} FvecInterface;

// GMGR module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04;
    Gfx **(*unk08)(void);
    void *unk0C[19];
    void (*unk58)(s32, s32, s32, s32);
    void *unk5C;
    void (*unk60)(s16);
    void (*unk64)(void);
    void *unk68[7];
    s32 (*unk84)(void);
    s32 (*unk88)(void);
} GmgrInterface;

// STAT module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04;
    void *unk08;
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void *unk14[10];
    void (*unk3C)(void);
    void *unk40;
    void (*unk44)(f32, f32);
    void *unk48;
    void *unk4C;
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// DGEO module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, s32, s32, s32, s32, s32, s32, s32, s32);
    void *unk08;
    void (*unk0C)(void);
    void *unk10[4];
    void (*unk20)(void);
} DgeoInterface;

// GEOM module interface, as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void *unk04;
    void *unk08;
    void (*unk0C)(f32, f32, f32, f32);
    void (*unk10)(s32, s32, s32, s32);
} GeomInterface;

// interface table this module fills (COMM header size 0x30)
typedef struct {
    void (*unk00)(void);
    void (*unk04)(s32, ...);
    void (*unk08)(s32, ...);
    void (*unk0C)(s32, s32);
    void (*unk10)(s32, f32, f32, f32, f32, f32, f32);
    void (*unk14)(s32, s32, s32, s32, s32);
    void (*unk18)(s32, s32, void (*)(s32));
    s32 (*unk1C)(void);
    void (*unk20)(s32);
    void (*unk24)(s32);
    void (*unk28)(s32, Mtx4F *);
    s32 (*unk2C)(s32, f32, f32, f32, f32);
} ChanInterface;

extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern s32 *func_80003B64(s32 id);
extern void *_uvMemAllocAlign8(s32 size);
extern void uvMemSet(void *dst, u8 value, u32 size);

static Channel *D_CHAN_B00000;
static s32 D_CHAN_B00004;
static s32 D_CHAN_B00008;
static CbckInterface *D_CHAN_B0000C;
static FmtxInterface *D_CHAN_B00010;
static FvecInterface *D_CHAN_B00014;
static void *D_CHAN_B00018; // MATH
static GmgrInterface *D_CHAN_B0001C;
static StatInterface *D_CHAN_B00020;
static DgeoInterface *D_CHAN_B00024;
static GeomInterface *D_CHAN_B00028;

void func_CHAN_00000(ChanInterface *iface);
void func_CHAN_001D4(void);
void func_CHAN_00288(s32 chanId, ...);
void func_CHAN_005DC(s32 chanId, ...);
void func_CHAN_00AD4(s32 chanId, s32 mode);
void func_CHAN_00AFC(s32 chanId, f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);
void func_CHAN_00B70(s32 chanId, s32 x0, s32 x1, s32 y0, s32 y1);
void func_CHAN_00BB8(s32 chanId, s32 which, void (*func)(s32));
s32 func_CHAN_00CCC(void);
void func_CHAN_00E7C(s32 chanId);
void func_CHAN_00EFC(s32 chanId);
void func_CHAN_01278(s32 chanId);
void func_CHAN_01414(s32 chanId, Mtx4F *m);
s32 func_CHAN_014E8(s32 chanId, f32 x, f32 y, f32 z, f32 radius);
void func_CHAN_01658(s32 chanId);
void func_CHAN_018D8(s32 chanId);
void func_CHAN_01A4C(s32 chanId);

// IDO's assembler breaks scheduling ties by source line: the 'CBCK' tag load lands in the ROM's
// slot only when the lookup carries the line of the third table store (iface->unk04); the second
// #line restores real numbering.
void func_CHAN_00000(ChanInterface *iface) {
    s32 *cfg;

    func_800019A8(iface);
    iface->unk00 = func_CHAN_001D4;
    iface->unk28 = func_CHAN_01414;
    iface->unk04 = func_CHAN_00288;
    iface->unk2C = func_CHAN_014E8;
    iface->unk08 = func_CHAN_005DC;
    iface->unk0C = func_CHAN_00AD4;
    iface->unk10 = func_CHAN_00AFC;
    iface->unk14 = func_CHAN_00B70;
    iface->unk18 = func_CHAN_00BB8;
    iface->unk1C = func_CHAN_00CCC;
    iface->unk20 = func_CHAN_00E7C;
    iface->unk24 = func_CHAN_01278;
#line 221
    D_CHAN_B0000C = func_80003520('CBCK');
#line 234
    D_CHAN_B00018 = func_80003520('MATH');
    D_CHAN_B00014 = func_80003520('FVEC');
    D_CHAN_B00010 = func_80003520('FMTX');
    D_CHAN_B0001C = func_80003520('GMGR');
    D_CHAN_B00020 = func_80003520('STAT');
    D_CHAN_B00024 = func_80003520('DGEO');
    D_CHAN_B00028 = func_80003520('GEOM');
    cfg = func_80003B64(11);
    if (cfg != NULL) {
        D_CHAN_B00004 = *cfg;
    } else {
        D_CHAN_B00004 = 4;
    }
    D_CHAN_B00000 = _uvMemAllocAlign8(D_CHAN_B00004 * sizeof(Channel));
    uvMemSet(D_CHAN_B00000, 0, D_CHAN_B00004 * sizeof(Channel));
    D_CHAN_B00008 = 0;
}

void func_CHAN_001D4(void) {
    func_80003760('CBCK');
    D_CHAN_B0000C = NULL;
    func_80003760('MATH');
    D_CHAN_B00018 = NULL;
    func_80003760('FVEC');
    D_CHAN_B00014 = NULL;
    func_80003760('FMTX');
    D_CHAN_B00010 = NULL;
    func_80003760('GMGR');
    D_CHAN_B0001C = NULL;
    func_80003760('STAT');
    D_CHAN_B00020 = NULL;
    func_80003760('DGEO');
    D_CHAN_B00024 = NULL;
    func_80003760('GEOM');
    D_CHAN_B00028 = NULL;
}

// reads channel properties: a zero-terminated list of (tag, destination) pairs
void func_CHAN_00288(s32 chanId, ...) {
    Channel *ch;
    s32 tag;
    va_list ap;
    f32 *fp;
    s32 *ip;
    Vec3F **vp;

    if (chanId < 0 || chanId >= D_CHAN_B00004) {
        return;
    }
    va_start(ap, chanId);
    ch = &D_CHAN_B00000[chanId];
    while ((tag = va_arg(ap, s32)) != 0) {
        switch (tag) {
            case 1:
                D_CHAN_B00010->copy(va_arg(ap, Mtx4F *), &ch->proj);
                break;
            case 2:
                D_CHAN_B00010->copy(va_arg(ap, Mtx4F *), &ch->view);
                break;
            case 3:
                D_CHAN_B00010->copy(va_arg(ap, Mtx4F *), &ch->camera);
                break;
            case 4:
                fp = va_arg(ap, f32 *); *fp = ch->left;
                fp = va_arg(ap, f32 *); *fp = ch->right;
                fp = va_arg(ap, f32 *); *fp = ch->bottom;
                fp = va_arg(ap, f32 *); *fp = ch->top;
                fp = va_arg(ap, f32 *); *fp = ch->near;
                fp = va_arg(ap, f32 *); *fp = ch->far;
                break;
            case 5:
                ip = va_arg(ap, s32 *); *ip = ch->x0;
                ip = va_arg(ap, s32 *); *ip = ch->x1;
                ip = va_arg(ap, s32 *); *ip = ch->y0;
                ip = va_arg(ap, s32 *); *ip = ch->y1;
                break;
            case 6:
                ip = va_arg(ap, s32 *); *ip = ch->cbHandle;
                break;
            case 7:
                D_CHAN_B00014->copy(va_arg(ap, Vec3F *), &ch->pos);
                break;
            case 8:
                D_CHAN_B00014->copy(va_arg(ap, Vec3F *), &ch->up);
                break;
            case 9:
                vp = va_arg(ap, Vec3F **); *vp = ch->points;
                break;
            case 10:
                vp = va_arg(ap, Vec3F **); *vp = ch->worldPoints;
                break;
            case 11:
                vp = va_arg(ap, Vec3F **); *vp = ch->normals;
                break;
            case 12:
                vp = va_arg(ap, Vec3F **); *vp = ch->worldNormals;
                break;
            case 14:
                ip = va_arg(ap, s32 *); *ip = ch->mode;
                break;
            case 13:
                ip = va_arg(ap, s32 *); *ip = D_CHAN_B00004;
                break;
        }
    }
}

// writes channel properties: a zero-terminated list of (tag, value) pairs
void func_CHAN_005DC(s32 chanId, ...) {
    Channel *ch;
    s32 tag;
    s32 on;
    s32 handle;
    va_list ap;

    if (chanId < 0 || chanId >= D_CHAN_B00004) {
        return;
    }
    va_start(ap, chanId);
    ch = &D_CHAN_B00000[chanId];
    while ((tag = va_arg(ap, s32)) != 0) {
        switch (tag) {
            case 1:
                D_CHAN_B00010->copy(&ch->proj, &va_arg(ap, Mtx4F));
                break;
            case 2:
                D_CHAN_B00010->copy(&ch->view, &va_arg(ap, Mtx4F));
                break;
            case 3:
                D_CHAN_B00010->copy(&ch->camera, &va_arg(ap, Mtx4F));
                break;
            case 4:
                ch->left = va_arg(ap, f64);
                ch->right = va_arg(ap, f64);
                ch->bottom = va_arg(ap, f64);
                ch->top = va_arg(ap, f64);
                ch->near = va_arg(ap, f64);
                ch->far = va_arg(ap, f64);
                D_CHAN_B00010->frustum(&ch->proj, ch->left, ch->right, ch->bottom, ch->top, ch->near, ch->far);
                func_CHAN_01658(chanId);
                break;
            case 5:
                ch->x0 = va_arg(ap, s32);
                ch->x1 = va_arg(ap, s32);
                ch->y0 = va_arg(ap, s32);
                ch->y1 = va_arg(ap, s32);
                break;
            case 15:
                ch->clipRatio = va_arg(ap, s32);
                if (ch->clipRatio > 6) {
                    ch->clipRatio = 6;
                }
                if (ch->clipRatio <= 0) {
                    ch->clipRatio = 1;
                }
                break;
            case 14:
                ch->mode = va_arg(ap, s32);
                break;
            case 16:
                func_CHAN_00288(chanId, 6, &handle, 0);
                on = va_arg(ap, s32);
                if (handle != 0) {
                    if (D_CHAN_B00008 == 0 && on != 0) {
                        D_CHAN_B0000C->unk10(handle, func_CHAN_018D8, 0, 25);
                        D_CHAN_B0000C->unk10(handle, func_CHAN_01A4C, 0, 250);
                    } else if (D_CHAN_B00008 != 0 && on == 0) {
                        D_CHAN_B0000C->unk14(handle, func_CHAN_018D8);
                        D_CHAN_B0000C->unk14(handle, func_CHAN_01A4C);
                    }
                    D_CHAN_B00008 = on;
                }
                break;
        }
    }
}

void func_CHAN_00AD4(s32 chanId, s32 mode) {
    func_CHAN_005DC(chanId, 14, mode, 0);
}

void func_CHAN_00AFC(s32 chanId, f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far) {
    func_CHAN_005DC(chanId, 4, left, right, bottom, top, near, far, 0);
}

void func_CHAN_00B70(s32 chanId, s32 x0, s32 x1, s32 y0, s32 y1) {
    func_CHAN_005DC(chanId, 5, x0, x1, y0, y1, 0);
}

void func_CHAN_00BB8(s32 chanId, s32 which, void (*func)(s32)) {
    Channel *ch = &D_CHAN_B00000[chanId];

    switch (which) {
        case 0:
            if (func != NULL) {
                D_CHAN_B0000C->unk10(ch->cbHandle, func, 0, 1);
                ch->unk220 = func;
            } else if (ch->unk220 != NULL) {
                D_CHAN_B0000C->unk14(ch->cbHandle, ch->unk220);
                ch->unk220 = NULL;
            }
            break;
        case 1:
            if (func != NULL) {
                D_CHAN_B0000C->unk10(ch->cbHandle, func, 0, 255);
                ch->unk224 = func;
            } else if (ch->unk224 != NULL) {
                D_CHAN_B0000C->unk14(ch->cbHandle, ch->unk224);
                ch->unk224 = NULL;
            }
            break;
    }
}

s32 func_CHAN_00CCC(void) {
    Channel *ch = NULL;
    s32 *cfg = func_80003B64(11);
    s32 i;

    for (i = 0; i < D_CHAN_B00004; i++) {
        if (!(D_CHAN_B00000[i].flags & 1)) {
            D_CHAN_B00000[i].flags = 1;
            ch = &D_CHAN_B00000[i];
            break;
        }
    }
    if (ch == NULL) {
        return -1;
    }
    ch->cbHandle = D_CHAN_B0000C->unk04(cfg != NULL ? cfg[1] : 20);
    ch->x0 = 0;
    ch->x1 = D_CHAN_B0001C->unk88() - 1;
    ch->y0 = 0;
    ch->y1 = D_CHAN_B0001C->unk84() - 1;
    ch->clipRatio = 2;
    D_CHAN_B00010->identity(&ch->view);
    D_CHAN_B00010->identity(&ch->camera);
    D_CHAN_B00010->identity(&ch->proj);
    if (ch->cbHandle == 0) {
        ch->mode = 0;
        ch = NULL;
    }
    D_CHAN_B0000C->unk10(ch->cbHandle, func_CHAN_00EFC, 0, 30);
    D_CHAN_B0000C->unk10(ch->cbHandle, func_CHAN_00EFC, 0, 200);
    return i;
}

void func_CHAN_00E7C(s32 chanId) {
    Channel *ch;

    if (chanId >= 0 && chanId < D_CHAN_B00004) {
        ch = &D_CHAN_B00000[chanId];
        ch->mode = 0;
        ch->flags = 0;
        if (ch->cbHandle != 0) {
            D_CHAN_B0000C->unk08(ch->cbHandle);
            ch->cbHandle = 0;
        }
    }
}

void func_CHAN_00EFC(s32 chanId) {
    Gfx **dl = D_CHAN_B0001C->unk08();

    D_CHAN_B00020->unk3C();
    switch (D_CHAN_B00000[chanId].clipRatio) {
        case 1:
            gSPClipRatio((*dl)++, FRUSTRATIO_1);
            break;
        case 2:
            gSPClipRatio((*dl)++, FRUSTRATIO_2);
            break;
        case 3:
            gSPClipRatio((*dl)++, FRUSTRATIO_3);
            break;
        case 4:
            gSPClipRatio((*dl)++, FRUSTRATIO_4);
            break;
        case 5:
            gSPClipRatio((*dl)++, FRUSTRATIO_5);
            break;
        case 6:
            gSPClipRatio((*dl)++, FRUSTRATIO_6);
            break;
    }
}

void func_CHAN_01278(s32 chanId) {
    Channel *ch;
    Mtx4F m1;
    Mtx4F m2;

    if (chanId >= 0 && chanId < D_CHAN_B00004) {
        ch = &D_CHAN_B00000[chanId];
        if (ch->mode & 2) {
            D_CHAN_B0001C->unk58(ch->x0, ch->x1, ch->y0, ch->y1);
            D_CHAN_B00010->unk74(&ch->proj);
            D_CHAN_B00010->unk04(ch->camera.m[3][0], ch->camera.m[3][1], ch->camera.m[3][2]);
            D_CHAN_B00010->unk08(&m1, &ch->camera);
            D_CHAN_B00010->invert(&m2, &m1);
            D_CHAN_B00010->unk7C(&m2);
            D_CHAN_B0001C->unk60(131072.0f / (ch->far + ch->near));
            if (!(ch->mode & 4)) {
                D_CHAN_B0001C->unk64();
            }
            D_CHAN_B0000C->unk0C(ch->cbHandle, chanId);
            D_CHAN_B00010->unk70();
        }
    }
}

void func_CHAN_01414(s32 chanId, Mtx4F *m) {
    Channel *ch;

    if (chanId >= 0 && chanId < D_CHAN_B00004) {
        ch = &D_CHAN_B00000[chanId];
        D_CHAN_B00010->copy(&ch->camera, m);
        D_CHAN_B00010->invert(&ch->view, m);
        ch->pos.x = m->m[3][0];
        ch->pos.y = m->m[3][1];
        ch->pos.z = m->m[3][2];
        ch->up.x = m->m[1][0];
        ch->up.y = m->m[1][1];
        ch->up.z = m->m[1][2];
        func_CHAN_01658(chanId);
    }
}

s32 func_CHAN_014E8(s32 chanId, f32 x, f32 y, f32 z, f32 radius) {
    Channel *ch;
    s32 i;
    Vec3F *n;
    f32 dist;

    if (chanId >= 0 && chanId < D_CHAN_B00004) {
        ch = &D_CHAN_B00000[chanId];
        for (i = 0; i < 6; i++) {
            n = &ch->worldNormals[i];
            if (i == 5) {
                x += n->x * ch->far;
                y += n->y * ch->far;
                z += n->z * ch->far;
            }
            dist = (n->x * x) + (n->y * y) + (n->z * z);
            if (dist + radius < 0.0f) {
                return 0;
            }
        }
    }
    return 1;
}

void func_CHAN_01658(s32 chanId) {
    Channel *ch = &D_CHAN_B00000[chanId];
    Vec3F *normal;
    f32 scale;
    f32 left;
    f32 right;
    f32 bottom;
    f32 top;
    s32 i;
    Vec3F *normal4;
    Vec3F *p;
    Mtx4F m;

    p = (Vec3F *)((u8 *)&ch->points[2] + ((s32)&D_CHAN_B00014 & chanId) * 0);
    scale = ch->far / ch->near;
    left = ch->left * scale;
    right = ch->right * scale;
    bottom = ch->bottom * scale;
    top = ch->top * scale;
    ch->points[0].x = right;
    ch->points[0].y = ch->far;
    ch->points[0].z = bottom;
    ch->points[1].x = right;
    ch->points[1].y = ch->far;
    ch->points[1].z = top;
    p->x = left;
    p->y = ch->far;
    p->z = top;
#line 629
    i = 0;
#line 615
    ch->points[3].z = bottom;
    ch->points[3].y = ch->far;
    ch->points[3].x = left;
    ch->points[4].z = 0.0f;
    ch->points[4].y = ch->far;
    ch->points[4].x = 0.0f;
    ch->points[5].z = 0.0f;
    ch->points[5].y = 0.0f;
    ch->points[5].x = 0.0f;
    do {
        p = &ch->points[i];
        normal = &ch->normals[i];
        D_CHAN_B00014->cross(normal, &ch->points[(i + 1) % 4], p);
        D_CHAN_B00014->normal(normal, normal);
    } while (++i < 4);
    // How this function matches: `i = 0` among the corner stores
    // makes the counter interfere with the third corner pointer (v1); its #line pin to the
    // loop's while line schedules it after the preheader loads; the zero-valued byte offset in
    // the first statement references &D_CHAN_B00014 early, lengthening its range so that its
    // priority falls below ch's (ch s3, table s4). The pins above use absolute line numbers.
    normal4 = &ch->normals[4];
    D_CHAN_B00014->copy(normal4, &ch->points[4]);
    D_CHAN_B00014->normal(normal4, normal4);
    ch->normals[5].x = -normal4->x;
    ch->normals[5].y = -normal4->y;
    ch->normals[5].z = -normal4->z;
    D_CHAN_B00010->copy(&m, &ch->camera);
    for (i = 0; i < 6; i++) {
        D_CHAN_B00010->localToWorld(&m, &ch->worldPoints[i], &ch->points[i]);
    }
    m.m[3][0] = m.m[3][1] = m.m[3][2] = 0.0f;
    for (i = 0; i < 6; i++) {
        D_CHAN_B00010->localToWorld(&m, &ch->worldNormals[i], &ch->normals[i]);
    }
}

void func_CHAN_018D8(s32 chanId) {
    Mtx4F proj;
    Mtx4F view;
    Channel *ch = &D_CHAN_B00000[chanId];
    f32 size = 2.0f * ch->far;

    D_CHAN_B00028->unk0C(1.0f, 1.0f, 1.0f, 1.0f);
    D_CHAN_B00028->unk10(0, 0, 320, 240);
    D_CHAN_B00010->ortho(&proj, -size, size, -size, size, 10000.0f, -10000.0f);
    D_CHAN_B00010->rotate(&proj, 1.5707963f, 'x');
    D_CHAN_B00010->unk74(&proj);
    D_CHAN_B00010->identity(&view);
    view.m[3][0] = -ch->camera.m[3][0];
    view.m[3][1] = -ch->camera.m[3][1];
    D_CHAN_B00010->unk7C(&view);
    D_CHAN_B00010->unk04(0.0f, 0.0f, 0.0f);
}

void func_CHAN_01A4C(s32 chanId) {
    Channel *ch = &D_CHAN_B00000[chanId];

    D_CHAN_B0001C->unk64();
    D_CHAN_B00020->unk44(0.0f, 0.0f);
    D_CHAN_B00020->unk50();
    D_CHAN_B00020->unk0C(0x820FFF);
    D_CHAN_B00020->unk10(0xB27C0000);
    D_CHAN_B00024->unk0C();
    D_CHAN_B00024->unk04(ch->worldPoints[5].x, ch->worldPoints[5].y, 1000, 0, 0, 255, 0, 0, 128);
    D_CHAN_B00024->unk04(ch->worldPoints[1].x, ch->worldPoints[1].y, 1000, 0, 0, 255, 0, 0, 128);
    D_CHAN_B00024->unk04(ch->worldPoints[2].x, ch->worldPoints[2].y, 1000, 0, 0, 255, 0, 0, 128);
    D_CHAN_B00024->unk20();
    D_CHAN_B00020->unk54();
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(ChanInterface *);
    s32 unk8;
} D_CHAN_D00000 = { 0x30, 0, func_CHAN_00000, 0 };

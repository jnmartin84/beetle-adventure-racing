// tdata.o: track data (tdta): the track's centre line loaded from a UVTT file (segments of
// points), track positions (point + fraction along it + lateral offset), shortcut and warp
// zones, the .TED editor file loader, the debug centre-line drawing and the minimap
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// a point of the centre line: segment number and point index within it, passed by value
typedef struct {
    s16 seg;
    s16 idx;
} TrackId;

typedef struct {
    /* 0x00 */ TrackId id;
    /* 0x04 */ f32 dist; // distance along the track
    /* 0x08 */ f32 lat;  // lateral offset, -1 to 1 across the width
    /* 0x0C */ u16 frac; // fraction of the point's length, 0 to 65535
} TrackPos; // size = 0x10

typedef struct {
    /* 0x00 */ Vec3F up;
    /* 0x0C */ Vec3F pos;
    /* 0x18 */ Vec3F fwd;
    /* 0x24 */ Vec3F side;
    /* 0x30 */ f32 len;
    /* 0x34 */ f32 width;
} TrackPoint; // size = 0x38

typedef struct {
    s32 start;
    s32 count;
} TrackSeg;

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u32 nsegs;
    /* 0x08 */ TrackPoint *points;
    /* 0x0C */ TrackSeg *segs;
} TrackFile;

// a distance window that resets the position (func_tdta_01C70)
typedef struct Warp {
    f32 min;
    f32 max;
    struct Warp *next;
} Warp; // size = 0xC

// a square zone that moves a position along the track (func_tdta_01C58)
typedef struct Shortcut {
    /* 0x00 */ f32 x, y;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 minDist;
    /* 0x10 */ f32 maxDist;
    /* 0x14 */ f32 target;
    /* 0x18 */ struct Shortcut *next;
} Shortcut;

// a box and distance window that moves a position along the track (func_tdta_027B8)
typedef struct {
    /* 0x00 */ Vec3F min;
    /* 0x0C */ Vec3F max;
    /* 0x18 */ f32 minDist;
    /* 0x1C */ f32 maxDist;
    /* 0x20 */ f32 target;
} WarpBox; // size = 0x24

// a car, fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x100];
    /* 0x100 */ TrackPos pos;
    /* 0x110 */ u8 pad110[0x348 - 0x110];
    /* 0x348 */ Vec3F worldPos;
    /* 0x354 */ u8 pad354[0x3D0 - 0x354];
    /* 0x3D0 */ f32 heading;
} Car;

// the viewer the minimap is drawn for
typedef struct {
    /* 0x00 */ Car *track; // the car whose track position centres the map
    /* 0x04 */ Car *car;   // the car whose position and heading orient the map
} MapViewer;

// ai.o's list of cars (slot 0x48)
typedef struct AiNode {
    /* 0x00 */ u8 pad0[0xC];
    /* 0x0C */ struct AiNode *next;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ Car *car;
} AiNode;

typedef struct {
    /* 0x00 */ void (*unload)(void);
    /* 0x04 */ void (*load)(s32 idx);
    /* 0x08 */ void (*advance)(TrackPos *pos, f32 dist, Vec3F *p);
    /* 0x0C */ TrackId (*getPoint)(TrackPos *pos, Vec3F *p, Vec3F *up);
    /* 0x10 */ void (*init)(TrackPos *pos);
    /* 0x14 */ void (*unk14)(s32, s32, s32);
    /* 0x18 */ void (*unk18)(s32, void *);
    /* 0x1C */ void (*unk1C)(void);
    /* 0x20 */ s32 (*unk20)(void);
    /* 0x24 */ void (*unk24)(void);
    /* 0x28 */ s32 (*count)(void);
    /* 0x2C */ Vec3F (*pointPos)(s32 n);
    /* 0x30 */ void (*unk30)(s32, s32, s32);
    /* 0x34 */ TrackPoint *(*matrix)(TrackPos *pos, Mtx4F *m);
    /* 0x38 */ f32 (*distance)(TrackId id);
    /* 0x3C */ f32 (*heading)(TrackId id);
    /* 0x40 */ f32 (*slope)(TrackId id);
    /* 0x44 */ void (*direction)(TrackPos *pos, f32 *heading, f32 *slope);
    /* 0x48 */ f32 (*unk48)(TrackId id);
    /* 0x4C */ TrackId (*fromIndex)(s32 n);
    /* 0x50 */ s32 (*toIndex)(TrackId id);
    /* 0x54 */ TrackId (*next)(TrackId id);
    /* 0x58 */ TrackId (*prev)(TrackId id);
    /* 0x5C */ TrackPoint *(*point)(TrackId id);
    /* 0x60 */ void (*addShortcut)(Shortcut *s);
    /* 0x64 */ void (*addWarp)(f32 min, f32 max);
    /* 0x68 */ void (*applyWarps)(TrackPos *pos);
    /* 0x6C */ void (*minimap)(MapViewer *v, u8 *img, s32 w, s32 h);
    /* 0x70 */ void (*setWarpBoxes)(s32 count, WarpBox *boxes);
    /* 0x74 */ void (*applyWarpBoxes)(Mtx4F *m, TrackPos *pos);
} TdataInterface;

// a light of the .TED editor file (version 3)
typedef struct {
    /* 0x00 */ Vec3F pos;
    /* 0x0C */ Vec3F col1;
    /* 0x18 */ Vec3F col2;
    /* 0x24 */ f32 range;
    /* 0x28 */ u8 flag;
} TedLight; // size = 0x2C

// an object of the .TED editor file
typedef struct {
    /* 0x00 */ u8 unk0;
    /* 0x01 */ u8 id;
    /* 0x02 */ u8 pad2[6];
    /* 0x08 */ Vec3F pos;
    /* 0x14 */ f32 rotZ;
    /* 0x18 */ f32 rotX;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ Vec3F scale;
} TedObject; // size = 0x2C

// a battle item of the .TED editor file
typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ u8 data[0xC];
} TedItem; // size = 0x10

// the host file interface handed out by misc.o slot 0xF0 (development builds)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*read)(s32 fd, void *buf, s32 size);
    s32 (*open)(char *name, s32 flags, s32 mode);
    void (*close)(s32 fd);
} HostIO;

// the scene's current level (scene.o slot 0x2C's object), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ char name[0xF];
    /* 0x13 */ u8 unk13;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
} SceneLevel;

// interface table of scene.o (scen)
typedef struct {
    void *unk00[0x2C / 4];
    SceneLevel *unk2C;
} ScenInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(Mtx4F *dst, Mtx4F *src);
    void *unk0C[(0x1C - 0xC) / 4];
    void (*setIdentity)(Mtx4F *m);
    void *unk20[(0x28 - 0x20) / 4];
    void (*rotate)(Mtx4F *m, f32 angle, s32 axis);
    void *unk2C;
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[(0x48 - 0x34) / 4];
    void (*transform)(Mtx4F *m, Vec3F *dst, Vec3F *src);
    void *unk4C[(0x68 - 0x4C) / 4];
    void (*push)(Mtx4F *m, u16 flags);
    void *unk6C;
    void (*pop)(void);
} FmtxInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00[0x48 / 4];
    AiNode *(*cars)(void);
} AimdInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void (*unk00)(void);
    s16 (*vtx)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08[(0x14 - 0x8) / 4];
    void (*beginTmesh)(void);
    void (*endTmesh)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0x10 / 4];
    void (*set)(s32 flags);
    void (*clear)(s32 flags);
    void *unk18[(0x50 - 0x18) / 4];
    void (*push)(void);
    void (*pop)(void);
} StatInterface;

// interface table of light.o (lght)
typedef struct {
    void *unk00[0xC / 4];
    void (*add)(f32 x, f32 y, f32 z, f32 range, f32 r2, f32 g2, f32 b2, f32 r1, f32 g1, f32 b1, s32 flag);
} LghtInterface;

// interface table of smack.o (smak)
typedef struct {
    void *unk00;
    void (*add)(s32 id, Mtx4F *m);
} SmakInterface;

// interface table of battle.o (batl)
typedef struct {
    void *unk00[0x10 / 4];
    void (*addItem)(s32 kind, void *data);
} BatlInterface;

// interface table of uvfvec_rom.o (FVEC)
typedef struct {
    void *unk00[0x8 / 4];
    s32 (*normal)(Vec3F *vd, Vec3F *va);
    void *unk0C[(0x18 - 0xC) / 4];
    f32 (*dot)(Vec3F *a, Vec3F *b);
    void *unk1C[(0x24 - 0x1C) / 4];
    void (*cross)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*add)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void *unk2C[(0x34 - 0x2C) / 4];
    void (*sub)(Vec3F *vd, Vec3F *va, Vec3F *vb);
    void (*scale)(Vec3F *vd, Vec3F *va, f32 s);
} FvecInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x68 / 4];
    f32 (*atan2)(f32 y, f32 x);
    void *unk6C[(0xE0 - 0x6C) / 4];
    void (*lerp)(Vec3F *vd, Vec3F *va, Vec3F *vb, f32 t);
    void *unkE4[(0xF0 - 0xE4) / 4];
    HostIO *(*hostOpen)(void);
    void (*hostClose)(void);
    void *unkF8[(0x118 - 0xF8) / 4];
    s32 (*line)(u8 *img, s32 color, s16 x0, s16 y0, s32 x1, s32 y1, s16 w, s16 h);
} MiscInterface;

extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FvecInterface *D_80025C04;  // uvfvec_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern MiscInterface *D_80025C80;  // misc.o
extern ScenInterface *D_80025C84;  // scene.o
extern LghtInterface *D_80025C8C;  // light.o
extern SmakInterface *D_80025CA4;  // smack.o
extern AimdInterface *D_80025CAC;  // ai.o
extern TdataInterface *D_80025CB0; // tdata.o
extern BatlInterface *D_80025CD8;  // battle.o
extern s32 D_80025DA4;

extern int sprintf(char *s, const char *fmt, ...);

void func_tdta_0018C(void);
void func_tdta_00194(s32 idx);
void func_tdta_00234(TrackPos *pos, f32 dist, Vec3F *p);
TrackId func_tdta_00738(TrackPos *pos, Vec3F *p, Vec3F *up);
void func_tdta_0087C(TrackPos *pos);
void func_tdta_00898(s32 arg0, s32 arg1, s32 arg2);
void func_tdta_008B8(s32 arg0, void *arg1);
void func_tdta_008C4(void);
void func_tdta_008CC(void);
void func_tdta_008D4(void);
s32 func_tdta_009A8(void);
void func_tdta_009B0(void);
void func_tdta_00DB4(s32 arg0, s32 arg1, s32 arg2);
s32 func_tdta_01254(void);
Vec3F func_tdta_01294(s32 n);
void func_tdta_01344(s32 arg0, s32 arg1, s32 arg2);
s32 func_tdta_01354(TrackId *first, TrackId *mid, TrackId *last, s32 center, s32 count);
TrackPoint *func_tdta_013EC(TrackPos *pos, Mtx4F *m);
f32 func_tdta_01524(TrackId id);
f32 func_tdta_01588(TrackId id);
f32 func_tdta_015F0(TrackId id);
void func_tdta_01638(TrackPos *pos, f32 *heading, f32 *slope);
f32 func_tdta_01860(TrackId id);
TrackId func_tdta_0186C(s32 n);
s32 func_tdta_01904(TrackId id);
TrackId func_tdta_01998(TrackId id);
TrackId func_tdta_01A0C(TrackId id);
TrackPoint *func_tdta_01A80(TrackId id);
void func_tdta_01ADC(TrackPos *pos, Vec3F *p);
void func_tdta_01C58(Shortcut *s);
void func_tdta_01C70(f32 min, f32 max);
void func_tdta_01CBC(TrackPos *pos);
void func_tdta_01D38(MapViewer *v, u8 *img, s32 w, s32 h);
void func_tdta_02388(s16 x, s16 y, u8 *buf, s16 stride);
void func_tdta_027B8(s32 count, WarpBox *boxes);
void func_tdta_027CC(Mtx4F *m, TrackPos *pos);

static s32 D_tdta_B00000;
static Warp *D_tdta_B00004;
static Shortcut *D_tdta_B00008;
static TrackFile *D_tdta_B0000C;
static s32 D_tdta_B00010; // total point count
static f32 *D_tdta_B00014; // distance at each point
static HostIO *D_tdta_B00018;

// debug colours of the centre-line drawing, one per point modulo 4
Vec3F D_tdta_D00000[4] = {
    { 0.0f, 0.0f, 255.0f },
    { 0.0f, 255.0f, 0.0f },
    { 255.0f, 0.0f, 0.0f },
    { 255.0f, 255.0f, 0.0f },
};


void func_tdta_00000(TdataInterface *iface) {
    uvFtSetCurrent(iface);
    iface->load = func_tdta_00194;
    iface->advance = func_tdta_00234;
    iface->getPoint = func_tdta_00738;
    iface->init = func_tdta_0087C;
    iface->unk14 = func_tdta_00898;
    iface->unk18 = func_tdta_008B8;
    iface->unk1C = func_tdta_008C4;
    iface->unk20 = func_tdta_009A8;
    iface->unk24 = func_tdta_009B0;
    iface->unload = func_tdta_0018C;
    iface->count = func_tdta_01254;
    iface->toIndex = func_tdta_01904;
    iface->pointPos = func_tdta_01294;
    iface->next = func_tdta_01998;
    iface->unk30 = func_tdta_01344;
    iface->prev = func_tdta_01A0C;
    iface->matrix = func_tdta_013EC;
    iface->point = func_tdta_01A80;
    iface->distance = func_tdta_01524;
    iface->addShortcut = func_tdta_01C58;
    iface->heading = func_tdta_01588;
    iface->addWarp = func_tdta_01C70;
    iface->slope = func_tdta_015F0;
    iface->applyWarps = func_tdta_01CBC;
    iface->direction = func_tdta_01638;
    iface->minimap = func_tdta_01D38;
    iface->unk48 = func_tdta_01860;
    iface->setWarpBoxes = func_tdta_027B8;
    iface->fromIndex = func_tdta_0186C;
    iface->applyWarpBoxes = func_tdta_027CC;
}

void func_tdta_0018C(void) {
}

void func_tdta_00194(s32 idx) {
    u32 i;

    D_tdta_B0000C = uvFtAcquire('UVTT', idx);
    D_tdta_B00010 = 0;
    for (i = 0; i < D_tdta_B0000C->nsegs; i++) {
        D_tdta_B00010 += D_tdta_B0000C->segs[i].count;
    }
    D_tdta_B00014 = _uvMemAllocAlign8(D_tdta_B00010 * sizeof(f32));
    func_tdta_008D4();
}

void func_tdta_00234(TrackPos *pos, f32 dist, Vec3F *p) {
    static s32 D_tdta_B0001C;
    SceneLevel *level;
    TrackPoint *pt;
    TrackId next;
    TrackId id;
    f32 t;
    f32 f;
    s32 dir;
    s32 frac;
    Vec3F d;
    f32 lat;
    Vec3F d2;
    f32 e;

    if (p != NULL) {
        func_tdta_01ADC(pos, p);
    }
    if (D_80025DA4 != 0 && dist > 0.0f) {
        level = D_80025C84->unk2C;
        if (level->unk13 >= 2 && level->unk18 < pos->dist) {
            D_80025CB0->advance(pos, level->unk14 - level->unk18, p);
        }
    }
    id = pos->id;
    frac = pos->frac;
    pt = func_tdta_01A80(id);
    t = pt->len * (frac / 65535.0f);
    t += dist;
    while (t >= pt->len) {
        t -= pt->len;
        next = func_tdta_01998(id);
        if (next.seg != -1 && next.idx != -1) {
            id = next;
            pt = func_tdta_01A80(id);
        } else {
            if (D_tdta_B0001C == 0) {
                D_tdta_B0001C = 1;
            }
            break;
        }
    }
    while (t < 0.0f) {
        next = func_tdta_01A0C(id);
        if (next.seg == -1 || next.idx == -1) {
            break;
        }
        id = next;
        pt = func_tdta_01A80(id);
        t += pt->len;
    }
    if (p != NULL) {
        dir = 0;
        while (TRUE) {
            d.x = p->x - pt->pos.x;
            d.y = p->y - pt->pos.y;
            d.z = p->z - pt->pos.z;
            f = D_80025C04->dot(&pt->fwd, &d) / pt->len;
            if (f < 0.0f) {
                next = func_tdta_01A0C(id);
                if (next.seg == -1 || next.idx == -1) {
                    f = 0.0f;
                    break;
                }
                id = next;
                pt = func_tdta_01A80(id);
                if (dir == 1) {
                    f = 1.0f;
                    break;
                }
                dir = -1;
            } else if (f > 1.0f) {
                next = func_tdta_01998(id);
                if (next.seg == -1 || next.idx == -1) {
                    f = 1.0f;
                    break;
                }
                id = next;
                pt = func_tdta_01A80(id);
                if (dir == -1) {
                    f = 0.0f;
                    break;
                }
                dir = 1;
            } else {
                break;
            }
        }
        frac = f * 65535.0f;
    } else {
        frac = (t / pt->len) * 65535.0f;
    }
    pos->frac = frac;
    pos->id = id;
    pos->dist = func_tdta_01524(id) + (frac / 65535.0f) * pt->len;
    if (p != NULL) {
        pt = func_tdta_01A80(id);
        d2.x = p->x - pt->pos.x;
        d2.y = p->y - pt->pos.y;
        d2.z = p->z - pt->pos.z;
        pos->lat = 2.0f * (D_80025C04->dot(&pt->side, &d2) / pt->width);
    }
}

TrackId func_tdta_00738(TrackPos *pos, Vec3F *p, Vec3F *up) {
    TrackPoint *pt;
    f32 along;
    f32 across;
    s32 frac;
    s32 unused;
    TrackId id;

    frac = pos->frac;
    id = pos->id;
    pt = func_tdta_01A80(id);
    along = pt->len * (frac / 65535.0f);
    across = pos->lat * 0.5f * pt->width;
    if (p != NULL) {
        p->x = pt->pos.x + pt->fwd.x * along + pt->side.x * across;
        p->y = pt->pos.y + pt->fwd.y * along + pt->side.y * across;
        p->z = pt->pos.z + pt->fwd.z * along + pt->side.z * across;
    }
    if (up != NULL) {
        up->x = pt->up.x;
        up->y = pt->up.y;
        up->z = pt->up.z;
    }
    return id;
}

void func_tdta_0087C(TrackPos *pos) {
    pos->id.seg = 0;
    pos->id.idx = 0;
    pos->frac = 0;
    pos->lat = 0.0f;
    pos->dist = 0.0f;
}

void func_tdta_00898(s32 arg0, s32 arg1, s32 arg2) {
    func_tdta_00DB4(arg0, arg1, arg2);
}

void func_tdta_008B8(s32 arg0, void *arg1) {
}

void func_tdta_008C4(void) {
}

void func_tdta_008CC(void) {
}

void func_tdta_008D4(void) {
    TrackPoint *pt;
    TrackId id;
    f32 d;
    s32 i;

    d = 0.0f;
    i = 0;
    id.seg = 0;
    id.idx = 0;
    for (; i < D_tdta_B00010; id = func_tdta_01998(id)) {
        pt = func_tdta_01A80(id);
        D_tdta_B00014[i++] = d;
        d += pt->len;
    }
}

s32 func_tdta_009A8(void) {
    return 0;
}

void func_tdta_009B0(void) {
    char name[128];
    u8 version;
    s32 fd;
    u8 i;
    u8 count;
    TedLight light;
    TedObject obj;
    TedItem item1;
    TedItem item2;
    Mtx4F m;

    D_tdta_B00018 = D_80025C80->hostOpen();
    sprintf(name, "%s%4.4s.TED", "$WORKAREA/data/src/trackdata/", D_80025C84->unk2C->name);
    fd = D_tdta_B00018->open(name, 0, 0666);
    if (fd < 0) {
        return;
    }
    D_tdta_B00018->read(fd, &version, 1);
    if (version != 3) {
        D_tdta_B00018->close(fd);
        D_80025C80->hostClose();
        return;
    }
    D_tdta_B00018->read(fd, &count, 1);
    for (i = 0; i < count; i++) {
        D_tdta_B00018->read(fd, &light, sizeof(light));
        D_80025C8C->add(light.pos.x, light.pos.y, light.pos.z, light.range, light.col2.x, light.col2.y,
                        light.col2.z, light.col1.x, light.col1.y, light.col1.z, light.flag);
    }
    D_tdta_B00018->read(fd, &count, 1);
    for (i = 0; i < count; i++) {
        D_tdta_B00018->read(fd, &obj, sizeof(obj));
        D_80025BFC->setIdentity(&m);
        m.m[3][0] = obj.pos.x;
        m.m[3][1] = obj.pos.y;
        m.m[3][2] = obj.pos.z;
        D_80025BFC->rotate(&m, obj.rotZ, 'z');
        D_80025BFC->rotate(&m, obj.rotX, 'x');
        D_80025BFC->scale(&m, obj.scale.x, obj.scale.y, obj.scale.z);
        D_80025CA4->add(obj.id, &m);
    }
    D_tdta_B00018->read(fd, &count, 1);
    for (i = 0; i < count; i++) {
        D_tdta_B00018->read(fd, &item1, sizeof(item1));
        D_80025CD8->addItem(1, item1.data);
    }
    D_tdta_B00018->read(fd, &count, 1);
    for (i = 0; i < count; i++) {
        D_tdta_B00018->read(fd, &item2, sizeof(item2));
        D_80025CD8->addItem(0, item2.data);
    }
    D_tdta_B00018->close(fd);
    D_80025C80->hostClose();
}

// debug drawing of the centre line around point center: one quad per point, coloured by point.
// The zero-product term `(s32)(z * k) * 0` in the texture coordinate keeps z live across the
// vertex calls of the inner loop (it varies with k, so it is not moved out of the loop, and it
// folds to nothing): z then takes a callee-saved register before x, y, sx and sy, and the 10.0
// constant is no longer held in one, as in the ROM. `color` is unused; it keeps the ROM's frame.
void func_tdta_00DB4(s32 arg0, s32 center, s32 count) {
    s32 i;
    s32 j;
    s32 k;
    Vec3F *color;
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    s32 iz;
    TrackId first;
    TrackId mid;
    TrackId last;
    TrackId id;
    Mtx4F m2;
    Mtx4F m1;
    TrackId ids[2];
    TrackPoint *pts[2];
    f32 sx;
    f32 sy;
    s32 pad2;
    Vec3F side;
    f32 pad3;

    D_80025C44->push();
    D_80025C44->set(0x80B80000);
    D_80025C44->clear(0xFFF);
    D_80025BFC->setIdentity(&m1);
    D_80025BFC->scale(&m1, 0.1f, 0.1f, 0.1f);
    D_80025BFC->unk08(&m2, &m1);
    D_80025BFC->push(&m2, 1);
    count = func_tdta_01354(&first, &mid, &last, center, count);
    id = first;
    if (func_tdta_01998(last).seg == -1 || func_tdta_01998(last).idx == -1) {
        count--;
    }
    for (i = 0; i < count; i++) {
        ids[0] = id;
        ids[1] = func_tdta_01998(id);
        pts[0] = func_tdta_01A80(ids[0]);
        pts[1] = func_tdta_01A80(ids[1]);
        D_80025C38->beginTmesh();
        for (j = 0; j < 2; j++) {
            side = pts[j]->side;
            w = func_tdta_01860(ids[j]);
            x = pts[j]->pos.x + w * side.x;
            y = pts[j]->pos.y + w * side.y;
            z = pts[j]->pos.z + w * side.z;
            sx = side.x;
            sy = side.y;
            for (k = 0; k < 2; k++) {
                D_80025C38->vtx(((k ? 1.0f : -1.0f) * sx + x) * 10.0f, ((k ? 1.0f : -1.0f) * sy + y) * 10.0f,
                                10.0f * z, 0 + (s32)(z * k) * 0, 0, D_tdta_D00000[i % 4].x,
                                D_tdta_D00000[i % 4].y, D_tdta_D00000[i % 4].z, 0xFF);
            }
        }
        D_80025C38->endTmesh();
        id = func_tdta_01998(id);
    }
    D_80025C44->pop();
    D_80025BFC->pop();
}

s32 func_tdta_01254(void) {
    s32 total;
    u32 i;

    total = 0;
    for (i = 0; i < D_tdta_B0000C->nsegs; i++) {
        total += D_tdta_B0000C->segs[i].count;
    }
    return total;
}

static Vec3F D_tdta_D00030 = { 0.0f, 0.0f, 0.0f };

Vec3F func_tdta_01294(s32 n) {
    Vec3F zero = D_tdta_D00030;
    TrackId id;
    TrackPoint *pt;

    id = func_tdta_0186C(n);
    pt = func_tdta_01A80(id);
    if (pt == NULL) {
        return zero;
    }
    return pt->pos;
}

void func_tdta_01344(s32 arg0, s32 arg1, s32 arg2) {
}

s32 func_tdta_01354(TrackId *first, TrackId *mid, TrackId *last, s32 center, s32 count) {
    s32 start;
    s32 end;

    start = center - count / 2;
    end = start + count;
    if (start <= 0) {
        start = 0;
    }
    if (end >= D_tdta_B00010 - 1) {
        end = D_tdta_B00010 - 1;
    }
    *first = func_tdta_0186C(start);
    *mid = func_tdta_0186C(center);
    *last = func_tdta_0186C(end);
    return end - start;
}

TrackPoint *func_tdta_013EC(TrackPos *pos, Mtx4F *m) {
    Vec3F up;
    Vec3F p;
    Vec3F *fwd;
    Vec3F side;
    TrackId id;
    TrackPoint *pt;

    D_80025BFC->setIdentity(m);
    id = func_tdta_00738(pos, &p, &up);
    pt = func_tdta_01A80(id);
    fwd = &pt->fwd;
    D_80025C04->cross(&side, fwd, &up);
    *(Vec3F *)m->m[0] = side;
    *(Vec3F *)m->m[1] = *fwd;
    *(Vec3F *)m->m[2] = up;
    *(Vec3F *)m->m[3] = p;
    p = *(Vec3F *)m->m[3];
    *(Vec3F *)m->m[3] = p;
    return pt;
}

f32 func_tdta_01524(TrackId id) {
    s32 n;

    n = func_tdta_01904(id);
    if (n < D_tdta_B00010) {
        return D_tdta_B00014[n];
    }
    return 0.0f;
}

f32 func_tdta_01588(TrackId id) {
    TrackPoint *pt;

    pt = func_tdta_01A80(id);
    if (pt == NULL) {
        return 0.0f;
    }
    return D_80025C80->atan2(-pt->fwd.x, pt->fwd.y);
}

f32 func_tdta_015F0(TrackId id) {
    TrackPoint *pt;
    f32 slope;

    pt = func_tdta_01A80(id);
    if (pt == NULL) {
        return 0.0f;
    }
    slope = pt->fwd.z;
    return slope;
}

void func_tdta_01638(TrackPos *pos, f32 *heading, f32 *slope) {
    TrackId id;
    TrackPoint *pt;
    TrackPoint *other;
    Vec3F dir;
    f32 t;

    pt = func_tdta_01A80(pos->id);
    t = pos->frac;
    t /= 65535.0f;
    if (t < 0.5f) {
        id = func_tdta_01A0C(pos->id);
        other = func_tdta_01A80(id);
        if (other != NULL) {
            D_80025C80->lerp(&dir, &other->fwd, &pt->fwd, t + 0.5f);
            D_80025C04->normal(&dir, &dir);
        } else {
            dir = pt->fwd;
        }
    } else {
        id = func_tdta_01998(pos->id);
        other = func_tdta_01A80(id);
        if (other != NULL) {
            D_80025C80->lerp(&dir, &pt->fwd, &other->fwd, t - 0.5f);
            D_80025C04->normal(&dir, &dir);
        } else {
            dir = pt->fwd;
        }
    }
    *heading = D_80025C80->atan2(-dir.x, dir.y);
    *slope = dir.z;
}

f32 func_tdta_01860(TrackId id) {
    return 0.0f;
}

TrackId func_tdta_0186C(s32 n) {
    TrackId id;

    id.seg = 0;
    id.idx = n;
    while (id.idx >= D_tdta_B0000C->segs[id.seg].count) {
        id.idx -= D_tdta_B0000C->segs[id.seg].count;
        id.seg++;
    }
    return id;
}

s32 func_tdta_01904(TrackId id) {
    s32 i;
    s32 n;

    n = id.idx;
    for (i = 0; i < id.seg; i++) {
        n += D_tdta_B0000C->segs[i].count;
    }
    return n;
}

TrackId func_tdta_01998(TrackId id) {
    id.idx++;
    if (id.idx == D_tdta_B0000C->segs[id.seg].count) {
        id.idx = 0;
        id.seg++;
        if (id.seg == D_tdta_B0000C->nsegs) {
            id.seg = -1;
        }
    }
    return id;
}

TrackId func_tdta_01A0C(TrackId id) {
    id.idx--;
    if (id.idx < 0) {
        id.seg--;
        if (id.seg != -1) {
            id.idx = D_tdta_B0000C->segs[id.seg].count - 1;
        }
    }
    return id;
}

TrackPoint *func_tdta_01A80(TrackId id) {
    if (id.seg == -1 || id.idx == -1) {
        return NULL;
    }
    return &D_tdta_B0000C->points[D_tdta_B0000C->segs[id.seg].start + id.idx];
}

void func_tdta_01ADC(TrackPos *pos, Vec3F *p) {
    TrackId id;
    TrackPoint *pt;
    Shortcut *s;
    f32 d;
    f32 dx;
    f32 dy;

    id = pos->id;
    pt = func_tdta_01A80(id);
    d = func_tdta_01524(id) + (pos->frac / 65535.0f) * pt->len;
    for (s = D_tdta_B00008; s != NULL; s = s->next) {
        dx = (s->x < p->x) ? p->x - s->x : -(p->x - s->x);
        dy = (s->y < p->y) ? p->y - s->y : -(p->y - s->y);
        if (dx < s->radius && dy < s->radius && d < s->maxDist && s->minDist < d) {
            func_tdta_00234(pos, s->target - d, NULL);
            return;
        }
    }
}

void func_tdta_01C58(Shortcut *s) {
    s->next = D_tdta_B00008;
    D_tdta_B00008 = s;
}

void func_tdta_01C70(f32 min, f32 max) {
    Warp *w;

    w = _uvMemAllocAlign8(sizeof(Warp));
    w->min = min;
    w->max = max;
    w->next = D_tdta_B00004;
    D_tdta_B00004 = w;
}

void func_tdta_01CBC(TrackPos *pos) {
    Warp *w;

    for (w = D_tdta_B00004; w != NULL; w = w->next) {
        if (pos->dist < w->min || w->max < pos->dist) {
            continue;
        }
        func_tdta_00234(pos, w->max - pos->dist, NULL);
        return;
    }
}

// draws the minimap into a 4-bit image: 30 points of centre line each way from the viewer's
// track position, then a marker for every other car. The two walks are written differently (the
// first tests the count at the end, the second in the loop condition), the track fraction is
// converted into its own variable, and the segment's two ends are one array (all three decide
// registers or scheduling).
void func_tdta_01D38(MapViewer *v, u8 *img, s32 w, s32 h) {
    s32 unused;
    TrackId cur;
    TrackId id;
    f32 frac;
    f32 len;
    Vec3F carPos;
    Vec3F seg[2]; // the segment being drawn: seg[0] the previous point, seg[1] the next one
    Vec3F p;
    Mtx4F m;
    TrackPoint *pt;
    u8 n;
    AiNode *node;
    s16 x;
    s16 y;
    s32 pad2;
    s32 pad3;

    id = v->track->pos.id;
    if (id.seg == -1 || id.idx == -1) {
        return;
    }
    pt = func_tdta_01A80(id);
    D_80025BFC->setIdentity(&m);
    D_80025BFC->rotate(&m, -v->car->heading, 'z');
    D_80025BFC->transform(&m, &carPos, &v->car->worldPos);
    frac = v->track->pos.frac;
    len = (frac / 65535.0f) * pt->len;
    D_80025C04->scale(&p, &pt->fwd, len);
    D_80025C04->add(&p, &p, &pt->pos);
    D_80025BFC->transform(&m, &p, &p);
    D_80025C04->sub(&p, &p, &carPos);
    seg[0].x = p.x = p.x * 0.14f + 28.0f;
    seg[0].y = p.y = p.y * 0.14f + 16.0f;
    n = 0;
    cur = id;
    while (TRUE) {
        cur = func_tdta_01998(cur);
        if (cur.seg == -1 || cur.idx == -1) {
            break;
        }
        D_80025BFC->transform(&m, &seg[1], &func_tdta_01A80(cur)->pos);
        D_80025C04->sub(&seg[1], &seg[1], &carPos);
        seg[1].x = seg[1].x * 0.14f + 28.0f;
        seg[1].y = seg[1].y * 0.14f + 16.0f;
        if (D_80025C80->line(img, 0x77, seg[0].x, seg[0].y, seg[1].x, seg[1].y, w, h) == 0) {
            n++;
        }
        seg[0] = seg[1];
        if (n >= 30) {
            break;
        }
    }
    n = 0;
    seg[0].x = p.x;
    seg[0].y = p.y;
    cur = id;
    while (n < 30) {
        cur = func_tdta_01A0C(cur);
        if (cur.seg == -1 || cur.idx == -1) {
            break;
        }
        D_80025BFC->transform(&m, &seg[1], &func_tdta_01A80(cur)->pos);
        D_80025C04->sub(&seg[1], &seg[1], &carPos);
        seg[1].x = seg[1].x * 0.14f + 28.0f;
        seg[1].y = seg[1].y * 0.14f + 16.0f;
        if (D_80025C80->line(img, 0x77, seg[0].x, seg[0].y, seg[1].x, seg[1].y, w, h) == 0) {
            n++;
        }
        seg[0] = seg[1];
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->cars();
        for (node = D_80025CAC->cars(); node != NULL; node = node->next) {
            if (v->car == node->car) {
                continue;
            }
            D_80025BFC->transform(&m, &p, &node->car->worldPos);
            D_80025C04->sub(&p, &p, &carPos);
            x = p.x * 0.14f + 28.0f;
            y = p.y * 0.14f + 16.0f;
            if (x > 0 && y > 0 && x <= w - 3 && y <= h - 3) {
                func_tdta_02388(x, y, img, w >> 1);
            }
        }
    }
}

// Sets the 4-bit pixel (x, y) of a 4-bit-per-pixel image; odd x is the low nibble. The index is
// computed first into one function-scope variable (the optimiser numbers the row product, x and
// its half before x's parity, which decides the temporary registers); the index is substituted
// into both arms.
#define PLOT(buf, x, y, stride, c)                                                                \
    {                                                                                             \
        idx = (y) * (stride) + ((x) >> 1);                                                        \
        if ((x) & 1) {                                                                            \
            (buf)[idx] = ((buf)[idx] & 0xF0) | (c);                                               \
        } else {                                                                                  \
            (buf)[idx] = ((buf)[idx] & 0x0F) | ((c) << 4);                                        \
        }                                                                                         \
    }

// draws a car's minimap marker: a 4x4 dot with a white outline
void func_tdta_02388(s16 x, s16 y, u8 *buf, s16 stride) {
    s16 idx;

    PLOT(buf, x, y - 1, stride, 0xF);
    PLOT(buf, x + 1, y - 1, stride, 0xF);
    PLOT(buf, x - 1, y, stride, 0xF);
    PLOT(buf, x, y, stride, 0);
    PLOT(buf, x + 1, y, stride, 0);
    PLOT(buf, x + 2, y, stride, 0xF);
    PLOT(buf, x - 1, y + 1, stride, 0xF);
    PLOT(buf, x, y + 1, stride, 0);
    PLOT(buf, x + 1, y + 1, stride, 0);
    PLOT(buf, x + 2, y + 1, stride, 0xF);
    PLOT(buf, x, y + 2, stride, 0xF);
    PLOT(buf, x + 1, y + 2, stride, 0xF);
}

static s32 D_tdta_B00020;
static WarpBox *D_tdta_B00024;

void func_tdta_027B8(s32 count, WarpBox *boxes) {
    D_tdta_B00020 = count;
    D_tdta_B00024 = boxes;
}

void func_tdta_027CC(Mtx4F *m, TrackPos *pos) {
    s32 i;
    WarpBox *b;

    for (i = 0; i < D_tdta_B00020; i++) {
        b = &D_tdta_B00024[i];
        if (b->min.x < m->m[3][0] && m->m[3][0] < b->max.x && b->min.y < m->m[3][1] &&
            m->m[3][1] < b->max.y && b->min.z < m->m[3][2] && m->m[3][2] < b->max.z &&
            b->minDist < pos->dist && pos->dist < b->maxDist) {
            func_tdta_00234(pos, b->target - pos->dist, NULL);
        }
    }
}

struct {
    u16 size;
    u16 unk2;
    void (*entry)(TdataInterface *);
    s32 unk8;
    s32 unkC;
} D_tdta_D0003C = { 0x78, 0, func_tdta_00000, 0, 0 };

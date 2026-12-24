// uvlight_rom.o: engine lighting module (LGHT). Keeps a table of light descriptions (packed
// ambient, diffuse and ambient-add colours with their float components and a reference count),
// per-environment directional and ambient lights for the F3DEX2 microcode, and emits the light
// commands into the graphics manager's display list.
#include "common.h"
#include "kernel.h"

typedef struct {
    union {
        struct {
            f32 x, y, z;
        };
        f32 f[3];
    };
} Vec3F;

// light description (the DOBJ module hands these in by value)
typedef struct {
    f32 ambR, ambG, ambB; // 0x00: from amb
    f32 difR, difG, difB; // 0x0C: from dif
    f32 addR, addG, addB; // 0x18: from add
    s32 amb;              // 0x24: packed RGBA
    s32 dif;              // 0x28
    s32 add;              // 0x2C
    s32 refs;             // 0x30
} LightDesc; // size 0x34

// configuration block returned by uvParamGet(15)
typedef struct {
    s32 descCount;
    s32 envCount;
    u8 dirCount;
} LightConfig;

// interface table of the GMGR module (uvgfxmgr_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    Gfx **(*getDl)(void);
    void *unk0C;
    s32 (*unk10)(s32);
} GmgrInterface;

// interface table of the FVEC module (uvfvec_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    void *unk04;
    s32 (*normal)(Vec3F *dst, Vec3F *src);
} FvecInterface;

// interface table of the CBCK module (uvcback_rom.o), as far as this module uses it
typedef struct {
    void *unk00[4];
    void (*add)(s32, void (*)(s32), s32, s32);
} CbckInterface;

// interface table this module fills (COMM header size 0x34)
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
    void *unk24;
    void *unk28;
    void *unk2C;
    void *unk30;
} LghtInterface;

extern LightConfig *uvParamGet(s32 id);

static Ambient D_LGHT_B00000;
static Light D_LGHT_B00008;
static Ambient *D_LGHT_B00018;
static Ambient *D_LGHT_B0001C;
static Light *D_LGHT_B00020;
static Light *D_LGHT_B00024;
static u8 D_LGHT_B00028;
static s32 D_LGHT_B0002C;
static u8 D_LGHT_B00030;
static u8 D_LGHT_B00031;
static u8 D_LGHT_B00032;
static u8 D_LGHT_B00033;
static u8 D_LGHT_B00034;
static LightDesc *D_LGHT_B00038;
static LightDesc D_LGHT_B00040;
static u8 D_LGHT_B00074;
static s32 D_LGHT_B00078;
static u32 *D_LGHT_B0007C;
static u32 *D_LGHT_B00080;
static Vec3F D_LGHT_B00088;
static f32 D_LGHT_B00098[3];
static u32 *D_LGHT_B000A4;
static u32 *D_LGHT_B000A8;
static FvecInterface *D_LGHT_B000AC;
static GmgrInterface *D_LGHT_B000B0;
static CbckInterface *D_LGHT_B000B4;

static s32 D_LGHT_D00000 = -1;

void func_LGHT_004D8(void);
void func_LGHT_00568(s32 arg0);
void func_LGHT_005A8(s32 arg0);
void func_LGHT_005F0(s32 n, u32 col);
void func_LGHT_00690(void);
void func_LGHT_0081C(void);
void func_LGHT_008D4(s32 id);
s32 func_LGHT_00B64(void);
void func_LGHT_00C60(s32 env, f32 r, f32 g, f32 b);
void func_LGHT_00D90(s32 dir, s32 env, f32 r, f32 g, f32 b);
void func_LGHT_00EDC(s32 dir, s32 env, Vec3F *v);
void func_LGHT_00FB8(Vec3F *v, f32 *dif, f32 *amb);
s32 func_LGHT_011D0(void);
void func_LGHT_0120C(s32 env);
void func_LGHT_01260(u32 *out, f32 r, f32 g, f32 b);
LightDesc *func_LGHT_0131C(s32 id);
s32 func_LGHT_01340(LightDesc *desc);
void func_LGHT_01624(s32 id);
void func_LGHT_0167C(s32 id);

void func_LGHT_00000(LghtInterface *iface) {
    LightConfig *cfg;
    s32 i;
    s32 j;
    s32 pad;

    uvFtSetCurrent(iface);
    iface->unk00 = func_LGHT_004D8;
    iface->unk28 = func_LGHT_01340;
    iface->unk04 = func_LGHT_008D4;
    iface->unk2C = func_LGHT_01624;
    iface->unk08 = func_LGHT_00B64;
    iface->unk30 = func_LGHT_0167C;
    iface->unk0C = func_LGHT_00C60;
    iface->unk10 = func_LGHT_00D90;
    iface->unk14 = func_LGHT_00EDC;
    iface->unk18 = func_LGHT_00FB8;
    iface->unk1C = func_LGHT_011D0;
    iface->unk20 = func_LGHT_0120C;
    iface->unk24 = func_LGHT_0131C;
    // The two vectors are copied from their initialiser templates after the table stores, so
    // they live in an inner block. IDO's assembler breaks scheduling ties by source line: the
    // template copy must carry a line no later than the fourth table store (iface->unk2C) for its
    // address load to land between the table's address loads as in the ROM.
    {
#line 135
    Vec3F dir = { 0.0f, 0.0f, 1.0f };
#line 153
    Vec3F zero = { 0.0f, 0.0f, 0.0f };

    cfg = uvParamGet(15);
    if (cfg == NULL) {
        D_LGHT_B00074 = 10;
        D_LGHT_B00028 = 40;
        D_LGHT_B00031 = 7;
    } else {
        if (cfg->descCount != 0) {
            D_LGHT_B00074 = cfg->descCount;
        } else {
            D_LGHT_B00074 = 10;
        }
        if (cfg->envCount != 0) {
            D_LGHT_B00028 = cfg->envCount;
        } else {
            D_LGHT_B00028 = 40;
        }
        if (cfg->dirCount != 0) {
            D_LGHT_B00031 = cfg->dirCount;
        } else {
            D_LGHT_B00031 = 7;
        }
    }
    D_LGHT_B000B0 = uvModuleGet('GMGR');
    D_LGHT_B000AC = uvModuleGet('FVEC');
    D_LGHT_B000B4 = uvModuleGet('CBCK');
    D_LGHT_B00020 = _uvMemAlloc(D_LGHT_B00028 * sizeof(Light) * D_LGHT_B00031, 16);
    D_LGHT_B00024 = _uvMemAlloc(D_LGHT_B00028 * sizeof(Light) * D_LGHT_B00031, 16);
    D_LGHT_B00018 = _uvMemAlloc(D_LGHT_B00028 * sizeof(Ambient), 16);
    D_LGHT_B0001C = _uvMemAlloc(D_LGHT_B00028 * sizeof(Ambient), 16);
    D_LGHT_B00038 = _uvMemAllocAlign8(D_LGHT_B00074 * sizeof(LightDesc));
    D_LGHT_B0007C = _uvMemAllocAlign8(D_LGHT_B00028 * D_LGHT_B00074 * sizeof(u32));
    D_LGHT_B00080 = _uvMemAllocAlign8(D_LGHT_B00028 * D_LGHT_B00074 * sizeof(u32) * D_LGHT_B00031);
    D_LGHT_B000A4 = _uvMemAllocAlign8(D_LGHT_B00074 * sizeof(u32));
    D_LGHT_B000A8 = _uvMemAllocAlign8(D_LGHT_B00074 * sizeof(u32));
    for (j = 0; j < D_LGHT_B00074; j++) {
        D_LGHT_B00038[j].refs = 0;
    }
    for (i = 0; i < D_LGHT_B00028; i++) {
        for (j = 0; j < D_LGHT_B00031; j++) {
            func_LGHT_00D90(j, i, 0.0f, 0.0f, 0.0f);
            func_LGHT_00EDC(j, i, &dir);
        }
        func_LGHT_00C60(i, 0.0f, 0.0f, 0.0f);
    }
    func_LGHT_00FB8(&dir, (f32 *)&zero, (f32 *)&zero);
    D_LGHT_B00030 = 0;
    D_LGHT_B00032 = 0;
    D_LGHT_B00033 = 0;
    D_LGHT_B00034 = 0;
    D_LGHT_B000B4->add(D_LGHT_B000B0->unk10(1), func_LGHT_00568, 0, 0);
    D_LGHT_B000B4->add(D_LGHT_B000B0->unk10(2), func_LGHT_005A8, 0, 0);
    }
}

void func_LGHT_004D8(void) {
    _uvMemFree(D_LGHT_B00018);
    _uvMemFree(D_LGHT_B00020);
    _uvMemFree(D_LGHT_B0001C);
    _uvMemFree(D_LGHT_B00024);
    _uvMemFree(D_LGHT_B00038);
    _uvMemFree(D_LGHT_B0007C);
    _uvMemFree(D_LGHT_B00080);
    uvModuleRelease('GMGR');
    uvModuleRelease('FVEC');
    uvModuleRelease('CBCK');
}

void func_LGHT_00568(s32 arg0) {
    D_LGHT_B00040.add = D_LGHT_B00040.dif = D_LGHT_B00040.amb = D_LGHT_B00078 = D_LGHT_B0002C = -1;
    D_LGHT_B00034 = 0;
}

void func_LGHT_005A8(s32 arg0) {
    Ambient *a;
    Light *l;

    a = D_LGHT_B00018;
    D_LGHT_B00018 = D_LGHT_B0001C;
    D_LGHT_B0001C = a;
    l = D_LGHT_B00020;
    D_LGHT_B00020 = D_LGHT_B00024;
    D_LGHT_B00024 = l;
}

// Set the colour of directional light n (both copies of the colour word).
// The offset is computed before the display-list fetch: n then has no use at the entry, is homed
// and reloaded into a0 as in the ROM (computing it after the call reloads n into a2).
void func_LGHT_005F0(s32 n, u32 col) {
    Gfx **gdl;
    s32 off;

    off = n * 0x18;
    gdl = D_LGHT_B000B0->getDl();
    gDPPipeSync((*gdl)++);
    gMoveWd((*gdl)++, G_MW_LIGHTCOL, off, col);
    gMoveWd((*gdl)++, G_MW_LIGHTCOL, off + 4, col);
}

void func_LGHT_00690(void) {
    Gfx **gdl;
    s32 i;
    Light *l;
    Ambient *a;

    gdl = D_LGHT_B000B0->getDl();
    gDPPipeSync((*gdl)++);
    gSPNumLights((*gdl)++, D_LGHT_B00032);
    for (i = 0; i < D_LGHT_B00032; i++) {
        l = &D_LGHT_B00020[D_LGHT_B00028 * i + D_LGHT_B0002C];
        gSPLight((*gdl)++, l, i + 1);
    }
    a = &D_LGHT_B00018[D_LGHT_B0002C];
    gSPLight((*gdl)++, a, D_LGHT_B00032 + 1);
    D_LGHT_B00033 = 1;
    D_LGHT_B00034 = 0;
}

void func_LGHT_0081C(void) {
    Gfx **gdl;

    gdl = D_LGHT_B000B0->getDl();
    gDPPipeSync((*gdl)++);
    gSPNumLights((*gdl)++, NUMLIGHTS_1);
    gSPLight((*gdl)++, &D_LGHT_B00008, 1);
    gSPLight((*gdl)++, &D_LGHT_B00000, 2);
    D_LGHT_B00033 = 1;
    D_LGHT_B00034 = 1;
}

void func_LGHT_008D4(s32 id) {
    LightDesc *desc;
    s32 base;
    s32 i;

    if (id == -2) {
        id = D_LGHT_D00000;
    }
    if (id >= 0 && id < D_LGHT_B00074) {
        if ((D_LGHT_B0002C < 0 || D_LGHT_B00032 == 0) && D_LGHT_B00034 == 0) {
            func_LGHT_0081C();
        }
        if (id != D_LGHT_B00078 || D_LGHT_B00033) {
            desc = func_LGHT_0131C(id);
            if (D_LGHT_B00040.dif != desc->dif || D_LGHT_B00033) {
                if (!D_LGHT_B00034) {
                    base = (D_LGHT_B00074 * D_LGHT_B0002C * D_LGHT_B00031) + id;
                    for (i = 0; i < D_LGHT_B00032; i++) {
                        // D_LGHT_B00080 read through its neighbour: the address of a plain
                        // D_LGHT_B00080 is hoisted out of the loop into a saved register, the
                        // ROM rematerialises it (Top Gear Rally address-range colour law)
                        func_LGHT_005F0(i, (&D_LGHT_B0007C)[1][D_LGHT_B00074 * i + base]);
                    }
                } else {
                    func_LGHT_005F0(0, D_LGHT_B000A8[id]);
                }
                D_LGHT_B00040.dif = desc->dif;
            }
            if (D_LGHT_B00040.add != desc->add || D_LGHT_B00040.amb != desc->amb || D_LGHT_B00033) {
                if (!D_LGHT_B00034) {
                    func_LGHT_005F0(D_LGHT_B00032, D_LGHT_B0007C[D_LGHT_B00074 * D_LGHT_B0002C + id]);
                } else {
                    func_LGHT_005F0(1, D_LGHT_B000A4[id]);
                }
                D_LGHT_B00040.add = desc->add;
                D_LGHT_B00040.amb = desc->amb;
            }
            D_LGHT_B00078 = id;
            D_LGHT_B00033 = 0;
        }
    }
}

s32 func_LGHT_00B64(void) {
    s32 i;
    s32 n = D_LGHT_B00032;
    Vec3F dir = { 0.0f, 0.0f, 1.0f };

    if (D_LGHT_B00032 >= D_LGHT_B00031) {
        return -1;
    }
    for (i = 0; i < D_LGHT_B00028; i++) {
        func_LGHT_00D90(n, i, 0.0f, 0.0f, 0.0f);
        func_LGHT_00EDC(n, i, &dir);
    }
    D_LGHT_B00032++;
    return n;
}

void func_LGHT_00C60(s32 env, f32 r, f32 g, f32 b) {
    s32 i;
    LightDesc *desc;

    if (env < 0 || env >= D_LGHT_B00028) {
        return;
    }
    for (i = 0; i < D_LGHT_B00074; i++) {
        desc = &D_LGHT_B00038[i];
        if (desc->refs == 0) {
            continue;
        }
        func_LGHT_01260(&D_LGHT_B0007C[D_LGHT_B00074 * env + i], desc->ambR + r * desc->addR,
                        desc->ambG + g * desc->addG, desc->ambB + b * desc->addB);
    }
}

void func_LGHT_00D90(s32 dir, s32 env, f32 r, f32 g, f32 b) {
    s32 i;
    s32 base;
    LightDesc *desc;

    if (dir < 0 || dir >= D_LGHT_B00031 || env < 0 || env >= D_LGHT_B00028) {
        return;
    }
    base = D_LGHT_B00074 * env * D_LGHT_B00031 + dir * D_LGHT_B00074;
    for (i = 0; i < D_LGHT_B00074; i++) {
        desc = &D_LGHT_B00038[i];
        if (desc->refs == 0) {
            continue;
        }
        func_LGHT_01260(&D_LGHT_B00080[i + base], desc->difR * r, desc->difG * g, desc->difB * b);
    }
}

void func_LGHT_00EDC(s32 dir, s32 env, Vec3F *v) {
    Vec3F n;
    Light *l;

    if (dir < 0 || dir >= D_LGHT_B00031 || env < 0 || env >= D_LGHT_B00028) {
        return;
    }
    l = &D_LGHT_B00020[D_LGHT_B00028 * dir + env];
    D_LGHT_B000AC->normal(&n, v);
    l->l.dir[0] = (s32)(127.0f * n.x);
    l->l.dir[1] = (s32)(127.0f * n.y);
    l->l.dir[2] = (s32)(127.0f * n.z);
}

void func_LGHT_00FB8(Vec3F *v, f32 *dif, f32 *amb) {
    Vec3F n;
    s32 i;
    LightDesc *desc;

    D_LGHT_B000AC->normal(&n, v);
    D_LGHT_B00008.l.dir[0] = (s32)(127.0f * n.x);
    D_LGHT_B00008.l.dir[1] = (s32)(127.0f * n.y);
    D_LGHT_B00008.l.dir[2] = (s32)(127.0f * n.z);
    for (i = 0; i < 3; i++) {
        D_LGHT_B00098[i] = dif[i];
        D_LGHT_B00088.f[i] = amb[i];
    }
    for (i = 0; i < D_LGHT_B00074; i++) {
        desc = &D_LGHT_B00038[i];
        if (desc->refs == 0) {
            continue;
        }
        func_LGHT_01260(&D_LGHT_B000A8[i], D_LGHT_B00098[0] * desc->difR, D_LGHT_B00098[1] * desc->difG,
                        D_LGHT_B00098[2] * desc->difB);
        func_LGHT_01260(&D_LGHT_B000A4[i], desc->ambR + D_LGHT_B00088.x * desc->addR,
                        desc->ambG + D_LGHT_B00088.y * desc->addG, desc->ambB + D_LGHT_B00088.z * desc->addB);
    }
}

s32 func_LGHT_011D0(void) {
    u8 n;

    n = D_LGHT_B00030;
    if (D_LGHT_B00030 >= D_LGHT_B00028) {
        return -1;
    }
    D_LGHT_B00030++;
    return n;
}

void func_LGHT_0120C(s32 env) {
    if (env >= D_LGHT_B00028) {
        *(s32 *)NULL = 0;
    }
    D_LGHT_B0002C = env;
    if (D_LGHT_B0002C >= 0 && D_LGHT_B00032 > 0) {
        func_LGHT_00690();
    }
}

void func_LGHT_01260(u32 *out, f32 r, f32 g, f32 b) {
    s32 ir;
    s32 ig;
    s32 ib;

    ir = 255.0f * r;
    ig = 255.0f * g;
    ib = 255.0f * b;
    if (ir < 0) {
        ir = 0;
    } else if (ir >= 256) {
        ir = 255;
    }
    if (ig < 0) {
        ig = 0;
    } else if (ig >= 256) {
        ig = 255;
    }
    if (ib < 0) {
        ib = 0;
    } else if (ib >= 256) {
        ib = 255;
    }
    *out = (ir << 24) | (ig << 16) | (ib << 8);
}

LightDesc *func_LGHT_0131C(s32 id) {
    return &D_LGHT_B00038[id];
}

s32 func_LGHT_01340(LightDesc *desc) {
    static s32 D_LGHT_D00028 = 0;
    s32 i;
    s32 free;
    s32 found;
    LightDesc *d;

    free = -1;
    found = 0;
    if (desc->amb == 0x01010100) {
        if (D_LGHT_D00028 == 0) {
            D_LGHT_D00028 = 1;
        }
        return -2;
    }
    for (i = 0; i < D_LGHT_B00074; i++) {
        if (D_LGHT_B00038[i].refs == 0) {
            if (free == -1) {
                free = i;
            }
        } else if (desc->add == D_LGHT_B00038[i].add && desc->dif == D_LGHT_B00038[i].dif &&
                   desc->amb == D_LGHT_B00038[i].amb) {
            found = 1;
            D_LGHT_B00038[i].refs++;
            break;
        }
    }
    if (!found) {
        if (free == -1) {
            return -1;
        }
        i = free;
        d = &D_LGHT_B00038[i];
        d->refs = 1;
        d->add = desc->add;
        d->dif = desc->dif;
        d->amb = desc->amb;
        d->addR = ((d->add >> 24) & 0xFF) * 0.0039215f;
        d->addG = ((d->add >> 16) & 0xFF) * 0.0039215f;
        d->addB = ((d->add >> 8) & 0xFF) * 0.0039215f;
        d->difR = ((d->dif >> 24) & 0xFF) * 0.0039215f;
        d->difG = ((d->dif >> 16) & 0xFF) * 0.0039215f;
        d->difB = ((d->dif >> 8) & 0xFF) * 0.0039215f;
        d->ambR = ((d->amb >> 24) & 0xFF) * 0.0039215f;
        d->ambG = ((d->amb >> 16) & 0xFF) * 0.0039215f;
        d->ambB = ((d->amb >> 8) & 0xFF) * 0.0039215f;
        func_LGHT_01260(&D_LGHT_B000A8[i], D_LGHT_B00098[0] * d->difR, D_LGHT_B00098[1] * d->difG,
                        D_LGHT_B00098[2] * d->difB);
        func_LGHT_01260(&D_LGHT_B000A4[i], d->ambR + D_LGHT_B00088.x * d->addR,
                        d->ambG + D_LGHT_B00088.y * d->addG, d->ambB + D_LGHT_B00088.z * d->addB);
    }
    return i;
}

void func_LGHT_01624(s32 id) {
    LightDesc *d;

    if (id < -2 || id >= D_LGHT_B00074 || id < 0) {
        return;
    }
    d = &D_LGHT_B00038[id];
    if (d->refs != 0) {
        d->refs--;
    }
}

void func_LGHT_0167C(s32 id) {
    if (id < -1 || id >= D_LGHT_B00074 || D_LGHT_B00038[id].refs == 0) {
        id = -1;
    }
    D_LGHT_D00000 = id;
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(LghtInterface *);
} D_LGHT_D0002C = { 0x34, 0, func_LGHT_00000 };

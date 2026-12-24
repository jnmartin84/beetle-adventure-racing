// airec.o: AI recorder: histograms of acceleration, deceleration and turning against speed, and a
// trail of car positions, handed to tdata.o when the player presses both buttons (airc)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y;
    s32 z;
} Sample; // size = 0xC

typedef struct {
    f32 x;     // bin speed
    f32 sum;   // weighted sum of values
    f32 count; // sum of weights
} Bin; // size = 0xC

typedef struct {
    f32 min;
    f32 max;
    s32 n;
    Bin bins[20];
} Hist; // size = 0xFC

typedef struct {
    f32 x;
    f32 avg;
} TableEntry;

typedef struct {
    s32 n;
    TableEntry e[20];
} Table; // size = 0xA4

typedef struct {
    /* 0x000 */ u8 pad0[0xA];
    /* 0x00A */ u16 unkA;
    /* 0x00C */ u8 padC[0x20 - 0xC];
    /* 0x020 */ f32 unk20;
    /* 0x024 */ u8 pad24[0x130 - 0x24];
} Wheel; // size = 0x130

typedef struct {
    /* 0x000 */ u8 pad0[0x120];
    /* 0x120 */ Wheel wheels[4];
    /* 0x5E0 */ u8 pad5E0[0x618 - 0x5E0];
    /* 0x618 */ Sample pos;
    /* 0x624 */ u8 pad624[0x6A8 - 0x624];
    /* 0x6A8 */ f32 unk6A8;
    /* 0x6AC */ u8 pad6AC[0x988 - 0x6AC];
    /* 0x988 */ f32 speed;
    /* 0x98C */ u8 pad98C[0x998 - 0x98C];
    /* 0x998 */ f32 unk998;
    /* 0x99C */ u8 pad99C[0x9EC - 0x99C];
    /* 0x9EC */ f32 unk9EC;
} Car;

typedef struct {
    /* 0x00 */ Car *car;
    /* 0x04 */ u8 pad4[0x24 - 0x4];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8 pad2C[0x34 - 0x2C];
    /* 0x34 */ f32 unk34;
} Player;

typedef struct {
    void (*unload)(void);
    void (*update)(Player *p);
} AirecInterface;

typedef struct {
    u8 pad0[0x80];
    f32 unk80; // frame time
} GameState;

// interface table of tdata.o (tdta)
typedef struct {
    void *unk00[0x18 / 4];
    void (*unk18)(s32 count, Sample *samples);
} TdataInterface;

extern TdataInterface *D_80025CB0; // tdata.o
extern GameState D_80025CF0;

static s32 D_airc_B00000;
static Hist D_airc_B00008;
static Hist D_airc_B00108;
static Hist D_airc_B00208;
static Sample *D_airc_B00304;
static s32 D_airc_B00308;
static s32 D_airc_B0030C;



void func_airc_00108(void);
void func_airc_00110(Player *p);
void func_airc_0046C(Hist *h, f32 x, f32 v);
void func_airc_00524(Table *out, Hist *h);
void func_airc_00598(void);
void func_airc_005A0(char *name, Table *t);
void func_airc_005C8(void);
void func_airc_00678(Sample *s);
void func_airc_007DC(void);

void func_airc_00000(Hist *h) {
    s32 i;
    f32 step;

    h->min = -22.352f;
    h->max = 58.1152f;
    h->n = 20;
    step = (h->max - h->min) / (h->n - 1);
    for (i = 0; i < h->n; i++) {
        h->bins[i].x = h->min + step * i;
        h->bins[i].sum = 0.0f;
        h->bins[i].count = 0.0f;
    }
}

void func_airc_00080(AirecInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_airc_00108;
    iface->update = func_airc_00110;
    D_airc_B0030C = 500;
    D_airc_B00304 = _uvMemAllocAlign8(D_airc_B0030C * sizeof(Sample));
    func_airc_00000(&D_airc_B00008);
    func_airc_00000(&D_airc_B00108);
    func_airc_00000(&D_airc_B00208);
}

void func_airc_00108(void) {
}

void func_airc_00110(Player *p) {
    f32 accel;
    f32 speed;
    Car *car;
    s32 grounded;
    s32 i;
    f32 grip;
    s32 rev;
    f32 lat;
    static s32 D_airc_B00310;
    static f32 D_airc_B00314;

    car = p->car;
    speed = car->speed;
    accel = (speed - D_airc_B00314) / D_80025CF0.unk80;
    D_airc_B00314 = speed;
    if (p->unk24 != 0 && p->unk28 != 0) {
        if (D_airc_B00310 == 0) {
            func_airc_005C8();
            D_airc_B00310 = 1;
        }
        return;
    }
    D_airc_B00310 = 0;
    grounded = TRUE;
    grip = 0;
    for (i = 0; i < 4; i++) {
        if (car->wheels[i].unkA != 0) {
            grounded = FALSE;
        }
        grip += car->wheels[i].unk20;
    }
    grip *= 0.25f;
    if (((p->unk34 > 0.0f) ? p->unk34 : -p->unk34) < 0.1f && car->unk9EC > 0.8f && grounded) {
        if (((accel > 0.0f) ? accel : -accel) > 0.2f) {
            rev = (car->unk6A8 < 0) ? TRUE : FALSE;
            if ((p->unk24 != 0 && !rev) || (p->unk28 != 0 && rev)) {
                func_airc_0046C(&D_airc_B00008, speed, accel);
            }
            if ((p->unk28 != 0 && !rev) || (p->unk24 != 0 && rev)) {
                func_airc_0046C(&D_airc_B00108, speed, -accel);
            }
        }
    }
    if (((p->unk34 > 0.0f) ? p->unk34 : -p->unk34) > 0.9f && grip > 0.85 && grounded && car->unk9EC > 0.8f) {
        if (((speed > 0.0f) ? speed : -speed) > 0.1) {
            lat = car->unk998;
            func_airc_0046C(&D_airc_B00208, speed, ((lat / speed > 0.0f) ? lat / speed : -(lat / speed)) * 1000.0f);
        }
    }
    func_airc_00678(&car->pos);
}

void func_airc_0046C(Hist *h, f32 x, f32 v) {
    s32 i;
    f32 t;

    for (i = 0; i < h->n; i++) {
        if (x < h->bins[i].x) {
            break;
        }
    }
    if (i != 0 && i != h->n) {
        t = (x - h->bins[i - 1].x) / (h->bins[i].x - h->bins[i - 1].x);
        h->bins[i].sum += t * v;
        h->bins[i].count += t;
        t = 1.0f - t;
        h->bins[i - 1].sum += t * v;
        h->bins[i - 1].count += t;
    }
}

void func_airc_00524(Table *out, Hist *h) {
    s32 i;

    out->n = h->n;
    for (i = 0; i < h->n; i++) {
        out->e[i].x = h->bins[i].x;
        if (h->bins[i].count > 0.0f) {
            out->e[i].avg = h->bins[i].sum / h->bins[i].count;
        } else {
            out->e[i].avg = 0.0f;
        }
    }
}

void func_airc_00598(void) {
}

void func_airc_005A0(char *name, Table *t) {
    s32 i;

    for (i = 0; i < t->n; i++) {
    }
}

void func_airc_005C8(void) {
    Table accelTab;
    Table decelTab;
    Table turnTab;

    func_airc_00524(&accelTab, &D_airc_B00008);
    func_airc_00524(&decelTab, &D_airc_B00108);
    func_airc_00524(&turnTab, &D_airc_B00208);
    func_airc_005A0("AccelSpeed", &accelTab);
    func_airc_005A0("DecelSpeed", &decelTab);
    func_airc_005A0("TurnSpeed", &turnTab);
    if (D_80025CB0 != NULL) {
        D_80025CB0->unk18(D_airc_B00308, D_airc_B00304);
    } else {
        func_airc_007DC();
    }
}

void func_airc_00678(Sample *s) {
    Sample *last;
    Sample *old;

    last = &D_airc_B00304[D_airc_B00308 - 1];
    if (D_airc_B00308 == 0 ||
        ((last->x < s->x) ? s->x - last->x : -(s->x - last->x)) > 10.0f ||
        ((last->y < s->y) ? s->y - last->y : -(s->y - last->y)) > 10.0f) {
        D_airc_B00304[D_airc_B00308] = *s;
        D_airc_B00308++;
        if (D_airc_B00308 == D_airc_B0030C) {
            D_airc_B0030C += 500;
            old = D_airc_B00304;
            D_airc_B00304 = _uvMemAllocAlign8(D_airc_B0030C * sizeof(Sample));
            if (D_airc_B00304 == NULL) {
                *(s32 *)NULL = 0;
            }
            _uvMediaCopy(D_airc_B00304, old, D_airc_B00308 * sizeof(Sample));
            _uvMemFree(old);
        }
    }
}

void func_airc_007DC(void) {
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(AirecInterface *);
} D_airc_D00000 = { 8, 0, func_airc_00080 };

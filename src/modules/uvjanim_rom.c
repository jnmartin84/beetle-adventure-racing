// uvjanim_rom.o: engine joint animation module (JANM). Samples UVAN animations into poses
// (per-part rotation, position and scale arrays), blends two poses and applies a pose to a display
// object. A relative of Pilotwings 64's src/kernel/anim.c (uvJanim_80200638, uvJanim_802006FC,
// uvJanimPoseLine, uvJanimPoseGrid), reworked for separate position and scale channels, keyframe
// search tables and run-time sized poses on the stack (Pilotwings64Decomp, MIT; see
// docs/THIRD_PARTY.md).
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z, w;
} Quat;

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef struct {
    f32 m[4][4];
} Mtx4F;

// a sampled pose: one entry per animated part
typedef struct {
    Quat *rot;   // 0x00
    Vec3F *pos;  // 0x04
    Vec3F *scale; // 0x08
    u8 *parts;   // 0x0C: part index of each entry
    u8 count;    // 0x10
    u8 flags;    // 0x11: 1 rotation, 2 position, 4 scale
    u16 max;     // 0x12: capacity
} JanimPose;

// animation channel of one part (UVAN)
typedef struct JanimChan {
    struct JanimChan *next; // 0x00
    u16 part;               // 0x04
    u16 keyCount;           // 0x06
    u8 *frameKey;           // 0x08: key index of every frame, or NULL
    u16 *keyFrame;          // 0x0C: frame of every key
    Vec3F *pos;             // 0x10
    Vec3F *scale;           // 0x14
    Quat *rot;              // 0x18
    u8 *normalize;          // 0x1C
} JanimChan;

// UVAN asset
typedef struct {
    u8 pad0[2];
    u16 frameCount;  // 0x02
    u16 rows;        // 0x04: grid animations
    u16 cols;        // 0x06
    u8 flags;        // 0x08
    u8 partCount;    // 0x09
    u8 padA[2];
    JanimChan *chans; // 0x0C
} Uvan;

// interface table of the MATH module (uvmath_rom.o), as far as this module uses it
typedef struct {
    void *unk00;
    f32 (*sqrtF)(f32);
} MathInterface;

// interface table of the MODL module (uvmodel_rom.o), as far as this module uses it
typedef struct {
    void *unk00[5];
    void (*getPosm)(s32 mdl, s32 part, Mtx4F *m);
} ModlInterface;

// interface table of the DOBJ module (uvdobj_rom.o), as far as this module uses it
typedef struct {
    void *unk00[6];
    s32 (*model)(s32 obj);
    void *unk1C[2];
    void (*posm)(s32 obj, s32 part, Mtx4F *m);
    void *unk28[12];
    u8 (*unk58)(s32 obj, Quat *rot, u8 *parts, JanimPose *pose);
} DobjInterface;

// interface table of the FMTX module (uvfmtx_rom.o), as far as this module uses it
typedef struct {
    void *unk00[12];
    void (*scale)(Mtx4F *m, f32 x, f32 y, f32 z);
    void *unk34[11];
    void (*quat)(Mtx4F *m, f32 x, f32 y, f32 z, f32 w);
} FmtxInterface;

// interface table of the QUAT module, as far as this module uses it
typedef struct {
    void *unk00[7];
    void (*slerp)(Quat *dst, Quat *a, Quat *b, f32 t);
} QuatInterface;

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
} JanmInterface;

static MathInterface *D_JANM_B00000;
static ModlInterface *D_JANM_B00004;
static DobjInterface *D_JANM_B00008;
static FmtxInterface *D_JANM_B0000C;
static QuatInterface *D_JANM_B00010;

void func_JANM_000F0(void);
void func_JANM_00144(JanimPose *dst, JanimPose *src);
void func_JANM_00278(s32 obj, JanimPose *pose);
void func_JANM_00434(JanimPose *out, JanimPose *a, JanimPose *b, f32 t);
void func_JANM_00C0C(s32 obj, s32 anim, f32 t);
void func_JANM_00CFC(JanimPose *pose, s32 anim, f32 t);
void func_JANM_01288(s32 obj, s32 anim, f32 u, f32 v);
void func_JANM_01380(JanimPose *pose, s32 anim, f32 u, f32 v);
void func_JANM_01704(s32 obj, JanimPose *pose);

void func_JANM_00000(JanmInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unk00 = func_JANM_000F0;
    iface->unk04 = func_JANM_00144;
    iface->unk08 = func_JANM_00278;
    iface->unk0C = func_JANM_00434;
    iface->unk10 = func_JANM_00C0C;
    iface->unk14 = func_JANM_00CFC;
    iface->unk18 = func_JANM_01288;
    iface->unk1C = func_JANM_01380;
    iface->unk20 = func_JANM_01704;
    // IDO's assembler breaks scheduling ties by source line: the first lookup carries the line of
    // the first table store (uvcolor_rom.c recipe)
#line 125
    D_JANM_B00000 = uvModuleGet('MATH');
#line 139
    D_JANM_B00004 = uvModuleGet('MODL');
    D_JANM_B00008 = uvModuleGet('DOBJ');
    D_JANM_B0000C = uvModuleGet('FMTX');
    D_JANM_B00010 = uvModuleGet('QUAT');
}

void func_JANM_000F0(void) {
    uvModuleRelease('MATH');
    uvModuleRelease('MODL');
    uvModuleRelease('DOBJ');
    uvModuleRelease('FMTX');
    uvModuleRelease('QUAT');
}

void func_JANM_00144(JanimPose *dst, JanimPose *src) {
    if (dst->max < src->count) {
        return;
    }
    if (src->rot != NULL && dst->rot != NULL && (src->flags & 1)) {
        _uvMediaCopy(dst->rot, src->rot, src->count * sizeof(Quat));
    }
    if (src->pos != NULL && dst->pos != NULL && (src->flags & 2)) {
        _uvMediaCopy(dst->pos, src->pos, src->count * sizeof(Vec3F));
    }
    if (src->scale != NULL && dst->scale != NULL && (src->flags & 4)) {
        _uvMediaCopy(dst->scale, src->scale, src->count * sizeof(Vec3F));
    }
    if (src->parts != NULL && dst->parts != NULL) {
        _uvMediaCopy(dst->parts, src->parts, src->count);
    }
    dst->flags = src->flags;
    dst->count = src->count;
}

void func_JANM_00278(s32 obj, JanimPose *pose) {
    Mtx4F m;
    s32 i;
    s32 count;
    s32 mdl;
    Quat *q;
    Vec3F *p;
    Vec3F *s;

    mdl = D_JANM_B00008->model(obj);
    count = pose->count;
    q = pose->rot;
    p = pose->pos;
    s = pose->scale;
    for (i = 0; i < count; i++) {
        D_JANM_B00004->getPosm(mdl, pose->parts[i], &m);
        if ((pose->flags & 1) && q != NULL) {
            D_JANM_B0000C->quat(&m, q->x, q->y, q->z, q->w);
            q++;
        }
        if ((pose->flags & 2) && p != NULL) {
            m.m[3][0] += p->x;
            m.m[3][1] += p->y;
            m.m[3][2] += p->z;
            p++;
        }
        if ((pose->flags & 4) && s != NULL) {
            D_JANM_B0000C->scale(&m, s->x, s->y, s->z);
            s++;
        }
        D_JANM_B00008->posm(obj, pose->parts[i], &m);
    }
}

// Blend two poses part by part (Pilotwings 64 uvJanim_802006FC, per channel). The frame holds two
// named words that no code uses (pad, dot): the ROM's frame is that large.
void func_JANM_00434(JanimPose *out, JanimPose *a, JanimPose *b, f32 t) {
    s32 pad;
    f32 w;
    s32 n;
    s32 ia;
    s32 ib;
    s32 na;
    s32 nb;
    f32 w1;
    f32 w1b;
    f32 dot;
    Vec3F *vo;
    Vec3F *va;
    Vec3F *vb;
    Quat *qo;
    Quat *qa;
    Quat *qb;

    n = 0;
    if (t > 1.0f) {
        w = 1.0f;
    } else {
        w = t;
    }
    if (w < 0.0f) {
        w = 0.0f;
    }
    w1 = w1b = 1.0f - w;
    out->flags = 0;
    if (out->pos != NULL && a->pos != NULL && b->pos != NULL) {
        vo = out->pos;
        va = a->pos;
        vb = b->pos;
        if (a->flags & b->flags & 2) {
            na = a->count;
            ib = 0;
            ia = 0;
            nb = b->count;
            while ((na != 0 || nb != 0) && n < out->max) {
                if (na != 0 && nb != 0 && a->parts[ia] == b->parts[ib]) {
                    vo->x = vb->x * w + va->x * w1;
                    vo->y = vb->y * w + va->y * w1;
                    vo->z = vb->z * w + va->z * w1;
                    out->parts[n] = a->parts[ia];
                    n++;
                    vo++;
                    ia++;
                    na--;
                    va++;
                    ib++;
                    nb--;
                    vb++;
                } else if (nb != 0 && (na == 0 || b->parts[ib] < a->parts[ia])) {
                    nb--;
                    if (w > 0.0f) {
                        vo->x = vb->x;
                        vo->y = vb->y;
                        vo->z = vb->z;
                        out->parts[n] = b->parts[ib];
                        n++;
                        vo++;
                    }
                    ib++;
                    vb++;
                } else if (na != 0 && (nb == 0 || a->parts[ia] < b->parts[ib])) {
                    na--;
                    if (w1b > 0.0f) {
                        vo->x = va->x;
                        vo->y = va->y;
                        vo->z = va->z;
                        out->parts[n] = a->parts[ia];
                        n++;
                        vo++;
                    }
                    ia++;
                    va++;
                }
            }
            out->flags |= 2;
        }
    }
    if (out->scale != NULL && a->scale != NULL && b->scale != NULL) {
        vo = out->scale;
        va = a->scale;
        vb = b->scale;
        if (a->flags & b->flags & 4) {
            na = a->count;
            ib = 0;
            ia = 0;
            n = 0;
            nb = b->count;
            while ((na != 0 || nb != 0) && n < out->max) {
                if (na != 0 && nb != 0 && a->parts[ia] == b->parts[ib]) {
                    vo->x = vb->x * w + va->x * w1;
                    vo->y = vb->y * w + va->y * w1;
                    vo->z = vb->z * w + va->z * w1;
                    out->parts[n] = a->parts[ia];
                    n++;
                    vo++;
                    ia++;
                    na--;
                    va++;
                    ib++;
                    nb--;
                    vb++;
                } else if (nb != 0 && (na == 0 || b->parts[ib] < a->parts[ia])) {
                    nb--;
                    if (w > 0.0f) {
                        vo->x = vb->x;
                        vo->y = vb->y;
                        vo->z = vb->z;
                        out->parts[n] = b->parts[ib];
                        n++;
                        vo++;
                    }
                    ib++;
                    vb++;
                } else if (na != 0 && (nb == 0 || a->parts[ia] < b->parts[ib])) {
                    na--;
                    if (w1b > 0.0f) {
                        vo->x = va->x;
                        vo->y = va->y;
                        vo->z = va->z;
                        out->parts[n] = a->parts[ia];
                        n++;
                        vo++;
                    }
                    ia++;
                    va++;
                }
            }
            out->flags |= 4;
        }
    }
    if (out->rot != NULL && a->rot != NULL && b->rot != NULL) {
        qo = out->rot;
        qa = a->rot;
        qb = b->rot;
        if (a->flags & b->flags & 1) {
            na = a->count;
            ib = 0;
            ia = 0;
            n = 0;
            nb = b->count;
            while ((na != 0 || nb != 0) && n < out->max) {
                if (na != 0 && nb != 0 && a->parts[ia] == b->parts[ib]) {
                    D_JANM_B00010->slerp(qo, qa, qb, w);
                    out->parts[n] = a->parts[ia];
                    ia++;
                    n++;
                    qo++;
                    qa++;
                    qb++;
                    na--;
                    nb--;
                    ib++;
                } else if (nb != 0 && (na == 0 || b->parts[ib] < a->parts[ia])) {
                    nb--;
                    if (w > 0.0f) {
                        qo->x = qb->x;
                        qo->y = qb->y;
                        qo->z = qb->z;
                        qo->w = qb->w;
                        out->parts[n] = b->parts[ib];
                        n++;
                        qo++;
                    }
                    ib++;
                    qb++;
                } else if (na != 0 && (nb == 0 || a->parts[ia] < b->parts[ib])) {
                    na--;
                    if (w1b > 0.0f) {
                        qo->x = qa->x;
                        qo->y = qa->y;
                        qo->z = qa->z;
                        qo->w = qa->w;
                        out->parts[n] = a->parts[ia];
                        n++;
                        qo++;
                    }
                    ia++;
                    qa++;
                }
            }
            out->flags |= 1;
        }
    }
    out->count = n;
}

void func_JANM_00C0C(s32 obj, s32 anim, f32 t) {
    JanimPose pose;
    Uvan *an;

    an = uvFtGetData('UVAN', anim);
    if (an != NULL) {
        pose.rot = __builtin_alloca(an->partCount * sizeof(Quat));
        pose.pos = __builtin_alloca(an->partCount * sizeof(Vec3F));
        pose.scale = __builtin_alloca(an->partCount * sizeof(Vec3F));
        pose.parts = __builtin_alloca(an->partCount);
        pose.max = an->partCount;
        pose.count = 0;
        pose.flags = 7;
        func_JANM_00CFC(&pose, anim, t);
        func_JANM_00278(obj, &pose);
    }
}

void func_JANM_00CFC(JanimPose *pose, s32 anim, f32 t) {
    Quat *q;
    Vec3F *p;
    Vec3F *s;
    u8 *parts;
    JanimChan *ch;
    Quat *rot;
    Uvan *an;
    s32 k0;
    s32 k1;
    Quat *qa;
    Quat *qb;
    Vec3F *va;
    Vec3F *vb;
    f32 w0;
    s32 lo;
    s32 hi;
    s32 found;
    s32 last;
    s32 fa;
    s32 fb;
    s32 mid;
    f32 f0;
    f32 f1;
    f32 w1;
    f32 len;
    f32 frames;

    an = uvFtGetData('UVAN', anim);
    if (an == NULL) {
        return;
    }
    pose->flags = 0;
    frames = an->frameCount - 1;
    if (t < 0.0f) {
        t = (t + 1.0f) - (s32)t;
    }
    if (t > 1.0f) {
        t -= (s32)t;
    }
    t *= frames;
    pose->flags = an->flags;
    pose->count = 0;
    ch = an->chans;
    parts = pose->parts;
    q = pose->rot;
    p = pose->pos;
    s = pose->scale;
    while (ch != NULL) {
        rot = pose->rot;
        if (an->frameCount == ch->keyCount) {
            k0 = (s32)t;
        } else if (ch->frameKey != NULL) {
            k0 = ch->frameKey[(s32)t];
        } else {
            found = 0;
            lo = 0;
            last = ch->keyCount - 2;
            hi = last;
            while (hi >= lo && !found) {
                mid = (lo + hi) / 2;
                fa = ch->keyFrame[mid];
                fb = ch->keyFrame[mid + 1];
                if ((s32)t >= fa && (s32)t < fb) {
                    found = 1;
                } else if ((s32)t < fa) {
                    hi = mid - 1;
                } else {
                    lo = mid + 1;
                }
            }
            if (found) {
                k0 = mid;
            } else {
                k0 = last;
            }
        }
        // unsigned literal: with a signed 1, IDO rewrites the test as k0 == keyCount - 1
        if (k0 + 1U == ch->keyCount) {
            k1 = ch->keyCount - 1;
        } else {
            k1 = k0 + 1;
        }
        // the ROM converts the key frames as unsigned ints
        f0 = (u32)ch->keyFrame[k0];
        f1 = (u32)ch->keyFrame[k1];
        if (f1 == f0) {
            w0 = 1.0f;
            w1 = 0.0f;
        } else {
            w0 = (f1 - t) * (1.0f / (f1 - f0));
            w1 = 1.0f - w0;
        }
        if (ch->rot != NULL && rot != NULL) {
            qa = &ch->rot[k0];
            qb = &ch->rot[k1];
            q->x = qb->x * w1 + qa->x * w0;
            q->y = qb->y * w1 + qa->y * w0;
            q->z = qb->z * w1 + qa->z * w0;
            q->w = qb->w * w1 + qa->w * w0;
            if (ch->normalize[k0]) {
                len = D_JANM_B00000->sqrtF(q->w * q->w + (q->x * q->x + q->y * q->y + q->z * q->z));
                if (len != 0.0f) {
                    len = 1.0f / len;
                    q->x *= len;
                    q->y *= len;
                    q->z *= len;
                    q->w *= len;
                }
            }
        } else if (rot != NULL) {
            q->x = 0.0f;
            q->y = 0.0f;
            q->z = 0.0f;
            q->w = 1.0f;
        }
        if (ch->pos != NULL && pose->pos != NULL) {
            va = &ch->pos[k0];
            vb = &ch->pos[k1];
            p->x = vb->x * w1 + va->x * w0;
            p->y = vb->y * w1 + va->y * w0;
            p->z = vb->z * w1 + va->z * w0;
        } else if (pose->pos != NULL) {
            p->x = 0.0f;
            p->y = 0.0f;
            p->z = 0.0f;
        }
        if (ch->scale != NULL && pose->scale != NULL) {
            va = &ch->scale[k0];
            vb = &ch->scale[k1];
            s->x = vb->x * w1 + va->x * w0;
            s->y = vb->y * w1 + va->y * w0;
            s->z = vb->z * w1 + va->z * w0;
        } else if (pose->scale != NULL) {
            s->x = 1.0f;
            s->y = 1.0f;
            s->z = 1.0f;
        }
        *parts++ = ch->part;
        q++;
        p++;
        s++;
        pose->count++;
        ch = ch->next;
    }
}

void func_JANM_01288(s32 obj, s32 anim, f32 u, f32 v) {
    JanimPose pose;
    Uvan *an;

    an = uvFtGetData('UVAN', anim);
    if (an != NULL) {
        pose.rot = __builtin_alloca(an->partCount * sizeof(Quat));
        pose.pos = __builtin_alloca(an->partCount * sizeof(Vec3F));
        pose.scale = __builtin_alloca(an->partCount * sizeof(Vec3F));
        pose.parts = __builtin_alloca(an->partCount);
        pose.max = an->partCount;
        pose.count = 0;
        pose.flags = 7;
        func_JANM_01380(&pose, anim, u, v);
        func_JANM_00278(obj, &pose);
    }
}

void func_JANM_01380(JanimPose *pose, s32 anim, f32 u, f32 v) {
    JanimPose a;
    JanimPose b;
    f32 ua;
    f32 ub;
    Uvan *an;
    s32 r1;
    s32 r0;
    s32 pad;

    an = uvFtGetData('UVAN', anim);
    if (an != NULL) {
        a.rot = __builtin_alloca(an->partCount * sizeof(Quat));
        a.pos = __builtin_alloca(an->partCount * sizeof(Vec3F));
        a.scale = __builtin_alloca(an->partCount * sizeof(Vec3F));
        a.parts = __builtin_alloca(an->partCount);
        a.max = an->partCount;
        a.count = 0;
        a.flags = 7;
        b.rot = __builtin_alloca(an->partCount * sizeof(Quat));
        b.pos = __builtin_alloca(an->partCount * sizeof(Vec3F));
        b.scale = __builtin_alloca(an->partCount * sizeof(Vec3F));
        b.parts = __builtin_alloca(an->partCount);
        b.max = an->partCount;
        b.count = 0;
        b.flags = 7;
        if (u < 0.0f) {
            u = (u + 1.0f) - (s32)u;
        }
        if (u > 1.0f) {
            u -= (s32)u;
        }
        if (v < 0.0f) {
            v = (v + 1.0f) - (s32)v;
        }
        if (v > 1.0f) {
            v -= (s32)v;
        }
        u *= (an->cols - 1);
        v *= (an->rows - 1);
        r0 = v;
        if ((an->rows - 1) < r0) {
            r1 = r0 = an->rows - 1;
        } else if (r0 < (an->rows - 1)) {
            r1 = r0 + 1;
        } else {
            r1 = r0;
        }
        ua = (f32)(an->cols * r0) + u;
        ub = (f32)(an->cols * r1) + u;
        if (an->frameCount < 2) {
            func_JANM_00CFC(pose, anim, 0.0f);
            return;
        }
        func_JANM_00CFC(&a, anim, ua / (an->frameCount - 1));
        func_JANM_00CFC(&b, anim, ub / (an->frameCount - 1));
        func_JANM_00434(pose, &a, &b, v - (s32)v);
    }
}

void func_JANM_01704(s32 obj, JanimPose *pose) {
    // an initialised declaration: its line schedules the rot load ahead of the parts load
    Quat *r = pose->rot;

    pose->count = D_JANM_B00008->unk58(obj, r, pose->parts, pose);
}

// module descriptor: interface size, entry point
static struct {
    u16 size;
    u16 unk2;
    void (*entry)(JanmInterface *);
} D_JANM_D00000 = { 0x24, 0, func_JANM_00000 };

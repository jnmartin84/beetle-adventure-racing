// menuslct.o: shared menu helpers: cursor input with key repeat latches, button and left/right
// tests, drawing item lists, boxes, sliders, bars and shadowed text (menu)
#include "common.h"
#include "kernel.h"

typedef union {
    f32 m[4][4];
} Mtx4F;

typedef struct {
    /* 0x00 */ s16 unk0; // selectable
    /* 0x02 */ s16 state; // 0: disabled, 1: enabled, 2: hidden
    /* 0x04 */ s16 unk4; // callback index
    /* 0x06 */ s16 unk6;
    /* 0x08 */ char *text[3]; // one per language
} MenuItem; // size = 0x14

typedef struct {
    /* 0x00 */ s16 count;
    /* 0x02 */ s16 align; // 0: centred, 1: left, 2: right
    /* 0x04 */ s16 cursor;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ MenuItem *items;
} MenuList; // size = 0xC

typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
} MenuPos;

typedef struct Menu {
    /* 0x00 */ s16 nLists;
    /* 0x02 */ s16 unk2;
    /* 0x04 */ struct Menu *parent;
    /* 0x08 */ MenuList *lists;
    /* 0x0C */ MenuPos *pos;
    /* 0x10 */ s16 enter; // callback indices
    /* 0x12 */ s16 draw;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 exit;
    /* 0x18 */ s32 font;
    /* 0x1C */ s32 spacing;
    /* 0x20 */ s32 visible;
} Menu; // size = 0x24

// key repeat latches of one controller port
typedef struct {
    /* 0x00 */ u8 pad0[2];
    /* 0x02 */ u8 up;
    /* 0x03 */ u8 down;
    /* 0x04 */ u8 pad4[4];
} MenuLatch; // size = 0x8

typedef struct {
    void (*unload)(void);
    s32 (*input)(MenuLatch *latch, s16 port, MenuList *list);
    s32 (*button)(s32 port, MenuList *lists);
    s32 (*leftRight)(s32 port, Menu *menu);
    s32 (*shoulder)(s32 port, Menu *menu);
    void (*draw)(Menu *menu, s32 highlight);
    s16 (*firstItem)(MenuList *list);
    s32 (*allSet)(u8 *flags, s16 n);
    s32 (*allClear)(u8 *flags, s16 n);
    void (*box)(s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a);
    void (*gradient)(s32 x0, s32 y0, s32 x1, s32 y1, s32 r0, s32 g0, s32 b0, s32 r1, s32 g1, s32 b1);
    void (*blink)(s16 x, s16 y, u8 r, u8 g, u8 b, char *str);
    void (*hint)(char *str);
    void (*slider)(s32 *value, s32 max, s32 step, s32 index, Menu *menu);
    void (*bar)(s16 x, s16 y, s32 value, s32 step);
    void (*banner)(s32 a);
    void (*text)(s32 x, s32 y, s32 font, u8 r, u8 g, u8 b, u8 a, char *str, s32 shadow);
} MenuInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x24];
    /* 0x024 */ s32 unk24; // players
    /* 0x028 */ u8 pad28[0x174 - 0x28];
    /* 0x174 */ s32 unk174; // language
} GameState;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *m);
    void *unk20[(0x58 - 0x20) / 4];
    void (*ortho)(Mtx4F *m, f32 l, f32 r, f32 b, f32 t);
    void *unk5C[(0x74 - 0x5C) / 4];
    void (*load)(Mtx4F *m);
    void *unk78;
    void (*push)(Mtx4F *m);
} FmtxInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*width)(char *str);
    s32 (*height)(void);
    void *unk20;
    void (*print)(s32 x, s32 y, char *str);
} FontInterface;

// interface table of uvgfxmgr_rom.o (GMGR)
typedef struct {
    void *unk00[0x58 / 4];
    void (*viewport)(s32 x0, s32 x1, s32 y0, s32 y1);
} GmgrInterface;

// interface table of uvdgeom_rom.o (DGEO)
typedef struct {
    void *unk00;
    void (*vtx)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void *unk08;
    void (*begin)(void);
    void *unk10[(0x20 - 0x10) / 4];
    void (*end)(void);
} DgeoInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(u32);
    void (*unk10)(u32);
    void (*unk14)(s32);
    void *unk18[(0x3C - 0x18) / 4];
    void (*unk3C)(void);
    void *unk40;
    void (*unk44)(f32, f32);
    void *unk48[(0x50 - 0x48) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
} StatInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x24 / 4];
    s32 (*unk24)(void);
} GguiInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x1C / 4];
    s32 (*unk1C)(s32 port, s32 button);
    void *unk20[(0x28 - 0x20) / 4];
    s32 (*unk28)(s32 port, s32 button);
    f32 (*unk2C)(s32 port, s32 axis);
} RplyInterface;

extern FmtxInterface *D_80025BFC;  // uvfmtx_rom.o
extern FontInterface *D_80025C00;  // uvfont_rom.o
extern GmgrInterface *D_80025C08;  // uvgfxmgr_rom.o
extern DgeoInterface *D_80025C38;  // uvdgeom_rom.o
extern StatInterface *D_80025C44;  // uvgfxstate_rom.o
extern GguiInterface *D_80025C74;  // gamegui.o
extern RplyInterface *D_80025C90;  // replay.o
extern GameState D_80025CF0;

static u8 D_menu_B00000[16]; // unused

void func_menu_000F0(void);
s32 func_menu_000F8(MenuLatch *latch, s16 port, MenuList *list);
s32 func_menu_00330(s32 port, MenuList *lists);
s32 func_menu_0043C(s32 port, Menu *menu);
s32 func_menu_0056C(s32 port, Menu *menu);
void func_menu_0062C(Menu *menu, s32 highlight);
s16 func_menu_009FC(MenuList *list);
s32 func_menu_00A5C(u8 *flags, s16 n);
s32 func_menu_00B14(u8 *flags, s16 n);
void func_menu_00BCC(s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a);
void func_menu_00E48(s32 x0, s32 y0, s32 x1, s32 y1, s32 r0, s32 g0, s32 b0, s32 r1, s32 g1, s32 b1);
void func_menu_010C4(s16 x, s16 y, u8 r, u8 g, u8 b, char *str);
void func_menu_011B0(char *str);
void func_menu_0126C(s32 *value, s32 max, s32 step, s32 index, Menu *menu);
void func_menu_01320(s16 x, s16 y, s32 value, s32 step);
void func_menu_013F8(s32 a);
void func_menu_0143C(s32 x, s32 y, s32 font, u8 r, u8 g, u8 b, u8 a, char *str, s32 shadow);

void func_menu_00000(MenuInterface *iface) {
    uvFtSetCurrent(iface);
    iface->unload = func_menu_000F0;
    iface->gradient = func_menu_00E48;
    iface->input = func_menu_000F8;
    iface->blink = func_menu_010C4;
    iface->button = func_menu_00330;
    iface->hint = func_menu_011B0;
    iface->leftRight = func_menu_0043C;
    iface->slider = func_menu_0126C;
    iface->shoulder = func_menu_0056C;
    iface->bar = func_menu_01320;
    iface->draw = func_menu_0062C;
    iface->banner = func_menu_013F8;
    iface->firstItem = func_menu_009FC;
    iface->text = func_menu_0143C;
    iface->allSet = func_menu_00A5C;
    iface->allClear = func_menu_00B14;
    iface->box = func_menu_00BCC;
}

void func_menu_000F0(void) {
}

s32 func_menu_000F8(MenuLatch *latch, s16 port, MenuList *list) {
    s32 ret;

    ret = 0;
    if (D_80025C74->unk24() != 0) {
        return 0;
    }
    if (D_80025C90->unk2C(port, 1) > 0.7f || D_80025C90->unk1C(port, 0x800) != 0) {
        ret = 3;
        if (latch[port].up == 0) {
            latch[port].up = 1;
            do {
                list->cursor--;
                if (list->cursor < 0) {
                    list->cursor = list->count - 1;
                }
            } while (list->items[list->cursor].state == 2 || list->items[list->cursor].state == 0);
        }
        latch[port].down = 0;
    } else if (D_80025C90->unk2C(port, 1) < -0.7f || D_80025C90->unk1C(port, 0x400) != 0) {
        ret = 4;
        if (latch[port].down == 0) {
            latch[port].down = 1;
            do {
                list->cursor++;
                if (list->cursor >= list->count) {
                    list->cursor = 0;
                }
            } while (list->items[list->cursor].state == 0 || list->items[list->cursor].state == 2);
        }
        latch[port].up = 0;
    } else {
        latch[port].up = 0;
        latch[port].down = 0;
    }
    return ret;
}

s32 func_menu_00330(s32 port, MenuList *lists) {
    if (D_80025C74->unk24() != 0) {
        return 0;
    }
    if (D_80025C90->unk28(port, 0x4000) != 0) {
        return 7;
    }
    if (lists[port].cursor == -1) {
        return 0;
    }
    if (D_80025C90->unk28(port, 0x8000) != 0) {
        return 8;
    }
    if (D_80025C90->unk28(port, 0x1000) != 0 || D_80025C90->unk28(port, 0x1000) != 0) {
        return 8;
    }
    return 0;
}

s32 func_menu_0043C(s32 port, Menu *menu) {
    if (D_80025C74->unk24() != 0) {
        return 0;
    }
    if (menu->lists[port].cursor != -1) {
        if (D_80025C90->unk2C(port, 0) < -0.7f || D_80025C90->unk28(port, 0x200) != 0) {
            return 1;
        }
        if (D_80025C90->unk2C(port, 0) > 0.7f || D_80025C90->unk28(port, 0x100) != 0) {
            return 2;
        }
    }
    return 0;
}

s32 func_menu_0056C(s32 port, Menu *menu) {
    if (D_80025C74->unk24() != 0) {
        return 0;
    }
    if (menu->lists[port].cursor != -1) {
        if (D_80025C90->unk28(port, 0x20) != 0) {
            return 5;
        }
        if (D_80025C90->unk28(port, 0x10) != 0) {
            return 6;
        }
    }
    return 0;
}

void func_menu_0062C(Menu *menu, s32 highlight) {
    MenuList *lists;
    MenuPos *pos;
    MenuPos *p;
    s32 i;
    s32 first;
    s32 j;
    s32 x;
    s32 count;
    s32 y;

    lists = menu->lists;
    pos = menu->pos;
    first = 0;
    if (menu->visible != 0) {
        D_80025C00->set(menu->font);
        if (D_80025CF0.unk24 == 1) {
            count = 1;
        } else if (D_80025CF0.unk24 == 2) {
            if (menu->nLists == 1) {
                count = 1;
            } else {
                first = 1;
                count = 2;
            }
        } else if (menu->nLists == 1) {
            count = 1;
        } else if (menu->nLists == 2) {
            first = 1;
            count = 1;
        } else {
            first = 3;
            count = D_80025CF0.unk24;
        }
        for (i = 0; i < count; i++) {
            if (lists[i].count > 0) {
                // three statements: `pos + i + first` loads i before pos and every scratch
                // register after it is one off
                p = pos;
                p += i;
                p += first;
                y = p->y;
                for (j = 0; j < lists[i].count; j++) {
                    if (lists[i].items[j].state != 2) {
                        switch (lists[i].align) {
                            case 0:
                                x = p->x - D_80025C00->width(lists[i].items[j].text[D_80025CF0.unk174]) / 2;
                                break;
                            case 2:
                                x = p->x - D_80025C00->width(lists[i].items[j].text[D_80025CF0.unk174]);
                                break;
                            case 1:
                            default:
                                x = p->x;
                                break;
                        }
                        if ((lists[i].items[j].state != 0 && lists[i].cursor != -1) || menu->font == 3) {
                            if (j == lists[i].cursor && highlight != 0) {
                                func_menu_0143C(x, y, menu->font, 0xFB, 0xCC, 0x1E, 0xFF, lists[i].items[j].text[D_80025CF0.unk174], 1);
                            } else {
                                func_menu_0143C(x, y, menu->font, 0xD2, 0xD2, 0xD2, 0xFF, lists[i].items[j].text[D_80025CF0.unk174], 1);
                            }
                        } else {
                            func_menu_0143C(x, y, menu->font, 0xD2, 0xD2, 0xD2, 0xFF, lists[i].items[j].text[D_80025CF0.unk174], 0);
                        }
                        y = y - D_80025C00->height() - menu->spacing;
                    }
                }
            }
        }
    }
}

s16 func_menu_009FC(MenuList *list) {
    s16 i;

    for (i = 0; i < list->count; i++) {
        if (list->items[i].state == 1) {
            return i;
        }
    }
    return -1;
}

s32 func_menu_00A5C(u8 *flags, s16 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (flags[i] == 0) {
            return 0;
        }
    }
    return 1;
}

s32 func_menu_00B14(u8 *flags, s16 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (flags[i] != 0) {
            return 0;
        }
    }
    return 1;
}

void func_menu_00BCC(s32 x0, s32 y0, s32 x1, s32 y1, s32 r, s32 g, s32 b, s32 a) {
    Mtx4F proj;
    Mtx4F m;

    D_80025C44->unk50();
    D_80025C44->unk14(0xFFF);
    D_80025C44->unk44(0.0f, 0.0f);
    D_80025C44->unk3C();
    D_80025C44->unk0C(0x04820000);
    D_80025C44->unk10(0x337C0000);
    D_80025C08->viewport(0, 320, 0, 240);
    D_80025BFC->ortho(&proj, 0.0f, 320.0f, 0.0f, 240.0f);
    D_80025BFC->load(&proj);
    D_80025BFC->identity(&m);
    D_80025BFC->push(&m);
    D_80025C38->begin();
    D_80025C38->vtx(x0, y0, 0, 0, 0, r, g, b, a);
    D_80025C38->vtx(x0, y1, 0, 0, 0, r, g, b, a);
    D_80025C38->vtx(x1, y1, 0, 0, 0, r, g, b, a);
    D_80025C38->vtx(x1, y0, 0, 0, 0, r, g, b, a);
    D_80025C38->end();
    D_80025C44->unk54();
}

void func_menu_00E48(s32 x0, s32 y0, s32 x1, s32 y1, s32 r0, s32 g0, s32 b0, s32 r1, s32 g1, s32 b1) {
    Mtx4F proj;
    Mtx4F m;

    D_80025C44->unk50();
    D_80025C44->unk14(0xFFF);
    D_80025C44->unk44(0.0f, 0.0f);
    D_80025C44->unk3C();
    D_80025C44->unk0C(0x04820000);
    D_80025C44->unk10(0x337C0000);
    D_80025C08->viewport(0, 320, 0, 240);
    D_80025BFC->ortho(&proj, 0.0f, 320.0f, 0.0f, 240.0f);
    D_80025BFC->load(&proj);
    D_80025BFC->identity(&m);
    D_80025BFC->push(&m);
    D_80025C38->begin();
    D_80025C38->vtx(x0, y0, 0, 0, 0, r0, g0, b0, 0xFF);
    D_80025C38->vtx(x0, y1, 0, 0, 0, r1, g1, b1, 0xFF);
    D_80025C38->vtx(x1, y1, 0, 0, 0, r1, g1, b1, 0xFF);
    D_80025C38->vtx(x1, y0, 0, 0, 0, r0, g0, b0, 0xFF);
    D_80025C38->end();
    D_80025C44->unk54();
}

void func_menu_010C4(s16 x, s16 y, u8 r, u8 g, u8 b, char *str) {
    static s16 D_menu_D00000 = 0; // alpha
    static s16 D_menu_D00004 = 0; // direction

    if (D_menu_D00004 != 0) {
        D_menu_D00000 += 15;
        if (D_menu_D00000 >= 255) {
            D_menu_D00000 -= 15;
            D_menu_D00004 = !D_menu_D00004;
        }
    } else {
        D_menu_D00000 -= 15;
        if (D_menu_D00000 <= 0) {
            D_menu_D00000 += 15;
            D_menu_D00004 = !D_menu_D00004;
        }
    }
    D_80025C00->color(r, g, b, D_menu_D00000);
    D_80025C00->print(x, y, str);
}

void func_menu_011B0(char *str) {
    D_80025C00->color(0, 0, 0, 0xFF);
    D_80025C00->set(0);
    D_80025C00->print(159 - D_80025C00->width(str) / 2, 218 - D_80025C00->height(), str);
}

void func_menu_0126C(s32 *value, s32 max, s32 step, s32 index, Menu *menu) {
    static u8 D_menu_D00008 = 0; // repeat delay
    s32 r;

    if (D_menu_D00008 != 0) {
        D_menu_D00008--;
        return;
    }
    r = func_menu_0043C(0, menu);
    if (r == 1) {
        if (*value != 0) {
            *value -= step;
            D_menu_D00008 = 3;
        }
    } else if (r == 2) {
        if (*value < max) {
            *value += step;
            D_menu_D00008 = 3;
        }
    }
}

void func_menu_01320(s16 x, s16 y, s32 value, s32 step) {
    s32 i;
    char buf[12];

    for (i = 0; i < value / step; i++) {
        buf[i] = '>';
    }
    buf[i] = 0;
    D_80025C00->print(x, y, buf);
}

void func_menu_013F8(s32 a) {
    func_menu_00BCC(0x16, 0xE1, 0x12A, 0x10, 0, 0, 0, a);
}

void func_menu_0143C(s32 x, s32 y, s32 font, u8 r, u8 g, u8 b, u8 a, char *str, s32 shadow) {
    s32 off;

    off = 2;
    D_80025C00->set(font);
    D_80025C00->scale(1.0, 1.0);
    if (font == 0) {
        D_80025C00->set(2);
        off = 4;
    }
    if (shadow != 0) {
        if (font != 3) {
            D_80025C00->color(0, 0, 0, 0xAF);
            D_80025C00->print(x + off, y - off, str);
            D_80025C00->set(font);
            D_80025C00->color(0, 0, 0, 0xFF);
            D_80025C00->print(x + 1, y - 1, str);
        }
        D_80025C00->color(r, g, b, a);
        D_80025C00->print(x, y, str);
    } else {
        D_80025C00->set(font);
        D_80025C00->color(0, 0, 0, 0xFF);
        D_80025C00->print(x + 1, y - 1, str);
        D_80025C00->color(0x78, 0x78, 0xBE, 0xE1);
        D_80025C00->print(x, y, str);
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(MenuInterface *);
} D_menu_D0000C = { 0x44, 0, func_menu_00000 };

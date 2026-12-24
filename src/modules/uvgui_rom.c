// uvgui_rom.o: engine GUI library (ugui): a screen of menu bars, pull-down menus and menu
// items, plus parameter editors (numeric fields, connection boxes and sliders) drawn with the
// font module. No Pilotwings 64 counterpart.
#include "common.h"
#include <compiler/ido/stdarg.h>

// a menu item (pool of 120)
typedef struct GuiItem {
    /* 0x00 */ char name[12];
    /* 0x0C */ s16 inUse;
    /* 0x0E */ s16 x0;
    /* 0x10 */ s16 x1;
    /* 0x12 */ s16 y0;
    /* 0x14 */ s16 y1;
    /* 0x16 */ s16 width;
    /* 0x18 */ s16 height;
    /* 0x1C */ void (*onHover)(struct GuiItem*);
    /* 0x20 */ void (*onPress1)(struct GuiItem*);
    /* 0x24 */ void (*onPress2)(struct GuiItem*);
    /* 0x28 */ struct GuiField* field;
    /* 0x2C */ struct GuiSlider* slider;
    /* 0x30 */ struct GuiConn* conn;
} GuiItem; // size = 0x34

// a pull-down menu (pool of 50)
typedef struct GuiMenu {
    /* 0x000 */ char name[30];
    /* 0x01E */ s16 inUse;
    /* 0x020 */ s16 x0;
    /* 0x022 */ s16 x1;
    /* 0x024 */ s16 y0;
    /* 0x026 */ s16 y1;
    /* 0x028 */ GuiItem* items[80];
    /* 0x168 */ s16 count;
    /* 0x16A */ s16 unk16A;
    /* 0x16C */ s16 width;
} GuiMenu; // size = 0x170

// a menu bar (pool of 8)
typedef struct GuiBar {
    /* 0x00 */ char name[30];
    /* 0x1E */ s16 inUse;
    /* 0x20 */ s16 x0;
    /* 0x22 */ s16 x1;
    /* 0x24 */ s16 y0;
    /* 0x26 */ s16 y1;
    /* 0x28 */ GuiMenu* menus[12];
    /* 0x58 */ s16 count;
    /* 0x5A */ s16 unk5A;
} GuiBar; // size = 0x5C

// a numeric field (pool of 135)
typedef struct GuiField {
    /* 0x00 */ char name[30];
    /* 0x1E */ s16 inUse;
    /* 0x20 */ s16 flags; // 2: integer value
    /* 0x24 */ f32 shown;
    /* 0x28 */ f32 value;
    /* 0x2C */ void* ptr;
    /* 0x30 */ f32 min;
    /* 0x34 */ f32 max;
    /* 0x38 */ s16 x0;
    /* 0x3A */ s16 x1;
    /* 0x3C */ s16 y0;
    /* 0x3E */ s16 y1;
    /* 0x40 */ void (*callback)();
    /* 0x44 */ char** labels;
} GuiField; // size = 0x48

// a piecewise-linear curve of the graph module (tag grph)
typedef struct {
    f32 x;
    f32 y;
} GraphPoint;

typedef struct {
    s32 count;
    GraphPoint pts[20];
} Graph;

// a connection box (pool of 20): edits one graph point by point
typedef struct GuiConn {
    /* 0x00 */ Graph* graph;
    /* 0x04 */ char name0[30];
    /* 0x22 */ char name1[30];
    /* 0x40 */ char label[30];
    /* 0x5E */ s16 inUse;
    /* 0x60 */ s16 sel; // selected point, -1 when none
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 timer;
    /* 0x68 */ f32 value;
    /* 0x6C */ f32 min;
    /* 0x70 */ f32 max;
    /* 0x74 */ f32 value2;
    /* 0x78 */ f32 min2;
    /* 0x7C */ f32 max2;
    /* 0x80 */ f32* ptr;
    /* 0x84 */ s16 x0;
    /* 0x86 */ s16 x1;
    /* 0x88 */ s16 y0;
    /* 0x8A */ s16 y1;
    /* 0x8C */ void (*callback)(struct GuiConn*);
} GuiConn; // size = 0x90

// a slider (pool of 10)
typedef struct GuiSlider {
    /* 0x00 */ char name[30];
    /* 0x1E */ s16 inUse;
    /* 0x20 */ s16 unk20;
    /* 0x24 */ f32 vec[3];
    /* 0x30 */ f32* vecPtr;
    /* 0x34 */ f32 min;
    /* 0x38 */ f32 max;
    /* 0x3C */ s16 x0;
    /* 0x3E */ s16 x1;
    /* 0x40 */ s16 y0;
    /* 0x42 */ s16 y1;
    /* 0x44 */ s16 axis;
    /* 0x48 */ void (*callback)(struct GuiSlider*);
} GuiSlider; // size = 0x4C

// the screen the caller owns
typedef struct GuiScreen {
    /* 0x00 */ GuiBar* bars[20];
    /* 0x50 */ s16 count;
    /* 0x52 */ s16 unk52;
    /* 0x54 */ s16 x0;
    /* 0x56 */ s16 x1;
    /* 0x58 */ s16 y0;
    /* 0x5A */ s16 y1;
    /* 0x5C */ s32 buttons; // 1: button 1 pressed, 2: button 2 pressed
    /* 0x60 */ f32 stickX;
    /* 0x64 */ f32 stickY;
    /* 0x68 */ f32 cursorX;
    /* 0x6C */ f32 cursorY;
    /* 0x70 */ s16 cursorXi;
    /* 0x72 */ s16 cursorYi;
    /* 0x74 */ s32 button1;
    /* 0x78 */ s32 button2;
    /* 0x7C */ s32 axisX;
    /* 0x80 */ u32 axisY;
    /* 0x84 */ u8 contIdx;
    /* 0x86 */ s16 fontFile;
    /* 0x88 */ s16 font;
    /* 0x8A */ u8 cursorOn;
    /* 0x8B */ u8 unk8B;
} GuiScreen;

// interface table this module fills (COMM header size 0x148)
typedef struct {
    void* unk00;
    void* unk04;
    void* unk08;
    void* unk0C;
    void* unk10;
    void* unk14;
    void* unk18;
    void* unk1C;
    void* unk20;
    void* unk24;
    void* unk28;
    void* unk2C;
    void* unk30;
    void* unk34;
    void* unk38;
    void* unk3C;
    void* unk40;
    void* unk44;
    void* unk48;
    void* unk4C;
    void* unk50;
    void* unk54;
    void* unk58;
    void* unk5C;
    void* unk60;
    void* unk64;
    void* unk68;
    void* unk6C;
    void* unk70;
    void* unk74;
    void* unk78;
    void* unk7C;
    void* unk80;
    void* unk84;
    void* unk88;
    void* unk8C;
    void* unk90;
    void* unk94;
    void* unk98;
    void* unk9C;
    void* unkA0;
    void* unkA4;
    void* unkA8;
    void* unkAC;
    void* unkB0;
    void* unkB4;
    void* unkB8;
    void* unkBC;
    void* unkC0;
    void* unkC4;
    void* unkC8;
    void* unkCC;
    void* unkD0;
    void* unkD4;
    void* unkD8;
    void* unkDC;
    void* unkE0;
    void* unkE4;
    void* unkE8;
    void* unkEC;
    void* unkF0;
    void* unkF4;
    void* unkF8;
    void* unkFC;
    void* unk100;
    void* unk104;
    void* unk108;
    void* unk10C;
    void* unk110;
    void* unk114;
    void* unk118;
    void* unk11C;
    void* unk120;
    void* unk124;
    void* unk128;
    void* unk12C;
    void* unk130;
    void* unk134;
    void* unk138;
    void* unk13C;
    void* unk140;
    void* unk144;
} GuiInterface;

extern void uvFtSetCurrent(void* iface);
extern void* uvModuleGet(u32 tag);
extern void uvModuleRelease(u32 tag);
extern void _uvMediaCopy(void* vAddr, void* devAddr, u32 nbytes);
extern void* uvFtAcquire(u32 tag, s32 idx);

// interface table of the string module (tag STRG), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    char* (*strchr)(const char*, const char);
    u32 (*strlen)(const char*);
    int (*strcmp)(const char*, const char*);
    void (*sprintf)(char*, const char*, ...);
} StrgInterface;

typedef struct {
    f32 m[4][4];
} Mtx4F;

// interface table of the float matrix module (tag FMTX), as far as this module uses it
typedef struct {
    u8 pad0[0x1C];
    void (*identity)(Mtx4F* m);
    u8 pad20[0x58 - 0x20];
    void (*ortho)(Mtx4F* m, f32 left, f32 right, f32 bottom, f32 top);
    u8 pad5C[0x74 - 0x5C];
    void (*setProjection)(Mtx4F* m);
    void* unk78;
    void (*setView)(Mtx4F* m);
} FmtxInterface;

// interface table of the graphics state module (tag STAT), as far as this module uses it
typedef struct {
    u8 pad0[0xC];
    void (*setFlags)(s32 flags);
    void (*clearFlags)(s32 flags);
    u8 pad14[0x44 - 0x14];
    void (*fog)(f32 start, f32 end);
    u8 pad48[0x50 - 0x48];
    void (*begin)(void);
    void (*end)(void);
} StatInterface;

// interface table of the graphics manager module (tag GMGR), as far as this module uses it
typedef struct {
    u8 pad0[0x34];
    f32 (*frameTime)(void);
    u8 pad38[0x58 - 0x38];
    void (*viewport)(s32 x0, s32 x1, s32 y0, s32 y1);
    u8 pad5C[0x84 - 0x5C];
    s32 (*height)(void);
    s32 (*width)(void);
} GmgrInterface;

// interface table of the controller module (tag CONT), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    s32 (*update)(void);
    s32 (*checkInserted)(s32 contIdx);
    f32 (*getStick)(s32 contIdx, s32 axis);
    s32 (*buttonCheck)(s32 contIdx, s32 mask);
    u16 (*getButton)(s32 contIdx);
    s32 (*buttonPress)(s32 contIdx, s32 mask);
    s32 (*buttonRelease)(s32 contIdx, s32 mask);
} ContInterface;

// interface table of the display geometry module (tag DGEO), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    s16 (*vtx)(s32 x, s32 y, s32 z, s32 s, s32 t, s32 r, s32 g, s32 b, s32 a);
    void (*unk08)(s32 first, s32 count);
    void (*beginPoly)(void);
    void (*beginGrid)(void);
    void (*beginTmesh)(void);
    void (*endTmesh)(void);
    void (*endGrid)(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
    void (*endPoly)(void);
} DgeoInterface;

// interface table of the font module (tag FONT), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    void (*set)(s32 fontId);
    void (*scale)(f64 x, f64 y);
    void (*color)(u8 r, u8 g, u8 b, u8 a);
    s32 (*unk10)(s16* str16);
    s32 (*unk14)(s16* str16);
    s32 (*width)(const char* str);
    s32 (*height)(void);
    s32 (*printStr16)(s32 x, s32 y, s16* str16, s32 strLen, s32 end);
    void (*printStr)(s32 x, s32 y, char* str);
    void (*genDlist)(void);
} FontInterface;

static GuiSlider D_ugui_B00000[10];
static FmtxInterface* D_ugui_B002F8;
static FontInterface* D_ugui_B002FC;
static GmgrInterface* D_ugui_B00300;
static StatInterface* D_ugui_B00304;
static DgeoInterface* D_ugui_B00308;
// interface table of the graph module (tag grph), as far as this module uses it
typedef struct {
    void (*unk00)(void);
    f32 (*eval)(Graph* g, f32 x);
    void (*check)(char* name, Graph* g);
    s32 (*insert)(Graph* g, s32 idx);
    s32 (*remove)(Graph* g, s32 idx);
} GrphInterface;

static GrphInterface* D_ugui_B0030C;
static ContInterface* D_ugui_B00310;
static StrgInterface* D_ugui_B00314;
static GuiItem D_ugui_B00318[120];
static GuiBar D_ugui_B01B78[8];
static GuiMenu D_ugui_B01E58[50];
static GuiField D_ugui_B06638[135];
static GuiConn D_ugui_B08C30[20];

s16 D_ugui_D00000 = 0;

void func_ugui_00498(void);
void func_ugui_00510(GuiScreen* screen);
void func_ugui_006B8(GuiScreen* screen, GuiBar* bar);
void func_ugui_00754(GuiScreen* screen);
void func_ugui_00990(s16 x0, s16 x1, s16 y0, s16 y1, s16 border, u8 r, u8 g, u8 b, u8 a);
void func_ugui_00F44(s16 x0, s16 x1, s16 y0, s16 y1, char* str, u8 r, u8 g, u8 b, u8 a);
void func_ugui_0104C(s16 x, s16 y);
void func_ugui_0126C(GuiScreen* screen, s16 x0, s16 x1, s16 y0, s16 y1);
s32 func_ugui_01290(GuiScreen* screen);
void func_ugui_015B8(GuiScreen* screen, s16 prop, s32 value);
void func_ugui_01614(GuiScreen* screen, s16 file, s16 font);
void func_ugui_016A0(GuiScreen* screen, s8 on);
void func_ugui_016AC(GuiScreen* screen, s16 x, s16 y);
void func_ugui_016E0(s16 arg0);
void func_ugui_016F0(GuiScreen* screen);
void func_ugui_01BC8(void);
s16 func_ugui_01CA0(void);
GuiItem* func_ugui_01CE0(s16 id);
void func_ugui_01D10(GuiItem* item, char* name);
void func_ugui_01D74(GuiItem* item, s16 inUse);
void func_ugui_01D80(GuiItem* item, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_01DC4(GuiItem* item);
s32 func_ugui_020A0(GuiItem* item, u8 button, s16 x, s16 y, s32 arg4, f32 arg5, f32 arg6);
void func_ugui_0221C(GuiItem* item, s16 kind, void (*callback)(GuiItem*));
void func_ugui_02268(GuiItem* item, GuiField* field);
void func_ugui_02308(GuiItem* item, GuiSlider* slider);
void func_ugui_023A8(GuiItem* item, GuiConn* conn);
void func_ugui_02638(void);
s16 func_ugui_02698(void);
GuiBar* func_ugui_026E8(s16 id);
void func_ugui_02718(GuiBar* bar, char* name);
void func_ugui_0277C(GuiBar* bar, s16 inUse);
void func_ugui_02788(GuiBar* bar, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_027AC(GuiBar* bar, GuiMenu* menu);
void func_ugui_02850(GuiBar* bar);
s32 func_ugui_0293C(GuiBar* bar, u8 button, s16 x, s16 y, s32 arg4, f32 arg5, f32 arg6);
void func_ugui_02B00(void);
s16 func_ugui_02B60(void);
GuiMenu* func_ugui_02BA0(s16 id);
void func_ugui_02BD0(GuiMenu* menu, char* name);
void func_ugui_02C34(GuiMenu* menu, s16 inUse);
void func_ugui_02C40(GuiMenu* menu, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_02C74(GuiMenu* menu, GuiItem* item);
void func_ugui_02D1C(GuiMenu* menu);
s32 func_ugui_02E48(GuiMenu* menu, u8 button, s16 x, s16 y, s32 arg4, f32 arg5, f32 arg6);
void func_ugui_0300C(void);
s16 func_ugui_031A4(void);
void func_ugui_031E4(s16 id);
GuiField* func_ugui_0320C(s16 id);
void func_ugui_03234(GuiField* field, char* name);
void func_ugui_03298(GuiField* field, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_032BC(GuiField* field);
void func_ugui_037D8(GuiField* field, void (*callback)());
void func_ugui_037E0(GuiField* field, f32 min, f32 max, f32 value, void* ptr);
void func_ugui_038D8(GuiField* field, s16 flags);
void func_ugui_038E4(GuiField* field, u8 contIdx, f32 stick);
void func_ugui_03C50(GuiField* field, s16 state);
void func_ugui_03CA4(GuiField* field, char** labels);
void func_ugui_03CAC(void);
s16 func_ugui_03E78(void);
void func_ugui_03EB8(s16 id);
GuiConn* func_ugui_03EE0(s16 id);
void func_ugui_03F08(GuiConn* conn, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_03F2C(GuiConn* conn, char* name0, char* name1);
void func_ugui_04010(GuiConn* conn, Graph* graph, f32 arg2, f32 arg3, f32 arg4, f32* arg5);
void func_ugui_0404C(GuiConn* conn, void (*callback)(GuiConn*));
void func_ugui_04054(GuiConn* conn, u8 contIdx, f32 stick);
void func_ugui_046B4(GuiConn* conn);
void func_ugui_05CEC(GuiConn* conn, s16 state);
void func_ugui_05D1C(GuiConn* conn, ...);
void func_ugui_05D78(void);
s16 func_ugui_05F20(void);
void func_ugui_05F60(s16 id);
GuiSlider* func_ugui_05F90(s16 id);
void func_ugui_05FC0(GuiSlider* slider, char* name);
void func_ugui_06024(GuiSlider* slider, s16 x0, s16 x1, s16 y0, s16 y1);
void func_ugui_06048(GuiSlider* slider);
void func_ugui_06B00(GuiSlider* slider, void (*callback)(GuiSlider*));
void func_ugui_06B08(GuiSlider* slider, f32 min, f32 max, f32* vec, f32* vecPtr);
void func_ugui_06B7C(GuiSlider* slider, s16 arg1);
void func_ugui_06B88(GuiSlider* slider, u8 contIdx, f32 stick);
void func_ugui_06E28(GuiSlider* slider, s16 state);

void func_ugui_00000(GuiInterface* iface) {
    uvFtSetCurrent(iface);
    iface->unk130 = (void*)func_ugui_06048;
    iface->unk134 = (void*)func_ugui_06B00;
    iface->unk138 = (void*)func_ugui_06B08;
    iface->unk13C = (void*)func_ugui_06B7C;
    iface->unk04 = (void*)func_ugui_00510;
    iface->unk08 = (void*)func_ugui_006B8;
    iface->unk0C = (void*)func_ugui_00754;
    iface->unk10 = (void*)func_ugui_00990;
    iface->unk14 = (void*)func_ugui_00F44;
    iface->unk18 = (void*)func_ugui_0104C;
    iface->unk1C = (void*)func_ugui_0126C;
    iface->unk20 = (void*)func_ugui_01290;
    iface->unk24 = (void*)func_ugui_015B8;
    iface->unkA0 = (void*)func_ugui_02C34;
    iface->unkA4 = (void*)func_ugui_02C40;
    iface->unkA8 = (void*)func_ugui_02C74;
    iface->unkAC = (void*)func_ugui_02D1C;
    iface->unk140 = (void*)func_ugui_06B88;
    iface->unkB0 = (void*)func_ugui_02E48;
    iface->unk144 = (void*)func_ugui_06E28;
    iface->unkB4 = (void*)func_ugui_0300C;
    iface->unkB8 = (void*)func_ugui_031A4;
    iface->unkBC = (void*)func_ugui_031E4;
    iface->unkC0 = (void*)func_ugui_0320C;
    iface->unkC4 = (void*)func_ugui_03234;
    iface->unk28 = (void*)func_ugui_01614;
    iface->unk2C = (void*)func_ugui_016A0;
    iface->unk30 = (void*)func_ugui_016AC;
    iface->unk34 = (void*)func_ugui_016E0;
    iface->unkC8 = (void*)func_ugui_03298;
    iface->unk38 = (void*)func_ugui_016F0;
    iface->unkCC = (void*)func_ugui_032BC;
    iface->unk3C = (void*)func_ugui_01BC8;
    iface->unkD0 = (void*)func_ugui_037D8;
    iface->unk40 = (void*)func_ugui_01CA0;
    iface->unkD4 = (void*)func_ugui_037E0;
    iface->unk44 = (void*)func_ugui_01CE0;
    iface->unkD8 = (void*)func_ugui_038D8;
    iface->unk48 = (void*)func_ugui_01D10;
    iface->unkDC = (void*)func_ugui_038E4;
    iface->unk4C = (void*)func_ugui_01D74;
    iface->unkE0 = (void*)func_ugui_03C50;
    iface->unkE4 = (void*)func_ugui_03CA4;
    iface->unkE8 = (void*)func_ugui_03CAC;
    iface->unkEC = (void*)func_ugui_03E78;
    iface->unk00 = (void*)func_ugui_00498;
    iface->unk50 = (void*)func_ugui_01D80;
    iface->unk54 = (void*)func_ugui_01DC4;
    iface->unk58 = (void*)func_ugui_020A0;
    iface->unk5C = (void*)func_ugui_0221C;
    iface->unk60 = (void*)func_ugui_02268;
    iface->unkF0 = (void*)func_ugui_03EB8;
    iface->unk64 = (void*)func_ugui_02308;
    iface->unkF4 = (void*)func_ugui_03EE0;
    iface->unk68 = (void*)func_ugui_023A8;
    iface->unkF8 = (void*)func_ugui_03F08;
    iface->unk6C = (void*)func_ugui_02638;
    iface->unkFC = (void*)func_ugui_03F2C;
    iface->unk70 = (void*)func_ugui_02698;
    iface->unk100 = (void*)func_ugui_04010;
    iface->unk74 = (void*)func_ugui_026E8;
    iface->unk104 = (void*)func_ugui_0404C;
    iface->unk108 = (void*)func_ugui_04054;
    iface->unk10C = (void*)func_ugui_046B4;
    iface->unk110 = (void*)func_ugui_05CEC;
    iface->unk114 = (void*)func_ugui_05D1C;
    iface->unk78 = (void*)func_ugui_02718;
    iface->unk7C = (void*)func_ugui_0277C;
    iface->unk80 = (void*)func_ugui_02788;
    iface->unk84 = (void*)func_ugui_027AC;
    iface->unk118 = (void*)func_ugui_05D78;
    iface->unk88 = (void*)func_ugui_02850;
    iface->unk11C = (void*)func_ugui_05F20;
    iface->unk8C = (void*)func_ugui_0293C;
    iface->unk120 = (void*)func_ugui_05F60;
    iface->unk90 = (void*)func_ugui_02B00;
    iface->unk124 = (void*)func_ugui_05F90;
    iface->unk94 = (void*)func_ugui_02B60;
    iface->unk128 = (void*)func_ugui_05FC0;
    iface->unk98 = (void*)func_ugui_02BA0;
    iface->unk12C = (void*)func_ugui_06024;
    iface->unk9C = (void*)func_ugui_02BD0;
#line 334
    D_ugui_B002F8 = uvModuleGet('FMTX');
#line 419
    D_ugui_B002FC = uvModuleGet('FONT');
    D_ugui_B00300 = uvModuleGet('GMGR');
    D_ugui_B00304 = uvModuleGet('STAT');
    D_ugui_B00308 = uvModuleGet('DGEO');
    D_ugui_B0030C = uvModuleGet('grph');
    D_ugui_B00314 = uvModuleGet('STRG');
    D_ugui_B00310 = uvModuleGet('CONT');
}

void func_ugui_00498(void) {
    uvModuleRelease('FMTX');
    uvModuleRelease('FONT');
    uvModuleRelease('GMGR');
    uvModuleRelease('STAT');
    uvModuleRelease('DGEO');
    uvModuleRelease('grph');
    uvModuleRelease('CONT');
    uvModuleRelease('STRG');
}

void func_ugui_00510(GuiScreen* screen) {
    s32 i;

    func_ugui_01BC8();
    func_ugui_02B00();
    func_ugui_02638();
    func_ugui_03CAC();
    func_ugui_0300C();
    func_ugui_05D78();
    screen->count = 0;
    for (i = 0; i < 20; i++) screen->bars[i] = NULL;
    screen->x0 = 0;
    screen->x1 = D_ugui_B00300->width() - 1;
    screen->y0 = 0;
    screen->y1 = D_ugui_B00300->height() - 1;
    screen->cursorXi = D_ugui_B00300->width() / 2;
    screen->cursorYi = D_ugui_B00300->height() / 2;
    screen->cursorX = screen->cursorXi;
    screen->cursorY = screen->cursorYi;
    screen->button1 = 0x8000;
    screen->button2 = 0x4000;
    screen->axisX = 0;
    screen->axisY = 1;
    screen->buttons = 0;
    screen->font = -1;
    screen->cursorOn = 1;
    screen->unk8B = 1;
    screen->stickX = 0.0f;
    screen->stickY = 0.0f;
    for (i = 0; i < 4; i++) {
        if (D_ugui_B00310->checkInserted(i) == 0) {
            break;
        }
    }
    screen->contIdx = i - 1;
}
void func_ugui_006B8(GuiScreen* screen, GuiBar* bar) {
    s32 i;
    s16 y;

    for (i = 0; i < 20; i++) {
        if (screen->bars[i] == NULL) {
            break;
        }
    }
    if (i != 20) {
        screen->bars[i] = bar;
        screen->count++;
        y = screen->y1 - i * 12 - 12;
        func_ugui_02788(bar, screen->x0, screen->x1, y, y + 12);
    }
}
void func_ugui_00754(GuiScreen* screen) {
    s32 i;
    Mtx4F proj;
    Mtx4F view;

    D_ugui_B00300->viewport(0, D_ugui_B00300->width() - 1, 0, D_ugui_B00300->height() - 1);
    D_ugui_B002F8->ortho(&proj, -0.5f, D_ugui_B00300->width() + 0.5f, -0.5f, D_ugui_B00300->height() + 0.5f);
    D_ugui_B002F8->setProjection(&proj);
    D_ugui_B002F8->identity(&view);
    D_ugui_B002F8->setView(&view);
    D_ugui_B00304->begin();
    D_ugui_B00304->fog(0.0f, 0.0f);
    D_ugui_B00304->setFlags(0x04800FFF);
    D_ugui_B00304->clearFlags(0x9A640000);
    if (screen->font >= 0) {
        D_ugui_B002FC->set(screen->font);
    }
    for (i = 0; i < screen->count; i++) {
        func_ugui_02850(screen->bars[i]);
    }
    D_ugui_B002FC->genDlist();
    if (screen->cursorOn && D_ugui_D00000 == 0) {
        func_ugui_0104C(screen->cursorXi, screen->cursorYi);
    }
    D_ugui_B00304->end();
}
void func_ugui_00990(s16 x0, s16 x1, s16 y0, s16 y1, s16 border, u8 r, u8 g, u8 b, u8 a) {
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x0 + border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0 + border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->endPoly();
    if (r > 20) {
        r -= 20;
    }
    if (g > 20) {
        g -= 20;
    }
    if (b > 20) {
        b -= 20;
    }
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x1, y1, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0, y1, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0 + border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->endPoly();
    if (r > 20) {
        r -= 20;
    }
    if (g > 20) {
        g -= 20;
    }
    if (b > 20) {
        b -= 20;
    }
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x0, y0, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0 + border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0 + border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0, y1, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->endPoly();
    if (r > 20) {
        r -= 20;
    }
    if (g > 20) {
        g -= 20;
    }
    if (b > 20) {
        b -= 20;
    }
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x0, y0, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1, y0, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x0 + border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->endPoly();
    if (r > 20) {
        r -= 20;
    }
    if (g > 20) {
        g -= 20;
    }
    if (b > 20) {
        b -= 20;
    }
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x1, y0, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1, y1, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y1 - border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->vtx(x1 - border, y0 + border, 0, 0, 0, r, g, b, a);
    D_ugui_B00308->endPoly();
}
void func_ugui_00F44(s16 x0, s16 x1, s16 y0, s16 y1, char* str, u8 r, u8 g, u8 b, u8 a) {
    s32 len;
    s16 w;
    s16 h;
    s16 x;
    s16 y;

    w = D_ugui_B002FC->width(str);
    h = D_ugui_B002FC->height();
    y = y0 + ((s16)(y1 - y0) - h) / 2 - 1;
    D_ugui_B002FC->color(r, g, b, a);
    x = x0 + ((s16)(x1 - x0) - w) / 2 - 1;
    D_ugui_B002FC->printStr(x, y, str);
}
void func_ugui_0104C(s16 x, s16 y) {
    u8 r;
    u8 g;
    u8 b;
    static s32 blink = 0;

    blink = !blink;
    if (blink) {
        b = 255;
        g = 255;
        r = 255;
    } else {
        b = 0;
        g = 0;
        r = 0;
    }
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x, y, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->vtx(x + 6, y - 13, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->vtx(x + 6, y - 6, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->endPoly();
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x, y, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->vtx(x + 6, y - 6, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->vtx(x + 13, y - 6, 0, 0, 0, r, g, b, 127);
    D_ugui_B00308->endPoly();
}

void func_ugui_0126C(GuiScreen* screen, s16 x0, s16 x1, s16 y0, s16 y1) {
    screen->x0 = x0;
    screen->x1 = x1;
    screen->y0 = y0;
    screen->y1 = y1;
}

s32 func_ugui_01290(GuiScreen* screen) {
    f32 dt;
    s32 i;

    if (screen->unk8B) {
        func_ugui_016F0(screen);
        screen->unk8B = 0;
    }
    screen->buttons = 0;
    if (D_ugui_B00310->buttonPress(screen->contIdx, screen->button1) != 0) {
        screen->buttons = 1;
    }
    if (D_ugui_B00310->buttonPress(screen->contIdx, screen->button2) != 0) {
        screen->buttons = 2;
    }
    screen->stickX = D_ugui_B00310->getStick(screen->contIdx, screen->axisX);
    screen->stickY = D_ugui_B00310->getStick(screen->contIdx, screen->axisY);
    screen->stickX *= (screen->stickX >= 0.0f ? 1 : -1) * screen->stickX;
    screen->stickY *= (screen->stickY >= 0.0f ? 1 : -1) * screen->stickY;
    if (D_ugui_B00310->buttonPress(screen->contIdx, 0x200) != 0) {
        screen->stickX -= 0.25f;
    }
    if (D_ugui_B00310->buttonPress(screen->contIdx, 0x100) != 0) {
        screen->stickX += 0.25f;
    }
    if (D_ugui_D00000 == 0) {
        dt = D_ugui_B00300->frameTime();
        screen->cursorX += 240.0f * screen->stickX * dt;
        screen->cursorY += 240.0f * screen->stickY * dt;
        if (screen->cursorX < screen->x0 + 1) {
            screen->cursorX = screen->x0 + 1;
        } else if (screen->cursorX > screen->x1 - 1) {
            screen->cursorX = screen->x1 - 1;
        }
        if (screen->cursorY < screen->y0 + 1) {
            screen->cursorY = screen->y0 + 1;
        } else if (screen->cursorY > screen->y1 - 1) {
            screen->cursorY = screen->y1 - 1;
        }
        screen->cursorXi = screen->cursorX;
        screen->cursorYi = screen->cursorY;
    }
    for (i = 0; i < screen->count; i++) {
        func_ugui_0293C(screen->bars[i], screen->contIdx, screen->cursorXi, screen->cursorYi, screen->buttons,
                        screen->stickX, screen->stickY);
    }
    return 1;
}
void func_ugui_015B8(GuiScreen* screen, s16 prop, s32 value) {
    switch (prop) {
        case 1:
            screen->button1 = value;
            break;
        case 2:
            screen->button2 = value;
            break;
        case 17:
            screen->axisX = value;
            break;
        case 18:
            screen->axisY = value;
            break;
        case 16:
            screen->contIdx = value;
            break;
    }
}

void func_ugui_01614(GuiScreen* screen, s16 file, s16 font) {
    screen->fontFile = file;
    screen->font = font;
    if (file != -1) {
        uvFtAcquire('UVDS', file);
    }
    D_ugui_B002FC->set(font);
    screen->unk8B = 1;
}

void func_ugui_016A0(GuiScreen* screen, s8 on) {
    screen->cursorOn = on;
}

void func_ugui_016AC(GuiScreen* screen, s16 x, s16 y) {
    screen->cursorXi = x;
    screen->cursorYi = y;
    screen->cursorX = screen->cursorXi;
    screen->cursorY = screen->cursorYi;
}

void func_ugui_016E0(s16 arg0) {
    D_ugui_D00000 = arg0;
}

void func_ugui_016F0(GuiScreen* screen) {
    GuiBar* bar;
    GuiMenu* menu;
    GuiItem* item;
    s32 i;
    s32 j;
    s32 k;
    s32 maxW;
    s32 w;
    s32 x;
    s32 barW;
    s32 barMid;
    s32 mid;
    s16 len;
    s32 h;

    D_ugui_B002FC->set(screen->font);
    for (i = 0; i < screen->count; i++) {
        bar = screen->bars[i];
        x = bar->x0;
        for (j = 0; j < bar->count; j++) {
            menu = bar->menus[j];
            maxW = 0;
            menu->width = D_ugui_B002FC->width(menu->name);
            menu->x0 = x - 2;
            menu->x1 = menu->x0 + menu->width + 8;
            x = menu->x1 + 3;
            func_ugui_02C40(menu, menu->x0, menu->x1, menu->y0, menu->y1);
            for (k = 0; k < menu->count; k++) {
                item = menu->items[k];
                w = D_ugui_B002FC->width(item->name);
                if (maxW < w) {
                    maxW = w;
                }
            }
            for (k = 0; k < menu->count; k++) {
                item = menu->items[k];
                barW = bar->x1 - bar->x0 + 1;
                barMid = (bar->x1 + bar->x0) / 2;
                mid = (menu->x0 + menu->x1) / 2;
                w = (s32)(maxW * ((f32)(mid - barMid) / (f32)barW) / 2);
                item->x0 = mid - maxW / 2 - w - 2;
                item->x1 = item->x0 + maxW + 4;
                func_ugui_01D80(item, item->x0, item->x1, item->y0, item->y1);
                if (item->conn != NULL) {
                    if (menu->x1 < D_ugui_B00300->width() / 2) {
                        len = screen->x1 - item->x1 - 20;
                        if (len < 40) {
                            len = 40;
                        } else if (len > 160) {
                            len = 160;
                        }
                        func_ugui_03F08(item->conn, item->x1 + 10, item->x1 + len + 10,
                                        D_ugui_B00300->height() / 2 - len / 2, D_ugui_B00300->height() / 2 + len / 2);
                    } else {
                        len = item->x0 - screen->x0 - 20;
                        if (len < 40) {
                            len = 40;
                        } else if (len > 160) {
                            len = 160;
                        }
                        func_ugui_03F08(item->conn, item->x0 - len - 10, item->x0 - 10,
                                        D_ugui_B00300->height() / 2 - len / 2, D_ugui_B00300->height() / 2 + len / 2);
                    }
                }
            }
        }
    }
}
void func_ugui_01BC8(void) {
    s32 i;

    for (i = 0; i < 120; i++) {
        D_ugui_B00318[i].inUse = 0;
        D_ugui_B00318[i].x0 = 0;
        D_ugui_B00318[i].x1 = 65;
        D_ugui_B00318[i].y0 = 0;
        D_ugui_B00318[i].y1 = 12;
        D_ugui_B00318[i].onHover = NULL;
        D_ugui_B00318[i].onPress1 = NULL;
        D_ugui_B00318[i].onPress2 = NULL;
        D_ugui_B00318[i].field = NULL;
        D_ugui_B00318[i].slider = NULL;
        D_ugui_B00318[i].conn = NULL;
    }
}

s16 func_ugui_01CA0(void) {
    s32 i;

    for (i = 0; i < 120; i++) {
        if (D_ugui_B00318[i].inUse == 0) {
            break;
        }
    }
    D_ugui_B00318[i].inUse = 1;
    return i;
}

GuiItem* func_ugui_01CE0(s16 id) {
    return &D_ugui_B00318[id];
}

void func_ugui_01D10(GuiItem* item, char* name) {
    char buf[12];
    s32 i;
    s32 pad1;
    s32 pad2;

    for (i = 0; i < 12; i++) {
        if (name[i] >= 'a') {
            buf[i] = name[i] - 0x20;
        } else {
            buf[i] = name[i];
        }
    }
    _uvMediaCopy(item->name, buf, 12);
}

void func_ugui_01D74(GuiItem* item, s16 inUse) {
    item->inUse = inUse;
}

void func_ugui_01D80(GuiItem* item, s16 x0, s16 x1, s16 y0, s16 y1) {
    item->x0 = x0;
    item->x1 = x1;
    item->y0 = y0;
    item->y1 = y1;
    item->height = item->y1 - item->y0;
    item->width = item->x1 - item->x0;
}

void func_ugui_01DC4(GuiItem* item) {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    GuiField* field;
    GuiSlider* slider;
    GuiConn* conn;

    switch (item->inUse) {
        case 1:
            b = 0;
            g = 0;
            r = 0;
            a = 80;
            break;
        case 2:
            b = 255;
            g = 255;
            r = 255;
            a = 255;
            break;
        case 3:
            b = 0;
            g = 0;
            r = 0;
            a = 255;
            break;
        case 4:
            b = 0;
            g = 0;
            r = 0;
            a = 64;
            break;
        default:
            return;
    }
    func_ugui_00990(item->x0, item->x1, item->y0, item->y1, 2, r, g, b, a);
    switch (item->inUse) {
        case 1:
            r = 255;
            g = 255;
            b = 255;
            a = 200;
            break;
        case 2:
            r = 0;
            g = 0;
            b = 0;
            a = 255;
            break;
        case 3:
            r = 0;
            g = 255;
            b = 0;
            a = 255;
            break;
        case 4:
            r = 255;
            g = 0;
            b = 0;
            a = 255;
            break;
    }
    func_ugui_00F44(item->x0, item->x1, item->y0, item->y1, item->name, r, g, b, a);
    if (item->field != NULL) {
        field = item->field;
        if (item->inUse == 3) {
            if (field->inUse == 1) {
                func_ugui_03C50(field, 2);
                func_ugui_016E0(1);
            } else {
                func_ugui_03C50(field, 1);
                func_ugui_016E0(0);
            }
        }
        if (item->inUse == 2) {
            func_ugui_032BC(item->field);
        }
    }
    if (item->slider != NULL) {
        slider = item->slider;
        if (item->inUse == 3) {
            if (slider->inUse == 1) {
                func_ugui_06E28(slider, 2);
                func_ugui_016E0(1);
            } else {
                func_ugui_06E28(slider, 1);
                func_ugui_016E0(0);
            }
        }
        if (item->inUse == 2) {
            func_ugui_06048(item->slider);
        }
    }
    if (item->conn != NULL) {
        conn = item->conn;
        if (item->inUse == 3) {
            if (conn->inUse == 1) {
                func_ugui_05CEC(conn, 2);
                func_ugui_016E0(1);
            } else {
                func_ugui_05CEC(conn, 1);
                func_ugui_016E0(0);
            }
        }
        if (item->inUse == 2) {
            func_ugui_046B4(item->conn);
        }
    }
}
s32 func_ugui_020A0(GuiItem* item, u8 button, s16 x, s16 y, s32 flags, f32 arg5, f32 arg6) {
    if (item->field != NULL) {
        func_ugui_038E4(item->field, button, arg5);
    }
    if (item->conn != NULL) {
        func_ugui_04054(item->conn, button, arg5);
    }
    if (item->slider != NULL) {
        func_ugui_06B88(item->slider, button, arg5);
    }
    if (x < item->x0) {
        item->inUse = 1;
        return 0;
    }
    if (x > item->x1) {
        item->inUse = 1;
        return 0;
    }
    if (y < item->y0) {
        item->inUse = 1;
        return 0;
    }
    if (y > item->y1) {
        item->inUse = 1;
        return 0;
    }
    if (flags & 1) {
        item->inUse = 3;
        if (item->onPress1 != NULL) {
            item->onPress1(item);
        }
    } else if (flags & 2) {
        item->inUse = 4;
        if (item->onPress2 != NULL) {
            item->onPress2(item);
        }
    } else {
        item->inUse = 2;
        if (item->onHover != NULL) {
            item->onHover(item);
        }
    }
    return 1;
}
void func_ugui_0221C(GuiItem* item, s16 kind, void (*callback)(GuiItem*)) {
    switch (kind) {
        case 2:
            item->onHover = callback;
            break;
        case 3:
            item->onPress1 = callback;
            break;
        case 4:
            item->onPress2 = callback;
            break;
    }
}
void func_ugui_02268(GuiItem* item, GuiField* field) {
    item->field = field;
    func_ugui_03298(field, D_ugui_B00300->width() / 2 - 90, D_ugui_B00300->width() / 2 + 90, 22, 48);
}
void func_ugui_02308(GuiItem* item, GuiSlider* slider) {
    item->slider = slider;
    func_ugui_06024(slider, D_ugui_B00300->width() / 2 - 90, D_ugui_B00300->width() / 2 + 90, 22, 82);
}
void func_ugui_023A8(GuiItem* item, GuiConn* conn) {
    item->conn = conn;
    if (item->x1 < D_ugui_B00300->width() / 2) {
        func_ugui_03F08(conn, item->x1 + 10, item->x1 + 170, D_ugui_B00300->height() / 2 - 80,
                        D_ugui_B00300->height() / 2 + 80);
    } else if (item->x0 > D_ugui_B00300->width() / 2) {
        func_ugui_03F08(conn, item->x0 - 170, item->x0 - 10, D_ugui_B00300->height() / 2 - 80,
                        D_ugui_B00300->height() / 2 + 80);
    } else {
        func_ugui_03F08(conn, D_ugui_B00300->width() / 2 - 80, D_ugui_B00300->width() / 2 + 80,
                        D_ugui_B00300->height() / 2 - 80, D_ugui_B00300->height() / 2 + 80);
    }
}
void func_ugui_02638(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 8; i++) {
        D_ugui_B01B78[i].inUse = 0;
        for (j = 0; j < 12; j++) {
            D_ugui_B01B78[i].menus[j] = NULL;
        }
        D_ugui_B01B78[i].count = 0;
        D_ugui_B01B78[i].unk5A = -1;
    }
}

s16 func_ugui_02698(void) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (D_ugui_B01B78[i].inUse == 0) {
            break;
        }
    }
    if (i == 8) {
        return -1;
    }
    D_ugui_B01B78[i].inUse = 1;
    return i;
}

GuiBar* func_ugui_026E8(s16 id) {
    return &D_ugui_B01B78[id];
}

void func_ugui_02718(GuiBar* bar, char* name) {
    char buf[30];
    s32 i;

    for (i = 0; i < 30; i++) {
        if (name[i] >= 'a') {
            buf[i] = name[i] - 0x20;
        } else {
            buf[i] = name[i];
        }
    }
    _uvMediaCopy(bar->name, buf, 30);
}

void func_ugui_0277C(GuiBar* bar, s16 inUse) {
    bar->inUse = inUse;
}

void func_ugui_02788(GuiBar* bar, s16 x0, s16 x1, s16 y0, s16 y1) {
    bar->x0 = x0;
    bar->x1 = x1;
    bar->y0 = y0;
    bar->y1 = y1;
}

void func_ugui_027AC(GuiBar* bar, GuiMenu* menu) {
    s32 i;
    s16 x;
    s16 y0;
    s16 y1;

    for (i = 0; i < 12; i++) {
        if (bar->menus[i] == NULL) {
            break;
        }
    }
    if (i != 12) {
        bar->menus[i] = menu;
        bar->count++;
        y0 = bar->y0;
        y1 = bar->y1;
        x = bar->x0 + i * 0x44 + 6;
        func_ugui_02C40(menu, x, x + 0x41, y0, y1);
    }
}
void func_ugui_02850(GuiBar* bar) {
    s32 i;

    func_ugui_00990(bar->x0, bar->x1, bar->y0, bar->y1, 3, 44, 148, 255, 255);
    if (bar->inUse != 2) {
        func_ugui_00F44(bar->x0, bar->x1, bar->y0, bar->y1, bar->name, 255, 255, 255, 255);
    } else {
        for (i = 0; i < bar->count; i++) {
            func_ugui_02D1C(bar->menus[i]);
        }
    }
}
s32 func_ugui_0293C(GuiBar* bar, u8 button, s16 x, s16 y, s32 arg4, f32 arg5, f32 arg6) {
    s32 i;
    s32 sel;

    if (bar->inUse == 2) {
        sel = -1;
        for (i = 0; i < bar->count; i++) {
            if (func_ugui_02E48(bar->menus[i], button, x, y, arg4, arg5, arg6) != 0) {
                sel = i;
            }
        }
        if (i == bar->count) {
            bar->unk5A = sel;
        }
    } else {
        bar->unk5A = -1;
    }
    if (bar->unk5A >= 0) {
        return 1;
    }
    if (x < bar->x0) {
        bar->inUse = 1;
        return 0;
    }
    if (x > bar->x1) {
        bar->inUse = 1;
        return 0;
    }
    if (y < bar->y0) {
        bar->inUse = 1;
        return 0;
    }
    if (y > bar->y1) {
        bar->inUse = 1;
        return 0;
    }
    bar->inUse = 2;
    return 1;
}
void func_ugui_02B00(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 50; i++) {
        D_ugui_B01E58[i].inUse = 0;
        for (j = 0; j < 80; j++) {
            D_ugui_B01E58[i].items[j] = NULL;
        }
        D_ugui_B01E58[i].count = 0;
        D_ugui_B01E58[i].unk16A = -1;
    }
}

s16 func_ugui_02B60(void) {
    s32 i;

    for (i = 0; i < 50; i++) {
        if (D_ugui_B01E58[i].inUse == 0) {
            break;
        }
    }
    D_ugui_B01E58[i].inUse = 1;
    return i;
}

GuiMenu* func_ugui_02BA0(s16 id) {
    return &D_ugui_B01E58[id];
}

void func_ugui_02BD0(GuiMenu* menu, char* name) {
    char buf[30];
    s32 i;

    for (i = 0; i < 30; i++) {
        if (name[i] >= 'a') {
            buf[i] = name[i] - 0x20;
        } else {
            buf[i] = name[i];
        }
    }
    _uvMediaCopy(menu->name, buf, 30);
}

void func_ugui_02C34(GuiMenu* menu, s16 inUse) {
    menu->inUse = inUse;
}

void func_ugui_02C40(GuiMenu* menu, s16 x0, s16 x1, s16 y0, s16 y1) {
    menu->x0 = x0;
    menu->x1 = x1;
    menu->y0 = y0;
    menu->y1 = y1;
    menu->width = menu->x1 - menu->x0;
}

void func_ugui_02C74(GuiMenu* menu, GuiItem* item) {
    s32 i;
    s16 y;

    for (i = 0; i < 80; i++) {
        if (menu->items[i] == NULL) {
            break;
        }
    }
    if (i != 80) {
        menu->items[i] = item;
        menu->count++;
        y = menu->y0 - i * 12;
        func_ugui_01D80(item, menu->x0, menu->x0 + 0x40, y - 11, y);
    }
}
void func_ugui_02D1C(GuiMenu* menu) {
    s32 i;
    u8 alpha;
    u8 red;

    switch (menu->inUse) {
        case 1:
            alpha = 127;
            break;
        case 2:
            alpha = 255;
            break;
        default:
            return;
    }
    func_ugui_00990(menu->x0, menu->x1, menu->y0, menu->y1, 2, 213, 215, 37, alpha);
    switch (menu->inUse) {
        case 1:
            red = 255;
            break;
        case 2:
            red = 0;
            break;
        default:
            return;
    }
    func_ugui_00F44(menu->x0, menu->x1, menu->y0, menu->y1, menu->name, red, 0, 0, 255);
    if (menu->inUse != 1) {
        for (i = 0; i < menu->count; i++) {
            func_ugui_01DC4(menu->items[i]);
        }
    }
}
s32 func_ugui_02E48(GuiMenu* menu, u8 button, s16 x, s16 y, s32 arg4, f32 arg5, f32 arg6) {
    s32 i;
    s32 sel;

    if (menu->inUse == 2) {
        sel = -1;
        for (i = 0; i < menu->count; i++) {
            if (func_ugui_020A0(menu->items[i], button, x, y, arg4, arg5, arg6) != 0) {
                sel = i;
            }
        }
        if (i == menu->count) {
            menu->unk16A = sel;
        }
    } else {
        menu->unk16A = -1;
    }
    if (menu->unk16A >= 0) {
        return 1;
    }
    if (x < menu->x0) {
        menu->inUse = 1;
        return 0;
    }
    if (x > menu->x1) {
        menu->inUse = 1;
        return 0;
    }
    if (y < menu->y0) {
        menu->inUse = 1;
        return 0;
    }
    if (y > menu->y1) {
        menu->inUse = 1;
        return 0;
    }
    menu->inUse = 2;
    return 1;
}
void func_ugui_0300C(void) {
    s32 i;
    GuiField* field;

    for (i = 0; i < 135; i++) {
        field = &D_ugui_B06638[i];
        field->inUse = 0;
        field->flags = 0x11;
        field->min = 1.0f;
        field->max = -1.0f;
        field->value = 0.0f;
        field->shown = 0.0f;
        field->ptr = NULL;
        field->labels = NULL;
        func_ugui_03298(field, (D_ugui_B00300->width() - 180) / 2, (D_ugui_B00300->width() + 180) / 2,
                        (D_ugui_B00300->height() - 40) / 2, (D_ugui_B00300->height() + 40) / 2);
        field->callback = NULL;
    }
}

s16 func_ugui_031A4(void) {
    s32 i;

    for (i = 0; i < 135; i++) {
        if (D_ugui_B06638[i].inUse == 0) {
            break;
        }
    }
    D_ugui_B06638[i].inUse = 1;
    return i;
}

void func_ugui_031E4(s16 id) {
    D_ugui_B06638[id].inUse = 0;
}

GuiField* func_ugui_0320C(s16 id) {
    return &D_ugui_B06638[id];
}

void func_ugui_03234(GuiField* field, char* name) {
    char buf[30];
    s32 i;

    for (i = 0; i < 30; i++) {
        if (name[i] >= 'a') {
            buf[i] = name[i] - 0x20;
        } else {
            buf[i] = name[i];
        }
    }
    _uvMediaCopy(field->name, buf, 30);
}

void func_ugui_03298(GuiField* field, s16 x0, s16 x1, s16 y0, s16 y1) {
    field->x0 = x0;
    field->x1 = x1;
    field->y0 = y0;
    field->y1 = y1;
}

void func_ugui_032BC(GuiField* field) {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s16 x0;
    s16 x1;
    s16 y0;
    s16 y1;
    f32 t;
    s32 range;
    s16 knobX;
    s16 textW;
    char buf[24];
    f32 v;
    f32 diff;

    if (field->ptr != NULL) {
        if (field->flags & 2) {
            v = *(s32*)field->ptr;
            diff = (field->value > v) ? field->value - v : -(field->value - v);
            if (diff > 1.0f) {
                if (field->value >= 0.0f) {
                    field->value = v;
                } else {
                    field->value = v;
                }
            }
        } else {
            field->value = *(f32*)field->ptr;
        }
        if (field->value >= 0.0f) {
            field->shown = (s32)(field->value + 0.5f);
        } else {
            field->shown = (s32)(field->value - 0.5f);
        }
    }
    switch (field->inUse) {
        case 1:
            r = 0xD5;
            g = 0xD7;
            b = 0x25;
            a = 0xFF;
            break;
        case 2:
            r = 0xFF;
            g = 0xFF;
            b = 0xFF;
            a = 0xFF;
            break;
    }
    func_ugui_00990(field->x0, field->x1, field->y0, field->y1, 2, r, g, b, a);
    x0 = field->x0 + 5;
    x1 = field->x1 - 5;
    y0 = field->y0 + (field->y1 - field->y0) / 5 + 5;
    y1 = field->y1 - 5;
    if (field->inUse == 2) {
        func_ugui_00990(x0, x1, y0, y1, 2, 50, 50, 50, 255);
    }
    if (field->max != field->min) {
        t = (field->value - field->min) / (field->max - field->min);
    } else {
        t = 0.5f;
    }
    if (field->flags & 2) {
        range = (s32)field->max - (s32)field->min;
        if (range > 0) {
            t = (s32)(range * t + 0.5f) / (f32)range;
        } else {
            t = 0.5f;
        }
    }
    if (field->inUse == 2) {
        b = 0xFF;
        g = 0xFF;
        r = 0xFF;
        a = 0xFF;
    } else {
        b = 0;
        g = 0;
        r = 0;
        a = 80;
    }
    knobX = x0 + (s16)((s16)(x1 - x0 - 12) * t) + 3;
    func_ugui_00990(knobX, knobX + 6, y0 + 2, y1 - 2, 2, r, g, b, a);
    if (field->labels != NULL && (field->flags & 2)) {
        func_ugui_03234(field, field->labels[(s32)field->shown]);
    }
    D_ugui_B002FC->width(field->name);
    D_ugui_B002FC->color(0, 0, 0, 255);
    D_ugui_B002FC->printStr(field->x0 + 7, field->y0 + 2, field->name);
    if (field->flags & 0x10) {
        if (field->flags & 1) {
            D_ugui_B00314->sprintf(buf, "%f", field->value);
        }
        if (field->flags & 2) {
            D_ugui_B00314->sprintf(buf, "%d", (s32)field->shown);
        }
        textW = D_ugui_B002FC->width(buf);
        D_ugui_B002FC->color(0, 0, 0, 255);
        D_ugui_B002FC->printStr(field->x1 - textW - 7, field->y0 + 2, buf);
    }
}

void func_ugui_037D8(GuiField* field, void (*callback)()) {
    field->callback = callback;
}

void func_ugui_037E0(GuiField* field, f32 min, f32 max, f32 value, void* ptr) {
    field->min = min;
    field->ptr = ptr;
    field->max = max;
    if (ptr != NULL) {
        if (field->flags & 2) {
            field->value = *(s32*)field->ptr;
        } else {
            field->value = *(f32*)field->ptr;
        }
    } else {
        field->value = value;
    }
    if (field->flags & 2) {
        if (field->value >= 0.0f) {
            field->shown = (s32)(field->value + 0.5f);
        } else {
            field->shown = (s32)(field->value - 0.5f);
        }
    } else {
        field->shown = field->value;
    }
}

void func_ugui_038D8(GuiField* field, s16 flags) {
    field->flags = flags;
}

void func_ugui_038E4(GuiField* field, u8 contIdx, f32 stick) {
    f32 range;
    f32 dt;
    f32 delta;

    if (field->inUse == 2) {
        if (field->ptr != NULL && !(field->flags & 2)) {
            field->value = *(f32*)field->ptr;
        }
        range = (field->max - field->min) * .5f;
        dt = D_ugui_B00300->frameTime();
        if (stick > 0.0f) {
            stick *= stick;
        } else {
            stick *= -stick;
        }
        if (field->flags == 0x11) {
            field->value += .5f * stick * range * dt;
            if (field->value < field->min) {
                field->value = field->min;
            } else if (field->value > field->max) {
                field->value = field->max;
            }
            field->shown = field->value;
        } else {
            delta = 20.0f / (field->max - field->min);
            if (delta < 1.0f) {
                delta = 1.0f;
            } else if (delta > 100.0f) {
                delta = 100.0f;
            }
            delta = delta * 0.50f * stick * range * dt;
            if (D_ugui_B00310->buttonPress(contIdx, 0x200) != 0) {
                delta = -1.0f;
            }
            if (D_ugui_B00310->buttonPress(contIdx, 0x100) != 0) {
                delta = 1.0f;
            }
            field->value += delta;
            if (field->value < field->min) {
                field->value = field->min;
            } else if (field->value > field->max) {
                field->value = field->max;
            }
            if (field->value >= 0.0f) {
                field->shown = (s32)(field->value + 0.5f);
            } else {
                field->shown = (s32)(field->value - 0.5f);
            }
        }
        if (field->ptr != NULL) {
            if (field->flags & 2) {
                if (field->value >= 0.0f) {
                    *(s32*)field->ptr = field->value + 0.5f;
                } else {
                    *(s32*)field->ptr = field->value - 0.5f;
                }
            } else {
                *(f32*)field->ptr = field->value;
            }
        }
        if (field->callback != NULL) {
            field->callback(field);
        }
    }
}
void func_ugui_03C50(GuiField* field, s16 state) {
    if (state != field->inUse) {
        if (field->callback != NULL) {
            field->callback(field, state);
        }
    }
    field->inUse = state;
}

void func_ugui_03CA4(GuiField* field, char** labels) {
    field->labels = labels;
}

void func_ugui_03CAC(void) {
    s32 i;

    for (i = 0; i < 20; i++) {
        D_ugui_B08C30[i].inUse = 0;
        D_ugui_B08C30[i].value = 0.0f;
        D_ugui_B08C30[i].min = -1.0f;
        D_ugui_B08C30[i].max = 1.0f;
        D_ugui_B08C30[i].ptr = NULL;
        D_ugui_B08C30[i].value2 = 0.0f;
        D_ugui_B08C30[i].min2 = -1.0f;
        D_ugui_B08C30[i].max2 = 1.0f;
        D_ugui_B08C30[i].sel = -1;
        D_ugui_B08C30[i].unk62 = 1;
        func_ugui_03F08(&D_ugui_B08C30[i], D_ugui_B00300->width() / 2 - 80, D_ugui_B00300->width() / 2 + 80,
                        D_ugui_B00300->height() / 2 - 80, D_ugui_B00300->height() / 2 + 80);
        D_ugui_B08C30[i].callback = NULL;
        func_ugui_03F2C(&D_ugui_B08C30[i], "INPUT", "OUTPUT");
    }
}

s16 func_ugui_03E78(void) {
    s32 i;

    for (i = 0; i < 20; i++) {
        if (D_ugui_B08C30[i].inUse == 0) {
            break;
        }
    }
    D_ugui_B08C30[i].inUse = 1;
    return i;
}

void func_ugui_03EB8(s16 id) {
    D_ugui_B08C30[id].inUse = 0;
}

GuiConn* func_ugui_03EE0(s16 id) {
    return &D_ugui_B08C30[id];
}

void func_ugui_03F08(GuiConn* conn, s16 x0, s16 x1, s16 y0, s16 y1) {
    conn->x0 = x0;
    conn->x1 = x1;
    conn->y0 = y0;
    conn->y1 = y1;
}

void func_ugui_03F2C(GuiConn* conn, char* name0, char* name1) {
    char buf[30];
    s32 i;

    D_ugui_B00314->sprintf(conn->label, "%s_vs_%s", name0, name1);
    for (i = 0; i < 30; i++) {
        if (name0[i] >= 'a') {
            buf[i] = name0[i] - 0x20;
        } else {
            buf[i] = name0[i];
        }
    }
    _uvMediaCopy(conn->name0, buf, 30);
    for (i = 0; i < 30; i++) {
        if (name1[i] >= 'a') {
            buf[i] = name1[i] - 0x20;
        } else {
            buf[i] = name1[i];
        }
    }
    _uvMediaCopy(conn->name1, buf, 30);
}
void func_ugui_04010(GuiConn* conn, Graph* graph, f32 arg2, f32 arg3, f32 arg4, f32* arg5) {
    conn->graph = graph;
    conn->min = arg2;
    conn->ptr = arg5;
    conn->max = arg3;
    if (arg5 != NULL) {
        conn->value = *arg5;
    } else {
        conn->value = arg4;
    }
}

void func_ugui_0404C(GuiConn* conn, void (*callback)(GuiConn*)) {
    conn->callback = callback;
}

// per-frame input for a connection box: the stick scales the value, Z held picks/inserts/removes
// a point, otherwise the D-pad moves the selected point
void func_ugui_04054(GuiConn* conn, u8 contIdx, f32 stick) {
    GraphPoint* cur;
    GraphPoint* next;
    GraphPoint* prev;
    Graph* g;
    f32 min;
    f32 max;
    f32 step;
    f32 half;
    f32 dt;
    s32 i;

    g = conn->graph;
    if (g == NULL || conn->inUse != 2) {
        conn->sel = -1;
        return;
    }
    if (D_ugui_B00310->buttonPress(contIdx, 0x1000) != 0) {
        D_ugui_B0030C->check(conn->label, g);
        conn->timer = 60;
    }
    half = (conn->max - conn->min) * 0.5f;
    dt = D_ugui_B00300->frameTime();
    if (conn->ptr != NULL) {
        conn->value = *conn->ptr;
    }
    if (stick > 0.0f) {
        stick *= stick;
    } else {
        stick *= -stick;
    }
    if (conn->unk62 != 0) {
        conn->value += 0.5f * stick * half * dt;
        if (conn->value < conn->min) {
            conn->value = conn->min;
        } else if (conn->value > conn->max) {
            conn->value = conn->max;
        }
        // a statement that compiles to nothing (probably a debug print) gives the clamp its own
        // join block, where the reload of conn->ptr goes
        if (conn->ptr != NULL) {
        }
    }
    if (conn->ptr != NULL) {
        *conn->ptr = conn->value;
    }
    if (D_ugui_B00310->buttonCheck(contIdx, 0x2000) != 0) {
        if (D_ugui_B00310->buttonPress(contIdx, 2) != 0) {
            conn->sel--;
            if (conn->sel < 0) {
                conn->sel = g->count - 1;
            }
        }
        if (D_ugui_B00310->buttonPress(contIdx, 1) != 0) {
            conn->sel++;
            if (conn->sel >= g->count) {
                conn->sel = 0;
            }
        }
        if (D_ugui_B00310->buttonPress(contIdx, 8) != 0) {
            conn->sel = D_ugui_B0030C->insert(g, conn->sel);
        }
        if (D_ugui_B00310->buttonPress(contIdx, 4) != 0) {
            conn->sel = D_ugui_B0030C->remove(g, conn->sel);
        }
        if (conn->sel == -1) {
            return;
        }
    }
    cur = &g->pts[conn->sel];
    if (conn->sel < g->count - 1) {
        next = &g->pts[conn->sel + 1];
    } else {
        next = NULL;
    }
    if (conn->sel > 1) {
        prev = &g->pts[conn->sel - 1];
    } else {
        prev = NULL;
    }
    min = g->pts[0].x;
    max = g->pts[g->count - 1].x;
    if (D_ugui_B00310->buttonCheck(contIdx, 0x2000) == 0) {
        if (D_ugui_B00310->buttonCheck(contIdx, 2) != 0) {
            cur->x -= (max - min) * 0.0025f;
            if (prev != NULL && cur->x < prev->x) {
                cur->x = prev->x;
            }
        }
        if (D_ugui_B00310->buttonCheck(contIdx, 1) != 0) {
            cur->x += (max - min) * 0.0025f;
            if (next != NULL && next->x < cur->x) {
                cur->x = next->x;
            }
        }
        min = 1000000.0f;
        for (i = 0; i < g->count; i++) {
            if (g->pts[i].y < min) {
                min = g->pts[i].y;
            }
        }
        max = -1000000.0f;
        for (i = 0; i < g->count; i++) {
            if (max < g->pts[i].y) {
                max = g->pts[i].y;
            }
        }
        step = (max - min) * 0.15f * dt;
        if (step < 0.005f) {
            step = 0.005f;
        } else if (step > 10.0f) {
            step = 10.0f;
        }
        if (D_ugui_B00310->buttonCheck(contIdx, 4) != 0) {
            cur->y -= step;
        }
        if (D_ugui_B00310->buttonCheck(contIdx, 8) != 0) {
            cur->y += step;
        }
    }
    if (conn->callback != NULL) {
        conn->callback(conn);
    }
}
void func_ugui_046B4(GuiConn* conn) {
    Graph* g;
    GraphPoint* p;
    GraphPoint* q;
    f32 x0;
    f32 x1;
    f32 dx;
    f32 y0;
    f32 y1;
    f32 ly0;
    f32 ly1;
    f32 xc;
    f32 xmin;
    f32 xmax;
    f32 ymin;
    f32 ymax;
    f32 sx;
    f32 sy;
    u8 c0;
    u8 gr;
    u8 c2;
    u8 a;
    Mtx4F proj;
    Mtx4F view;
    char buf[60];
    s32 i;
    f32 px;
    f32 py;
    f32 qx;
    f32 qy;
    u16 r;
    u16 b;
    f32 ratio;
    static s32 blink = 0;

    g = conn->graph;
    if (g == NULL || g->count == 0) {
        return;
    }
    if (conn->ptr != NULL) {
        conn->value = *conn->ptr;
    }
    D_ugui_B00300->viewport(0, D_ugui_B00300->width() - 1, 0, D_ugui_B00300->height() - 1);
    D_ugui_B002F8->ortho(&proj, 0.f, D_ugui_B00300->width() - 1, 0.f, D_ugui_B00300->height() - 1);
    D_ugui_B002F8->setProjection(&proj);
    D_ugui_B002F8->identity(&view);
    D_ugui_B002F8->setView(&view);
    D_ugui_B00304->begin();
    D_ugui_B00304->setFlags(0x800FFF);
    D_ugui_B00304->clearFlags(0x600000);
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(conn->x0 - 2, conn->y0 - 2, 0, 0, 0, 0, 0, 0, 0x7F);
    D_ugui_B00308->vtx(conn->x1 + 2, conn->y0 - 2, 0, 0, 0, 0, 0, 0, 0x7F);
    D_ugui_B00308->vtx(conn->x1 + 2, conn->y1 + 2, 0, 0, 0, 0, 0, 0, 0x7F);
    D_ugui_B00308->vtx(conn->x0 - 2, conn->y1 + 2, 0, 0, 0, 0, 0, 0, 0x7F);
    D_ugui_B00308->endPoly();
    D_ugui_B00304->end();
    xmin = g->pts[0].x;
    xmax = g->pts[g->count - 1].x;
    ymin = 1000000.0f;
    for (i = 0; i < g->count; i++) {
        if (g->pts[i].y < ymin) {
            ymin = g->pts[i].y;
        }
    }
    ymax = -1000000.0f;
    for (i = 0; i < g->count; i++) {
        if (ymax < g->pts[i].y) {
            ymax = g->pts[i].y;
        }
    }
    if (((ymin > ymax) ? ymin - ymax : -(ymin - ymax)) < 2.0f) {
        ymin -= 0.01f * (xmax - xmin);
        ymax += 0.01f * (xmax - xmin);
    }
    dx = (xmax - xmin) * 0.02f;
    ratio = (ymax - ymin) / (xmax - xmin);
    sx = (f32)(conn->x1 - conn->x0) / (xmax - xmin);
    sy = (f32)(conn->y1 - conn->y0) / (ymax - ymin);
    D_ugui_B00300->viewport(conn->x0, conn->x1, conn->y0, conn->y1);
    D_ugui_B002F8->ortho(&proj, (xmin - 2.0f * dx) * sx, (2.0f * dx + xmax) * sx,
                         (ymin - 2.0f * dx * ratio) * sy, (2.0f * dx * ratio + ymax) * sy);
    D_ugui_B002F8->setProjection(&proj);
    D_ugui_B002F8->identity(&view);
    D_ugui_B002F8->setView(&view);
    D_ugui_B00304->begin();
    D_ugui_B00304->setFlags(0x800FFF);
    D_ugui_B00304->clearFlags(0x600000);
    for (i = 0; i < g->count - 1; i++) {
        x0 = g->pts[i].x * sx;
        x1 = g->pts[i + 1].x * sx;
        y0 = g->pts[i].y * sy;
        y1 = g->pts[i + 1].y * sy;
        if (conn->inUse == 2) {
            if (conn->timer > 0) {
                conn->timer--;
                r = 0xFF;
                gr = 0;
                b = 0;
                a = 0xFF;
            } else {
                a = 0x7F;
                if (i % 2) {
                    r = 0xFF;
                    gr = 0xFF;
                    b = 0xFF;
                } else {
                    r = 0xC8;
                    gr = 0xC8;
                    b = 0xC8;
                }
            }
        } else {
            r = 0xFF;
            gr = 0xFF;
            b = 0;
            a = 0x7F;
        }
        p = &g->pts[i];
        q = &g->pts[i + 1];
        if (y0 < 0.0f && y1 < 0.0f) {
            ly0 = y0;
            ly1 = y1;
            y1 = 0.0f;
            y0 = 0.0f;
        } else {
            ly1 = 0.0f;
            ly0 = 0.0f;
        }
        if (y0 >= 0.0f && y1 >= 0.0f) {
            D_ugui_B00308->beginPoly();
            D_ugui_B00308->vtx(x0, ly0, 0, 0, 0, r, gr, b, a);
            // zero-product use of red: makes red's caller-saved cost
            // exceed a fresh saved register's, as the ROM's register choice requires; folds to 0
            D_ugui_B00308->vtx(x1, ly1, (s32)((u32)r * 0), 0, 0, r, gr, b, a);
            D_ugui_B00308->vtx(x1, y1, 0, 0, 0, r, gr, b, a);
            D_ugui_B00308->vtx(x0, y0, 0, 0, 0, r, gr, b, a);
            D_ugui_B00308->endPoly();
        } else {
            px = p->x * sx;
            py = p->y * sy;
            qx = q->x * sx;
            qy = q->y * sy;
            if (qy < py) {
                D_ugui_B00308->beginPoly();
                D_ugui_B00308->vtx(px, 0, 0, 0, 0, r, gr, b, a);
                xc = qx - qy / (qy - py) * (qx - px);
                D_ugui_B00308->vtx(xc, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(px, py, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->endPoly();
                D_ugui_B00308->beginPoly();
                D_ugui_B00308->vtx(xc, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(qx, qy, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(qx, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->endPoly();
            } else {
                D_ugui_B00308->beginPoly();
                D_ugui_B00308->vtx(px, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(px, py, 0, 0, 0, r, gr, b, a);
                xc = qx - qy / (qy - py) * (qx - px);
                D_ugui_B00308->vtx(xc, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->endPoly();
                D_ugui_B00308->beginPoly();
                D_ugui_B00308->vtx(xc, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(qx, 0, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->vtx(qx, qy, 0, 0, 0, r, gr, b, a);
                D_ugui_B00308->endPoly();
            }
        }
    }
    if (xmin < 0.0f && xmax > 0.0f) {
        D_ugui_B00308->beginPoly();
        D_ugui_B00308->vtx(-1, ymin * sy, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(1, ymin * sy, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(1, ymax * sy, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(-1, ymax * sy, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->endPoly();
    }
    if (ymin < 0.0f && ymax > 0.0f) {
        D_ugui_B00308->beginPoly();
        D_ugui_B00308->vtx(xmin * sx, -1, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(xmax * sx, -1, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(xmax * sx, 1, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->vtx(xmin * sx, 1, 0, 0, 0, 0, 0, 0, 0xFF);
        D_ugui_B00308->endPoly();
    }
    if (conn->sel != -1 && conn->sel < g->count) {
        p = &g->pts[conn->sel];
        dx *= 0.5f;
        blink = !blink;
        x0 = (p->x - dx) * sx;
        x1 = (p->x + dx) * sx;
        xc = dx * ratio;
        dx = 2.0f * dx;
        ly0 = (p->y - xc) * sy;
        y0 = (p->y + xc) * sy;
        if (blink) {
            r = 0xFF;
            gr = 0xFF;
        } else {
            r = 0;
            gr = 0;
        }
        D_ugui_B00308->beginPoly();
        D_ugui_B00308->vtx(x0, ly0, 0, 0, 0, r, gr, 0, 0xFF);
        D_ugui_B00308->vtx(x1, ly0, 0, 0, 0, r, gr, 0, 0xFF);
        D_ugui_B00308->vtx(x1, y0, 0, 0, 0, r, gr, 0, 0xFF);
        D_ugui_B00308->vtx(x0, y0, 0, 0, 0, r, gr, 0, 0xFF);
        D_ugui_B00308->endPoly();
    }
    conn->value2 = D_ugui_B0030C->eval(g, conn->value);
    x0 = (conn->value - dx) * sx;
    x1 = (conn->value + dx) * sx;
    xc = dx * ratio;
    ly0 = (conn->value2 - xc) * sy;
    y0 = (conn->value2 + xc) * sy;
    D_ugui_B00308->beginPoly();
    D_ugui_B00308->vtx(x0, conn->value2 * sy, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF);
    D_ugui_B00308->vtx(conn->value * sx, ly0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF);
    D_ugui_B00308->vtx(x1, conn->value2 * sy, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF);
    D_ugui_B00308->vtx(conn->value * sx, y0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF);
    D_ugui_B00308->endPoly();
    if (conn->inUse != 2) {
        D_ugui_B002FC->color(0xFF, 0xFF, 0, 0xFF);
        D_ugui_B00314->sprintf(buf, "%s * %s", conn->name0, conn->name1);
        D_ugui_B002FC->printStr((conn->x0 + conn->x1 - D_ugui_B002FC->width(buf)) / 2,
                                conn->y1 - D_ugui_B002FC->height() - 2, buf);
    }
    if (conn->inUse == 2) {
        r = 0;
    } else {
        r = 0xFF;
    }
    D_ugui_B002FC->color(r, 0xFF, 0xFF, 0xFF);
    D_ugui_B00314->sprintf(buf, "%f", conn->value);
    D_ugui_B002FC->printStr(conn->x0 + 4, conn->y0 - 2, buf);
    D_ugui_B00314->sprintf(buf, "%f", conn->value2);
    D_ugui_B002FC->printStr(conn->x1 - D_ugui_B002FC->width(buf) - 4, conn->y0 - 2, buf);
    if (conn->inUse == 2 && conn->sel != -1) {
        D_ugui_B002FC->color(0xFF, 0xFF, 0, 0xFF);
        p = &g->pts[conn->sel];
        D_ugui_B00314->sprintf(buf, "%f", p->x);
        D_ugui_B002FC->printStr(conn->x0 + 4, conn->y1 - D_ugui_B002FC->height() * 2, buf);
        D_ugui_B00314->sprintf(buf, "%f", p->y);
        D_ugui_B002FC->printStr(conn->x1 - D_ugui_B002FC->width(buf) - 4, conn->y1 - D_ugui_B002FC->height() * 2,
                                buf);
    }
    D_ugui_B00304->end();
    D_ugui_B00300->viewport(0, D_ugui_B00300->width() - 1, 0, D_ugui_B00300->height() - 1);
    D_ugui_B002F8->ortho(&proj, -0.5f, D_ugui_B00300->width() + 0.5f, -0.5f, D_ugui_B00300->height() + 0.5f);
    D_ugui_B002F8->setProjection(&proj);
}
void func_ugui_05CEC(GuiConn* conn, s16 state) {
    if (state == 2 && conn->inUse != 2) {
        conn->sel = 0;
    }
    conn->inUse = state;
}

void func_ugui_05D1C(GuiConn* conn, ...) {
    va_list ap;
    s16 tag;

    va_start(ap, conn);
    for (;;) {
        tag = va_arg(ap, s32);
        if (tag == 0) {
            break;
        }
        switch (tag) {
            case 1:
                conn->unk62 = va_arg(ap, s32);
                break;
            default:
                return;
        }
    }
}
void func_ugui_05D78(void) {
    s32 i;
    GuiSlider* slider;

    for (i = 0; i < 10; i++) {
        slider = &D_ugui_B00000[i];
        slider->inUse = 0;
        slider->unk20 = 1;
        slider->min = 1.0f;
        slider->max = -1.0f;
        slider->vec[0] = 0.0f;
        slider->vec[1] = 0.0f;
        slider->vec[2] = 0.0f;
        slider->vecPtr = NULL;
        slider->axis = -1;
        func_ugui_06024(slider, (D_ugui_B00300->width() - 180) / 2, (D_ugui_B00300->width() + 180) / 2,
                        (D_ugui_B00300->height() - 80) / 2, (D_ugui_B00300->height() + 80) / 2);
        slider->callback = NULL;
    }
}

s16 func_ugui_05F20(void) {
    s32 i;

    for (i = 0; i < 10; i++) {
        if (D_ugui_B00000[i].inUse == 0) {
            break;
        }
    }
    D_ugui_B00000[i].inUse = 1;
    return i;
}

void func_ugui_05F60(s16 id) {
    D_ugui_B00000[id].inUse = 0;
}

GuiSlider* func_ugui_05F90(s16 id) {
    return &D_ugui_B00000[id];
}

void func_ugui_05FC0(GuiSlider* slider, char* name) {
    char buf[30];
    s32 i;

    for (i = 0; i < 30; i++) {
        if (name[i] >= 'a') {
            buf[i] = name[i] - 0x20;
        } else {
            buf[i] = name[i];
        }
    }
    _uvMediaCopy(slider->name, buf, 30);
}

void func_ugui_06024(GuiSlider* slider, s16 x0, s16 x1, s16 y0, s16 y1) {
    slider->x0 = x0;
    slider->x1 = x1;
    slider->y0 = y0;
    slider->y1 = y1;
}

// The slider: frame, colour swatch, track and one knob per component. The two empty
// do-while statements in the knob section end basic blocks (the original is probably a
// debug macro compiled out to `do {} while (0)`): the first keeps the knob-1 reads of
// ky0, ky1 and h from being forwarded within the block, so `y1 - 2` becomes its own value
// in $v0 and ky1 a register variable like the later knobs; the second gives h's range one
// more block, which lowers its priority below alpha's (alpha $v1, h $t0 as in the ROM).
void func_ugui_06048(GuiSlider* slider) {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s16 x0;
    s16 x1;
    s16 y0;
    s16 y1;
    u8 cr;
    u8 cg;
    u8 cb;
    s16 h;
    s16 ky0;
    s16 ky1;
    s16 w;
    s16 sx0;
    s16 sx1;
    s16 sy0;
    s16 sy1;
    f32 t0;
    f32 t2;
    f32 t1;
    char buf[24];
    f32 v;
    f32 avg;
    s32 active;
    f32 v2;

    active = 2;
    if (slider->vecPtr != NULL) {
        slider->vec[0] = slider->vecPtr[0];
        slider->vec[1] = slider->vecPtr[1];
        slider->vec[2] = slider->vecPtr[2];
    }
    switch (slider->inUse) {
        case 1:
            r = 0xD5; g = 0xD7; b = 0x25;
            a = 0xFF;
            break;
        case 2:
            r = 0xFF; g = 0xFF; b = 0xFF;
            a = 0xFF;
            break;
    }
    func_ugui_00990(slider->x0, slider->x1, slider->y0, slider->y1, 2, r, g, b, a);
    if (slider->unk20 == 1) {
        sx1 = slider->x1 - 5;
        sy0 = slider->y0 + 5;
        sy1 = slider->y1 - 5;
        sx0 = sx1 - sy1 + sy0;
        cr = slider->vec[0] * 255.0f;
        cg = slider->vec[1] * 255.0f;
        cb = slider->vec[2] * 255.0f;
        func_ugui_00990(sx0, sx1, sy0, sy1, 2, cr, cg, cb, 255);
    } else {
        sx0 = slider->x1;
        sx1 = slider->x1;
        sy0 = slider->y0;
        sy1 = slider->y1;
    }
    x0 = slider->x0 + 5;
    y0 = slider->y0 + (slider->y1 - slider->y0) / 5 + 5;
    y1 = slider->y1 - 5;
    x1 = sx0 - 5;
    if (active == slider->inUse) {
        func_ugui_00990(x0, x1, y0, y1, 2, 50, 50, 50, 255);
    }
    if (slider->max != slider->min) {
        t0 = (slider->vec[0] - slider->min) / (slider->max - slider->min);
        t1 = (slider->vec[1] - slider->min) / (slider->max - slider->min);
        t2 = (slider->vec[2] - slider->min) / (slider->max - slider->min);
    } else {
        t0 = t1 = t2 = 0.5f;
    }
    if (active == slider->inUse) {
        a = 255;
        if (slider->axis == 0) {
            r = g = b = 0xFF;
        } else {
            r = g = b = 50;
        }
    } else {
        a = 80;
        b = 0;
        g = 0;
        r = 0;
    }
    h = (y1 - y0 - 8) / 3;
    ky1 = y1 - 2;
    ky0 = ky1 - h;
    w = x0 + (s16)((s16)(x1 - x0 - 12) * t0) + 3;
    do {
    } while (0);
    func_ugui_00990(w, w + 6, ky0, ky1, 2, r, g, b, a);
    ky1 = ky0 - 2;
    ky0 = ky1 - h;
    do {
    } while (0);
    if (active == slider->inUse) {
        a = 255;
        if (slider->axis == 1) {
            r = g = b = 0xFF;
        } else {
            r = g = b = 50;
        }
    } else {
        b = 0;
        g = 0;
        r = 0;
        a = 80;
    }
    w = x0 + (s16)((s16)(x1 - x0 - 12) * t1) + 3;
    func_ugui_00990(w, w + 6, ky0, ky1, 2, r, g, b, a);
    ky1 = ky0 - 2;
    ky0 = ky1 - h;
    if (active == slider->inUse) {
        a = 255;
        if (active == slider->axis) {
            r = g = b = 0xFF;
        } else {
            r = g = b = 50;
        }
    } else {
        b = 0;
        g = 0;
        r = 0;
        a = 80;
    }
    w = x0 + (s16)((s16)(x1 - x0 - 12) * t2) + 3;
    func_ugui_00990(w, w + 6, ky0, ky1, 2, r, g, b, a);
    D_ugui_B002FC->width(slider->name);
    D_ugui_B002FC->color(0, 0, 0, 255);
    D_ugui_B002FC->printStr(slider->x0 + 7, slider->y0 + 2, slider->name);
    if (slider->unk20 == 1 && active == slider->inUse && slider->axis != -1) {
        switch (slider->axis) {
            case 0:
                v = slider->vec[0];
                break;
            case 1:
                v = slider->vec[1];
                break;
            case 2:
                v = slider->vec[2];
                break;
        }
        avg = (slider->vec[2] + (slider->vec[1] + slider->vec[0])) / 3.0f;
        if (avg > 0.5f) {
            b = 0;
            g = 0;
            r = 0;
        } else {
            b = 0xFF;
            g = 0xFF;
            r = 0xFF;
        }
        D_ugui_B002FC->color(r, g, b, 255);
        D_ugui_B00314->sprintf(buf, "%f", v);
        w = D_ugui_B002FC->width(buf);
        D_ugui_B002FC->printStr((sx1 + sx0 - w) / 2, (sy1 + sy0 + 12) / 2, buf);
        D_ugui_B00314->sprintf(buf, "%d", (s32)(v * 255.0f));
        w = D_ugui_B002FC->width(buf);
        D_ugui_B002FC->printStr((sx1 + sx0 - w) / 2, (sy1 + sy0 - 12) / 2, buf);
        return;
    }
    if (active == slider->unk20 && active == slider->inUse && slider->axis != -1) {
        switch (slider->axis) {
            case 0:
                v2 = slider->vec[0];
                break;
            case 1:
                v2 = slider->vec[1];
                break;
            case 2:
                v2 = slider->vec[2];
                break;
        }
        D_ugui_B00314->sprintf(buf, "%f", v2);
        w = D_ugui_B002FC->width(buf);
        D_ugui_B002FC->printStr(x1 - w - 2, slider->y0 + 2, buf);
    }
}

void func_ugui_06B00(GuiSlider* slider, void (*callback)(GuiSlider*)) {
    slider->callback = callback;
}

void func_ugui_06B08(GuiSlider* slider, f32 min, f32 max, f32* vec, f32* vecPtr) {
    if (slider->unk20 == 1) {
        min = 0.0f; max = 1.0f;
    }
    slider->min = min;
    slider->max = max;
    slider->vecPtr = vecPtr;
    if (vecPtr != NULL) {
        slider->vec[0] = vecPtr[0];
        slider->vec[1] = vecPtr[1];
        slider->vec[2] = vecPtr[2];
    } else {
        slider->vec[0] = vec[0];
        slider->vec[1] = vec[1];
        slider->vec[2] = vec[2];
    }
}

void func_ugui_06B7C(GuiSlider* slider, s16 arg1) {
    slider->unk20 = arg1;
}

void func_ugui_06B88(GuiSlider* slider, u8 contIdx, f32 stick) {
    f32 range;
    f32 dt;

    if (slider->inUse == 2) {
        if (slider->axis == -1) {
            slider->axis = 0;
        }
        if (D_ugui_B00310->buttonPress(contIdx, 0x2000) != 0) {
            slider->axis++;
            if (slider->axis >= 3) {
                slider->axis = 0;
            }
        }
        if (slider->vecPtr != NULL) {
            slider->vec[0] = slider->vecPtr[0];
            slider->vec[1] = slider->vecPtr[1];
            slider->vec[2] = slider->vecPtr[2];
        }
        range = (slider->max - slider->min) * 0.5f;
        dt = D_ugui_B00300->frameTime();
        if (stick > 0.0f) {
            stick *= stick;
        } else {
            stick *= -stick;
        }
        switch (slider->axis) {
            case 0:
                slider->vec[0] += 0.5f * stick * range * dt;
                if (slider->vec[0] < slider->min) {
                    slider->vec[0] = slider->min;
                } else if (slider->vec[0] > slider->max) {
                    slider->vec[0] = slider->max;
                }
                break;
            case 1:
                slider->vec[1] += 0.5f * stick * range * dt;
                if (slider->vec[1] < slider->min) {
                    slider->vec[1] = slider->min;
                } else if (slider->vec[1] > slider->max) {
                    slider->vec[1] = slider->max;
                }
                break;
            case 2:
                slider->vec[2] += 0.5f * stick * range * dt;
                if (slider->vec[2] < slider->min) {
                    slider->vec[2] = slider->min;
                } else if (slider->vec[2] > slider->max) {
                    slider->vec[2] = slider->max;
                }
                break;
        }
        if (slider->vecPtr != NULL) {
            slider->vecPtr[0] = slider->vec[0];
            slider->vecPtr[1] = slider->vec[1];
            slider->vecPtr[2] = slider->vec[2];
        }
        if (slider->callback != NULL) {
            slider->callback(slider);
        }
    }
}
void func_ugui_06E28(GuiSlider* slider, s16 state) {
    slider->inUse = state;
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(GuiInterface*);
} D_ugui_D0000C = { 0x148, 0, func_ugui_00000 };

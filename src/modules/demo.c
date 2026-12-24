// demo.o: attract-mode demo race with the credits roll and the "Press Start" banner (demo)
#include "common.h"
#include "kernel.h"

typedef struct {
    u8 pad0[0x1E8];
    s32 unk1E8;
    s32 unk1EC;
} Camera;

typedef struct {
    u8 pad0[0x408];
    s32 unk408; // colour variant
} Car;

typedef struct {
    u8 pad0[4];
    s32 unk4;
    u8 pad8[0xC];
    s32 unk14;
} AiView;

typedef struct {
    void (*unload)(void);
    void (*update)(void);
    void (*draw)(void);
} DemoInterface;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x000 */ u8 pad0[0x8];
    /* 0x008 */ s32 unk8; // next mode
    /* 0x00C */ u8 padC[0x18 - 0xC];
    /* 0x018 */ s32 unk18; // music
    /* 0x01C */ u8 pad1C[0x28 - 0x1C];
    /* 0x028 */ s32 unk28;
    /* 0x02C */ u8 pad2C[0x44 - 0x2C];
    /* 0x044 */ s32 unk44;
    /* 0x048 */ u8 pad48[0x80 - 0x48];
    /* 0x080 */ f32 unk80; // frame time
    /* 0x084 */ u8 pad84[0x90 - 0x84];
    /* 0x090 */ s32 unk90;
    /* 0x094 */ u8 pad94[0xA4 - 0x94];
    /* 0x0A4 */ s32 unkA4; // game mode
    /* 0x0A8 */ u8 padA8[0x174 - 0xA8];
    /* 0x174 */ s32 unk174; // language
    /* 0x178 */ u8 pad178[0x180 - 0x178];
    /* 0x180 */ s32 unk180;
} GameState;

// interface table of uvaudiomgr_rom.o (AMGR)
typedef struct {
    void *unk00[0x14 / 4];
    void (*unk14)(f32);
} AmgrInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00[0x2C / 4];
    void (*unk2C)(void);
} MidiInterface;

// interface table of uvfont_rom.o (FONT)
typedef struct {
    void *unk00;
    void (*unk04)(s32 font);
    void (*unk08)(f64 sx, f64 sy);
    void (*unk0C)(s32 r, s32 g, s32 b, s32 a);
    void *unk10[(0x18 - 0x10) / 4];
    s32 (*unk18)(char *s);
    s32 (*unk1C)(void);
    void *unk20;
    void (*unk24)(s32 x, s32 y, char *s);
    void (*unk28)(void);
} FontInterface;

// interface table of uvgeom_rom.o (GEOM)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(f32 r, f32 g, f32 b, f32 a);
} GeomInterface;

// interface table of uvgfxstate_rom.o (STAT)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32);
    void (*unk10)(s32);
    void (*unk14)(s32 texture);
    void *unk18[(0x50 - 0x18) / 4];
    void (*unk50)(void);
    void (*unk54)(void);
    void *unk58;
    void (*unk5C)(s32 x0, s32 x1, s32 y0, s32 y1, f32 u0, f32 u1, f32 v0, f32 v1);
} StatInterface;

// interface table of uvdyn_rom.o (udyn)
typedef struct {
    void *unk00[0xC / 4];
    void (*unk0C)(s32, f32);
    void *unk10[(0x120 - 0x10) / 4];
    void (*unk120)(s32);
    void (*unk124)(s32);
    void (*unk128)(s32, s32, f32);
} DynInterface;

// interface table of uvgui_rom.o (ugui)
typedef struct {
    void *unk00[0x8 / 4];
    void (*unk08)(s32, s32);
    void *unk0C[(0x70 - 0xC) / 4];
    s32 (*unk70)(void);
    s32 (*unk74)(s16);
    void (*unk78)(s32, char *);
    void *unk7C[(0x84 - 0x7C) / 4];
    void (*unk84)(s32, s32);
    void *unk88[(0x94 - 0x88) / 4];
    s32 (*unk94)(void);
    s32 (*unk98)(s16);
    void (*unk9C)(s32, char *);
} GuiInterface;

// interface table of gamegui.o (ggui)
typedef struct {
    void *unk00[0x10 / 4];
    void (*unk10)(s32);
    void (*unk14)(void);
    void *unk18;
    void (*unk1C)(void (*)(void));
    void *unk20[(0x28 - 0x20) / 4];
    u8 *unk28;
} GguiInterface;

// interface table of snd.o (sndm)
typedef struct {
    void *unk00[0x34 / 4];
    void (*unk34)(s32);
    void (*unk38)(s32);
    void (*unk3C)(s32 music);
} SndInterface;

// interface table of cam.o (camm)
typedef struct {
    void *unk00;
    Camera *(*unk04)(void);
    void *unk08[(0x20 - 0x8) / 4];
    void (*unk20)(Camera *cam, s32 prop, ...);
} CammInterface;

// interface table of misc.o (misc)
typedef struct {
    void *unk00[0x104 / 4];
    void (*unk104)(s32 panel, char *name, s32 flags, f32 min, f32 max, void *var, s32 *out);
} MiscInterface;

// interface table of scene.o (scen)
typedef struct {
    void *unk00;
    s32 (*unk04)(s32);
    void *unk08[(0x2C - 0x8) / 4];
    u8 *unk2C;
} ScenInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00;
    void (*unk04)(s32 count, Camera **cams);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x20 / 4];
    s32 (*unk20)(s32);
    void *unk24[(0x34 - 0x24) / 4];
    void (*unk34)(s32 window);
} RplyInterface;

// interface table of ai.o (aimd)
typedef struct {
    void *unk00;
    void (*unk04)(s32, f32, f32);
    void *unk08;
    void (*unk0C)(void);
    void *unk10;
    void (*unk14)(s32 window);
    void *unk18[(0x24 - 0x18) / 4];
    void (*unk24)(void);
    void *unk28[(0x48 - 0x28) / 4];
    AiView *(*unk48)(void);
} AiInterface;

// interface table of caranim.o (cara)
typedef struct {
    void *unk00[0x40 / 4];
    s32 (*unk40)(Car **cars);
} CaraInterface;

extern AmgrInterface *D_80025BD8; // uvaudiomgr_rom.o
extern MidiInterface *D_80025BE4; // uvcmidi_rom.o
extern FontInterface *D_80025C00; // uvfont_rom.o
extern GeomInterface *D_80025C34; // uvgeom_rom.o
extern StatInterface *D_80025C44; // uvgfxstate_rom.o
extern DynInterface *D_80025C54;  // uvdyn_rom.o
extern GuiInterface *D_80025C64;  // uvgui_rom.o
extern GguiInterface *D_80025C74; // gamegui.o
extern SndInterface *D_80025C78;  // snd.o
extern CammInterface *D_80025C7C; // cam.o
extern MiscInterface *D_80025C80; // misc.o
extern ScenInterface *D_80025C84; // scene.o
extern ScrnInterface *D_80025C88; // scrn.o
extern RplyInterface *D_80025C90; // replay.o
extern AiInterface *D_80025CAC;   // ai.o
extern GameState D_80025CF0;

// credits: '*' company, '_' role (the next byte indexes the role names of the language), '~' a
// role with no names under it

char *D_demo_D00000[138] = {
    "*Paradigm Entertainment, Inc.",
    "_",
    "Richard Baker",
    "_\001",
    "Francesco Gigliotti",
    "Jim Richmond",
    "Sam Perera",
    "Mike Bienvenu",
    "Angus Henderson",
    "Drew Powers",
    "Mark Beardsley",
    "Rick Weyrauch",
    "_\002",
    "Dave Krueger",
    "_\003",
    "Shawn Wright",
    "_\004",
    "Robert Gaines",
    "Chris Oliver",
    "Ben Groves",
    "Mark Grigsby",
    "Dave C. Wallin",
    "Lewis Walden",
    "Raymond Arriaga",
    "Howard Hanna",
    "_\005",
    "J.D. Smith",
    "_\006",
    "Brenden Tennant",
    "_\007",
    "Jim Galis",
    "_\010",
    "Dave Szymczyk",
    "Wes Hoffman",
    "Mahdad Ansari",
    "Dave Gatchel",
    "~\011",
    "~\012",
    "*Electronic Arts, Inc.",
    "_\013",
    "Scott Blackwood",
    "Scott Jackson",
    "_\014",
    "Scott Blackwood",
    "_\015",
    "Brooke Burgess",
    "_\016",
    "Serena Whitters",
    "_\017",
    "Hanno Lemke",
    "_\020",
    "Sam Nelson",
    "_\021",
    "Scott Jackson",
    "_\022",
    "Sheila Allan",
    "_\023",
    "Shaun Hayes-Holgate",
    "_\024",
    "Tom Loughry",
    "_\025",
    "Phil Western",
    "Scott Blackwood",
    "Brenden Tennant",
    "_\026",
    "David Kaye",
    "Blu Mankuma",
    "_\027",
    "Ron Cote",
    "_\030",
    "Peter Royea",
    "_\031",
    "Brian Wideen",
    "_\032",
    "David Elton",
    "_\033",
    "Xenia Mul",
    "_\034",
    "Rod Higo",
    "_\035",
    "Gordon Thornton",
    "_\036",
    "Jason DeLong",
    "Kyle Seller",
    "_\037",
    "Earl Berkeley",
    "Tim Dale",
    "Mike Gascoigne",
    "Andrew Hendriks",
    "Paul Inouye",
    "Octavio Izaurralde",
    "Thomas Kennedy",
    "Willie Loh",
    "Griffin Mitchell",
    "Avinash Narayan",
    "Ryan Santos",
    "Paul Spears",
    "Jim Steel",
    "Martin Wasiel",
    "Jeff Yu",
    "_ ",
    "Iain Hancock",
    "Simon Davison",
    "_!",
    "_\"",
    "Bianca Normann",
    "_#",
    "Bettina Bachon",
    "Michaela Bartelt",
    "_$",
    "Frank G#erdes",
    "_%",
    "_&",
    "Christine Jean",
    "_'",
    "Lionel Berrodier",
    "_(",
    "Nathalie Fernandez",
    "Sandra Picaper",
    "_)",
    "Fr)d)ric Faye",
    "Sylvain Caburrosso",
    "_*",
    "Samy Benromdhane",
    "_+",
    "Robert MacDonald",
    "Brad Gour",
    "Saki Kaskas",
    "Crispin Hands",
    "Bruce MacKinnon",
    "Dwayne Wudrich",
    "Simon Craghead",
    "Ted Sylka",
    "Mr. Bischoff",
    "Dr. Biermann",
    "Mr. Breust",
    "Mrs. Gour",
    "Adam MacKay-Smith",
};

char *D_demo_D00228[44] = {
    "Lead Engineer",
    "Software Engineers",
    "Lead Artist",
    "Art Director",
    "3D Artists",
    "Sound Designer",
    "Music Support",
    "Producer",
    "Special Thanks",
    "and all the others at PEI",
    "who make this possible.",
    "Game Design",
    "Producer",
    "Assistant Producer",
    "Localization Producer",
    "Senior Producer",
    "Executive Producer",
    "Art Director",
    "Art Consultant",
    "Conceptual Track Art",
    "Technical Consultant",
    "Music Composition",
    "Vocal Talent",
    "Speech Editing",
    "Product Manager",
    "Director, Product Development",
    "Development Director",
    "Production Co-Ordinator",
    "QA Project Co-Ordinator",
    "QA Project Lead",
    "QA Project Assistant Leads",
    "QA Project Testers",
    "Language Testing - Coordinators",
    "German",
    "- Manager",
    "- Translation",
    "- Language Testing",
    "French",
    "- Localisation Manager",
    "- Quality Assurance Manager",
    "- Translation",
    "- Language Testing",
    "- Quality Assurance",
    "Special Thanks",
};

char *D_demo_D002D8[44] = {
    "Entwicklungs-Leitung",
    "Software-Entwickler",
    "K$nstlerische Leitung",
    "Art Director",
    "3D-K$nstler",
    "Sound-Designer",
    "Musik-Unterst$tzung",
    "Produzent",
    "Besonderer Dank An",
    "und alle anderen bei PEI,",
    "die das hier erm#glicht haben.",
    "Spiel-Design",
    "Produzent",
    "Co-Produzent",
    "Lokalisierungs-Produzent",
    "Chef-Produzent",
    "Ausf$hrender Produzent",
    "Art Director",
    "K$nstlerische Beratung",
    "Konzeption Strecken-Design",
    "Technische Beratung",
    "Musik-Komposition",
    "Sprecher",
    "Sprachbearbeitung",
    "Produktmanager",
    "Direktor Produktentwicklung",
    "Entwicklungsdirektor",
    "Regie-Assistenz",
    "QS-Projektkoordination",
    "QS-Projektleitung",
    "Assistenten QS-Projektleitung",
    "QS-Projekttester",
    "Sprachtest - Koordination",
    "Deutsche",
    "- Lokalisierungsleitung",
    "- }bersetzung",
    "- Sprachtests",
    "Franz#sische",
    "- Lokalisierungsleitung",
    "- QS-manager",
    "- }bersetzung",
    "- Sprachtests",
    "- Qualit@tssicherung",
    "Besonderer Dank An",
};

char *D_demo_D00388[44] = {
    "Ing)nieur principal",
    "Ing)nieurs du logiciel",
    "Responsable infographie",
    "Directeur artistique",
    "Infographistes 3D",
    "Conception du son",
    "Assistant musique",
    "Producteur",
    "Nous remercions particuli(rement",
    "Toute l')quipe de PEI qui",
    "ont fait de ce r%ve une r)alit).",
    "Conception du jeu",
    "Producteur",
    "Assistant r)alisateur",
    "Producteur de la localisation",
    "Producteur g)n)ral",
    "Producteur ex)cutif",
    "Directeur artistique",
    "Consultant artistique",
    "Graphismes des circuits",
    "Consultant technique",
    "Composition musique",
    "Voix",
    "Num)risation des voix",
    "Chef de produit",
    "Direction d)veloppement du produit",
    "Directeur du d)veloppement",
    "Assistante de production",
    "Coordination du contr[le qualit)",
    "Responsable du contr[le qualit)",
    "Responsables adjoints CQ",
    "Testeurs contr[le qualit)",
    "Tests de langue - Coordination",
    "Version allemande",
    "- Responsable",
    "- Localisation",
    "- Tests De Langue",
    "Version fran*aise",
    "- Responsable localisation",
    "- Responsable contr[le qualit)",
    "- Localisation version fran*aise",
    "- Tests version fran*aise",
    "- Responsable contr[le qualit)",
    "Nous remercions particuli(rement",
};

char *D_demo_D00438[3] = {
    "Demo - Press Start",
    "Demo - Start Dr$cken",
    "D)mo - Bouton Start",
};

f32 D_demo_D00444 = 30.0f; // lod distance
f32 D_demo_D00448 = 20.0f; // play time
s32 D_demo_D0044C = TRUE;  // start the music
s32 D_demo_D00450 = FALSE; // credits done

static s32 D_demo_B00000[2];
static struct {
    Camera *cam;
    f32 time;
} D_demo_B00008;
static s32 D_demo_B00010;
static CaraInterface *D_demo_B00014;

void func_demo_00000(DemoInterface *iface);
void func_demo_00244(void);
void func_demo_00290(void);
void func_demo_0041C(void);
void func_demo_00538(void);
void func_demo_00910(f32 alpha);
void func_demo_009F8(void);
void func_demo_00BC4(void);

void func_demo_00000(DemoInterface *iface) {
    Camera *cams[4];
    Camera *cam;

    uvFtSetCurrent(iface);
    iface->unload = func_demo_00244;
    iface->update = func_demo_00290;
    iface->draw = func_demo_0041C;
#line 533
    uvFtAcquire('UVFT', 1);
#line 538
    D_demo_B00010 = D_80025CF0.unk28;
    if (D_80025CF0.unk44 == 10) { D_80025CF0.unk28 = 6; } else { D_80025CF0.unk28 = 7; }
    D_80025CF0.unk180 = 3;
    if (D_80025C84->unk2C[0x12]) { D_80025CAC = uvModuleGet('aimd'); }
    D_demo_B00014 = uvModuleGetLoaded('cara');
    if (D_80025CF0.unk90 != 0) { D_80025C54->unk128(D_80025CF0.unk90, 0, 1.0f); }
    // The camera is read back from the struct just stored (the code generator draws a temporary
    // for that load and the assembler forwards the stored register: the ROM's temporaries are one
    // higher from here on). The later argument reads the same word through D_demo_B00000 (the
    // word at its index 2 is D_demo_B00008.cam), so it is not part of the address range held in v1.
    cam = D_80025C7C->unk04();
    D_demo_B00008.cam = cam;
    D_demo_B00008.time = 0.0f;
    cams[0] = D_demo_B00008.cam;
    if (D_80025CF0.unkA4 == 4) { D_80025C88->unk04(6, cams); } else { D_80025C88->unk04(1, cams); }
    D_80025C7C->unk20(*(Camera **)&D_demo_B00000[2], 12, 0, 15, 1, 16, 1, 17, 0, 0);
    if (D_80025CF0.unk90 != 0) { D_80025C54->unk120(D_80025CF0.unk90); }
    if (D_80025CAC != NULL) { D_80025CAC->unk04(0, 0.0f, 0.0f); }
    func_demo_00BC4();
    D_80025C74->unk1C(func_demo_009F8);
    D_80025C74->unk10(0);
}

void func_demo_00244(void) {
    D_80025CF0.unk28 = D_demo_B00010;
    D_80025CF0.unk44 = D_80025C84->unk04(0);
    D_80025CF0.unk180 = 0;
}

void func_demo_00290(void) {
    s32 buttons;
    AiView *v;

    buttons = D_80025C90->unk20(0);
    if (D_80025CF0.unkA4 != 4 &&
        (D_demo_D00448 < D_demo_B00008.time || (buttons & 0x1000) || (buttons & 0x8000))) {
        D_80025CF0.unk8 = 14;
    }
    D_demo_B00008.time += D_80025CF0.unk80;
    if (D_80025CAC != NULL) {
        D_80025CAC->unk0C();
    }
    if (D_80025CF0.unk90 != 0) {
        D_80025C54->unk0C(0, D_80025CF0.unk80);
        D_80025C54->unk124(D_80025CF0.unk90);
    }
    if (D_80025CAC != NULL) {
        D_80025CAC->unk24();
        v = D_80025CAC->unk48();
        D_demo_B00008.cam->unk1E8 = v->unk14;
        D_demo_B00008.cam->unk1EC = 13;
        D_80025C7C->unk20(D_demo_B00008.cam, 19, v->unk4, 0);
    }
    D_80025BD8->unk14(0.0f);
}

void func_demo_0041C(void) {
    static f32 D_demo_D00454 = 0.5f; // banner blink
    char *s;

    if (D_80025CF0.unkA4 == 4) {
        func_demo_00538();
        return;
    }
    D_demo_D00454 -= D_80025CF0.unk80;
    s = D_demo_D00438[D_80025CF0.unk174];
    if (D_demo_D00454 < -0.5f) {
        D_demo_D00454 = 0.5f;
    }
    if (D_demo_D00454 > 0.0f) {
        D_80025C00->unk04(1);
        D_80025C00->unk0C(0xF5, 0xD8, 0x19, 0xFF);
        D_80025C00->unk24(160 - D_80025C00->unk18(s) / 2, 25, s);
    }
}

// The credits roll. The count is a u8 local kept in memory and the loop is an index loop: the
// optimiser turns `D_demo_D00000[i]` into a pointer and the test `i < n` into a test against
// `&D_demo_D00000[n]`, built afresh after the `y < 46` test of each pass; the int conversion of n
// in `i < n` is its own one-block range there and takes $v1 (a pointer loop reads n into a scratch
// register instead).
// `46 + role * 0` is a zero-cost reference to role that ranks it above the font interface address
// (role in $s4, the address in $s5, as in the ROM). The fade is this function's static: it must
// follow the banner's static in .data.
void func_demo_00538(void) {
    static f32 D_demo_D00458 = 0.35f; // fade
    s32 y;
    char *s;
    s32 x;
    s32 i;
    s32 role;
    char **names;
    u8 n;
    f32 t;

    if (D_demo_D0044C) {
        D_80025C78->unk3C(D_80025CF0.unk18);
        D_80025BE4->unk2C();
        D_80025C78->unk34(10);
        D_80025C78->unk38(0);
        D_demo_D0044C = 0;
    }
    if (D_demo_D00450) {
        D_demo_D00458 += D_80025CF0.unk80 * 0.5f;
    }
    if (D_demo_D00458 > 1.0f) {
        D_demo_D00458 = 1.0f;
        D_80025CF0.unk8 = 14;
    }
    func_demo_00910(D_demo_D00458);
    if (D_demo_D00450 == 0) {
        role = 0;
        D_80025C00->unk04(1);
        D_80025C00->unk08(1.0, 1.0);
        switch (D_80025CF0.unk174) {
        default:
            names = D_demo_D00228;
            break;
        case 0:
            names = D_demo_D00228;
            break;
        case 1:
            names = D_demo_D002D8;
            break;
        case 2:
            names = D_demo_D00388;
            break;
        }
        n = 138;
        t = D_demo_B00008.time * 15.0f + 20.0f;
        y = (s32)t + 0.5f;
        for (i = 0; i < n; i++) {
            s = D_demo_D00000[i];
            if (y < 46 + role * 0) {
                break;
            }
            if (s[0] == '_') {
                x = 45;
                s = names[s[1]];
                y -= 10;
                role = 2;
                D_80025C00->unk0C(245, 216, 25, 255);
            } else if (s[0] == '~') {
                x = 60;
                s = names[s[1]];
                if (role != 0) {
                    y -= 3;
                }
                role = 0;
                D_80025C00->unk0C(255, 255, 255, 255);
            } else if (s[0] == '*') {
                s++;
                x = 35;
                y -= 30;
                role = 1;
                D_80025C00->unk0C(0, 228, 255, 255);
            } else {
                x = 60;
                if (role != 0) {
                    y -= 3;
                }
                role = 0;
                D_80025C00->unk0C(255, 255, 255, 255);
            }
            y = y - D_80025C00->unk1C() - 4;
            if (y < 193) {
                D_80025C00->unk24(x, y, s);
            } else if (i == 137) {
                D_demo_D00450 = 1;
            }
        }
        D_80025C00->unk28();
    }
}

void func_demo_00910(f32 alpha) {
    D_80025C44->unk50();
    D_80025C44->unk0C(0x4820FFF);
    D_80025C44->unk10(0x9B7C0000);
    D_80025C34->unk0C(0.0f, 0.0f, 0.0f, alpha);
    D_80025C44->unk14(0xFFF);
    D_80025C44->unk5C(22, 297, 16, 223, 0.0f, 2.0f, 0.0f, 2.0f);
    D_80025C44->unk54();
}

void func_demo_009F8(void) {
    s32 parent;
    s32 window;
    s32 panel;

    parent = (s32)(D_80025C74->unk28 + 0x10);
    D_80025C74->unk14();
    window = D_80025C64->unk74(D_80025C64->unk70());
    D_80025C64->unk78(window, "demo");
    D_80025C64->unk08(parent, window);
    panel = D_80025C64->unk98(D_80025C64->unk94());
    D_80025C64->unk9C(panel, "demo");
    D_80025C64->unk84(window, panel);
    D_80025C80->unk104(panel, "playtime", 0x11, 0.0f, 500.0f, &D_demo_D00448, NULL);
    D_80025C80->unk104(panel, "loddist", 0x11, 0.0f, 500.0f, &D_demo_D00444, NULL);
    D_80025C90->unk34(window);
    if (D_80025CAC != NULL) {
        D_80025CAC->unk14(window);
    }
}

void func_demo_00BC4(void) {
    Car *cars[8];
    s32 n;
    s32 i;
    s32 k;

    n = D_demo_B00014->unk40(cars);
    k = 1;
    for (i = 0; i < n; i++) {
        cars[i]->unk408 = k;
        k++;
        if (k >= 4) {
            k = 1;
        }
    }
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(DemoInterface *);
} D_demo_D0045C = { 0xC, 0, func_demo_00000 };

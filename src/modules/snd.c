// snd.o: the game's sound manager (sndm): the sound table, voice slots over the engine emitters
// (EMIT), music (MIDI) and the per-player listeners (AEAR)
#include "common.h"
#include "kernel.h"

typedef struct {
    f32 x, y, z;
} Vec3F;

typedef union {
    f32 m[4][4];
} Mtx4F;

// one entry of the sound table
typedef struct {
    /* 0x00 */ char *name;
    /* 0x04 */ s32 length;
    /* 0x08 */ f32 rate;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ u8 unk18;
} SoundInfo; // size = 0x1C

// a voice slot (slot 0 is never used)
typedef struct {
    /* 0x00 */ f32 stamp; // < 0 when free
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 pitch;
    /* 0x0C */ f32 pan;
    /* 0x10 */ f32 volume;
    /* 0x14 */ u8 pad14[8];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 priority;
    /* 0x24 */ s16 sound;
    /* 0x26 */ u8 unk26;
    /* 0x27 */ u8 unk27;
} SoundSlot; // size = 0x28

// a caller's handle on a voice slot
typedef struct {
    /* 0x00 */ f32 stamp;
    /* 0x04 */ u8 slot;
} SoundHandle;

// the kernel's game state (src/kernel/app.c), fields used here
typedef struct {
    /* 0x00 */ u8 pad0[0x18];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ u8 pad24[0x86 - 0x24];
    /* 0x86 */ s16 unk86;
    /* 0x88 */ u8 pad88[0x9C - 0x88];
    /* 0x9C */ s16 unk9C;
    /* 0x9E */ u8 pad9E[0x6E9C - 0x9E];
    /* 0x6E9C */ s32 unk6E9C;
} GameState;

// interface table of this module
typedef struct {
    void *unk[0xFC / 4];
} SndInterface;

// interface table of uvaudiomgr_rom.o (AMGR)
typedef struct {
    void *unk00[0x1C / 4];
    void (*unk1C)(f32);
    void *unk20;
    void (*unk24)(s32);
    void *unk28[(0x38 - 0x28) / 4];
    void (*unk38)(s32 section, s32 field, s32 value);
} AmgrInterface;

// interface table of uvchannel_rom.o (CHAN)
typedef struct {
    void *unk00;
    void (*unk04)(s32 chanId, ...);
} ChanInterface;

// interface table of uvcmidi_rom.o (MIDI)
typedef struct {
    void *unk00;
    void (*unk04)(s32);
    void (*unk08)(s32);
    void (*unk0C)(void);
    void *unk10[(0x28 - 0x10) / 4];
    void (*unk28)(f32 vol);
    void (*unk2C)(void);
} MidiInterface;

// interface table of uvear_rom.o (AEAR)
typedef struct {
    void *unk00[0x14 / 4];
    void (*setMatrix)(u16 id, Mtx4F *m);
    void *unk18[2];
    void (*update)(u16 id);
} AearInterface;

// interface table of uvemitter_rom.o (EMIT)
typedef struct {
    void (*unk00)(void);
    u8 (*alloc)(void);
    void (*free)(u8 id);
    void (*setSound)(u8 id, u8 sound);
    u8 (*getSound)(u8 id);
    void (*setPos)(u8 id, Vec3F *pos);
    void (*setMatrix)(u8 id, Mtx4F *m);
    void (*unk1C)(u8, Vec3F *);
    void (*unk20)(u8, Mtx4F *);
    void (*unk24)(u8, Vec3F);
    void (*unk28)(u8, Vec3F *);
    void (*unk2C)(u8, Vec3F, Vec3F);
    void (*setVol)(u8 id, f32 vol);
    f32 (*getVol)(u8 id);
    void (*setPan)(u8 id, f32 pan);
    f32 (*getPan)(u8 id);
    void (*setPitch)(u8 id, f32 pitch);
    f32 (*getPitch)(u8 id);
    void (*setMix)(u8 id, f32 mix);
    void (*setPriority)(u8 id, s32 priority);
    void (*unk50)(u8 id, ...);
    void (*play)(u8 id);
    void (*unk58)(u8 id, s32);
    void (*stop)(u8 id);
    void (*unk60)(u8);
    void (*unk64)(s32 count);
    void (*unk68)(void);
    void (*unk6C)(s32 bank);
    s32 (*active)(u8 id);
    s32 (*unk74)(u8 id);
    s32 (*unk78)(s32 *sounds, s32 *volumes);
    s16 (*unk7C)(void);
    void (*unk80)(void);
    void (*unk84)(void);
    void (*unk88)(u8 *);
    void (*setGroup)(u8 sound, u8 group);
    u8 (*unk90)(u8);
    void (*setGroupVol)(u8 group, f32 vol);
} EmitInterface;

// interface table of uvfmtx_rom.o (FMTX)
typedef struct {
    void *unk00[0x1C / 4];
    void (*identity)(Mtx4F *m);
} FmtxInterface;

// interface table of scrn.o (scrn)
typedef struct {
    void *unk00[0x14 / 4];
    s32 (*getCams)(s32 *out);
} ScrnInterface;

// interface table of replay.o (rply)
typedef struct {
    void *unk00[0x28 / 4];
    s32 (*unk28)(s32 player, s32 mask);
    f32 (*unk2C)(s32 player, s32 axis);
} RplyInterface;

extern AmgrInterface *D_80025BD8; // uvaudiomgr_rom.o
extern ChanInterface *D_80025BDC; // uvchannel_rom.o
extern MidiInterface *D_80025BE4; // uvcmidi_rom.o
extern AearInterface *D_80025BF0; // uvear_rom.o
extern EmitInterface *D_80025BF4; // uvemitter_rom.o
extern FmtxInterface *D_80025BFC; // uvfmtx_rom.o
extern SndInterface *D_80025C78;  // snd.o
extern ScrnInterface *D_80025C88; // scrn.o
extern RplyInterface *D_80025C90; // replay.o
extern GameState D_80025CF0;


void func_sndm_004F8(void);
void func_sndm_005C8(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 pitch, f32 pan, Mtx4F *m);
s16 func_sndm_00750(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 pitch);
u8 func_sndm_00854(s16 sound, s32 arg1, f32 vol, s32 arg3);
void func_sndm_0094C(s16 sound, s32 priority);
s16 func_sndm_00A64(s16 sound);
s16 func_sndm_00B0C(s16 slot);
void func_sndm_00B54(s16 slot, f32 pitch, f32 vol, f32 pan, Mtx4F *m);
s32 func_sndm_00CD8(s32 axis);
s32 func_sndm_00DDC(s32 mask);
void func_sndm_00E90(s32 player);
void func_sndm_00EA0(s32 player);
void func_sndm_00EB4(s32 count);
void func_sndm_00EC0(void);
void func_sndm_01038(void);
void func_sndm_012F4(s16 song);
void func_sndm_01304();
void func_sndm_013DC(s32 level);
void func_sndm_01434(s32 level);
void func_sndm_01474(s32 level);
f32 func_sndm_014B4(void);
f32 func_sndm_014C4(void);
void func_sndm_014D4(s32 arg0);
void func_sndm_014E0(s16 slot);
void func_sndm_01564(u8 slot);
void func_sndm_01650(void);
u8 func_sndm_01694(SoundHandle *h, s32 sound, s32 priority, s32 arg3);
s16 func_sndm_01800(SoundHandle *h, s16 sound, s32 arg2, f32 vol);
u8 func_sndm_01914(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 arg4, f32 arg5, Vec3F *pos);
s32 func_sndm_01A28(SoundHandle *h);
u8 func_sndm_01AA8(SoundHandle *h, s32 sound, s32 priority, s32 arg3);
void func_sndm_01CDC(SoundHandle *h);
void func_sndm_01D14(SoundHandle *h);
void func_sndm_01D54(SoundHandle *h, u8 value);
void func_sndm_01DA0(SoundHandle *h, Vec3F *pos);
void func_sndm_01E08(SoundHandle *h, Mtx4F *m);
void func_sndm_01E70(SoundHandle *h, f32 vol);
void func_sndm_01EB8(SoundHandle *h, f32 pitch);
void func_sndm_01F48(SoundHandle *h, f32 pan);
void func_sndm_01FD8(SoundHandle *h, u8 sound);
s16 func_sndm_02020(SoundHandle *h);
f32 func_sndm_02084(SoundHandle *h);
f32 func_sndm_020D0(SoundHandle *h);
f32 func_sndm_0211C(SoundHandle *h);
void func_sndm_0216C(SoundHandle *h, f32 scale);
void func_sndm_0221C(SoundHandle *h, f32 scale);
void func_sndm_022D0(SoundHandle *h, f32 priority);
void func_sndm_0231C(SoundHandle *h, f32 value);
f32 func_sndm_02368(s32 sound);
s32 func_sndm_02388(s32 sound);
s32 func_sndm_023A8(s32 sound);
u8 func_sndm_023D4(s32 sound);
char *func_sndm_023F4(s32 sound);
void func_sndm_02424(void);
void func_sndm_02504(SoundHandle *h);
void func_sndm_0252C(s32 mode);
u8 func_sndm_025EC(s32 sound);
void func_sndm_025FC(s32 sound);
void func_sndm_0260C(void);
void func_sndm_0264C(s32 sound);
void func_sndm_02660(s32 sound);
s32 func_sndm_027E8(SoundHandle *h);
void func_sndm_0284C(s32 sound);
void func_sndm_02B40(s32 sound, f32 vol);
void func_sndm_02DC0();
void func_sndm_02E1C(void);

SoundInfo D_sndm_D00000[250] = {
    { "BIGWTRFALL8         ", 20097, 11025.0f, 1.822857f, 60, 0, 1 },
    { "WATER5              ", 14272, 11025.0f, 1.294512f, 60, 0, 1 },
    { "SKID11              ", 36666, 2.205e+04f, 1.662857f, 60, 0, 1 },
    { "CHEROKEECRUZ1L1     ", 36582, 4.41e+04f, 0.829524f, 60, 0, 1 },
    { "CAMAROLOAD_PS22MB_L1", 27299, 4.41e+04f, 0.619025f, 60, 0, 1 },
    { "CAMARO_CRUZ_L1      ", 40286, 4.41e+04f, 0.913515f, 60, 0, 1 },
    { "BUMP15              ", 16937, 2.205e+04f, 0.768118f, 60, 0, 0 },
    { "GRAVELSKID          ", 14145, 11025.0f, 1.282993f, 60, 0, 1 },
    { "WETROADNOISE2       ", 13344, 11025.0f, 1.21034f, 60, 0, 1 },
    { "BUMP12              ", 18114, 2.205e+04f, 0.821497f, 60, 0, 0 },
    { "SPLASH              ", 22916, 11025.0f, 2.078549f, 60, 0, 0 },
    { "S_DRIVE             ", 9351, 2.205e+04f, 0.424082f, 60, 0, 0 },
    { "S_HORN              ", 2527, 2.205e+04f, 0.114603f, 60, 0, 0 },
    { "S_KLUNK             ", 6010, 4.41e+04f, 0.136281f, 60, 0, 0 },
    { "S_UP                ", 17376, 2.205e+04f, 0.788027f, 60, 0, 0 },
    { "PHONEGAG            ", 33283, 11025.0f, 3.018866f, 60, 0, 1 },
    { "ICECRYSTALBREAK     ", 31296, 2.205e+04f, 1.41932f, 60, 0, 0 },
    { "WOODSLAT            ", 2136, 11025.0f, 0.193741f, 60, 0, 0 },
    { "AH1                 ", 34304, 11025.0f, 3.111474f, 60, 0, 1 },
    { "CHINOOK             ", 25856, 11025.0f, 2.345215f, 60, 0, 1 },
    { "UFO1                ", 37947, 11025.0f, 3.441905f, 60, 0, 1 },
    { "UFO2                ", 73217, 2.205e+04f, 3.320499f, 60, 0, 1 },
    { "CROWDSKIJUMP        ", 49663, 11025.0f, 4.50458f, 60, 0, 0 },
    { "MOBSKIJUMP          ", 27945, 11025.0f, 2.534694f, 60, 0, 0 },
    { "GONDOLAS            ", 62463, 2.205e+04f, 2.832789f, 60, 0, 1 },
    { "FRZH2OFALL          ", 44096, 2.205e+04f, 1.999819f, 60, 0, 0 },
    { "STALACTITES         ", 43923, 2.205e+04f, 1.991973f, 60, 0, 0 },
    { "RUSHINGH2O          ", 21248, 11025.0f, 1.927256f, 60, 0, 1 },
    { "NULL                ", 3536, 2.205e+04f, 0.160363f, 60, 0, 0 },
    { "ICECRACK1           ", 32752, 11025.0f, 2.970703f, 60, 0, 0 },
    { "STAINEDGLASS        ", 46272, 2.205e+04f, 2.098503f, 60, 0, 0 },
    { "DIRTROAD            ", 56831, 2.205e+04f, 2.57737f, 60, 0, 1 },
    { "GRAVELROAD          ", 50694, 2.205e+04f, 2.299048f, 60, 0, 1 },
    { "METALSCRAPE         ", 15423, 2.205e+04f, 0.699456f, 60, 0, 0 },
    { "PAVEDROAD           ", 12795, 11025.0f, 1.160544f, 60, 0, 1 },
    { "SNOWROAD            ", 67582, 2.205e+04f, 3.064943f, 60, 0, 1 },
    { "CRANEENGINE         ", 15854, 11025.0f, 1.438005f, 60, 0, 1 },
    { "CRANEWINCH          ", 55847, 11025.0f, 5.065488f, 60, 0, 0 },
    { "TREE                ", 30528, 2.205e+04f, 1.38449f, 60, 0, 0 },
    { "MINEENTER           ", 40792, 2.205e+04f, 1.849977f, 60, 0, 0 },
    { "TOLLBOOTH           ", 28228, 2.205e+04f, 1.280181f, 60, 0, 0 },
    { "PHONEBOOTH          ", 20800, 2.205e+04f, 0.943311f, 60, 0, 0 },
    { "SAWHORSE            ", 29121, 2.205e+04f, 1.32068f, 60, 0, 0 },
    { "CARLDGSUSP          ", 22400, 2.205e+04f, 1.015873f, 60, 0, 0 },
    { "BARRELEXPLODE       ", 26624, 2.205e+04f, 1.207438f, 60, 0, 0 },
    { "SIGNHIT             ", 8432, 2.205e+04f, 0.382404f, 60, 0, 0 },
    { "ELEVATORDN          ", 62847, 11025.0f, 5.700408f, 60, 0, 0 },
    { "ELEVATORUP          ", 33023, 11025.0f, 2.995283f, 60, 0, 0 },
    { "H2OFALLECHO         ", 10049, 11025.0f, 0.911474f, 60, 0, 1 },
    { "FIRE                ", 23610, 11025.0f, 2.141497f, 60, 0, 1 },
    { "WOODCREAK           ", 26175, 11025.0f, 2.37415f, 60, 0, 0 },
    { "PILLARSTOPPLE       ", 87360, 2.205e+04f, 3.961905f, 60, 0, 0 },
    { "POTTERYSMASH        ", 25471, 2.205e+04f, 1.155147f, 60, 0, 0 },
    { "GARAGEDOOR          ", 26880, 2.205e+04f, 1.219048f, 60, 0, 0 },
    { "SNOWMAN5            ", 12479, 2.205e+04f, 0.565941f, 60, 0, 0 },
    { "SNOWSLIDE           ", 21855, 11025.0f, 1.982313f, 60, 0, 0 },
    { "ICECRYSTALSMASH     ", 43403, 2.205e+04f, 1.96839f, 60, 0, 0 },
    { "WICKERBASKET        ", 28032, 2.205e+04f, 1.271293f, 60, 0, 0 },
    { "ELEVATORBELL        ", 22847, 2.205e+04f, 1.036145f, 60, 0, 0 },
    { "SCAFFOLDCREAK       ", 68736, 11025.0f, 6.234558f, 60, 0, 0 },
    { "SCAFFOLDGROAN       ", 40960, 11025.0f, 3.715193f, 60, 0, 0 },
    { "WIDESIGNHIT         ", 10783, 2.205e+04f, 0.489025f, 60, 0, 0 },
    { "CAREXPLODE          ", 41033, 2.205e+04f, 1.860907f, 60, 0, 0 },
    { "CTRAINTRACKS        ", 11263, 11025.0f, 1.021587f, 60, 0, 1 },
    { "MOVIESCREEN         ", 35006, 2.205e+04f, 1.587574f, 60, 0, 0 },
    { "GASPUMPEXPLODE      ", 48633, 2.205e+04f, 2.205578f, 60, 0, 0 },
    { "BOARDEDTEMPLE       ", 33145, 2.205e+04f, 1.503175f, 60, 0, 0 },
    { "WATERFOUNTAIN       ", 16641, 11025.0f, 1.509388f, 60, 0, 1 },
    { "CARPUDDLESPLASH2    ", 5487, 11025.0f, 0.497687f, 60, 0, 0 },
    { "CHAINLINKFENCE      ", 30848, 2.205e+04f, 1.399002f, 60, 0, 0 },
    { "CONCRETESCRAPE      ", 31769, 2.205e+04f, 1.440771f, 60, 0, 1 },
    { "CURBBUMP            ", 9536, 2.205e+04f, 0.432472f, 60, 0, 0 },
    { "SLOTCOINSPULL       ", 25211, 11025.0f, 2.286712f, 60, 0, 0 },
    { "SLOTHANDLEPULL      ", 18151, 11025.0f, 1.646349f, 60, 0, 1 },
    { "SLOTWINNER1         ", 15103, 11025.0f, 1.369887f, 60, 0, 1 },
    { "SLOTWINNER2         ", 8959, 11025.0f, 0.812608f, 60, 0, 1 },
    { "STANDSSKIJUMP       ", 31058, 11025.0f, 2.817052f, 60, 0, 0 },
    { "CRATEEXPLODE        ", 42023, 2.205e+04f, 1.905805f, 60, 0, 0 },
    { "TREXROAR            ", 53124, 2.205e+04f, 2.409252f, 60, 0, 1 },
    { "LAVABUBBLES         ", 42108, 11025.0f, 3.81932f, 60, 0, 1 },
    { "LOWRUMBLE           ", 13656, 11025.0f, 1.238639f, 60, 0, 1 },
    { "JTRAINTRACKS        ", 7763, 11025.0f, 0.704127f, 60, 0, 1 },
    { "CAMERA              ", 6010, 4.41e+04f, 0.136281f, 60, 0, 0 },
    { "SNOW                ", 9833, 11025.0f, 0.891882f, 60, 0, 1 },
    { "ICESKID             ", 20479, 11025.0f, 1.857506f, 60, 0, 0 },
    { "MONKEYS             ", 21246, 11025.0f, 1.927075f, 60, 0, 1 },
    { "ICETIRESPIN         ", 57762, 2.205e+04f, 2.619592f, 60, 0, 1 },
    { "CONSTRUCTBARREL     ", 10197, 2.205e+04f, 0.462449f, 60, 0, 0 },
    { "COBBLESTONEROAD     ", 20576, 11025.0f, 1.866304f, 60, 0, 1 },
    { "MOVIEPROJECTOR      ", 10142, 2.205e+04f, 0.459955f, 60, 0, 1 },
    { "TREXSTEP            ", 66829, 2.205e+04f, 3.030794f, 60, 0, 0 },
    { "CANNONBALLSHOT      ", 43776, 2.205e+04f, 1.985306f, 60, 0, 0 },
    { "BULLFROG            ", 10240, 11025.0f, 0.928798f, 60, 0, 0 },
    { "BUSH                ", 18592, 2.205e+04f, 0.843175f, 60, 0, 0 },
    { "CRICKETS            ", 12195, 11025.0f, 1.106122f, 60, 0, 1 },
    { "JUNGLEAMBIENT1      ", 33447, 11025.0f, 3.033741f, 60, 0, 1 },
    { "ENGINE1CRUZ         ", 26361, 4.41e+04f, 0.597755f, 60, 0, 1 },
    { "ENGINE1LOAD         ", 40647, 4.41e+04f, 0.921701f, 60, 0, 1 },
    { "ENGINE2CRUZ         ", 11172, 2.205e+04f, 0.506667f, 60, 0, 1 },
    { "ENGINE2LOAD         ", 16831, 2.205e+04f, 0.763311f, 60, 0, 1 },
    { "XINGBELL            ", 6575, 2.205e+04f, 0.298186f, 60, 0, 1 },
    { "ROCKSLIDE           ", 35456, 2.205e+04f, 1.607982f, 60, 0, 0 },
    { "CHURCH              ", 11903, 11025.0f, 1.079637f, 60, 0, 1 },
    { "SURF                ", 16799, 11025.0f, 1.523719f, 60, 0, 1 },
    { "ENGINE3CRUZ         ", 34240, 4.41e+04f, 0.776417f, 60, 0, 1 },
    { "ENGINE3LOAD         ", 35776, 4.41e+04f, 0.811247f, 60, 0, 1 },
    { "INVINCIBILITY       ", 41679, 2.205e+04f, 1.890204f, 60, 0, 0 },
    { "PWRUPNITRO          ", 44096, 2.205e+04f, 1.999819f, 60, 0, 0 },
    { "DIRTSKID            ", 41344, 2.205e+04f, 1.875011f, 60, 0, 0 },
    { "V_GO                ", 17347, 11025.0f, 1.573424f, 60, 0, 0 },
    { "V_ONE               ", 11937, 11025.0f, 1.082721f, 60, 0, 0 },
    { "V_THREE             ", 10129, 11025.0f, 0.91873f, 60, 0, 0 },
    { "V_TWO               ", 10913, 11025.0f, 0.989841f, 60, 0, 0 },
    { "V_FINISH            ", 17376, 11025.0f, 1.576054f, 60, 0, 0 },
    { "V_LAPTWO            ", 12760, 11025.0f, 1.15737f, 60, 0, 0 },
    { "V_COVE              ", 28505, 11025.0f, 2.585488f, 60, 0, 0 },
    { "V_WOODS             ", 26038, 11025.0f, 2.361723f, 60, 0, 0 },
    { "V_MAYHEM            ", 27852, 11025.0f, 2.526259f, 60, 0, 0 },
    { "V_SANDS             ", 31299, 11025.0f, 2.838912f, 60, 0, 0 },
    { "V_INFERNO           ", 30161, 11025.0f, 2.735692f, 60, 0, 0 },
    { "V_METRO             ", 28708, 11025.0f, 2.6039f, 60, 0, 0 },
    { "V_FINALLAP          ", 15583, 11025.0f, 1.413424f, 60, 0, 0 },
    { "V_TITLE             ", 29461, 11025.0f, 2.6722f, 60, 0, 0 },
    { "V_HOWDY             ", 8385, 11025.0f, 0.760544f, 60, 0, 0 },
    { "HORNLOOP            ", 61, 2.205e+04f, 0.002766f, 60, 0, 1 },
    { "POINTS_1            ", 11187, 2.205e+04f, 0.507347f, 60, 0, 0 },
    { "POINTS_5            ", 12675, 2.205e+04f, 0.57483f, 60, 0, 0 },
    { "POINTS_10           ", 13428, 2.205e+04f, 0.60898f, 60, 0, 0 },
    { "MINEPLANT           ", 12296, 2.205e+04f, 0.557642f, 60, 0, 0 },
    { "MISSILESHOT         ", 44637, 2.205e+04f, 2.024354f, 60, 0, 0 },
    { "MISSILEHIT          ", 51393, 2.205e+04f, 2.330748f, 60, 0, 0 },
    { "MISSILEHIT1         ", 21920, 2.205e+04f, 0.994104f, 60, 0, 0 },
    { "LADYBUG             ", 28588, 2.205e+04f, 1.296508f, 60, 0, 0 },
    { "FORCEFIELD          ", 45495, 2.205e+04f, 2.063265f, 60, 0, 1 },
    { "HEALTH_GOOD1        ", 16465, 11025.0f, 1.493424f, 60, 0, 0 },
    { "HEALTH_BAD          ", 10400, 11025.0f, 0.943311f, 60, 0, 0 },
    { "DRIVEWATER          ", 27201, 2.205e+04f, 1.233605f, 60, 0, 1 },
    { "LAVAFALL            ", 27390, 11025.0f, 2.484354f, 60, 0, 1 },
    { "V_SPLIT_30_1        ", 15562, 11025.0f, 1.411519f, 60, 0, 0 },
    { "V_SPLIT_30_2        ", 13056, 11025.0f, 1.184218f, 60, 0, 0 },
    { "V_SPLIT_50_1        ", 6112, 11025.0f, 0.554376f, 60, 0, 0 },
    { "V_SPLIT_50_2        ", 13760, 11025.0f, 1.248073f, 60, 0, 0 },
    { "V_SPLIT_60          ", 17956, 11025.0f, 1.628662f, 60, 0, 0 },
    { "WATERWHEEL          ", 39647, 11025.0f, 3.5961f, 60, 0, 1 },
    { "JACK                ", 22378, 11025.0f, 2.029751f, 60, 0, 0 },
    { "PURPWIND            ", 62208, 2.205e+04f, 2.821224f, 60, 0, 1 },
    { "OWL                 ", 20223, 11025.0f, 1.834286f, 60, 0, 0 },
    { "SPOOKY              ", 62340, 11025.0f, 5.654422f, 60, 0, 1 },
    { "SCREAM              ", 21056, 11025.0f, 1.909841f, 60, 0, 0 },
    { "CHAINS              ", 60460, 2.205e+04f, 2.74195f, 60, 0, 1 },
    { "BATS                ", 52280, 2.205e+04f, 2.370975f, 60, 0, 0 },
    { "LASTLADYBUG         ", 13871, 11025.0f, 1.258141f, 60, 0, 0 },
    { "WOLVES              ", 47440, 11025.0f, 4.302948f, 60, 0, 0 },
    { "COPSIREN            ", 33619, 11025.0f, 3.049342f, 60, 0, 1 },
    { "TORCHBREAK          ", 4736, 2.205e+04f, 0.214785f, 60, 0, 0 },
    { "CHROMECAR           ", 21691, 2.205e+04f, 0.983719f, 60, 0, 1 },
    { "PLYRHORN            ", 11808, 2.205e+04f, 0.53551f, 60, 0, 0 },
    { "CARLDGLITE          ", 15873, 2.205e+04f, 0.719864f, 60, 0, 0 },
    { "WWCLKCHIME          ", 26522, 11025.0f, 2.405624f, 60, 0, 0 },
    { "INVERT              ", 10463, 11025.0f, 0.949025f, 60, 0, 0 },
    { "FOGWEAPON           ", 14527, 11025.0f, 1.317642f, 60, 0, 0 },
    { "V_WINNER            ", 31872, 11025.0f, 2.890884f, 60, 0, 0 },
    { "V_BATTLE1           ", 16031, 11025.0f, 1.454059f, 60, 0, 0 },
    { "V_BATTLE2           ", 13965, 11025.0f, 1.266667f, 60, 0, 0 },
    { "V_BATTLE3           ", 13090, 11025.0f, 1.187302f, 60, 0, 0 },
    { "V_BATTLE4           ", 13616, 11025.0f, 1.235011f, 60, 0, 0 },
    { "V_BONUS_50          ", 12608, 11025.0f, 1.143583f, 60, 0, 0 },
    { "V_BONUS_100         ", 16384, 11025.0f, 1.486077f, 60, 0, 0 },
    { "V_GAME_OVER         ", 19200, 11025.0f, 1.741497f, 60, 0, 0 },
    { "V_READY             ", 24978, 11025.0f, 2.265578f, 60, 0, 0 },
    { "STEALERHIT          ", 14207, 11025.0f, 1.288617f, 60, 0, 0 },
    { "S_CONFIRM           ", 13792, 2.205e+04f, 0.625488f, 60, 0, 0 },
    { "HEALTH_GOOD2        ", 8756, 11025.0f, 0.794195f, 60, 0, 0 },
    { "HEALTH_BAD_B1       ", 15418, 11025.0f, 1.398458f, 60, 0, 0 },
    { "HEALTH_BAD_B2       ", 16251, 11025.0f, 1.474014f, 60, 0, 0 },
    { "BATTLEEXPLODE1      ", 17054, 11025.0f, 1.546848f, 60, 0, 0 },
    { "BATTLEEXPLODE2      ", 12319, 11025.0f, 1.11737f, 60, 0, 0 },
    { "BATTLEEXPLODE3      ", 8673, 11025.0f, 0.786667f, 60, 0, 0 },
    { "V_WINNER_A          ", 26772, 11025.0f, 2.428299f, 60, 0, 0 },
    { "V_WINNER_B          ", 20639, 11025.0f, 1.872018f, 60, 0, 0 },
    { "V_WINNER_C          ", 23651, 11025.0f, 2.145215f, 60, 0, 0 },
    { "V_GROOVY            ", 19239, 11025.0f, 1.745034f, 60, 0, 0 },
    { "V_NICEWHL           ", 16320, 11025.0f, 1.480272f, 60, 0, 0 },
    { "V_BEETLEBAT         ", 13888, 11025.0f, 1.259683f, 60, 0, 0 },
    { "V_DUEL              ", 9712, 11025.0f, 0.880907f, 60, 0, 0 },
    { "V_ONE_PLAYER        ", 10688, 11025.0f, 0.969433f, 60, 0, 0 },
    { "V_OPTIONS           ", 8224, 11025.0f, 0.745941f, 60, 0, 0 },
    { "V_RECORDS           ", 7761, 11025.0f, 0.703946f, 60, 0, 0 },
    { "V_OK                ", 10000, 11025.0f, 0.907029f, 60, 0, 0 },
    { "DRAGON              ", 74997, 2.205e+04f, 3.401224f, 60, 0, 1 },
    { "SLAMDOOR            ", 31808, 2.205e+04f, 1.44254f, 60, 0, 0 },
    { "V_NOVICE            ", 11008, 11025.0f, 0.998458f, 60, 0, 0 },
    { "V_ADVANCED          ", 13440, 11025.0f, 1.219048f, 60, 0, 0 },
    { "V_PRO               ", 11745, 11025.0f, 1.065306f, 60, 0, 0 },
    { "V_BONUS             ", 14081, 11025.0f, 1.277188f, 60, 0, 0 },
    { "DRAGONFIRE          ", 44655, 2.205e+04f, 2.02517f, 60, 0, 0 },
    { "UFOMOVIE            ", 29954, 2.205e+04f, 1.358458f, 60, 0, 0 },
    { "V_RECORDSET         ", 15457, 11025.0f, 1.401995f, 60, 0, 0 },
    { "V_PLACE1            ", 12705, 11025.0f, 1.152381f, 60, 0, 0 },
    { "V_PLACE2            ", 13441, 11025.0f, 1.219138f, 60, 0, 0 },
    { "V_PLACE3            ", 12991, 11025.0f, 1.178322f, 60, 0, 0 },
    { "V_PLACE4            ", 12672, 11025.0f, 1.149388f, 60, 0, 0 },
    { "V_PLACE5            ", 3616, 11025.0f, 0.327982f, 60, 0, 0 },
    { "V_PLACE6            ", 5664, 11025.0f, 0.513741f, 60, 0, 0 },
    { "V_PLACE7            ", 6934, 11025.0f, 0.628934f, 60, 0, 0 },
    { "V_PLACE8            ", 4826, 11025.0f, 0.437732f, 60, 0, 0 },
    { "V_YOU_PLACED        ", 8321, 11025.0f, 0.754739f, 60, 0, 0 },
    { "V_PLACE1A           ", 18558, 11025.0f, 1.683265f, 60, 0, 0 },
    { "V_PLACE1B           ", 13403, 11025.0f, 1.215692f, 60, 0, 0 },
    { "V_PLACE1C           ", 18112, 11025.0f, 1.642812f, 60, 0, 0 },
    { "V_PLACE234A         ", 14208, 11025.0f, 1.288707f, 60, 0, 0 },
    { "V_PLACE5678A        ", 16590, 11025.0f, 1.504762f, 60, 0, 0 },
    { "V_PLACE8B           ", 18656, 11025.0f, 1.692154f, 60, 0, 0 },
    { "V_PLACE8C           ", 23113, 11025.0f, 2.096417f, 60, 0, 0 },
    { "V_PLACE8D           ", 14753, 11025.0f, 1.338141f, 60, 0, 0 },
    { "V_CONTINUE          ", 17216, 11025.0f, 1.561542f, 60, 0, 0 },
    { "V_CHAMPSTOP1        ", 14688, 11025.0f, 1.332245f, 60, 0, 0 },
    { "V_CHAMPSTOP2        ", 19650, 11025.0f, 1.782313f, 60, 0, 0 },
    { "V_CHAMPSTOP3        ", 14752, 11025.0f, 1.33805f, 60, 0, 0 },
    { "S_JOY_LR            ", 2527, 2.205e+04f, 0.114603f, 60, 0, 0 },
    { "V_AWARD_A           ", 43752, 11025.0f, 3.968435f, 60, 0, 0 },
    { "V_AWARD_N           ", 53549, 11025.0f, 4.857052f, 60, 0, 0 },
    { "V_AWARD_P           ", 31047, 11025.0f, 2.816054f, 60, 0, 0 },
    { "SLOWDOWN            ", 16468, 11025.0f, 1.493696f, 60, 0, 0 },
    { "V_SINGLRACE         ", 14016, 11025.0f, 1.271293f, 60, 0, 0 },
    { "V_CHAMPNSHIP        ", 10193, 11025.0f, 0.924535f, 60, 0, 0 },
    { "V_FULL_GRID         ", 12608, 11025.0f, 1.143583f, 60, 0, 0 },
    { "V_TIME_ATAK         ", 11591, 11025.0f, 1.051338f, 60, 0, 0 },
    { "V_GOODCHOICE        ", 9121, 11025.0f, 0.827302f, 60, 0, 0 },
    { "V_MULTIPLYR         ", 11552, 11025.0f, 1.0478f, 60, 0, 0 },
    { "HORN2LOOP           ", 43076, 2.205e+04f, 1.95356f, 60, 0, 1 },
    { "HORN3LOOP           ", 10752, 2.205e+04f, 0.487619f, 60, 0, 1 },
    { "HORN4LOOP           ", 19456, 2.205e+04f, 0.882358f, 60, 0, 1 },
    { "ALIENHORN           ", 44160, 4.41e+04f, 1.001361f, 60, 0, 1 },
    { "V_HOTLAVA           ", 14892, 11025.0f, 1.350748f, 60, 0, 0 },
    { "V_NEW_CONT          ", 19463, 11025.0f, 1.765351f, 60, 0, 0 },
    { "V_NEW_ARENA         ", 20864, 11025.0f, 1.892426f, 60, 0, 0 },
    { "V_ALLRIGHT          ", 21632, 11025.0f, 1.962086f, 60, 0, 0 },
    { "V_THREEPLYR         ", 12160, 11025.0f, 1.102948f, 60, 0, 0 },
    { "V_FOURPLYR          ", 15200, 11025.0f, 1.378685f, 60, 0, 0 },
    { "V_EXPLOSION         ", 16831, 11025.0f, 1.526621f, 60, 0, 0 },
    { "CROWDCLAP           ", 110592, 2.205e+04f, 5.01551f, 60, 0, 1 },
    { "CROWDCHEER          ", 104726, 2.205e+04f, 4.749478f, 60, 0, 1 },
    { "CROWDMOAN           ", 69633, 2.205e+04f, 3.157959f, 60, 0, 0 },
    { "V_CHEATMENU         ", 17184, 11025.0f, 1.558639f, 60, 0, 0 },
    { "V_GOTCHEAT          ", 18592, 11025.0f, 1.686349f, 60, 0, 0 },
    { "V_TRYAGAIN          ", 27284, 11025.0f, 2.474739f, 60, 0, 0 },
    { "S_TALLYBELL         ", 22847, 2.205e+04f, 1.036145f, 60, 0, 0 },
    { "S_TALLYCOUNT        ", 10108, 2.205e+04f, 0.458413f, 60, 0, 1 },
    { "V_CHAMPION          ", 20256, 11025.0f, 1.837279f, 60, 0, 0 },
};

u8 D_sndm_D01B58 = 1; // number of players

// volume levels 0..8
f32 D_sndm_D01B5C[9] = { 0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f, 1.0f };

u16 D_sndm_D01B80 = 0xFF; // current song
u8 D_sndm_D01B84 = 0;     // music playing
SoundInfo *D_sndm_D01B88 = D_sndm_D00000;

// audio manager reverb parameters (AMGR slot 0x38: section, field, value)
s32 D_sndm_D01B8C[8][8] = {
    { 0, 0x640, 0x2666, -0x2666, 0x960, 0, 0, 0 },
    { 0x40, 0xE10, 0x2666, -0x2666, 0xE10, 0, 0, 0x5000 },
    { 0x290, 0x800, 0x4000, -0x4000, 0x960, 0, 0, 0 },
    { 0x2D0, 0x670, 0x2000, -0x2000, 0x1130, 0, 0, 0 },
    { 0xA20, 0x11A0, 0x4000, -0x4000, 0x12D4, 0, 0, 0x6000 },
    { 0xA60, 0xEE0, 0x2000, -0x2000, 0x1680, 0, 0, 0 },
    { 0xEE0, 0x10C0, 0x2000, -0x2000, 0x1770, 0, 0, 0 },
    { 0, 0x12B0, 0, 0, 0x1900, 0, 0, 0 },
};

s32 D_sndm_D01C8C[8][8] = {
    { 0, 0x640, 0x2666, -0x2666, 0x2EE0, 0, 0, 0 },
    { 0x40, 0xE10, 0x2666, -0x2666, 0x4650, 0, 0, 0x5000 },
    { 0x290, 0x800, 0x4000, -0x4000, 0x53FC, 0, 0, 0 },
    { 0x2D0, 0x670, 0x2000, -0x2000, 0x55F0, 0, 0, 0 },
    { 0xA20, 0x11A0, 0x4000, -0x4000, 0x5DCA, 0, 0, 0x6000 },
    { 0xA60, 0xEE0, 0x2000, -0x2000, 0x6DB0, 0, 0, 0 },
    { 0xEE0, 0x10C0, 0x2000, -0x2000, 0x7530, 0, 0, 0 },
    { 0, 0x12B0, 0, 0, 0x7D00, 0, 0, 0 },
};

static s32 D_sndm_B00000[2];
static u8 D_sndm_B00008[0x100]; // sound flags
static u8 D_sndm_B00108[4];     // per-player mute
static s32 D_sndm_B0010C;
static s32 D_sndm_B00110;       // voice stamp counter
static SoundSlot D_sndm_B00118[40];
static Mtx4F D_sndm_B00758;
static u8 D_sndm_B00798;        // lowest-priority slot or 0xFF
static s32 D_sndm_B007A0[2];
static s32 D_sndm_B007A8;
static s32 D_sndm_B007AC;
static SoundHandle D_sndm_B007B0;
static s32 D_sndm_B007B8;
static s32 D_sndm_B007BC;
static s32 D_sndm_B007C0;
static s32 D_sndm_B007C4;

void func_sndm_00000(SndInterface *iface) {
    u8 i;
    s32 count;
    s32 j;
    char *name;
    s32 group;

    uvFtSetCurrent(iface);
    iface->unk[0xE8 / 4] = func_sndm_027E8;
    iface->unk[0xEC / 4] = func_sndm_0284C;
    iface->unk[0x04 / 4] = func_sndm_005C8;
    iface->unk[0x08 / 4] = func_sndm_00750;
    iface->unk[0x0C / 4] = func_sndm_00854;
    iface->unk[0x10 / 4] = func_sndm_0094C;
    iface->unk[0x14 / 4] = func_sndm_00A64;
    iface->unk[0x18 / 4] = func_sndm_00B0C;
    iface->unk[0x1C / 4] = func_sndm_00B54;
    iface->unk[0x20 / 4] = func_sndm_00E90;
    iface->unk[0x24 / 4] = func_sndm_00EA0;
    iface->unk[0x00 / 4] = func_sndm_004F8;
    iface->unk[0x50 / 4] = func_sndm_014D4;
    iface->unk[0x54 / 4] = func_sndm_01564;
    iface->unk[0xA0 / 4] = func_sndm_0211C;
    iface->unk[0x58 / 4] = func_sndm_01650;
    iface->unk[0xA4 / 4] = func_sndm_0216C;
    iface->unk[0x5C / 4] = func_sndm_01694;
    iface->unk[0xF0 / 4] = func_sndm_02B40;
    iface->unk[0xA8 / 4] = func_sndm_0221C;
    iface->unk[0x60 / 4] = func_sndm_01800;
    iface->unk[0xF4 / 4] = func_sndm_02DC0;
    iface->unk[0xAC / 4] = func_sndm_022D0;
    iface->unk[0x64 / 4] = func_sndm_01914;
    iface->unk[0xF8 / 4] = func_sndm_02E1C;
    iface->unk[0xB0 / 4] = func_sndm_0231C;
    iface->unk[0x68 / 4] = func_sndm_01A28;
    iface->unk[0xB4 / 4] = func_sndm_02368;
    iface->unk[0x6C / 4] = func_sndm_01AA8;
    iface->unk[0xB8 / 4] = func_sndm_02388;
    iface->unk[0x70 / 4] = func_sndm_01CDC;
    iface->unk[0xBC / 4] = func_sndm_023A8;
    iface->unk[0x74 / 4] = func_sndm_01D14;
    iface->unk[0xC0 / 4] = func_sndm_023D4;
    iface->unk[0xC4 / 4] = func_sndm_023F4;
    iface->unk[0x28 / 4] = func_sndm_00EB4;
    iface->unk[0x2C / 4] = func_sndm_00EC0;
    iface->unk[0x30 / 4] = func_sndm_01038;
    iface->unk[0x78 / 4] = func_sndm_01D54;
    iface->unk[0x34 / 4] = func_sndm_012F4;
    iface->unk[0x7C / 4] = func_sndm_01DA0;
    iface->unk[0xC8 / 4] = func_sndm_02424;
    iface->unk[0x38 / 4] = func_sndm_01304;
    iface->unk[0x80 / 4] = func_sndm_01E08;
    iface->unk[0xCC / 4] = func_sndm_02504;
    iface->unk[0x3C / 4] = func_sndm_013DC;
    iface->unk[0x84 / 4] = func_sndm_01E70;
    iface->unk[0xD0 / 4] = func_sndm_0252C;
    iface->unk[0x40 / 4] = func_sndm_01434;
    iface->unk[0x88 / 4] = func_sndm_01EB8;
    iface->unk[0xD4 / 4] = func_sndm_025EC;
    iface->unk[0x44 / 4] = func_sndm_01474;
    iface->unk[0x8C / 4] = func_sndm_01F48;
    iface->unk[0xD8 / 4] = func_sndm_025FC;
    iface->unk[0x48 / 4] = func_sndm_014B4;
    iface->unk[0x90 / 4] = func_sndm_01FD8;
    iface->unk[0xDC / 4] = func_sndm_0260C;
    iface->unk[0x4C / 4] = func_sndm_014C4;
    iface->unk[0x94 / 4] = func_sndm_02020;
    iface->unk[0xE0 / 4] = func_sndm_0264C;
    iface->unk[0x98 / 4] = func_sndm_02084;
    iface->unk[0xE4 / 4] = func_sndm_02660;
    iface->unk[0x9C / 4] = func_sndm_020D0;
    for (i = 1; i < 40; i++) {
        func_sndm_014E0(i);
    }
    D_sndm_B00798 = 0xFF;
    D_80025BFC->identity(&D_sndm_B00758);
    D_80025BF4->unk6C(0);
    D_80025BE4->unk04(0);
    func_sndm_013DC(D_80025CF0.unk18);
    func_sndm_01434(D_80025CF0.unk1C);
    func_sndm_01474(D_80025CF0.unk20);
    D_80025BF4->setGroupVol(2, 1.0f);
    count = 250;
    for (j = 0; j < count; j++) {
        name = func_sndm_023F4(j);
        if (name[0] == 'V' && name[1] == '_') {
            group = 1;
        } else if (name[0] == 'S' && name[1] == '_') {
            group = 2;
        } else {
            group = 0;
        }
        if (j == 11) {
            group = 0;
        }
        if (j == 0xAA || j == 0x86 || j == 0xAC || j == 0xAD || j == 0xAE || j == 0x97 || j == 0xA0 ||
            j == 0xDF || j == 0x9F || j == 0xAF || j == 0xAF || j == 0xAF) {
            group = 1;
        }
        D_80025BF4->setGroup(j, group);
    }
}

void func_sndm_004F8(void) {
    u8 i;

    for (i = 1; i < 40; i++) {
        if (D_sndm_B00118[i].stamp >= 0.0f) {
            D_80025BF4->stop(i);
            D_80025BF4->free(i);
        }
        func_sndm_014E0(i);
    }
}

void func_sndm_005C8(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 pitch, f32 pan, Mtx4F *m) {
    u8 slot;

    slot = func_sndm_01AA8(h, sound, arg2, 0x30);
    if (slot != 0xFF) {
        D_80025BF4->unk50(slot, 1, 1.0f, 2, 250.0f, 0);
        if (vol < 0.0f) {
            vol = 0.0f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        func_sndm_01E70(h, vol);
        if (pitch < 0.0001f) {
            pitch = 0.0001f;
        } else if (pitch > 2.0f) {
            pitch = 2.0f;
        }
        func_sndm_01EB8(h, pitch);
        if (pan < -1.0f) {
            pan = -1.0f;
        } else if (pan > 1.0f) {
            pan = 1.0f;
        }
        func_sndm_01F48(h, pan);
        func_sndm_01E08(h, m);
        func_sndm_01D14(h);
    }
}

s16 func_sndm_00750(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 pitch) {
    u8 slot;

    slot = func_sndm_01AA8(h, sound, arg2, 0x30);
    if (slot == 0xFF) {
        return slot;
    }
    if (vol < 0.0f) {
        vol = 0.0f;
    } else if (vol > 1.0f) {
        vol = 1.0f;
    }
    func_sndm_01E70(h, vol);
    if (pitch < 0.0001f) {
        pitch = 0.0001f;
    } else if (pitch > 2.0f) {
        pitch = 2.0f;
    }
    func_sndm_01EB8(h, pitch);
    func_sndm_01D14(h);
    return h->slot;
}

u8 func_sndm_00854(s16 sound, s32 arg1, f32 vol, s32 arg3) {
    u8 slot;

    ((void (*)(SoundHandle *))D_80025C78->unk[0xCC / 4])(&D_sndm_B007B0);
    slot = func_sndm_01AA8(&D_sndm_B007B0, sound, arg1, 0x30);
    if (slot == 0xFF) {
        return slot;
    }
    D_80025BF4->setPitch(slot, func_sndm_023A8(sound) / 22050.0f);
    D_80025BF4->setVol(slot, func_sndm_014C4() * vol);
    D_80025BF4->unk58(slot, arg3);
    return slot;
}

void func_sndm_0094C(s16 sound, s32 priority) {
    u8 slot;

    slot = D_80025BF4->alloc();
    D_80025BF4->setPriority(slot, priority);
    if (slot != 0xFF) {
        D_80025BF4->setSound(slot, sound);
        D_80025BF4->setPitch(slot, func_sndm_023A8(sound) / 22050.0f);
        D_80025BF4->unk50(slot, 5, 0x30, 0);
        D_80025BF4->setVol(slot, func_sndm_014B4() * 0.6f);
        D_80025BF4->play(slot);
    }
}

s16 func_sndm_00A64(s16 sound) {
    u8 slot;

    slot = D_80025BF4->alloc();
    if (slot == 0xFF) {
        return 0xFF;
    }
    D_80025BF4->setSound(slot, sound);
    D_80025BF4->setVol(slot, 0);
    D_80025BF4->play(slot);
    return slot;
}

s16 func_sndm_00B0C(s16 slot) {
    if (slot != 0xFF) {
        D_80025BF4->free(slot);
    }
    return 0xFF;
}

void func_sndm_00B54(s16 slot, f32 pitch, f32 vol, f32 pan, Mtx4F *m) {
    if (slot != 0xFF) {
        D_80025BF4->setMatrix(slot, m);
        if (vol < 0.0f) {
            vol = 0.0f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        D_80025BF4->setVol(slot, vol);
        if (pitch < 0.0001f) {
            pitch = 0.0001f;
        } else if (pitch > 2.0f) {
            pitch = 2.0f;
        }
        D_80025BF4->setPitch(slot, pitch);
        if (pan < -1.0f) {
            pan = -1.0f;
        } else if (pan > 1.0f) {
            pan = 1.0f;
        }
        D_80025BF4->setPan(slot, pan);
    }
}

s32 func_sndm_00CD8(s32 axis) {
    s32 i;

    for (i = 0; i < D_sndm_D01B58; i++) {
        if (D_sndm_B00108[i] == 0 &&
            (D_80025C90->unk2C(i, axis) > 0.7f || D_80025C90->unk2C(i, axis) < -0.7f)) {
            return 1;
        }
    }
    return 0;
}

s32 func_sndm_00DDC(s32 mask) {
    s32 i;

    for (i = 0; i < D_sndm_D01B58; i++) {
        if (D_sndm_B00108[i] == 0 && D_80025C90->unk28(i, mask) != 0) {
            return 1;
        }
    }
    return 0;
}

void func_sndm_00E90(s32 player) {
    D_sndm_B00108[player] = 0;
}

void func_sndm_00EA0(s32 player) {
    D_sndm_B00108[player] = 1;
}

void func_sndm_00EB4(s32 count) {
    D_sndm_D01B58 = count;
}

void func_sndm_00EC0(void) {
    if (func_sndm_00CD8(1) || func_sndm_00DDC(0xC00)) {
        if (!D_sndm_B007B8) {
            if (!D_sndm_B00008[0xC]) {
                func_sndm_0094C(0xC, 0x7FFF);
            }
            D_sndm_B007B8 = 1;
        }
    } else {
        D_sndm_B007B8 = 0;
    }
    if (func_sndm_00CD8(0) || func_sndm_00DDC(0x300)) {
        if (!D_sndm_B007BC) {
            if (!D_sndm_B00008[0xDB]) {
                func_sndm_0094C(0xDB, 0x7FFF);
            }
            D_sndm_B007BC = 1;
        }
    } else {
        D_sndm_B007BC = 0;
    }
    if (func_sndm_00DDC(0x9000)) {
        if (!D_sndm_B007C0) {
            if (!D_sndm_B00008[0xAB]) {
                func_sndm_0094C(0xAB, 0x7FFF);
            }
            D_sndm_B007C0 = 1;
        }
    } else {
        D_sndm_B007C0 = 0;
    }
    if (func_sndm_00DDC(0x4000)) {
        if (!D_sndm_B007C4) {
            if (!D_sndm_B00008[0xE]) {
                func_sndm_0094C(0xE, 0x7FFF);
            }
            D_sndm_B007C4 = 1;
        }
    } else {
        D_sndm_B007C4 = 0;
    }
}

void func_sndm_01038(void) {
    u8 i;
    s32 cams[7]; // the frame holds seven words here (scrn keeps at most four cameras)
    s32 count;

    count = D_80025C88->getCams(cams);
    D_80025BDC->unk04(0, 3, &D_sndm_B00758, 0);
    for (i = 1; i < 40; i++) {
        if (D_sndm_B00118[i].stamp < 0.0f) {
            continue;
        }
        if (!D_80025BF4->active(i)) {
            if (D_sndm_B00118[i].stamp >= 0.0f) {
                func_sndm_01564(i);
            }
        } else {
            if (D_sndm_B00118[i].unk26) {
                D_80025BF4->setMatrix(i, &D_sndm_B00758);
            }
            if (D_sndm_B00118[i].priority < D_sndm_B00798) {
                D_sndm_B00798 = i;
            }
        }
    }
    if (D_80025CF0.unk86 != 0 || D_80025CF0.unk6E9C > 0) {
        if (D_80025CF0.unk86 != 0) {
            if (D_80025CF0.unk18 >= 2) {
                func_sndm_013DC(1);
            }
            D_80025BF4->setGroupVol(0, 0.0f);
            D_80025BF4->setGroupVol(1, 0.0f);
        }
        func_sndm_00EC0();
    } else {
        func_sndm_013DC(D_80025CF0.unk18);
        func_sndm_01474(D_80025CF0.unk20);
        if (D_80025CF0.unk9C != 0) {
            func_sndm_01434(0);
        } else {
            func_sndm_01434(D_80025CF0.unk1C);
        }
        if (D_sndm_B007AC = (s32)uvModuleGetLoaded('slct')) {
            func_sndm_00EC0();
        }
    }
    for (i = 0; i < count; i++) {
        if (cams[i] != 0) {
            D_80025BF0->setMatrix(i, (Mtx4F *)(cams[i] + 0x1A8));
            D_80025BF0->update(i);
        }
    }
    D_80025BF4->unk64(count);
    D_80025BF4->unk68();
}

void func_sndm_012F4(s16 song) {
    D_sndm_D01B80 = song;
}

void func_sndm_01304(mode)
    u8 mode;
{
    switch (mode) {
        case 0:
        case 3:
            func_sndm_0252C(0);
            if (D_sndm_D01B84) {
                D_80025BE4->unk2C();
            }
            D_80025BE4->unk08(D_sndm_D01B80);
            D_80025BE4->unk0C();
            D_sndm_D01B84 = 1;
            break;
        case 1:
        case 2:
            if (D_sndm_D01B84) {
                D_80025BE4->unk2C();
                D_sndm_D01B84 = 0;
            }
            break;
    }
}

void func_sndm_013DC(s32 level) {
    f32 vol;

    vol = D_sndm_D01B5C[level];
    D_80025BE4->unk28(vol);
    D_80025BD8->unk1C(vol);
}

void func_sndm_01434(s32 level) {
    D_80025BF4->setGroupVol(0, D_sndm_D01B5C[level]);
}

void func_sndm_01474(s32 level) {
    D_80025BF4->setGroupVol(1, D_sndm_D01B5C[level]);
}

f32 func_sndm_014B4(void) {
    return 1.0f;
}

f32 func_sndm_014C4(void) {
    return 1.0f;
}

void func_sndm_014D4(s32 arg0) {
    D_sndm_B0010C = arg0;
}

void func_sndm_014E0(s16 slot) {
    SoundSlot *s;

    if (slot <= 0 || slot >= 40) {
        *(s32 *)0 = 0;
    }
    s = &D_sndm_B00118[slot];
    s->priority = 0;
    s->sound = 0;
    s->unk1C = 0x18;
    s->unk26 = 1;
    s->unk27 = 1;
    s->pitch = 1.0f;
    s->volume = 1.0f;
    s->unk4 = 1.0f;
    s->stamp = -1.0f;
    s->pan = 0.0f;
}

void func_sndm_01564(u8 slot) {
    u8 i;

    if (D_80025BF4->active(slot)) {
        D_80025BF4->stop(slot);
        D_80025BF4->free(slot);
    }
    if (D_sndm_B00798 != 0xFF) {
        for (i = 1; i < 40; i++) {
            if (D_sndm_B00118[i].priority < 0) {
                continue;
            }
            if (D_sndm_B00118[i].priority < 99999.0f) {
                D_sndm_B00798 = i;
                return;
            }
        }
        D_sndm_B00798 = 0xFF;
    }
}

void func_sndm_01650(void) {
    s16 i;

    for (i = 1; i < 40; i++) {
        func_sndm_01564(i);
    }
}

u8 func_sndm_01694(SoundHandle *h, s32 sound, s32 priority, s32 arg3) {
    u8 slot;

    slot = D_80025BF4->alloc();
    if (slot == 0) {
        slot = D_80025BF4->alloc();
    }
    if (slot == 0xFF) {
        if (D_sndm_B00798 == 0xFF) {
            return 0xFF;
        }
        if (D_sndm_B00118[D_sndm_B00798].priority >= priority) {
            h->slot = slot;
            return 0xFF;
        }
        slot = D_sndm_B00798;
    }
    func_sndm_014E0(slot);
    D_sndm_B00118[slot].stamp = D_sndm_B00110++;
    D_sndm_B00118[slot].sound = sound;
    D_sndm_B00118[slot].priority = priority;
    D_sndm_B00118[slot].pitch = func_sndm_023A8(sound) / 22050.0f;
    D_sndm_B00118[slot].unk4 = func_sndm_02368(sound);
    D_sndm_B00118[slot].unk1C = arg3;
    h->slot = slot;
    h->stamp = D_sndm_B00118[slot].stamp;
    return slot;
}

s16 func_sndm_01800(SoundHandle *h, s16 sound, s32 arg2, f32 vol) {
    u8 slot;
    f32 pitch;

    slot = func_sndm_01AA8(h, sound, arg2, 0);
    if (slot == 0xFF) {
        return slot;
    }
    D_80025BF4->unk50(slot, 1, 0.0f, 2, 2000.0f, 0);
    func_sndm_01E70(h, vol);
    pitch = func_sndm_023A8(sound) / 22050.0f;
    if (pitch < 0.0001f) {
        pitch = 0.0001f;
    } else if (pitch > 2.0f) {
        pitch = 2.0f;
    }
    func_sndm_01EB8(h, pitch);
    func_sndm_01D14(h);
    return h->slot;
}

u8 func_sndm_01914(SoundHandle *h, s16 sound, s32 arg2, f32 vol, f32 arg4, f32 arg5, Vec3F *pos) {
    u8 slot;
    f32 pitch;

    slot = func_sndm_01AA8(h, sound, arg2, 8);
    if (slot == 0xFF) {
        return slot;
    }
    D_80025BF4->unk50(slot, 2, arg5, 1, arg4, 0);
    func_sndm_01DA0(h, pos);
    func_sndm_01E70(h, vol);
    pitch = func_sndm_023A8(sound) / 22050.0f;
    if (pitch < 0.0001f) {
        pitch = 0.0001f;
    } else if (pitch > 2.0f) {
        pitch = 2.0f;
    }
    func_sndm_01EB8(h, pitch);
    func_sndm_01D14(h);
    return h->slot;
}

s32 func_sndm_01A28(SoundHandle *h) {
    if (h->slot == 0xFF) {
        return 0;
    }
    if (h->slot >= 0xFF) {
        func_sndm_02424();
        return 0;
    }
    if (h->stamp == D_sndm_B00118[h->slot].stamp) {
        return 1;
    }
    return 0;
}

u8 func_sndm_01AA8(SoundHandle *h, s32 sound, s32 priority, s32 arg3) {
    if (h == NULL) {
        return 0;
    }
    if (h->slot == 0) {
        *(s32 *)0 = 0;
    }
    if (!func_sndm_01A28(h)) {
        if (func_sndm_01694(h, sound, priority, arg3) == 0xFF) {
            return 0xFF;
        }
    } else {
        if (!D_sndm_B00118[h->slot].unk27) {
            return h->slot;
        }
        if (func_sndm_023D4(sound)) {
            return h->slot;
        }
    }
    if (sound >= 0xFF) {
        return 0xFF;
    }
    D_80025BF4->setSound(h->slot, D_sndm_B00118[h->slot].sound);
    D_80025BF4->unk50(h->slot, 5, D_sndm_B00118[h->slot].unk1C, 2, 1000.0f, 1, 0.0f, 0);
    D_80025BF4->setVol(h->slot, D_sndm_B00118[h->slot].volume);
    D_80025BF4->setPan(h->slot, D_sndm_B00118[h->slot].pan);
    D_80025BF4->setPitch(h->slot, D_sndm_B00118[h->slot].pitch);
    D_80025BF4->setPriority(h->slot, D_sndm_B00118[h->slot].priority);
    return h->slot;
}

void func_sndm_01CDC(SoundHandle *h) {
    if (func_sndm_01A28(h)) {
        func_sndm_01564(h->slot);
        func_sndm_02504(h);
    }
}

void func_sndm_01D14(SoundHandle *h) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->play(h->slot);
    }
}

void func_sndm_01D54(SoundHandle *h, u8 value) {
    if (func_sndm_01A28(h)) {
        D_sndm_B00118[h->slot].unk27 = value;
    }
}

void func_sndm_01DA0(SoundHandle *h, Vec3F *pos) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->setPos(h->slot, pos);
        D_sndm_B00118[h->slot].unk26 = 0;
    }
}

void func_sndm_01E08(SoundHandle *h, Mtx4F *m) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->setMatrix(h->slot, m);
        D_sndm_B00118[h->slot].unk26 = 0;
    }
}

void func_sndm_01E70(SoundHandle *h, f32 vol) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->setVol(h->slot, vol);
    }
}

void func_sndm_01EB8(SoundHandle *h, f32 pitch) {
    if (func_sndm_01A28(h)) {
        if (pitch < 0.0001f) {
            pitch = 0.0001f;
        } else if (pitch > 2.0f) {
            pitch = 2.0f;
        }
        D_80025BF4->setPitch(h->slot, pitch);
    }
}

void func_sndm_01F48(SoundHandle *h, f32 pan) {
    if (func_sndm_01A28(h)) {
        if (pan < -1.0f) {
            pan = -1.0f;
        } else if (pan > 1.0f) {
            pan = 1.0f;
        }
        D_80025BF4->setPan(h->slot, pan);
    }
}

void func_sndm_01FD8(SoundHandle *h, u8 sound) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->setSound(h->slot, sound);
    }
}

s16 func_sndm_02020(SoundHandle *h) {
    if (h == (SoundHandle *)-1 || h == NULL) {
        return -1;
    }
    if (func_sndm_01A28(h)) {
        return D_sndm_B00118[h->slot].sound;
    }
    return 0;
}

f32 func_sndm_02084(SoundHandle *h) {
    if (func_sndm_01A28(h)) {
        return D_sndm_B00118[h->slot].volume;
    }
    return 0.0f;
}

f32 func_sndm_020D0(SoundHandle *h) {
    if (func_sndm_01A28(h)) {
        return D_sndm_B00118[h->slot].pitch;
    }
    return 0.0f;
}

f32 func_sndm_0211C(SoundHandle *h) {
    if (func_sndm_01A28(h)) {
        return D_sndm_B00118[h->slot].pan;
    }
    return -1.0f;
}

void func_sndm_0216C(SoundHandle *h, f32 scale) {
    SoundSlot *s;
    f32 vol;

    if (func_sndm_01A28(h)) {
        s = &D_sndm_B00118[h->slot];
        vol = s->volume * scale;
        if (vol < 0.0f) {
            vol = 0.0f;
        } else if (vol > 1.0f) {
            vol = 1.0f;
        }
        s->volume = vol;
        D_80025BF4->setVol(h->slot, vol);
    }
}

void func_sndm_0221C(SoundHandle *h, f32 scale) {
    SoundSlot *s;
    f32 pitch;

    if (func_sndm_01A28(h)) {
        s = &D_sndm_B00118[h->slot];
        pitch = s->pitch * scale;
        if (pitch < 0.0001f) {
            pitch = 0.0001f;
        } else if (pitch > 2.0f) {
            pitch = 2.0f;
        }
        s->pitch = pitch;
        D_80025BF4->setPitch(h->slot, pitch);
    }
}

void func_sndm_022D0(SoundHandle *h, f32 priority) {
    if (func_sndm_01A28(h)) {
        D_80025BF4->setPriority(h->slot, priority);
    }
}

void func_sndm_0231C(SoundHandle *h, f32 value) {
    if (func_sndm_01A28(h)) {
        D_sndm_B00118[h->slot].unk4 = value;
    }
}

f32 func_sndm_02368(s32 sound) {
    return D_sndm_D01B88[sound].unkC;
}

s32 func_sndm_02388(s32 sound) {
    return D_sndm_D01B88[sound].length;
}

s32 func_sndm_023A8(s32 sound) {
    return D_sndm_D01B88[sound].rate;
}

u8 func_sndm_023D4(s32 sound) {
    return D_sndm_D01B88[sound].unk18;
}

char *func_sndm_023F4(s32 sound) {
    char *name = NULL;

    if (sound >= 0) {
        return D_sndm_D01B88[sound].name;
    }
    return name;
}

void func_sndm_02424(void) {
    u8 i;
    char *name;
    u8 sound;

    for (i = 1; i < 40; i++) {
        if (D_sndm_B00118[i].stamp >= 0.0f) {
            name = func_sndm_023F4(D_sndm_B00118[i].sound);
        } else {
            name = "UNUSED";
        }
        if (D_80025BF4->active(i)) {
            sound = D_80025BF4->getSound(i);
            if (sound != 0xFF) {
                name = func_sndm_023F4(sound);
            } else {
                name = "ACTIVE BUT NO MODEL";
            }
        } else {
            name = "UNUSED";
        }
    }
}

void func_sndm_02504(SoundHandle *h) {
    if (h == NULL) {
        *(s32 *)0 = 0;
        return;
    }
    h->slot = 0xFF;
    h->stamp = -1.0f;
}

void func_sndm_0252C(s32 mode) {
    s32 (*params)[8];
    s32 i;
    s32 j;

    if (mode == 1) {
        D_sndm_B007A8 = mode;
        params = D_sndm_D01C8C;
    } else {
        D_sndm_B007A8 = mode;
        params = D_sndm_D01B8C;
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            D_80025BD8->unk38(i, j, params[i][j]);
        }
    }
}

u8 func_sndm_025EC(s32 sound) {
    return D_sndm_B00008[sound];
}

void func_sndm_025FC(s32 sound) {
    D_sndm_B00008[sound] = 0;
}

void func_sndm_0260C(void) {
    s32 i;

    for (i = 0; i < 255; i++) {
        D_sndm_B00008[i] = 0;
    }
}

void func_sndm_0264C(s32 sound) {
    D_sndm_B00008[sound] = 1;
}

void func_sndm_02660(s32 sound) {
    s32 count;
    s32 k;
    s32 i;
    s32 sounds[32];
    s32 volumes[32];

    func_sndm_0264C(sound);
    count = D_80025BF4->unk78(sounds, volumes);
    for (k = 0; k < count; k++) {
        if (sound == sounds[k]) {
            for (i = 1; i < 40; i++) {
                if (D_sndm_B00118[i].sound == sounds[k]) {
                    D_80025BF4->setVol(i, 0.0f);
                    D_80025BF4->stop(i);
                    func_sndm_01564(i);
                } else if (D_80025BF4->getSound(i) == sounds[k]) {
                    D_80025BF4->setVol(i, 0.0f);
                    D_80025BF4->stop(i);
                    D_80025BF4->free(i);
                }
            }
        }
    }
}

s32 func_sndm_027E8(SoundHandle *h) {
    if (h == (SoundHandle *)-1 || h == NULL) {
        return 0x18;
    }
    if (func_sndm_01A28(h)) {
        return D_sndm_B00118[h->slot].unk1C;
    }
    return 0x18;
}

void func_sndm_0284C(s32 sound) {
    s32 k;
    s32 i;
    s32 count;
    s32 sounds[32];
    s32 volumes[32];
    f32 vol;

    count = D_80025BF4->unk78(sounds, volumes);
    for (k = 0; k < count; k++) {
        if (sound == sounds[k]) {
            for (i = 1; i < 40; i++) {
                if (D_sndm_B00118[i].sound == sounds[k]) {
                    while (D_80025BF4->getVol(i) > 0.0f) {
                        vol = D_80025BF4->getVol(i) - 0.1f;
                        if (vol < 0.0f) {
                            vol = 0.0f;
                        } else if (vol > 1.0f) {
                            vol = 1.0f;
                        }
                        D_80025BF4->setVol(i, vol);
                    }
                    if (D_80025BF4->getVol(i) == 0.0f) {
                        D_80025BF4->stop(i);
                        func_sndm_01564(i);
                    }
                } else if (D_80025BF4->getSound(i) == sounds[k]) {
                    while (D_80025BF4->getVol(i) > 0.0f) {
                        vol = D_80025BF4->getVol(i) - 0.1f;
                        if (vol < 0.0f) {
                            vol = 0.0f;
                        } else if (vol > 1.0f) {
                            vol = 1.0f;
                        }
                        D_80025BF4->setVol(i, vol);
                    }
                    if (D_80025BF4->getVol(i) == 0.0f) {
                        D_80025BF4->stop(i);
                        D_80025BF4->free(i);
                    }
                }
            }
        }
    }
}

void func_sndm_02B40(s32 sound, f32 target) {
    s32 k;
    s32 i;
    s32 count;
    s32 sounds[32];
    s32 volumes[32];
    f32 vol;

    count = D_80025BF4->unk78(sounds, volumes);
    for (k = 0; k < count; k++) {
        if (sound == sounds[k]) {
            for (i = 1; i < 40; i++) {
                if (D_sndm_B00118[i].sound == sounds[k]) {
                    while (D_80025BF4->getVol(i) < target) {
                        vol = D_80025BF4->getVol(i) + 0.001f;
                        if (vol < 0.0f) {
                            vol = 0.0f;
                        } else if (vol > 1.0f) {
                            vol = 1.0f;
                        }
                        D_80025BF4->setVol(i, vol);
                    }
                } else if (D_80025BF4->getSound(i) == sounds[k]) {
                    while (D_80025BF4->getVol(i) < target) {
                        vol = D_80025BF4->getVol(i) + 0.001f;
                        if (vol < 0.0f) {
                            vol = 0.0f;
                        } else if (vol > 1.0f) {
                            vol = 1.0f;
                        }
                        D_80025BF4->setVol(i, vol);
                    }
                }
            }
        }
    }
}

void func_sndm_02DC0(stereo)
    u8 stereo;
{
    if (stereo) {
        D_80025BD8->unk24(1);
    } else {
        D_80025BD8->unk24(2);
    }
}

void func_sndm_02E1C(void) {
}

struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(SndInterface *);
    s32 unk8;
} D_sndm_D01D8C = { 0xFC, 0, func_sndm_00000, 0 };

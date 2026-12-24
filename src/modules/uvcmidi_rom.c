// uvcmidi_rom.o: engine MIDI sequence player (MIDI), built on libultra's compressed sequence
// player (ALCSPlayer). uvaSeqNew, uvaSeqSetTempo, uvaSeqSetVol and func_MIDI_00940 are
// Pilotwings 64's uvaSeqNew, uvaSeqSetTempo, uvaSeqSetVol and uvaSeqStop (src/kernel/audio_seq.c,
// Pilotwings64Decomp, MIT; see docs/THIRD_PARTY.md), moved to the compressed player.
//
#include "common.h"

// boot segment: libultra audio (names from the ultralib 2.0I match list)
extern s32 func_8000B630(ALCSPlayer *seqp);                    // alCSPGetState
extern u8 func_8000B520(ALCSPlayer *seqp, u8 chan);            // alCSPGetChlFXMix
extern ALPan func_8000B540(ALCSPlayer *seqp, u8 chan);         // alCSPGetChlPan
extern u8 func_8000B560(ALCSPlayer *seqp, u8 chan);            // alCSPGetChlPriority
extern s32 func_8000B580(ALCSPlayer *seqp, u8 chan);           // alCSPGetChlProgram
extern u8 func_8000B610(ALCSPlayer *seqp, u8 chan);            // alCSPGetChlVol
extern void func_8000C8B0(ALCSPlayer *seqp);                   // alCSPPlay
extern void func_8000C8E0(ALCSPlayer *seqp, s32 ticks, u8 status, u8 byte1, u8 byte2); // alCSPSendMidi
extern void func_8000C940(ALCSPlayer *seqp, ALBank *b);        // alCSPSetBank
extern void func_8000C980(ALCSPlayer *seqp, u8 chan, u8 fxmix); // alCSPSetChlFXMix
extern void func_8000C9E0(ALCSPlayer *seqp, u8 chan, ALPan pan); // alCSPSetChlPan
extern void func_8000CA40(ALCSPlayer *seqp, u8 chan, u8 priority); // alCSPSetChlPriority
extern void func_8000CA90(ALCSPlayer *seqp, u8 chan, u8 prog); // alCSPSetChlProgram
extern void func_8000CAF0(ALCSPlayer *seqp, u8 chan, u8 vol);  // alCSPSetChlVol
extern void func_8000CB50(ALCSPlayer *seqp, ALCSeq *seq);      // alCSPSetSeq
extern void func_8000CB90(ALCSPlayer *seqp, s32 tempo);        // alCSPSetTempo
extern void func_8000CC00(ALCSPlayer *seqp, s16 vol);          // alCSPSetVol
extern void func_8000CC40(ALCSPlayer *seqp);                   // alCSPStop
extern s32 func_8000D44C(ALCSeq *seq);                         // alCSeqGetTicks

// boot segment: engine
extern void func_800019A8(void *iface);
extern void *func_80003520(s32 tag);
extern void func_80003760(s32 tag);
extern void *func_80003B64(s32 arg0);
extern void func_80001310(s32 clockId);                        // uvClkReset
extern f64 func_80001230(s32 clockId);                         // uvClkGetSec
extern s32 func_800016A4(s32 tag, s32 arg1);
extern s32 func_800023E0(s32 arg0);
extern s32 func_800025C8(s32 arg0, s32 *arg1, void **arg2, s32 tag, s32 arg4);
extern void func_80002484(s32 arg0);
extern void func_800026B0(void *dst, void *src, s32 size);
extern void *func_80002F6C(s32 size, s32 align);
extern void func_800031A8(void *ptr);
// Pilotwings 64's prototype (include/kernel/uv_memory.h): the u32 size makes the heap-size
// argument a conversion, which keeps the call's argument-register hint off the size's live range
extern s32 _uvMemAllocAlign8(u32 size);
extern void uvMemSet(void *dst, u8 value, u32 size);

typedef struct {
    s32 heapSize;
    void *heapBase;
    u16 maxVoices;
    u16 maxEvents;
    u16 maxChannels;
} MidiConfig;

// AMGR interface, only the slot used here
typedef struct {
    void (*unk00)(void);
    void (*unk04)(void);
    void (*unk08)(void);
    void (*unk0C)(void);
    void (*unk10)(void);
    void (*unk14)(void);
    void (*unk18)(void);
    void (*unk1C)(void);
    void (*unk20)(f32 *);
} AmgrInterface;

// interface table the loader allocates in front of the module
typedef struct {
    void *unk[37];
} MidiInterface;

static ALCSPlayer D_MIDI_B00000;
static ALHeap D_MIDI_B00080;
static ALSeqpConfig D_MIDI_B00090;
static ALBank *D_MIDI_B000AC;
static ALBankFile *D_MIDI_B000B0;
static ALSeqFile *D_MIDI_B000B4;
static u8 *D_MIDI_B000B8;
static ALCSeq D_MIDI_B000C0;
static MidiConfig *D_MIDI_B001B8;
static ALVoiceState *D_MIDI_B001BC;
static void *D_MIDI_B001C0;
static s32 D_MIDI_B001C4;
static u16 D_MIDI_B001C8;
static AmgrInterface *D_MIDI_B001CC;

ALCSPlayer *D_MIDI_D00000 = &D_MIDI_B00000;

void func_MIDI_003B4(void);
void func_MIDI_00454(s32 arg0);
void uvaSeqNew(s32 arg0);
void func_MIDI_006F4(void);
void func_MIDI_0077C(s32 ticks);
void uvaSeqSetTempo(f32 tempo);
f32 func_MIDI_00810(void);
s32 func_MIDI_00854(void);
f32 func_MIDI_00878(void);
s32 func_MIDI_008C0(void);
void uvaSeqSetVol(f32 vol);
void func_MIDI_00940(void);
f32 func_MIDI_009C0(u8 chan);
void func_MIDI_00A04(u8 chan, u8 priority);
void func_MIDI_00A38(u8 chan, u8 value);
f32 func_MIDI_00A84(u8 chan);
void func_MIDI_00AC8(u8 chan, u8 fxmix);
void func_MIDI_00AFC(u8 chan, u8 value);
f32 func_MIDI_00B48(u8 chan);
void func_MIDI_00B8C(u8 chan, s32 pan);
void func_MIDI_00BC0(u8 chan, s32 value);
f32 func_MIDI_00C0C(u8 chan);
void func_MIDI_00C3C(u8 chan, s32 prog);
void func_MIDI_00C70(u8 chan, s32 prog);
f32 func_MIDI_00CB8(u8 chan);
void func_MIDI_00CFC(u8 chan, u8 vol);
void func_MIDI_00D30(u8 chan, u8 value);
void func_MIDI_00D7C(u8 status, u8 byte1, u8 byte2);
void func_MIDI_00DC0(u8 chan, u8 key, u8 velocity);
void func_MIDI_00E10(u8 chan, u8 key, u8 velocity);
void func_MIDI_00E60(u8 *arg0, s32 arg1, s32 *arg2);
ALVoiceState *func_MIDI_00EC4(void);
void func_MIDI_00ED4(ALVoiceState **head, ALVoiceState **tail);
ALVoiceState *func_MIDI_00EF8(void);
void func_MIDI_00F04(u8 *arg0);
ALCSPlayer *func_MIDI_00FC8(void);
s16 func_MIDI_00FEC(void);

// Module entry: the interface table in the ROM's store order (a three-way interleave), then the
// sequence player configuration and its heap.
void func_MIDI_00000(MidiInterface *iface) {
    func_800019A8(iface);
    iface->unk[1] = func_MIDI_00454;
    iface->unk[2] = uvaSeqNew;
    iface->unk[3] = func_MIDI_006F4;
    iface->unk[4] = func_MIDI_0077C;
    iface->unk[5] = uvaSeqSetTempo;
    iface->unk[6] = func_MIDI_00810;
    iface->unk[7] = func_MIDI_00854;
    iface->unk[8] = func_MIDI_00878;
    iface->unk[9] = func_MIDI_008C0;
    iface->unk[0] = func_MIDI_003B4;
    iface->unk[10] = uvaSeqSetVol;
    iface->unk[20] = func_MIDI_00BC0;
    iface->unk[11] = func_MIDI_00940;
    iface->unk[30] = func_MIDI_00E60;
    iface->unk[21] = func_MIDI_00C0C;
    iface->unk[12] = func_MIDI_009C0;
    iface->unk[31] = func_MIDI_00EC4;
    iface->unk[22] = func_MIDI_00C3C;
    iface->unk[13] = func_MIDI_00A04;
    iface->unk[32] = func_MIDI_00ED4;
    iface->unk[23] = func_MIDI_00C70;
    iface->unk[14] = func_MIDI_00A38;
    iface->unk[33] = func_MIDI_00EF8;
    iface->unk[24] = func_MIDI_00CB8;
    iface->unk[15] = func_MIDI_00A84;
    iface->unk[34] = func_MIDI_00F04;
    iface->unk[25] = func_MIDI_00CFC;
    iface->unk[16] = func_MIDI_00AC8;
    iface->unk[35] = func_MIDI_00FC8;
    iface->unk[26] = func_MIDI_00D30;
    iface->unk[17] = func_MIDI_00AFC;
    iface->unk[36] = func_MIDI_00FEC;
    iface->unk[27] = func_MIDI_00D7C;
    iface->unk[18] = func_MIDI_00B48;
    iface->unk[28] = func_MIDI_00DC0;
    iface->unk[19] = func_MIDI_00B8C;
    iface->unk[29] = func_MIDI_00E10;

    D_MIDI_B001B8 = func_80003B64(3);
    if (D_MIDI_B001B8 == NULL) {
        D_MIDI_B00090.maxVoices = 16;
        D_MIDI_B00090.maxEvents = 256;
        D_MIDI_B00090.maxChannels = 16;
        D_MIDI_B001C4 = 0;
        D_MIDI_B001C0 = NULL;
    } else {
        if (D_MIDI_B001B8->maxVoices != 0) {
            D_MIDI_B00090.maxVoices = D_MIDI_B001B8->maxVoices;
        } else {
            D_MIDI_B00090.maxVoices = 16;
        }
        if (D_MIDI_B001B8->maxEvents != 0) {
            D_MIDI_B00090.maxEvents = D_MIDI_B001B8->maxEvents;
        } else {
            D_MIDI_B00090.maxEvents = 256;
        }
        if (D_MIDI_B001B8->maxChannels != 0) {
            D_MIDI_B00090.maxChannels = D_MIDI_B001B8->maxChannels;
        } else {
            D_MIDI_B00090.maxChannels = 16;
        }
        D_MIDI_B001C4 = D_MIDI_B001B8->heapSize;
        D_MIDI_B001C0 = D_MIDI_B001B8->heapBase;
    }
    if (D_MIDI_B001C4 == 0) {
        D_MIDI_B001C4 = D_MIDI_B00090.maxVoices * sizeof(ALVoiceState) + D_MIDI_B00090.maxEvents * sizeof(ALEventListItem) +
                        D_MIDI_B00090.maxChannels * sizeof(ALChanState) + 300;
    }
    if (D_MIDI_B001C0 == NULL) {
        D_MIDI_B001C8 |= 1;
        D_MIDI_B001C0 = (void *)_uvMemAllocAlign8(D_MIDI_B001C4);
    }
    uvMemSet(D_MIDI_B001C0, 0, D_MIDI_B001C4);
    alHeapInit(&D_MIDI_B00080, D_MIDI_B001C0, D_MIDI_B001C4);
    D_MIDI_B00090.heap = &D_MIDI_B00080;
    alCSPNew(D_MIDI_D00000, &D_MIDI_B00090);
    D_MIDI_B001BC = D_MIDI_D00000->vFreeList;
    D_MIDI_B001CC = func_80003520('AMGR');
}

void func_MIDI_003B4(void) {
    if (func_8000B630(D_MIDI_D00000) != 0) {
        func_MIDI_00940();
    }
    alCSPDelete(D_MIDI_D00000);
    if (D_MIDI_B001C8 & 1) {
        func_800031A8(D_MIDI_B001C0);
    }
    if (D_MIDI_B001C8 & 2) {
        func_800031A8(D_MIDI_B000B0);
        func_800031A8(D_MIDI_B000B4);
        func_800031A8(D_MIDI_B000B8);
    }
    func_80003760('AMGR');
}

void func_MIDI_00454(s32 arg0) {
    u8 *ctl;
    u8 *tbl;
    s32 ctlSize;
    s32 file;
    ALSeqFile header;
    u32 size; // u32: an s32 size loads the count into a0 instead of v0
    s32 i;
    s32 maxLen;
    u8 *seqs;

    file = func_800023E0(func_800016A4('UVMB', arg0));
    func_800025C8(file, &ctlSize, (void **)&ctl, '.CTL', 0);
    func_800025C8(file, NULL, (void **)&tbl, '.TBL', 0);
    func_80002484(file);
    D_MIDI_B001C8 |= 2;
    D_MIDI_B000B0 = func_80002F6C(ctlSize, 0x10);
    func_800026B0(D_MIDI_B000B0, ctl, ctlSize);
    alBnkfNew(D_MIDI_B000B0, tbl);
    D_MIDI_B000AC = D_MIDI_B000B0->bankArray[0];
    func_8000C940(D_MIDI_D00000, D_MIDI_B000AC);

    file = func_800023E0(func_800016A4('UVMS', 0));
    func_800025C8(file, NULL, (void **)&seqs, 'SEQS', 0);
    func_80002484(file);
    func_800026B0(&header, seqs, 4);
    size = header.seqCount * sizeof(ALSeqData) + 4;
    D_MIDI_B000B4 = func_80002F6C(size, 0x10);
    func_800026B0(D_MIDI_B000B4, seqs, size);
    alSeqFileNew(D_MIDI_B000B4, seqs);

    maxLen = 0;
    for (i = 0; i < D_MIDI_B000B4->seqCount; i++) {
        if (D_MIDI_B000B4->seqArray[i].len >= maxLen) {
            maxLen = D_MIDI_B000B4->seqArray[i].len;
        }
    }
    if (maxLen & 1) {
        maxLen++;
    }
    D_MIDI_B000B8 = func_80002F6C(maxLen, 0x10);
}

// Pilotwings 64 uvaSeqNew
void uvaSeqNew(s32 arg0) {
    s32 seq_count;
    s32 seq_align;

    seq_count = D_MIDI_B000B4->seqArray[arg0].len;
    seq_align = seq_count;
    if (seq_count & 1) {
        seq_align = seq_count + 1;
    }

    if (func_8000B630(D_MIDI_D00000) != 0) {
        func_MIDI_00940();
    }
    func_800026B0(D_MIDI_B000B8, D_MIDI_B000B4->seqArray[arg0].offset, seq_align);
    alCSeqNew(&D_MIDI_B000C0, D_MIDI_B000B8);
    func_8000C940(D_MIDI_D00000, D_MIDI_B000AC);
    func_8000CB50(D_MIDI_D00000, &D_MIDI_B000C0);
}

void func_MIDI_006F4(void) {
    f32 vol;

    D_MIDI_B001CC->unk20(&vol);
    if (func_8000B630(D_MIDI_D00000) != 0) {
        func_MIDI_00940();
    }
    func_8000C8B0(D_MIDI_D00000);
    func_8000CC00(D_MIDI_D00000, (s16)(vol * 32767.0f));
}

void func_MIDI_0077C(s32 ticks) {
    ALCSeqMarker marker;

    alCSeqNewMarker(&D_MIDI_B000C0, &marker, ticks);
    alCSeqSetLoc(&D_MIDI_B000C0, &marker);
}

// Pilotwings 64 uvaSeqSetTempo
void uvaSeqSetTempo(f32 tempo) {
    if (func_8000B630(D_MIDI_D00000) != 0) {
        func_8000CB90(D_MIDI_D00000, (s32)(60000000.0 / (f64)tempo));
    }
}

f32 func_MIDI_00810(void) {
    s32 tempo = alCSPGetTempo(D_MIDI_D00000);

    if (tempo == 0) {
        return 0.0f;
    }
    return 6e7f / tempo;
}

s32 func_MIDI_00854(void) {
    return func_8000D44C(&D_MIDI_B000C0);
}

f32 func_MIDI_00878(void) {
    s32 ticks = func_8000D44C(&D_MIDI_B000C0);

    return alCSeqTicksToSec(&D_MIDI_B000C0, ticks, alCSPGetTempo(D_MIDI_D00000));
}

s32 func_MIDI_008C0(void) {
    return func_8000B630(D_MIDI_D00000);
}

// Pilotwings 64 uvaSeqSetVol
void uvaSeqSetVol(f32 vol) {
    if (func_8000B630(D_MIDI_D00000) != 0) {
        func_8000CC00(D_MIDI_D00000, (s16)(vol * 32767.0f));
    }
}

// Pilotwings 64 uvaSeqStop, without the debug print
void func_MIDI_00940(void) {
    func_8000CC40(D_MIDI_D00000);
    func_80001310(0x6A);
    while (func_8000B630(D_MIDI_D00000)) {
        if (func_80001230(0x6A) > 2.0) {
            return;
        }
    }
}

f32 func_MIDI_009C0(u8 chan) {
    return func_8000B560(D_MIDI_D00000, chan);
}

void func_MIDI_00A04(u8 chan, u8 priority) {
    func_8000CA40(D_MIDI_D00000, chan, priority);
}

void func_MIDI_00A38(u8 chan, u8 value) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0xB0, 0x10, value);
}

f32 func_MIDI_00A84(u8 chan) {
    return func_8000B520(D_MIDI_D00000, chan);
}

void func_MIDI_00AC8(u8 chan, u8 fxmix) {
    func_8000C980(D_MIDI_D00000, chan, fxmix);
}

void func_MIDI_00AFC(u8 chan, u8 value) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0xB0, 0x5B, value);
}

f32 func_MIDI_00B48(u8 chan) {
    return func_8000B540(D_MIDI_D00000, chan);
}

void func_MIDI_00B8C(u8 chan, s32 pan) {
    func_8000C9E0(D_MIDI_D00000, chan, pan);
}

void func_MIDI_00BC0(u8 chan, s32 value) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0xB0, 0xA, value);
}

f32 func_MIDI_00C0C(u8 chan) {
    return func_8000B580(D_MIDI_D00000, chan);
}

void func_MIDI_00C3C(u8 chan, s32 prog) {
    func_8000CA90(D_MIDI_D00000, chan, prog);
}

void func_MIDI_00C70(u8 chan, s32 prog) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0xC0, prog, 0);
}

f32 func_MIDI_00CB8(u8 chan) {
    return func_8000B610(D_MIDI_D00000, chan);
}

void func_MIDI_00CFC(u8 chan, u8 vol) {
    func_8000CAF0(D_MIDI_D00000, chan, vol);
}

void func_MIDI_00D30(u8 chan, u8 value) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0xB0, 7, value);
}

void func_MIDI_00D7C(u8 status, u8 byte1, u8 byte2) {
    func_8000C8E0(D_MIDI_D00000, 0, status, byte1, byte2);
}

void func_MIDI_00DC0(u8 chan, u8 key, u8 velocity) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0x90, key, velocity);
}

void func_MIDI_00E10(u8 chan, u8 key, u8 velocity) {
    func_8000C8E0(D_MIDI_D00000, 0, chan + 0x80, key, velocity);
}

void func_MIDI_00E60(u8 *arg0, s32 arg1, s32 *arg2) {
    s32 i;
    ALVoiceState *vs;

    vs = D_MIDI_D00000->vAllocHead;
    i = 0;
    while (vs != NULL && vs != D_MIDI_D00000->vAllocTail) {
        if (i < arg1) {
            arg0[i] = vs->envPhase;
        }
        vs = vs->next;
        i++;
    }
    *arg2 = i;
}

ALVoiceState *func_MIDI_00EC4(void) {
    return D_MIDI_D00000->vFreeList;
}

void func_MIDI_00ED4(ALVoiceState **head, ALVoiceState **tail) {
    *head = D_MIDI_D00000->vAllocHead;
    *tail = D_MIDI_D00000->vAllocTail;
}

ALVoiceState *func_MIDI_00EF8(void) {
    return D_MIDI_B001BC;
}

void func_MIDI_00F04(u8 *arg0) {
    ALVoiceState *base = D_MIDI_B001BC;
    ALVoiceState *tail;
    ALVoiceState *vs;
    s32 i;

    for (i = 0; i < D_MIDI_B00090.maxVoices; i++) {
        arg0[i] = 0xFF;
    }
    tail = D_MIDI_D00000->vAllocTail;
    for (vs = D_MIDI_D00000->vAllocHead; vs != tail && vs != NULL; vs = vs->next) {
        i = ((u32)base - (u32)vs) / sizeof(ALVoiceState);
        if (i < 0) {
            i = -i;
        }
        if (i < D_MIDI_B00090.maxVoices) {
            arg0[i] = vs->envPhase;
        }
    }
}

ALCSPlayer *func_MIDI_00FC8(void) {
    if (D_MIDI_D00000 != NULL) {
        return D_MIDI_D00000;
    }
    return NULL;
}

s16 func_MIDI_00FEC(void) {
    return D_MIDI_B000B4->seqCount;
}

// module descriptor: interface size, then the entry
struct {
    u16 ifaceSize;
    u16 unk2;
    void (*entry)(MidiInterface *);
    s32 unk8;
} D_MIDI_D00004 = { 0x94, 0, func_MIDI_00000, 0 };

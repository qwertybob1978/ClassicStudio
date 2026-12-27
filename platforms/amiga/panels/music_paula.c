/*
 * The Amiga side of the Tracker and Tune Deck: the sound driver of the Panels music engine on
 * Paula, and the list of the *.CTS songs on the boot disk. The sequencer (dosplayer.c) says on
 * every tick what each track of the song does; Paula has four channels, so channel c plays the
 * loudest of the tracks c, c + 4, c + 8 and c + 12. A track with a sample plays it (from a copy in
 * chip memory); the other instruments play one cycle of their wave form.
 */
#include <exec/memory.h>
#include <devices/audio.h>
#include <dos/dos.h>
#include <hardware/custom.h>
#include <hardware/dmabits.h>
#include <hardware/intbits.h>
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <proto/alib.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <string.h>

#include "dosaudio.h"

extern struct Custom custom;
extern void dwm_sound_initialize(void);
extern void dwm_sound_shutdown(void);
extern void dwm_music_vblank(unsigned hz);

#define CHANNELS 4
#define PAULA_CLOCK 3546895UL
#define WAVE_BYTES 32
#define NOISE_BYTES 256

/* The globals the engine reports, which the DOS drivers count in their interrupts. */
unsigned long played_samples, mixed_samples, underruns;
volatile unsigned long irq_count;

static struct MsgPort *port;
static struct IOAudio *request;
static int open_device;
static struct Interrupt vblank;
static int vblank_added;
static signed char *waves; /* four wave forms of 32 bytes, 256 of noise, 2 of silence */
static struct {
    const signed char __far *from;
    signed char *chip;
    unsigned long size;
} copies[SONG_MAX_INSTRUMENTS];
static struct {
    unsigned char track, instrument, on;
    signed char *loop;
    unsigned short loop_words;
    unsigned char reload;
} voices[CHANNELS];

/* The chip memory copy of a sample. The tick runs in an interrupt, where nothing may be allocated:
 * copy_samples makes the copies before the song starts. */
static const signed char *chip_sample(const Instrument *ins)
{
    int i;
    for (i = 0; i < SONG_MAX_INSTRUMENTS; ++i) {
        if (copies[i].from == ins->sample && copies[i].size == ins->length) {
            return copies[i].chip;
        }
    }
    return NULL;
}

static void copy_samples(void)
{
    int i, free_slot = 0;
    for (i = 0; i < SONG_MAX_INSTRUMENTS; ++i) {
        const Instrument *ins = instrument_at(i);
        if (ins->sample == NULL || ins->length <= 2u || chip_sample(ins) != NULL) {
            continue;
        }
        copies[free_slot].chip = AllocMem(ins->length, MEMF_CHIP);
        if (copies[free_slot].chip == NULL) {
            continue;
        }
        CopyMem((APTR)ins->sample, copies[free_slot].chip, ins->length);
        copies[free_slot].from = ins->sample;
        copies[free_slot].size = ins->length;
        ++free_slot;
    }
}

/* A few raster lines: Paula needs them to notice that a channel's DMA was switched off. */
static void settle(void)
{
    unsigned char line = *(volatile unsigned char *)0xDFF006;
    int lines = 3;
    while (lines) {
        unsigned char now = *(volatile unsigned char *)0xDFF006;
        if (now != line) {
            line = now;
            --lines;
        }
    }
}

static void silence(int c)
{
    custom.aud[c].ac_vol = 0;
    custom.dmacon = (UWORD)(DMAF_AUD0 << c);
    voices[c].on = 0;
    voices[c].reload = 0;
}

static unsigned short period_of(unsigned long rate)
{
    unsigned long period = PAULA_CLOCK / (rate ? rate : 1UL);
    if (period < 124UL) {
        period = 124UL;
    }
    if (period > 65535UL) {
        period = 65535UL;
    }
    return (unsigned short)period;
}

static void paula_tick(const VoiceTick *v, int count)
{
    int c, t, best;
    for (c = 0; c < CHANNELS; ++c) {
        const Instrument *ins;
        unsigned long hz; /* 24.8 */
        int sampled, start;

        if (voices[c].reload) { /* the sample runs: what follows it is its loop, or silence */
            custom.aud[c].ac_ptr = (UWORD *)voices[c].loop;
            custom.aud[c].ac_len = voices[c].loop_words;
            voices[c].reload = 0;
        }
        best = -1;
        for (t = c; t < count; t += CHANNELS) {
            if (v[t].gate || v[t].level) {
                if (best < 0 || v[t].level > v[best].level) {
                    best = t;
                }
            }
        }
        if (best < 0 || !v[best].level) {
            if (voices[c].on) {
                silence(c);
            }
            continue;
        }
        ins = instrument_at(v[best].instrument);
        hz = note_frequency(v[best].pitch);
        sampled = ins->sample != NULL && ins->length > 2u && ins->samples_per_cycle != 0;
        start = !voices[c].on || v[best].trigger || voices[c].track != best ||
                voices[c].instrument != v[best].instrument;
        custom.aud[c].ac_per = period_of(
            sampled ? (unsigned long)(((unsigned long long)hz * ins->samples_per_cycle) >> 16)
                    : (hz * WAVE_BYTES) >> 8);
        custom.aud[c].ac_vol = v[best].level > 64 ? 64 : v[best].level;
        if (!start) {
            continue;
        }

        custom.dmacon = (UWORD)(DMAF_AUD0 << c);
        settle();
        voices[c].reload = 0;
        if (sampled) {
            const signed char *chip = chip_sample(ins);
            if (chip == NULL) {
                silence(c);
                continue;
            }
            custom.aud[c].ac_ptr = (UWORD *)chip;
            custom.aud[c].ac_len = (UWORD)(ins->length / 2u);
            if (ins->loop_length > 2u) {
                voices[c].loop = (signed char *)chip + (ins->loop_start & ~1u);
                voices[c].loop_words = (unsigned short)(ins->loop_length / 2u);
            } else {
                voices[c].loop = waves + 4 * WAVE_BYTES + NOISE_BYTES;
                voices[c].loop_words = 1;
            }
            voices[c].reload = 1;
        } else if (ins->wave == WAVE_NOISE) {
            custom.aud[c].ac_ptr = (UWORD *)(waves + 4 * WAVE_BYTES);
            custom.aud[c].ac_len = NOISE_BYTES / 2;
        } else {
            int shape = ins->wave == WAVE_PULSE      ? 0
                        : ins->wave == WAVE_TRIANGLE ? 1
                        : ins->wave == WAVE_SAW      ? 2
                                                     : 3;
            custom.aud[c].ac_ptr = (UWORD *)(waves + shape * WAVE_BYTES);
            custom.aud[c].ac_len = WAVE_BYTES / 2;
        }
        custom.dmacon = (UWORD)(DMAF_SETCLR | (DMAF_AUD0 << c));
        voices[c].on = 1;
        voices[c].track = (unsigned char)best;
        voices[c].instrument = v[best].instrument;
    }
}

static void make_waves(void)
{
    static const signed char sine[8] = {0, 19, 38, 56, 71, 83, 92, 98};
    unsigned seed = 12345;
    int i;
    for (i = 0; i < WAVE_BYTES; ++i) {
        int half = i & 15, quarter = half < 8 ? half : 16 - half;
        int s = quarter == 8 ? 100 : sine[quarter];
        waves[i] = (signed char)(i < 16 ? 70 : -70);
        waves[WAVE_BYTES + i] = (signed char)(i < 8    ? i * 12
                                              : i < 24 ? (16 - i) * 12
                                                       : (i - 32) * 12);
        waves[2 * WAVE_BYTES + i] = (signed char)(i * 6 - 93);
        waves[3 * WAVE_BYTES + i] = (signed char)(i < 16 ? s : -s);
    }
    for (i = 0; i < NOISE_BYTES; ++i) {
        seed = seed * 25173u + 13849u;
        waves[4 * WAVE_BYTES + i] = (signed char)((int)((seed >> 8) & 0x7F) - 64);
    }
}

#define WAVE_MEMORY (4 * WAVE_BYTES + NOISE_BYTES + 2)

static void paula_stop(void)
{
    int i;
    if (vblank_added) {
        RemIntServer(INTB_VERTB, &vblank);
        vblank_added = 0;
    }
    if (open_device) {
        for (i = 0; i < CHANNELS; ++i) {
            silence(i);
        }
        CloseDevice((struct IORequest *)request);
        open_device = 0;
        dwm_sound_initialize(); /* the desktop's own beeps get their channels back */
    }
    if (request != NULL) {
        DeleteExtIO((struct IORequest *)request);
        request = NULL;
    }
    if (port != NULL) {
        DeletePort(port);
        port = NULL;
    }
    if (waves != NULL) {
        FreeMem(waves, WAVE_MEMORY);
        waves = NULL;
    }
    for (i = 0; i < SONG_MAX_INSTRUMENTS; ++i) {
        if (copies[i].chip != NULL) {
            FreeMem(copies[i].chip, copies[i].size);
        }
        copies[i].chip = NULL;
        copies[i].from = NULL;
        copies[i].size = 0;
    }
}

static ULONG on_vblank(void)
{
    dwm_music_vblank(SysBase->VBlankFrequency);
    return 0; /* and the zero flag: the next server runs too */
}

static int paula_start(void)
{
    static UBYTE all_channels[] = {15};

    dwm_sound_shutdown(); /* the desktop's beeps let go of their two channels */
    waves = AllocMem(WAVE_MEMORY, MEMF_CHIP | MEMF_CLEAR);
    port = CreatePort(NULL, 0);
    request = port != NULL ? (struct IOAudio *)CreateExtIO(port, sizeof *request) : NULL;
    if (waves == NULL || request == NULL) {
        goto failed;
    }
    request->ioa_Request.io_Message.mn_Node.ln_Pri = 90;
    request->ioa_Data = all_channels;
    request->ioa_Length = sizeof all_channels;
    if (OpenDevice("audio.device", 0, (struct IORequest *)request, 0) != 0) {
        goto failed;
    }
    open_device = 1;
    make_waves();
    memset(voices, 0, sizeof voices);
    strcpy(driver_info, "Paula, four channels");
    copy_samples();
    vblank.is_Node.ln_Type = NT_INTERRUPT;
    vblank.is_Node.ln_Pri = 0;
    vblank.is_Node.ln_Name = (char *)"Panels music";
    vblank.is_Code = (void (*)())on_vblank;
    AddIntServer(INTB_VERTB, &vblank);
    vblank_added = 1;
    return 1;

failed:
    paula_stop();
    dwm_sound_initialize();
    return 0;
}

Driver synth_drivers[] = {
    {"paula", "Paula", CHANNELS, 0, paula_start, paula_tick, NULL, paula_stop}};
Driver pcm_drivers[] = {{"none", "none", 0, 1, NULL, NULL, NULL, NULL}};
int synth_driver_count = 1, pcm_driver_count = 0;

/* No card of this machine shares a device with the desktop's beeps in a way it has to be told
 * about. */
void dwm_sound_claim(int devices)
{
    (void)devices;
}

/* The *.CTS files of the disk the program started from (its current directory). */
void amiga_find_songs(void (*add)(const char *name))
{
    static struct FileInfoBlock info __attribute__((aligned(4)));
    BPTR lock = Lock((STRPTR) "", ACCESS_READ);
    if (!lock) {
        return;
    }
    if (Examine(lock, &info)) {
        while (ExNext(lock, &info)) {
            const char *name = (const char *)info.fib_FileName;
            size_t length = strlen(name);
            if (info.fib_DirEntryType < 0 && length > 4 && length < 13 &&
                (name[length - 4] == '.') && (name[length - 3] & 0xDF) == 'C' &&
                (name[length - 2] & 0xDF) == 'T' && (name[length - 1] & 0xDF) == 'S') {
                add(name);
            }
        }
    }
    UnLock(lock);
}

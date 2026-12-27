/* The music engine of the ST Panels (see st_music.h): sequencer on MFP Timer A, YM2149 voice allocation, song files. */
#include <mint/osbind.h>
#include <stdio.h>
#include <string.h>
#include <gem.h>

#include "st_music.h"
#include "song_data.h"

#define TIMER_A_HZ 12288L               /* 2.4576 MHz / 200 */
#define MFP_TIMER_A 13
#define YM_SELECT (*(volatile unsigned char *)0xFFFF8800L)
#define YM_DATA (*(volatile unsigned char *)0xFFFF8802L)
#define MFP_ISRA (*(volatile unsigned char *)0xFFFFFA0FL)
#define CONTERM (*(volatile unsigned char *)0x484L)

/* The names sequencer.c and songfile.c expect from their program. */
Options options;
char driver_info[64] = "YM2149";

static volatile int state, locked;
static int current = -1, volume = 56, repeat, count, timer_on;
static char files[MUSIC_MAX_SONGS][14];
static char titles[MUSIC_MAX_SONGS][41];
static char folder[128];
static const char *message = "";
static unsigned long started_ticks, last_position;
static int position_valid;
static volatile signed char channel_track[3] = { -1, -1, -1 };
static volatile unsigned long interrupts;
static unsigned char old_conterm;

/* ---- the YM2149 ---- */

static void ym_write(unsigned char reg, unsigned char value)
{
    YM_SELECT = reg;
    YM_DATA = value;
}

/* 0..64 of the sequencer to the chip's volume, about 3 dB a step. */
static unsigned char ym_volume(int level)
{
    static const unsigned char at[15] = { 1, 2, 3, 4, 5, 7, 9, 11, 14, 18, 22, 27, 34, 45, 55 };
    int i = 0;
    while (i < 15 && level >= at[i]) ++i;
    return (unsigned char)i;
}

static unsigned int ym_period(int pitch)
{
    unsigned long frequency = note_frequency(pitch);          /* Hz * 256 */
    unsigned long period = frequency ? 32000000UL / frequency : 4095;
    return (unsigned int)(period > 4095 ? 4095 : period < 1 ? 1 : period);
}

/* Gives the three channels to what sounds now. */
static void voices(void)
{
    int melody[3] = { -1, -1, -1 }, drum = -1, wanted, i, c, k, bass = -1, tracks = SONG_TRACKS;
    unsigned char mixer = 0x3F, level[3] = { 0, 0, 0 };
    unsigned int noise_period = 12;

    for (i = 0; i < tracks; ++i) {
        const VoiceTick *v = &voice_tick[i];
        const Instrument *ins = instrument_at(v->instrument);
        if (!v->level) continue;
        if (ins->wave == WAVE_NOISE) {
            if (drum < 0 || v->level > voice_tick[drum].level) drum = i;
        } else if (bass < 0 || v->pitch < voice_tick[bass].pitch) {
            bass = i;
        }
    }
    wanted = drum < 0 ? 3 : 2;
    k = 0;
    if (bass >= 0) melody[k++] = bass;
    while (k < wanted) {
        int best = -1, best_score = -1;
        for (i = 0; i < tracks; ++i) {
            const VoiceTick *v = &voice_tick[i];
            int score;
            if (!v->level || instrument_at(v->instrument)->wave == WAVE_NOISE) continue;
            if (i == melody[0] || i == melody[1] || i == melody[2]) continue;
            score = v->level * 4 + v->pitch / 32;
            if (i == channel_track[0] || i == channel_track[1] || i == channel_track[2]) score += 12;   /* stays */
            if (score > best_score) { best_score = score; best = i; }
        }
        if (best < 0) break;
        melody[k++] = best;
    }

    /* A track keeps its channel while it sounds; the others fill the free ones. Channel C is the drum's. */
    {
        int place[3] = { -1, -1, -1 };
        for (i = 0; i < k; ++i)
            for (c = 0; c < wanted; ++c)
                if (channel_track[c] == melody[i] && place[c] < 0) { place[c] = melody[i]; melody[i] = -1; break; }
        for (i = 0; i < k; ++i) {
            if (melody[i] < 0) continue;
            for (c = 0; c < wanted; ++c)
                if (place[c] < 0) { place[c] = melody[i]; break; }
        }
        for (c = 0; c < 3; ++c) channel_track[c] = (signed char)place[c];
    }

    for (c = 0; c < 3; ++c) {
        int t = channel_track[c];
        if (t < 0) continue;
        {
            unsigned int period = ym_period(voice_tick[t].pitch);
            ym_write((unsigned char)(c * 2), (unsigned char)period);
            ym_write((unsigned char)(c * 2 + 1), (unsigned char)(period >> 8));
            mixer &= (unsigned char)~(1 << c);
            level[c] = ym_volume(voice_tick[t].level);
        }
    }
    if (drum >= 0) {
        const Instrument *ins = instrument_at(voice_tick[drum].instrument);
        int pitch = voice_tick[drum].pitch / 16;
        if (ins->name[0] == 'H' || pitch >= 66) noise_period = 2;                 /* hi-hat */
        else if (ins->name[0] == 'K' || pitch < 44) noise_period = 31;            /* kick */
        ym_write(6, (unsigned char)noise_period);
        mixer &= (unsigned char)~0x20;                                             /* noise on channel C */
        level[2] = ym_volume(voice_tick[drum].level);
        channel_track[2] = (signed char)drum;
    }
    ym_write(7, (unsigned char)(mixer | 0xC0));             /* both ports stay outputs: the floppy uses port A */
    for (c = 0; c < 3; ++c) ym_write((unsigned char)(8 + c), level[c]);
}

static void silence(void)
{
    int c;
    for (c = 0; c < 3; ++c) {
        Giaccess(0, (8 + c) | 0x80);
        channel_track[c] = -1;
    }
    Giaccess(0xFF, 7 | 0x80);
}

/* ---- Timer A ---- */

static void __attribute__((interrupt_handler)) timer_a(void)
{
    ++interrupts;
    if (!locked && state == MUSIC_PLAYING) {
        seq_tick();
        voices();
    }
    MFP_ISRA = 0xDF;                    /* end of interrupt for Timer A */
}

static long click_off(void)
{
    old_conterm = CONTERM;
    CONTERM = (unsigned char)(old_conterm & ~1);
    return 0;
}

static long click_back(void)
{
    CONTERM = old_conterm;
    return 0;
}

static void timer_start_at(int hz)
{
    long data = (TIMER_A_HZ + hz / 2) / hz;
    if (data > 256) data = 256;
    if (timer_on) Jdisint(MFP_TIMER_A);
    Xbtimer(0, 7, (short)(data & 0xFF), timer_a);       /* /200 */
    if (!timer_on) (void)Supexec(click_off);           /* the key click would disturb the chip */
    timer_on = 1;
}

static void timer_end(void)
{
    if (!timer_on) return;
    Jdisint(MFP_TIMER_A);
    Xbtimer(0, 0, 0, timer_a);
    (void)Supexec(click_back);
    timer_on = 0;
}

/* ---- the songs ---- */

static void song_path(const char *name, char *path)
{
    strcpy(path, folder);
    strcat(path, name);
}

void music_start(void)
{
    static _DTA dta;
    static char command[132], tail[130], path[160], title[41];
    void *old_dta = (void *)Fgetdta();
    char *slash;
    long result;
    int i, j;

    folder[0] = 0;
    if (shel_read(command, tail) && (slash = strrchr(command, '\\')) != 0 && slash - command < (int)sizeof folder - 16) {
        memcpy(folder, command, (size_t)(slash - command + 1));
        folder[slash - command + 1] = 0;
    }
    count = 0;
    for (;;) {
        Fsetdta(&dta);
        song_path("*.CTS", path);
        for (result = Fsfirst(path, 0); result == 0 && count < MUSIC_MAX_SONGS; result = Fsnext()) {
            song_path(dta.dta_name, path);
            if (!song_title_of(path, title)) continue;
            Fsetdta(&dta);
            for (i = 0; i < count && strcmp(titles[i], title) <= 0; ++i) { }        /* in the order of the titles */
            for (j = count; j > i; --j) {
                strcpy(titles[j], titles[j - 1]);
                strcpy(files[j], files[j - 1]);
            }
            strcpy(titles[i], title);
            strncpy(files[i], dta.dta_name, sizeof files[0] - 1);
            ++count;
        }
        if (count || !folder[0]) break;
        folder[0] = 0;                  /* nothing beside the program: the current folder */
    }
    Fsetdta(old_dta);
    if (!count) message = "No *.CTS songs next to the program";
}

int music_count(void) { return count; }
const char *music_title(int index) { return index >= 0 && index < count ? titles[index] : ""; }
int music_current(void) { return current; }
int music_state(void) { return state; }
int music_volume(void) { return volume; }
int music_repeat(void) { return repeat; }
void music_set_repeat(int on) { repeat = on != 0; }
const char *music_message(void) { return message; }

int music_voice(int track)
{
    int c;
    for (c = 0; c < 3; ++c)
        if (state == MUSIC_PLAYING && channel_track[c] == track) return c;
    return -1;
}

/* ---- commands: the interrupt stands aside while the song or the sequencer changes ---- */

void music_stop(void)
{
    locked = 1;
    state = MUSIC_STOPPED;
    silence();
    if (current >= 0) seq_reset(0);
    position_valid = 0;
    locked = 0;
    timer_end();
}

void music_quit(void)
{
    music_stop();
}

int music_load(int index)
{
    static char path[160];
    int ok;
    if (index < 0 || index >= count) return 0;
    music_stop();
    locked = 1;
    message = "";
    song_path(files[index], path);
    ok = song_load(path);
    current = ok ? index : -1;
    if (!ok) message = "Song not loaded: out of memory?";
    memset(song_state.muted, 0, sizeof song_state.muted);
    seq_reset(0);
    position_valid = 0;
    locked = 0;
    return ok;
}

int music_play(void)
{
    if (state == MUSIC_PLAYING) return 1;
    if (state == MUSIC_PAUSED) { music_pause(); return 1; }
    if (current < 0 && !music_load(0)) return 0;
    locked = 1;
    song_state.paused = 0;
    seq_reset(0);
    seq_volume = (unsigned char)volume;
    state = MUSIC_PLAYING;
    started_ticks = 0;
    position_valid = 0;
    locked = 0;
    timer_start_at(SONG_HZ);
    return 1;
}

void music_pause(void)
{
    if (state == MUSIC_STOPPED) return;
    locked = 1;
    if (state == MUSIC_PAUSED) {
        state = MUSIC_PLAYING;
    } else {
        state = MUSIC_PAUSED;
        silence();
    }
    locked = 0;
}

void music_step(int delta)
{
    int playing = state == MUSIC_PLAYING, next;
    if (!count) return;
    next = current < 0 ? 0 : (current + delta + count) % count;
    if (music_load(next) && playing) (void)music_play();
}

void music_seek(int order)
{
    if (current < 0) return;
    locked = 1;
    seq_reset(order);
    position_valid = 0;
    locked = 0;
}

void music_toggle_mute(int track)
{
    if (current >= 0 && track >= 0 && track < SONG_TRACKS) song_state.muted[track] ^= 1;
}

void music_set_volume(int value)
{
    volume = value < 0 ? 0 : value > 64 ? 64 : value;
    seq_volume = (unsigned char)volume;
}

unsigned long music_view(SongState *view)
{
    unsigned long position;
    locked = 1;
    *view = song_state;
    locked = 0;
    /* Songs loop for ever: going back to an earlier order is the end, and the list goes on. */
    if (state == MUSIC_PLAYING && view->ticks) {
        position = (unsigned long)view->order * 256UL + (unsigned)view->row;
        if (position_valid && (SONG_ORDERS > 1 ? (position >> 8) < (last_position >> 8) : position < last_position)) {
            position_valid = 0;
            if (repeat) {
                started_ticks = view->ticks;
            } else {
                music_step(1);
                *view = song_state;
            }
        } else {
            last_position = position;
            position_valid = 1;
        }
    }
    return view->ticks;
}

unsigned long music_seconds(void)
{
    if (state == MUSIC_STOPPED || current < 0 || song_state.ticks < started_ticks) return 0;
    return (song_state.ticks - started_ticks) / (unsigned)SONG_HZ;
}

int music_rows(int pattern)
{
    return current >= 0 && pattern >= 0 && pattern < song.patterns ? song_pattern_rows[pattern] : 0;
}

const unsigned char *music_cell(int pattern, int row, int track)
{
    if (row < 0 || row >= music_rows(pattern) || track < 0 || track >= SONG_TRACKS) return 0;
    return song_patterns[pattern] + ((unsigned)row * SONG_TRACKS + track) * 5;
}

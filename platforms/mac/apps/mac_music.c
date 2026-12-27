/*
 * The music engine (see mac_music.h). The mixer is that of the DOS tracker's digital cards (dospcm.c) written for the
 * 68000: volume by table instead of multiplying, the loudest voices only. Its output is 8-bit mono at 22254.5 Hz, the
 * rate of the Macintosh's own sound hardware. A 68020 or later mixes 8 voices in 16 bits at 11127 Hz (each sample
 * written twice). A plain 68000 has about a third of that time to spare: it mixes 4 voices straight into bytes at
 * 5563 Hz (each sample written four times), with the volume tables made so that four voices never need clipping.
 *
 * The mixer runs at application level and fills a ring of blocks. How the ring is played without a gap depends on the
 * machine (buffers queued one by one with bufferCmd left a gap between them on a Macintosh Plus):
 *  - 68020 and later: SndPlayDoubleBuffer; its callback, at interrupt time, only copies the next block of the ring;
 *  - 68000 (Plus, SE): the Sound Manager there does not play double buffers, so the ring is one looped sound, and the
 *    place being played follows from the tick count (370 bytes a tick, the machine's own sound rate).
 */
#include "mac_music.h"
#include "mac_songio.h"
#include "song_data.h"

#undef getc
#undef FILE
#undef fopen
#undef fread
#undef fclose

#include <Events.h>
#include <MacMemory.h>
#include <Resources.h>
#include <Sound.h>
#include <string.h>

#define BUFFERS 8
#define BUFFER_FRAMES 740          /* mixed frames a block: a whole number of the hardware's 370-byte frames */
#define OUTPUT_RATE 22254
#define SOUND_RATE 0x56EE8BA3L     /* 22254.54545 Hz as Fixed */

/* The names dosaudio.h expects from a program. */
Options options;
char driver_info[64];

typedef struct MixVoice {
    const signed char *sample;
    unsigned long pos, step, end, loop;          /* 16.16 */
    unsigned char level, audible;
    int pitch;                                   /* what the step was worked out from */
    unsigned char instrument;
} MixVoice;

static int looped;                               /* the 68000's way of mixing and playing */
static MixVoice voices[TRACKS];
static short volume_table[65][256];
static short mixbuf[BUFFER_FRAMES];
static unsigned char byte_table[65][256];        /* the 68000's: a voice is 0..63 around 32 */
static unsigned char bytebuf[BUFFER_FRAMES];
static unsigned long four[256];                  /* a byte four times over */
/* SndPlayDoubleBuffer with the sound dispatcher's selector written here (0x00200008): the declaration in the
 * Multiversal Interfaces that Retro68 ships has another one. */
pascal OSErr PlayStream(SndChannelPtr channel, SndDoubleBufferHeaderPtr header)
    M68K_INLINE(0x203C, 0x0020, 0x0008, 0xA800);

/* What the interrupt sees: the ring of mixed blocks and how far it has been filled and played. */
typedef struct Ring {
    unsigned char *block[BUFFERS];
    long size;                                   /* bytes a block */
    volatile unsigned long filled, taken;
} Ring;

static Ring ring;
static SndDoubleBufferHeader stream;
static SndDoubleBufferPtr halves[2];
static SndChannelPtr channel;
static unsigned long seen_taken, seen_at;
static SoundHeader loop_header;
static unsigned char *loop_bytes;                /* the whole ring, block after block */
static unsigned long loop_start, written;        /* the tick it started at; blocks written since */

/* Bytes the looped sound has played. */
static unsigned long loop_played(void) { return (TickCount() - loop_start) * 370UL; }

static void command(short what, short first, long second)
{
    SndCommand c;
    c.cmd = what;
    c.param1 = first;
    c.param2 = second;
    SndDoImmediate(channel, &c);
}
static unsigned long mixed, played_base;         /* mixed frames since the program started */
static unsigned long tick_left, tick_remainder;
static int repeat_output = 4, voice_limit = 4;
static unsigned int mix_rate = OUTPUT_RATE / 4;

static int state, current = -1, volume = 56, repeat;
static int song_count;
static short song_ids[MUSIC_MAX_SONGS];
static char titles[MUSIC_MAX_SONGS][41];
static const char *message = "";
static unsigned long started_ticks, last_position;
static int position_valid;

/* ---- the songs --------------------------------------------------------------------------------------------- */

static void find_songs(void)
{
    short i, total = Count1Resources(MAC_SONG_TYPE);
    for (i = 1; i <= total && song_count < MUSIC_MAX_SONGS; ++i) {
        static char title[80];
        char path[12];
        short id;
        ResType type;
        Str255 name;
        int at, j;
        Handle h = Get1IndResource(MAC_SONG_TYPE, i);
        if (h == NULL) continue;
        GetResInfo(h, &id, &type, name);
        sprintf(path, "%d", id);
        if (!song_title_of(path, title)) continue;
        for (at = 0; at < song_count && strcmp(titles[at], title) <= 0; ++at) { }
        for (j = song_count; j > at; --j) {
            strcpy(titles[j], titles[j - 1]);
            song_ids[j] = song_ids[j - 1];
        }
        strncpy(titles[at], title, 40);
        titles[at][40] = 0;
        song_ids[at] = id;
        ++song_count;
    }
    if (!song_count) message = "The application holds no songs";
}

int music_count(void) { return song_count; }
const char *music_title(int index) { return index >= 0 && index < song_count ? titles[index] : ""; }
int music_current(void) { return current; }
int music_state(void) { return state; }
int music_volume(void) { return volume; }
int music_repeat(void) { return repeat; }
void music_set_repeat(int on) { repeat = on != 0; }
const char *music_message(void) { return message; }
int music_tracks(void) { return current >= 0 ? SONG_TRACKS : 0; }
int music_orders(void) { return current >= 0 ? SONG_ORDERS : 0; }
const char *music_track_name(int track) { return track >= 0 && track < music_tracks() ? song_track_names[track] : ""; }

/* ---- the mixer --------------------------------------------------------------------------------------------- */

static void mix_update(void)
{
    int c, n;
    for (c = 0; c < SONG_TRACKS; ++c) {
        const VoiceTick *v = &voice_tick[c];
        const Instrument *ins = instrument_at(v->instrument);
        MixVoice *m = &voices[c];
        if (v->trigger) {
            m->sample = ins->sample;
            m->pos = 0;
            if (ins->loop_length) {
                m->end = (unsigned long)(ins->loop_start + ins->loop_length) << 16;
                m->loop = (unsigned long)ins->loop_length << 16;
            } else {
                m->end = (unsigned long)ins->length << 16;
                m->loop = 0;
            }
        }
        /* Two divisions that the 68000 has no instruction for: only when the note or the instrument changes. */
        if (!m->step || m->pitch != v->pitch || m->instrument != v->instrument) {
            unsigned long rate = (note_frequency(v->pitch) >> 4) * (ins->samples_per_cycle >> 4);   /* * 256 */
            m->step = ((rate / mix_rate) << 8) + (((rate % mix_rate) << 8) / mix_rate);
            m->pitch = v->pitch;
            m->instrument = v->instrument;
        }
        /* A recorded drum carries its own envelope; a looped wave takes the player's. */
        m->level = ins->loop_length ? v->level : v->volume;
        if (m->level > 64) m->level = 64;
        m->audible = 0;
    }
    /* The loudest voices are the ones that are mixed. */
    for (n = 0; n < voice_limit; ++n) {
        int best = -1;
        for (c = 0; c < SONG_TRACKS; ++c)
            if (!voices[c].audible && voices[c].sample != NULL && voices[c].level &&
                (best < 0 || voices[c].level > voices[best].level))
                best = c;
        if (best < 0) break;
        voices[best].audible = 1;
    }
}

static void mix_voices(short *out, unsigned long frames)
{
    int c;
    memset(out, 0, frames * sizeof *out);
    for (c = 0; c < SONG_TRACKS; ++c) {
        MixVoice *m = &voices[c];
        const unsigned char *sample = (const unsigned char *)m->sample;
        const short *table;
        short *to = out;
        unsigned long left = frames;
        if (!m->audible || sample == NULL || m->step == 0) continue;
        table = volume_table[m->level];
        while (left) {
            unsigned long pos = m->pos, step = m->step, run;
            unsigned short n;
            if (pos >= m->end) {
                if (!m->loop) { m->sample = NULL; break; }
                do pos -= m->loop; while (pos >= m->end);
                m->pos = pos;
            }
            run = (m->end - pos - 1) / step + 1;         /* frames before the sample's end */
            if (run > left) run = left;
            left -= run;
            n = (unsigned short)run;
            do {
                *to++ += table[sample[(unsigned short)(pos >> 16)]];
                pos += step;
            } while (--n);
            m->pos = pos;
        }
    }
}

/* The 68000's voices: one is written over the silence of the ones that are not there, the others are added. The end
 * of the sample is compared for every frame, which costs less than the division that would avoid it. */
static void mix_bytes(unsigned char *out, unsigned long frames)
{
    int c, mixed_voices = 0;
    unsigned long i;
    for (c = 0; c < SONG_TRACKS; ++c)
        if (voices[c].audible && voices[c].sample != NULL && voices[c].step) ++mixed_voices;
    memset(out, 32 * (4 - mixed_voices), frames);
    for (c = 0; c < SONG_TRACKS; ++c) {
        MixVoice *m = &voices[c];
        const unsigned char *sample = (const unsigned char *)m->sample;
        const unsigned char *table;
        unsigned char *to = out;
        unsigned long pos = m->pos, step = m->step, end = m->end, loop = m->loop;
        unsigned short n = (unsigned short)frames;
        if (!m->audible || sample == NULL || step == 0) continue;
        table = byte_table[m->level];
        do {
            if (pos >= end) {
                if (!loop) break;
                do pos -= loop; while (pos >= end);
            }
            *to++ += table[sample[(unsigned short)(pos >> 16)]];
            pos += step;
        } while (--n);
        if (n) {                                 /* a one-shot ended: silence for the rest */
            m->sample = NULL;
            for (i = 0; i < n; ++i) *to++ += 32;
        }
        m->pos = pos;
    }
}

static void mix_buffer(unsigned char *out)
{
    unsigned long done = 0;
    while (done < BUFFER_FRAMES) {
        unsigned long n = BUFFER_FRAMES - done;
        if (!tick_left) {
            seq_tick();
            mix_update();
            seq_published(mixed + done + 1);
            tick_remainder += mix_rate;
            tick_left = tick_remainder / SONG_HZ;
            tick_remainder %= SONG_HZ;
        }
        if (n > tick_left) n = tick_left;
        if (looped) mix_bytes(bytebuf + done, n);
        else mix_voices(mixbuf + done, n);
        tick_left -= n;
        done += n;
    }
    if (looped) {
        unsigned long *to = (unsigned long *)out;
        for (done = 0; done < BUFFER_FRAMES; ++done) *to++ = four[bytebuf[done]];
        mixed += BUFFER_FRAMES;
        return;
    }
    for (done = 0; done < BUFFER_FRAMES; ++done) {
        short v = mixbuf[done] >> 6;
        unsigned char u;
        if (v > 127) v = 127;
        else if (v < -128) v = -128;
        u = (unsigned char)(v + 128);
        *out++ = u;
        *out++ = u;
    }
    mixed += BUFFER_FRAMES;
}

/* ---- the channel ------------------------------------------------------------------------------------------- */

/* Interrupt time (and once for each half before the stream starts): the next block into a half of the stream. */
static pascal void double_back(SndChannelPtr c, SndDoubleBufferPtr half)
{
    Ring *r = (Ring *)half->dbUserInfo[0];
    (void)c;
    if (r->taken < r->filled) {
        BlockMove((Ptr)r->block[r->taken % BUFFERS], (Ptr)half->dbSoundData, r->size);
        ++r->taken;
    } else {                                     /* the program did not keep up: silence, not a stop */
        long i;
        for (i = 0; i < r->size; ++i) half->dbSoundData[i] = 0x80;
    }
    half->dbNumFrames = r->size;
    half->dbFlags |= dbBufferReady;
}

/* Stops and drops what is queued: after a pause, a seek or another song. */
static void silence(void)
{
    if (channel != NULL) {
        if (looped) command(quietCmd, 0, 0);
        SndDisposeChannel(channel, true);
        channel = NULL;
    }
    ring.filled = ring.taken = seen_taken = written = 0;
    played_base = mixed;
}

static void fill_block(void)
{
    mix_buffer(ring.block[ring.filled % BUFFERS]);
    ++ring.filled;
}

/* Fills the first blocks and starts the stream; 0 when the Sound Manager refuses. */
static int stream_start(void)
{
    int i;
    if (SndNewChannel(&channel, sampledSynth, 0x0080L /* one voice, mono */, NULL) != noErr) {
        channel = NULL;
        return 0;
    }
    played_base = mixed;
    if (looped) {
        for (i = 0; i < BUFFERS; ++i) fill_block();
        written = BUFFERS;
        memset(&loop_header, 0, sizeof loop_header);
        loop_header.samplePtr = (Ptr)loop_bytes;
        loop_header.length = ring.size * BUFFERS;
        loop_header.sampleRate = SOUND_RATE;
        loop_header.loopEnd = loop_header.length;
        loop_header.baseFrequency = 60;
        command(soundCmd, 0, (long)&loop_header);
        command(freqCmd, 0, 60);                 /* its own rate, round and round until quietCmd */
        loop_start = TickCount();
        return 1;
    }
    for (i = 0; i < 3; ++i) fill_block();
    for (i = 0; i < 2; ++i) {
        halves[i]->dbFlags = 0;
        halves[i]->dbUserInfo[0] = (long)&ring;
        double_back(channel, halves[i]);
    }
    memset(&stream, 0, sizeof stream);
    stream.dbhNumChannels = 1;
    stream.dbhSampleSize = 8;
    stream.dbhSampleRate = SOUND_RATE;
    stream.dbhBufferPtr[0] = halves[0];
    stream.dbhBufferPtr[1] = halves[1];
    stream.dbhDoubleBack = (SndDoubleBackUPP)double_back;
    seen_taken = ring.taken;
    seen_at = TickCount();
    if (PlayStream(channel, &stream) != noErr) {
        silence();
        return 0;
    }
    return 1;
}

void music_initialize(int fast_processor)
{
    int level, byte, i;
    repeat_output = fast_processor ? 2 : 4;
    voice_limit = fast_processor ? 8 : 4;
    mix_rate = (unsigned)(OUTPUT_RATE / repeat_output);
    for (level = 0; level <= 64; ++level)
        for (byte = 0; byte < 256; ++byte) {
            volume_table[level][byte] = (short)(((signed char)byte * level) >> 1);
            byte_table[level][byte] = (unsigned char)((((signed char)byte * level) >> 8) + 32);
        }
    for (byte = 0; byte < 256; ++byte) four[byte] = (unsigned long)byte * 0x01010101UL;
    ring.size = (long)BUFFER_FRAMES * repeat_output;
    looped = !fast_processor;
    loop_bytes = (unsigned char *)NewPtr(ring.size * BUFFERS);
    if (loop_bytes == NULL) message = "Not enough memory for sound";
    for (i = 0; i < BUFFERS; ++i) ring.block[i] = loop_bytes + i * ring.size;
    for (i = 0; i < 2; ++i) {
        halves[i] = (SndDoubleBufferPtr)NewPtrClear((long)sizeof(SndDoubleBuffer) + ring.size);
        if (halves[i] == NULL) message = "Not enough memory for sound";
    }
    find_songs();
}

void music_pump(void)
{
    int n;
    if (state != MUSIC_PLAYING || channel == NULL) return;
    if (looped) {
        unsigned long playing = loop_played() / (unsigned long)ring.size;    /* the block being heard */
        if (playing >= written) {                /* the program did not keep up: go on from here */
            mixed += (playing + 1 - written) * BUFFER_FRAMES;
            played_base = mixed - (playing + 1) * BUFFER_FRAMES;
            written = ring.filled = playing + 1;
        }
        /* A block or two a call; never the block that is playing. */
        for (n = 0; n < 2 && written < playing + BUFFERS; ++n, ++written) fill_block();
        return;
    }
    if (ring.taken != seen_taken) {
        seen_taken = ring.taken;
        seen_at = TickCount();
    }
    /* A block or two a call, so that the screen stays alive. */
    for (n = 0; n < 2 && ring.filled - ring.taken < BUFFERS; ++n) fill_block();
}

/* The mixed frame that is heard now. */
static unsigned long heard(void)
{
    unsigned long since = (TickCount() - seen_at) * mix_rate / 60, at;
    if (looped) {
        at = played_base + loop_played() / (unsigned)repeat_output;
        return at > mixed ? mixed : at;
    }
    if (since > BUFFER_FRAMES) since = BUFFER_FRAMES;
    at = played_base + since;
    if (seen_taken >= 2) at += (seen_taken - 2) * BUFFER_FRAMES;   /* two blocks are in the stream's halves */
    return at > mixed ? mixed : at;
}

/* ---- commands ---------------------------------------------------------------------------------------------- */

static void rewind_to(int order)
{
    silence();
    seq_reset(order);
    tick_left = tick_remainder = 0;
    position_valid = 0;
}

void music_stop(void)
{
    silence();
    state = MUSIC_STOPPED;
    song_state.paused = 0;
    if (current >= 0) rewind_to(0);
}

int music_load(int index)
{
    char path[12];
    int ok;
    if (index < 0 || index >= song_count) return 0;
    music_stop();
    message = "";
    sprintf(path, "%d", song_ids[index]);
    ok = song_load(path);
    current = ok ? index : -1;
    if (!ok) message = "Song not loaded: out of memory?";
    memset(song_state.muted, 0, sizeof song_state.muted);
    memset(voices, 0, sizeof voices);
    rewind_to(0);
    return ok;
}

int music_play(void)
{
    if (state == MUSIC_PLAYING) return 1;
    if (state == MUSIC_PAUSED) { music_pause(); return 1; }
    if (current < 0 && !music_load(0)) return 0;
    memset(voices, 0, sizeof voices);
    seq_volume = (unsigned char)volume;
    rewind_to(0);
    started_ticks = 0;
    if (!stream_start()) {
        message = "The Sound Manager has no channel";
        return 0;
    }
    state = MUSIC_PLAYING;
    return 1;
}

void music_pause(void)
{
    if (state == MUSIC_STOPPED) return;
    if (state == MUSIC_PLAYING) {
        silence();                                 /* up to a second of mixed song is skipped */
        state = MUSIC_PAUSED;
    } else if (stream_start()) {
        state = MUSIC_PLAYING;
    }
}

void music_shutdown(void)
{
    int i;
    state = MUSIC_STOPPED;
    silence();
    if (loop_bytes != NULL) DisposePtr((Ptr)loop_bytes);
    for (i = 0; i < 2; ++i)
        if (halves[i] != NULL) DisposePtr((Ptr)halves[i]);
}

void music_step(int delta)
{
    int playing = state == MUSIC_PLAYING, next;
    if (song_count == 0) return;
    next = current < 0 ? 0 : (current + delta + song_count) % song_count;
    if (music_load(next) && playing) (void)music_play();
}

void music_seek(int order)
{
    if (current < 0) return;
    rewind_to(order);
    if (state == MUSIC_PLAYING && !stream_start()) state = MUSIC_STOPPED;
}

void music_toggle_mute(int track)
{
    if (track >= 0 && track < music_tracks()) song_state.muted[track] ^= 1;
}

void music_set_volume(int value)
{
    volume = value < 0 ? 0 : value > 64 ? 64 : value;
    seq_volume = (unsigned char)volume;
}

unsigned long music_view(SongState *view)
{
    unsigned long position;
    if (state == MUSIC_PLAYING) seq_show(heard() + 1, view);
    else *view = song_state;
    memcpy(view->muted, song_state.muted, sizeof view->muted);
    if (current < 0) return 0;
    /* Songs loop for ever: going back to an earlier order is the end, and the list goes on. */
    if (state == MUSIC_PLAYING && view->ticks) {
        position = (unsigned long)view->order * 256UL + (unsigned)view->row;
        if (position_valid && (SONG_ORDERS > 1 ? (position >> 8) < (last_position >> 8) : position < last_position)) {
            position_valid = 0;
            if (repeat) started_ticks = view->ticks;
            else {
                music_step(1);
                return 0;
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
    SongState view;
    if (state == MUSIC_STOPPED || current < 0) return 0;
    if (state == MUSIC_PLAYING) seq_show(heard() + 1, &view);
    else view = song_state;
    return view.ticks < started_ticks ? 0 : (view.ticks - started_ticks) / (unsigned)SONG_HZ;
}

int music_rows(int pattern)
{
    return current >= 0 && pattern >= 0 && pattern < song.patterns ? song_pattern_rows[pattern] : 0;
}

const unsigned char *music_cell(int pattern, int row, int track)
{
    if (row < 0 || row >= music_rows(pattern) || track < 0 || track >= SONG_TRACKS) return NULL;
    return song_patterns[pattern] + ((unsigned)row * SONG_TRACKS + track) * 5;
}

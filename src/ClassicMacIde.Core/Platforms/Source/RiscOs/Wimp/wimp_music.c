/*
 * Tracker and Tune Deck for the RISC OS desktop: one window with two views of one player, a playlist of the songs in
 * the application's Songs folder. The sequencer is the DOS tracker's (dosplayer.c); the notes go to the RISC OS sound
 * system on eight channels of its built-in voice, so samples and instrument waveforms are not reproduced.
 *
 * Keys: Space play or pause, Return play the chosen song, S stop, N / B next or previous song, R repeat one,
 * + / - order, < / > volume, V the other view, Up / Down choose a song, Left / Right channels (Tracker), 1-9 0 mute.
 * Mouse: the buttons; a click on the position or volume bar; a click on a song chooses it, a second one plays it; a
 * click on a channel's head mutes it. A .CTS file dragged to the window joins the list and plays.
 */
#include <stdio.h>
#include <string.h>
#include "desk.h"
#include "riscos.h"
#include "riscos_tune.h"
#include "song_data.h"
#include "wimp_songs.h"

#define WIDTH 600
#define HEIGHT 336
#define ROW_H 16
#define BUTTON_Y 76
#define BUTTON_H 20
#define DISPLAY_H 72
#define LIST_Y 104
#define HEAD_Y 100
#define ROWS_Y 136
#define CHANNEL_W 90
#define NUMBER_W 24

enum { STOPPED, PLAYING, PAUSED };
enum { M_PLAY = 1, M_PAUSE, M_STOP, M_NEXT, M_PREVIOUS, M_REPEAT, M_DECK, M_TRACKER, M_LOUDER, M_QUIETER };
/* What the next redraw draws; 0 is everything (a redraw the Window Manager asked for). */
enum { PART_DISPLAY = 1, PART_BUTTONS = 2, PART_LIST = 4, PART_ROWS = 8, PART_HEADS = 16 };

static int state, current = -1, chosen, list_top, view_tracker, first_channel, repeat_one, parts;
static unsigned long played_ticks;
static int last_order, owner[RISCOS_TUNE_CHANNELS], pitch_on[RISCOS_TUNE_CHANNELS];
static char message[64];

/* ---- the sound ---- */

static void silence(void)
{
    int i;
    for (i = 0; i < RISCOS_TUNE_CHANNELS; ++i) {
        if (owner[i] >= 0) riscos_tune_off(i);
        owner[i] = -1;
    }
}

/* What the sequencer's tick asks for, on eight channels: a song with more tracks shares them. */
static void sound_tick(void)
{
    int track;
    for (track = 0; track < SONG_TRACKS; ++track) {
        const VoiceTick *v = &voice_tick[track];
        int channel = track % RISCOS_TUNE_CHANNELS;
        const Instrument *ins = instrument_at(v->instrument);
        int noise = ins->wave == WAVE_NOISE || ins->drum;
        if (v->trigger && v->volume) {
            riscos_tune_note(channel, v->volume, noise ? 84 * 16 : v->pitch, noise ? 1 : 255);
            owner[channel] = track;
            pitch_on[channel] = v->pitch;
        } else if (owner[channel] == track) {
            if (!v->gate || !v->level) {
                riscos_tune_off(channel);
                owner[channel] = -1;
            } else if (!noise && (v->pitch - pitch_on[channel] >= 16 || pitch_on[channel] - v->pitch >= 16)) {
                riscos_tune_note(channel, v->volume, v->pitch, 255);      /* arpeggio and slides, by semitone */
                pitch_on[channel] = v->pitch;
            }
        }
    }
}

static void stop(void)
{
    silence();
    state = STOPPED;
    played_ticks = 0;
    last_order = 0;
    if (current >= 0) seq_reset(0);
}

static int load(int index)
{
    silence();
    state = STOPPED;
    if (!songs_load(index)) {
        current = -1;
        sprintf(message, "Cannot load %.40s", songs_title(index));
        return 0;
    }
    message[0] = 0;
    current = chosen = index;
    first_channel = 0;
    memset(&song_state, 0, sizeof song_state);
    stop();
    return 1;
}

static void play(void)
{
    if (current < 0 && !load(chosen)) return;
    state = PLAYING;
    song_state.paused = 0;
}

static void pause_toggle(void)
{
    if (state == PLAYING) { state = PAUSED; silence(); }
    else play();
}

static void step(int delta)
{
    int playing = state == PLAYING, count = songs_count();
    if (!count) return;
    if (load(current < 0 ? chosen : (current + delta + count) % count) && playing) play();
}

static void seek(int order)
{
    if (current < 0) return;
    silence();
    if (order < 0) order = SONG_ORDERS - 1;
    if (order >= SONG_ORDERS) order = 0;
    seq_reset(order);
    last_order = order;
}

/* One tick of the song. A song loops by itself: going back to an earlier order is its end. */
static void tick(void)
{
    seq_tick();
    ++played_ticks;
    if (song_state.order < last_order) {
        if (!repeat_one && songs_count() > 1) {
            step(1);
            return;
        }
        played_ticks = 0;
    }
    last_order = song_state.order;
    sound_tick();
}

/* ---- the picture ---- */

static const char *const button_text[] = { "|<<", "Play", "Pause", "Stop", ">>|", "Repeat", "Tracker" };
static const int button_x[] = { 4, 40, 84, 136, 180, 216, 280 };
static const int button_w[] = { 32, 40, 48, 40, 32, 60, 68 };
#define BUTTONS 7
#define VOLUME_X 440
#define VOLUME_W 150

static void number_text(char *to)
{
    unsigned long seconds = current >= 0 ? played_ticks / (unsigned)SONG_HZ : 0;
    sprintf(to, "%02lu:%02lu", seconds / 60, seconds % 60);
}

/* A redraw clears each line or column just before it is written: one clear of the whole panel would flash. */
static void draw_display(int width)
{
    char line[96];
    int i, k, bars = width - 16 * 14 - 8;
    desk_fill(0, 0, width, 24, DESK_BLACK);
    desk_text(8, 6, message[0] ? message : current >= 0 ? song.title : "No song. Return plays the chosen one.", -1,
              DESK_WHITE, DESK_BOLD);
    desk_fill(0, 24, bars, 22, DESK_BLACK);
    number_text(line);
    desk_text(8, 28, line, -1, DESK_GREEN, DESK_BOLD);
    desk_text(64, 28, state == PLAYING ? "PLAY" : state == PAUSED ? "PAUSE" : "STOP", -1, DESK_WHITE, 0);
    if (repeat_one) desk_text(120, 28, "REPEAT", -1, DESK_RED, 0);
    desk_fill(0, 46, bars, 18, DESK_BLACK);
    if (current >= 0) {
        sprintf(line, "Order %02X/%02X  Pattern %02X  Row %02X", song_state.order, SONG_ORDERS, song_state.pattern,
                song_state.row);
        desk_text(8, 48, line, -1, DESK_GREY, 0);
    }
    /* a bar a channel, as loud as it is */
    for (i = 0; i < 16; ++i) {
        int level = state == PLAYING && current >= 0 && i < SONG_TRACKS ? song_state.levels[i] : 0, x = bars + i * 14;
        int lit = level * 40 / 64;
        desk_fill(x, 24, 14, DISPLAY_H - 24, DESK_BLACK);
        if (current >= 0 && i < SONG_TRACKS) desk_fill(x, 66, 10, 2, DESK_GREY);
        for (k = 0; k < lit; k += 4) desk_fill(x, 62 - k, 10, 3, k < 24 ? DESK_GREEN : k < 32 ? DESK_GREY : DESK_RED);
    }
    desk_fill(bars + 16 * 14, 24, width - bars - 16 * 14, DISPLAY_H - 24, DESK_BLACK);
    /* the position in the song */
    desk_fill(0, 64, bars, DISPLAY_H - 64, DESK_BLACK);
    desk_fill(8, 66, 300, 4, DESK_GREY);
    if (current >= 0) desk_fill(8, 66, 300 * (song_state.order + 1) / SONG_ORDERS, 4, DESK_GREEN);
}

static void draw_buttons(int width)
{
    int i;
    desk_fill(0, DISPLAY_H, width, 28, DESK_WHITE);
    for (i = 0; i < BUTTONS; ++i) {
        const char *label = i == 6 && view_tracker ? "Deck" : button_text[i];
        int down = (i == 1 && state == PLAYING) || (i == 2 && state == PAUSED) || (i == 3 && state == STOPPED) ||
                   (i == 5 && repeat_one);
        desk_fill(button_x[i], BUTTON_Y, button_w[i], BUTTON_H, DESK_BLACK);
        desk_fill(button_x[i] + 1, BUTTON_Y + 1, button_w[i] - 2, BUTTON_H - 2, down ? DESK_BLUE : DESK_GREY);
        desk_text(button_x[i] + (button_w[i] - (int)strlen(label) * 8) / 2, BUTTON_Y + 2, label, -1,
                  down ? DESK_WHITE : DESK_BLACK, 0);
    }
    desk_text(VOLUME_X - 40, BUTTON_Y + 2, "Vol", -1, DESK_BLACK, 0);
    desk_fill(VOLUME_X, BUTTON_Y + 6, VOLUME_W, 8, DESK_GREY);
    desk_fill(VOLUME_X, BUTTON_Y + 6, VOLUME_W * seq_volume / 64, 8, DESK_BLUE);
}

static int list_rows(int height) { int n = (height - LIST_Y) / ROW_H; return n < 1 ? 1 : n; }

static void draw_list(int width, int height)
{
    int i, rows = list_rows(height);
    desk_fill(0, DISPLAY_H + 28, width, LIST_Y - DISPLAY_H - 28, DESK_WHITE);
    for (i = 0; i < rows; ++i) {
        int at = list_top + i, y = LIST_Y + i * ROW_H, selected = at == chosen && at < songs_count();
        char number[8];
        desk_fill(0, y, width, ROW_H, selected ? DESK_BLUE : DESK_WHITE);
        if (at >= songs_count()) continue;
        sprintf(number, "%2d", at + 1);
        desk_text(8, y, number, -1, selected ? DESK_WHITE : DESK_BLACK, 0);
        if (at == current) desk_text(32, y, ">", -1, selected ? DESK_WHITE : DESK_RED, DESK_BOLD);
        desk_text(48, y, songs_title(at), -1, selected ? DESK_WHITE : DESK_BLACK, 0);
    }
    desk_fill(0, LIST_Y + rows * ROW_H, width, height - LIST_Y - rows * ROW_H, DESK_WHITE);
    if (!songs_count()) desk_text(8, LIST_Y, "No .CTS songs. Drag one to this window.", -1, DESK_BLACK, 0);
}

static int channels_shown(int width)
{
    int n = (width - NUMBER_W) / CHANNEL_W;
    return n < 1 ? 1 : n;
}

static void draw_heads(int width)
{
    int i, shown = channels_shown(width);
    desk_fill(0, HEAD_Y, NUMBER_W, ROWS_Y - HEAD_Y, DESK_WHITE);
    for (i = 0; i < shown; ++i) {
        int channel = first_channel + i, x = NUMBER_W + i * CHANNEL_W, length;
        char head[16];
        desk_fill(x, HEAD_Y, CHANNEL_W, ROWS_Y - HEAD_Y, DESK_WHITE);
        if (current < 0 || channel >= SONG_TRACKS) continue;
        length = (state == PLAYING ? song_state.levels[channel] : 0) * (CHANNEL_W - 10) / 64;
        sprintf(head, "%2d %.7s", channel + 1, song_state.muted[channel] ? "(muted)" : song_track_names[channel]);
        desk_text(x, HEAD_Y, head, -1, DESK_BLUE, 0);
        desk_fill(x, HEAD_Y + 20, CHANNEL_W - 8, 8, DESK_GREY);
        desk_fill(x + 1, HEAD_Y + 21, length, 6, DESK_GREEN);
    }
    desk_fill(NUMBER_W + shown * CHANNEL_W, HEAD_Y, width - NUMBER_W - shown * CHANNEL_W, ROWS_Y - HEAD_Y, DESK_WHITE);
}

static void draw_rows(int width, int height)
{
    int shown = channels_shown(width), rows = (height - ROWS_Y) / ROW_H, i, k, count;
    if (current < 0) {
        desk_fill(0, ROWS_Y, width, height - ROWS_Y, DESK_BLACK);
        desk_text(8, ROWS_Y + 8, "No song loaded.", -1, DESK_WHITE, 0);
        return;
    }
    count = song_pattern_rows[song_state.pattern];
    /* each row is cleared just before it is written, so that the pattern does not flash while it scrolls */
    desk_fill(0, ROWS_Y + rows * ROW_H, width, height - ROWS_Y - rows * ROW_H, DESK_BLACK);
    for (i = 0; i < rows; ++i) {
        int row = song_state.row - rows / 2 + i, y = ROWS_Y + i * ROW_H, here = i == rows / 2;
        char text[12];
        desk_fill(0, y, width, ROW_H, here ? DESK_BLUE : DESK_BLACK);
        if (row < 0 || row >= count) continue;
        sprintf(text, "%02X", row);
        desk_text(2, y, text, 2, DESK_GREY, 0);
        for (k = 0; k < shown && first_channel + k < SONG_TRACKS; ++k) {
            const unsigned char *cell = song_patterns[song_state.pattern] + (row * SONG_TRACKS + first_channel + k) * 5;
            format_cell(text, cell);
            desk_text(NUMBER_W + k * CHANNEL_W, y, text, 10, here || (row & 3) == 0 ? DESK_WHITE : DESK_GREY, 0);
        }
    }
}

static void draw(void)
{
    int width, height, what = parts ? parts : ~0;
    desk_size(&width, &height);
    if (what & PART_DISPLAY) draw_display(width);
    if (what & PART_BUTTONS) draw_buttons(width);
    if (view_tracker) {
        if (what & PART_HEADS) draw_heads(width);
        if (what & PART_ROWS) draw_rows(width, height);
    } else if (what & PART_LIST) {
        draw_list(width, height);
    }
}

static void redraw(int what)
{
    int width, height, top = 0, bottom;
    desk_size(&width, &height);
    bottom = height;
    if (what == PART_DISPLAY) bottom = DISPLAY_H;
    else if (what == PART_HEADS) { top = HEAD_Y; bottom = ROWS_Y; }
    else if (what == PART_ROWS) top = ROWS_Y;
    else if (what == PART_LIST) top = DISPLAY_H + 28;
    parts = what;
    desk_refresh(0, top, width, bottom - top);
    parts = 0;
}

/* The scroll bar follows the list; the Tracker has none. */
static void scroll_list(int follow)
{
    int width, height, rows, count = songs_count();
    desk_size(&width, &height);
    rows = list_rows(height);
    if (follow && chosen < list_top) list_top = chosen;
    if (follow && chosen >= list_top + rows) list_top = chosen - rows + 1;
    if (list_top > count - rows) list_top = count - rows;
    if (list_top < 0) list_top = 0;
    if (view_tracker) desk_scroll_range(1, 1, 0);
    else desk_scroll_range(count, rows, list_top);
}

static void all(int follow)
{
    scroll_list(follow);
    redraw(PART_DISPLAY | PART_BUTTONS | PART_LIST | PART_HEADS | PART_ROWS);
}

/* ---- commands ---- */

static void command(int id)
{
    switch (id) {
    case M_PLAY: if (state != PLAYING) play(); break;
    case M_PAUSE: if (state != STOPPED) pause_toggle(); break;
    case M_STOP: stop(); break;
    case M_NEXT: step(1); break;
    case M_PREVIOUS: step(-1); break;
    case M_REPEAT: repeat_one = !repeat_one; break;
    case M_DECK: view_tracker = 0; desk_title("Tune Deck"); break;
    case M_TRACKER: view_tracker = 1; desk_title("Tracker"); break;
    case M_LOUDER: seq_volume = (unsigned char)(seq_volume > 56 ? 64 : seq_volume + 8); break;
    case M_QUIETER: seq_volume = (unsigned char)(seq_volume < 8 ? 0 : seq_volume - 8); break;
    }
    all(1);
}

static void mute(int channel)
{
    if (current < 0 || channel < 0 || channel >= SONG_TRACKS) return;
    song_state.muted[channel] = !song_state.muted[channel];
    all(0);
}

static void play_chosen(void)
{
    if (load(chosen)) play();
    all(1);
}

static void key(int code)
{
    int width, height, count = songs_count();
    desk_size(&width, &height);
    switch (code) {
    case ' ': pause_toggle(); all(0); break;
    case DESK_K_ENTER: play_chosen(); break;
    case 's': case 'S': command(M_STOP); break;
    case 'n': case 'N': command(M_NEXT); break;
    case 'b': case 'B': command(M_PREVIOUS); break;
    case 'r': case 'R': command(M_REPEAT); break;
    case 'v': case 'V': command(view_tracker ? M_DECK : M_TRACKER); break;
    case '+': case '=': seek(song_state.order + 1); all(0); break;
    case '-': seek(song_state.order - 1); all(0); break;
    case '<': case ',': command(M_QUIETER); break;
    case '>': case '.': command(M_LOUDER); break;
    case DESK_K_UP: if (count) chosen = (chosen + count - 1) % count; all(1); break;
    case DESK_K_DOWN: if (count) chosen = (chosen + 1) % count; all(1); break;
    case DESK_K_LEFT: if (first_channel > 0) --first_channel; all(0); break;
    case DESK_K_RIGHT:
        if (current >= 0 && first_channel + channels_shown(width) < SONG_TRACKS) ++first_channel;
        all(0);
        break;
    default:
        if (code >= '1' && code <= '9') mute(code - '1');
        else if (code == '0') mute(9);
        break;
    }
}

static void click(int x, int y)
{
    int i;
    if (y >= BUTTON_Y && y < BUTTON_Y + BUTTON_H) {
        static const int ids[BUTTONS] = { M_PREVIOUS, M_PLAY, M_PAUSE, M_STOP, M_NEXT, M_REPEAT, M_TRACKER };
        for (i = 0; i < BUTTONS; ++i)
            if (x >= button_x[i] && x < button_x[i] + button_w[i]) {
                command(i == 6 && view_tracker ? M_DECK : ids[i]);
                return;
            }
        if (x >= VOLUME_X && x <= VOLUME_X + VOLUME_W) {
            seq_volume = (unsigned char)((x - VOLUME_X) * 64 / VOLUME_W);
            all(0);
        }
    } else if (y >= 60 && y < DISPLAY_H && x >= 8 && x < 308 && current >= 0) {
        seek((x - 8) * SONG_ORDERS / 300);
        all(0);
    } else if (view_tracker && y >= HEAD_Y && y < ROWS_Y && x >= NUMBER_W) {
        mute(first_channel + (x - NUMBER_W) / CHANNEL_W);
    } else if (!view_tracker && y >= LIST_Y) {
        int at = list_top + (y - LIST_Y) / ROW_H;
        if (at >= songs_count()) return;
        if (at == chosen) play_chosen();
        else { chosen = at; redraw(PART_LIST); }
    }
}

/* The sequencer is driven from the desktop's clock: as many ticks as time has passed, at most half a second of them. */
static void advance(void)
{
    static unsigned long last, owed;
    unsigned long now = riscos_time(), passed = now - last;
    last = now;
    if (state != PLAYING || current < 0) { owed = 0; return; }
    if (passed > 50) passed = 50;
    owed += passed * (unsigned long)SONG_HZ;
    while (owed >= 100 && state == PLAYING) {
        owed -= 100;
        tick();
    }
}

static const desk_item song_items[] = {
    { "Play", M_PLAY }, { "Pause", M_PAUSE }, { "Stop", M_STOP }, { "-", 0 }, { "Next", M_NEXT },
    { "Previous", M_PREVIOUS }, { "Repeat one", M_REPEAT }, { 0, 0 } };
static const desk_item view_items[] = { { "Tune Deck", M_DECK }, { "Tracker", M_TRACKER }, { 0, 0 } };
static const desk_item sound_items[] = { { "Louder", M_LOUDER }, { "Quieter", M_QUIETER }, { 0, 0 } };
static const desk_menu menus[] = { { "Song", song_items }, { "View", view_items }, { "Sound", sound_items }, { 0, 0 } };

int main(void)
{
    desk_event event;
    unsigned long shown_at = 0;
    int shown_row = -1, shown_order = -1, shown_state = -1, shown_song = -1, i;

    for (i = 0; i < RISCOS_TUNE_CHANNELS; ++i) owner[i] = -1;
    (void)songs_scan("<CStudio$Dir>.Songs");
    seq_volume = 48;
    desk_draw_handler(draw);
    if (desk_open("Tune Deck", menus, WIDTH, HEIGHT, 1)) return 1;
    riscos_tune_open();
    if (songs_count()) (void)load(0);
    all(1);

    for (;;) {
        advance();
        (void)desk_wait(&event, state == PLAYING ? 10 : -1);
        advance();
        if (event.type == DESK_QUIT) break;
        else if (event.type == DESK_KEY) key(event.key);
        else if (event.type == DESK_CLICK) click(event.x, event.y);
        else if (event.type == DESK_MENU) command(event.id);
        else if (event.type == DESK_RESIZE) all(1);
        else if (event.type == DESK_SCROLL && !view_tracker) {
            list_top = event.position;
            scroll_list(0);
            redraw(PART_LIST);
        } else if (event.type == DESK_DROP) {
            int added = songs_add(event.path);
            if (added < 0) { sprintf(message, "Not a song, or the list is full"); all(0); }
            else { chosen = added; play_chosen(); }
        }
        /* The moving parts, at most a dozen times a second. */
        if (state == PLAYING && riscos_time() - shown_at >= 8) {
            shown_at = riscos_time();
            if (current != shown_song) all(1);
            else {
                redraw(PART_DISPLAY);
                if (view_tracker) {
                    redraw(PART_HEADS);
                    if (song_state.row != shown_row || song_state.order != shown_order) redraw(PART_ROWS);
                }
            }
            shown_row = song_state.row;
            shown_order = song_state.order;
            shown_song = current;
        }
        if (state != shown_state) {
            shown_state = state;
            all(0);
        }
    }
    riscos_tune_close();
    desk_close();
    return 0;
}

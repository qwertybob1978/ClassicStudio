/*
 * Tune Deck window: the music player, with a tape deck's display (two reels that turn while it plays, the time, a
 * spectrum of the tracks), the position in the song, transport buttons, volume and the list of every song beside the
 * program.
 *
 * Keys: Return or Space play the selected song, P pause, S stop, N / B next or previous, R repeat one, + / - volume,
 * Left / Right order, Up / Down choose a song. Mouse: the bars set position and volume; a click selects a song, a second
 * click plays it.
 */
#include <stdio.h>
#include <string.h>

#include "panels.h"
#include "st_music.h"
#include "song_data.h"

#define PART_REELS 1
#define PART_TIME 2
#define PART_SPECTRUM 4
#define PART_TITLE 8
#define PART_SEEK 16
#define PART_BUTTONS 32
#define PART_LIST 64

#define BARS 16
#define BUTTONS 6

static SongState view;
static int chosen, list_top, turn;
static unsigned char bars[BARS];
static unsigned long seconds;

/* The layout scales with the character cell: 16 lines on a monochrome screen, 8 in medium resolution. */
static int s(void) { return ui_ch >= 16 ? 2 : 1; }
static int title_y(void) { return 26 * s() + ui_ch + 2; }
static int display_h(void) { return title_y() + ui_ch + 2; }
static int seek_y(void) { return display_h() + 3; }
static int buttons_y(void) { return seek_y() + ui_ch + 4; }
static int button_h(void) { return ui_ch + 4; }
static int list_y(void) { return buttons_y() + button_h() + 6; }
static int button_w(void) { return ui_cw * 3; }
static int volume_x(void) { return 8 + BUTTONS * (button_w() + 4); }

/* The tape deck's digits: seven segments, a bit each: top, upper right, lower right, bottom, lower left, upper left,
 * middle. */
static void digit(int x, int y, int value)
{
    static const unsigned char segments[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    unsigned char bits = segments[value % 10];
    int k = s(), w = 6 * k, h = 10 * k, t = k + 1;
    ui_fill(x, y, w + t, 2 * h + t, 0);
    if (bits & 0x01) ui_fill(x + 1, y, w, t, 1);
    if (bits & 0x02) ui_fill(x + w, y + 1, t, h, 1);
    if (bits & 0x04) ui_fill(x + w, y + h + 1, t, h, 1);
    if (bits & 0x08) ui_fill(x + 1, y + 2 * h, w, t, 1);
    if (bits & 0x10) ui_fill(x, y + h + 1, t, h, 1);
    if (bits & 0x20) ui_fill(x, y + 1, t, h, 1);
    if (bits & 0x40) ui_fill(x + 1, y + h, w, t, 1);
}

static void reel(int x, int y, int step)
{
    /* Three spokes, twelve positions of a turn. */
    static const signed char dx[12] = { 0, 5, 9, 10, 9, 5, 0, -5, -9, -10, -9, -5 };
    int k, k2 = s() * 6 + 1;
    ui_fill(x - k2 - 1, y - k2 - 1, 2 * k2 + 3, 2 * k2 + 3, 0);
    ui_ring(x, y, k2);
    ui_fill(x - 2, y - 2, 5, 5, 1);
    for (k = 0; k < 3; ++k) {
        int at = (step + k * 4) % 12;
        ui_line(x, y, x + dx[at] * (k2 - 2) / 10, y + dx[(at + 9) % 12] * (k2 - 2) / 10);
    }
}

static void draw_reels(void)
{
    int y = 15 * s(), r = s() * 6 + 1;
    reel(r + 6, y, turn);
    reel(3 * r + 14, y, (turn + 2) % 12);
    ui_line(r + 6, y + r, 3 * r + 14, y + r);                      /* the tape */
}

static int time_x(void) { return 4 * (s() * 6 + 1) + 28; }

static void draw_time(void)
{
    int x = time_x(), k = s(), step = 6 * k + 6;
    digit(x, 3 * k, (int)(seconds / 600 % 6));
    digit(x + step, 3 * k, (int)(seconds / 60 % 10));
    ui_fill(x + 2 * step, 9 * k, 2 * k, 2 * k, 1);
    ui_fill(x + 2 * step, 17 * k, 2 * k, 2 * k, 1);
    digit(x + 2 * step + 6 * k, 3 * k, (int)(seconds / 10 % 6));
    digit(x + 3 * step + 6 * k, 3 * k, (int)(seconds % 10));
    ui_line_text(x, 26 * k, 9, music_state() == MUSIC_PLAYING ? (music_repeat() ? "PLAY REP" : "PLAY")
                 : music_state() == MUSIC_PAUSED ? "PAUSE" : music_repeat() ? "STOP REP" : "STOP");
}

/* Few drawing calls: the tracks share the processor with the sequencer. */
static void draw_spectrum(void)
{
    int k = s(), x = time_x() + 4 * (6 * k + 6) + 6 * k + 8, i, top = 3 * k, height = 24 * k;
    int width = (ui_width() - x - 4) / BARS;
    if (width < 4) return;
    if (width > 12) width = 12;
    for (i = 0; i < BARS; ++i) {
        int lit = bars[i] * height / 64;
        ui_fill(x + i * width, top, width - 1, height - lit, 0);
        ui_pattern(x + i * width, top + height - lit, width - 1, lit, 6);
    }
    ui_fill(x, top + height, BARS * width - 1, 1, 1);
}

static void draw_title(void)
{
    static char line[80];
    if (music_message()[0]) snprintf(line, sizeof line, "%s", music_message());
    else if (music_current() >= 0) snprintf(line, sizeof line, "%d. %s", music_current() + 1, music_title(music_current()));
    else snprintf(line, sizeof line, "No tape in the deck");
    ui_line_text(8, title_y(), ui_width() / ui_cw - 1, line);
    ui_fill(0, display_h(), ui_width(), 1, 1);
}

static void draw_seek(void)
{
    int orders = music_current() >= 0 ? SONG_ORDERS : 1, position, width = ui_width() - 8 * ui_cw;
    static char text[12];
    ui_frame(4, seek_y() + 2, width, ui_ch - 4);
    position = (int)((long)(width - 10) * view.order / (orders > 1 ? orders - 1 : 1));
    ui_fill(5, seek_y() + 3, width - 2, ui_ch - 6, 0);
    ui_pattern(5, seek_y() + 3, position + 4, ui_ch - 6, 4);
    ui_fill(5 + position, seek_y(), 8, ui_ch, 1);
    sprintf(text, "%d/%d", view.order + 1, orders);
    ui_line_text(width + 8, seek_y(), 7, text);
}

static void draw_buttons(void)
{
    static const int icons[BUTTONS] = { ICON_PREVIOUS, ICON_PLAY, ICON_PAUSE, ICON_STOP, ICON_NEXT, ICON_REPEAT };
    int i, lit = music_volume() / 8, x = volume_x() + 4;
    for (i = 0; i < BUTTONS; ++i)
        ui_button(4 + i * (button_w() + 4), buttons_y(), button_w(), button_h(), icons[i], 0, i == 5 && music_repeat());
    for (i = 0; i < 8; ++i) {                                   /* the volume, eight steps */
        int h = (i + 2) * button_h() / 9;
        ui_fill(x + i * 8, buttons_y(), 6, button_h() - h, 0);
        ui_fill(x + i * 8, buttons_y() + button_h() - h, 6, h, 1);
        if (i >= lit) ui_fill(x + i * 8 + 1, buttons_y() + button_h() - h + 1, 4, h - 2, 0);
    }
}

static int list_rows(void) { int n = (ui_height() - list_y() - 2) / ui_ch; return n < 1 ? 0 : n; }

static void draw_list(void)
{
    int count = music_count(), rows = list_rows(), i, columns = (ui_width() - 16) / ui_cw - 1;
    static char line[80];
    if (!rows) return;
    ui_frame(2, list_y() - 2, ui_width() - 4, rows * ui_ch + 4);
    if (chosen < list_top) list_top = chosen;
    if (chosen >= list_top + rows) list_top = chosen - rows + 1;
    for (i = 0; i < rows; ++i) {
        int at = list_top + i, y = list_y() + i * ui_ch;
        if (at < count) snprintf(line, sizeof line, "%c%2d %s", at == music_current() ? '>' : ' ', at + 1, music_title(at));
        else line[0] = 0;
        ui_line_text(8, y, columns, line);
        if (at == chosen && at < count) ui_invert(8, y, columns * ui_cw, ui_ch);
    }
    if (count > rows) {                                         /* where in the list the window is */
        int length = rows * ui_ch * rows / count, from = (rows * ui_ch - length) * list_top / (count - rows);
        ui_fill(ui_width() - 7, list_y(), 4, rows * ui_ch, 0);
        ui_fill(ui_width() - 7, list_y() + from, 4, length, 1);
    }
}

static void draw(int parts)
{
    if (parts & PART_REELS) draw_reels();
    if (parts & PART_TIME) draw_time();
    if (parts & PART_SPECTRUM) draw_spectrum();
    if (parts & PART_TITLE) draw_title();
    if (parts & PART_SEEK) draw_seek();
    if (parts & PART_BUTTONS) draw_buttons();
    if (parts & PART_LIST) draw_list();
}

/* The tracks' levels sorted by pitch into bars, falling slowly. */
static void spectrum(void)
{
    int i;
    for (i = 0; i < BARS; ++i) bars[i] = bars[i] > 8 ? (unsigned char)(bars[i] - 8) : 0;
    if (music_state() != MUSIC_PLAYING || music_current() < 0) return;
    for (i = 0; i < SONG_TRACKS; ++i) {
        int band = (view.pitches[i] / 16 - 30) / 4, level = view.levels[i];
        if (!level) continue;
        if (song_instruments[view.instruments[i] < song.instruments ? view.instruments[i] : 0].wave == WAVE_NOISE) band = BARS - 2;
        if (band < 0) band = 0;
        if (band >= BARS) band = BARS - 1;
        if (bars[band] < level) bars[band] = (unsigned char)level;
        if (band > 0 && bars[band - 1] < level / 2) bars[band - 1] = (unsigned char)(level / 2);
        if (band < BARS - 1 && bars[band + 1] < level / 2) bars[band + 1] = (unsigned char)(level / 2);
    }
}

static void play_chosen(void)
{
    if (music_load(chosen)) (void)music_play();
    ui_redraw(&deck_window, UI_ALL);
}

static void act(int button)
{
    switch (button) {
    case 0: panels_command(C_PREVIOUS); break;
    case 1:
        if (music_state() == MUSIC_PAUSED) music_pause();
        else if (music_current() != chosen) play_chosen();
        else (void)music_play();
        break;
    case 2: music_pause(); break;
    case 3: panels_command(C_STOP); break;
    case 4: panels_command(C_NEXT); break;
    case 5: panels_command(C_REPEAT); break;
    }
}

static void key(int scan, int ascii, int shift)
{
    int count = music_count();
    (void)shift;
    if (scan == 0x48 && count) chosen = (chosen + count - 1) % count;
    else if (scan == 0x50 && count) chosen = (chosen + 1) % count;
    else if (scan == 0x4B) { music_seek(view.order - 1); return; }
    else if (scan == 0x4D) { music_seek(view.order + 1); return; }
    else if (ascii == 13) { play_chosen(); return; }
    else if (ascii == 'p' || ascii == 'P') { act(2); return; }
    else return;
    ui_redraw(&deck_window, PART_LIST);
}

static void click(int x, int y)
{
    int width = deck_window.work.g_w - 8 * ui_cw;
    if (y >= seek_y() && y < seek_y() + ui_ch) {
        if (music_current() >= 0 && x >= 4 && x < 4 + width) music_seek((int)((long)(x - 4) * SONG_ORDERS / width));
    } else if (y >= buttons_y() && y < buttons_y() + button_h()) {
        int button = (x - 4) / (button_w() + 4);
        if (x >= volume_x() + 4 && x < volume_x() + 68) {
            music_set_volume(((x - volume_x() - 4) / 8 + 1) * 8);
            ui_redraw(&deck_window, PART_BUTTONS);
        } else if (x >= 4 && button < BUTTONS) {
            act(button);
        }
    } else if (y >= list_y()) {
        int at = list_top + (y - list_y()) / ui_ch;
        if (at >= 0 && at < music_count()) {
            if (at == chosen) play_chosen();
            else {
                chosen = at;
                ui_redraw(&deck_window, PART_LIST);
            }
        }
    }
}

static void opened(void)
{
    chosen = music_current() < 0 ? 0 : music_current();
    list_top = 0;
    (void)music_view(&view);
}

static void closed(void)
{
    if (tracker_window.handle < 0) music_stop();
}

void deck_poll(void)
{
    static int last_song = -1, last_state = -1, last_order = -1, last_volume = -1, last_repeat = -1;
    static unsigned long last_ticks;
    int parts = 0;
    unsigned long ticks;

    if (deck_window.handle < 0) return;
    ticks = music_view(&view);
    if (music_current() != last_song) {                        /* the list follows the song that plays */
        last_song = music_current();
        if (last_song >= 0) chosen = last_song;
        parts |= PART_TITLE | PART_LIST | PART_SEEK | PART_TIME;
    }
    if (music_state() == MUSIC_PLAYING) {
        if (ticks / 24 != last_ticks / 24) {
            turn = (turn + 1) % 12;
            parts |= PART_REELS;
        }
        if (ticks / 12 != last_ticks / 12) parts |= PART_SPECTRUM;
        if (music_seconds() != seconds) { seconds = music_seconds(); parts |= PART_TIME; }
    } else if (music_state() == MUSIC_STOPPED && seconds) {
        seconds = 0;
        parts |= PART_TIME;
    }
    if (parts & PART_SPECTRUM) spectrum();
    if (music_state() != last_state) {
        if (music_state() != MUSIC_PLAYING) { memset(bars, 0, sizeof bars); parts |= PART_SPECTRUM; }
        parts |= PART_TIME | PART_TITLE;
    }
    if (view.order != last_order) parts |= PART_SEEK;
    if (music_volume() != last_volume || music_repeat() != last_repeat) parts |= PART_BUTTONS | PART_TIME;
    last_ticks = ticks;
    last_state = music_state();
    last_order = view.order;
    last_volume = music_volume();
    last_repeat = music_repeat();
    if (parts) ui_redraw(&deck_window, parts);
}

void deck_setup(void)
{
    deck_window.title = " Tune Deck ";
    deck_window.draw = draw;
    deck_window.key = key;
    deck_window.click = click;
    deck_window.opened = opened;
    deck_window.closed = closed;
    deck_window.min_width = 38 * ui_cw;
    deck_window.min_height = 26 * s() + 6 * ui_ch;
    ui_window_add(&deck_window);
}

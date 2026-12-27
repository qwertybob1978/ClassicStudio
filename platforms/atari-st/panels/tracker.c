/*
 * Tracker window: the pattern that plays, one column a track, level meters over the tracks with the YM channel each
 * sounds on, and transport buttons.
 *
 * Keys: Space play or pause, S stop, N / B next or previous song, + / - order, Left / Right tracks, 1-9 0 mute,
 * L the list of songs (Up, Down, Return, Esc), < / > volume. Mouse: a track's head mutes it, a song in the list plays it.
 */
#include <stdio.h>
#include <string.h>

#include "panels.h"
#include "st_music.h"
#include "song_data.h"

#define BUTTONS 9
#define PART_STATUS 1
#define PART_METERS 2
#define PART_ROWS 4
#define PART_BUTTONS 8
#define PART_SCROLL 16             /* only the row moved on */
#define CELL 11                         /* columns of a track: "C-4 01 A0F " */

static SongState view;
static int first_track, listing, chosen, list_top, shown_state = -1;

static int button_h(void) { return ui_ch + 4; }
static int button_w(void) { return ui_cw * 3; }
static int status_y(void) { return button_h() + 6; }
static int head_y(void) { return status_y() + ui_ch + 2; }
static int meter_h(void) { return ui_ch / 2 + 4; }
static int rows_y(void) { return head_y() + ui_ch + meter_h() + 4; }
static int tracks_shown(int width)
{
    int n = (width / ui_cw - 3) / CELL;
    return n < 1 ? 1 : n > 8 ? 8 : n;
}

static void draw_buttons(void)
{
    static const int icons[BUTTONS] = { ICON_PREVIOUS, ICON_PLAY, ICON_STOP, ICON_NEXT, ICON_UP, ICON_DOWN,
                                        ICON_LEFT, ICON_RIGHT, ICON_LIST };
    int i;
    for (i = 0; i < BUTTONS; ++i)
        ui_button(4 + i * (button_w() + 4), 2, button_w(), button_h(),
                  i == 1 && music_state() == MUSIC_PLAYING ? ICON_PAUSE : icons[i], 0, i == 8 && listing);
}

static void draw_status(void)
{
    static char line[100];
    if (music_message()[0])
        snprintf(line, sizeof line, "%s", music_message());
    else
        snprintf(line, sizeof line, "ORD %02X/%02X PAT %02X ROW %02X SPD %02X %lu:%02lu %s", view.order,
                 music_current() >= 0 ? SONG_ORDERS : 0, view.pattern, view.row, view.speed, music_seconds() / 60,
                 music_seconds() % 60, music_state() == MUSIC_PAUSED ? "PAUSED" : "YM2149");
    ui_line_text(8, status_y(), ui_width() / ui_cw - 1, line);
}

static void draw_meters(int frames)
{
    int shown = tracks_shown(ui_width()), i, left = 3 * ui_cw + 8;
    static char line[CELL + 4];
    if (listing || music_current() < 0) return;
    for (i = 0; i < shown && first_track + i < SONG_TRACKS; ++i) {
        int track = first_track + i, x = left + i * CELL * ui_cw, width = CELL * ui_cw - 6;
        int voice = music_voice(track), length = view.levels[track] * (width - 4) / 64;
        snprintf(line, sizeof line, "%2d %-5.5s", track + 1, view.muted[track] ? "muted" : song_track_names[track]);
        /* The YM channel that plays the track now follows its name. */
        snprintf(line + 8, sizeof line - 8, " %c", voice < 0 ? ' ' : 'A' + voice);
        ui_line_text(x, head_y(), 10, line);
        if (frames) ui_frame(x, head_y() + ui_ch + 1, width, meter_h());
        if (length > width - 4) length = width - 4;
        ui_fill(x + 2, head_y() + ui_ch + 3, length, meter_h() - 4, 1);
        ui_fill(x + 2 + length, head_y() + ui_ch + 3, width - 4 - length, meter_h() - 4, 0);
    }
}

static void draw_list(void)
{
    int rows = (ui_height() - head_y()) / ui_ch, i, columns = ui_width() / ui_cw - 1;
    static char line[80];
    if (rows < 1) return;
    if (chosen < list_top) list_top = chosen;
    if (chosen >= list_top + rows) list_top = chosen - rows + 1;
    for (i = 0; i < rows; ++i) {
        int at = list_top + i, y = head_y() + i * ui_ch;
        if (at < music_count())
            snprintf(line, sizeof line, "%c%2d %s", at == music_current() ? '>' : ' ', at + 1, music_title(at));
        else
            line[0] = 0;
        ui_line_text(8, y, columns, line);
        if (at == chosen && at < music_count()) ui_invert(8, y, columns * ui_cw, ui_ch);
    }
}

/* What the rows on the screen show, so that playing on only needs the new ones. */
static int drawn_pattern = -1, drawn_row, drawn_rows;

static void draw_row(int i, int rows, int columns, int shown)
{
    static char line[100];
    int row = view.row - rows / 2 + i, k;
    char *to = line;
    line[0] = 0;
    if (row >= 0 && row < music_rows(view.pattern)) {
        sprintf(to, "%02X ", row);
        to += 3;
        for (k = 0; k < shown && first_track + k < SONG_TRACKS; ++k) {
            format_cell(to, music_cell(view.pattern, row, first_track + k));
            to[10] = ' ';
            to += CELL;
        }
        *to = 0;
    }
    ui_line_text(8, rows_y() + i * ui_ch, columns, line);
}

static void draw_rows(int scroll)
{
    int shown = tracks_shown(ui_width()), rows = (ui_height() - rows_y()) / ui_ch, i;
    int columns = ui_width() / ui_cw - 1, moved = view.row - drawn_row, middle = rows / 2;
    if (listing) { draw_list(); return; }
    if (music_current() < 0) {
        ui_line_text(8, rows_y(), columns, "No song loaded. L lists them.");
        return;
    }
    if (scroll && view.pattern == drawn_pattern && rows == drawn_rows && moved > 0 && moved < rows &&
        ui_scroll(8, rows_y(), columns * ui_cw, rows * ui_ch, moved * ui_ch)) {
        if (moved <= middle) ui_invert(8, rows_y() + (middle - moved) * ui_ch, columns * ui_cw, ui_ch);    /* old current row */
        for (i = rows - moved; i < rows; ++i) draw_row(i, rows, columns, shown);
    } else {
        for (i = 0; i < rows; ++i) draw_row(i, rows, columns, shown);
    }
    ui_invert(8, rows_y() + middle * ui_ch, columns * ui_cw, ui_ch);
    for (i = 1; i < shown && first_track + i < SONG_TRACKS; ++i)
        ui_fill(3 * ui_cw + i * CELL * ui_cw + 3, rows_y(), 1, rows * ui_ch, 1);
    drawn_pattern = view.pattern;
    drawn_row = view.row;
    drawn_rows = rows;
}

static void draw(int parts)
{
    if (parts & PART_BUTTONS) draw_buttons();
    if (parts & PART_STATUS) draw_status();
    if (parts & PART_METERS) draw_meters(parts == UI_ALL);
    if (parts & PART_ROWS) draw_rows(parts != UI_ALL && (parts & PART_SCROLL));
}

static void play_chosen(void)
{
    listing = 0;
    if (music_load(chosen)) (void)music_play();
    ui_redraw(&tracker_window, UI_ALL);
}

static void toggle_list(void)
{
    listing = !listing;
    if (listing) {
        chosen = music_current() < 0 ? 0 : music_current();
        list_top = 0;
    }
    ui_redraw(&tracker_window, UI_ALL);
}

static void act(int button)
{
    switch (button) {
    case 0: panels_command(C_PREVIOUS); break;
    case 1: panels_command(C_PLAY); break;
    case 2: panels_command(C_STOP); break;
    case 3: panels_command(C_NEXT); break;
    case 4: music_seek(view.order + 1); break;
    case 5: music_seek(view.order - 1); break;
    case 6: if (first_track > 0) --first_track; ui_redraw(&tracker_window, UI_ALL); break;
    case 7:
        if (music_current() >= 0 && first_track + tracks_shown(tracker_window.work.g_w) < SONG_TRACKS) ++first_track;
        ui_redraw(&tracker_window, UI_ALL);
        break;
    case 8: toggle_list(); break;
    }
}

static void key(int scan, int ascii, int shift)
{
    (void)shift;
    if (listing) {
        int count = music_count();
        if (scan == 0x48 && count) chosen = (chosen + count - 1) % count;
        else if (scan == 0x50 && count) chosen = (chosen + 1) % count;
        else if (ascii == 13) { play_chosen(); return; }
        else if (ascii == 27 || ascii == 'l' || ascii == 'L') { toggle_list(); return; }
        else return;
        ui_redraw(&tracker_window, PART_ROWS);
        return;
    }
    if (scan == 0x4B) act(6);
    else if (scan == 0x4D) act(7);
    else if (ascii == '+' || ascii == '=') act(4);
    else if (ascii == '-') act(5);
    else if (ascii == 'l' || ascii == 'L') toggle_list();
    else if (ascii >= '1' && ascii <= '9') music_toggle_mute(ascii - '1');
    else if (ascii == '0') music_toggle_mute(9);
}

static void click(int x, int y)
{
    if (y >= 2 && y < 2 + button_h()) {
        int button = (x - 4) / (button_w() + 4);
        if (x >= 4 && button < BUTTONS) act(button);
    } else if (listing && y >= head_y()) {
        int at = list_top + (y - head_y()) / ui_ch;
        if (at >= 0 && at < music_count()) { chosen = at; play_chosen(); }
    } else if (y >= head_y() && y < rows_y() && x >= 3 * ui_cw + 8) {
        music_toggle_mute(first_track + (x - 3 * ui_cw - 8) / (CELL * ui_cw));
    }
}

static void opened(void)
{
    if (music_current() < 0 && music_count() > 0) (void)music_load(0);
    (void)music_view(&view);
}

static void closed(void)
{
    listing = 0;
    if (deck_window.handle < 0) music_stop();
}

void tracker_poll(void)
{
    static unsigned long ticks, seconds;
    static int song_shown = -1;
    SongState now;
    int parts = 0;
    unsigned long t;

    if (tracker_window.handle < 0) return;
    t = music_view(&now);
    if (music_current() != song_shown) {
        song_shown = music_current();
        first_track = 0;
        view = now;
        ui_redraw(&tracker_window, UI_ALL);
        return;
    }
    if (music_state() != shown_state) parts |= PART_BUTTONS | PART_STATUS | PART_METERS | PART_ROWS;
    if (now.row != view.row || now.order != view.order) parts |= PART_STATUS | PART_ROWS;
    else if (music_seconds() != seconds) parts |= PART_STATUS;
    if (t != ticks && memcmp(now.levels, view.levels, sizeof now.levels) != 0) parts |= PART_METERS;
    if (memcmp(now.muted, view.muted, sizeof now.muted) != 0) parts |= PART_METERS;
    if (listing) parts &= PART_BUTTONS | PART_STATUS;
    else if ((parts & PART_ROWS) && now.order == view.order && music_state() == shown_state &&
             memcmp(now.muted, view.muted, sizeof now.muted) == 0)
        parts |= PART_SCROLL;
    ticks = t;
    seconds = music_seconds();
    shown_state = music_state();
    view = now;
    if (parts) ui_redraw(&tracker_window, parts);
}

void tracker_setup(void)
{
    tracker_window.title = " Tracker ";
    tracker_window.draw = draw;
    tracker_window.key = key;
    tracker_window.click = click;
    tracker_window.opened = opened;
    tracker_window.closed = closed;
    tracker_window.min_width = 30 * ui_cw;
    tracker_window.min_height = 10 * ui_ch;
    ui_window_add(&tracker_window);
}

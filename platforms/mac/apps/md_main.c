/*
 * Tracker and Tune Deck for the Macintosh: a System 6 and 7 application with two windows over one music engine
 * (mac_music.c). Tune Deck is the player: a cassette deck with turning reels, the time, a spectrum of the channels,
 * transport buttons, position and volume bars and the playlist of every song in the application. The Tracker shows the
 * pattern that is playing, one column a channel, with level meters that mute a channel when clicked.
 *
 * A compact Macintosh (512 x 342, 1 bit) gets black and white art drawn at that size; a colour Macintosh gets colour
 * and, on 640 x 480, both windows side by side.
 *
 * Keys: Space play or pause, Return play the selected song, Up / Down choose a song, Left / Right order (Tune Deck) or
 * channels (Tracker), + / - order, 1-9 and 0 mute, P S N B R as the Control menu, < / > volume, Tab the other window.
 */
#include <Devices.h>
#include <Dialogs.h>
#include <Events.h>
#include <Fonts.h>
#include <MacMemory.h>
#include <Menus.h>
#include <OSUtils.h>
#include <Quickdraw.h>
#include <Resources.h>
#include <TextEdit.h>
#include <ToolUtils.h>
#include <Windows.h>
#include <stdio.h>
#include <string.h>

#include "mac_music.h"
#include "md_art.h"

enum { MENU_APPLE = 128, MENU_FILE, MENU_CONTROL, MENU_WINDOW };
enum { CONTROL_PLAY = 1, CONTROL_STOP, CONTROL_PREVIOUS, CONTROL_NEXT, CONTROL_SEP, CONTROL_REPEAT, CONTROL_LOUDER,
       CONTROL_SOFTER };

/* Tune Deck, in the window's coordinates. */
#define kGeneva 3                            /* the font numbers of the system fonts */
#define kMonaco 4
#define DECK_W 300
#define PANEL_H 108
#define SEEK_Y 112
#define SEEK_H 11
#define BUTTON_Y 128
#define BUTTON_W 30
#define BUTTON_STEP 33
#define BUTTON_H 21
#define VOLUME_X 210
#define LIST_Y 156
#define ITEM_H 12
#define REEL 44
#define REEL_FRAMES 4
#define BARS 16

/* Tracker. */
#define TOOL_Y 3
#define TOOL_W 24
#define TOOL_H 19
#define STATUS_Y 26
#define HEAD_Y 40
#define ROWS_Y 66
#define ROW_H 11
#define NUMBER_W 20
#define CHANNEL_W 72
#define MAX_ROWS 40
#define MAX_SHOWN 12
#define LINE_MAX (3 + 12 * MAX_SHOWN + 1)

enum { INK_TEXT, INK_PAPER, INK_PANEL, INK_DIGIT, INK_SOFT, INK_BAR, INK_BAR_TEXT, INK_FACE, INK_SCREEN, INK_PATTERN,
       INK_BEAT, INK_GREEN, INK_YELLOW, INK_RED, INK_COUNT };

static const RGBColor colours[INK_COUNT] = {
    { 0, 0, 0 }, { 0xFFFF, 0xFFFF, 0xFFFF }, { 0x0800, 0x0C00, 0x2800 }, { 0x3000, 0xFFFF, 0x6000 },
    { 0x4000, 0xD000, 0xE000 }, { 0, 0, 0x8800 }, { 0xFFFF, 0xFFFF, 0xFFFF }, { 0xCCCC, 0xCCCC, 0xCCCC },
    { 0x0400, 0x0400, 0x0800 }, { 0xB000, 0xB800, 0xC000 }, { 0xFFFF, 0xFFFF, 0xFFFF }, { 0x2000, 0xD000, 0x2000 },
    { 0xF000, 0xD000, 0x1000 }, { 0xF000, 0x2000, 0x1000 }
};

static WindowPtr deck_window, tracker_window;
static ControlHandle list_scroll;
static MenuHandle apple_menu, file_menu, control_menu, window_menu;
static Boolean colour, running = true;
static int chosen, list_top;
static SongState view;                       /* what the windows show */
static unsigned long view_ticks, seconds;
static unsigned char bars[BARS];
static int reel_frame;
static BitMap reels[REEL_FRAMES];
static int first_channel;
static char lines[MAX_ROWS][LINE_MAX];
static signed char line_bright[MAX_ROWS];
static int drawn_pattern = -1, drawn_row = -1;
static unsigned long ui_interval = 12;

/* ---- colours ------------------------------------------------------------------------------------------------ */

/* Black and white: the deck's face and the digits on it are white on black, the rest black on white. */
static long mono_colour(int ink)
{
    switch (ink) {
    case INK_PAPER: case INK_DIGIT: case INK_SOFT: case INK_BAR_TEXT: case INK_FACE: case INK_SCREEN: return whiteColor;
    default: return blackColor;
    }
}

static void fore(int ink)
{
    if (colour) RGBForeColor((RGBColor *)&colours[ink]);
    else ForeColor(mono_colour(ink));
}

static void back(int ink)
{
    if (colour) RGBBackColor((RGBColor *)&colours[ink]);
    else BackColor(mono_colour(ink));
}

static void plain(void) { fore(INK_TEXT); back(INK_PAPER); }

static void block(int left, int top, int width, int height, int ink)
{
    Rect r;
    if (width <= 0 || height <= 0) return;
    SetRect(&r, left, top, left + width, top + height);
    fore(ink);
    PaintRect(&r);
}

static void box_outline(int left, int top, int width, int height, int ink)
{
    Rect r;
    SetRect(&r, left, top, left + width, top + height);
    fore(ink);
    FrameRect(&r);
}

static void text_at(int x, int baseline, const char *text)
{
    MoveTo(x, baseline);
    DrawText((Ptr)text, 0, (short)strlen(text));
}

/* Text on its own background, so that a new value replaces the old one without flicker. */
static void label(int x, int top, int width, const char *text, int ink, int paper)
{
    Rect r;
    FontInfo info;
    SetRect(&r, x, top, x + width, top + 12);
    fore(ink);
    back(paper);
    EraseRect(&r);
    GetFontInfo(&info);
    text_at(x, top + 9, text);
    plain();
}

static void small_font(void) { TextFont(kMonaco); TextSize(9); TextFace(0); TextMode(srcOr); }
static void list_font(void) { TextFont(kGeneva); TextSize(9); TextFace(0); TextMode(srcOr); }

/* ---- the reels, drawn once as 1-bit pictures ----------------------------------------------------------------- */

static void make_reels(void)
{
    /* Sine of 0, 10, 20, ... 350 degrees, times 100. */
    static const signed char sine[36] = { 0, 17, 34, 50, 64, 77, 87, 94, 98, 100, 98, 94, 87, 77, 64, 50, 34, 17,
                                          0, -17, -34, -50, -64, -77, -87, -94, -98, -100, -98, -94, -87, -77, -64,
                                          -50, -34, -17 };
    static char pixels[REEL_FRAMES][REEL * 8];
    GrafPtr port, saved;
    GrafPort off;
    int n, k;
    GetPort(&saved);
    OpenPort(&off);
    port = &off;
    for (n = 0; n < REEL_FRAMES; ++n) {
        Rect r, hub;
        reels[n].baseAddr = (Ptr)pixels[n];
        reels[n].rowBytes = 8;
        SetRect(&reels[n].bounds, 0, 0, REEL, REEL);
        SetPortBits(&reels[n]);
        port->portRect = reels[n].bounds;
        RectRgn(port->visRgn, &reels[n].bounds);
        ClipRect(&reels[n].bounds);
        EraseRect(&reels[n].bounds);
        SetRect(&r, 0, 0, REEL, REEL);
        PenSize(2, 2);
        FrameOval(&r);
        PenSize(1, 1);
        InsetRect(&r, 5, 5);
        FrameOval(&r);
        SetRect(&hub, REEL / 2 - 8, REEL / 2 - 8, REEL / 2 + 8, REEL / 2 + 8);
        PenSize(3, 3);
        FrameOval(&hub);
        /* Three spokes; four pictures turn them by 30 degrees each, a third of a turn in all. */
        for (k = 0; k < 3; ++k) {
            int angle = (n * 3 + k * 12) % 36;
            int dx = sine[(angle + 9) % 36], dy = sine[angle];
            MoveTo(REEL / 2 - 1 + dx * 7 / 100, REEL / 2 - 1 + dy * 7 / 100);
            LineTo(REEL / 2 - 1 + dx * 15 / 100, REEL / 2 - 1 + dy * 15 / 100);
        }
        PenSize(1, 1);
    }
    ClosePort(&off);
    SetPort(saved);
}

static void draw_reel(int x, int y, int step)
{
    Rect to;
    SetRect(&to, x, y, x + REEL, y + REEL);
    fore(INK_SOFT);
    back(INK_PANEL);
    CopyBits(&reels[step % REEL_FRAMES], &deck_window->portBits, &reels[0].bounds, &to, srcCopy, NULL);
    plain();
}

/* ---- Tune Deck ---------------------------------------------------------------------------------------------- */

static int window_width(WindowPtr w) { return w->portRect.right - w->portRect.left; }
static int window_height(WindowPtr w) { return w->portRect.bottom - w->portRect.top; }
static int list_rows(void) { return (window_height(deck_window) - LIST_Y - 2) / ITEM_H; }

/* The tape deck's digits: seven segments, a bit each: top, upper right, lower right, bottom, lower left, upper left,
 * middle. */
static void digit(int x, int y, int value)
{
    static const unsigned char segments[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    unsigned char s = segments[value % 10];
    block(x, y, 16, 29, INK_PANEL);
    if (s & 0x01) block(x + 3, y, 10, 3, INK_DIGIT);
    if (s & 0x02) block(x + 13, y + 2, 3, 12, INK_DIGIT);
    if (s & 0x04) block(x + 13, y + 15, 3, 12, INK_DIGIT);
    if (s & 0x08) block(x + 3, y + 26, 10, 3, INK_DIGIT);
    if (s & 0x10) block(x, y + 15, 3, 12, INK_DIGIT);
    if (s & 0x20) block(x, y + 2, 3, 12, INK_DIGIT);
    if (s & 0x40) block(x + 3, y + 13, 10, 3, INK_DIGIT);
    plain();
}

static void deck_time(void)
{
    digit(128, 8, (int)(seconds / 600 % 10));
    digit(148, 8, (int)(seconds / 60 % 10));
    block(169, 16, 3, 3, INK_DIGIT);
    block(169, 27, 3, 3, INK_DIGIT);
    digit(177, 8, (int)(seconds / 10 % 6));
    digit(197, 8, (int)(seconds % 10));
    plain();
}

static void deck_state(void)
{
    small_font();
    label(226, 12, 66, music_state() == MUSIC_PLAYING ? "PLAY" : music_state() == MUSIC_PAUSED ? "PAUSE" : "STOP",
          INK_SOFT, INK_PANEL);
    label(226, 26, 66, music_repeat() ? "REPEAT" : "", INK_SOFT, INK_PANEL);
}

/* The bars in steps of 4 pixels; only the steps that came or went are drawn, unless all of it is. */
static void deck_spectrum(Boolean all)
{
    static unsigned char drawn[BARS];
    int i, k;
    for (i = 0; i < BARS; ++i) {
        int x = 128 + i * 10, steps = (bars[i] * 3 / 4 + 3) / 4;     /* 0..64 -> 0..12 */
        if (all) {
            block(x, 42, 8, 49, INK_PANEL);
            block(x, 92, 8, 1, INK_SOFT);
            drawn[i] = 0;
        }
        for (k = drawn[i]; k < steps; ++k)
            block(x, 89 - k * 4, 8, 3, !colour ? INK_SOFT : k > 9 ? INK_RED : k > 6 ? INK_YELLOW : INK_GREEN);
        for (k = steps; k < drawn[i]; ++k) block(x, 89 - k * 4, 8, 3, INK_PANEL);
        drawn[i] = (unsigned char)steps;
    }
    plain();
}

static void deck_title(void)
{
    char text[64];
    Str255 line;
    Rect r;
    int width = window_width(deck_window) - 16;
    if (music_message()[0]) sprintf(text, "%.48s", music_message());
    else if (music_current() >= 0) sprintf(text, "%d. %.40s", music_current() + 1, music_title(music_current()));
    else sprintf(text, "No tape in the deck");
    list_font();
    TextFace(bold);
    SetRect(&r, 8, 95, 8 + width, 107);
    fore(INK_DIGIT);
    back(INK_PANEL);
    EraseRect(&r);
    line[0] = (unsigned char)strlen(text);
    memcpy(line + 1, text, line[0]);
    while (line[0] > 1 && StringWidth(line) > width) --line[0];
    MoveTo(8, 104);
    DrawString(line);
    TextFace(0);
    plain();
}

static void deck_panel(void)
{
    block(0, 0, window_width(deck_window), PANEL_H, INK_PANEL);
    /* The cassette: a shell with its two reels, the window between them and the tape. */
    box_outline(4, 6, 116, 82, INK_SOFT);
    box_outline(8, 10, 108, 62, INK_SOFT);
    draw_reel(14, 18, reel_frame);
    draw_reel(66, 18, reel_frame + 1);
    fore(INK_SOFT);
    MoveTo(36, 63);
    LineTo(88, 63);
    MoveTo(22, 87);
    LineTo(30, 76);
    LineTo(94, 76);
    LineTo(102, 87);
    box_outline(34, 79, 8, 5, INK_SOFT);
    box_outline(58, 78, 8, 7, INK_SOFT);
    box_outline(82, 79, 8, 5, INK_SOFT);
    deck_time();
    deck_state();
    deck_spectrum(true);
    deck_title();
    plain();
}

static void deck_seek(void)
{
    int width = window_width(deck_window) - 58, orders = music_orders() ? music_orders() : 1;
    int position = (int)((long)(width - 12) * view.order / (orders > 1 ? orders - 1 : 1));
    char text[16];
    block(4, SEEK_Y, width, SEEK_H, INK_PAPER);
    box_outline(4, SEEK_Y + 2, width, SEEK_H - 4, INK_TEXT);
    block(6, SEEK_Y + 4, position, SEEK_H - 8, colour ? INK_BAR : INK_TEXT);
    block(5 + position, SEEK_Y, 10, SEEK_H, INK_TEXT);
    block(7 + position, SEEK_Y + 2, 6, SEEK_H - 4, INK_PAPER);
    small_font();
    sprintf(text, "%d/%d", music_orders() ? view.order + 1 : 0, music_orders());
    label(width + 10, SEEK_Y, 46, text, INK_TEXT, INK_FACE);
}

static void button(int x, int y, int w, int h, int icon)
{
    Rect r;
    SetRect(&r, x, y, x + w, y + h);
    fore(INK_PAPER);
    PaintRoundRect(&r, 8, 8);
    fore(INK_TEXT);
    FrameRoundRect(&r, 8, 8);
    back(INK_PAPER);
    art_icon(icon, (short)(x + (w - ICON_W) / 2), (short)(y + (h - ICON_H) / 2));
    plain();
}

static void deck_buttons(void)
{
    int i;
    for (i = 0; i < 6; ++i) {
        static const int icons[6] = { ICON_PREVIOUS, ICON_PLAY, ICON_PAUSE, ICON_STOP, ICON_NEXT, ICON_REPEAT };
        Rect r;
        button(4 + i * BUTTON_STEP, BUTTON_Y, BUTTON_W, BUTTON_H, icons[i]);
        /* The key that is down stays lit, like a tape deck's. */
        if ((i == 1 && music_state() == MUSIC_PLAYING) || (i == 2 && music_state() == MUSIC_PAUSED) ||
            (i == 5 && music_repeat())) {
            SetRect(&r, 4 + i * BUTTON_STEP + 3, BUTTON_Y + 3, 4 + i * BUTTON_STEP + BUTTON_W - 3, BUTTON_Y + BUTTON_H - 3);
            InvertRect(&r);
        }
    }
}

static void deck_volume(void)
{
    int i, lit = music_volume() / 8;
    for (i = 0; i < 8; ++i) {
        int h = 5 + i * 2, x = VOLUME_X + i * 10, y = BUTTON_Y + BUTTON_H - h;
        block(x, y, 7, h, INK_TEXT);
        if (i >= lit) block(x + 1, y + 1, 5, h - 2, INK_PAPER);
    }
    plain();
}

static void deck_list(void)
{
    int rows = list_rows(), count = music_count(), width = window_width(deck_window) - 15, i;
    char text[64];
    Str255 line;
    box_outline(-1, LIST_Y - 1, width + 2, rows * ITEM_H + 4, INK_TEXT);
    block(0, LIST_Y, width, rows * ITEM_H + 2, INK_PAPER);
    list_font();
    for (i = 0; i < rows && list_top + i < count; ++i) {
        int at = list_top + i, y = LIST_Y + 1 + i * ITEM_H;
        sprintf(text, "%c %2d  %.40s", at == music_current() ? '>' : ' ', at + 1, music_title(at));
        if (at == chosen) block(1, y, width - 2, ITEM_H, INK_BAR);
        fore(at == chosen ? INK_BAR_TEXT : INK_TEXT);
        TextMode(colour ? srcOr : at == chosen ? srcBic : srcOr);
        line[0] = (unsigned char)strlen(text);
        memcpy(line + 1, text, line[0]);
        while (line[0] > 1 && StringWidth(line) > width - 8) --line[0];
        MoveTo(4, y + 10);
        DrawString(line);
    }
    TextMode(srcOr);
    plain();
}

static void deck_scroll_update(void)
{
    int rows = list_rows(), count = music_count(), top = list_top, limit = count - rows;
    if (limit < 0) limit = 0;
    if (top > limit) top = list_top = limit;
    SetControlMaximum(list_scroll, (short)limit);
    SetControlValue(list_scroll, (short)top);
}

static void show_chosen(void)
{
    int rows = list_rows();
    if (chosen < list_top) list_top = chosen;
    if (chosen >= list_top + rows) list_top = chosen - rows + 1;
    deck_scroll_update();
}

static void deck_draw(void)
{
    block(0, PANEL_H, window_width(deck_window), LIST_Y - 1 - PANEL_H, INK_FACE);
    block(0, LIST_Y + list_rows() * ITEM_H + 3, window_width(deck_window) - 15, ITEM_H + 4, INK_FACE);
    deck_panel();
    deck_seek();
    deck_buttons();
    deck_volume();
    deck_list();
    plain();
    DrawControls(deck_window);
}

/* ---- the Tracker -------------------------------------------------------------------------------------------- */

static int channels_shown(void)
{
    int n = (window_width(tracker_window) - NUMBER_W - 2) / CHANNEL_W;
    return n < 1 ? 1 : n > MAX_SHOWN ? MAX_SHOWN : n;
}

static int pattern_rows_shown(void)
{
    int n = (window_height(tracker_window) - ROWS_Y - 2) / ROW_H;
    return n < 1 ? 1 : n > MAX_ROWS ? MAX_ROWS : n;
}

/* The size box of the Tracker window, without the scroll bar lines DrawGrowIcon adds. */
static void tracker_grow_icon(void)
{
    int width = window_width(tracker_window), height = window_height(tracker_window);
    Rect corner;
    RgnHandle saved = NewRgn();
    GetClip(saved);
    SetRect(&corner, width - 15, height - 15, width, height);
    ClipRect(&corner);
    plain();
    DrawGrowIcon(tracker_window);
    SetClip(saved);
    DisposeRgn(saved);
}

static void tracker_forget(void)
{
    memset(lines, 0, sizeof lines);
    memset(line_bright, -1, sizeof line_bright);
    drawn_pattern = drawn_row = -1;
}

static const int tools[9] = { ICON_PREVIOUS, ICON_PLAY, ICON_STOP, ICON_NEXT, ICON_ORDER_DOWN, ICON_ORDER_UP,
                              ICON_LEFT, ICON_RIGHT, ICON_DECK };

static int tool_x(int i) { return 4 + i * (TOOL_W + 3) + (i / 4) * 8; }

static void tracker_toolbar(void)
{
    int i;
    for (i = 0; i < 9; ++i)
        button(tool_x(i), TOOL_Y, TOOL_W, TOOL_H,
               i == 1 && music_state() == MUSIC_PLAYING ? ICON_PAUSE : tools[i]);
}

static void tracker_status(void)
{
    char text[100];
    if (music_message()[0]) sprintf(text, "%.60s", music_message());
    else
        sprintf(text, "ORD %02X/%02X  PAT %02X  ROW %02X  SPD %02X  %lu:%02lu  %.36s", view.order, music_orders(),
                view.pattern, view.row, view.speed, seconds / 60, seconds % 60,
                music_state() == MUSIC_PAUSED ? "PAUSED" : music_title(music_current()));
    small_font();
    label(4, STATUS_Y, window_width(tracker_window) - 6, text, INK_TEXT, INK_FACE);
}

static void tracker_heads(void)
{
    int i, shown = channels_shown();
    char text[24];
    small_font();
    for (i = 0; i < shown; ++i) {
        int channel = first_channel + i, x = NUMBER_W + i * CHANNEL_W;
        if (channel < music_tracks())
            sprintf(text, "%2d %.8s", channel + 1, view.muted[channel] ? "(muted)" : music_track_name(channel));
        else text[0] = 0;
        label(x + 2, HEAD_Y, CHANNEL_W - 4, text, INK_TEXT, INK_FACE);
        box_outline(x + 2, HEAD_Y + 13, CHANNEL_W - 6, 10, INK_TEXT);
    }
}

static void tracker_meters(void)
{
    int i, shown = channels_shown();
    for (i = 0; i < shown; ++i) {
        int channel = first_channel + i, x = NUMBER_W + i * CHANNEL_W + 4, full = CHANNEL_W - 10, k;
        int length = channel < music_tracks() && music_state() == MUSIC_PLAYING ? view.levels[channel] * full / 64 : 0;
        if (length > full) length = full;
        block(x, HEAD_Y + 14, full, 8, INK_PAPER);
        if (!colour) {
            for (k = 0; k + 3 <= length; k += 4) block(x + k, HEAD_Y + 15, 3, 6, INK_TEXT);
        } else {
            int green = full * 6 / 10, yellow = full * 85 / 100;
            block(x, HEAD_Y + 15, length < green ? length : green, 6, INK_GREEN);
            if (length > green) block(x + green, HEAD_Y + 15, (length < yellow ? length : yellow) - green, 6, INK_YELLOW);
            if (length > yellow) block(x + yellow, HEAD_Y + 15, length - yellow, 6, INK_RED);
        }
    }
    plain();
}

/* The pattern that plays, the current row in the middle. Only the lines that changed are drawn; when the song has moved
 * a few rows down, what is there is scrolled. */
static void tracker_pattern(void)
{
    int rows = pattern_rows_shown(), shown = channels_shown(), width = window_width(tracker_window), i, k;
    int middle = rows / 2;
    /* Only the rows wholly above the size box scroll, or it would be dragged up with them; the rest are repainted. */
    int moving = (window_height(tracker_window) - 15 - ROWS_Y) / ROW_H;
    Rect area;

    if (moving > rows) moving = rows;
    SetRect(&area, 0, ROWS_Y, width, ROWS_Y + moving * ROW_H);
    k = view.row - drawn_row;
    if (view.pattern == drawn_pattern && k > 0 && k <= rows / 2 && k < moving && FrontWindow() == tracker_window) {
        RgnHandle damaged = NewRgn();
        back(INK_SCREEN);
        ScrollRect(&area, 0, -ROW_H * k, damaged);
        DisposeRgn(damaged);
        for (i = 0; i + k < moving; ++i) {
            memcpy(lines[i], lines[i + k], LINE_MAX);
            line_bright[i] = line_bright[i + k];
        }
        for (; i < rows; ++i) line_bright[i] = -1;
    }
    drawn_pattern = view.pattern;
    drawn_row = view.row;

    small_font();
    TextMode(srcCopy);
    for (i = 0; i < rows; ++i) {
        static char line[LINE_MAX];
        int row = view.row - middle + i, y = ROWS_Y + i * ROW_H, at = 0;
        int current = i == middle && music_current() >= 0;
        signed char look = (signed char)(current ? 2 : (row & 3) == 0 ? 1 : 0);
        int total = 3 + 12 * shown;
        memset(line, ' ', (size_t)total);
        line[total] = 0;
        if (music_current() >= 0 && row >= 0 && row < music_rows(view.pattern)) {
            sprintf(line, "%02X ", row);
            for (at = 3, k = 0; k < shown; ++k, at += 12) {
                const unsigned char *cell = first_channel + k < music_tracks()
                                                ? music_cell(view.pattern, row, first_channel + k) : NULL;
                if (cell != NULL) format_cell(line + at, cell);
                else memset(line + at, ' ', 10);
                line[at + 10] = line[at + 11] = ' ';
            }
            line[total] = 0;
        }
        if (strcmp(line, lines[i]) == 0 && look == line_bright[i]) continue;
        strcpy(lines[i], line);
        line_bright[i] = look;
        {
            Rect r;
            int paper = current ? (colour ? INK_BAR : INK_TEXT) : INK_SCREEN;
            int ink = current ? INK_BAR_TEXT : !colour ? INK_TEXT : look == 1 ? INK_BEAT : INK_PATTERN;
            SetRect(&r, 0, y, width, y + ROW_H);
            fore(paper);
            PaintRect(&r);
            fore(ink);
            back(paper);
            MoveTo(4, y + 9);
            if (!colour && current) {                /* white letters on the black bar */
                TextMode(srcBic);
                fore(INK_TEXT);
                back(INK_PAPER);
                DrawText(line, 0, (short)total);
                TextMode(srcCopy);
            } else {
                DrawText(line, 0, (short)total);
            }
        }
        if ((i & 3) == 3) music_pump();
        if (y + ROW_H > window_height(tracker_window) - 15) tracker_grow_icon();
    }
    TextMode(srcOr);
    plain();
}

static void tracker_draw(void)
{
    int rows = pattern_rows_shown(), width = window_width(tracker_window), height = window_height(tracker_window);
    block(0, 0, width, ROWS_Y - 1, INK_FACE);
    block(0, ROWS_Y - 1, width, 1, INK_TEXT);
    block(0, ROWS_Y + rows * ROW_H, width, height - ROWS_Y - rows * ROW_H, INK_SCREEN);
    tracker_toolbar();
    tracker_status();
    tracker_heads();
    tracker_meters();
    tracker_forget();
    tracker_pattern();
    tracker_grow_icon();
}

/* ---- following the music ------------------------------------------------------------------------------------ */

static Boolean visible(WindowPtr w) { return ((WindowPeek)w)->visible; }

/* The channels' levels sorted by pitch into bars, falling slowly. */
static void spectrum(void)
{
    int i;
    for (i = 0; i < BARS; ++i) bars[i] = bars[i] > 10 ? (unsigned char)(bars[i] - 10) : 0;
    if (music_state() != MUSIC_PLAYING) return;
    for (i = 0; i < music_tracks(); ++i) {
        int band = (view.pitches[i] / 16 - 30) / 4, level = view.levels[i];
        if (!level) continue;
        if (band < 0) band = 0;
        if (band >= BARS) band = BARS - 1;
        if (bars[band] < level) bars[band] = (unsigned char)level;
        if (band > 0 && bars[band - 1] < level / 2) bars[band - 1] = (unsigned char)(level / 2);
        if (band < BARS - 1 && bars[band + 1] < level / 2) bars[band + 1] = (unsigned char)(level / 2);
    }
}

/* Draws what has changed since the last call; everything that depends on a command when `changed` is set. */
static void refresh(Boolean changed)
{
    static int last_song = -1, last_state = -1, last_order = -1;
    static unsigned long last_seconds;
    GrafPtr saved;
    SongState now;
    unsigned long ticks;
    Boolean moved;

    ticks = music_view(&now);
    moved = ticks != view_ticks || now.row != view.row || now.order != view.order;
    view_ticks = ticks;
    view = now;
    seconds = music_seconds();
    if (music_current() != last_song) {
        last_song = music_current();
        if (last_song >= 0) chosen = last_song;
        if (first_channel >= music_tracks()) first_channel = 0;
        show_chosen();
        changed = true;
    }
    if (music_state() != last_state) changed = true;
    last_state = music_state();
    spectrum();

    GetPort(&saved);
    if (visible(deck_window)) {
        SetPort(deck_window);
        if (changed) {
            deck_draw();
        } else {
            if (music_state() == MUSIC_PLAYING) {
                ++reel_frame;
                draw_reel(14, 18, reel_frame);
                draw_reel(66, 18, reel_frame + 1);
            }
            if (seconds != last_seconds) deck_time();
            deck_spectrum(false);
            if (view.order != last_order) deck_seek();
        }
        music_pump();
    }
    if (visible(tracker_window)) {
        SetPort(tracker_window);
        if (changed) {
            tracker_toolbar();
            tracker_status();
            tracker_heads();
            tracker_meters();
            tracker_forget();
            tracker_pattern();
        } else if (moved) {
            tracker_status();
            tracker_meters();
            music_pump();
            tracker_pattern();
        }
    }
    SetPort(saved);
    last_seconds = seconds;
    last_order = view.order;
}

/* ---- commands ----------------------------------------------------------------------------------------------- */

static void play_chosen(void)
{
    if (music_load(chosen)) (void)music_play();
}

static void play_or_pause(void)
{
    if (music_state() != MUSIC_STOPPED) music_pause();
    else if (music_current() != chosen) play_chosen();
    else (void)music_play();
}

static void choose(int step)
{
    int count = music_count();
    GrafPtr saved;
    if (!count) return;
    chosen = (chosen + step + count) % count;
    show_chosen();
    if (!visible(deck_window)) return;
    GetPort(&saved);
    SetPort(deck_window);
    deck_list();
    DrawControls(deck_window);
    SetPort(saved);
}

static void show_window(WindowPtr w)
{
    ShowWindow(w);
    SelectWindow(w);
}

static void scroll_channels(int step)
{
    if (first_channel + step >= 0 && first_channel + step + (step > 0 ? channels_shown() : 1) <= music_tracks())
        first_channel += step;
}

/* ---- menus -------------------------------------------------------------------------------------------------- */

static void about(void)
{
    Rect r;
    WindowPtr box;
    GrafPtr saved;
    EventRecord event;
    int x = (qd.screenBits.bounds.right - 320) / 2;
    SetRect(&r, x, 90, x + 320, 200);
    box = NewWindow(NULL, &r, "\p", true, dBoxProc, (WindowPtr)-1, false, 0);
    if (box == NULL) return;
    GetPort(&saved);
    SetPort(box);
    TextFont(systemFont);
    TextSize(12);
    text_at(20, 30, "Tracker and Tune Deck");
    list_font();
    text_at(20, 50, "The songs of this application, on the Macintosh.");
    text_at(20, 64, "Made with ClassicStudio.");
    text_at(20, 92, "Click to continue.");
    SetPort(saved);
    for (;;) {
        music_pump();
        if (WaitNextEvent(mDownMask | keyDownMask, &event, 2, NULL)) break;
    }
    DisposeWindow(box);
}

static void menu_command(long choice)
{
    short menu = HiWord(choice), item = LoWord(choice);
    if (menu == MENU_APPLE) {
        if (item == 1) about();
        else {
            Str255 name;
            GetMenuItemText(apple_menu, item, name);
            OpenDeskAcc(name);
        }
    } else if (menu == MENU_FILE) {
        if (item == 1) {
            WindowPtr front = FrontWindow();
            if (front == deck_window || front == tracker_window) HideWindow(front);
        } else running = false;
    } else if (menu == MENU_CONTROL) {
        switch (item) {
        case CONTROL_PLAY: play_or_pause(); break;
        case CONTROL_STOP: music_stop(); break;
        case CONTROL_PREVIOUS: music_step(-1); break;
        case CONTROL_NEXT: music_step(1); break;
        case CONTROL_REPEAT: music_set_repeat(!music_repeat()); CheckItem(control_menu, item, music_repeat()); break;
        case CONTROL_LOUDER: music_set_volume(music_volume() + 8); break;
        case CONTROL_SOFTER: music_set_volume(music_volume() - 8); break;
        }
        if (item) refresh(true);
    } else if (menu == MENU_WINDOW) {
        show_window(item == 1 ? deck_window : tracker_window);
    }
    HiliteMenu(0);
}

static void make_menus(void)
{
    apple_menu = NewMenu(MENU_APPLE, "\p\024");
    AppendMenu(apple_menu, "\pAbout Tune Deck...;(-");
    AppendResMenu(apple_menu, 'DRVR');
    file_menu = NewMenu(MENU_FILE, "\pFile");
    AppendMenu(file_menu, "\pClose Window/W;Quit/Q");
    control_menu = NewMenu(MENU_CONTROL, "\pControl");
    AppendMenu(control_menu, "\pPlay or Pause/P;Stop/.;Previous Song/B;Next Song/N;(-;Repeat One/R;Louder/=;Softer/-");
    window_menu = NewMenu(MENU_WINDOW, "\pWindow");
    AppendMenu(window_menu, "\pTune Deck/1;Tracker/2");
    InsertMenu(apple_menu, 0);
    InsertMenu(file_menu, 0);
    InsertMenu(control_menu, 0);
    InsertMenu(window_menu, 0);
    DrawMenuBar();
}

/* ---- the mouse and the keyboard ------------------------------------------------------------------------------ */

static pascal void scroll_action(ControlHandle control, short part)
{
    int step = 0, value;
    if (part == inUpButton) step = -1;
    else if (part == inDownButton) step = 1;
    else if (part == inPageUp) step = -list_rows();
    else if (part == inPageDown) step = list_rows();
    else return;
    value = GetControlValue(control) + step;
    if (value < 0) value = 0;
    if (value > GetControlMaximum(control)) value = GetControlMaximum(control);
    if (value != list_top) {
        list_top = value;
        SetControlValue(control, (short)value);
        deck_list();
    }
    music_pump();
}

static void deck_click(Point where)
{
    ControlHandle control;
    short part = FindControl(where, deck_window, &control);
    int i, width = window_width(deck_window);
    if (part && control == list_scroll) {
        if (part == inThumb) {
            (void)TrackControl(control, where, NULL);
            list_top = GetControlValue(control);
            deck_list();
        } else {
            (void)TrackControl(control, where, (ControlActionUPP)scroll_action);
        }
        return;
    }
    if (where.v >= SEEK_Y && where.v < SEEK_Y + SEEK_H) {
        if (music_orders() && where.h < width - 54)
            music_seek((int)((long)(where.h - 4) * music_orders() / (width - 58)));
        refresh(true);
    } else if (where.v >= BUTTON_Y && where.v < BUTTON_Y + BUTTON_H) {
        if (where.h >= VOLUME_X && where.h < VOLUME_X + 80) {
            music_set_volume(((where.h - VOLUME_X) / 10 + 1) * 8);
        } else {
            i = (where.h - 4) / BUTTON_STEP;
            if (where.h < 4 || i > 5) return;
            switch (i) {
            case 0: music_step(-1); break;
            case 1:
                if (music_state() == MUSIC_PAUSED) music_pause();
                else if (music_current() != chosen) play_chosen();
                else (void)music_play();
                break;
            case 2: music_pause(); break;
            case 3: music_stop(); break;
            case 4: music_step(1); break;
            case 5: music_set_repeat(!music_repeat()); CheckItem(control_menu, CONTROL_REPEAT, music_repeat()); break;
            }
        }
        refresh(true);
    } else if (where.v >= LIST_Y) {
        int at = list_top + (where.v - LIST_Y - 1) / ITEM_H;
        if (at >= 0 && at < music_count() && at - list_top < list_rows()) {
            if (at == chosen) play_chosen();             /* a second click plays it */
            else chosen = at;
            refresh(true);
        }
    }
}

static void tracker_click(Point where)
{
    int i;
    if (where.v >= TOOL_Y && where.v < TOOL_Y + TOOL_H) {
        for (i = 0; i < 9; ++i)
            if (where.h >= tool_x(i) && where.h < tool_x(i) + TOOL_W) break;
        switch (i) {
        case 0: music_step(-1); break;
        case 1:
            if (music_state() == MUSIC_STOPPED) (void)music_play();
            else music_pause();
            break;
        case 2: music_stop(); break;
        case 3: music_step(1); break;
        case 4: music_seek(view.order - 1); break;
        case 5: music_seek(view.order + 1); break;
        case 6: scroll_channels(-1); break;
        case 7: scroll_channels(1); break;
        case 8: show_window(deck_window); break;
        default: return;
        }
        refresh(true);
    } else if (where.v >= HEAD_Y && where.v < ROWS_Y && where.h >= NUMBER_W) {
        music_toggle_mute(first_channel + (where.h - NUMBER_W) / CHANNEL_W);
        refresh(true);
    }
}

static void key(EventRecord *event)
{
    char c = (char)(event->message & charCodeMask);
    WindowPtr front = FrontWindow();
    if (event->modifiers & cmdKey) {
        menu_command(MenuKey(c == '+' ? '=' : c));
        return;
    }
    switch (c) {
    case 9:                                                /* Tab: the other window */
        show_window(front == deck_window ? tracker_window : deck_window);
        return;
    case ' ': play_or_pause(); break;
    case 13: case 3: play_chosen(); break;
    case 30: choose(-1); return;                           /* up */
    case 31: choose(1); return;                            /* down */
    case 28:                                               /* left */
        if (front == tracker_window) scroll_channels(-1);
        else music_seek(view.order - 1);
        break;
    case 29:
        if (front == tracker_window) scroll_channels(1);
        else music_seek(view.order + 1);
        break;
    case 'p': case 'P': music_pause(); break;
    case 's': case 'S': music_stop(); break;
    case 'n': case 'N': music_step(1); break;
    case 'b': case 'B': music_step(-1); break;
    case 'r': case 'R': music_set_repeat(!music_repeat()); CheckItem(control_menu, CONTROL_REPEAT, music_repeat()); break;
    case '+': case '=': music_seek(view.order + 1); break;
    case '-': music_seek(view.order - 1); break;
    case '<': case ',': music_set_volume(music_volume() - 8); break;
    case '>': case '.': music_set_volume(music_volume() + 8); break;
    default:
        if (c >= '1' && c <= '9') music_toggle_mute(c - '1');
        else if (c == '0') music_toggle_mute(9);
        else return;
    }
    refresh(true);
}

static void update(WindowPtr w)
{
    GrafPtr saved;
    GetPort(&saved);
    SetPort(w);
    BeginUpdate(w);
    if (w == deck_window) deck_draw();
    else if (w == tracker_window) tracker_draw();
    EndUpdate(w);
    SetPort(saved);
}

static void mouse_down(EventRecord *event)
{
    WindowPtr window;
    short part = FindWindow(event->where, &window);
    Point where = event->where;
    switch (part) {
    case inMenuBar:
        menu_command(MenuSelect(event->where));
        break;
    case inSysWindow:
        SystemClick(event, window);
        break;
    case inDrag:
        DragWindow(window, event->where, &qd.screenBits.bounds);
        break;
    case inGoAway:
        if (TrackGoAway(window, event->where)) HideWindow(window);
        break;
    case inGrow:
        if (window == tracker_window) {
            Rect limits;
            long size;
            SetRect(&limits, NUMBER_W + CHANNEL_W * 3, ROWS_Y + ROW_H * 5,
                    qd.screenBits.bounds.right, qd.screenBits.bounds.bottom);
            size = GrowWindow(window, event->where, &limits);
            if (size) {
                SizeWindow(window, LoWord(size), HiWord(size), true);
                SetPort(window);
                InvalRect(&window->portRect);
            }
        }
        break;
    case inContent:
        if (window != FrontWindow()) {
            SelectWindow(window);
            break;
        }
        SetPort(window);
        GlobalToLocal(&where);
        if (window == deck_window) deck_click(where);
        else if (window == tracker_window) tracker_click(where);
        break;
    }
}

/* ---- the program -------------------------------------------------------------------------------------------- */

/* The Toolbox calls these while a menu or a window is being dragged: the music goes on. */
static pascal void keep_playing(void) { music_pump(); }

static void make_windows(void)
{
    Rect screen = qd.screenBits.bounds, r, scroll;
    int width = screen.right, height = screen.bottom, top = 40, deck_height, deck_left, track_left, track_width;
    Boolean both = width >= 640 && height >= 400;

    deck_height = height - top - 6;
    if (deck_height > 430) deck_height = 430;
    deck_left = both ? 4 : (width - DECK_W) / 2;
    SetRect(&r, deck_left, top, deck_left + DECK_W, top + deck_height);
    deck_window = colour ? NewCWindow(NULL, &r, "\pTune Deck", false, noGrowDocProc, (WindowPtr)-1, true, 0)
                         : NewWindow(NULL, &r, "\pTune Deck", false, noGrowDocProc, (WindowPtr)-1, true, 0);
    track_left = both ? deck_left + DECK_W + 6 : 4;
    track_width = width - track_left - 4;
    SetRect(&r, track_left, top, track_left + track_width, top + deck_height);
    tracker_window = colour ? NewCWindow(NULL, &r, "\pTracker", false, documentProc, (WindowPtr)-1, true, 0)
                            : NewWindow(NULL, &r, "\pTracker", false, documentProc, (WindowPtr)-1, true, 0);
    SetPort(deck_window);
    {
        int rows = (deck_height - LIST_Y - 2) / ITEM_H;
        SetRect(&scroll, DECK_W - 15, LIST_Y - 1, DECK_W + 1, LIST_Y + rows * ITEM_H + 3);
    }
    list_scroll = NewControl(deck_window, &scroll, "\p", true, 0, 0, 0, scrollBarProc, 0);
    if (both) ShowWindow(tracker_window);
    ShowWindow(deck_window);
    SelectWindow(deck_window);
}

int main(void)
{
    SysEnvRec machine;
    EventRecord event;
    unsigned long last = 0;

    MaxApplZone();
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    FlushEvents(everyEvent, 0);

    memset(&machine, 0, sizeof machine);
    (void)SysEnvirons(1, &machine);
    colour = machine.hasColorQD && (**(**GetMainDevice()).gdPMap).pixelSize >= 4;
    ui_interval = machine.processor >= env68020 ? 5 : 20;

    art_initialize();
    make_reels();
    music_initialize(machine.processor >= env68020);
    make_menus();
    make_windows();
    LMSetMenuHook((ProcPtr)keep_playing);
    LMSetDragHook((ProcPtr)keep_playing);

    while (running) {
        music_pump();
        if (WaitNextEvent(everyEvent, &event, music_state() == MUSIC_PLAYING ? 2 : 20, NULL)) {
            switch (event.what) {
            case mouseDown: mouse_down(&event); break;
            case keyDown: case autoKey: key(&event); break;
            case updateEvt: update((WindowPtr)event.message); break;
            case activateEvt:
                if ((WindowPtr)event.message == tracker_window) {
                    SetPort(tracker_window);
                    tracker_grow_icon();
                }
                break;
            }
        }
        if (TickCount() - last >= ui_interval) {
            last = TickCount();
            music_pump();
            refresh(false);
        }
    }

    LMSetMenuHook(NULL);
    LMSetDragHook(NULL);
    music_shutdown();
    return 0;
}

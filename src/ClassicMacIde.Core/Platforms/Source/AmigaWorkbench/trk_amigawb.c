/*
 * main.c - a MOD tracker and music player in a Workbench window (Amiga 500 and 1200, Kickstart 1.3 and later).
 *
 * The window holds transport buttons, the playlist and the pattern that plays, with a level meter for each of Paula's
 * four channels (and the sample's wave form when the screen is tall enough). The replayer is modplayer.c, which runs
 * from a CIA interrupt, so the music keeps time whatever the window does. It shows patterns and does not edit them.
 *
 * The playlist is the song of the project (song_data.h, written by ClassicStudio from assets/sound), then every
 * ProTracker module (M.K., M!K! or FLT4) in the drawer "songs" beside the program, then the modules opened by hand.
 * A song that reaches its end goes on to the next one unless Repeat is on.
 *
 * Keys: Space play or pause, S stop, N / B next or previous song, R repeat, Up / Down choose a song, Return play it,
 * + / - or Right / Left next or previous position, 1-4 mute a channel, O open a module, C compact player, Q or Esc quit.
 * Mouse: the buttons; a click selects a song and a second click plays it; a click on a channel's head mutes it.
 */
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <graphics/gfxbase.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <string.h>
#include "modplayer.h"
#include "retro_wb.h"
#include "song_data.h"

extern struct GfxBase *GfxBase;          /* opened by retro_wb.c */

#define MAX_SONGS 48
#define PATH_SIZE 108
#define TITLE_SIZE 32

#define LIST_WIDTH 182                   /* the playlist beside the pattern: 22 characters and a scroll bar */
#define FULL_MIN 570                     /* inner width below which only the player is shown */
#define COMPACT_WIDTH 260
#define BUTTON_HEIGHT 14
#define SCOPE_HEIGHT 40

enum { STOPPED, PLAYING, PAUSED };

enum
{
    B_PREVIOUS, B_PLAY, B_STOP, B_NEXT, B_REPEAT, B_BACK, B_FORWARD, B_OPEN, B_COMPACT, BUTTONS
};

enum
{
    M_OPEN = 1, M_ABOUT, M_QUIT, M_PLAY, M_STOP, M_NEXT, M_PREVIOUS, M_REPEAT, M_COMPACT, M_MUTE1, M_MUTE2, M_MUTE3, M_MUTE4
};

static const RwbMenuItem menu[] =
{
    RWB_MENU("Project"),
        RWB_ITEM("Open module...", 'O', M_OPEN),
        RWB_ITEM("About...", 0, M_ABOUT),
        RWB_ITEM("Quit", 'Q', M_QUIT),
    RWB_MENU("Song"),
        RWB_ITEM("Play or pause", 'P', M_PLAY),
        RWB_ITEM("Stop", 'S', M_STOP),
        RWB_ITEM("Next", 'N', M_NEXT),
        RWB_ITEM("Previous", 'B', M_PREVIOUS),
        RWB_ITEM("Repeat this song", 'R', M_REPEAT),
    RWB_MENU("Channel"),
        RWB_ITEM("Mute channel 1", '1', M_MUTE1),
        RWB_ITEM("Mute channel 2", '2', M_MUTE2),
        RWB_ITEM("Mute channel 3", '3', M_MUTE3),
        RWB_ITEM("Mute channel 4", '4', M_MUTE4),
    RWB_MENU("View"),
        RWB_ITEM("Compact player", 'C', M_COMPACT),
    RWB_END
};

typedef struct Song
{
    char path[PATH_SIZE];                /* "" for the built-in song */
    char title[TITLE_SIZE];
} Song;

static RwbWindow *window;
static Song songs[MAX_SONGS];
static int song_count, current = -1, chosen, list_top;
static int state = STOPPED, repeat, ntsc, loaded;
static const char *message = "";

static int last_order = -1, last_row = -1;                   /* to find the end of a song */
static unsigned long played_ticks, played_from;              /* 50 a second */

/* What the window shows now, so that only what changed is drawn. */
static int view_first, view_pattern = -1, shown_row = -1, shown_order = -1;
static int level[4];
static UWORD seen_hits[4];
static UBYTE shown_sample[4];
static unsigned long shown_seconds = ~0UL;

/* The layout, from the size of the window. */
static int compact, list_x, list_y, list_width, list_rows, info_y, body_y;
static int pattern_x, rows_y, rows, cursor, channel_chars, channel_width, scope_y;
static struct { short x, y, width; } buttons[BUTTONS];
static int beat_pen, meter_pen;

static const UWORD note_periods[36] =
{
    856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
    428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
    214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113
};
static const char hex[] = "0123456789ABCDEF";

/* ---- time --------------------------------------------------------------------------------------------------- */

static unsigned long now_ticks(void)
{
    struct DateStamp stamp;
    DateStamp(&stamp);
    return (unsigned long)stamp.ds_Minute * 60UL * 50UL + (unsigned long)stamp.ds_Tick;
}

static unsigned long seconds_played(void)
{
    unsigned long ticks = played_ticks;
    if (state == PLAYING) ticks += now_ticks() - played_from;
    return ticks / 50UL;
}

/* ---- the playlist ------------------------------------------------------------------------------------------- */

static void copy_title(char *to, const char *from, int limit)
{
    int i, n = 0;
    for (i = 0; i < limit && from[i] && n < TITLE_SIZE - 1; ++i)
        if ((unsigned char)from[i] >= ' ') to[n++] = from[i];
    while (n && to[n - 1] == ' ') --n;
    to[n] = 0;
}

static int is_module(const unsigned char *header)
{
    return !memcmp(header + 1080, "M.K.", 4) || !memcmp(header + 1080, "M!K!", 4) || !memcmp(header + 1080, "FLT4", 4);
}

/* Adds a module file, named by its own title or else by the file name; returns its place, -1 when it cannot be added. */
static int add_song(const char *path, const char *name)
{
    char title[21];
    BPTR file;
    int length;
    if (song_count >= MAX_SONGS || strlen(path) >= PATH_SIZE) return -1;
    file = Open((STRPTR)path, MODE_OLDFILE);
    if (!file) return -1;
    memset(title, 0, sizeof title);
    (void)Read(file, title, 20);
    Close(file);
    strcpy(songs[song_count].path, path);
    copy_title(songs[song_count].title, title, 20);
    /* The project's song is also one of the bundled modules when it is the default one: list it once. */
    if (path[0] && !strcmp(songs[song_count].title, songs[0].title)) return -2;
    if (!songs[song_count].title[0]) {
        length = (int)strlen(name);
        if (length > 4 && name[length - 4] == '.') length -= 4;
        copy_title(songs[song_count].title, name, length);
    }
    return song_count++;
}

static void sort_songs(int from)
{
    static Song one;
    int i, j;
    for (i = from + 1; i < song_count; ++i) {
        one = songs[i];
        for (j = i; j > from && strcmp(songs[j - 1].title, one.title) > 0; --j) songs[j] = songs[j - 1];
        songs[j] = one;
    }
}

/* The modules of "songs" beside the program; a program started from a startup script looks on DH1: as well. */
static void find_songs(void)
{
    static const char *const folders[] = { "songs", "DH1:songs" };
    static char path[PATH_SIZE];
    struct Process *process = (struct Process *)FindTask(0);
    APTR requesters = process->pr_WindowPtr;
    struct FileInfoBlock *info = AllocMem(sizeof *info, MEMF_PUBLIC);
    int i, before = song_count;
    process->pr_WindowPtr = (APTR)-1;                        /* no "please insert volume" for a place that is not there */
    for (i = 0; info && i < 2 && song_count == before; ++i) {
        BPTR lock = Lock((STRPTR)folders[i], ACCESS_READ);
        if (!lock) continue;
        if (Examine(lock, info)) {
            while (song_count < MAX_SONGS && ExNext(lock, info)) {
                const char *name = (const char *)info->fib_FileName;
                if (info->fib_DirEntryType >= 0 || strlen(folders[i]) + strlen(name) + 2 > PATH_SIZE) continue;
                if (info->fib_Size <= 1084) continue;
                strcpy(path, folders[i]);
                strcat(path, "/");
                strcat(path, name);
                (void)add_song(path, name);
            }
        }
        UnLock(lock);
    }
    process->pr_WindowPtr = requesters;
    if (info) FreeMem(info, sizeof *info);
    sort_songs(before);
}

/* ---- loading and playing ------------------------------------------------------------------------------------ */

/* The bytes a module needs: header, patterns and samples. A truncated file is filled up with silence. */
static ULONG module_length(const unsigned char *data)
{
    ULONG samples = 0;
    int i, patterns = 0;
    for (i = 0; i < 128; ++i)
        if (data[952 + i] >= patterns) patterns = data[952 + i] + 1;
    for (i = 0; i < 31; ++i)
        samples += (((ULONG)data[20 + i * 30 + 22] << 8) | data[20 + i * 30 + 23]) * 2;
    return 1084 + (ULONG)patterns * 1024 + samples;
}

static int start_module(const unsigned char *data, ULONG size)
{
    mod_state.paused = 1;                                    /* loaded and silent until play */
    if (!mod_start(data, size, ntsc)) {
        message = "No sound: channels in use or too little chip memory";
        return 0;
    }
    mod_state.order = 0;
    mod_state.row = 0;
    mod_state.pattern = data[952];
    return 1;
}

static int load_file(const char *path)
{
    static unsigned char header[1084];
    unsigned char *data = 0;
    ULONG needed = 0;
    LONG size = 0;
    int ok = 0;
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    if (!file) { message = "The file cannot be opened"; return 0; }
    Seek(file, 0, OFFSET_END);
    size = Seek(file, 0, OFFSET_BEGINNING);
    if (size <= 1084 || Read(file, header, 1084) != 1084 || !is_module(header) || !header[950] || header[950] > 128) {
        message = "Not a four channel ProTracker module";
    } else {
        needed = module_length(header);
        data = AllocMem(needed, MEMF_PUBLIC | MEMF_CLEAR);
        if (!data) {
            message = "Too little memory for this module";
        } else {
            LONG rest = (LONG)((ULONG)size < needed ? (ULONG)size : needed) - 1084;
            memcpy(data, header, 1084);
            if (Read(file, data + 1084, rest) == rest) ok = start_module(data, needed);
            else message = "The file cannot be read";
        }
    }
    Close(file);
    if (data) FreeMem(data, needed);
    return ok;
}

static void rewind_view(void)
{
    last_order = last_row = -1;
    played_ticks = 0;
    played_from = now_ticks();
    view_pattern = -1;
}

static void set_title(void)
{
    static char title[64];
    char *end = rwb_append(title, "Tracker", 7);
    if (current >= 0) {
        end = rwb_append(end, " - ", 3);
        end = rwb_append(end, songs[current].title, TITLE_SIZE);
    }
    rwb_set_title(window, title);
}

static int load_song(int index)
{
    int c;
    if (index < 0 || index >= song_count) return 0;
    mod_stop();
    loaded = 0;
    state = STOPPED;
    message = "";
    current = chosen = index;
    loaded = songs[index].path[0] ? load_file(songs[index].path) : start_module(song_mod, sizeof song_mod);
    for (c = 0; c < 4; ++c) { level[c] = 0; shown_sample[c] = 0; seen_hits[c] = mod_state.channel[c].hits; }
    rewind_view();
    set_title();
    return loaded;
}

static void play(void)
{
    if (state == PLAYING) return;
    if (!loaded && !load_song(current < 0 ? 0 : current)) return;
    state = PLAYING;
    played_from = now_ticks();
    mod_pause(0);
}

static void pause_song(void)
{
    if (state != PLAYING) return;
    played_ticks += now_ticks() - played_from;
    state = PAUSED;
    mod_pause(1);
}

static void show_position(int order)
{
    mod_state.order = (UBYTE)order;
    mod_state.row = 0;
    mod_state.pattern = mod_cell(0, 0, 0)[952 - 1084 + order];   /* the order list is in front of the patterns */
}

static void stop_song(void)
{
    if (!loaded) return;
    mod_pause(1);
    mod_jump(0);
    state = STOPPED;
    show_position(0);
    rewind_view();
}

static void seek_song(int by)
{
    int order;
    if (!loaded) return;
    order = (mod_state.order + by + mod_state.length) % mod_state.length;
    mod_jump(order);
    if (state != PLAYING) show_position(order);
    last_order = last_row = -1;
}

/* Another song of the list, playing when one played; a file that does not load is passed over. */
static void step_song(int delta)
{
    int playing = state == PLAYING, tries;
    if (!song_count) return;
    for (tries = 0; tries < song_count; ++tries) {
        int next = ((current < 0 ? 0 : current) + delta + song_count) % song_count;
        if (load_song(next)) break;
        current = next;
    }
    if (playing) play();
}

/* A song that goes back to an earlier position has been played through. */
static void check_end(void)
{
    int order = mod_state.order, row = mod_state.row, ended;
    if (state != PLAYING) return;
    ended = last_order >= 0 && (order < last_order || (mod_state.length == 1 && row < last_row));
    last_order = order;
    last_row = row;
    if (!ended) return;
    if (repeat) {
        played_ticks = 0;
        played_from = now_ticks();
    } else {
        step_song(1);
    }
}

/* ---- layout ------------------------------------------------------------------------------------------------- */

static const char *button_label(int button)
{
    static const char *const labels[BUTTONS] =
        { "|<<", "Play", "Stop", ">>|", "Repeat", "Pos -", "Pos +", "Open...", "Compact" };
    if (button == B_PLAY && state == PLAYING) return "Pause";
    if (button == B_COMPACT && compact) return "Full";
    return labels[button];
}

static void layout(void)
{
    int i, x = 4, y = 2, top, height = window->height;

    compact = window->width < FULL_MIN;
    for (i = 0; i < BUTTONS; ++i) {
        int width = i == B_PLAY ? 5 * 8 + 10 : i == B_COMPACT ? 7 * 8 + 10 : (int)strlen(button_label(i)) * 8 + 10;
        if (x + width > window->width - 4 && x > 4) { x = 4; y += BUTTON_HEIGHT + 2; }
        buttons[i].x = (short)x;
        buttons[i].y = (short)y;
        buttons[i].width = (short)width;
        x += width + (i == B_NEXT || i == B_REPEAT || i == B_FORWARD ? 12 : 4);
    }
    info_y = y + BUTTON_HEIGHT + 3;
    body_y = info_y + 21;

    list_x = 4;
    list_y = body_y;
    list_width = compact ? window->width - 8 : LIST_WIDTH;
    list_rows = (height - list_y - 4) / 9;
    if (list_rows < 1) list_rows = 1;

    pattern_x = list_x + list_width + 4;
    channel_chars = (window->width - pattern_x - 4 - 3 * 8) / 4 / 8;
    if (channel_chars > 19) channel_chars = 19;
    channel_width = channel_chars * 8;
    rows_y = body_y + 17;
    top = height - rows_y - 2;
    scope_y = 0;
    if (top >= 8 * 16 + SCOPE_HEIGHT && height >= 300) {
        scope_y = height - SCOPE_HEIGHT - 2;
        top -= SCOPE_HEIGHT + 4;
    }
    rows = top / 8;
    if (rows < 0) rows = 0;
    cursor = rows / 2;
}

/* ---- drawing ------------------------------------------------------------------------------------------------ */

static void draw_buttons(void)
{
    int i;
    for (i = 0; i < BUTTONS; ++i) {
        const char *label = button_label(i);
        int down = i == B_REPEAT && repeat, length = (int)strlen(label);
        int pen = down ? window->pens.filltext : window->pens.text;
        int paper = down ? window->pens.fill : window->pens.background;
        rwb_fill(window, buttons[i].x, buttons[i].y, buttons[i].width, BUTTON_HEIGHT, paper);
        rwb_box(window, buttons[i].x, buttons[i].y, buttons[i].width, BUTTON_HEIGHT, !down);
        rwb_text(window, (short)(buttons[i].x + (buttons[i].width - length * 8) / 2), (short)(buttons[i].y + 3), label, length,
                 pen, paper);
    }
}

/* One line of text padded to the width of the window, so that it replaces what was there. */
static void draw_line(int y, const char *text, int pen)
{
    static char line[84];
    int chars = (window->width - 8) / 8, length = (int)strlen(text);
    if (chars > 80) chars = 80;
    if (length > chars) length = chars;
    memset(line, ' ', sizeof line);
    memcpy(line, text, length);
    rwb_text(window, 4, (short)y, line, chars, pen, window->pens.background);
}

static void draw_info(void)
{
    static char text[96];
    char *end = text;
    unsigned long seconds = seconds_played();
    shown_seconds = seconds;

    if (message[0]) {
        end = rwb_append(end, message, 80);
    } else if (current >= 0) {
        end = rwb_append(end, state == PLAYING ? "PLAYING " : state == PAUSED ? "PAUSED  " : "STOPPED ", 8);
        end = rwb_append_number(end, seconds / 60);
        end = rwb_append(end, seconds % 60 < 10 ? ":0" : ":", 2);
        end = rwb_append_number(end, seconds % 60);
        end = rwb_append(end, "  ", 2);
        end = rwb_append(end, songs[current].title, TITLE_SIZE);
    }
    draw_line(info_y, text, window->pens.text);

    end = text;
    *end = 0;
    if (loaded) {
        end = rwb_append(end, "Position ", 9);
        end = rwb_append_number(end, mod_state.order + 1UL);
        end = rwb_append(end, "/", 1);
        end = rwb_append_number(end, mod_state.length);
        end = rwb_append(end, "  Row ", 6);
        end = rwb_append_number(end, mod_state.row);
        if (!compact) {
            end = rwb_append(end, "  Pattern ", 10);
            end = rwb_append_number(end, mod_state.pattern);
            end = rwb_append(end, "  Speed ", 8);
            end = rwb_append_number(end, mod_state.speed);
            end = rwb_append(end, "  BPM ", 6);
            end = rwb_append_number(end, mod_state.bpm);
        }
    }
    draw_line(info_y + 10, text, window->pens.text);
}

static void draw_list(void)
{
    static char line[84];
    int i, chars = (list_width - 10) / 8;
    int height = list_rows * 9 + 2;
    if (chars > 80) chars = 80;
    if (chosen < list_top) list_top = chosen;
    if (chosen >= list_top + list_rows) list_top = chosen - list_rows + 1;
    if (list_top > song_count - list_rows) list_top = song_count - list_rows;
    if (list_top < 0) list_top = 0;

    rwb_fill(window, (short)list_x, (short)list_y, (short)list_width, (short)height, window->pens.paper);
    rwb_box(window, (short)list_x, (short)list_y, (short)list_width, (short)height, 0);
    for (i = 0; i < list_rows && list_top + i < song_count; ++i) {
        int at = list_top + i, length;
        int pen = at == chosen ? window->pens.filltext : window->pens.ink;
        int paper = at == chosen ? window->pens.fill : window->pens.paper;
        memset(line, ' ', sizeof line);
        line[0] = at == current ? '>' : ' ';
        length = (int)strlen(songs[at].title);
        if (length > chars - 1) length = chars - 1;
        memcpy(line + 1, songs[at].title, length);
        rwb_text(window, (short)(list_x + 2), (short)(list_y + 1 + i * 9), line, chars, pen, paper);
    }
    if (song_count > list_rows) {                            /* where in the list the window is */
        int track = height - 2;
        int length = track * list_rows / song_count;
        int from = (track - length) * list_top / (song_count - list_rows);
        rwb_fill(window, (short)(list_x + list_width - 6), (short)(list_y + 1 + from), 4, (short)length, window->pens.ink);
    }
}

static void put_hex(char *to, int value)
{
    to[0] = hex[(value >> 4) & 15];
    to[1] = hex[value & 15];
}

/* "C-2 01 A0F", or dots, and on wide screens the sample's name, padded to a channel's width. */
static void format_cell(char *to, const UBYTE *cell)
{
    static const char names[] = "C-C#D-D#E-F-F#G-G#A-A#B-";
    int sample = (cell[0] & 0xF0) | (cell[2] >> 4);
    int period = ((cell[0] & 15) << 8) | cell[1];
    int effect = cell[2] & 15, param = cell[3];
    memcpy(to, "... .. ...         ", channel_chars);
    if (period) {
        int i;
        for (i = 0; i < 35; ++i)
            if (period >= note_periods[i]) break;
        to[0] = names[(i % 12) * 2];
        to[1] = names[(i % 12) * 2 + 1];
        to[2] = (char)('1' + i / 12);
    }
    if (sample) {
        put_hex(to + 4, sample);
        if (channel_chars >= 19 && sample <= 31) {
            const char *name = mod_sample_name(sample);
            int n;
            for (n = 0; n < 7 && name[n] >= ' '; ++n) to[11 + n] = name[n];
        }
    }
    if (effect || param) {
        to[7] = hex[effect];
        put_hex(to + 8, param);
    }
    to[channel_chars - 1] = '|';
}

static void draw_row(int y)
{
    static char text[84];
    int row = view_first + y, c, current_row = y == cursor;
    int paper = current_row ? window->pens.accent : window->pens.ink;
    int pen = current_row || (row & 3) ? window->pens.paper : beat_pen;
    int length = 3 + 4 * channel_chars;
    memset(text, ' ', sizeof text);
    if (loaded && row >= 0 && row < 64) {
        put_hex(text, row);
        for (c = 0; c < 4; ++c) format_cell(text + 3 + c * channel_chars, mod_cell(view_pattern, row, c));
    }
    rwb_text(window, (short)pattern_x, (short)(rows_y + y * 8), text, length, pen, paper);
}

static void draw_pattern(int redraw)
{
    int first, step, y;
    if (compact || !rows) return;
    first = (loaded ? mod_state.row : 0) - cursor;
    step = first - view_first;
    if (!redraw && view_pattern == mod_state.pattern && step >= 0 && step <= 3) {
        int x = window->left + pattern_x, top = window->top + rows_y;
        while (step--) {
            SetBPen(window->rp, window->pens.ink);
            ScrollRaster(window->rp, 0, 8, x, top, x + (3 + 4 * channel_chars) * 8 - 1, top + rows * 8 - 1);
            ++view_first;
            if (cursor) draw_row(cursor - 1);
            draw_row(cursor);
            draw_row(rows - 1);
        }
        return;
    }
    view_pattern = loaded ? mod_state.pattern : 0;
    view_first = first;
    for (y = 0; y < rows; ++y) draw_row(y);
}

static void draw_headers(void)
{
    int c;
    if (compact) return;
    for (c = 0; c < 4; ++c) {
        char text[] = "Chan 0    ";
        int x = pattern_x + 24 + c * channel_width, muted = mod_state.channel[c].muted;
        text[5] = (char)('1' + c);
        if (muted) memcpy(text + 7, "off", 3);
        rwb_text(window, (short)x, (short)body_y, text, 10, muted ? window->pens.error : window->pens.text, window->pens.background);
    }
}

/* The first part of the channel's sample. */
static void draw_scope(int c, int sample)
{
    ULONG length = 0;
    const BYTE *data = loaded ? mod_sample_data(sample, &length) : 0;
    int x = pattern_x + 24 + c * channel_width, width = channel_width - 8, k, middle = scope_y + SCOPE_HEIGHT / 2;
    if (!scope_y || compact || scope_y + SCOPE_HEIGHT > window->height) return;
    rwb_fill(window, (short)x, (short)scope_y, (short)width, SCOPE_HEIGHT, window->pens.ink);
    if (!data || length < 2) return;
    if (length > 512) length = 512;
    SetAPen(window->rp, window->pens.paper);
    Move(window->rp, window->left + x, window->top + middle - data[0] * (SCOPE_HEIGHT / 2 - 2) / 128);
    for (k = 1; k < width; ++k)
        Draw(window->rp, window->left + x + k,
             window->top + middle - data[(ULONG)k * length / width] * (SCOPE_HEIGHT / 2 - 2) / 128);
}

static void draw_meters(int redraw)
{
    int c;
    for (c = 0; c < 4; ++c) {
        int x = pattern_x + 24 + c * channel_width, width = channel_width - 8, want;
        int before = level[c], sample = mod_state.channel[c].sample;
        if (state != PLAYING) level[c] = 0;
        else if (mod_state.channel[c].hits != seen_hits[c]) {
            seen_hits[c] = mod_state.channel[c].hits;
            level[c] = mod_state.channel[c].volume;
        } else if (level[c] > 0) {
            level[c] -= level[c] > 4 ? 4 : level[c];
        }
        if (compact) continue;
        if (redraw || level[c] != before) {
            want = level[c] * width / 64;
            if (want) rwb_fill(window, (short)x, (short)(body_y + 10), (short)want, 5, meter_pen);
            if (want < width) rwb_fill(window, (short)(x + want), (short)(body_y + 10), (short)(width - want), 5, window->pens.shadow);
        }
        if (redraw || sample != shown_sample[c]) {
            shown_sample[c] = (UBYTE)sample;
            draw_scope(c, sample);
        }
    }
}

static void draw_all(void)
{
    layout();
    rwb_fill(window, 0, 0, window->width, window->height, window->pens.background);
    draw_buttons();
    draw_info();
    draw_list();
    draw_headers();
    draw_pattern(1);
    draw_meters(1);
    shown_row = mod_state.row;
    shown_order = mod_state.order;
}

/* ---- commands ----------------------------------------------------------------------------------------------- */

static void toggle_compact(void)
{
    static short full_width, full_height;
    struct Window *w = window->window;
    if (window->width >= FULL_MIN) {
        full_width = w->Width;
        full_height = w->Height;
        SizeWindow(w, COMPACT_WIDTH + w->BorderLeft + w->BorderRight - w->Width, 0);
    } else {
        short width = full_width ? full_width : window->screen->Width;
        short height = full_height ? full_height : w->Height;
        short left = w->LeftEdge, top = w->TopEdge;
        /* Room first: a window cannot grow past the edge of its screen. */
        if (left + width > window->screen->Width) left = (short)(window->screen->Width - width);
        if (top + height > window->screen->Height) top = (short)(window->screen->Height - height);
        MoveWindow(w, left - w->LeftEdge, top - w->TopEdge);
        WaitTOF();                                           /* Intuition moves the window at the next input event */
        WaitTOF();
        SizeWindow(w, width - w->Width, height - w->Height);
    }                                                        /* RWB_EV_RESIZE draws the window again */
}

/* The name after the last "/" or ":" (dos.library's FilePart needs Kickstart 2.0). */
static const char *name_of(const char *path)
{
    const char *name = path;
    for (; *path; ++path)
        if (*path == '/' || *path == ':') name = path + 1;
    return name;
}

static void open_module(void)
{
    static char path[PATH_SIZE];
    int at;
    if (!rwb_file_request(window, "Open a ProTracker module", path, PATH_SIZE)) return;
    at = add_song(path, name_of(path));
    if (at == -2) at = 0;                                    /* the project's song itself */
    else if (at < 0) {
        message = song_count >= MAX_SONGS ? "The playlist is full" : "The file cannot be opened";
        return;
    }
    if (load_song(at)) {
        play();
    } else if (at) {
        --song_count;
        current = chosen = 0;
    }
}

static void mute(int channel)
{
    mod_mute(channel, !mod_state.channel[channel].muted);
}

/* Returns 0 to end the program. */
static int command(int id)
{
    message = "";
    switch (id) {
    case M_OPEN: open_module(); break;
    case M_ABOUT:
        (void)rwb_message(window, "About Tracker",
                          "MOD tracker and music player\nFour channels of ProTracker on Paula\nMade with ClassicStudio", "OK");
        break;
    case M_QUIT: return 0;
    case M_PLAY:
        if (state == PLAYING) pause_song();
        else play();
        break;
    case M_STOP: stop_song(); break;
    case M_NEXT: step_song(1); break;
    case M_PREVIOUS: step_song(-1); break;
    case M_REPEAT: repeat = !repeat; break;
    case M_COMPACT: toggle_compact(); break;
    case M_MUTE1: case M_MUTE2: case M_MUTE3: case M_MUTE4: mute(id - M_MUTE1); break;
    }
    return 1;
}

static void choose_and_play(void)
{
    message = "";
    if (load_song(chosen)) play();
}

static int click(int x, int y)
{
    int i;
    for (i = 0; i < BUTTONS; ++i) {
        if (x < buttons[i].x || x >= buttons[i].x + buttons[i].width || y < buttons[i].y || y >= buttons[i].y + BUTTON_HEIGHT) continue;
        message = "";
        switch (i) {
        case B_PREVIOUS: return command(M_PREVIOUS);
        case B_PLAY: return command(M_PLAY);
        case B_STOP: return command(M_STOP);
        case B_NEXT: return command(M_NEXT);
        case B_REPEAT: return command(M_REPEAT);
        case B_BACK: seek_song(-1); break;
        case B_FORWARD: seek_song(1); break;
        case B_OPEN: return command(M_OPEN);
        case B_COMPACT: return command(M_COMPACT);
        }
        return 1;
    }
    if (x >= list_x && x < list_x + list_width && y > list_y) {
        int at = list_top + (y - list_y - 1) / 9;
        if (at < list_top + list_rows && at < song_count) {
            if (at == chosen) choose_and_play();
            else chosen = at;
        }
    } else if (!compact && x >= pattern_x + 24 && y >= body_y && y < rows_y && channel_width) {
        i = (x - pattern_x - 24) / channel_width;
        if (i < 4) mute(i);
    }
    return 1;
}

static int key(const RwbEvent *event)
{
    int c = event->ascii;
    message = "";
    if (event->raw == RWB_KEY_UP && song_count) chosen = (chosen + song_count - 1) % song_count;
    else if (event->raw == RWB_KEY_DOWN && song_count) chosen = (chosen + 1) % song_count;
    else if (event->raw == RWB_KEY_LEFT || c == '-') seek_song(-1);
    else if (event->raw == RWB_KEY_RIGHT || c == '+' || c == '=') seek_song(1);
    else if (c == 13) choose_and_play();
    else if (c == ' ') return command(M_PLAY);
    else if (c == 's' || c == 'S') return command(M_STOP);
    else if (c == 'n' || c == 'N') return command(M_NEXT);
    else if (c == 'b' || c == 'B') return command(M_PREVIOUS);
    else if (c == 'r' || c == 'R') return command(M_REPEAT);
    else if (c == 'o' || c == 'O') return command(M_OPEN);
    else if (c == 'c' || c == 'C') return command(M_COMPACT);
    else if (c >= '1' && c <= '4') mute(c - '1');
    else if (c == 'q' || c == 'Q' || c == 27) return 0;
    return 1;
}

int main(void)
{
    static const RwbSpec spec = { "Tracker", 0, 0, COMPACT_WIDTH, 120, RWB_SIZABLE, menu };
    int running = 1;

    window = rwb_open(&spec);
    if (!window) return 20;
    ntsc = (GfxBase->DisplayFlags & NTSC) != 0;
    beat_pen = rwb_match_pen(window, 120, 190, 255);
    if (beat_pen == window->pens.ink || beat_pen == window->pens.accent) beat_pen = window->pens.paper;
    /* The meters stand out on the window's background and on their own dark track. */
    meter_pen = rwb_match_pen(window, 255, 140, 0);
    if (meter_pen == window->pens.shadow || meter_pen == window->pens.background) meter_pen = window->pens.paper;

    copy_title(songs[0].title, SONG_TITLE, 60);
    song_count = 1;
    find_songs();
    (void)load_song(0);
    draw_all();
    play();                                                  /* a player plays */
    draw_buttons();
    draw_info();

    while (running) {
        RwbEvent event;
        int redraw = 0, changed = 0;

        if (state == PLAYING) WaitTOF();
        else rwb_wait(window);
        while (running && rwb_next_event(window, &event)) {
            switch (event.type) {
            case RWB_EV_CLOSE: running = 0; break;
            case RWB_EV_REFRESH:
            case RWB_EV_RESIZE: redraw = 1; break;
            case RWB_EV_MENU: running = command(event.id); changed = 1; break;
            case RWB_EV_KEY: running = key(&event); changed = 1; break;
            case RWB_EV_MOUSEDOWN:
                if (event.button == 1) { running = click(event.x, event.y); changed = 1; }
                break;
            default: break;
            }
        }
        if (!running) break;
        {
            int before = current;
            check_end();
            if (current != before) changed = 1;
        }
        if (redraw) {
            draw_all();
            continue;
        }
        if (changed) {
            draw_buttons();
            draw_info();
            draw_list();
            draw_headers();
            draw_pattern(1);
            draw_meters(1);
            shown_row = mod_state.row;
            shown_order = mod_state.order;
            continue;
        }
        if (mod_state.row != shown_row || mod_state.order != shown_order) {
            shown_row = mod_state.row;
            shown_order = mod_state.order;
            draw_pattern(0);
            draw_info();
        } else if (seconds_played() != shown_seconds) {
            draw_info();
        }
        draw_meters(0);
    }

    mod_stop();
    rwb_close(window);
    return 0;
}

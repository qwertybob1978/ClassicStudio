/* Mars Conquest on the native 1-bit screens: Hercules (720 x 348), the compact Macintosh
 * (512 x 342) and the Atari ST with a monochrome monitor (640 x 400). Nothing here goes through the
 * portable 256 x 192 canvas. The game draws into a screen sized bitmap (one bit per pixel, bit 7
 * of a byte is the leftmost pixel, 1 = ink) and the backend of the machine copies the changed rows
 * to the display:
 *
 *   mars_mono_screen()  the bitmap, STRIDE bytes per row
 *   mars_mono_dirty()   tells the backend which rows changed
 *   mars_mono_pointer() mouse position in screen pixels and the held buttons
 */
#include "console.hpp"

#ifdef MARS_NATIVE_MONO

#include <stdlib.h>
#include <string.h>

#include "cms_gfx.hpp"
#include "mars_art.h"
#include "mars_mono_font.h"
#include "art_for.hpp"

extern "C" {
unsigned char *mars_mono_screen(void);
void mars_mono_dirty(short top, short bottom);
unsigned char mars_mono_pointer(short *x, short *y);
}

#if defined(MARS_EDITION_DOS)
/* Hercules: 35 x 21 map cells of 16 x 16, a 160 pixel wide side panel with a 144 x 144 minimap. */
#define MONO_W 720
#define MONO_H 348
#define PANEL_X 560
#define MINI_SCALE 3
#define LIST_ROWS 12
#define LIST_NAME 11
#define LIST_WIDTH 18
#define FRAME_DIVISOR 5
#define CAPTION "HERCULES COMMAND POST"
#define SURVEY_SCALE 6
#elif defined(MARS_EDITION_STMONO)
/* Atari ST monochrome: 30 x 24 map cells, a 160 pixel wide side panel, a 128 x 128 minimap. */
#define MONO_W 640
#define MONO_H 400
#define PANEL_X 480
#define MINI_SCALE 2
#define LIST_ROWS 14
#define LIST_NAME 11
#define LIST_WIDTH 18
#define FRAME_DIVISOR 6
#define CAPTION "MONOCHROME COMMAND DESK"
#define SURVEY_SCALE 4
#else
/* Macintosh Plus, SE and Classic: 23 x 20 map cells, a 144 pixel wide side panel, a 128 x 128
 * minimap (64 x 64 map). */
#define MONO_W 512
#define MONO_H 342
#define PANEL_X 368
#define MINI_SCALE 2
#define LIST_ROWS 14
#define LIST_NAME 9
#define LIST_WIDTH 15
#define FRAME_DIVISOR 6
#define CAPTION "AURELIAN COMMAND DESK"
#define SURVEY_SCALE 4
#endif
#define STRIDE ((MONO_W + 7) / 8)
#define MAP_X_PX 0
#define MAP_Y_PX 12
#define PANEL_W (MONO_W - PANEL_X)
#define MINI_PX (MINI_SCALE * MARS_SIZE)
#define RADAR_X (PANEL_X + (PANEL_W - MINI_PX) / 2)
#define RADAR_Y 18
#define INFO_Y (RADAR_Y + MINI_PX + 8)
#define MENU_Y (INFO_Y + 34)
#define MENU_ROW_H 10
#define MENU_END (MENU_Y + LIST_ROWS * MENU_ROW_H)

namespace mars
{

namespace
{

const char *const ORDER_NAMES[ORDER_ROWS] = {"MOVE", "ATTACK", "HARVEST", "STOP"};

/* How ink goes onto the bitmap. */
enum Ink { CLEAR, SET, XOR };

void apply(unsigned char *at, unsigned char mask, Ink ink)
{
    if (ink == SET) {
        *at = static_cast<unsigned char>(*at | mask);
    } else if (ink == CLEAR) {
        *at = static_cast<unsigned char>(*at & ~mask);
    } else {
        *at = static_cast<unsigned char>(*at ^ mask);
    }
}

void span(unsigned char *row, short x, short w, Ink ink)
{
    short last = static_cast<short>(x + w - 1), first_byte = static_cast<short>(x >> 3),
          last_byte = static_cast<short>(last >> 3), b;
    unsigned char head = static_cast<unsigned char>(0xFF >> (x & 7));
    unsigned char tail = static_cast<unsigned char>(0xFF << (7 - (last & 7)));
    if (w <= 0 || x < 0 || last >= MONO_W) {
        return;
    }
    if (first_byte == last_byte) {
        apply(row + first_byte, static_cast<unsigned char>(head & tail), ink);
        return;
    }
    apply(row + first_byte, head, ink);
    for (b = static_cast<short>(first_byte + 1); b < last_byte; ++b) {
        apply(row + b, 0xFF, ink);
    }
    apply(row + last_byte, tail, ink);
}

void rect(int x, int y, int w, int h, Ink ink)
{
    short r;
    unsigned char *screen = mars_mono_screen();
    if (y < 0 || y + h > MONO_H) {
        return;
    }
    for (r = 0; r < h; ++r) {
        span(screen + static_cast<unsigned>(y + r) * STRIDE, static_cast<short>(x),
             static_cast<short>(w), ink);
    }
    mars_mono_dirty(static_cast<short>(y), static_cast<short>(y + h - 1));
}

void box(int x, int y, int w, int h, Ink ink)
{
    rect(x, y, w, 1, ink);
    rect(x, y + h - 1, w, 1, ink);
    rect(x, y + 1, 1, h - 2, ink);
    rect(x + w - 1, y + 1, 1, h - 2, ink);
}

/* One 16 x 16 cell (two bytes per row); x is a multiple of 8. */
void blit16(int x, int y, const unsigned char *rows)
{
    unsigned char *at = mars_mono_screen() + static_cast<unsigned>(y) * STRIDE + (x >> 3);
    unsigned char r;
    for (r = 0; r < 16; ++r, at += STRIDE) {
        at[0] = rows[r * 2];
        at[1] = rows[r * 2 + 1];
    }
    mars_mono_dirty(static_cast<short>(y), static_cast<short>(y + 15));
}

unsigned char reversed(unsigned char v)
{
    v = static_cast<unsigned char>((v >> 4) | (v << 4));
    v = static_cast<unsigned char>(((v & 0xCC) >> 2) | ((v & 0x33) << 2));
    return static_cast<unsigned char>(((v & 0xAA) >> 1) | ((v & 0x55) << 1));
}

/* 8 x 8 text, x a multiple of 8, padded with spaces to width characters (0 = no padding). */
void write(int x, int y, const char *text, unsigned char width, bool inverse)
{
    unsigned char *at = mars_mono_screen() + static_cast<unsigned>(y) * STRIDE + (x >> 3);
    unsigned char r, code, count = 0, bits;
    while (*text || count < width) {
        code = static_cast<unsigned char>(*text ? *text++ : ' ');
        if (code < 32 || code > 126) {
            code = '?';
        }
        if ((x >> 3) + count >= STRIDE) {
            break;
        }
        for (r = 0; r < 8; ++r) {
            bits = reversed(mono_font[code - 32][r]);
            at[static_cast<unsigned>(r) * STRIDE] =
                inverse ? static_cast<unsigned char>(~bits) : bits;
        }
        ++at;
        ++count;
    }
    mars_mono_dirty(static_cast<short>(y), static_cast<short>(y + 7));
}

/* A label followed by a number, padded to width. */
void label(int x, int y, const char *words, unsigned short value, unsigned char width, bool inverse)
{
    char line[40], digits[6];
    unsigned char at = 0, count = 0;
    while (words[at] && at < width) {
        line[at] = words[at];
        ++at;
    }
    do {
        digits[count++] = static_cast<char>('0' + value % 10);
        value = static_cast<unsigned short>(value / 10);
    } while (value && count < 5);
    while (count && at < width) {
        line[at++] = digits[--count];
    }
    while (at < width) {
        line[at++] = ' ';
    }
    line[width] = '\0';
    write(x, y, line, 0, inverse);
}

/* The patterns of the minimap and the survey map, scale pixels square: 0 unexplored, 1 ground,
 * 2 rock, 3 ferrite, 4 own unit or building, 5 enemy. */
void kind_draw(int x, int y, unsigned char kind, int scale)
{
    int i;
    rect(x, y, scale, scale, CLEAR);
    switch (kind) {
        case 0:
            break;
        case 1:
            rect(x + scale / 2, y + scale / 2, 1, 1, SET);
            break;
        case 2:
            rect(x, y, scale, scale, SET);
            rect(x + scale / 2, y + scale / 2, 1, 1, CLEAR);
            break;
        case 3:
            for (i = 0; i < scale; ++i) {
                rect(x + i, y + i, 1, 1, SET);
            }
            for (i = 0; i < scale; ++i) {
                rect(x + scale - 1 - i, y + i, 1, 1, SET);
            }
            break;
        case 4:
            rect(x, y, scale, scale, SET);
            break;
        default:
            box(x, y, scale, scale, SET);
            if (scale > 2) {
                rect(x + 1, y + 1, scale - 2, scale - 2, CLEAR);
            }
            break;
    }
}

} // namespace

void Console::open_screen()
{
    map_left_ = 0;
    map_top_ = 0;
    columns_ = MARS_VIEW_COLS;
    rows_ = MARS_VIEW_ROWS;
}

Layout Console::screen_layout(unsigned char, unsigned char)
{
    Layout l;
    l.cell = 16;
    l.map_x = MAP_X_PX;
    l.map_y = MAP_Y_PX;
    l.panel_x = PANEL_X;
    l.menu_y = MENU_Y;
    l.menu_end = MENU_END;
    l.menu_row_h = MENU_ROW_H;
    l.radar_x = RADAR_X;
    l.radar_y = RADAR_Y;
    l.radar_span = MINI_PX;
    l.frame_divisor = FRAME_DIVISOR;
    return l;
}

unsigned char Console::pointer(short &x, short &y)
{
    return mars_mono_pointer(&x, &y);
}

void Console::wipe()
{
    memset(mars_mono_screen(), 0, static_cast<unsigned>(STRIDE) * MONO_H);
    mars_mono_dirty(0, MONO_H - 1);
}

/* The cursor is part of the map's bitmap here. */
void Console::hide_cursor()
{
}

void Console::clear_view()
{
    memset(shown_, 255, sizeof(shown_));
    memset(mini_, 255, sizeof(mini_));
    memset(mini_rect_, 255, sizeof(mini_rect_));
}

/* One slot per visible 16 x 16 cell; bit 8 marks the cursor and bit 9 a selected unit. */
void Console::map_view()
{
    const World &w = *world_;
    unsigned char x, y, tile, actor;
    unsigned int cell, slot;
    unsigned short want;
    int px, py;
    for (y = 0; y < rows_; ++y) {
        for (x = 0; x < columns_; ++x) {
            slot = static_cast<unsigned int>(y) * columns_ + x;
            want = 0;
            if (x + view_x_ < w.size() && y + view_y_ < w.size()) {
                cell = w.cell(static_cast<unsigned char>(x + view_x_),
                              static_cast<unsigned char>(y + view_y_));
                tile = art_for(cell);
                want = tile;
                if (tile) {
                    if (x + view_x_ == cursor_x_ && y + view_y_ == cursor_y_) {
                        want = static_cast<unsigned short>(want | 0x100);
                    }
                    actor = static_cast<unsigned char>(w.occupant(cell) & 127);
                    if (actor && w.selected(actor - 1)) {
                        want = static_cast<unsigned short>(want | 0x200);
                    }
                }
            }
            if (shown_[slot] == want) {
                continue;
            }
            shown_[slot] = want;
            px = MAP_X_PX + x * 16;
            py = MAP_Y_PX + y * 16;
            blit16(px, py, mars_pixels[want & 255]);
            if (want & 0x100) {
                box(px, py, 16, 16, XOR);
            }
            if (want & 0x200) {
                /* Corner brackets, inverted over the art so they show on dark and light cells. */
                rect(px + 1, py + 1, 4, 1, XOR);
                rect(px + 1, py + 2, 1, 3, XOR);
                rect(px + 11, py + 1, 4, 1, XOR);
                rect(px + 14, py + 2, 1, 3, XOR);
                rect(px + 1, py + 14, 4, 1, XOR);
                rect(px + 1, py + 11, 1, 3, XOR);
                rect(px + 11, py + 14, 4, 1, XOR);
                rect(px + 14, py + 11, 1, 3, XOR);
            }
        }
    }
}

unsigned char Console::kind_at(unsigned char x, unsigned char y) const
{
    const World &w = *world_;
    unsigned int cell = w.cell(x, y);
    if (!w.explored(cell)) {
        return 0;
    }
    if (w.occupant(cell)) {
        return static_cast<unsigned char>(w.actor((w.occupant(cell) & 127) - 1).team ? 5 : 4);
    }
    if (w.tile(cell) == 7 || w.beacon_at(cell)) {
        return 3;
    }
    return static_cast<unsigned char>(w.ground(cell) ? 1 : 2);
}

void Console::mini_cell(short x, short y, unsigned char u, unsigned char row)
{
    unsigned char kind = kind_at(u, row);
    unsigned int at = static_cast<unsigned int>(row) * MARS_SIZE + u;
    if (mini_[at] == kind) {
        return;
    }
    mini_[at] = kind;
    kind_draw(x + u * MINI_SCALE, y + row * MINI_SCALE, kind, MINI_SCALE);
}

/* Redraws the cells under the frame of the map window. */
void Console::mini_border(short x, short y, unsigned char left, unsigned char top, unsigned char w,
                          unsigned char h)
{
    unsigned char u, v, size = world_->size();
    for (v = top; v < top + h && v < size; ++v) {
        for (u = left; u < left + w && u < size; ++u) {
            if (v == top || v == top + h - 1 || u == left || u == left + w - 1) {
                mini_[static_cast<unsigned int>(v) * MARS_SIZE + u] = 254;
                mini_cell(x, y, u, v);
            }
        }
    }
}

/* Only the cells whose kind changed are redrawn, so the view frame does not flicker. */
void Console::radar(short x, short y)
{
    unsigned char row, u, steps = 4, size = world_->size();
    while (steps--) {
        row = radar_row_;
        if (row >= size) {
            row = 0;
        }
        for (u = 0; u < size; ++u) {
            mini_cell(x, y, u, row);
        }
        radar_row_ = static_cast<unsigned char>(row + 1);
    }
    /* The part of the map the window shows: wipe the old frame's cells when it moved, then draw
     * the frame. */
    if (mini_rect_[0] != 255 && (mini_rect_[0] != view_x_ || mini_rect_[1] != view_y_ ||
                                 mini_rect_[2] != columns_ || mini_rect_[3] != rows_)) {
        mini_border(x, y, mini_rect_[0], mini_rect_[1], mini_rect_[2], mini_rect_[3]);
    }
    mini_rect_[0] = view_x_;
    mini_rect_[1] = view_y_;
    mini_rect_[2] = columns_;
    mini_rect_[3] = rows_;
    box(x + view_x_ * MINI_SCALE, y + view_y_ * MINI_SCALE, columns_ * MINI_SCALE,
        rows_ * MINI_SCALE, SET);
}

/* The order panel of units, or the build list with the prices. */
void Console::menu_draw(short x, short y, unsigned char number)
{
    const World &w = *world_;
    unsigned char i, count = 0, start, k;
    char line[LIST_WIDTH + 1];
    const char *name;
    unsigned short value;
    if (ctx_ == 2 && !menu_) {
        for (count = 0; count < number; ++count) {
            if (count >= ORDER_ROWS) {
                write(x, y + count * MENU_ROW_H, "", LIST_WIDTH, false);
                continue;
            }
            memset(line, ' ', LIST_WIDTH);
            line[LIST_WIDTH] = '\0';
            line[0] = count < 2 && armed_ == (count == 0 ? MOVE : ATTACK) ? '>' : ' ';
            for (k = 0; k < LIST_NAME && ORDER_NAMES[count][k]; ++k) {
                line[k + 1] = ORDER_NAMES[count][k];
            }
            write(x, y + count * MENU_ROW_H, line, 0, line[0] == '>');
        }
        return;
    }
    list_number_ = number;
    start = list_start(number);
    for (count = 0; count < number; ++count) {
        i = list_item(static_cast<unsigned char>(start + count));
        if (i == NONE) {
            break;
        }
        name = mars_stats[i].name;
        memset(line, ' ', LIST_WIDTH);
        line[LIST_WIDTH] = '\0';
        line[0] = i == choice_ ? '>' : (w.available(w.me(), i) ? ' ' : '-');
        for (k = 0; k < LIST_NAME && name[k]; ++k) {
            line[k + 1] = name[k];
        }
        value = mars_stats[i].cost;
        k = LIST_WIDTH;
        do {
            line[--k] = static_cast<char>('0' + value % 10);
            value = static_cast<unsigned short>(value / 10);
        } while (value && k > LIST_NAME + 1);
        write(x, y + count * MENU_ROW_H, line, 0, i == choice_);
    }
    while (count < number) {
        write(x, y + count * MENU_ROW_H, "", LIST_WIDTH, false);
        ++count;
    }
}

/* The line above the map. */
void Console::status(short x, short y, unsigned char width)
{
    const World &w = *world_;
    unsigned char i, chosen = 0;
    char line[80];
    for (i = 0; i < MARS_CAP; ++i) {
        if (w.selected(i)) {
            ++chosen;
        }
    }
    if (placing_ != NONE) {
        write(x, y, "Place on rock: click/SPACE, X cancels", width, false);
        return;
    }
    if (alert_) {
        write(x, y, "THE CASTRUM IS UNDER ATTACK", width, true);
        return;
    }
    if (note_left_) {
        write(x, y, note_, width, true);
        return;
    }
    memset(line, ' ', width);
    line[width] = '\0';
    write(x, y, line, 0, false);
    if (chosen == 1) {
        for (i = 0; i < MARS_CAP; ++i) {
            if (w.actor(i).hp && w.actor(i).team == w.me() && w.selected(i)) {
                break;
            }
        }
        if (i < MARS_CAP) {
            const Actor &a = w.actor(i);
            write(x, y, mars_stats[a.type].name, 0, false);
            label(x + 13 * 8, y, "Health ", a.hp, 12, false);
            label(x + 26 * 8, y, "of ", mars_stats[a.type].hp, 8, false);
            return;
        }
    }
    label(x, y, "Selected ", chosen, 12, false);
    if (w.objective() == MARS_GOAL_SURVIVE) {
        label(x + 13 * 8, y, "Hold s ", static_cast<unsigned short>(w.goal() - w.ticks() / 10), 15,
              false);
    } else {
        label(x + 13 * 8, y, "Ferrite ", w.side(w.me()).mined, 15, false);
    }
    label(x + 29 * 8, y, "HQ ", w.actor(w.headquarters(w.me())).hp, 8, false);
}

void Console::panel(bool update)
{
    const World &w = *world_;
    const Side &side = w.side(w.me());
    short x = static_cast<short>(PANEL_X + 8);
    int y;
    unsigned char row;
    if (update) {
        rect(0, 11, MONO_W, 1, SET);
        rect(PANEL_X, 11, 1, MONO_H - 11, SET);
        write(PANEL_X, 2, " COMMAND DESK", static_cast<unsigned char>(PANEL_W / 8), true);
        status(8, 2, static_cast<unsigned char>((PANEL_X - 8) / 8));
        box(RADAR_X - 2, RADAR_Y - 2, MINI_PX + 4, MINI_PX + 4, SET);
        label(x, INFO_Y, "Credits ", side.credits, LIST_WIDTH, false);
        label(x, INFO_Y + 10, side.power < 0 ? "Power -" : "Power +",
              static_cast<unsigned short>(abs(side.power)), LIST_WIDTH, false);
        rect(PANEL_X, INFO_Y + 22, PANEL_W, 1, SET);
        if (menu_ || ctx_) {
            menu_draw(x, MENU_Y, LIST_ROWS);
        } else {
            static const char *const orders[] = {"ORDERS",        "B  Build menu",  "F  All units",
                                                 "A  Attack",     "S  Stop",        "H  Harvest",
                                                 "V  Survey map", "G  Store group", "1-3 Groups",
                                                 "R  Upgrade",    "M  Sound",       "Q  Quit"};
            for (row = 0; row < LIST_ROWS; ++row) {
                write(x, MENU_Y + row * MENU_ROW_H, row < 12 ? orders[row] : "", LIST_WIDTH,
                      row == 0);
            }
        }
        y = MENU_END + 2;
        if (side.queue.type != NONE) {
            label(x, y, "Building ETA ", static_cast<unsigned short>(side.queue.left / 10),
                  LIST_WIDTH, false);
        } else {
            write(x, y, "Production idle", LIST_WIDTH, false);
        }
    }
    radar(RADAR_X, RADAR_Y);
}

void Console::overview_draw()
{
    const World &w = *world_;
    unsigned char x, y;
    int left = (MONO_W - MARS_SIZE * SURVEY_SCALE) / 2, top = 20;
    for (y = 0; y < w.size(); ++y) {
        for (x = 0; x < w.size(); ++x) {
            kind_draw(left + x * SURVEY_SCALE, top + y * SURVEY_SCALE, kind_at(x, y), SURVEY_SCALE);
        }
    }
    box(left + cursor_x_ * SURVEY_SCALE - 1, top + cursor_y_ * SURVEY_SCALE - 1, SURVEY_SCALE + 2,
        SURVEY_SCALE + 2, XOR);
    box(left - 3, top - 3, MARS_SIZE * SURVEY_SCALE + 6, MARS_SIZE * SURVEY_SCALE + 6, SET);
    write(8, 4, "SURVEY MAP", 0, true);
    write(8, top + MARS_SIZE * SURVEY_SCALE + 8,
          "Dot: ground  Block: rock  X: ferrite  Solid: own  Ring: foe  V: back", 0, false);
}

void Console::briefing(const char *const *lines)
{
    unsigned char i = 0;
    int y = 96;
    wipe();
    box(16, 12, MONO_W - 32, 60, SET);
    box(18, 14, MONO_W - 36, 56, SET);
    blit16(32, 28, mars_pixels[MARS_ART_HEADING_EAGLE]);
    write(64, 26, "M A R S   C O N Q U E S T", 0, false);
    write(64, 44, CAPTION, 0, false);
    while (lines[i][0] && y < MONO_H - 30) {
        write(32, y, lines[i++], 0, false);
        y += 12;
    }
    write(32, MONO_H - 20, "ENTER continue     Q quit", 0, true);
    retro_gfx_present();
}

void Console::plain_text(int column, int row, const char *text)
{
    write(column * 8, row * 8, text, 0, false);
}

void Console::plain_clear()
{
    memset(mars_mono_screen(), 0, static_cast<unsigned>(STRIDE) * MONO_H);
    mars_mono_dirty(0, MONO_H - 1);
}

} // namespace mars

#endif

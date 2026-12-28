/* Mars Conquest on the 256 x 192 canvas: VGA and CGA, the Amiga and the colour screens of the Mac
 * and the Atari ST. The map is made of tiles, the cursor is a sprite; each machine has its own side
 * panel. */
#include "console.hpp"

#ifndef MARS_NATIVE_MONO

#include <stdlib.h>
#include <string.h>

#include "cms_gfx.hpp"
#include "mars_art.h"
#include "art_for.hpp"

/* The pointer of the machines other than MS-DOS comes from the graphics backend. */
#if defined(MARS_EDITION_AMIGA) || defined(MARS_EDITION_MAC) || defined(MARS_EDITION_ST)
extern "C" unsigned char retro_mars_pointer(short *x, short *y);
#endif

#if defined(MARS_EDITION_AMIGA) || defined(MARS_EDITION_ST)
#define MAP_TOP 1
#define MAP_ROWS 20
#define RADAR_X 200
#define RADAR_Y 20
#define RADAR_SPAN 40
#define MENU_ROW 11
#define FRAME_DIVISOR 5
#if defined(MARS_EDITION_AMIGA)
#define CAPTION "PAULA TACTICAL CONSOLE"
#else
#define CAPTION "SHIFTER TACTICAL CONSOLE"
#endif
#elif defined(MARS_EDITION_MAC)
#define MAP_TOP 2
#define MAP_ROWS 20
#define RADAR_X 203
#define RADAR_Y 20
#define RADAR_SPAN 32
#define MENU_ROW 10
#define FRAME_DIVISOR 6
#define CAPTION "AURELIAN COMMAND DESK"
#else
#define MAP_TOP 0
#define MAP_ROWS 21
#define RADAR_X 207
#define RADAR_Y 13
#define RADAR_SPAN 32
#define MENU_ROW 9
#define FRAME_DIVISOR 5
#if defined(GFX_HERC)
#define CAPTION "HERCULES COMMAND POST"
#elif defined(GFX_CGA2) || defined(GFX_CGA4)
#define CAPTION "CGA COMMAND POST"
#else
#define CAPTION "VGA COMMAND POST"
#endif
#endif

namespace mars
{

namespace
{

const char *const ORDER_NAMES[ORDER_ROWS] = {"MOVE", "ATTACK", "HARVEST", "STOP"};

/* A label and a number right aligned in a field. */
void number_field(unsigned char col, unsigned char row, const char *label, unsigned short value,
                  unsigned char color, unsigned char width)
{
    char line[33];
    unsigned char at = 0, pos;
    while (*label && at < width) {
        line[at++] = *label++;
    }
    for (pos = at; pos < width; ++pos) {
        line[pos] = ' ';
    }
    line[width] = '\0';
    pos = width;
    do {
        line[--pos] = static_cast<char>('0' + value % 10);
        value = static_cast<unsigned short>(value / 10);
    } while (value && pos > at);
    retro_gfx_text(col, row, color, line);
}

unsigned short magnitude(short value)
{
    return static_cast<unsigned short>(abs(value));
}

} // namespace

/* The tiles are stored as two pixels to a byte. */
void Console::open_screen()
{
    unsigned char pixels[64];
    unsigned char tile, i, data;
    map_left_ = 0;
    map_top_ = MAP_TOP;
    columns_ = 24;
    rows_ = MAP_ROWS;
    for (tile = 0; tile < MARS_ART_COUNT; ++tile) {
        for (i = 0; i < 32; ++i) {
            data = mars_pixels[tile][i];
            pixels[i * 2] = static_cast<unsigned char>(data & 15);
            pixels[i * 2 + 1] = static_cast<unsigned char>(data >> 4);
        }
        if (tile == MARS_ART_SELECTION) {
            for (i = 0; i < 64; ++i) {
                if (!pixels[i]) {
                    pixels[i] = RETRO_TRANSPARENT;
                }
            }
        }
        retro_gfx_define_tile(tile, pixels);
    }
}

Layout Console::screen_layout(unsigned char map_left, unsigned char map_top)
{
    Layout l;
    l.cell = 8;
    l.map_x = static_cast<short>(map_left * 8);
    l.map_y = static_cast<short>(map_top * 8);
    l.panel_x = 192;
    l.menu_y = MENU_ROW * 8;
    l.menu_end = 160;
    l.menu_row_h = 8;
    l.radar_x = RADAR_X;
    l.radar_y = RADAR_Y;
    l.radar_span = RADAR_SPAN;
    l.frame_divisor = FRAME_DIVISOR;
    return l;
}

unsigned char Console::pointer(short &x, short &y)
{
#if defined(MARS_EDITION_AMIGA) || defined(MARS_EDITION_MAC) || defined(MARS_EDITION_ST)
    return retro_mars_pointer(&x, &y);
#else
#if defined(__DOS__)
    RetroGfxMouse mouse;
    if (retro_gfx_mouse(&mouse) && mouse.inside) {
        x = mouse.x;
        y = mouse.y;
        return static_cast<unsigned char>(mouse.buttons & 3);
    }
#else
    static_cast<void>(x);
    static_cast<void>(y);
#endif
    return 0;
#endif
}

void Console::wipe()
{
    retro_gfx_clear(0);
}

void Console::hide_cursor()
{
    retro_gfx_sprite(0, 0, 0, 255);
}

void Console::clear_view()
{
    memset(shown_, 255, sizeof(shown_));
}

void Console::map_view()
{
    const World &w = *world_;
    unsigned char x, y, tile, cx = cursor_x_, cy = cursor_y_;
    unsigned int cell, slot;
    for (y = 0; y < rows_; ++y) {
        for (x = 0; x < columns_; ++x) {
            cell = w.cell(static_cast<unsigned char>(x + view_x_),
                          static_cast<unsigned char>(y + view_y_));
            slot = static_cast<unsigned int>(y) * columns_ + x;
            tile = static_cast<unsigned char>(
                x + view_x_ >= w.size() || y + view_y_ >= w.size() ? 0 : art_for(cell));
            if (shown_[slot] != tile) {
                shown_[slot] = tile;
                retro_gfx_tile(static_cast<unsigned char>(x + map_left_),
                               static_cast<unsigned char>(y + map_top_), tile);
            }
        }
    }
    if (cx >= view_x_ && cy >= view_y_ && cx < view_x_ + columns_ && cy < view_y_ + rows_) {
        retro_gfx_sprite(0, static_cast<short>((cx - view_x_) * 8 + map_left_ * 8),
                         static_cast<short>((cy - view_y_) * 8 + map_top_ * 8), MARS_ART_SELECTION);
    } else {
        hide_cursor();
    }
}

/* One row of the minimap a frame. */
void Console::radar(short x, short y, unsigned char span)
{
    const World &w = *world_;
    unsigned char u, row = radar_row_, shade, tx, ty, size = w.size();
    unsigned int cell;
    if (row >= span) {
        row = 0;
    }
    if (size == 64) {
        ty = static_cast<unsigned char>(row * 64U / span);
    } else {
        ty = static_cast<unsigned char>(row * size / span);
    }
    for (u = 0; u < span; ++u) {
        tx = static_cast<unsigned char>(u * size / span);
        cell = w.cell(tx, ty);
        shade = 0;
        if (w.explored(cell)) {
            shade = static_cast<unsigned char>(w.ground(cell) ? 11 : 12);
            if (w.tile(cell) == 7) {
                shade = 8;
            }
            if (w.beacon_at(cell)) {
                shade = 1;
            }
            if (w.occupant(cell)) {
                shade =
                    static_cast<unsigned char>(w.actor((w.occupant(cell) & 127) - 1).team ? 3 : 7);
            }
        }
        if (w.distance(cell, w.cell(cursor_x_, cursor_y_)) < 2) {
            shade = 1;
        }
        retro_gfx_fill(static_cast<short>(x + u), static_cast<short>(y + row), 1, 1, shade);
    }
    radar_row_ = static_cast<unsigned char>(row + 1);
}

/* The order panel of units, or the build list. */
void Console::menu_draw(unsigned char col, unsigned char row, unsigned char number)
{
    const World &w = *world_;
    unsigned char i, count = 0, start, k;
    char line[9];
    const char *name;
    if (ctx_ == 2 && !menu_) {
        for (i = 0; i < ORDER_ROWS && i < number; ++i) {
            name = ORDER_NAMES[i];
            memset(line, ' ', 8);
            line[8] = '\0';
            line[0] = armed_ == (i == 0 ? MOVE : ATTACK) && i < 2 ? '>' : ' ';
            for (k = 0; k < 7 && name[k]; ++k) {
                line[k + 1] = name[k];
            }
            retro_gfx_text(col, static_cast<unsigned char>(row + i), 7, line);
        }
        for (; i < number; ++i) {
            retro_gfx_text(col, static_cast<unsigned char>(row + i), 1, "        ");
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
        memset(line, ' ', 8);
        line[8] = '\0';
        line[0] = i == choice_ ? '>' : ' ';
        for (k = 0; k < 7 && name[k]; ++k) {
            line[k + 1] = name[k];
        }
        retro_gfx_text(col, static_cast<unsigned char>(row + count),
                       static_cast<unsigned char>(i == choice_             ? 7
                                                  : w.available(w.me(), i) ? 1
                                                                           : 12),
                       line);
    }
    while (count < number) {
        retro_gfx_text(col, static_cast<unsigned char>(row + count++), 1, "        ");
    }
}

/* The line below the map. */
void Console::status(unsigned char row, unsigned char color)
{
    const World &w = *world_;
    unsigned char i, chosen = 0;
    for (i = 0; i < MARS_CAP; ++i) {
        if (w.selected(i)) {
            ++chosen;
        }
    }
    if (placing_ != NONE) {
        retro_gfx_text(0, row, color, "PLACE ON ROCK  SPACE / CLICK   ");
        return;
    }
    if (alert_) {
        retro_gfx_text(0, row, color, "CASTRUM UNDER ATTACK           ");
        return;
    }
    if (note_left_) {
        retro_gfx_text(0, row, color, note_);
        return;
    }
    if (chosen == 1) {
        for (i = 0; i < MARS_CAP; ++i) {
            if (w.actor(i).hp && w.actor(i).team == w.me() && w.selected(i)) {
                break;
            }
        }
        if (i < MARS_CAP) {
            const Actor &a = w.actor(i);
            char name[15];
            unsigned char k;
            memset(name, ' ', 14);
            name[14] = '\0';
            for (k = 0; k < 14 && mars_stats[a.type].name[k]; ++k) {
                name[k] = mars_stats[a.type].name[k];
            }
            number_field(0, row, "HP", a.hp, color, 7);
            number_field(7, row, "/", mars_stats[a.type].hp, color, 5);
            retro_gfx_text(12, row, color, " ");
            retro_gfx_text(13, row, color, name);
            /* nothing of an earlier message may stay on the line */
            retro_gfx_text(27, row, color, "     ");
            return;
        }
    }
    number_field(0, row, "SEL", chosen, color, 7);
    if (w.objective() == MARS_GOAL_SURVIVE) {
        number_field(8, row, "HOLD SEC", static_cast<unsigned short>(w.goal() - w.ticks() / 10),
                     color, 13);
    } else {
        number_field(8, row, "FERRITE", w.side(w.me()).mined, color, 13);
    }
    number_field(22, row, "HQ", w.actor(w.headquarters(w.me())).hp, color, 8);
    /* The gaps between the three fields: without these, letters of an earlier message stay
     * between the numbers. */
    retro_gfx_text(7, row, color, " ");
    retro_gfx_text(21, row, color, " ");
    retro_gfx_text(30, row, color, "  ");
}

#if defined(MARS_EDITION_AMIGA) || defined(MARS_EDITION_ST)

void Console::panel(bool update)
{
    const World &w = *world_;
    const Side &side = w.side(w.me());
    short progress;
    if (update) {
        retro_gfx_text(0, 0, 7, "AURELIAN TACTICAL  /  RED SECTOR");
        retro_gfx_fill(193, 14, 63, 2, 6);
        retro_gfx_frame(199, 19, 42, 42, 3);
        number_field(24, 8, "CR", side.credits, 7, 8);
        number_field(24, 9, side.power < 0 ? "LOW" : "POW", magnitude(side.power), 3, 8);
        if (menu_ || ctx_) {
            menu_draw(24, 11, 9);
        } else {
            static const char *const HINTS[] = {"B YARD  ", "F GROUP ", "A ORDER ",
                                                "H MINE  ", "R TECH  ", "        ",
                                                "        ", "        ", "        "};
            unsigned char i;
            for (i = 0; i < 9; ++i) {
                retro_gfx_text(24, static_cast<unsigned char>(11 + i), 3, HINTS[i]);
            }
        }
        retro_gfx_frame(196, 163, 56, 5, 12);
        progress =
            side.queue.type == NONE
                ? static_cast<short>(0)
                : static_cast<short>(54UL * (mars_stats[side.queue.type].time - side.queue.left) /
                                     mars_stats[side.queue.type].time);
        retro_gfx_fill(197, 164, 54, 3, 0);
        if (progress) {
            retro_gfx_fill(197, 164, progress, 3, 3);
        }
        status(22, 3);
    }
    radar(RADAR_X, RADAR_Y, RADAR_SPAN);
}

#elif defined(MARS_EDITION_MAC)

void Console::panel(bool update)
{
    const World &w = *world_;
    const Side &side = w.side(w.me());
    if (update) {
        retro_gfx_text(0, 0, 1, "MARS CONQUEST   |   COMMAND DESK");
        retro_gfx_line(0, 12, 255, 12, 1);
        retro_gfx_line(191, 16, 191, 175, 1);
        retro_gfx_frame(202, 19, 34, 34, 1);
        number_field(24, 7, "$", side.credits, 1, 8);
        number_field(24, 8, side.power < 0 ? "-P" : "+P", magnitude(side.power), 1, 8);
        if (menu_ || ctx_) {
            menu_draw(24, 10, 9);
        } else {
            static const char *const HINTS[] = {"ORDERS  ", "B Build ", "F Select", "A Attack",
                                                "S Stop  ", "        ", "        "};
            unsigned char i;
            for (i = 0; i < 7; ++i) {
                retro_gfx_text(24, static_cast<unsigned char>(10 + i), 1, HINTS[i]);
            }
            if (side.queue.type != NONE) {
                number_field(24, 17, "ETA", static_cast<unsigned short>(side.queue.left / 10), 1,
                             8);
            } else {
                retro_gfx_text(24, 17, 1, "        ");
            }
            retro_gfx_text(24, 18, 1, "        ");
        }
        status(23, 1);
    }
    radar(RADAR_X, RADAR_Y, RADAR_SPAN);
}

#else

void Console::panel(bool update)
{
    const World &w = *world_;
    const Side &side = w.side(w.me());
    if (update) {
        retro_gfx_frame(192, 0, 64, 168, 12);
        retro_gfx_tile(24, 0, MARS_ART_HEADING_EAGLE);
        retro_gfx_text(25, 0, 7, "LEGION");
        retro_gfx_frame(206, 12, 34, 34, 15);
        number_field(24, 6, "CR", side.credits, 7, 8);
        number_field(24, 7, side.power < 0 ? "-P" : "PW", magnitude(side.power), 3, 8);
        if (menu_ || ctx_) {
            menu_draw(24, 9, 10);
        } else {
            retro_gfx_text(24, 9, 3, "  BUILD ");
            retro_gfx_text(24, 10, 15, "B  MENU ");
            retro_gfx_text(24, 11, 15, "F  ARMY ");
            retro_gfx_text(24, 12, 15, "A  MOVE ");
            retro_gfx_text(24, 13, 15, "V  MAP  ");
            retro_gfx_text(24, 14, 12, "        ");
            retro_gfx_text(24, 15, 12, "        ");
            if (side.queue.type != NONE) {
                number_field(24, 16, "ETA", static_cast<unsigned short>(side.queue.left / 10), 7,
                             8);
            } else {
                retro_gfx_text(24, 16, 12, "  READY ");
            }
            retro_gfx_text(24, 17, 12, "        ");
            retro_gfx_text(24, 18, 12, "        ");
        }
        status(22, 7);
    }
    radar(RADAR_X, RADAR_Y, RADAR_SPAN);
}

#endif

void Console::overview_draw()
{
    const World &w = *world_;
    unsigned char x, y, color;
    unsigned int cell;
    for (y = 0; y < w.size(); ++y) {
        for (x = 0; x < w.size(); ++x) {
            cell = w.cell(x, y);
            color = 0;
            if (w.explored(cell)) {
                color = static_cast<unsigned char>(w.ground(cell) ? 12 : 11);
                if (w.tile(cell) == 7) {
                    color = 8;
                }
                if (w.beacon_at(cell)) {
                    color = 1;
                }
                if (w.occupant(cell)) {
                    color = static_cast<unsigned char>(
                        w.actor((w.occupant(cell) & 127) - 1).team ? 3 : 7);
                }
            }
            retro_gfx_fill(static_cast<short>(64 + x * 2), static_cast<short>(26 + y * 2), 2, 2,
                           color);
        }
    }
    retro_gfx_frame(static_cast<short>(64 + cursor_x_ * 2), static_cast<short>(26 + cursor_y_ * 2),
                    4, 4, 1);
    retro_gfx_text(0, 0, 7, "SURVEY MAP    V TO RETURN");
}

void Console::briefing(const char *const *lines)
{
    unsigned char row = 7, i = 0;
    retro_gfx_clear(0);
    retro_gfx_tile(2, 2, MARS_ART_HEADING_EAGLE);
    retro_gfx_text(5, 2, 7, "MARS CONQUEST");
    retro_gfx_text(5, 3, 3, CAPTION);
    retro_gfx_line(16, 43, 239, 43, 7);
    while (lines[i][0] && row < 20) {
        retro_gfx_text(1, row++, 1, lines[i++]);
    }
    retro_gfx_text(1, 22, 7, "ENTER CONTINUE     Q QUIT");
    retro_gfx_present();
}

void Console::plain_text(int column, int row, const char *text)
{
    retro_gfx_text(static_cast<unsigned char>(column), static_cast<unsigned char>(row), 1, text);
}

void Console::plain_clear()
{
    retro_gfx_clear(0);
}

} // namespace mars

#endif

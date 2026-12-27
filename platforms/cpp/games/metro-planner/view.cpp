/* Metro Planner: the drawing. The tiles come from metro_art.h (generated from metro.cmsprites). */
#include "view.hpp"

#include <stdio.h>

#include "cms_gfx.hpp"
#include "retro_art.h"
#include "metro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

namespace metro
{

namespace
{

const char *const MONTHS[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char *const KIND_NAMES[] = {"GRASS",      "WATER",       "FOREST", "ROAD",   "HOUSING",
                                  "SHOPS",      "INDUSTRY",    "POWER LINE",       "POWER PLANT",
                                  "PARK",       "POLICE",      "FIRE DEPT",        "RUBBLE",
                                  "FIRE"};
const unsigned char TOOL_ICONS[TOOL_COUNT] = {MA_RES1,  MA_COM1, MA_IND1,   MA_ROAD, MA_WIRE,
                                              MA_PLANT, MA_PARK, MA_POLICE, MA_FIRE, MA_ICON_BULL};

unsigned char heat_tile(unsigned char value)
{
    return static_cast<unsigned char>(MA_HEAT0 + (value >> 6));
}

unsigned char tile_at(const City &city, unsigned short i)
{
    unsigned char k = city.kind(i);
    int x = i % WIDTH;
    if (city.view() != VIEW_NORMAL && k != WATER) {
        bool zone = k == HOUSING || k == SHOPS || k == INDUSTRY;
        if (city.view() == VIEW_POWER && zone) {
            return city.has(i, POWERED) ? MA_HEAT0 : MA_HEAT3;
        }
        if (city.view() == VIEW_POLLUTION) {
            return heat_tile(city.pollution(i));
        }
        if (city.view() == VIEW_CRIME && zone) {
            return heat_tile(city.crime(i));
        }
        if (city.view() == VIEW_VALUE) {
            return static_cast<unsigned char>(MA_HEAT3 - (city.land_value(i) >> 6));
        }
    }
    switch (k) {
        case GRASS:
            return MA_GRASS;
        case WATER:
            return MA_WATER;
        case FOREST:
            return MA_FOREST;
        case ROAD: {
            bool across = (x > 0 && city.kind(static_cast<unsigned short>(i - 1)) == ROAD) ||
                          (x < WIDTH - 1 && city.kind(static_cast<unsigned short>(i + 1)) == ROAD);
            bool down =
                (i >= WIDTH && city.kind(static_cast<unsigned short>(i - WIDTH)) == ROAD) ||
                (i + WIDTH < CELLS && city.kind(static_cast<unsigned short>(i + WIDTH)) == ROAD);
            return across && !down ? MA_ROAD_H : down && !across ? MA_ROAD_V : MA_ROAD;
        }
        case HOUSING:
            return static_cast<unsigned char>(MA_RES0 + city.level(i));
        case SHOPS:
            return static_cast<unsigned char>(MA_COM0 + city.level(i));
        case INDUSTRY:
            return static_cast<unsigned char>(MA_IND0 + city.level(i));
        case WIRE:
            return MA_WIRE;
        case PLANT:
            return MA_PLANT;
        case PARK:
            return MA_PARK;
        case POLICE:
            return MA_POLICE;
        case FIRE_DEPT:
            return MA_FIRE;
        case RUBBLE:
            return MA_RUBBLE;
        default:
            return static_cast<unsigned char>(MA_BURN0 + ((x + (i / WIDTH)) & 1));
    }
}

void draw_bar(unsigned char column, signed char demand, unsigned char color)
{
    short x = static_cast<short>(column * 8);
    short height = static_cast<short>((demand < 0 ? -demand : demand) * 4 / 100);
    retro_gfx_fill(x, 152, 8, 8, RETRO_BLACK);
    retro_gfx_fill(x, 156, 8, 1, RETRO_DARK_GREY);
    if (demand > 0) {
        retro_gfx_fill(static_cast<short>(x + 1), static_cast<short>(156 - height), 6, height,
                       color);
    } else if (demand < 0) {
        retro_gfx_fill(static_cast<short>(x + 1), 157, 6, height, color);
    }
}

const char *legend(unsigned char view)
{
    return view == VIEW_POWER       ? "POWER: RED = NO POWER"
           : view == VIEW_POLLUTION ? "POLLUTION: RED = DIRTY"
           : view == VIEW_CRIME     ? "CRIME: RED = HIGH"
                                    : "LAND VALUE: RED = LOW";
}

} // namespace

bool View::open(const char *title)
{
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < MA_COUNT; ++i) {
        art_define(static_cast<unsigned char>(i), art_metro[i]);
    }
    for (i = 0; i < CELLS; ++i) {
        shown_[i] = 255;
    }
    toolbar_drawn_ = 0;
    drawn_tool_ = 255;
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the whole native screen */
#endif
    return true;
}

void View::draw_map(const City &city)
{
    unsigned short i;
    for (i = 0; i < CELLS; ++i) {
        unsigned char tile = tile_at(city, i);
        if (tile != shown_[i]) {
            shown_[i] = tile;
            retro_gfx_tile(static_cast<unsigned char>(i % WIDTH),
                           static_cast<unsigned char>(MAP_ROW + i / WIDTH), tile);
        }
    }
}

void View::draw_history(const City &city)
{
    int i;
    unsigned short top = 50;
    for (i = 0; i < HISTORY; ++i) {
        if (city.history(i) > top) {
            top = city.history(i);
        }
    }
    retro_gfx_fill(160, 152, 96, 8, RETRO_BLACK);
    for (i = 0; i < HISTORY; ++i) {
        short height = static_cast<short>(static_cast<unsigned long>(city.history(i)) * 8 / top);
        if (height > 0) {
            retro_gfx_fill(static_cast<short>(160 + i * 8), static_cast<short>(160 - height), 7,
                           height, RETRO_LIGHT_GREEN);
        }
    }
}

void View::draw_toolbar(const City &city)
{
    int i;
    char digit[2];
    digit[1] = '\0';
    for (i = 0; i < TOOL_COUNT; ++i) {
        retro_gfx_tile(static_cast<unsigned char>(i * 3), TOOLBAR_ROW, TOOL_ICONS[i]);
        digit[0] = static_cast<char>(i == 9 ? '0' : '1' + i);
        retro_gfx_text(static_cast<unsigned char>(i * 3 + 1), TOOLBAR_ROW, RETRO_LIGHT_GREY,
                       digit);
        if (i == city.tool()) {
            retro_gfx_frame(static_cast<short>(i * 24), TOOLBAR_ROW * 8, 16, 8, RETRO_YELLOW);
        }
    }
    drawn_tool_ = city.tool();
}

void View::draw(const City &city)
{
    char line[40];
    unsigned short cursor =
        static_cast<unsigned short>(city.cursor_y() * WIDTH + city.cursor_x());
    sprintf(line, "$%ld  POP %u  %s %u", city.funds(), static_cast<unsigned>(city.population()),
            MONTHS[city.months() % 12], static_cast<unsigned>(1950 + city.months() / 12));
    gfx_line(0, 0, 32, city.funds() < 0 ? RETRO_ORANGE : RETRO_YELLOW, line);
    draw_map(city);
    retro_gfx_text(0, 19, RETRO_LIGHT_GREEN, "R");
    draw_bar(1, city.housing_demand(), RETRO_LIGHT_GREEN);
    retro_gfx_text(2, 19, RETRO_LIGHT_BLUE, "C");
    draw_bar(3, city.shop_demand(), RETRO_LIGHT_BLUE);
    retro_gfx_text(4, 19, RETRO_YELLOW, "I");
    draw_bar(5, city.industry_demand(), RETRO_YELLOW);
    sprintf(line, "TAX%2u%% APR%3u", static_cast<unsigned>(city.tax()),
            static_cast<unsigned>(city.approval()));
    gfx_line(7, 19, 13,
             city.approval() < tuning[0].approval_floor ? RETRO_ORANGE : RETRO_LIGHT_GREY, line);
    draw_history(city);
    if (drawn_tool_ != city.tool() || !toolbar_drawn_) {
        toolbar_drawn_ = 1;
        draw_toolbar(city);
    }
    if (city.view() != VIEW_NORMAL) {
        gfx_line(0, 21, 32, RETRO_WHITE, legend(city.view()));
    } else {
        sprintf(line, "%s $%u %u,%u %s", tools[city.tool()].name,
                static_cast<unsigned>(tools[city.tool()].cost),
                static_cast<unsigned>(city.cursor_x()), static_cast<unsigned>(city.cursor_y()),
                KIND_NAMES[city.kind(cursor)]);
        gfx_line(0, 21, 32, RETRO_WHITE, line);
    }
    gfx_line(0, 22, 32,
             city.event() >= EVENT_ALARM || city.ending() > WIN ? RETRO_ORANGE : RETRO_LIGHT_GREEN,
             city.note());
    if (city.ending() >= 0) {
        gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "R RESTART  C OTHER CITY  Q QUIT");
    } else {
        gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "N MONTH P RUN V VIEW +- TAX Q");
    }
}

void View::draw_cursor(const City &city)
{
    retro_gfx_sprite(0, static_cast<short>(city.cursor_x() * 8),
                     static_cast<short>((MAP_ROW + city.cursor_y()) * 8), MA_CURSOR);
}

} // namespace metro

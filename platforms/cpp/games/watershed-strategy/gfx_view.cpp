/* Watershed Councils on the graphics layer: terrain cells of 16 x 16 (the 8 x 8 tile repeated
 * 2 x 2), towns as opaque 16 x 16 tiles and units as 16 x 16 sprites, one sprite slot per unit. */
#if RETRO_GRAPHICS

#include <stdio.h>

#define RETRO_ART_WATERSHED
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

const int MAP_COL = (32 - 2 * watershed::WIDTH) / 2;
const int MAP_ROW = 3;
const int BIG_TILES = 16;

void flat_cell(int col, int row, int tile)
{
    retro_gfx_tile((unsigned char)col, (unsigned char)row, (unsigned char)tile);
    retro_gfx_tile((unsigned char)(col + 1), (unsigned char)row, (unsigned char)tile);
    retro_gfx_tile((unsigned char)col, (unsigned char)(row + 1), (unsigned char)tile);
    retro_gfx_tile((unsigned char)(col + 1), (unsigned char)(row + 1), (unsigned char)tile);
}

short cell_x(int cell)
{
    return (short)(MAP_COL * 8 + 16 * (cell % watershed::WIDTH));
}

short cell_y(int cell)
{
    return (short)(MAP_ROW * 8 + 16 * (cell / watershed::WIDTH));
}

} // namespace

namespace watershed
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < WATER_TOWN; ++i) {
        art_define(i, art_watershed[i]);
    }
    for (i = WATER_TOWN; i < WATER_ART_COUNT; ++i) {
        art_define2x((unsigned char)(BIG_TILES + 4 * (i - WATER_TOWN)), art_watershed[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::clear()
{
    retro_gfx_clear(RETRO_BLACK);
}

void View::draw_map(const Session &session)
{
    const Realm &realm = session.realm();
    int x, y, i;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            int cell = y * WIDTH + x;
            int col = MAP_COL + 2 * x;
            int row = MAP_ROW + 2 * y;
            int town;
            flat_cell(col, row, realm.explored(cell) ? realm.terrain(cell) : WATER_FOG);
            town = realm.visible(cell) ? realm.town_at(cell) : -1;
            if (town >= 0) {
                art_cell2x((unsigned char)col, (unsigned char)row,
                           (unsigned char)(BIG_TILES + (realm.town(town).side == PLAYER ? 0 : 4)));
            }
        }
    }
    for (i = 0; i < UNIT_LIMIT; ++i) {
        const Unit &unit = realm.unit(i);
        if (unit.cell == NO_CELL || !realm.visible(unit.cell)) {
            retro_gfx_sprite((unsigned char)i, 0, 0, 255);
            continue;
        }
        retro_gfx_sprite_ex((unsigned char)i, cell_x(unit.cell), cell_y(unit.cell),
                            (unsigned char)(BIG_TILES + 4 * (unit.side == RIVAL   ? 4
                                                             : unit.type == SCOUT ? 2
                                                                                  : 3)),
                            2, 2);
    }
    if (realm.player_unit(session.selected())) {
        int cell = realm.unit(session.selected()).cell;
        retro_gfx_frame(cell_x(cell), cell_y(cell), 16, 16, RETRO_YELLOW);
    }
}

void View::draw(const Session &session)
{
    char text[40];
    const Realm &realm = session.realm();
    const Faction &player = realm.faction(PLAYER);
    gfx_line(0, 0, 20, RETRO_YELLOW, "WATERSHED COUNCILS");
    sprintf(text, "TURN %u/%u", realm.year(), realm.last_year());
    gfx_line(20, 0, 12, RETRO_WHITE, text);
    sprintf(text, "GOLD %u  TOWNS %u  %s %u/9", player.treasury, (unsigned)realm.towns_of(PLAYER),
            player.tech == ALL_TECH ? "DONE"
            : player.study == CROPS ? "CROPS"
                                    : "METAL",
            (unsigned)player.science);
    gfx_line(0, 1, 32, RETRO_LIGHT_GREEN, text);
    if (realm.player_unit(session.selected())) {
        const Unit &unit = realm.unit(session.selected());
        sprintf(text, "%s MOVES %u HP %u", unit.type == SCOUT ? "SCOUT" : "GUARD",
                (unsigned)unit.moves, (unsigned)unit.strength);
    } else {
        sprintf(text, "NO UNIT SELECTED");
    }
    gfx_line(0, 2, 32, RETRO_WHITE, text);
    draw_map(session);
    gfx_line(0, 21, 32, RETRO_LIGHT_GREY, "WASD MOVE G NEXT F FOUND E END");
    gfx_line(0, 22, 32, RETRO_LIGHT_GREY, "B GUARD N SCOUT R STUDY Q QUIT");
    gfx_line(0, 23, 32, RETRO_YELLOW,
             realm.outcome() > 0   ? "COUNCILS UNITED!  1 RESTART"
             : realm.outcome() < 0 ? "THE COUNCIL FELL.  1 RESTART"
                                   : session.notice());
}

} // namespace watershed

#endif

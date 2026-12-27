/* The drawing of Starfall Guard. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_ARCADE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

unsigned char cell_tile(const starfall::World &world, int column, int row)
{
    int index;
    if (row == starfall::GROUND_ROW) {
        return ARC_GROUND;
    }
    index = world.invader_at(column, row);
    if (index >= 0) {
        int kind = index / starfall::COLUMNS;
        return (unsigned char)((kind == 0  ? ARC_SQUID0
                                : kind < 3 ? ARC_CRAB0
                                           : ARC_GRUNT0) +
                               world.pose());
    }
    index = world.shield_at(column, row);
    if (index >= 0 && world.shield(index)) {
        return (unsigned char)(ARC_SHIELD1 - world.shield(index) + 1);
    }
    return ARC_BLANK;
}

} // namespace

namespace starfall
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < ARC_ART_COUNT; ++i) {
        art_define(i, art_arcade[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::draw_field(const World &world)
{
    int column, row;
    unsigned char *shown = shown_;
    for (row = FIELD_TOP; row < FIELD_TOP + FIELD_ROWS; ++row) {
        for (column = 0; column < 32; ++column, ++shown) {
            unsigned char id = cell_tile(world, column, row);
            if (*shown == id + 1) {
                continue;
            }
            *shown = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)column, (unsigned char)row, id);
        }
    }
}

void View::draw_all(World &world)
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    world.redraw_cells();
    gfx_line(0, 0, 32, RETRO_YELLOW, "STARFALL GUARD");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "A D MOVE S STOP SPACE FIRE P R Q");
}

void View::draw_frame(World &world, bool paused)
{
    char text[40];
    int i;
    if (world.take_dirty()) {
        draw_field(world);
    }
    sprintf(text, "SCORE %06lu LIVES %u WAVE %u", world.score(), world.lives(), world.wave());
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(0, 22, 32, RETRO_YELLOW,
             world.outcome() > 0     ? "EARTH IS SAFE! R FOR ANOTHER"
             : world.outcome() < 0   ? "OVERRUN. R TO RETRY"
             : paused                ? "PAUSED"
             : world.getting_ready() ? "GET READY"
                                     : "");
    retro_gfx_sprite(0, world.cannon_x(), CANNON_Y, world.outcome() < 0 ? 255 : ARC_CANNON);
    retro_gfx_sprite(1, world.shot().x, world.shot().y, world.shot().on ? ARC_SHOT : 255);
    for (i = 0; i < BOMBS; ++i) {
        const Object &bomb = world.bomb(i);
        retro_gfx_sprite((unsigned char)(2 + i), bomb.x, bomb.y,
                         bomb.on ? (unsigned char)(ARC_BOMB0 + ((world.frame() >> 2) & 1)) : 255);
    }
    retro_gfx_sprite_ex(5, world.saucer().x, SAUCER_ROW * 8, world.saucer().on ? ARC_UFO_L : 255, 2,
                        1);
    retro_gfx_sprite(6, world.burst().x, world.burst().y, world.burst().on ? ARC_BURST : 255);
}

} // namespace starfall

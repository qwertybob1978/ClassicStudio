/* The drawing of Canyon Strike. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_CANYON
#define RETRO_GFX_LINE_CACHE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace canyon
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < CAN_ART_COUNT; ++i) {
        art_define(i, art_canyon[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::draw_map(const World &world)
{
    int column, row;
    for (column = 0; column < 32; ++column) {
        int at = (int)world.scroll() + column;
        int ceiling = world.ceiling(at);
        int ground = world.ground(at);
        for (row = 0; row < ROWS; ++row) {
            unsigned char id;
            unsigned char &shown = shown_[row * 32 + column];
            if (row < ceiling - 1) {
                id = CAN_ROCK;
            } else if (row == ceiling - 1) {
                id = CAN_CEIL_EDGE;
            } else if (row > ground) {
                id = CAN_ROCK;
            } else if (row == ground) {
                id = CAN_FLOOR_EDGE;
            } else {
                id = (unsigned char)(((at * 5 + row * 11) % 23) == 0 ? CAN_STAR : CAN_SKY);
            }
            if (shown == id + 1) {
                continue;
            }
            shown = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)column, (unsigned char)(TOP + row), id);
        }
    }
}

void View::draw_all(World &world)
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    world.redraw_cells();
    gfx_line(0, 0, 32, RETRO_YELLOW, "CANYON STRIKE");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "WASD FLY X STOP SPACE FIRE P R Q");
}

void View::draw_frame(World &world, bool paused)
{
    char text[40];
    int i;
    if (world.take_dirty()) {
        draw_map(world);
    }
    sprintf(text, "SCORE %06lu LIVES %u", world.score(), world.lives());
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(16, 0, 16, RETRO_YELLOW,
             world.outcome() > 0     ? "CANYON CLEARED! R"
             : world.outcome() < 0   ? "SHOT DOWN. R"
             : paused                ? "PAUSED"
             : world.getting_ready() ? "GET READY"
             : world.boss().on       ? "BOSS!"
                                     : "");
    retro_gfx_sprite_ex(0, world.ship_x(), (short)(TOP * 8 + world.ship_y()),
                        world.ship_shown() ? CAN_SHIP_L : 255, 2, 1);
    for (i = 0; i < SHOTS; ++i) {
        const Shot &shot = world.shot(i);
        retro_gfx_sprite((unsigned char)(1 + i), shot.x, (short)(TOP * 8 + shot.y),
                         shot.on ? CAN_SHOT : 255);
    }
    for (i = 0; i < ENEMIES; ++i) {
        const Enemy &enemy = world.enemy(i);
        retro_gfx_sprite((unsigned char)(3 + i), enemy.x, (short)(TOP * 8 + enemy.y),
                         enemy.on ? (enemy.kind == GUNNER
                                         ? CAN_GUNNER
                                         : (unsigned char)(CAN_DRONE0 + ((world.frame() >> 3) & 1)))
                                  : 255);
    }
    retro_gfx_sprite_ex(6, world.boss().x, (short)(TOP * 8 + world.boss().y),
                        world.boss().on ? CAN_BOSS_TL : 255, 2, 2);
    for (i = 0; i < ENEMY_SHOTS; ++i) {
        const Shot &shot = world.enemy_shot(i);
        retro_gfx_sprite((unsigned char)(7 + i), shot.x, (short)(TOP * 8 + shot.y),
                         shot.on ? CAN_ESHOT : 255);
    }
}

} // namespace canyon

/* The drawing of Ember Ledges. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_LEDGE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

const int ROW = 2;
const int TOP = ROW * 8;

unsigned char tile_of(const ledges::World &world, ledges::Cell kind)
{
    switch (kind) {
        case ledges::WALL:
            return LEDGE_BRICK;
        case ledges::LEDGE:
            return LEDGE_LEDGE;
        case ledges::SPIKE:
            return LEDGE_SPIKE;
        case ledges::GEM:
            return LEDGE_GEM;
        case ledges::DOOR:
            return world.gems() ? LEDGE_DOOR_SHUT : LEDGE_DOOR_OPEN;
        default:
            return LEDGE_AIR;
    }
}

} // namespace

namespace ledges
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < LEDGE_ART_COUNT; ++i) {
        art_define(i, art_ledge[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::draw_level(const World &world)
{
    int x, y;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            unsigned char id = tile_of(world, world.cell(x, y));
            if (shown_[y * WIDTH + x] == id + 1) {
                continue;
            }
            shown_[y * WIDTH + x] = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)x, (unsigned char)(ROW + y), id);
        }
    }
}

void View::draw_all()
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    gfx_line(0, 0, 32, RETRO_YELLOW, "EMBER LEDGES");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "A D WALK S STOP W JUMP P R Q");
}

void View::draw_frame(const World &world, bool paused)
{
    char text[40];
    int i;
    unsigned char hero;
    draw_level(world);
    sprintf(text, "SCORE %06lu LIVES %u GEMS %u L%u", world.score(), world.lives(), world.gems(),
            world.level() + 1);
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(14, 0, 18, RETRO_YELLOW,
             world.outcome() > 0     ? "ALL LEVELS DONE! R"
             : world.outcome() < 0   ? "OUT OF LIVES. R"
             : paused                ? "PAUSED"
             : world.getting_ready() ? "GET READY"
             : world.gems()          ? ""
                                     : "THE DOOR IS OPEN");
    if (!world.on_ground()) {
        hero = world.facing() > 0 ? LEDGE_HERO_JR : LEDGE_HERO_JL;
    } else {
        unsigned step = world.moving() ? world.walk_step() : 0;
        hero = (unsigned char)((world.facing() > 0 ? LEDGE_HERO_R0 : LEDGE_HERO_L0) + step);
    }
    retro_gfx_sprite(0, world.x(), (short)(TOP + world.y()), world.outcome() < 0 ? 255 : hero);
    for (i = 0; i < FOES; ++i) {
        const Foe &foe = world.foe(i);
        retro_gfx_sprite((unsigned char)(1 + i), foe.x(), (short)(TOP + foe.y()),
                         foe.alive() ? (unsigned char)(LEDGE_FOE0 + ((world.frame() >> 3) & 1))
                                     : 255);
    }
}

} // namespace ledges

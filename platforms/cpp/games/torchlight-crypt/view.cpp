/* The drawing of Torchlight Crypt. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_CRYPT
#define RETRO_GFX_LINE_CACHE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

unsigned char tile_of(crypt::Cell kind)
{
    switch (kind) {
        case crypt::WALL:
            return CRYPT_WALL;
        case crypt::TORCH:
            return CRYPT_TORCH;
        case crypt::GATE:
            return CRYPT_GATE;
        case crypt::KEY:
            return CRYPT_KEY;
        case crypt::HEART:
            return CRYPT_HEART;
        case crypt::TREASURE:
            return CRYPT_TREASURE;
        default:
            return CRYPT_FLOOR;
    }
}

} // namespace

namespace crypt
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < CRYPT_ART_COUNT; ++i) {
        art_define(i, art_crypt[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::draw_room(const World &world)
{
    int x, y;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            unsigned char id = tile_of(world.cell(x, y));
            if (shown_[y * WIDTH + x] == id + 1) {
                continue;
            }
            shown_[y * WIDTH + x] = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)x, (unsigned char)(TOP + y), id);
        }
    }
}

void View::draw_all(World &world)
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    world.redraw_cells();
    gfx_line(0, 0, 32, RETRO_YELLOW, "TORCHLIGHT CRYPT");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "WASD WALK X STOP SPACE SWORD PRQ");
}

void View::draw_frame(World &world, bool paused)
{
    char text[40];
    int i;
    unsigned char base, sword;
    int face_x = world.face_x(), face_y = world.face_y();
    if (world.take_dirty()) {
        draw_room(world);
    }
    sprintf(text, "HP %u KEY %c ROOM %u SCORE %05lu", world.hearts(), world.has_key() ? 'Y' : '-',
            world.room() + 1, world.score());
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(16, 0, 16, RETRO_YELLOW,
             world.outcome() > 0   ? "TREASURE FOUND! R"
             : world.outcome() < 0 ? "YOU FELL. R TO RETRY"
             : paused              ? "PAUSED"
                                   : "");
    base = face_x > 0   ? CRYPT_RIGHT0
           : face_x < 0 ? CRYPT_LEFT0
           : face_y < 0 ? CRYPT_UP0
                        : CRYPT_DOWN0;
    base = (unsigned char)(base + (world.walking() ? ((world.frame() >> 2) & 1) : 0));
    retro_gfx_sprite(0, world.x(), (short)(TOP * 8 + world.y()),
                     world.outcome() < 0 || (world.hurting() && (world.frame() & 4)) ? 255 : base);
    sword = face_x > 0   ? CRYPT_SWORD_R
            : face_x < 0 ? CRYPT_SWORD_L
            : face_y < 0 ? CRYPT_SWORD_U
                         : CRYPT_SWORD_D;
    retro_gfx_sprite(1, (short)(world.x() + face_x * 8), (short)(TOP * 8 + world.y() + face_y * 8),
                     world.attacking() ? sword : 255);
    for (i = 0; i < MONSTERS; ++i) {
        const Monster &monster = world.monster(i);
        retro_gfx_sprite((unsigned char)(2 + i), monster.x, (short)(TOP * 8 + monster.y),
                         monster.on ? (unsigned char)((monster.kind ? CRYPT_BAT0 : CRYPT_SLIME0) +
                                                      ((world.frame() >> 3) & 1))
                                    : 255);
    }
}

} // namespace crypt

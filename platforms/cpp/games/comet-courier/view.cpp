/* The drawing of Comet Courier. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_COMET
#define RETRO_GFX_LINE_CACHE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

const int TOP = 2;
const int SPRITE_SHOTS = 1;
const int SPRITE_FOES = 6;
const int SHOWN_FOES = 5;

/* The courier facing left and a crawler facing left are the right-facing tiles mirrored, made at
 * start-up. */
const int HERO_LEFT = CMT_ART_COUNT;
const int CRAWL_LEFT = CMT_ART_COUNT + 8;

void define(int id, const char *const *rows, bool flip)
{
    unsigned char pixels[64];
    int row, column;
    for (row = 0; row < 8; ++row) {
        for (column = 0; column < 8; ++column) {
            char c = rows[row][flip ? 7 - column : column];
            pixels[row * 8 + column] =
                c == '.' ? RETRO_TRANSPARENT : (unsigned char)(c <= '9' ? c - '0' : c - 'a' + 10);
        }
    }
    retro_gfx_define_tile((unsigned char)id, pixels);
}

unsigned char tile_of(const comet::World &world, int column, int row)
{
    switch (world.cell(column, row)) {
        case '#':
            return world.cell(column, row - 1) == '#' ? CMT_DIRT : CMT_GRASS;
        case '=':
            return CMT_PLAT;
        case '^':
            return CMT_SPIKE;
        case '$':
            return CMT_GEM;
        case 'K':
            return CMT_CARD;
        case 'A':
            return CMT_AMMO;
        case '+':
            return CMT_HEART;
        case 'S':
            return CMT_SPRING;
        case 'F':
            return world.flag_raised(column, row) ? CMT_FLAG1 : CMT_FLAG0;
        case 'L':
            return CMT_LOCK;
        case 'X':
            return CMT_EXIT;
        default:
            return CMT_SKY;
    }
}

/* Writes v as n decimal digits at p. */
void digits(char *p, unsigned v, int n)
{
    while (n--) {
        p[n] = (char)('0' + v % 10);
        v /= 10;
    }
}

/* A sprite slot at a position of the view; id 255 hides it. */
void sprite(int slot, int x, int y, int id, int height)
{
    retro_gfx_sprite_ex((unsigned char)slot, (short)x, (short)(TOP * 8 + y), (unsigned char)id, 1,
                        (unsigned char)height);
}

} // namespace

namespace comet
{

bool View::open(const char *title)
{
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < CMT_ART_COUNT; ++i) {
        define(i, art_comet[i], false);
    }
    for (i = 0; i < 8; ++i) {
        define(HERO_LEFT + i, art_comet[CMT_HERO_R0_T + i], true);
    }
    define(CRAWL_LEFT, art_comet[CMT_CRAWL0], true);
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::draw_map(const World &world)
{
    int column, row;
    unsigned char *shown = shown_;
    for (row = 0; row < VIEW_HEIGHT; ++row) {
        for (column = 0; column < VIEW_WIDTH; ++column, ++shown) {
            unsigned char id = tile_of(world, world.camera_x() + column, world.camera_y() + row);
            if (*shown == id + 1) {
                continue;
            }
            *shown = (unsigned char)(id + 1);
            retro_gfx_tile((unsigned char)column, (unsigned char)(TOP + row), id);
        }
    }
}

void View::draw_all(World &world)
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    world.redraw_cells();
    gfx_line(0, 0, 32, RETRO_YELLOW, "COMET COURIER");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "AD RUN W JUMP S STOP SPACE FIRE");
}

void View::draw_status(const World &world, bool paused)
{
    char text[33];
    const Courier &courier = world.courier();
    memset(text, ' ', 32);
    text[32] = 0;
    digits(text, world.score(), 5);
    text[6] = 'H';
    text[7] = (char)('0' + courier.hp);
    text[9] = 'L';
    text[10] = (char)('0' + courier.lives);
    text[12] = 'A';
    digits(text + 13, courier.ammo, 2);
    text[16] = 'G';
    digits(text + 17, courier.gems, 2);
    text[19] = '/';
    digits(text + 20, courier.gems_total, 2);
    if (courier.has_key) {
        memcpy(text + 23, "KEY", 3);
    }
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(14, 0, 18, RETRO_YELLOW,
             world.outcome() > 0     ? (world.outcome() > 1 ? "PERFECT RUN! R" : "COURIER DONE! R")
             : world.outcome() < 0   ? "OUT OF LIVES. R"
             : paused                ? "PAUSED"
             : world.getting_ready() ? "GET READY"
                                     : "");
}

void View::draw_sprites(const World &world)
{
    const Courier &courier = world.courier();
    int cx = world.camera_x() * 8, cy = world.camera_y() * 8;
    int i, shown = 0;
    int id = (courier.face > 0 ? CMT_HERO_R0_T : HERO_LEFT) +
             (courier.on_ground ? (courier.move ? 2 + ((courier.x >> 3) & 1) * 2 : 0) : 6);
    bool visible = world.outcome() >= 0 && (!world.invulnerable() || (world.frame() & 4));
    sprite(0, courier.x - cx, courier.y - cy, visible ? id : 255, 2);
    for (i = 0; i < SHOTS; ++i) {
        const Shot &shot = world.shot(i);
        sprite(SPRITE_SHOTS + i, shot.x - cx, shot.y - cy,
               shot.life ? (i < PLAYER_SHOTS ? CMT_SHOT : CMT_BOLT) : 255, 1);
    }
    for (i = 0; i < world.foe_count() && shown < SHOWN_FOES; ++i) {
        const Foe &foe = world.foe(i);
        short x = (short)(foe.x - cx);
        short y = (short)(foe.y - cy);
        if (!foe.hp || (unsigned short)(x + 8) > 264 || (unsigned short)y > 160) {
            continue;
        }
        id = foe.kind == TURRET  ? CMT_TURRET_T
             : foe.kind == DRONE ? CMT_DRONE0
             : foe.direction > 0 ? CMT_CRAWL0
                                 : CRAWL_LEFT;
        sprite(SPRITE_FOES + shown++, x,
               y + (foe.kind == DRONE ? (int)((world.frame() >> 3) & 1) : 0), id, 1);
    }
    while (shown < SHOWN_FOES) {
        sprite(SPRITE_FOES + shown++, 0, 0, 255, 1);
    }
}

void View::draw_frame(World &world, bool paused)
{
    if (world.take_dirty()) {
        draw_map(world);
    }
    draw_status(world, paused);
    draw_sprites(world);
}

} // namespace comet

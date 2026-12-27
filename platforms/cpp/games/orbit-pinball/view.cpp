/* The drawing of Orbit Pinball. */
#include <stdio.h>
#include <string.h>

#define RETRO_ART_PINBALL
#define RETRO_GFX_LINE_CACHE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

/* The pose of a flipper (rest, half, up) from its angle in quarter steps. */
int pose(unsigned quarters)
{
    return quarters < 6 ? 0 : quarters < 18 ? 1 : 2;
}

const char *message(const pinball::World &world, bool paused)
{
    using namespace pinball;
    if (world.state() == OVER) {
        return world.outcome() > 0 ? "YOU WIN!" : "GAME OVR";
    }
    if (paused) {
        return "PAUSED";
    }
    if (world.state() == BONUS) {
        return "BONUS";
    }
    switch (world.message()) {
        case TILT:
            return "TILT!";
        case SKILL:
            return "SKILL!";
        case SAVED:
            return "BALL SVD";
        case MULTIPLIER:
            return "MULT UP";
        case BANK:
            return "TARGETS";
        case ORBIT:
            return "ORBIT!";
        default:
            return world.state() == WAIT ? "LAUNCH" : "";
    }
}

} // namespace

namespace pinball
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < PINA_ART_COUNT; ++i) {
        art_define(i, art_pinball[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::panel(int row, unsigned char color, const char *text)
{
    char padded[9];
    int n = 0;
    while (text[n] && n < 8) {
        padded[n] = text[n];
        ++n;
    }
    while (n < 8) {
        padded[n++] = ' ';
    }
    padded[8] = 0;
    if (memcmp(panel_[row], padded, 9) == 0) {
        return;
    }
    memcpy(panel_[row], padded, 9);
    gfx_line(24, (unsigned char)row, 8, color, padded);
}

void View::draw_map(const World &world)
{
    int column, row;
    unsigned char *shown = shown_;
    const unsigned char *map = world.map_row(world.camera_row());
    for (row = 0; row < VIEW_ROWS; ++row) {
        for (column = 0; column < COLUMNS; ++column) {
            unsigned char id = *map++;
            if (*shown != id + 1) {
                *shown = (unsigned char)(id + 1);
                retro_gfx_tile((unsigned char)column, (unsigned char)row, id);
            }
            ++shown;
        }
    }
}

void View::draw_all(World &world)
{
    retro_gfx_clear(RETRO_BLACK);
    memset(shown_, 0, sizeof shown_);
    memset(panel_, 0, sizeof panel_);
    world.redraw_cells();
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "AD FLIP SPACE PLUNGE W NUDGE PRQ");
}

void View::draw_panel(const World &world, bool paused)
{
    char text[24];
    unsigned i;
    panel(0, RETRO_YELLOW, "ORBIT");
    panel(1, RETRO_YELLOW, "PINBALL");
    panel(3, RETRO_LIGHT_BLUE, "SCORE");
    sprintf(text, "%07lu", world.score() % 10000000UL);
    panel(4, RETRO_WHITE, text);
    sprintf(text, "BALL %u/%u", world.ball(), World::balls());
    panel(6, RETRO_WHITE, text);
    sprintf(text, "MULT X%u", world.multiplier());
    panel(7, RETRO_ORANGE, text);
    panel(9, RETRO_LIGHT_BLUE, "BONUS");
    sprintf(text, "%lu", world.bonus_award());
    panel(10, RETRO_WHITE, text);
    sprintf(text, "GOAL %luK", World::target_score() / 1000UL);
    panel(12, RETRO_LIGHT_GREY, text);
    for (i = 0; i < 8; ++i) {
        text[i] = (char)(world.charge() * 8 > i * World::plunge_max() ? (world.charge() ? '=' : ' ')
                                                                      : '.');
    }
    text[8] = 0;
    panel(14, RETRO_CYAN, world.state() == WAIT ? text : "");
    panel(16, RETRO_YELLOW, message(world, paused));
    if (world.state() == OVER) {
        panel(18, RETRO_LIGHT_GREY, "R=AGAIN");
    } else if (world.state() == BONUS) {
        sprintf(text, "+%lu", world.last_bonus());
        panel(18, RETRO_WHITE, text);
    } else {
        panel(18, RETRO_LIGHT_GREY, world.ball_save() ? "SAVE ON" : "");
    }
}

void View::draw_frame(World &world, bool paused)
{
    short top = (short)((short)world.camera_row() * 8);
    short bx = (short)(world.ball_x() / 256 - 4), by = (short)(world.ball_y() / 256 - 4 - top);
    unsigned max = World::plunge_max();
    short py;
    int side;
    if (world.take_dirty()) {
        draw_map(world);
    }
    draw_panel(world, paused);
    retro_gfx_sprite(0, bx, by, by > -8 && by < VIEW_ROWS * 8 ? PINA_BALL : 255);
    py = (short)(548 + world.charge() * 6 / (max ? max : 1) - top);
    retro_gfx_sprite(1, 176, py, py > -8 && py < VIEW_ROWS * 8 ? PINA_PLUNGER : 255);
    for (side = 0; side < 2; ++side) {
        short fy = (short)((short)World::flipper_y(side) - 12 - top);
        short fx =
            (short)(side ? (short)World::flipper_x(side) - 27 : (short)World::flipper_x(side) - 4);
        retro_gfx_sprite_ex(
            (unsigned char)(2 + side), fx, fy,
            fy > -24 && fy < VIEW_ROWS * 8
                ? (unsigned char)(PINA_FLL0_0 + (side * 3 + pose(world.flipper(side))) * 12)
                : 255,
            4, 3);
    }
}

} // namespace pinball

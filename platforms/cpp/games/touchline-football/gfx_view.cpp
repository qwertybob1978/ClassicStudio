/* Touchline Cup on the graphics layer: a 15 x 9 pitch of 16 x 16 cells with sprite players and a
 * ball. */
#if RETRO_GRAPHICS

#include <stdio.h>

#define RETRO_ART_TOUCHLINE
#include "cms_gfx.hpp"
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

#include "view.hpp"

namespace
{

const int PITCH_X = 8;
const int PITCH_Y = 24;
const int SPRITE_RING = 0;
const int SPRITE_BALL = 7;
const int PLAYER_TILES = 16;

short pitch_x(int x)
{
    return (short)(PITCH_X + x * 16);
}

short pitch_y(int y)
{
    return (short)(PITCH_Y + y * 16);
}

unsigned char big_tile(int art)
{
    return (unsigned char)(PLAYER_TILES + 4 * (art - TOUCH_PLAYER));
}

} // namespace

namespace touchline
{

bool View::open(const char *title)
{
    unsigned char i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < TOUCH_PLAYER; ++i) {
        art_define(i, art_touchline[i]);
    }
    for (i = TOUCH_PLAYER; i < TOUCH_ART_COUNT; ++i) {
        art_define2x(big_tile(i), art_touchline[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own pictures
                          */
#endif
    return true;
}

void View::clear()
{
    int x, y;
    retro_gfx_clear(RETRO_BLACK);
    for (y = 0; y < FIELD_H; ++y) {
        for (x = 0; x < FIELD_W; ++x) {
            unsigned char tile = (x == 0 || x == FIELD_W - 1) && y >= 3 && y <= 5 ? TOUCH_NET
                                 : (x & 1)                                        ? TOUCH_GRASS_A
                                                                                  : TOUCH_GRASS_B;
            unsigned char column = (unsigned char)(PITCH_X / 8 + 2 * x);
            unsigned char row = (unsigned char)(PITCH_Y / 8 + 2 * y);
            retro_gfx_tile(column, row, tile);
            retro_gfx_tile((unsigned char)(column + 1), row, tile);
            retro_gfx_tile(column, (unsigned char)(row + 1), tile);
            retro_gfx_tile((unsigned char)(column + 1), (unsigned char)(row + 1), tile);
        }
    }
    retro_gfx_frame(PITCH_X, PITCH_Y, FIELD_W * 16, FIELD_H * 16, RETRO_WHITE);
    retro_gfx_line(PITCH_X + FIELD_W * 8, PITCH_Y, PITCH_X + FIELD_W * 8,
                   PITCH_Y + FIELD_H * 16 - 1, RETRO_WHITE);
    retro_gfx_frame(PITCH_X, PITCH_Y + 32, 48, 80, RETRO_WHITE);
    retro_gfx_frame(PITCH_X + FIELD_W * 16 - 48, PITCH_Y + 32, 48, 80, RETRO_WHITE);
}

void View::draw(const Match &match)
{
    char text[40];
    int i;
    int selected = match.selected();
    int holder = match.holder();
    gfx_line(0, 0, 18, RETRO_YELLOW, "TOUCHLINE CUP");
    gfx_line(18, 0, 14, RETRO_LIGHT_GREY, "R RESET Q QUIT");
    sprintf(text, "%s %u:%u %s  %u/%u", club_name(PLAYER), (unsigned)match.score(PLAYER),
            (unsigned)match.score(RIVAL), club_name(RIVAL), match.elapsed(),
            (unsigned)match_turns());
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(0, 2, 32, RETRO_LIGHT_GREY, "I/K AIM  SPACE SHOOT  E WAIT");
    for (i = 0; i < PLAYERS; ++i) {
        int tile = keeper(side_of(i)) == i
                       ? (side_of(i) == PLAYER ? TOUCH_KEEPER : TOUCH_RIVAL_KEEPER)
                   : side_of(i) == PLAYER ? TOUCH_PLAYER
                                          : TOUCH_RIVAL;
        retro_gfx_sprite_ex((unsigned char)(1 + i), pitch_x(match.position(i).x),
                            pitch_y(match.position(i).y), big_tile(tile), 2, 2);
    }
    retro_gfx_sprite_ex(SPRITE_RING, pitch_x(match.position(selected).x),
                        pitch_y(match.position(selected).y), big_tile(TOUCH_RING), 2, 2);
    retro_gfx_sprite(SPRITE_BALL, (short)(pitch_x(match.position(holder).x) + 9),
                     (short)(pitch_y(match.position(holder).y) + 8), TOUCH_BALL);
    sprintf(text, "%s  AIM %s  %s", athlete_name(selected),
            match.aim() == 3   ? "TOP"
            : match.aim() == 4 ? "MID"
                               : "LOW",
            holder == selected          ? "YOU HAVE THE BALL"
            : side_of(holder) == PLAYER ? "YOUR CLUB"
                                        : "RIVAL BALL");
    gfx_line(0, 21, 32, RETRO_WHITE, text);
    gfx_line(0, 22, 32, RETRO_LIGHT_GREY, "WASD MOVE G SWAP P PASS T TACKLE");
    gfx_line(0, 23, 32, RETRO_YELLOW,
             !match.over()                              ? match.report()
             : match.score(PLAYER) > match.score(RIVAL) ? "FULL TIME. YOU WIN! R REPLAY"
             : match.score(PLAYER) < match.score(RIVAL) ? "FULL TIME. RIVAL WINS. R REPLAY"
                                                        : "FULL TIME. DRAW. R REPLAY");
}

} // namespace touchline

#endif

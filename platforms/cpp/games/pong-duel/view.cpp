/* The drawing of Pong Duel, in graphics or in characters. */
#include "view.hpp"

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#define TEXT(x, y, s) retro_gfx_text(x, y, 1, s)
#else
extern "C" {
#include "retro_game.h"
}
#include <stdlib.h>
#define TEXT(x, y, s) retro_text(x, y, s)
#endif

namespace pong
{

namespace
{

#if RETRO_GRAPHICS
const int MESSAGE_ROW = 20; /* below the court (y 13..148) */

void court(const Match &match)
{
    unsigned char y;
    retro_gfx_frame(10, 13, 236, 136, 12);
    for (y = 20; y < 143; y += 10) {
        retro_gfx_fill(127, y, 1, 4, 12);
    }
    retro_gfx_fill(13, (short)(15 + (match.bat(0) - HALF_BAT) * 3), 3, 31, 3);
    retro_gfx_fill(240, (short)(15 + (match.bat(1) - HALF_BAT) * 3), 3, 31, 7);
    retro_gfx_fill((short)(14 + match.ball_x() * 3), (short)(16 + match.ball_y() * 3), 3, 3, 1);
}
#else
const int MESSAGE_ROW = 14;

void court(const Match &match)
{
    char line[40];
    unsigned char row, column;
    for (row = 0; row <= COURT_HEIGHT / 4; ++row) {
        for (column = 0; column < 39; ++column) {
            line[column] = column == 19 ? ':' : ' ';
        }
        if (abs(row * 4 - match.bat(0)) <= HALF_BAT) {
            line[0] = '|';
        }
        if (abs(row * 4 - match.bat(1)) <= HALF_BAT) {
            line[38] = '|';
        }
        if (row == match.ball_y() / 4) {
            line[match.ball_x() / 2] = 'o';
        }
        line[39] = '\0';
        TEXT(0, (unsigned char)(row + 2), line);
    }
}
#endif

const char *message(const Match &match)
{
    switch (match.ending()) {
        case PLAYER_ONE_WINS:
            return "Player 1 wins";
        case PLAYER_TWO_WINS:
            return "Player 2 wins";
        case ENDED:
            return "Match ended";
        default:
            return match.paused() ? "Paused" : "W/S   Arrows   O options";
    }
}

} // namespace

void draw(const Match &match)
{
    char score[] = "Pong Duel     0 : 0";
#if RETRO_GRAPHICS
    retro_gfx_clear(0);
#else
    retro_clear();
#endif
    score[14] = (char)('0' + match.points(0));
    score[18] = (char)('0' + match.points(1));
    TEXT(0, 0, score);
    court(match);
    TEXT(0, MESSAGE_ROW, message(match));
}

} // namespace pong

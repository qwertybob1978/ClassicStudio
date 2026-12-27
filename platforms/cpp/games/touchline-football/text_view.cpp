/* Touchline Cup in character cells. */
#if !RETRO_GRAPHICS

#include <stdio.h>
#include <string.h>

extern "C" {
#include "retro_game.h"
}

#include "view.hpp"

namespace touchline
{

bool View::open(const char *title)
{
    return retro_open(title) != 0;
}

void View::clear()
{
    retro_clear();
    memset(screen_, 0, sizeof screen_);
}

void View::line(int row, const char *text)
{
    char padded[39];
    unsigned n = 0, previous = (unsigned)strlen(screen_[row]);
    while (*text && n < 38) {
        padded[n++] = *text++;
    }
    padded[n] = 0;
    if (strcmp(screen_[row], padded) == 0) {
        return;
    }
    memcpy(screen_[row], padded, n + 1);
    while (n < previous) {
        padded[n++] = ' ';
    }
    padded[n] = 0;
    retro_text(1, (unsigned char)row, padded);
}

void View::draw_pitch(const Match &match)
{
    static const char MARKS[] = "12KABK";
    char row[FIELD_W * 2 + 1];
    int x, y;
    row[FIELD_W * 2] = 0;
    for (y = 0; y < FIELD_H; ++y) {
        for (x = 0; x < FIELD_W; ++x) {
            int at = match.occupant(x, y);
            row[x * 2] = at >= 0                        ? MARKS[at]
                         : (x == 0 || x == FIELD_W - 1) ? (y >= 3 && y <= 5 ? ':' : '|')
                         : (y == 0 || y == FIELD_H - 1) ? '-'
                         : x == FIELD_W / 2             ? ':'
                                                        : '.';
            row[x * 2 + 1] = at < 0                   ? ' '
                             : at == match.holder()   ? (at == match.selected() ? '@' : 'o')
                             : at == match.selected() ? '^'
                                                      : ' ';
        }
        line(2 + y, row);
    }
}

void View::draw(const Match &match)
{
    char text[80];
    line(0, "TOUCHLINE CUP");
    sprintf(text, "%s %u:%u %s  %u/%u", club_name(PLAYER), (unsigned)match.score(PLAYER),
            (unsigned)match.score(RIVAL), club_name(RIVAL), match.elapsed(),
            (unsigned)match_turns());
    line(1, text);
    draw_pitch(match);
    sprintf(text, "%s  AIM %s  %s", athlete_name(match.selected()),
            match.aim() == 3   ? "TOP"
            : match.aim() == 4 ? "MID"
                               : "LOW",
            match.holder() == match.selected()  ? "YOU HAVE THE BALL"
            : side_of(match.holder()) == PLAYER ? "YOUR CLUB"
                                                : "RIVAL BALL");
    line(11, text);
    line(12, "WASD MOVE G SWITCH P PASS T TACKLE");
    line(13, "I/K AIM SPACE SHOOT E WAIT R RESET");
    line(14, !match.over()                              ? match.report()
             : match.score(PLAYER) > match.score(RIVAL) ? "FULL TIME. YOU WIN! R REPLAY"
             : match.score(PLAYER) < match.score(RIVAL) ? "FULL TIME. RIVAL WINS. R REPLAY"
                                                        : "FULL TIME. DRAW. R REPLAY");
    line(15, "Q QUIT  @ YOU WITH BALL  o BALL");
}

} // namespace touchline

#endif

#include <stdio.h>
#include <string.h>
#include "view.hpp"
#if RETRO_GRAPHICS
#define RETRO_ART_FLIP
#include "flip_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif
#endif

namespace flip
{

#if RETRO_GRAPHICS
const int BOARD_ROW = 4;
const int NOTICE_ROW = 20;
const int HELP_ROW = 21;
const int RESULT_ROW = 23;
#else
const int BOARD_ROW = 3;
const int NOTICE_ROW = 12;
const int HELP_ROW = 13;
const int RESULT_ROW = 15;
#endif

bool View::open(const char *title)
{
#if RETRO_GRAPHICS
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < FLIP_ART_COUNT; ++i) {
        art_define2x((unsigned char)(4 * i), art_flip[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own art */
#endif
    return true;
#else
    return retro_open(title) != 0;
#endif
}

static bool shows_hints(const Session &session)
{
    const Game &game = session.game();
    return session.hints() && !game.finished() && (game.players() == 2 || game.turn() == DARK);
}

#if RETRO_GRAPHICS
void View::board(const Session &session)
{
    const Game &game = session.game();
    bool hints = shows_hints(session);
    int cell;
    if (screen_.take_cleared()) {
        memset(drawn_, 255, sizeof drawn_);
    }
    for (cell = 0; cell < CELLS; ++cell) {
        Disc disc = game.board().at(cell);
        int kind = disc == DARK                                    ? FLIP_ART_DARK
                   : disc == LIGHT                                 ? FLIP_ART_LIGHT
                   : hints && game.board().gain(cell, game.turn()) ? FLIP_ART_HINT
                                                                   : FLIP_ART_EMPTY;
        if (cell == session.cursor() && !game.finished()) {
            kind += FLIP_ART_CURSOR;
        } else if (((cell & 7) ^ (cell >> 3)) & 1) {
            kind += FLIP_ART_ALT;
        }
        if (drawn_[cell] == kind) {
            continue;
        }
        drawn_[cell] = (unsigned char)kind;
        art_cell2x((unsigned char)(8 + 2 * (cell % SIZE)),
                   (unsigned char)(BOARD_ROW + 2 * (cell / SIZE)), (unsigned char)(4 * kind));
    }
}
#else
void View::board(const Session &session)
{
    const Game &game = session.game();
    bool hints = shows_hints(session);
    char row[table::COLUMNS + 1];
    int x, y;
    for (y = 0; y < SIZE; ++y) {
        memset(row, ' ', 4);
        for (x = 0; x < SIZE; ++x) {
            int cell = y * SIZE + x;
            bool here = cell == session.cursor() && !game.finished();
            Disc disc = game.board().at(cell);
            row[4 + 3 * x] = here ? '[' : ' ';
            row[5 + 3 * x] = disc == DARK                                    ? 'X'
                             : disc == LIGHT                                 ? 'O'
                             : hints && game.board().gain(cell, game.turn()) ? '+'
                                                                             : '.';
            row[6 + 3 * x] = here ? ']' : ' ';
        }
        row[28] = 0;
        screen_.line(0, BOARD_ROW + y, table::WHITE, row);
    }
}
#endif

void View::menu(const Session &session)
{
    char text[40];
    screen_.clear();
    screen_.line(0, 0, table::YELLOW, "FLIP FIELDS");
    screen_.line(0, 2, table::WHITE, "TRAP YOUR RIVAL'S DISCS BETWEEN");
    screen_.line(0, 3, table::WHITE, "TWO OF YOURS AND FLIP THEM.");
    screen_.line(0, 4, table::WHITE, "MOST DISCS WHEN THE BOARD IS");
    screen_.line(0, 5, table::WHITE, "FULL WINS. YOU PLAY DARK (X).");
    screen_.line(0, 7, table::GREEN, "1 PLAY EASY COMPUTER");
    screen_.line(0, 8, table::GREEN, "2 PLAY MEDIUM COMPUTER");
    screen_.line(0, 9, table::GREEN, "3 PLAY HARD COMPUTER");
    screen_.line(0, 10, table::GREEN, "P TWO PLAYERS");
    sprintf(text, "N START: %s", start_name(session.start_position()));
    screen_.line(0, 12, table::CYAN, text);
    screen_.line(0, 14, table::GREY, "H HINTS ON/OFF   Q QUIT");
    screen_.line(0, 15, table::GREY, session.hints() ? "HINTS ARE ON" : "HINTS ARE OFF");
}

static const char *status_text(const Game &game)
{
    if (game.finished()) {
        return "GAME OVER";
    }
    if (game.players() == 2) {
        return game.turn() == DARK ? "DARK MOVES (X)" : "LIGHT MOVES (O)";
    }
    return game.turn() == DARK ? "YOUR MOVE" : "COMPUTER MOVES";
}

void View::game(const Session &session)
{
    const Game &game = session.game();
    unsigned dark = (unsigned)game.board().count(DARK);
    unsigned light = (unsigned)game.board().count(LIGHT);
    char text[40];
    sprintf(text, "DARK X %u   LIGHT O %u", dark, light);
    screen_.line(0, 0, table::YELLOW, "FLIP FIELDS");
    screen_.line(0, 1, table::WHITE, text);
    screen_.line(0, 2, table::GREEN, status_text(game));
    board(session);
    screen_.line(0, NOTICE_ROW, table::YELLOW, session.notice());
    screen_.line(0, HELP_ROW, table::GREY, "WASD MOVE  SPACE PLAY  H HINTS");
    screen_.line(0, HELP_ROW + 1, table::GREY, "M MENU  Q QUIT");
    if (game.finished()) {
        const char *who = game.ending() == DRAW ? "DRAW"
                          : game.players() == 2 ? (dark > light ? "DARK WINS" : "LIGHT WINS")
                                                : (dark > light ? "YOU WIN" : "YOU LOSE");
        sprintf(text, "%s  %u TO %u", who, dark, light);
        screen_.line(0, RESULT_ROW, table::YELLOW, text);
    } else {
        screen_.line(0, RESULT_ROW, table::YELLOW, "");
    }
}

} // namespace flip

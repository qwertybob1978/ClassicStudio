#include <stdio.h>
#include <string.h>
#include "view.hpp"
#if RETRO_GRAPHICS
#define RETRO_ART_REELS
#include "reels_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif
#endif

namespace reels
{

#if RETRO_GRAPHICS
const int MESSAGE_ROW = 12;
const int HELP_ROW = 19;
const int REEL_ROW = 4;

static int reel_column(int reel)
{
    return 7 + 7 * reel;
}
#else
const int MESSAGE_ROW = 9;
const int HELP_ROW = 12;
#endif

bool View::open(const char *title)
{
#if RETRO_GRAPHICS
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < REELS_ART_COUNT; ++i) {
        art_define2x((unsigned char)(4 * i), art_reels[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own art */
#endif
    return true;
#else
    return retro_open(title) != 0;
#endif
}

void View::pays()
{
    char text[40];
    int i;
    screen_.clear();
    screen_.line(0, 0, table::YELLOW, "LUCKY REELS PAY TABLE");
    sprintf(text, "%s %-7s %5s %4s %4s", " ", "SYMBOL", "THREE", "TWO", "ONE");
    screen_.line(0, 1, table::GREY, text);
    for (i = 0; i < pay_count() && i < 8; ++i) {
        Pay row = pay(i);
        sprintf(text, "%s %-7s %5u %4u %4u", symbol_letter(row.symbol), symbol_name(row.symbol),
                row.three, row.two, row.one);
        screen_.line(0, 3 + i, table::WHITE, text);
    }
    screen_.line(0, 12, table::GREY, "PAYS ARE TIMES YOUR BET, READ");
    screen_.line(0, 13, table::GREY, "FROM THE LEFT REEL ON THE LINE.");
    screen_.line(0, 15, table::GREEN, "ANY KEY GOES BACK");
}

void View::menu()
{
    char text[40];
    screen_.clear();
    screen_.line(0, 0, table::YELLOW, "LUCKY REELS");
    screen_.line(0, 2, table::WHITE, "THREE REELS, ONE PAY LINE.");
    sprintf(text, "START WITH %u CREDITS.", tuning().start_credits);
    screen_.line(0, 3, table::WHITE, text);
    sprintf(text, "REACH %u CREDITS TO WIN.", tuning().target);
    screen_.line(0, 4, table::WHITE, text);
    screen_.line(0, 5, table::WHITE, "RUN OUT AND THE MACHINE WINS.");
    screen_.line(0, 8, table::GREEN, "SPACE START PLAYING");
    screen_.line(0, 9, table::GREEN, "P PAY TABLE");
    screen_.line(0, 11, table::GREY, "THE WAIT BEFORE YOUR FIRST KEY");
    screen_.line(0, 12, table::GREY, "SEEDS THE REELS.");
    screen_.line(0, 14, table::GREY, "Q QUIT");
}

#if RETRO_GRAPHICS
void View::draw_window(int reel, int top, int middle, int bottom)
{
    int column = reel_column(reel);
    if (screen_.take_cleared()) {
        /* The frames lie outside the symbol tiles: once after the screen was cleared is enough. */
        int i;
#if !defined(__APPLE2__) && !defined(__APPLE2ENH__)
        memset(shown_, 255, sizeof shown_);
#endif
        for (i = 0; i < REELS; ++i) {
            int left = reel_column(i) * 8;
            retro_gfx_frame((short)(left - 3), REEL_ROW * 8 - 3, 22, 54, RETRO_GREY);
            retro_gfx_frame((short)(left - 1), (REEL_ROW + 2) * 8 - 1, 18, 18, RETRO_RED);
        }
    }
    int symbols[3];
    int place;
    symbols[0] = top;
    symbols[1] = middle;
    symbols[2] = bottom;
    for (place = 0; place < 3; ++place) {
#if !defined(__APPLE2__) && !defined(__APPLE2ENH__)
        if (shown_[reel][place] == symbols[place]) {
            continue;
        }
        shown_[reel][place] = (unsigned char)symbols[place];
#endif
        art_cell2x((unsigned char)column, (unsigned char)(REEL_ROW + 2 * place),
                   (unsigned char)(4 * symbols[place]));
    }
}

void View::draw_reels(const Machine &model, const unsigned char *spinning)
{
    int reel;
    for (reel = 0; reel < REELS; ++reel) {
        if (spinning && spinning[reel]) {
            int turned = spinning[reel] + 5 * reel;
            draw_window(reel, turned % symbol_count(), (turned + 1) % symbol_count(),
                        (turned + 2) % symbol_count());
        } else {
            draw_window(reel, model.shown(reel, -1), model.shown(reel, 0), model.shown(reel, 1));
        }
    }
    gfx_line(4, 6, 2, RETRO_RED, ">>");
    gfx_line(27, 6, 2, RETRO_RED, "<<");
}
#else
void View::draw_reels(const Machine &model, const unsigned char *spinning)
{
    char row[table::COLUMNS + 1];
    int r, reel;
    screen_.line(0, 3, table::GREY, "      +---+---+---+");
    for (r = -1; r <= 1; ++r) {
        strcpy(row, r == 0 ? "   >> |" : "      |");
        for (reel = 0; reel < REELS; ++reel) {
            int symbol = spinning && spinning[reel]
                             ? (spinning[reel] + 5 * reel + r + 1) % symbol_count()
                             : model.shown(reel, r);
            strcat(row, " ");
            strcat(row, symbol_letter(symbol));
            strcat(row, " |");
        }
        if (r == 0) {
            strcat(row, " <<");
        }
        screen_.line(0, 4 + r + 1, r == 0 ? table::YELLOW : table::WHITE, row);
    }
    screen_.line(0, 7, table::GREY, "      +---+---+---+");
}
#endif

void View::machine(const Machine &model, const char *message, const unsigned char *spinning,
                   const unsigned char *held)
{
    char text[48];
    sprintf(text, "CREDITS %ld  BET %ld  GOAL %u", model.credits(), model.bet(), tuning().target);
    screen_.line(0, 0, table::YELLOW, "LUCKY REELS");
    screen_.line(0, 1, table::WHITE, text);
    draw_reels(model, spinning);
    screen_.line(0, MESSAGE_ROW, table::YELLOW, message);
    sprintf(text, "HOLD %c %c %c", held[0] ? '1' : '-', held[1] ? '2' : '-', held[2] ? '3' : '-');
    screen_.line(0, MESSAGE_ROW + 1, table::CYAN,
                 model.spins() == 0 || model.last_win() > 0 || model.hold_spent() || !tuning().hold_enabled ? "" : text);
    screen_.line(0, HELP_ROW, table::GREY, "W/S BET  SPACE SPIN");
    screen_.line(0, HELP_ROW + 1, table::GREY, "1 2 3 HOLD  P PAYS  Q QUIT");
    if (model.ending() != RUNNING) {
        screen_.line(0, HELP_ROW + 2, table::GREEN,
                     model.ending() == JACKPOT ? "JACKPOT TARGET! R NEW GAME"
                                               : "OUT OF CREDITS. R NEW GAME");
    } else {
        screen_.line(0, HELP_ROW + 2, table::GREEN, "");
    }
}

} // namespace reels

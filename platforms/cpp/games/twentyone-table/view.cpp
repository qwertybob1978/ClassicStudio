#include <stdio.h>
#include <string.h>
#include "view.hpp"
#if RETRO_GRAPHICS
#define RETRO_ART_CARDS
#include "cards_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif
#endif

namespace blackjack
{

#if RETRO_GRAPHICS
const int DEALER_TOTAL_ROW = 3;
const int DEALER_ROW = 5;
const int PLAYER_TOTAL_ROW = 9;
const int PLAYER_ROW = 11;
const int MESSAGE_ROW = 15;
const int HELP_ROW = 20;
#else
const int DEALER_TOTAL_ROW = 3;
const int DEALER_ROW = 4;
const int PLAYER_TOTAL_ROW = 6;
const int PLAYER_ROW = 7;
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
    for (i = 0; i < CARDS_ART_COUNT; ++i) {
        art_define((unsigned char)i, art_cards[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own art */
#endif
    return true;
#else
    return retro_open(title) != 0;
#endif
}

/* The dealer's second card is face down while the player plays. */
static bool hidden(const Table &table, Seat seat, int index)
{
    return seat == DEALER && index == 1 && table.phase() == PLAYING;
}

#if RETRO_GRAPHICS
static void draw_card(int column, int row, int card, bool face_down)
{
    char letter = suit_name(card)[0];
    bool red = letter == 'H' || letter == 'D';
    char text[4];
    retro_gfx_fill((short)(column * 8 - 3), (short)(row * 8 - 3), 30, 22, RETRO_BLACK);
    retro_gfx_frame((short)(column * 8 - 3), (short)(row * 8 - 3), 30, 22,
                    face_down ? RETRO_LIGHT_BLUE : RETRO_WHITE);
    if (face_down) {
        retro_gfx_tile((unsigned char)(column + 1), (unsigned char)row, CARDS_ART_BACK);
        retro_gfx_tile((unsigned char)(column + 1), (unsigned char)(row + 1), CARDS_ART_BACK);
        return;
    }
    sprintf(text, "%-2s", rank_name(card));
    gfx_line((unsigned char)column, (unsigned char)row, 3, red ? RETRO_RED : RETRO_WHITE, text);
    retro_gfx_tile((unsigned char)(column + 1), (unsigned char)(row + 1),
                   (unsigned char)(letter == 'H'   ? CARDS_ART_HEART
                                   : letter == 'D' ? CARDS_ART_DIAMOND
                                   : letter == 'C' ? CARDS_ART_CLUB
                                                   : CARDS_ART_SPADE));
}

void View::hand(const Table &table, Seat seat, int row)
{
    unsigned char now[MAX_HAND + 1];
    int i, size = table.hand_size(seat);
    if (screen_.take_cleared()) {
        memset(drawn_, 255, sizeof drawn_);
    }
    for (i = 0; i < size; ++i) {
        now[i] = (unsigned char)(table.card(seat, i) + (hidden(table, seat, i) ? 128 : 0));
    }
    now[size] = 255;
    if (memcmp(now, drawn_[seat], (size_t)size + 1) == 0) {
        return;
    }
    memcpy(drawn_[seat], now, (size_t)size + 1);
    retro_gfx_fill(0, (short)(row * 8 - 4), 256, 24, RETRO_BLACK);
    for (i = 0; i < size && i < 7; ++i) {
        draw_card(1 + 4 * i, row, table.card(seat, i), hidden(table, seat, i));
    }
}
#else
void View::hand(const Table &table, Seat seat, int row)
{
    char line[table::COLUMNS + 1], one[8];
    int i;
    line[0] = 0;
    for (i = 0; i < table.hand_size(seat) && i < 7; ++i) {
        int card = table.card(seat, i);
        if (hidden(table, seat, i)) {
            strcpy(one, "?? ");
        } else {
            sprintf(one, "%s%c ", rank_name(card), suit_name(card)[0]);
        }
        strcat(line, one);
    }
    screen_.line(0, row, table::WHITE, line);
}
#endif

void View::menu()
{
    char text[40];
    screen_.clear();
    screen_.line(0, 0, table::YELLOW, "TWENTY-ONE TABLE");
    screen_.line(0, 2, table::WHITE, "BEAT THE DEALER TO 21 WITHOUT");
    screen_.line(0, 3, table::WHITE, "GOING OVER. ACES COUNT 1 OR 11,");
    screen_.line(0, 4, table::WHITE, "FACES 10. DEALER STANDS ON 17.");
    sprintf(text, "START WITH %ld CHIPS, REACH %ld.", start_chips(), target_chips());
    screen_.line(0, 6, table::WHITE, text);
    screen_.line(0, 7, table::WHITE, "A NATURAL 21 PAYS 3 TO 2.");
    screen_.line(0, 10, table::GREEN, "SPACE SIT DOWN AND DEAL");
    screen_.line(0, 12, table::GREY, "THE WAIT BEFORE YOUR FIRST KEY");
    screen_.line(0, 13, table::GREY, "SEEDS THE SHUFFLE.");
    screen_.line(0, 15, table::GREY, "Q QUIT");
}

static const char *result_text(Outcome outcome)
{
    switch (outcome) {
        case WIN:
            return "YOU WIN THE HAND";
        case LOSE:
            return "THE DEALER WINS";
        case PUSH:
            return "PUSH: YOUR BET IS RETURNED";
        case NATURAL:
            return "TWENTY-ONE! YOU WIN BIG";
        case BUST:
            return "BUST OVER 21: YOU LOSE";
        case DEALER_BUST:
            return "DEALER BUSTS: YOU WIN";
        default:
            return "YOUR MOVE";
    }
}

void View::table(const Table &table)
{
    Phase phase = table.phase();
    char text[48];
    sprintf(text, "CHIPS %ld  BET %ld  GOAL %ld", table.chips(), table.bet(), target_chips());
    screen_.line(0, 0, table::YELLOW, "TWENTY-ONE TABLE");
    screen_.line(0, 1, table::WHITE, text);
    if (table.hand_size(DEALER) == 0) {
        strcpy(text, "DEALER");
    } else if (phase == PLAYING) {
        sprintf(text, "DEALER SHOWS %u", (unsigned)card_value(table.card(DEALER, 0)));
    } else {
        sprintf(text, "DEALER %u", (unsigned)table.total(DEALER));
    }
    screen_.line(0, DEALER_TOTAL_ROW, table::CYAN, text);
    hand(table, DEALER, DEALER_ROW);
    if (table.hand_size(PLAYER) == 0) {
        strcpy(text, "YOU");
    } else {
        sprintf(text, "YOU %u%s", (unsigned)table.total(PLAYER),
                table.soft(PLAYER) && table.total(PLAYER) < 21 ? " SOFT" : "");
    }
    screen_.line(0, PLAYER_TOTAL_ROW, table::CYAN, text);
    hand(table, PLAYER, PLAYER_ROW);
    if (phase == BETTING) {
        screen_.line(0, MESSAGE_ROW, table::YELLOW, "PLACE YOUR BET");
    } else if (phase == SESSION_OVER) {
        screen_.line(0, MESSAGE_ROW, table::YELLOW,
                     table.ending() == GOAL_REACHED ? "YOU REACHED THE GOAL! YOU WIN"
                                                    : "YOU CANNOT COVER A BET. GAME OVER");
    } else {
        screen_.line(0, MESSAGE_ROW, table::YELLOW, result_text(table.outcome()));
    }
    if (phase == BETTING) {
        screen_.line(0, HELP_ROW, table::GREY, "A/D LOWER/RAISE BET  SPACE DEAL");
        screen_.line(0, HELP_ROW + 1, table::GREY, "Q QUIT");
    } else if (phase == PLAYING) {
        screen_.line(0, HELP_ROW, table::GREY,
                     table.can_double() ? "H HIT  S STAND  D DOUBLE DOWN" : "H HIT  S STAND");
        screen_.line(0, HELP_ROW + 1, table::GREY, "Q QUIT");
    } else {
        screen_.line(0, HELP_ROW, table::GREY,
                     phase == SESSION_OVER ? "R NEW GAME  Q QUIT" : "SPACE NEXT HAND  Q QUIT");
        screen_.line(0, HELP_ROW + 1, table::GREY, "");
    }
}

} // namespace blackjack

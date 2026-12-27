#include "view.hpp"

#if !RETRO_GRAPHICS

#include <stdio.h>
#include <string.h>
extern "C" {
#include "retro_game.h"
}

namespace depot
{

static const unsigned char artwork[][8] = {{0, 0, 0, 0, 0, 0, 0, 0},
                                           {0xff, 0x11, 0x11, 0xff, 0x44, 0x44, 0xff, 0},
                                           {0, 0, 0x18, 0x18, 0x7e, 0x18, 0x18, 0},
                                           {0, 0x7e, 0x62, 0x52, 0x4a, 0x46, 0x7e, 0},
                                           {0, 0x7e, 0x42, 0x5a, 0x5a, 0x42, 0x7e, 0}};
static const char glyphs[] = " #.$*";
static const unsigned char worker_art[8] = {0, 0x18, 0x18, 0x7e, 0x18, 0x24, 0x42, 0};

bool View::open(const char *title)
{
    return retro_open(title) != 0;
}

/* Only the rows that changed are written: the text layer is slow. */
void View::line_at(int row, const char *text)
{
    char line[39];
    unsigned char n = 0;
    unsigned char old = (unsigned char)strlen(screen_[row]);
    while (*text && n < 38) {
        line[n++] = *text++;
    }
    line[n] = 0;
    if (strcmp(screen_[row], line) == 0) {
        return;
    }
    memcpy(screen_[row], line, n + 1);
    while (n < old) {
        line[n++] = ' ';
    }
    line[n] = 0;
    retro_text(1, (unsigned char)row, line);
}

void View::clear()
{
    retro_clear();
    memset(drawn_, NONE, sizeof drawn_);
    memset(screen_, 0, sizeof screen_);
}

void View::bad_level()
{
    line_at(1, "INVALID LEVEL DATA. Q QUITS.");
}

void View::draw_board(const Warehouse &warehouse)
{
    int cell;
    for (cell = 0; cell < CELLS; ++cell) {
        unsigned char bits = warehouse.cell(cell);
        unsigned char tile = (unsigned char)(bits == WALL             ? 1
                                             : bits == (CRATE | GOAL) ? 4
                                             : bits == CRATE          ? 3
                                             : bits == GOAL           ? 2
                                                                      : 0);
        unsigned char signature = (unsigned char)(tile + (cell == warehouse.worker() ? 8 : 0));
        unsigned char x = (unsigned char)(2 + 2 * (cell % WIDTH));
        unsigned char y = (unsigned char)(4 + cell / WIDTH);
        if (drawn_[cell] == signature) {
            continue;
        }
        drawn_[cell] = signature;
        retro_tile(x, y, artwork[tile], glyphs[tile]);
        if (cell == warehouse.worker()) {
            retro_sprite(x, y, worker_art, '@');
        }
    }
}

void View::draw(const Session &session)
{
    const Warehouse &warehouse = session.warehouse();
    char text[80];
    line_at(0, "DEPOT SHIFT");
    sprintf(text, "%u/%u %s", (unsigned)warehouse.level() + 1, (unsigned)level_count(),
            level_name(warehouse.level()));
    line_at(1, text);
    sprintf(text, "MOVES %lu  PUSHES %lu", warehouse.moves(), warehouse.pushes());
    line_at(2, text);
    draw_board(warehouse);
    line_at(12, "WASD MOVE U UNDO R RESET Q QUIT");
    line_at(13, "@ WORKER  $ CRATE  . GOAL  * DONE");
    line_at(15, warehouse.solved() ? (warehouse.last_level() ? "ALL LEVELS CLEAR!"
                                                             : "LEVEL CLEAR! N FOR NEXT LEVEL")
                                   : session.notice());
}

} // namespace depot

#endif

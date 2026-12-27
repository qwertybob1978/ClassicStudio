/* Watershed Councils in character cells. */
#if !RETRO_GRAPHICS

#include <stdio.h>
#include <string.h>

extern "C" {
#include "retro_game.h"
}

#include "view.hpp"

namespace watershed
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
    unsigned previous = (unsigned)strlen(screen_[row]);
    unsigned n = 0, length;
    while (*text && n < 38) {
        padded[n++] = *text++;
    }
    padded[n] = 0;
    if (strcmp(screen_[row], padded) == 0) {
        return;
    }
    length = n;
    memcpy(screen_[row], padded, length + 1);
    while (n < previous) {
        padded[n++] = ' ';
    }
    padded[n] = 0;
    retro_text(1, (unsigned char)row, padded);
}

void View::draw_map(const Session &session)
{
    static const char TERRAIN[] = ".*^~+";
    const Realm &realm = session.realm();
    char row[WIDTH * 2 + 1];
    int x, y;
    row[WIDTH * 2] = 0;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            int cell = y * WIDTH + x;
            int town, unit;
            row[x * 2] = realm.explored(cell) ? TERRAIN[realm.terrain(cell)] : '?';
            row[x * 2 + 1] = ' ';
            if (!realm.visible(cell)) {
                continue;
            }
            town = realm.town_at(cell);
            unit = realm.unit_at(cell);
            if (town >= 0) {
                row[x * 2] = realm.town(town).side == PLAYER ? 'C' : 'X';
            }
            if (unit >= 0) {
                row[x * 2 + 1] = realm.unit(unit).side == RIVAL   ? '!'
                                 : unit == session.selected()     ? '@'
                                 : realm.unit(unit).type == SCOUT ? 'S'
                                                                  : 'G';
            }
        }
        line(2 + y, row);
    }
}

void View::draw(const Session &session)
{
    char text[80];
    const Realm &realm = session.realm();
    const Faction &player = realm.faction(PLAYER);
    const char *study = player.tech == ALL_TECH ? "DONE"
                        : player.study == CROPS ? "CROPS"
                                                : "METAL";
    line(0, "WATERSHED COUNCILS");
    sprintf(text, "TURN %u/%u  GOLD %u  TOWNS %u", realm.year(), realm.last_year(), player.treasury,
            (unsigned)realm.towns_of(PLAYER));
    line(1, text);
    draw_map(session);
    if (realm.player_unit(session.selected())) {
        const Unit &unit = realm.unit(session.selected());
        sprintf(text, "%s MOVES %u HP %u  %s %u/9", unit.type == SCOUT ? "SCOUT" : "GUARD",
                (unsigned)unit.moves, (unsigned)unit.strength, study, (unsigned)player.science);
    } else {
        sprintf(text, "NO UNIT  %s %u/9", study, (unsigned)player.science);
    }
    line(11, text);
    line(12, "WASD MOVE G NEXT F FOUND E END");
    line(13, "B GUARD  N SCOUT  R STUDY  Q QUIT");
    line(14, realm.outcome() > 0   ? "COUNCILS UNITED!  1 RESTART"
             : realm.outcome() < 0 ? "THE COUNCIL FELL.  1 RESTART"
                                   : session.notice());
}

} // namespace watershed

#endif

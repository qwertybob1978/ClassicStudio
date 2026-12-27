/* The drawing of Glass Archive: the floor, what the guards see, and the status. */
#include "view.hpp"

#include "grid.hpp"
#include "screen.hpp"

namespace screen = expedition::screen;
namespace atlas = expedition::atlas;

namespace glass
{

namespace
{

expedition::GridView grid;
bool placed;

void gallery(const Heist &heist)
{
    int i, x, y;
    int floor = heist.floor();
    grid.draw(floor, ".#KESH");
    for (y = 0; y < atlas::height(floor); ++y) {
        for (x = 0; x < atlas::width(floor); ++x) {
            if (heist.has_card() && atlas::terrain(floor, x, y) == 2) {
                grid.cell(x, y, 0, '.');
            }
            if (atlas::terrain(floor, x, y) == 0 && heist.watched(x, y)) {
                grid.cell(x, y, 6, ':');
            }
        }
    }
    for (i = 0; i < GUARD_LIMIT; ++i) {
        if (heist.on_duty(i)) {
            const Guard &guard = heist.guard(i);
            grid.cell(guard.x, guard.y, 9 + guard.facing, 'G');
        }
    }
    grid.cell(heist.x(), heist.y(), 8, '@');
}

} // namespace

void draw(const Heist &heist)
{
    if (!placed) {
        grid.place(12, 4);
        placed = true;
    }
    screen::begin(true);
    screen::text(1, 0, 7, "Glass Archive");
    screen::text(1, 1, 3, floor_name(heist.floor()));
    gallery(heist);
    screen::text(screen::row(17, 1), screen::row(3, 19), 1,
                 heist.has_card() ? "Card: held" : "Card: missing");
    screen::text(17, screen::row(5, 19), 2, heist.alarm() ? "ALARM" : "Quiet");
    if (heist.alarm()) {
        screen::number(23, screen::row(5, 19), heist.alarm());
    }
    screen::text(1, screen::row(12, 21), 1, "WASD move  E wait  Q quit");
    screen::text(1, screen::row(13, 22), 3, heist.notice());
    if (heist.ending() == expedition::WIN) {
        screen::text(1, screen::row(15, 23), 7, "Archive secured. You slip out.");
    }
    if (heist.ending() == expedition::LOSE) {
        screen::text(1, screen::row(15, 23), 2, "Caught in the gallery.");
    }
    if (heist.ending() == expedition::QUIT) {
        screen::text(1, screen::row(15, 23), 1, "The archive stays sealed.");
    }
    screen::end();
}

} // namespace glass

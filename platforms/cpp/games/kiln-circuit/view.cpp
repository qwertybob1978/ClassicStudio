/* The drawing of Kiln Circuit: the choice before the bout, and the arena. */
#include "view.hpp"

#include "cms_gfx.hpp"
#include "screen.hpp"

namespace screen = expedition::screen;

namespace kiln
{

namespace
{

/* A fighter: the 8 by 8 picture of its pose, four times as large; the second one faces left. */
void silhouette(const Bout &bout, int i)
{
    const unsigned char *pixels = screen::art(2 + bout.sprite(i));
    int x, y, color, left;
    left = bout.fighter(i).x * 4 + (i ? -bout.offset_x(i) : bout.offset_x(i)) * 4;
    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            color = pixels[y * 8 + (i ? 7 - x : x)];
            if (!color) {
                continue;
            }
            if (i && color == 8) {
                color = 14;
            }
            retro_gfx_fill((short)(left + x * 4), (short)(112 + (y + bout.offset_y(i)) * 4), 4, 4,
                           (unsigned char)color);
        }
    }
}

void choice(const Bout &bout)
{
    screen::text(1, 3, 3, bout.two_players() ? "Two players" : "One player vs CPU");
    screen::text(1, 5, 1, opponent_name(bout.difficulty()));
    screen::text(1, 7, 1, "M mode   H difficulty");
    screen::text(1, 8, 1, "E start  Q quit");
    screen::text(1, 11, 1, "P1 AD E/F/G/R   P2 JL U/I/O/P");
}

void arena(const Bout &bout)
{
    int i, width;
    screen::text(1, 2, 8, competitor_name(0));
    screen::text(24, 2, 14, competitor_name(1));
    screen::number(12, 2, bout.fighter(0).rounds);
    screen::number(19, 2, bout.fighter(1).rounds);
    screen::number(14, 4, bout.seconds_left());
    retro_gfx_frame(8, 27, 98, 8, 8);
    retro_gfx_frame(150, 27, 98, 8, 14);
    retro_gfx_fill(9, 28, (short)(bout.fighter(0).hp * 96 / full_health(0)), 6, 8);
    width = bout.fighter(1).hp * 96 / full_health(1);
    retro_gfx_fill((short)(247 - width), 28, (short)width, 6, 14);
    for (i = 0; i < 32; ++i) {
        screen::tile(i, 18, 0);
        screen::tile(i, 19, 1);
    }
    retro_gfx_frame(18, 50, 220, 92, 11);
    retro_gfx_frame(52, 62, 152, 80, 11);
    silhouette(bout, 0);
    silhouette(bout, 1);
    screen::text(1, 21, 1, "Punch  Kick  Block  Spark");
}

} // namespace

void draw(const Bout &bout)
{
    screen::clear();
    screen::text(1, 0, 7, "Kiln Circuit");
    if (!bout.started() && bout.ending() < 0) {
        choice(bout);
        return;
    }
    arena(bout);
    /* The result sits above the arena and the ending below it, clear of the frames. */
    if (bout.between_rounds()) {
        screen::text(1, screen::row(9, 5), 7, bout.result());
    }
    if (bout.ending() == expedition::WIN) {
        screen::text(1, screen::row(10, 23), 7, "Ochre wins the circuit.");
    }
    if (bout.ending() == expedition::LOSE) {
        screen::text(1, screen::row(10, 23), 2, "Basalt wins the circuit.");
    }
    if (bout.ending() == expedition::QUIT) {
        screen::text(1, screen::row(10, 23), 1, "The kiln cools.");
    }
}

} // namespace kiln

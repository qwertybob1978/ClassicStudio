/* The drawing of Bellroot Caravan: the road, or the fight. */
#include "view.hpp"

#include "grid.hpp"
#include "screen.hpp"
#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#endif

namespace screen = expedition::screen;

namespace bellroot
{

namespace
{

expedition::GridView grid;
bool placed;

#if RETRO_GRAPHICS
void draw_enemy(int foe)
{
    const unsigned char *pixels = screen::art(9 + foe);
    int px, py, color;
    retro_gfx_frame(163, 16, 74, 56, 11);
    for (py = 0; py < 8; ++py) {
        for (px = 0; px < 8; ++px) {
            color = pixels[py * 8 + px];
            if (color) {
                retro_gfx_fill((short)(180 + px * 5), (short)(24 + py * 5), 5, 5,
                               (unsigned char)color);
            }
        }
    }
}
#endif

void road(const Caravan &caravan)
{
    int x, y;
    grid.draw(caravan.map(), ".#^?+$!B");
    for (y = 0; y < expedition::atlas::height(caravan.map()); ++y) {
        for (x = 0; x < expedition::atlas::width(caravan.map()); ++x) {
            if (caravan.cleared(x, y)) {
                grid.cell(x, y, 0, '.');
            }
        }
    }
    grid.cell(caravan.x(), caravan.y(), 8, '@');
    screen::text(1, screen::row(10, 19), 3, caravan.notice());
    screen::text(1, screen::row(11, 20), 1, "WASD move  E use  F back");
}

void fight(const Caravan &caravan)
{
    int i;
    screen::text(1, 2, 2, enemy_name(caravan.foe()));
    screen::text(1, 3, 1, "Foe HP");
    screen::number(9, 3, expedition::greater(0, caravan.foe_health()));
#if RETRO_GRAPHICS
    draw_enemy(caravan.foe());
#else
    screen::text(12, 3, 1, "!");
#endif
    for (i = 0; i < PARTY_SIZE; ++i) {
        int row = 5 + i;
        screen::text(2, row, 1, hero_name(i));
        screen::number(12, row, caravan.health(i));
        if (i == caravan.active()) {
            screen::text(1, row, 7, ">");
        }
    }
    screen::text(1, 9, 1, "E hit K skill I tonic F flee");
    screen::text(1, 10, 1, "N next hero    Charges");
    screen::number(29, 10, caravan.charges());
}

} // namespace

void draw(const Caravan &caravan)
{
    if (!placed) {
        grid.place(12, 4);
        placed = true;
    }
    screen::begin(caravan.foe() < 0);
    screen::text(1, 0, 7, "Bellroot Caravan");
    if (caravan.foe() < 0) {
        road(caravan);
    } else {
        fight(caravan);
    }
    screen::text(1, screen::row(13, 22), 1, "Lv    XP      Gold    Tonic");
    screen::number(4, screen::row(13, 22), caravan.level() + 1);
    screen::number(10, screen::row(13, 22), caravan.experience());
    screen::number(20, screen::row(13, 22), caravan.coins());
    screen::number(29, screen::row(13, 22), caravan.tonics());
    if (caravan.ending() == expedition::WIN) {
        screen::text(1, screen::row(15, 23), 7, "The bell rings over the moor.");
    }
    if (caravan.ending() == expedition::LOSE) {
        screen::text(1, screen::row(15, 23), 2, "The caravan has fallen.");
    }
    if (caravan.ending() == expedition::QUIT) {
        screen::text(1, screen::row(15, 23), 1, "The caravan turns back.");
    }
    screen::end();
}

} // namespace bellroot

/* The C++ half of the Ridgefall comparison: prints what ridge_golden.c prints. */
#include "paint.hpp"
#include "ridge_golden.h"

int main(int argc, char **argv)
{
    static ridge::Game game;
    static rt_map map;
    static rt_view view;
    unsigned long state;
    long tick;
    int mission;
    if (argc < 4) {
        return 2;
    }
    mission = atoi(argv[2]);
    state = strtoul(argv[3], 0, 10);
    read_map(argv[1], &map);
    view.pixels = pixels;
    view.width = 160;
    view.height = 200;
    view.distance = 112;
    view.scale = 30;
    rt_setup(&view);
    ridge::Painter painter(view);
    game.start(map, mission);
    for (tick = 0; tick < 4000 && game.ending() == ridge::PLAYING; ++tick) {
        game.tick(map, next_keys(&state, tick));
        printf("%ld %u %u %d %d %d %d %d %d %d %d\n", tick, game.x(), game.y(), game.angle(),
               game.look(), game.health(), game.weapon(), game.ammo(game.weapon()), game.targets(),
               static_cast<int>(game.ending()),
               game.message() ? static_cast<int>(checksum(
                                    reinterpret_cast<const unsigned char *>(game.message()),
                                    strlen(game.message())))
                              : 0);
        if (tick % 5 == 0) {
            painter.draw(game, map);
            ridge::palette(rgb, mission, static_cast<int>(tick / 5));
            printf("frame %08lx %08lx\n", checksum(pixels, sizeof(pixels)),
                   checksum(rgb, sizeof(rgb)));
        }
    }
    return 0;
}

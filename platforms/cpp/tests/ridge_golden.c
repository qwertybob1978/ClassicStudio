/* The C half of the Ridgefall comparison. Arguments: map file, mission, seed. */
#define RIDGE_TICK_RATE 18
#include "ridge_data.h"
#include "ridge_engine.h"
#include "ridge_golden.h"

int main(int argc, char **argv)
{
    static rg_game game;
    static rt_map map;
    rt_view view;
    unsigned long state;
    long tick;
    int mission;
    if (argc < 4) return 2;
    mission = atoi(argv[2]);
    state = strtoul(argv[3], 0, 10);
    read_map(argv[1], &map);
    view.pixels = pixels;
    view.width = 160;
    view.height = 200;
    view.distance = 112;
    view.scale = 30;
    rt_setup(&view);
    rg_start(&game, &map, mission);
    for (tick = 0; tick < 4000 && game.ending == RG_PLAYING; ++tick) {
        rg_tick(&game, &map, next_keys(&state, tick));
        printf("%ld %u %u %d %d %d %d %d %d %d %d\n", tick, game.x, game.y, game.angle, game.look,
               game.health, game.weapon, game.ammo[game.weapon], game.targets, (int)game.ending,
               game.message_time ? (int)checksum((const unsigned char *)game.message, strlen(game.message)) : 0);
        if (tick % 5 == 0) {
            rg_draw(&game, &map, &view);
            rg_palette(rgb, mission, (int)(tick / 5));
            printf("frame %08lx %08lx\n", checksum(pixels, sizeof(pixels)), checksum(rgb, sizeof(rgb)));
        }
    }
    return 0;
}

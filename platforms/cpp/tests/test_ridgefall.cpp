/* The rules of Ridgefall on the PC: the tables and object places of the assets on a flat map. */
#include "check.hpp"
#include "ridge.hpp"

#include <string.h>

using namespace ridge;

static unsigned char heights[256 * 256], surfaces[256 * 256];
static rt_map map;
static Game game;

static void flat_map()
{
    memset(heights, 100, sizeof(heights));
    memset(surfaces, 4 << 5, sizeof(surfaces));
    map.height = heights;
    map.surface = surfaces;
    map.size = 256;
    map.water = 10;
    map.wade = 4;
}

static void test_the_start()
{
    game.start(map, 0);
    CHECK(game.ending() == PLAYING && game.health() == ridge_tuning[0].health);
    CHECK(game.targets() == 3 && game.things() > 3 && game.message() != 0);
    CHECK(game.seconds_left() == ridge_missions[0].seconds);
}

static void test_moving_and_turning()
{
    unsigned short x, y;
    int angle;
    game.start(map, 0);
    x = game.x();
    y = game.y();
    angle = game.angle();
    game.tick(map, KEY_FORWARD);
    CHECK(game.x() != x || game.y() != y);
    game.tick(map, KEY_RIGHT);
    CHECK(game.angle() == ((angle + ridge_tuning[0].turn) & (RT_ANGLES - 1)));
    game.tick(map, KEY_LOOK_UP);
    CHECK(game.look() == 6 && game.ticks() == 3);
}

static void test_the_weapons()
{
    int rounds;
    game.start(map, 0);
    rounds = game.ammo(0);
    game.tick(map, KEY_FIRE);
    CHECK(game.ammo(0) == rounds - 1 && game.flash());
    game.tick(map, KEY_FIRE);
    CHECK(game.ammo(0) == rounds - 1); /* still cooling down */
    game.start(map, 0);
    game.tick(map, KEY_WEAPON2 | KEY_FIRE);
    CHECK(game.weapon() == 1 && game.grenade().live);
    game.start(map, 0);
    game.tick(map, KEY_WEAPON3 | KEY_FIRE);
    CHECK(game.mine().live && game.mine().x == game.x());
}

static void test_the_clock_runs_out()
{
    long i;
    game.start(map, 3);
    for (i = 0; i < 100000L && game.ending() == PLAYING; ++i) {
        game.tick(map, 0);
    }
    CHECK(game.ending() == TIMEUP || game.ending() == DEAD);
}

int main()
{
    flat_map();
    test_the_start();
    test_moving_and_turning();
    test_the_weapons();
    test_the_clock_runs_out();
    return check_report();
}

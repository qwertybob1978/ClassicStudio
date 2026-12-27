/* The rules of Canyon Strike, on the PC, on the terrain of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace canyon;

static World world; /* static, as in the program: the positions start at zero */

static void run(int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        world.tick();
    }
}

static void test_the_start()
{
    world.reset();
    CHECK(world.stage() == 0);
    CHECK(world.lives() == 3);
    CHECK(world.getting_ready());
    CHECK(world.ceiling(0) == 2);
    CHECK(world.ground(0) == 17);
    CHECK(world.ground(4) == 17 + (16 - 17) * 4 / 8);
}

static void test_a_press_of_fire_waits_for_the_start()
{
    world.reset();
    world.fire();
    run(60);
    CHECK(world.firing());
    CHECK(!world.shot(0).on);
    run(1);
    CHECK(!world.firing());
    CHECK(world.shot(0).on);
}

static void test_the_canyon_scrolls()
{
    world.reset();
    run(60 + 60);
    CHECK(world.scroll() == 10);
}

static void test_rock_costs_the_lives()
{
    int i;
    world.reset();
    for (i = 0; i < 2000 && !world.outcome(); ++i) {
        world.steer_y(-1);
        world.tick();
    }
    CHECK(world.outcome() == -1);
    CHECK(world.lives() == 0);
}

int main()
{
    test_the_start();
    test_a_press_of_fire_waits_for_the_start();
    test_the_canyon_scrolls();
    test_rock_costs_the_lives();
    return check_report();
}

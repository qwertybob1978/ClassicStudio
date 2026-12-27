/* The rules of Starfall Guard, on the PC, on the waves of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace starfall;

static World world; /* static, as in the program: the positions start at zero */

static void run(int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        world.tick();
    }
}

static void test_the_first_wave()
{
    world.reset();
    CHECK(world.wave() == 1);
    CHECK(world.lives() == 3);
    CHECK(world.invaders_left() == 32);
    CHECK(world.invader_at(1, 3) == 0);
    CHECK(world.invader_at(2, 3) == -1);
    CHECK(world.shield_at(3, SHIELD_ROW) == 0);
    CHECK(world.shield_at(6, SHIELD_ROW) == -1);
    CHECK(world.getting_ready());
}

static void test_one_shot_at_a_time()
{
    short y;
    world.reset();
    world.fire();
    run(60); /* no firing while getting ready */
    CHECK(!world.shot().on);
    world.fire();
    run(1);
    CHECK(world.shot().on);
    y = world.shot().y;
    world.fire();
    run(1);
    CHECK(world.shot().y < y);
}

static void test_the_cannon_stays_on_the_screen()
{
    world.reset();
    world.steer(-1);
    run(200);
    CHECK(world.cannon_x() == 8);
}

static void test_doing_nothing_loses()
{
    int i;
    world.reset();
    for (i = 0; i < 20000 && !world.outcome(); ++i) {
        world.tick();
    }
    CHECK(world.outcome() == -1);
}

int main()
{
    test_the_first_wave();
    test_one_shot_at_a_time();
    test_the_cannon_stays_on_the_screen();
    test_doing_nothing_loses();
    return check_report();
}

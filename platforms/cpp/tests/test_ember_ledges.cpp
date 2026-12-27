/* The rules of Ember Ledges, on the PC, on the screens of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace ledges;

static void run(World &world, int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        world.tick();
    }
}

static void test_the_start()
{
    World world;
    world.reset();
    CHECK(world.level() == 0);
    CHECK(world.lives() == 3);
    CHECK(world.gems() > 0);
    CHECK(world.on_ground());
    CHECK(world.getting_ready());
    CHECK(world.cell(0, 0) == WALL);
}

static void test_nothing_moves_while_getting_ready()
{
    World world;
    short x;
    world.reset();
    x = world.x();
    world.walk(1);
    run(world, 40);
    CHECK(world.x() == x);
    CHECK(!world.getting_ready());
    run(world, 1);
    CHECK(world.x() > x);
}

static void test_walls_stop_the_hero()
{
    World world;
    world.reset();
    run(world, 40);
    world.walk(-1);
    run(world, 100);
    CHECK(world.x() == 7); /* the wall is the first column; the hero is inset by one pixel */
}

static void test_a_jump_leaves_the_ground_and_lands()
{
    World world;
    short y;
    world.reset();
    run(world, 40);
    y = world.y();
    world.jump();
    CHECK(world.about_to_jump());
    run(world, 3);
    CHECK(world.y() < y);
    CHECK(!world.on_ground());
    run(world, 100);
    CHECK(world.on_ground());
}

int main()
{
    test_the_start();
    test_nothing_moves_while_getting_ready();
    test_walls_stop_the_hero();
    test_a_jump_leaves_the_ground_and_lands();
    return check_report();
}

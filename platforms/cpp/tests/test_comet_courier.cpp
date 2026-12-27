/* The rules of Comet Courier, on the PC, on the map of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace comet;

static World world;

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
    CHECK(world.courier().lives == 3);
    CHECK(world.courier().hp == 3);
    CHECK(world.courier().ammo == 10);
    CHECK(world.courier().gems == 0);
    CHECK(world.courier().gems_total > 0);
    CHECK(world.foe_count() > 0);
    CHECK(world.getting_ready());
    CHECK(world.cell(-1, 0) == '#');
    CHECK(world.cell(0, HEIGHT) == ' ');
}

static void test_firing_uses_ammunition()
{
    world.reset();
    run(40);
    world.fire();
    run(1);
    CHECK(world.courier().ammo == 9);
    CHECK(world.shot(0).life > 0);
    world.fire(); /* too soon */
    run(1);
    CHECK(world.courier().ammo == 9);
}

static void test_running_and_jumping()
{
    int x, y;
    world.reset();
    run(40 + 30);
    x = world.courier().x;
    y = world.courier().y;
    CHECK(world.courier().on_ground);
    world.run(1);
    run(5);
    CHECK(world.courier().x > x);
    world.stop();
    world.jump();
    run(4);
    CHECK(world.courier().y < y);
    CHECK(!world.courier().on_ground);
}

int main()
{
    test_the_start();
    test_firing_uses_ammunition();
    test_running_and_jumping();
    return check_report();
}

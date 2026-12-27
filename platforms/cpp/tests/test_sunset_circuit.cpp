/* The rules of Sunset Circuit, on the PC, on the track of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace race;

static World world;

static void run(int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        world.tick();
    }
}

static void test_the_countdown()
{
    world.init();
    world.reset();
    CHECK(world.state() == COUNTING);
    CHECK(world.rivals() == 4);
    CHECK(world.rank() == 5); /* every rival starts ahead */
    run(105);
    CHECK(world.state() == RACING);
}

static void test_the_throttle()
{
    world.reset();
    CHECK(world.accelerate());
    CHECK(!world.accelerate());
    run(140);
    CHECK(world.player().speed > 0);
}

static void test_standing_still_runs_out_of_time()
{
    int i;
    world.reset();
    for (i = 0; i < 3000 && world.state() != OVER; ++i) {
        world.tick();
    }
    CHECK(world.outcome() == -1);
    CHECK(world.time_left() == 0);
}

static void test_the_road_gets_narrower_with_distance()
{
    world.reset();
    world.project();
    CHECK(world.slice(0).half_width > world.slice(BANDS - 1).half_width);
    CHECK(world.slice(0).center == 128);
}

int main()
{
    test_the_countdown();
    test_the_throttle();
    test_standing_still_runs_out_of_time();
    test_the_road_gets_narrower_with_distance();
    return check_report();
}

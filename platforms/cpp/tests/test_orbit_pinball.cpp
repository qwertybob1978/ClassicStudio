/* The rules of Orbit Pinball, on the PC, on the table of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace pinball;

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
    CHECK(world.state() == WAIT);
    CHECK(world.ball() == 1);
    CHECK(world.score() == 0);
    CHECK(world.camera_row() == ROWS - VIEW_ROWS);
}

static void test_the_plunger_launches_when_let_go()
{
    world.reset();
    world.plunge();
    run(5);
    CHECK(world.charge() > 0);
    CHECK(world.state() == WAIT);
    run(20);
    CHECK(world.state() == PLAY);
    CHECK(world.take_event() != NOTHING);
    CHECK(world.take_event() == NOTHING);
}

static void test_a_flipper_rises_and_falls()
{
    world.reset();
    world.flip_left();
    run(5);
    CHECK(world.flipper(0) == 24);
    CHECK(world.flipper(1) == 0);
    run(40);
    CHECK(world.flipper(0) == 0);
}

static void test_three_balls_end_the_game()
{
    int i;
    world.reset();
    for (i = 0; i < 100000 && world.state() != OVER; ++i) {
        if (world.state() == WAIT && !(i % 3) && world.charge() < 20) {
            world.plunge();
        }
        world.tick();
    }
    CHECK(world.state() == OVER);
    CHECK(world.ball() == 3);
    CHECK(world.outcome() != 0);
}

int main()
{
    test_the_start();
    test_the_plunger_launches_when_let_go();
    test_a_flipper_rises_and_falls();
    test_three_balls_end_the_game();
    return check_report();
}

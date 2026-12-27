/* The rules of Torchlight Crypt, on the PC, on the rooms of the assets. */
#include "check.hpp"
#include "world.hpp"

using namespace crypt;

static World world; /* static, as in the program: the positions start at zero */

static void run(int frames)
{
    int i;
    for (i = 0; i < frames; ++i) {
        world.tick();
    }
}

static void test_the_first_room()
{
    world.reset();
    CHECK(world.room() == 0);
    CHECK(world.hearts() == 3);
    CHECK(!world.has_key());
    CHECK(world.cell(0, 0) == WALL);
    CHECK(world.cell(6, 0) == TORCH);
    CHECK(world.x() == 4 * 8 && world.y() == 9 * 8);
    CHECK(world.monster(0).on);
}

static void test_walls_stop_the_adventurer()
{
    world.reset();
    world.walk(-1, 0);
    run(60);
    CHECK(world.x() == 7); /* the wall is one column; the collision box is inset by one pixel */
}

static void test_the_sword_comes_out_and_goes_back()
{
    world.reset();
    world.swing();
    run(1);
    CHECK(world.attacking() == 8);
    run(8);
    CHECK(!world.attacking());
}

static void test_a_new_game_restores_everything()
{
    run(500);
    world.reset();
    CHECK(world.hearts() == 3);
    CHECK(world.score() == 0);
    CHECK(world.outcome() == 0);
}

int main()
{
    test_the_first_room();
    test_walls_stop_the_adventurer();
    test_the_sword_comes_out_and_goes_back();
    test_a_new_game_restores_everything();
    return check_report();
}

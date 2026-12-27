/* The rules of Cellar Chase, on the PC. */
#include "check.hpp"
#include "maze.hpp"

using namespace maze;

static void run(Maze &model, int frames)
{
    while (frames-- > 0) {
        model.tick();
    }
}

static int count_dots(const Maze &model)
{
    int x, y, dots = 0;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            if (model.cell(x, y) == DOT_CELL || model.cell(x, y) == PELLET_CELL) {
                ++dots;
            }
        }
    }
    return dots;
}

static void test_new_game()
{
    Maze model = Maze();
    model.reset();
    CHECK(model.lives() == 3);
    CHECK(model.score() == 0);
    CHECK(model.level() == 0);
    CHECK(model.outcome() == 0);
    CHECK(model.ready());
    CHECK(model.dots_left() == count_dots(model));
    CHECK(model.cell(0, 0) == WALL_CELL);
}

static void test_ready_time_holds_the_actors()
{
    Maze model = Maze();
    model.reset();
    short x = model.keeper().x;
    model.steer(LEFT);
    run(model, READY_FRAMES);
    CHECK(model.keeper().x == x);
    CHECK(!model.ready());
    run(model, 1);
    CHECK(model.keeper().x == x - 2);
}

static void test_eating_scores()
{
    Maze model = Maze();
    model.reset();
    unsigned short dots = model.dots_left();
    model.steer(LEFT);
    run(model, READY_FRAMES + 8);
    CHECK(model.dots_left() < dots);
    CHECK(model.score() == 10ul * (dots - model.dots_left()));
}

static void test_waiting_keeper_is_caught_and_the_game_ends()
{
    Maze model = Maze();
    model.reset();
    int frames = 0;
    while (model.outcome() == 0 && frames < 20000) {
        model.tick();
        ++frames;
    }
    CHECK(model.outcome() == -1);
    CHECK(model.lives() == 0);
    model.reset();
    CHECK(model.lives() == 3);
    CHECK(model.outcome() == 0);
}

int main()
{
    test_new_game();
    test_ready_time_holds_the_actors();
    test_eating_scores();
    test_waiting_keeper_is_caught_and_the_game_ends();
    return check_report();
}

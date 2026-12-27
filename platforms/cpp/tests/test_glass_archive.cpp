/* The rules of Glass Archive, on the PC, on the floors and patrols of the assets. */
#include "atlas.hpp"
#include "check.hpp"
#include "heist.hpp"

using namespace glass;

static Heist heist;

#define PRESS(name) heist.step(1U << cfg_controls_action_##name, 0)

static void test_the_start()
{
    heist.start();
    CHECK(heist.floor() == 0 && heist.turns() == 0 && !heist.has_card() && heist.alarm() == 0);
    CHECK(heist.on_duty(0));
    CHECK(!heist.step(0, 0));
    CHECK(heist.turns() == 0);
}

static void test_waiting_moves_the_guards()
{
    heist.start();
    int x = heist.guard(0).x;
    int y = heist.guard(0).y;
    CHECK(PRESS(act));
    CHECK(heist.turns() == 1);
    CHECK(heist.guard(0).x != x || heist.guard(0).y != y);
}

static void test_a_guard_sees_ahead_of_itself()
{
    heist.start();
    const Guard &guard = heist.guard(0);
    int x = guard.x + expedition::atlas::STEP_X[guard.facing];
    int y = guard.y + expedition::atlas::STEP_Y[guard.facing];
    if (expedition::atlas::terrain(0, x, y) != expedition::atlas::WALL) {
        CHECK(heist.watched(x, y));
    }
    CHECK(!heist.watched(0, 0));
}

static void test_waiting_in_the_open_stays_a_turn_game()
{
    int i;
    heist.start();
    for (i = 0; i < 200 && heist.ending() < 0; ++i) {
        PRESS(act);
    }
    CHECK(heist.turns() == i);
}

int main()
{
    test_the_start();
    test_waiting_moves_the_guards();
    test_a_guard_sees_ahead_of_itself();
    test_waiting_in_the_open_stays_a_turn_game();
    return check_report();
}

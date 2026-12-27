/* The rules of Kiln Circuit, on the PC, on the animation and opponent tables of the assets. */
#include "bout.hpp"
#include "check.hpp"

using namespace kiln;

static Bout bout;

#define HOLD(name) (1U << cfg_controls_action_##name)

static void test_choosing()
{
    bout.start();
    CHECK(!bout.started() && !bout.two_players());
    CHECK(!bout.step(0, 0));
    int difficulty = bout.difficulty();
    CHECK(bout.step(HOLD(harder), 0));
    CHECK(bout.difficulty() == difficulty + 1);
    bout.step(0, HOLD(mode));
    CHECK(bout.two_players());
    bout.step(HOLD(act), 0);
    CHECK(bout.started() && bout.seconds_left() == 15);
}

static void test_walking_and_striking()
{
    int i;
    bout.start();
    bout.step(HOLD(mode), 0);
    bout.step(HOLD(act), 0);
    for (i = 0; i < 40; ++i) {
        bout.step(HOLD(right), 0);
    }
    CHECK(bout.fighter(0).x == bout.fighter(1).x - 5);
    int health = bout.fighter(1).hp;
    for (i = 0; i < 40; ++i) {
        bout.step(HOLD(act), 0);
    }
    CHECK(bout.fighter(1).hp < health);
    CHECK(bout.fighter(0).hp == full_health(0));
}

static void test_the_computer_wins_against_a_still_fighter()
{
    int i;
    bout.start();
    bout.step(HOLD(act), 0);
    for (i = 0; i < 5000 && bout.ending() < 0; ++i) {
        bout.step(0, 0);
    }
    CHECK(bout.ending() == expedition::LOSE);
    CHECK(bout.fighter(1).rounds == 2);
}

static void test_the_second_player_can_quit()
{
    bout.start();
    CHECK(bout.step(0, HOLD(quit)));
    CHECK(bout.ending() == expedition::QUIT);
}

int main()
{
    test_choosing();
    test_walking_and_striking();
    test_the_computer_wins_against_a_still_fighter();
    test_the_second_player_can_quit();
    return check_report();
}

/* The rules of Touchline Cup, on the PC. */
#include "check.hpp"
#include "match.hpp"
#include "session.hpp"

using namespace touchline;

static void test_the_kickoff()
{
    Match match;
    match.reset();
    CHECK(match.holder() == 0);
    CHECK(match.selected() == 0);
    CHECK(match.elapsed() == 0);
    CHECK(match.position(0).x == 7 && match.position(0).y == 4);
    CHECK(match.occupant(7, 4) == 0);
    CHECK(!match.over());
}

static void test_moving_and_aiming()
{
    Match match;
    match.reset();
    CHECK(match.step(0, -1));
    CHECK(match.position(0).y == 3);
    CHECK(!match.tackle()); /* his own side has the ball */
    CHECK(match.aim() == 4);
    match.change_aim(-1);
    match.change_aim(-1);
    CHECK(match.aim() == 3);
}

static void test_a_shot_from_too_far()
{
    Match match;
    match.reset();
    CHECK(match.shoot() == 0);
    match.switch_player();
    CHECK(!match.pass()); /* the selected player has no ball */
}

static void test_full_time()
{
    Session session;
    int i;
    Result result;
    session.start();
    for (i = 0; i < match_turns(); ++i) {
        result = session.key('e', false, false);
        CHECK(result.screen == Result::DRAW);
    }
    CHECK(session.match().over());
    CHECK(session.key('e', false, false).sound == Result::SILENT);
    CHECK(session.key('r', false, false).sound == Result::WHISTLE);
    CHECK(!session.match().over());
    CHECK(session.key('q', false, false).screen == Result::QUIT);
}

int main()
{
    test_the_kickoff();
    test_moving_and_aiming();
    test_a_shot_from_too_far();
    test_full_time();
    return check_report();
}

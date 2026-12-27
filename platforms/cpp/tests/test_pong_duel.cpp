/* The rules of Pong Duel, on the PC. */
#include "check.hpp"
#include "match.hpp"

using namespace pong;

static Match match;

static Rules rules(unsigned to_win, unsigned speed, bool two)
{
    Rules r;
    r.points_to_win = to_win;
    r.speed = speed;
    r.two_players = two;
    return r;
}

static Controls hands(unsigned one, unsigned two)
{
    Controls c;
    c.player_one = one;
    c.player_two = two;
    c.quit = false;
    c.pause = false;
    return c;
}

static void test_the_serve()
{
    match.start(rules(5, 2, false));
    CHECK(match.ball_x() == 38 && match.ball_y() == 21);
    CHECK(match.bat(0) == 21 && match.bat(1) == 21);
    CHECK(match.points(0) == 0 && match.points(1) == 0);
    CHECK(match.ending() == PLAYING);
    match.step(hands(0, 0));
    CHECK(match.ball_x() == 40 && match.ball_y() == 22);
}

static void test_bats_stay_on_the_court()
{
    int i;
    match.start(rules(9, 1, true));
    for (i = 0; i < 20; ++i) {
        match.step(hands(UP, DOWN));
    }
    CHECK(match.bat(0) == HALF_BAT);
    CHECK(match.bat(1) == COURT_HEIGHT - HALF_BAT);
}

static void test_pause_and_quit()
{
    Controls c;
    match.start(rules(5, 2, false));
    c = hands(0, 0);
    c.pause = true;
    match.step(c);
    CHECK(match.paused() && match.ball_x() == 38);
    match.step(hands(UP, 0));
    CHECK(match.ball_x() == 38 && match.bat(0) == 21);
    match.step(c);
    CHECK(!match.paused() && match.ball_x() == 40);
    c = hands(0, 0);
    c.quit = true;
    match.step(c);
    CHECK(match.ending() == ENDED);
}

static void test_a_smash()
{
    match.start(rules(5, 2, false));
    match.step(hands(FIRE, 0));
    CHECK(match.vertical_speed() == 2);
    CHECK(match.ball_y() == 23);
}

/* Both bats are held at the top, so the served ball passes them. */
static void test_points_and_the_winner()
{
    int i;
    match.start(rules(2, 2, true));
    for (i = 0; i < 200 && match.points(0) + match.points(1) == 0; ++i) {
        match.step(hands(UP, UP));
    }
    CHECK(match.points(0) == 1 && match.points(1) == 0);
    CHECK(match.ball_x() == 38);
    for (i = 0; i < 2000 && match.ending() == PLAYING; ++i) {
        match.step(hands(UP, UP));
    }
    CHECK(match.ending() != PLAYING);
    CHECK(match.points(0) == 2 || match.points(1) == 2);
}

static void test_the_computer_returns_the_serve()
{
    int i;
    match.start(rules(5, 1, false));
    for (i = 0; i < 60 && match.volleys() == 0; ++i) {
        match.step(hands(0, 0));
    }
    CHECK(match.volleys() == 1);
    CHECK(match.points(0) == 0);
}

int main()
{
    test_the_serve();
    test_bats_stay_on_the_court();
    test_pause_and_quit();
    test_a_smash();
    test_points_and_the_winner();
    test_the_computer_returns_the_serve();
    return check_report();
}

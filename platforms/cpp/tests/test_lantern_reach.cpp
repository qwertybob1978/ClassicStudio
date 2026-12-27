/* The rules of Lantern Reach on the PC, on the chart and tables of the assets. */
#include "check.hpp"
#include "reach.hpp"

using namespace lantern;

static Reach game;

static void to_the_dock()
{
    game.start();
    game.step(CMS_ACT(fire));
}

static void test_the_title_and_the_first_port()
{
    game.start();
    CHECK(game.mode() == MODE_TITLE && game.ending() == PLAYING);
    CHECK(game.credits() == rule(RULES_start_credits) && game.hull() == rule(RULES_hull));
    game.step(0);
    CHECK(game.mode() == MODE_TITLE);
    game.step(CMS_ACT(fire));
    CHECK(game.mode() == MODE_DOCK && game.port() == 0 && game.message_shown());
}

static void test_buying_and_selling()
{
    long money, cost;
    to_the_dock();
    money = game.credits();
    cost = game.price(game.port(), game.cursor());
    game.step(CMS_ACT(right));
    CHECK(game.cargo(0) == 1 && game.credits() == money - cost && game.cargo_used() == 1);
    game.step(CMS_ACT(left));
    CHECK(game.cargo(0) == 0 && game.credits() == money);
    game.step(CMS_ACT(left));
    CHECK(game.cargo(0) == 0 && game.credits() == money);
    game.step(CMS_ACT(up));
    CHECK(game.cursor() == GOODS - 1);
}

static void test_the_chart_and_the_launch()
{
    int i;
    to_the_dock();
    game.step(CMS_ACT(fire));
    CHECK(game.mode() == MODE_CHART);
    for (i = 0; i < 2 * PORTS_COUNT; ++i) {
        game.step(CMS_ACT(right));
        CHECK(game.dest() != game.port());
    }
    CHECK(Reach::chart_distance(game.port(), game.dest()) > 0);
    game.step(CMS_ACT(fire));
    CHECK(game.mode() == MODE_FLIGHT && game.speed() == 4);
    CHECK(reach(game.beacon()) >= rule(RULES_leg_start));
}

static void test_flying_and_the_laser()
{
    to_the_dock();
    game.step(CMS_ACT(fire));
    game.step(CMS_ACT(fire));
    game.step(CMS_ACT(faster) | CMS_ACT(fire));
    CHECK(game.speed() == 5 && game.flash() == 2 && game.heat() == 18);
    game.step(CMS_ACT(right));
    CHECK(game.yaw() == 1);
}

/* With nobody at the controls the raiders and rocks either miss or wear the hull down; the game
 * stays in a valid state. */
static void test_a_long_flight_stays_sane()
{
    int i;
    to_the_dock();
    game.step(CMS_ACT(fire));
    game.step(CMS_ACT(fire));
    for (i = 0; i < 20000 && game.ending() == PLAYING && game.mode() == MODE_FLIGHT; ++i) {
        game.step(0);
        CHECK(game.hull() >= 0 && game.hull() <= rule(RULES_hull));
    }
    CHECK(game.ending() == PLAYING || game.ending() == LOST);
}

static void test_quitting()
{
    to_the_dock();
    game.step(CMS_ACT(quit));
    CHECK(game.ending() == QUIT);
}

int main()
{
    test_the_title_and_the_first_port();
    test_buying_and_selling();
    test_the_chart_and_the_launch();
    test_flying_and_the_laser();
    test_a_long_flight_stays_sane();
    test_quitting();
    return check_report();
}

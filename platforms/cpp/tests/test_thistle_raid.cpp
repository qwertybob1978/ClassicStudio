/* The rules of Thistle Raid on the PC, on the levels and tables of the assets. */
#include "check.hpp"
#include "raid.hpp"

using namespace thistle;

static Raid raid;

static void fly_off()
{
    raid.start();
    raid.step(CMS_ACT(fire));
    raid.step(CMS_ACT(fire));
}

static void test_title_briefing_and_flight()
{
    raid.start();
    CHECK(raid.mode() == MODE_TITLE && raid.ending() == PLAYING);
    CHECK(raid.lives() == rule(RULES_lives) && raid.score() == 0 && raid.mission() == 0);
    raid.step(0);
    CHECK(raid.mode() == MODE_TITLE);
    raid.step(CMS_ACT(fire));
    CHECK(raid.mode() == MODE_BRIEF);
    raid.step(CMS_ACT(bomb));
    CHECK(raid.mode() == MODE_PLAY && raid.flight() == ON_GROUND && raid.message_shown());
    CHECK(raid.cell(static_cast<int>(raid.along() / 16), raid.across() / 16) == 'R');
}

static void test_no_weapons_on_the_ground()
{
    fly_off();
    raid.step(CMS_ACT(fire) | CMS_ACT(bomb));
    CHECK(raid.bomb_count() == rule(RULES_bombs) && raid.ammunition() == rule(RULES_ammo));
}

static void test_take_off_shoot_and_bomb()
{
    int i;
    fly_off();
    for (i = 0; i < 30 && raid.flight() == ON_GROUND; ++i) {
        raid.step(raid.speed() < rule(RULES_top_speed) ? CMS_ACT(faster) : CMS_ACT(up));
    }
    CHECK(raid.flight() == IN_AIR && raid.altitude() > 0);
    raid.step(CMS_ACT(up));
    raid.step(CMS_ACT(fire));
    CHECK(raid.ammunition() == rule(RULES_ammo) - 1);
    raid.step(CMS_ACT(bomb));
    CHECK(raid.bomb_count() == rule(RULES_bombs) - 1);
}

static void test_running_off_the_strip_costs_a_plane()
{
    int i;
    fly_off();
    for (i = 0; i < 200 && raid.lives() == rule(RULES_lives); ++i) {
        raid.step(CMS_ACT(faster) | CMS_ACT(left));
    }
    CHECK(raid.lives() == rule(RULES_lives) - 1);
    CHECK(raid.flight() == ON_GROUND && raid.speed() == 0);
}

static void test_the_last_plane()
{
    int i;
    fly_off();
    for (i = 0; i < 5000 && raid.ending() == PLAYING; ++i) {
        raid.step(CMS_ACT(faster) | CMS_ACT(left));
    }
    CHECK(raid.ending() == LOST && raid.lives() == 0);
}

static void test_quitting()
{
    fly_off();
    raid.step(CMS_ACT(quit));
    CHECK(raid.ending() == QUIT);
}

int main()
{
    test_title_briefing_and_flight();
    test_no_weapons_on_the_ground();
    test_take_off_shoot_and_bomb();
    test_running_off_the_strip_costs_a_plane();
    test_the_last_plane();
    test_quitting();
    return check_report();
}

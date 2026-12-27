/* The rules of Floodplain Signals, on the PC, on the scenarios of the assets. */
#include "atlas.hpp"
#include "campaign.hpp"
#include "check.hpp"

using namespace floodplain;

static Campaign campaign;

#define PRESS(name) campaign.step(1U << cfg_controls_action_##name, 0)

static void test_the_start()
{
    campaign.start();
    CHECK(campaign.scenario() == 0 && campaign.turn() == 1 && campaign.selected() < 0);
    CHECK(campaign.units() > 1 && campaign.units() <= UNIT_LIMIT);
    CHECK(campaign.cursor_x() == campaign.unit(0).x && campaign.cursor_y() == campaign.unit(0).y);
    CHECK(campaign.occupied(campaign.unit(0).x, campaign.unit(0).y) == 0);
    CHECK(!campaign.step(0, 0));
}

static void test_selecting_and_moving()
{
    campaign.start();
    PRESS(act);
    CHECK(campaign.selected() == 0);
    int x = campaign.unit(0).x;
    int y = campaign.unit(0).y;
    int i;
    for (i = 0; i < 4; ++i) {
        int nx = x + expedition::atlas::STEP_X[i];
        int ny = y + expedition::atlas::STEP_Y[i];
        if (expedition::atlas::terrain(0, nx, ny) != expedition::atlas::WALL &&
            campaign.occupied(nx, ny) < 0) {
            static const int keys[4] = {cfg_controls_action_up, cfg_controls_action_down,
                                        cfg_controls_action_left, cfg_controls_action_right};
            campaign.step(1U << keys[i], 0);
            PRESS(act);
            CHECK(campaign.unit(0).x == nx && campaign.unit(0).y == ny);
            CHECK(campaign.unit(0).spent == 1);
            break;
        }
    }
    CHECK(i < 4);
}

static void test_turns_pass_until_the_field_is_lost()
{
    int i;
    campaign.start();
    PRESS(end);
    CHECK(campaign.turn() == 2 && campaign.selected() < 0);
    for (i = 0; i < 100 && campaign.ending() < 0; ++i) {
        PRESS(end);
    }
    CHECK(campaign.ending() == expedition::LOSE);
}

int main()
{
    test_the_start();
    test_selecting_and_moving();
    test_turns_pass_until_the_field_is_lost();
    return check_report();
}

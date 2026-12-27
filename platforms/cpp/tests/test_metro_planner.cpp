/* The rules of Metro Planner on the PC, on the tables of the assets. */
#include <string.h>

#include "check.hpp"
#include "city.hpp"

using namespace metro;

static City city;

static unsigned short at(int x, int y)
{
    return static_cast<unsigned short>(y * WIDTH + x);
}

/* A cell of open land, found from the top left. */
static void go_to_grass()
{
    int i;
    for (i = 0; i < CELLS; ++i) {
        if (city.kind(static_cast<unsigned short>(i)) == GRASS) {
            city.move_to(static_cast<unsigned char>(i % WIDTH), static_cast<unsigned char>(i / WIDTH));
            return;
        }
    }
}

static void test_a_new_city()
{
    city.start(0);
    CHECK(city.ending() == PLAYING && city.months() == 0 && city.population() == 0);
    CHECK(city.funds() == scenarios[0].funds && city.tax() == tuning[0].tax_default);
    CHECK(city.cursor_x() == 16 && city.cursor_y() == 9 && city.tool() == TOOL_ROAD);
    CHECK(city.approval() == 100 && city.note()[0] == '\0');
}

static void test_building_costs_money()
{
    unsigned short here;
    city.start(0);
    go_to_grass();
    here = at(city.cursor_x(), city.cursor_y());
    city.key(' ');
    CHECK(city.kind(here) == ROAD && city.roads() == 1);
    CHECK(city.funds() == scenarios[0].funds - tools[TOOL_ROAD].cost);
    CHECK(city.take_event() == EVENT_BUILD && city.event() == EVENT_NONE);
    city.key(' ');
    CHECK(strcmp(city.note(), "SITE NOT CLEAR") == 0 && city.take_event() == EVENT_ERROR);
    city.key('e');
    CHECK(city.kind(here) == GRASS && city.tool() == TOOL_ROAD);
    CHECK(strcmp(city.note(), "CLEARED") == 0);
}

static void test_power_and_road()
{
    city.start(0);
    go_to_grass();
    city.key('6');
    city.key(' ');
    CHECK(city.has(at(city.cursor_x(), city.cursor_y()), POWERED));
    city.key('d');
    city.key('1');
    city.key(' ');
    if (city.kind(at(city.cursor_x(), city.cursor_y())) == HOUSING) {
        CHECK(city.has(at(city.cursor_x(), city.cursor_y()), POWERED));
        CHECK(!city.has(at(city.cursor_x(), city.cursor_y()), BY_ROAD));
    }
}

static void test_months_tax_and_views()
{
    int i;
    city.start(0);
    city.key('n');
    CHECK(city.months() == 1 && city.history(HISTORY - 1) == 0);
    city.key('+');
    CHECK(city.tax() == tuning[0].tax_default + 1);
    for (i = 0; i < 40; ++i) {
        city.key('-');
    }
    CHECK(city.tax() == 0);
    for (i = 0; i < VIEW_COUNT; ++i) {
        CHECK(city.view() == i);
        city.key('v');
    }
    CHECK(city.view() == VIEW_NORMAL);
    city.key('p');
    CHECK(city.running());
}

static void test_the_cursor_stays_on_the_map()
{
    int i;
    city.start(0);
    for (i = 0; i < 60; ++i) {
        city.key('a');
        city.key('w');
    }
    CHECK(city.cursor_x() == 0 && city.cursor_y() == 0);
}

static void test_quitting_and_the_next_city()
{
    city.start(0);
    city.key('C');
    CHECK(city.scenario() == 1 && city.funds() == scenarios[1].funds);
    city.key('q');
    CHECK(city.quit() && city.ending() == QUIT);
    city.key('r');
    CHECK(city.ending() == PLAYING);
}

/* An empty city with high taxes dismisses its mayor or goes on; it never wins. */
static void test_years_without_people()
{
    int i;
    city.start(0);
    for (i = 0; i < 240; ++i) {
        city.key('n');
    }
    CHECK(city.ending() != WIN && city.population() == 0);
}

int main()
{
    test_a_new_city();
    test_building_costs_money();
    test_power_and_road();
    test_months_tax_and_views();
    test_the_cursor_stays_on_the_map();
    test_quitting_and_the_next_city();
    test_years_without_people();
    return check_report();
}

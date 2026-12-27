/* The battle of Mars Conquest on the PC, on the maps and tables of the colour DOS edition. */
#include "check.hpp"
#include "save.hpp"
#include "world.hpp"
#include "mars_maps.h"

#include <stdio.h>

using namespace mars;

static World world;

static void test_the_first_mission()
{
    int i, actors = 0;
    world.reset(0);
    CHECK(world.ending() == -1 && world.ticks() == 0 && world.size() == MARS_SIZE);
    CHECK(world.side(0).credits == world.economy().start);
    for (i = 0; i < MARS_CAP; ++i) {
        if (world.actor(i).hp) {
            ++actors;
        }
    }
    CHECK(actors == world.map().spawns);
    CHECK(world.actor(world.headquarters(0)).type == MARS_CASTRUM);
    CHECK(world.explored(world.cell(world.actor(world.headquarters(0)).x,
                                    world.actor(world.headquarters(0)).y)));
}

static void test_selecting_and_moving()
{
    int i;
    unsigned char x, y, unit = NONE;
    world.reset(0);
    world.select(0, 0, 0, 0, true);
    for (i = 0; i < MARS_CAP; ++i) {
        if (world.selected(i) && unit == NONE) {
            unit = static_cast<unsigned char>(i);
        }
    }
    CHECK(unit != NONE);
    x = world.actor(unit).x;
    y = world.actor(unit).y;
    world.order(MOVE, world.cell(static_cast<unsigned char>(x + 6), y));
    for (i = 0; i < 200; ++i) {
        world.tick();
    }
    CHECK(world.actor(unit).x != x || world.actor(unit).y != y);
}

static void test_building_costs_credits()
{
    unsigned short money;
    int dx, dy;
    bool built = false;
    world.reset(0);
    money = world.side(0).credits;
    for (dy = -3; dy < 5 && !built; ++dy) {
        for (dx = -3; dx < 5 && !built; ++dx) {
            built = world.produce(
                0, MARS_SOLAR,
                static_cast<unsigned char>(world.actor(world.headquarters(0)).x + dx),
                static_cast<unsigned char>(world.actor(world.headquarters(0)).y + dy));
        }
    }
    CHECK(built);
    CHECK(world.side(0).credits == money - mars_stats[MARS_SOLAR].cost);
    CHECK(world.side(0).queue.type == MARS_SOLAR);
    CHECK(!world.produce(0, MARS_SOLAR, 0, 0));
}

static int army(int team)
{
    int i, count = 0;
    for (i = 0; i < MARS_CAP; ++i) {
        if (world.actor(i).hp && world.actor(i).team == team) {
            ++count;
        }
    }
    return count;
}

static void test_the_syndicate_builds_up()
{
    int i, start, most = 0;
    world.reset(0);
    start = army(1);
    for (i = 0; i < 3000 && world.ending() < 0; ++i) {
        world.tick();
        if (army(1) > most) {
            most = army(1);
        }
    }
    CHECK(most > start);
}

static void test_saving_and_loading()
{
    unsigned char x = 5, y = 7;
    unsigned short ticks;
    int i;
    world.reset(1);
    for (i = 0; i < 50; ++i) {
        world.tick();
    }
    ticks = world.ticks();
    CHECK(SaveFile::save(world, x, y));
    for (i = 0; i < 50; ++i) {
        world.tick();
    }
    x = y = 0;
    CHECK(SaveFile::load(world, x, y));
    CHECK(world.ticks() == ticks && world.mission() == 1 && x == 5 && y == 7);
    remove("mars.sav");
}

int main()
{
    test_the_first_mission();
    test_selecting_and_moving();
    test_building_costs_credits();
    test_the_syndicate_builds_up();
    test_saving_and_loading();
    return check_report();
}

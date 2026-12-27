/* The rules of Crypt Delve, on the PC, on the generator recipe of the assets. */
#include <string.h>

#include "check.hpp"
#include "delve.hpp"

using namespace crypt;

static Delve delve;
static Delve other;

static bool walkable(int x, int y)
{
    unsigned char cell = delve.cell(x, y);
    return cell == gen_crypt.floor || cell == gen_crypt.door || cell == gen_crypt.stairs;
}

static void test_a_floor()
{
    delve.start();
    delve.generate_floor();
    CHECK(delve.ending() == EXPLORING);
    CHECK(delve.floor_number() == 1 && delve.health() == FULL_HEALTH && delve.turns() == 0);
    CHECK(delve.hero() >= 0);
    CHECK(walkable(delve.hero() % gen_crypt_WIDTH, delve.hero() / gen_crypt_WIDTH));
    CHECK(delve.object_count() > 0 && delve.object_count() <= MAX_OBJECTS);
}

static void test_the_same_floor_every_time()
{
    delve.start();
    delve.generate_floor();
    other.start();
    other.generate_floor();
    CHECK(delve.hero() == other.hero());
    CHECK(delve.object_count() == other.object_count());
}

static void test_walls_stop_and_steps_count()
{
    static const char keys[] = "wasd";
    static const int across[] = {0, -1, 0, 1};
    static const int down[] = {-1, 0, 1, 0};
    int i;
    for (i = 0; i < 4; ++i) {
        delve.start();
        delve.generate_floor();
        int from = delve.hero();
        int x = from % gen_crypt_WIDTH + across[i];
        int y = from / gen_crypt_WIDTH + down[i];
        delve.step(keys[i], false);
        if (!walkable(x, y)) {
            CHECK(delve.hero() == from && delve.turns() == 0);
        } else {
            CHECK(delve.turns() == 1);
        }
    }
}

static void test_striking_and_quitting()
{
    delve.start();
    delve.generate_floor();
    delve.step(' ', false);
    CHECK(delve.turns() == 1);
    delve.step('x', false);
    CHECK(delve.turns() == 1 && delve.ending() == EXPLORING);
    delve.step('q', false);
    CHECK(delve.ending() == ENDED);
}

int main()
{
    test_a_floor();
    test_the_same_floor_every_time();
    test_walls_stop_and_steps_count();
    test_striking_and_quitting();
    return check_report();
}

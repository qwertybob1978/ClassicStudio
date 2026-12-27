/* The rules of Bellroot Caravan, on the PC, on the maps and tables of the assets. */
#include <string.h>

#include "atlas.hpp"
#include "caravan.hpp"
#include "check.hpp"

using namespace bellroot;
namespace atlas = expedition::atlas;

static Caravan caravan;

#define PRESS(name) caravan.step(1U << cfg_controls_action_##name, 0)

/* Walks to a cell of the first map that has the terrain, round the walls. */
static bool walk_to(int terrain)
{
    static int queue[CELL_LIMIT], from[CELL_LIMIT], way[CELL_LIMIT];
    const unsigned keys[4] = {1U << cfg_controls_action_up, 1U << cfg_controls_action_down,
                              1U << cfg_controls_action_left, 1U << cfg_controls_action_right};
    int map = caravan.map();
    int width = atlas::width(map);
    int head, tail = 1, d, at, count = 0;
    memset(from, -1, sizeof from);
    queue[0] = caravan.y() * width + caravan.x();
    from[queue[0]] = queue[0];
    for (head = 0; head < tail; ++head) {
        at = queue[head];
        if (atlas::terrain(map, at % width, at / width) == terrain) {
            for (; at != queue[0]; at = from[at]) {
                way[count++] = at;
            }
            while (count && caravan.foe() < 0) {
                at = way[--count];
                for (d = 0; d < 4; ++d) {
                    if ((caravan.y() + atlas::STEP_Y[d]) * width + caravan.x() +
                            atlas::STEP_X[d] ==
                        at) {
                        caravan.step(keys[d], 0);
                        break;
                    }
                }
            }
            return count == 0;
        }
        for (d = 0; d < 4; ++d) {
            int nx = at % width + atlas::STEP_X[d];
            int ny = at / width + atlas::STEP_Y[d];
            int next = ny * width + nx;
            if (atlas::terrain(map, nx, ny) != atlas::WALL && from[next] < 0) {
                from[next] = at;
                queue[tail++] = next;
            }
        }
    }
    return false;
}

static void test_the_start()
{
    caravan.start();
    CHECK(caravan.map() == 0 && caravan.x() == 1 && caravan.y() == 1);
    CHECK(caravan.foe() < 0 && caravan.coins() == 5 && caravan.tonics() == 0);
    CHECK(caravan.health(0) == 24 && caravan.health(2) == 31);
    CHECK(!caravan.step(0, 0));
}

static void test_walls_stop()
{
    caravan.start();
    CHECK(!PRESS(up));
    CHECK(caravan.x() == 1 && caravan.y() == 1);
}

static void test_the_errand_and_the_shop()
{
    caravan.start();
    CHECK(walk_to(3));
    PRESS(act);
    CHECK(caravan.quest() == 1);
    CHECK(caravan.cues() > 0);
    CHECK(walk_to(4));
    PRESS(act);
    CHECK(caravan.tonics() == 1 && caravan.coins() == 2);
}

static void test_a_fight()
{
    int rounds;
    caravan.start();
    CHECK(walk_to(3));
    PRESS(act);
    CHECK(walk_to(5));
    PRESS(act);
    CHECK(caravan.map() == 1);
    CHECK(walk_to(6));
    CHECK(caravan.foe() >= 0);
    CHECK(caravan.charges() == 2);
    for (rounds = 0; rounds < 100 && caravan.foe() >= 0 && caravan.ending() < 0; ++rounds) {
        PRESS(act);
    }
    CHECK(caravan.foe() < 0);
    CHECK(caravan.kills() == 1 && caravan.experience() > 0);
    CHECK(caravan.cleared(caravan.x(), caravan.y()));
}

int main()
{
    test_the_start();
    test_walls_stop();
    test_the_errand_and_the_shop();
    test_a_fight();
    return check_report();
}

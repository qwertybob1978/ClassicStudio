/* The rules of Vector Arena, on the PC, on the waves of the assets. */
#include "check.hpp"
#include "arena.hpp"

using namespace arena;

static Arena sortie;

static void test_the_start()
{
    sortie.start();
    CHECK(sortie.wave() == 1);
    CHECK(sortie.lives() == 3);
    CHECK(sortie.ending() == FLYING);
    CHECK(sortie.rock(0).live == 1);
    CHECK(sortie.rock(3).live == 0); /* the first wave has three rocks */
}

static void test_turning_and_firing()
{
    sortie.start();
    sortie.step('a', false);
    CHECK(sortie.heading() == 248);
    sortie.step('d', false);
    CHECK(sortie.heading() == 0);
    sortie.step(' ', false);
    CHECK(sortie.shot_ticks() == 47);
    CHECK(sortie.shot_y() == 144); /* heading 0 is up */
}

static void test_pause_and_quit()
{
    sortie.start();
    sortie.step('p', false);
    CHECK(sortie.paused());
    sortie.step('a', false);
    CHECK(sortie.heading() == 0);
    sortie.step('q', false);
    CHECK(sortie.ending() == QUIT);
}

int main()
{
    test_the_start();
    test_turning_and_firing();
    test_pause_and_quit();
    return check_report();
}

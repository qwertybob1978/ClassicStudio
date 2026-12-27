/* The rules of HCM, on the PC, on the rooms and tables of the assets. */
#include <string.h>

#include "check.hpp"
#include "museum.hpp"

using namespace hcm;

static Museum museum;

static void press(const char *keys)
{
    while (*keys) {
        museum.step(*keys++);
    }
}

static void test_opening_a_case()
{
    museum.start();
    CHECK(museum.page() == TITLE && museum.ending() == RUNNING);
    CHECK(!museum.step('z'));
    CHECK(museum.step('1'));
    CHECK(museum.page() == BRIEF && museum.file() == 0);
    CHECK(museum.minutes() == full_minutes() && museum.collected_count() == 0);
    press(" ");
    CHECK(museum.page() == ROOM);
    CHECK(museum.topics() > 0);
}

static void test_a_note_costs_minutes()
{
    int n;
    museum.start();
    press("1 ");
    for (n = 0; n < museum.topics() && museum.topic_locked(n); ++n) {
    }
    CHECK(n < museum.topics());
    CHECK(museum.step('1' + n));
    CHECK(museum.collected_count() == 1 && museum.topic_done(n));
    CHECK(museum.minutes() < full_minutes());
}

static void test_asking_a_computer()
{
    museum.start();
    press("1 ncc1");
    CHECK(museum.page() == EXHIBIT);
    CHECK(museum.step('1'));
    CHECK(!museum.asked(museum.machine(), SPECS));
    CHECK(strncmp(museum.message(), "Not examined", 12) == 0);
}

/* The right medium on the right computer wins; another computer does not. */
static void test_the_attempt()
{
    char keys[] = "1 a00y";
    museum.start();
    keys[3] = (char)('1' + case_medium(0));
    keys[4] = (char)('1' + case_machine(0));
    press(keys);
    CHECK(museum.ending() == WIN && museum.page() == RESULT);
    press("r");
    CHECK(museum.page() == TITLE && museum.ending() == RUNNING);
    keys[4] = (char)('1' + (case_machine(0) + 1) % machines());
    press(keys);
    CHECK(museum.ending() == WRONG_MACHINE);
}

int main()
{
    test_opening_a_case();
    test_a_note_costs_minutes();
    test_asking_a_computer();
    test_the_attempt();
    return check_report();
}

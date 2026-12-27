/* The rules of Watershed Councils, on the PC, on the map of the assets. */
#include "check.hpp"
#include "realm.hpp"
#include "session.hpp"

using namespace watershed;

static int first_unit(const Realm &realm, int side, int type)
{
    int i;
    for (i = 0; i < UNIT_LIMIT; ++i) {
        const Unit &unit = realm.unit(i);
        if (unit.cell != NO_CELL && unit.side == side && unit.type == type) {
            return i;
        }
    }
    return -1;
}

static void test_the_opening()
{
    Realm realm;
    realm.reset();
    CHECK(realm.year() == 1);
    CHECK(realm.outcome() == 0);
    CHECK(realm.towns_of(PLAYER) == 1);
    CHECK(realm.towns_of(RIVAL) == 1);
    CHECK(realm.faction(PLAYER).treasury == 6);
    CHECK(first_unit(realm, PLAYER, SCOUT) >= 0);
    CHECK(first_unit(realm, PLAYER, GUARD) >= 0);
}

static void test_recruiting_needs_gold_and_an_empty_capital()
{
    Realm realm;
    int index;
    realm.reset();
    CHECK(realm.recruit(PLAYER, SCOUT) == -1); /* the first scout stands on the capital */
    CHECK(realm.move_unit(first_unit(realm, PLAYER, SCOUT), NORTH) == MOVED);
    index = realm.recruit(PLAYER, SCOUT);
    CHECK(index >= 0);
    CHECK(realm.unit(index).moves == 0);
    CHECK(realm.faction(PLAYER).treasury == 2);
    CHECK(realm.recruit(PLAYER, GUARD) == -1);
}

static void test_movement_runs_out()
{
    Realm realm;
    int guard, i;
    MoveResult result = MOVED;
    realm.reset();
    guard = first_unit(realm, PLAYER, GUARD);
    for (i = 0; i < 20 && result == MOVED; ++i) {
        result = realm.move_unit(guard, (i & 1) ? WEST : EAST);
    }
    CHECK(result == NEED_MOVES);
}

static void test_turns_end_the_game()
{
    Realm realm;
    int i;
    realm.reset();
    for (i = 0; i < 40 && !realm.outcome(); ++i) {
        realm.end_turn();
    }
    CHECK(realm.outcome() == -1);
}

static void test_the_keys()
{
    Session session;
    session.new_game();
    CHECK(session.key('z', false, false).screen == Result::UNCHANGED);
    CHECK(session.key('g', false, false).sound == Result::SELECT);
    CHECK(session.key('e', false, false).sound == Result::BUILD);
    CHECK(session.realm().year() == 2);
    CHECK(session.key('1', false, false).screen == Result::CLEAR_AND_DRAW);
    CHECK(session.realm().year() == 1);
    CHECK(session.key('q', false, false).screen == Result::QUIT);
}

int main()
{
    test_the_opening();
    test_recruiting_needs_gold_and_an_empty_capital();
    test_movement_runs_out();
    test_turns_end_the_game();
    test_the_keys();
    return check_report();
}

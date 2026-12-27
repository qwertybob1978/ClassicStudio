/* The rules and keys of Depot Shift, on the PC. */
#include "check.hpp"
#include "session.hpp"

using namespace depot;

/** The first way the worker can step, as a key, or 0. */
static int open_key(const Warehouse &warehouse)
{
    static const char keys[] = "wasd";
    static const int dx[] = {0, -1, 0, 1};
    static const int dy[] = {-1, 0, 1, 0};
    int i;
    for (i = 0; i < 4; ++i) {
        Warehouse copy = warehouse;
        if (copy.move(dx[i], dy[i])) {
            return keys[i];
        }
    }
    return 0;
}

static void test_every_level_is_a_puzzle()
{
    int i;
    Warehouse warehouse = Warehouse();
    for (i = 0; i < level_count(); ++i) {
        CHECK(warehouse.load(i));
        CHECK(!warehouse.solved());
    }
}

static void test_move_and_undo()
{
    Session session = Session();
    CHECK(session.start(0));
    int before = session.warehouse().worker();
    CHECK(session.key(open_key(session.warehouse())).screen == Result::DRAW);
    CHECK(session.warehouse().moves() == 1);
    CHECK(session.warehouse().worker() != before);
    CHECK(session.key('u').sound == Result::UNDONE);
    CHECK(session.warehouse().worker() == before);
    CHECK(session.warehouse().moves() == 0);
    CHECK(session.key('u').sound == Result::SILENT);
    CHECK_TEXT(session.notice(), "NO MOVES TO UNDO");
}

static void test_keys()
{
    Session session = Session();
    session.start(0);
    CHECK(session.key('n').screen == Result::DRAW);
    CHECK_TEXT(session.notice(), "COMPLETE THIS LEVEL FIRST");
    CHECK(session.key('z').screen == Result::UNCHANGED);
    CHECK(session.key('r').screen == Result::CLEAR_AND_DRAW);
    CHECK(session.key('q').screen == Result::QUIT);
}

int main()
{
    test_every_level_is_a_puzzle();
    test_move_and_undo();
    test_keys();
    return check_report();
}

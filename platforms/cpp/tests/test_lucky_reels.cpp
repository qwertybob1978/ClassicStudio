/* The rules and keys of Lucky Reels, on the PC. */
#include "check.hpp"
#include "session.hpp"

using namespace reels;

static void test_pay_line()
{
    int kind;
    int i;
    for (i = 0; i < pay_count(); ++i) {
        Pay row = pay(i);
        int line[REELS] = {row.symbol, row.symbol, row.symbol};
        CHECK(Machine::multiplier(line, kind) == row.three);
        CHECK(kind == 3);
    }
}

static void test_a_spin_costs_the_bet()
{
    Machine machine = Machine();
    machine.new_session(7);
    long credits = machine.credits();
    CHECK(credits == (long)tuning().start_credits);
    CHECK(!machine.toggle_hold(0)); /* nothing to hold before the first spin */
    CHECK(machine.spin());
    CHECK(machine.credits() == credits - machine.bet() + machine.last_win());
    CHECK(machine.spins() == 1);
}

static void test_the_seed_gives_the_spins()
{
    Machine a = Machine();
    Machine b = Machine();
    int i, reel;
    a.new_session(42);
    b.new_session(42);
    for (i = 0; i < 20; ++i) {
        a.spin();
        b.spin();
        for (reel = 0; reel < REELS; ++reel) {
            CHECK(a.shown(reel, 0) == b.shown(reel, 0));
        }
    }
}

static void test_one_reel_after_a_losing_spin()
{
    Machine machine = Machine();
    machine.new_session(2); /* the first spin pays nothing */
    CHECK(machine.spin());
    CHECK(machine.last_win() == 0);
    int symbol = machine.shown(1, 0);
    CHECK(machine.change_bet(4));
    CHECK(machine.toggle_hold(0));
    CHECK(machine.toggle_hold(1)); /* moves the hold */
    CHECK(!machine.held(0) && machine.held(1));
    CHECK(machine.bet() == 1); /* the stake of the spin before */
    CHECK(!machine.change_bet(1));
    machine.spin();
    CHECK(machine.shown(1, 0) == symbol);
    CHECK(machine.hold_spent());
    CHECK(!machine.toggle_hold(1));
    machine.new_session(3); /* the first spin pays */
    CHECK(machine.spin());
    CHECK(machine.last_win() > 0);
    CHECK(!machine.toggle_hold(0));
}

static void test_keys()
{
    Session session = Session();
    session.reset();
    CHECK(session.key('w') == NOTHING);
    CHECK(session.key('p') == SHOW_PAYS);
    CHECK(session.key('x') == RETURN);
    CHECK(session.key(' ') == BEGIN);
    CHECK(session.key('w') == BET);
    CHECK(session.key('e') == SPIN);
    CHECK(session.key('q') == QUIT);
}

int main()
{
    test_pay_line();
    test_a_spin_costs_the_bet();
    test_the_seed_gives_the_spins();
    test_one_reel_after_a_losing_spin();
    test_keys();
    return check_report();
}

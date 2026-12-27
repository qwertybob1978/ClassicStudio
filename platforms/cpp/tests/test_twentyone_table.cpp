/* The rules and keys of Twenty-One Table, on the PC. */
#include "check.hpp"
#include "session.hpp"

using namespace blackjack;

class FakeStage : public Stage
{
  public:
    FakeStage() : menus(0), tables(0)
    {
    }
    virtual void clear()
    {
    }
    virtual void show_menu()
    {
        ++menus;
    }
    virtual void show_table(const Table &)
    {
        ++tables;
    }
    virtual void sound(Sound)
    {
    }

    int menus, tables;
};

static void test_cards()
{
    CHECK(card_value(0) == 11);
    CHECK(card_value(9) == 10);
    CHECK(card_value(12) == 10);
    CHECK(card_value(14) == 2);
}

static void test_rounds_move_the_chips_by_the_bet()
{
    Table table = Table();
    int round;
    table.new_session(3);
    for (round = 0; round < 30 && table.phase() != SESSION_OVER; ++round) {
        long chips = table.chips(), bet = table.bet();
        CHECK(table.deal());
        CHECK(table.hand_size(PLAYER) == 2);
        if (table.phase() == PLAYING) {
            CHECK(table.stand());
        }
        long won = table.chips() - chips;
        if (table.outcome() == PUSH) {
            CHECK(won == 0);
        } else if (table.outcome() == LOSE || table.outcome() == BUST) {
            CHECK(won == -bet);
        } else if (table.outcome() == NATURAL) {
            CHECK(won == bet * 3 / 2);
        } else {
            CHECK(won == bet);
        }
        table.next_round();
    }
}

static void test_bet_limits()
{
    Table table = Table();
    table.new_session(1);
    long lowest = table.bet();
    table.change_bet(-5);
    CHECK(table.bet() == lowest);
    table.change_bet(100);
    CHECK(table.bet() <= table.chips());
}

static void test_keys()
{
    FakeStage stage;
    Session session = Session();
    session.reset(stage);
    CHECK(session.key('h'));
    CHECK(stage.tables == 0);
    session.key(' ');
    CHECK(stage.tables == 1);
    session.key(' ');
    CHECK(session.table().hand_size(PLAYER) == 2);
    CHECK(!session.key('q'));
}

int main()
{
    test_cards();
    test_rounds_move_the_chips_by_the_bet();
    test_bet_limits();
    test_keys();
    return check_report();
}

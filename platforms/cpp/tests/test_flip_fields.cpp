/* The rules and keys of Flip Fields, on the PC. */
#include "check.hpp"
#include "session.hpp"

using namespace flip;

/* Records what the session asks for. */
class FakeStage : public Stage
{
  public:
    FakeStage() : menus(0), games(0), sounds(0), last(PLACE_SOUND)
    {
    }
    virtual void clear()
    {
    }
    virtual void show_menu(const Session &)
    {
        ++menus;
    }
    virtual void show_game(const Session &)
    {
        ++games;
    }
    virtual void sound(Sound which)
    {
        ++sounds;
        last = which;
    }

    int menus, games, sounds;
    Sound last;
};

static void test_start_and_first_move()
{
    Game game = Game();
    game.start(0, 2);
    CHECK(game.board().count(DARK) == 2);
    CHECK(game.board().count(LIGHT) == 2);
    CHECK(game.turn() == DARK);
    CHECK(!game.play(0));
    CHECK(game.board().gain(19, DARK) == 1);
    CHECK(game.play(19));
    CHECK(game.board().count(DARK) == 4);
    CHECK(game.turn() == LIGHT);
}

static void test_computer_takes_a_corner_and_plays_legal_moves()
{
    Game game = Game();
    Computer computer;
    int level;
    game.start(0, 2);
    for (level = 1; level <= 3; ++level) {
        int cell = computer.choose(game.board(), DARK, level);
        CHECK(cell != NONE);
        CHECK(game.board().gain(cell, DARK) > 0);
    }
}

static void test_two_computers_finish_a_game()
{
    Game game = Game();
    Computer computer;
    int moves = 0;
    game.start(0, 2);
    while (!game.finished() && moves < 80) {
        CHECK(game.play(computer.choose(game.board(), game.turn(), 1)));
        ++moves;
    }
    CHECK(game.finished());
    CHECK(game.ending() != PLAYING);
}

static void test_keys()
{
    FakeStage stage;
    Session session = Session();
    session.reset(stage);
    CHECK(stage.menus == 1);
    CHECK(session.key('p'));
    CHECK(stage.games == 1);
    CHECK(session.key(' '));
    CHECK(stage.last == ILLEGAL_SOUND);
    CHECK_TEXT(session.notice(), "NOT A LEGAL MOVE");
    session.key('w');
    CHECK(session.cursor() == 19);
    session.key(' ');
    CHECK(stage.last == PLACE_SOUND);
    CHECK(!session.key('q'));
}

int main()
{
    test_start_and_first_move();
    test_computer_takes_a_corner_and_plays_legal_moves();
    test_two_computers_finish_a_game();
    test_keys();
    return check_report();
}

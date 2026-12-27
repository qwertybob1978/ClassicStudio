/* The rules of Switchboard, on the PC. */
#include "check.hpp"
#include "board.hpp"
#include "puzzle_level.h"

using namespace switchboard;

static void test_pressing_the_scramble_again_solves_it()
{
    Board board;
    int i;
    bool solved = false;
    board.restart();
    CHECK(!board.solved());
    for (i = 0; i < SIZE * SIZE; ++i) {
        if (PUZZLE_SCRAMBLE & (1u << i)) {
            board.point(i % SIZE, i / SIZE);
            solved = board.toggle();
        }
    }
    CHECK(solved);
    CHECK(board.solved());
    CHECK(!board.toggle()); /* a solved board stays solved */
    CHECK(board.solved());
}

static void test_the_cursor_stays_on_the_board()
{
    Board board;
    board.restart();
    board.move_cursor(-1, 0);
    CHECK(board.x() == 0);
    board.move_cursor(0, -1);
    CHECK(board.y() == 0);
    board.point(SIZE - 1, SIZE - 1);
    board.move_cursor(1, 0);
    CHECK(board.x() == SIZE - 1);
}

int main()
{
    test_pressing_the_scramble_again_solves_it();
    test_the_cursor_stays_on_the_board();
    return check_report();
}

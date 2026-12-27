#include "board.hpp"
#include "puzzle_level.h"

namespace switchboard
{

void Board::flip(int x, int y)
{
    lights_ ^= 1u << (y * SIZE + x);
}

void Board::press(int x, int y)
{
    flip(x, y);
    if (x > 0) {
        flip(x - 1, y);
    }
    if (x + 1 < SIZE) {
        flip(x + 1, y);
    }
    if (y > 0) {
        flip(x, y - 1);
    }
    if (y + 1 < SIZE) {
        flip(x, y + 1);
    }
}

void Board::restart()
{
    int i;
    lights_ = 0;
    for (i = 0; i < SIZE * SIZE; ++i) {
        if (PUZZLE_SCRAMBLE & (1u << i)) {
            press(i % SIZE, i / SIZE);
        }
    }
    x_ = y_ = 0;
}

void Board::point(int x, int y)
{
    x_ = (unsigned char)x;
    y_ = (unsigned char)y;
}

void Board::move_cursor(int dx, int dy)
{
    int x = x_ + dx, y = y_ + dy;
    if (x >= 0 && x < SIZE && y >= 0 && y < SIZE) {
        point(x, y);
    }
}

bool Board::toggle()
{
    if (solved()) {
        return false;
    }
    press(x_, y_);
    return solved();
}

} // namespace switchboard

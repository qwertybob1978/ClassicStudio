#include <string.h>
#include "depot.hpp"
#include "depot_data.h"

#if LEVELS_COUNT < 1 || LEVELS_COUNT > 255
#error Depot Shift needs between one and 255 levels
#endif

namespace depot
{

int level_count()
{
    return LEVELS_COUNT;
}

const char *level_name(int index)
{
    return levels[index].name;
}

bool Warehouse::load(int index)
{
    const levels_row &level = levels[index];
    const char *rows[HEIGHT];
    int row, column, cell, crates = 0, goals = 0;
    rows[0] = level.r0;
    rows[1] = level.r1;
    rows[2] = level.r2;
    rows[3] = level.r3;
    rows[4] = level.r4;
    rows[5] = level.r5;
    rows[6] = level.r6;
    memset(board_, 0, sizeof board_);
    worker_ = NONE;
    for (row = 0; row < HEIGHT; ++row) {
        if (strlen(rows[row]) != WIDTH) {
            return false;
        }
        for (column = 0; column < WIDTH; ++column) {
            char symbol = rows[row][column];
            cell = row * WIDTH + column;
            if (symbol == '#') {
                board_[cell] = WALL;
            } else if (symbol != ' ' && symbol != '.' && symbol != '$' && symbol != '*' &&
                       symbol != '@' && symbol != '+') {
                return false;
            }
            if (symbol == '.' || symbol == '*' || symbol == '+') {
                board_[cell] |= GOAL;
                ++goals;
            }
            if (symbol == '$' || symbol == '*') {
                board_[cell] |= CRATE;
                ++crates;
            }
            if (symbol == '@' || symbol == '+') {
                if (worker_ != NONE) {
                    return false;
                }
                worker_ = (unsigned char)cell;
            }
        }
    }
    level_ = (unsigned char)index;
    moves_ = pushes_ = 0;
    head_ = count_ = 0;
    return worker_ != NONE && crates != 0 && crates == goals;
}

bool Warehouse::solved() const
{
    int cell;
    for (cell = 0; cell < CELLS; ++cell) {
        if ((board_[cell] & (CRATE | GOAL)) == CRATE) {
            return false;
        }
    }
    return true;
}

int Warehouse::neighbour(int from, int dx, int dy)
{
    int x = from % WIDTH + dx;
    int y = from / WIDTH + dy;
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
        return NONE;
    }
    return y * WIDTH + x;
}

bool Warehouse::move(int dx, int dy)
{
    int next, destination = NONE;
    if (solved()) {
        return false;
    }
    next = neighbour(worker_, dx, dy);
    if (next == NONE || (board_[next] & WALL)) {
        return false;
    }
    if (board_[next] & CRATE) {
        destination = neighbour(next, dx, dy);
        if (destination == NONE || (board_[destination] & (WALL | CRATE))) {
            return false;
        }
        board_[next] &= (unsigned char)~CRATE;
        board_[destination] |= CRATE;
        ++pushes_;
    }
    history_[head_].worker_before = worker_;
    history_[head_].crate_after = (unsigned char)destination;
    head_ = (unsigned char)((head_ + 1) % UNDO);
    if (count_ < UNDO) {
        ++count_;
    }
    worker_ = (unsigned char)next;
    ++moves_;
    return true;
}

bool Warehouse::undo()
{
    int destination;
    if (!count_) {
        return false;
    }
    --count_;
    head_ = (unsigned char)((head_ + UNDO - 1) % UNDO);
    destination = history_[head_].crate_after;
    if (destination != NONE) {
        board_[destination] &= (unsigned char)~CRATE;
        board_[worker_] |= CRATE;
        --pushes_;
    }
    worker_ = history_[head_].worker_before;
    --moves_;
    return true;
}

} // namespace depot

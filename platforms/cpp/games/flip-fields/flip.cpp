#include "flip.hpp"
#include "flip_rules.h"

#if FLIP_WIDTH != 8 || FLIP_HEIGHT != 8
#error Flip Fields needs an 8 x 8 board in flip.cmrules
#endif
#if FLIP_LEVELS < 1
#error Flip Fields needs at least one start position in flip.cmrules
#endif

namespace flip
{

static const signed char STEP_X[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
static const signed char STEP_Y[8] = {-1, -1, -1, 0, 0, 1, 1, 1};

int start_count()
{
    return FLIP_LEVELS;
}

const char *start_name(int start)
{
    return flip_names[start];
}

bool hints_by_default()
{
    return FLIP_RULE_HINTS != 0;
}

void Board::set_up(int start)
{
    int cell;
    for (cell = 0; cell < CELLS; ++cell) {
        unsigned char glyph = flip_cells[start * CELLS + cell];
        cells_[cell] = (unsigned char)(glyph == flip_piece_glyphs[0]   ? DARK
                                       : glyph == flip_piece_glyphs[1] ? LIGHT
                                                                       : EMPTY);
    }
}

/* Walks from a square in one direction; returns how many opponent discs it would turn (0 when the
 * line is not closed by a disc of the mover). */
int Board::line(int cell, int direction, Disc side) const
{
    int x = cell % SIZE + STEP_X[direction];
    int y = cell / SIZE + STEP_Y[direction];
    int run = 0;
    while (x >= 0 && x < SIZE && y >= 0 && y < SIZE) {
        Disc disc = at(y * SIZE + x);
        if (disc != other(side)) {
            return disc == side ? run : 0;
        }
        ++run;
        x += STEP_X[direction];
        y += STEP_Y[direction];
    }
    return 0;
}

int Board::gain(int cell, Disc side) const
{
    int direction, total = 0;
    if (cells_[cell] != EMPTY) {
        return 0;
    }
    for (direction = 0; direction < 8; ++direction) {
        total += line(cell, direction, side);
    }
    return total;
}

int Board::place(int cell, Disc side)
{
    int direction, step, total = 0;
    for (direction = 0; direction < 8; ++direction) {
        int run = line(cell, direction, side);
        int x = cell % SIZE;
        int y = cell / SIZE;
        for (step = 0; step < run; ++step) {
            x += STEP_X[direction];
            y += STEP_Y[direction];
            cells_[y * SIZE + x] = (unsigned char)side;
        }
        total += run;
    }
    cells_[cell] = (unsigned char)side;
    return total;
}

bool Board::has_move(Disc side) const
{
    int cell;
    for (cell = 0; cell < CELLS; ++cell) {
        if (gain(cell, side)) {
            return true;
        }
    }
    return false;
}

int Board::count(Disc side) const
{
    int cell, total = 0;
    for (cell = 0; cell < CELLS; ++cell) {
        total += cells_[cell] == side;
    }
    return total;
}

/* Corner, the diagonal neighbour of a corner (x square), the edge squares next to a corner, other
 * edges, inside. */
int Board::weight(int cell)
{
    int x = cell % SIZE, y = cell / SIZE;
    bool edge_x = x == 0 || x == 7, edge_y = y == 0 || y == 7;
    bool near_x = x == 1 || x == 6, near_y = y == 1 || y == 6;
    if (edge_x && edge_y) {
        return FLIP_RULE_CORNER;
    }
    if (near_x && near_y) {
        return FLIP_RULE_X_SQUARE;
    }
    if ((edge_x && near_y) || (edge_y && near_x)) {
        return FLIP_RULE_C_SQUARE;
    }
    if (edge_x || edge_y) {
        return FLIP_RULE_EDGE;
    }
    return 1;
}

int Board::score(Disc side) const
{
    int cell, total = 0;
    for (cell = 0; cell < CELLS; ++cell) {
        if (cells_[cell] == side) {
            total += weight(cell);
        } else if (cells_[cell] != EMPTY) {
            total -= weight(cell);
        }
    }
    return total;
}

int Computer::depth_of(int level)
{
    int depth = level >= 3 ? FLIP_RULE_HARD_DEPTH : FLIP_RULE_NORMAL_DEPTH;
    return depth > 3 ? 3 : depth;
}

/* The score is from the point of view of the side to move. */
int Computer::search(int depth, Disc side, int alpha, int beta, int ply)
{
    const Board &here = ply_[ply];
    Board &next = ply_[ply + 1];
    int cell, score, best = -INFINITE;
    bool any = false;
    for (cell = 0; cell < CELLS; ++cell) {
        if (!here.gain(cell, side)) {
            continue;
        }
        any = true;
        next = here;
        next.place(cell, side);
        score =
            depth <= 1 ? next.score(side) : -search(depth - 1, other(side), -beta, -alpha, ply + 1);
        if (score > best) {
            best = score;
        }
        if (best > alpha) {
            alpha = best;
        }
        if (alpha >= beta) {
            break;
        }
    }
    if (!any) {
        if (!here.has_move(other(side))) {
            return (here.count(side) - here.count(other(side))) * 100;
        }
        return depth <= 1 ? here.score(side)
                          : -search(depth - 1, other(side), -beta, -alpha, ply + 1);
    }
    return best;
}

int Computer::choose(const Board &board, Disc side, int level)
{
    int cell, pick = NONE, best = -INFINITE - 1;
    int depth = depth_of(level);
    for (cell = 0; cell < CELLS; ++cell) {
        int score = board.gain(cell, side);
        if (!score) {
            continue;
        }
        if (level > 1) {
            ply_[0] = board;
            ply_[0].place(cell, side);
            ply_[1] = ply_[0];
            score = depth <= 1 ? ply_[0].score(side)
                               : -search(depth - 1, other(side), -INFINITE, INFINITE, 1);
            if (!ply_[0].has_move(other(side)) && !ply_[0].has_move(side)) {
                score = (ply_[0].count(side) - ply_[0].count(other(side))) * 100;
            }
        }
        if (score > best) {
            best = score;
            pick = cell;
        }
    }
    return pick;
}

void Game::start(int start_position, int players)
{
    board_.set_up(start_position);
    players_ = (unsigned char)players;
    turn_ = DARK;
    finished_ = 0;
    passed_ = EMPTY;
    if (!board_.has_move(DARK) && !board_.has_move(LIGHT)) {
        finished_ = 1;
    }
}

bool Game::play(int cell)
{
    Disc side = turn(), rival = other(side);
    if (finished_ || !board_.gain(cell, side)) {
        return false;
    }
    board_.place(cell, side);
    passed_ = EMPTY;
    if (board_.has_move(rival)) {
        turn_ = (unsigned char)rival;
    } else if (board_.has_move(side)) {
        passed_ = (unsigned char)rival;
    } else {
        finished_ = 1;
    }
    return true;
}

Ending Game::ending() const
{
    int dark = board_.count(DARK), light = board_.count(LIGHT);
    if (!finished_) {
        return PLAYING;
    }
    return dark > light ? DARK_WINS : light > dark ? LIGHT_WINS : DRAW;
}

} // namespace flip

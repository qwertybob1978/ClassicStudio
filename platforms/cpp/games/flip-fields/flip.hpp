#ifndef CMS_CPP_FLIP_HPP
#define CMS_CPP_FLIP_HPP

/* Flip Fields, the rules: a disc-flipping game on an 8 x 8 board (the public-domain rules of
 * Reversi) with a computer player. Integer arithmetic only. The start positions, the depths and the
 * square values come from flip.cmrules (flip_rules.h).
 *
 * No constructors: the program keeps the objects in static memory. Call Game::start() first. */

#include <string.h>

namespace flip
{

const int SIZE = 8;
const int CELLS = 64;
const int NONE = 255;

enum Disc { EMPTY, DARK, LIGHT };
enum Ending { PLAYING, DARK_WINS, LIGHT_WINS, DRAW };

int start_count();
const char *start_name(int start);
bool hints_by_default();

inline Disc other(Disc side)
{
    return side == DARK ? LIGHT : DARK;
}

/** A position. */
class Board
{
  public:
    /** Sets the start position of the rules pack. */
    void set_up(int start);
    Disc at(int cell) const
    {
        return (Disc)cells_[cell];
    }
    /** Discs a move on this square would flip; 0 means the move is not legal. */
    int gain(int cell, Disc side) const;
    /** Puts a disc and turns the trapped ones; returns how many. */
    int place(int cell, Disc side);
    bool has_move(Disc side) const;
    int count(Disc side) const;
    /** The positional value of the discs, for the side. */
    int score(Disc side) const;

  private:
    int line(int cell, int direction, Disc side) const;
    static int weight(int cell);

    unsigned char cells_[CELLS];
};

/** The computer: negamax with alpha-beta cuts. Its boards are members to keep the stack small. */
class Computer
{
  public:
    /** The square to play at level 1 to 3, or NONE when the side must pass. */
    int choose(const Board &board, Disc side, int level);

  private:
    enum { INFINITE = 30000 };

    static int depth_of(int level);
    int search(int depth, Disc side, int alpha, int beta, int ply);

    Board ply_[4];
};

class Game
{
  public:
    /** A new game from a start position, for one player (against the computer) or two. */
    void start(int start_position, int players);
    /** Plays the square for the side to move; false when the move is not legal. */
    bool play(int cell);
    Ending ending() const;

    const Board &board() const
    {
        return board_;
    }
    Disc turn() const
    {
        return (Disc)turn_;
    }
    int players() const
    {
        return players_;
    }
    bool finished() const
    {
        return finished_ != 0;
    }
    /** The side that had no move after the last one, or EMPTY. */
    Disc passed() const
    {
        return (Disc)passed_;
    }

  private:
    Board board_;
    unsigned char turn_;
    unsigned char players_;
    unsigned char finished_;
    unsigned char passed_;
};

} // namespace flip

#endif

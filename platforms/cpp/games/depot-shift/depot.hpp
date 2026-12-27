#ifndef CMS_CPP_DEPOT_HPP
#define CMS_CPP_DEPOT_HPP

/* Depot Shift, the rules: original warehouse puzzles with one-crate pushes. The levels come from
 * depot.cmdata, through depot_data.h.
 *
 * The class has no constructor, so that the program can keep it in static memory; call load(). */

namespace depot
{

const int WIDTH = 9;
const int HEIGHT = 7;
const int CELLS = WIDTH * HEIGHT;
const int UNDO = 64;
const int NONE = 255;

/* What a cell holds, as bits. */
const unsigned char WALL = 1;
const unsigned char GOAL = 2;
const unsigned char CRATE = 4;

int level_count();
const char *level_name(int index);

class Warehouse
{
  public:
    /** Starts a level. False when its data is not a valid puzzle. */
    bool load(int index);
    /** One step of the worker, pushing a crate if there is one. False when the way is blocked. */
    bool move(int dx, int dy);
    /** Takes back the last move, of the last UNDO ones. */
    bool undo();
    bool solved() const;
    /** True on the last level. */
    bool last_level() const
    {
        return level_ + 1 == level_count();
    }

    unsigned char cell(int index) const
    {
        return board_[index];
    }
    int worker() const
    {
        return worker_;
    }
    int level() const
    {
        return level_;
    }
    unsigned long moves() const
    {
        return moves_;
    }
    unsigned long pushes() const
    {
        return pushes_;
    }

  private:
    struct Move {
        unsigned char worker_before;
        unsigned char crate_after;
    };

    static int neighbour(int from, int dx, int dy);

    unsigned char board_[CELLS];
    unsigned char worker_;
    unsigned char level_;
    Move history_[UNDO];
    unsigned char head_;
    unsigned char count_;
    unsigned long moves_;
    unsigned long pushes_;
};

} // namespace depot

#endif

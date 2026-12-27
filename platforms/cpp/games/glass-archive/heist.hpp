#ifndef CMS_CPP_GLASS_ARCHIVE_HEIST_HPP
#define CMS_CPP_GLASS_ARCHIVE_HEIST_HPP

/* The rules of Glass Archive: guards on their rounds, their sight and hearing, a card and a lift. */

#include "expedition.hpp"

namespace glass
{

const int GUARD_LIMIT = 4;
const int CELL_LIMIT = 96;

struct Guard {
    int x, y, facing, point, reverse;
};

const char *floor_name(int floor);

class Heist : public expedition::Outcome
{
  public:
    void start();
    /** True when the picture changed. */
    bool step(unsigned input, unsigned second);

    int floor() const
    {
        return floor_;
    }
    int x() const
    {
        return x_;
    }
    int y() const
    {
        return y_;
    }
    bool has_card() const
    {
        return card_;
    }
    int alarm() const
    {
        return alarm_;
    }
    int turns() const
    {
        return turns_;
    }
    const char *notice() const
    {
        return notice_;
    }
    /** True when the guard walks this floor. */
    bool on_duty(int guard) const;
    const Guard &guard(int index) const
    {
        return guards_[index];
    }
    /** True when a guard of this floor sees the cell. */
    bool watched(int x, int y) const;

  private:
    void load_floor();
    bool sight_line(int ax, int ay, int bx, int by) const;
    bool sees(int guard, int x, int y) const;
    int way(int gx, int gy, int tx, int ty);
    void follow(int guard, bool noise);
    void patrol(int ground, bool noise);

    Guard guards_[GUARD_LIMIT];
    unsigned char steps_[CELL_LIMIT], frontier_[CELL_LIMIT];
    int floor_, x_, y_, alarm_, turns_;
    bool card_;
    const char *notice_;
};

} // namespace glass

#endif

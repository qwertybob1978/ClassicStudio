#ifndef CMS_CPP_FLOODPLAIN_CAMPAIGN_HPP
#define CMS_CPP_FLOODPLAIN_CAMPAIGN_HPP

/* The rules of Floodplain Signals: two small squads on a grid, turns, cover and objectives. */

#include "expedition.hpp"

namespace floodplain
{

const int UNIT_LIMIT = 8;
const int GRID_WIDTH = 16;
const int GRID_CELLS = 192;

struct Unit {
    unsigned char x, y, kind, hp, side, spent;
};

/* The names and tables of the assets. */
const char *class_name(int kind);
int class_move(int kind);
int class_range(int kind);
const char *scenario_name(int scenario);
/** True when the scenario is won by reaching the flag, false by clearing the field. */
bool scenario_flag(int scenario);

class Campaign : public expedition::Outcome
{
  public:
    void start();
    /** True when the picture changed. */
    bool step(unsigned input, unsigned second);

    int scenario() const
    {
        return scenario_;
    }
    int turn() const
    {
        return turn_;
    }
    int cursor_x() const
    {
        return cursor_x_;
    }
    int cursor_y() const
    {
        return cursor_y_;
    }
    int units() const
    {
        return count_;
    }
    const Unit &unit(int index) const
    {
        return units_[index];
    }
    /** The living unit on a cell, or -1. */
    int occupied(int x, int y) const;
    /** The unit that has the orders, or -1. */
    int selected() const
    {
        return selected_;
    }
    const char *notice() const
    {
        return notice_;
    }

  private:
    void load_scenario();
    void move_cursor(unsigned input);
    void end_turn();
    void order();
    void reachable(const Unit &unit);
    void routes();
    void enemy_order(Unit &unit);
    int cover(int x, int y) const;
    int damage(const Unit &attacker, const Unit &target) const;
    void strike(Unit &attacker, Unit &target);
    void check_objective();

    Unit units_[UNIT_LIMIT];
    unsigned char distance_[GRID_CELLS], route_[GRID_CELLS], queue_[GRID_CELLS];
    int scenario_, count_, cursor_x_, cursor_y_, selected_, turn_;
    const char *notice_;
};

} // namespace floodplain

#endif

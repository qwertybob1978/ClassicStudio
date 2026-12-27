#ifndef CMS_CPP_WATERSHED_REALM_HPP
#define CMS_CPP_WATERSHED_REALM_HPP

/* The rules of Watershed Councils: towns, units, science and the rival on a map that comes from the
 * assets (watershed_map.h). No screen, no keys. */

#include "watershed_map.h"

#if WATERSHED_COLUMNS > 16 || WATERSHED_ROWS > 9 || WATERSHED_GRID != 2 ||                         \
    WATERSHED_TERRAINS != 5 || WATERSHED_UNIT_TYPES != 2 || WATERSHED_SIDES != 2 ||                \
    WATERSHED_S0_OBJECTIVES != 2 || WATERSHED_S0_UNITS > 16
#error Watershed expects a square map up to 16x9 with five terrains, two factions, two unit types and two capitals
#endif

namespace watershed
{

const int WIDTH = WATERSHED_COLUMNS;
const int HEIGHT = WATERSHED_ROWS;
const int CELLS = WATERSHED_COLUMNS * WATERSHED_ROWS;
const int UNIT_LIMIT = 16;
const int TOWN_LIMIT = 10;
const unsigned char NO_CELL = 255;

const int SCOUT = 0;
const int GUARD = 1;
const int PLAYER = 0;
const int RIVAL = 1;
const int CROPS = 1;
const int METAL = 2;
const int ALL_TECH = CROPS | METAL;

enum Direction { NORTH, EAST, SOUTH, WEST };
enum MoveResult { MOVED, CANNOT_ENTER, NEED_MOVES, UNIT_BLOCKED, DEFEATED };

struct Unit {
    unsigned char cell, side, type, strength, moves;
};

struct Town {
    unsigned char cell, side, population, food;
};

struct Faction {
    unsigned int treasury;
    unsigned char science, tech, study;
};

class Realm
{
  public:
    void reset();

    MoveResult move_unit(int index, int direction);
    /** True when the scout has become a town. */
    bool found_town(int index);
    /** The slot of the new unit, or -1 when there is no gold or no room. */
    int recruit(int side, int type);
    /** Changes what the player studies, until the first advance is known. */
    void change_study();
    void end_turn();
    void refresh_sight();

    int unit_at(int cell) const;
    int town_at(int cell) const;
    int towns_of(int side) const;
    bool player_unit(int index) const;

    const Unit &unit(int index) const
    {
        return units_[index];
    }
    const Town &town(int index) const
    {
        return towns_[index];
    }
    const Faction &faction(int side) const
    {
        return factions_[side];
    }
    bool explored(int cell) const
    {
        return explored_[cell] != 0;
    }
    bool visible(int cell) const
    {
        return sight_[cell] != 0;
    }
    int terrain(int cell) const
    {
        return watershed_terrain[cell];
    }
    unsigned year() const
    {
        return year_;
    }
    unsigned last_year() const
    {
        return WATERSHED_S0_TURNS;
    }
    /** 1 the player has won, -1 the player has lost, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    void reveal_from(int cell);
    void check_outcome();
    void income(int side);
    void refresh_units(int side);
    void plan_approach(unsigned char *steps) const;
    int next_step(int index, const unsigned char *steps) const;
    void rival_turn();

    Unit units_[UNIT_LIMIT];
    Town towns_[TOWN_LIMIT];
    Faction factions_[2];
    unsigned char capitals_[2], explored_[CELLS], sight_[CELLS];
    unsigned int year_;
    int outcome_;
};

} // namespace watershed

#endif

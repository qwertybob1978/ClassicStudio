/* The rules of Watershed Councils. */
#include "realm.hpp"

#include <string.h>

namespace
{

const int TERRAIN_RIDGE = 2;
const int TERRAIN_WATER = 3;
const int TERRAIN_MEADOW = 4;

int adjacent(int cell, int direction)
{
    using namespace watershed;
    switch (direction) {
        case NORTH:
            return cell >= WIDTH ? cell - WIDTH : NO_CELL;
        case EAST:
            return cell % WIDTH + 1 < WIDTH ? cell + 1 : NO_CELL;
        case SOUTH:
            return cell < CELLS - WIDTH ? cell + WIDTH : NO_CELL;
        default:
            return cell % WIDTH ? cell - 1 : NO_CELL;
    }
}

int distance(int a, int b)
{
    int x = a % watershed::WIDTH - b % watershed::WIDTH;
    int y = a / watershed::WIDTH - b / watershed::WIDTH;
    return (x < 0 ? -x : x) + (y < 0 ? -y : y);
}

int travel_cost(int destination)
{
    int cost = watershed_cost[watershed_terrain[destination]];
    if (cost != WATERSHED_IMPASSABLE && (watershed_flags[destination] & WATERSHED_OVERLAY_ROAD)) {
        return 1;
    }
    return cost ? cost : 1;
}

unsigned char movement(int type)
{
    return watershed_unit_types[type * 4 + 1];
}

} // namespace

namespace watershed
{

int Realm::unit_at(int cell) const
{
    int i;
    for (i = 0; i < UNIT_LIMIT; ++i) {
        if (units_[i].cell == cell) {
            return i;
        }
    }
    return -1;
}

int Realm::town_at(int cell) const
{
    int i;
    for (i = 0; i < TOWN_LIMIT; ++i) {
        if (towns_[i].cell == cell) {
            return i;
        }
    }
    return -1;
}

bool Realm::player_unit(int index) const
{
    return index < UNIT_LIMIT && units_[index].cell != NO_CELL && units_[index].side == PLAYER;
}

void Realm::reveal_from(int cell)
{
    int center_x = cell % WIDTH, center_y = cell / WIDTH;
    int x, y, radius;
    for (y = center_y - 2; y <= center_y + 2; ++y) {
        if (y < 0 || y >= HEIGHT) {
            continue;
        }
        radius = 2 - (y < center_y ? center_y - y : y - center_y);
        for (x = center_x - radius; x <= center_x + radius; ++x) {
            if (x < 0 || x >= WIDTH) {
                continue;
            }
            sight_[y * WIDTH + x] = 1;
            explored_[y * WIDTH + x] = 1;
        }
    }
}

void Realm::refresh_sight()
{
    int i;
    memset(sight_, 0, sizeof sight_);
#if !WATERSHED_S0_FOG
    memset(sight_, 1, sizeof sight_);
    memset(explored_, 1, sizeof explored_);
    return;
#endif
    for (i = 0; i < UNIT_LIMIT; ++i) {
        if (units_[i].cell != NO_CELL && units_[i].side == PLAYER) {
            reveal_from(units_[i].cell);
        }
    }
    for (i = 0; i < TOWN_LIMIT; ++i) {
        if (towns_[i].cell != NO_CELL && towns_[i].side == PLAYER) {
            reveal_from(towns_[i].cell);
        }
    }
}

void Realm::reset()
{
    int i;
    year_ = 1;
    outcome_ = 0;
    memset(explored_, 0, sizeof explored_);
    for (i = 0; i < UNIT_LIMIT; ++i) {
        units_[i].cell = NO_CELL;
    }
    for (i = 0; i < TOWN_LIMIT; ++i) {
        towns_[i].cell = NO_CELL;
    }
    memset(factions_, 0, sizeof factions_);
    for (i = 0; i < 2; ++i) {
        const unsigned char *capital = &watershed_s0_objectives[i * 4];
        int side = capital[0];
        capitals_[side] = (unsigned char)(capital[2] * WIDTH + capital[1]);
        towns_[side].cell = capitals_[side];
        towns_[side].side = (unsigned char)side;
        towns_[side].population = 2;
        towns_[side].food = 0;
        factions_[side].treasury = 6;
        factions_[side].study = CROPS;
    }
    for (i = 0; i < WATERSHED_S0_UNITS; ++i) {
        const unsigned char *placement = &watershed_s0_units[i * 7];
        if (placement[5]) {
            continue;
        }
        units_[i].type = placement[0];
        units_[i].side = placement[1];
        units_[i].strength = placement[2];
        units_[i].cell = (unsigned char)(placement[4] * WIDTH + placement[3]);
        units_[i].moves = movement(units_[i].type);
    }
    refresh_sight();
}

int Realm::towns_of(int side) const
{
    int i, count = 0;
    for (i = 0; i < TOWN_LIMIT; ++i) {
        if (towns_[i].cell != NO_CELL && towns_[i].side == side) {
            ++count;
        }
    }
    return count;
}

void Realm::check_outcome()
{
    if (towns_[PLAYER].side == RIVAL) {
        outcome_ = -1;
    } else if (towns_[RIVAL].side == PLAYER ||
               (towns_of(PLAYER) >= 3 && factions_[PLAYER].tech == ALL_TECH)) {
        outcome_ = 1;
    } else if (year_ > WATERSHED_S0_TURNS) {
        outcome_ = -1;
    }
}

MoveResult Realm::move_unit(int index, int direction)
{
    Unit &unit = units_[index];
    int cell = adjacent(unit.cell, direction);
    int cost = 0;
    int defender, town;
    if (cell == NO_CELL || (cost = travel_cost(cell)) == WATERSHED_IMPASSABLE) {
        return CANNOT_ENTER;
    }
    if (unit.moves < cost) {
        return NEED_MOVES;
    }
    defender = unit_at(cell);
    town = town_at(cell);
    if (defender >= 0 && units_[defender].side == unit.side) {
        return UNIT_BLOCKED;
    }
    if (unit.type == SCOUT && (defender >= 0 || (town >= 0 && towns_[town].side != unit.side))) {
        return UNIT_BLOCKED;
    }
    unit.moves = (unsigned char)(unit.moves - cost);
    if (defender >= 0) {
        Unit &enemy = units_[defender];
        int attack = watershed_unit_types[unit.type * 4 + 2] + unit.strength / 3;
        int defence = watershed_unit_types[enemy.type * 4 + 3] + enemy.strength / 3 +
                      watershed_defence[watershed_terrain[cell]] / 25;
        if (factions_[unit.side].tech & METAL) {
            attack += 2;
        }
        if (factions_[enemy.side].tech & METAL) {
            defence += 1;
        }
        if (attack <= defence) {
            enemy.strength = (unsigned char)(enemy.strength > 2 ? enemy.strength - 2 : 1);
            unit.cell = NO_CELL;
            check_outcome();
            return DEFEATED;
        }
        enemy.cell = NO_CELL;
        unit.strength = (unsigned char)(unit.strength > 2 ? unit.strength - 2 : 1);
        unit.moves = 0;
    }
    unit.cell = (unsigned char)cell;
    if (town >= 0) {
        towns_[town].side = unit.side;
    }
    check_outcome();
    return MOVED;
}

bool Realm::found_town(int index)
{
    int i;
    Unit &unit = units_[index];
    Faction &faction = factions_[unit.side];
    if (unit.type != SCOUT || !unit.moves || faction.treasury < 4 ||
        watershed_terrain[unit.cell] == TERRAIN_RIDGE ||
        watershed_terrain[unit.cell] == TERRAIN_WATER) {
        return false;
    }
    for (i = 0; i < TOWN_LIMIT; ++i) {
        if (towns_[i].cell != NO_CELL && distance(towns_[i].cell, unit.cell) < 2) {
            return false;
        }
    }
    for (i = 0; i < TOWN_LIMIT && towns_[i].cell != NO_CELL; ++i) {
    }
    if (i == TOWN_LIMIT) {
        return false;
    }
    towns_[i].cell = unit.cell;
    towns_[i].side = unit.side;
    towns_[i].population = 1;
    towns_[i].food = 0;
    faction.treasury -= 4;
    unit.cell = NO_CELL;
    check_outcome();
    return true;
}

int Realm::recruit(int side, int type)
{
    int i, cell = capitals_[side];
    unsigned price = type == GUARD ? 7 : 4;
    if (towns_[side].side != side || unit_at(cell) >= 0 || factions_[side].treasury < price) {
        return -1;
    }
    for (i = 0; i < UNIT_LIMIT && units_[i].cell != NO_CELL; ++i) {
    }
    if (i == UNIT_LIMIT) {
        return -1;
    }
    factions_[side].treasury -= price;
    units_[i].cell = (unsigned char)cell;
    units_[i].side = (unsigned char)side;
    units_[i].type = (unsigned char)type;
    units_[i].strength = (unsigned char)(type == GUARD ? 10 : 8);
    units_[i].moves = 0;
    return i;
}

void Realm::change_study()
{
    if (!factions_[PLAYER].tech) {
        factions_[PLAYER].study = (unsigned char)(factions_[PLAYER].study ^ ALL_TECH);
    }
}

void Realm::income(int side)
{
    int i;
    Faction &faction = factions_[side];
    for (i = 0; i < TOWN_LIMIT; ++i) {
        Town &town = towns_[i];
        if (town.cell == NO_CELL || town.side != side) {
            continue;
        }
        town.food =
            (unsigned char)(town.food + 1 + (watershed_terrain[town.cell] == TERRAIN_MEADOW) +
                            ((faction.tech & CROPS) != 0));
        if (town.food >= 6) {
            town.food = (unsigned char)(town.food - 6);
            if (town.population < 5) {
                ++town.population;
            }
        }
        faction.treasury += town.population;
        if (faction.tech != ALL_TECH) {
            faction.science = (unsigned char)(faction.science + town.population);
        }
    }
    if (faction.tech != ALL_TECH && faction.science >= 9) {
        faction.science = (unsigned char)(faction.science - 9);
        faction.tech |= faction.study;
        faction.study = (unsigned char)((faction.tech & CROPS) ? METAL : CROPS);
    }
}

void Realm::refresh_units(int side)
{
    int i;
    for (i = 0; i < UNIT_LIMIT; ++i) {
        if (units_[i].cell != NO_CELL && units_[i].side == side) {
            units_[i].moves = movement(units_[i].type);
        }
    }
}

/* One flood fill per rival turn gives every guard a route to the capital. Occupancy is checked when
 * taking a step so that a friendly guard can move away. */
void Realm::plan_approach(unsigned char *steps) const
{
    unsigned char queue[CELLS];
    int cell, next, head = 0, tail = 0, direction;
    memset(steps, NO_CELL, CELLS);
    cell = capitals_[PLAYER];
    steps[cell] = 0;
    queue[tail++] = (unsigned char)cell;
    while (head < tail) {
        cell = queue[head++];
        for (direction = 0; direction < 4; ++direction) {
            next = adjacent(cell, direction);
            if (next == NO_CELL || steps[next] != NO_CELL ||
                travel_cost(next) == WATERSHED_IMPASSABLE) {
                continue;
            }
            steps[next] = (unsigned char)(steps[cell] + 1);
            queue[tail++] = (unsigned char)next;
        }
    }
}

/** The direction of the best step towards the capital, or -1. */
int Realm::next_step(int index, const unsigned char *steps) const
{
    int cell = units_[index].cell;
    int next, direction, result = -1;
    int best = steps[cell];
    for (direction = 0; direction < 4; ++direction) {
        int occupant;
        next = adjacent(cell, direction);
        if (next == NO_CELL || steps[next] >= best || travel_cost(next) > units_[index].moves) {
            continue;
        }
        occupant = unit_at(next);
        if (occupant >= 0 && units_[occupant].side == RIVAL) {
            continue;
        }
        best = steps[next];
        result = direction;
    }
    return result;
}

void Realm::rival_turn()
{
    int i;
    unsigned char steps[CELLS];
    plan_approach(steps);
    refresh_units(RIVAL);
    for (i = 0; i < UNIT_LIMIT && !outcome_; ++i) {
        Unit &unit = units_[i];
        if (unit.side != RIVAL || unit.cell == NO_CELL) {
            continue;
        }
        if (unit.type == SCOUT) {
            if (towns_of(RIVAL) < 3 && !found_town(i)) {
                move_unit(i, (int)(year_ % 4));
                if (unit.cell != NO_CELL) {
                    found_town(i);
                }
            }
        } else {
            while (unit.moves && unit.cell != NO_CELL && !outcome_) {
                int direction = next_step(i, steps);
                if (direction < 0 || move_unit(i, direction) != MOVED) {
                    break;
                }
            }
        }
    }
    if (!outcome_ && year_ % 3 == 0) {
        recruit(RIVAL, GUARD);
    }
}

void Realm::end_turn()
{
    income(PLAYER);
    income(RIVAL);
    check_outcome();
    if (!outcome_) {
        rival_turn();
    }
    if (!outcome_) {
        ++year_;
        refresh_units(PLAYER);
        check_outcome();
    }
    refresh_sight();
}

} // namespace watershed

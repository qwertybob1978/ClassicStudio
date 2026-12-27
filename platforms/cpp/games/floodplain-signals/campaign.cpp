/* The rules of Floodplain Signals. */
#include "campaign.hpp"

#include <stdlib.h>

#include "atlas.hpp"
#include "expedition_data.h"

namespace atlas = expedition::atlas;
using expedition::greater;

namespace floodplain
{

namespace
{

int distance(int x, int y, const Unit &unit)
{
    return abs(x - unit.x) + abs(y - unit.y);
}

} // namespace

const char *class_name(int kind)
{
    return classes[kind].name;
}

int class_move(int kind)
{
    return classes[kind].move;
}

int class_range(int kind)
{
    return classes[kind].range;
}

const char *scenario_name(int scenario)
{
    return scenarios[scenario].name;
}

bool scenario_flag(int scenario)
{
    return scenarios[scenario].flag != 0;
}

void Campaign::start()
{
    begin();
    scenario_ = 0;
    load_scenario();
}

void Campaign::load_scenario()
{
    int i;
    count_ = 0;
    selected_ = -1;
    turn_ = 1;
    for (i = 0; i < DEPLOYMENTS_COUNT && count_ < UNIT_LIMIT; ++i) {
        const deployments_row &row = deployments[i];
        if (row.scenario != scenario_ || row.kind >= CLASSES_COUNT ||
            atlas::terrain(scenario_, row.x, row.y) == atlas::WALL || occupied(row.x, row.y) >= 0) {
            continue;
        }
        Unit &unit = units_[count_];
        unit.x = row.x;
        unit.y = row.y;
        unit.kind = row.kind;
        unit.side = row.side;
        unit.hp = classes[row.kind].hp;
        unit.spent = 0;
        ++count_;
    }
    cursor_x_ = units_[0].x;
    cursor_y_ = units_[0].y;
    notice_ = "E select/move/attack  N end";
}

int Campaign::occupied(int x, int y) const
{
    int i;
    for (i = 0; i < count_; ++i) {
        if (units_[i].hp && units_[i].x == x && units_[i].y == y) {
            return i;
        }
    }
    return -1;
}

/* The cells a unit can reach this turn: distance_ is 255 elsewhere. */
void Campaign::reachable(const Unit &unit)
{
    int i, tail, head, at, nx, ny, d;
    for (i = 0; i < GRID_CELLS; ++i) {
        distance_[i] = 255;
    }
    at = unit.y * GRID_WIDTH + unit.x;
    distance_[at] = 0;
    queue_[0] = (unsigned char)at;
    tail = 1;
    for (head = 0; head < tail; ++head) {
        at = queue_[head];
        if (distance_[at] == classes[unit.kind].move) {
            continue;
        }
        for (d = 0; d < 4; ++d) {
            nx = at % GRID_WIDTH + atlas::STEP_X[d];
            ny = at / GRID_WIDTH + atlas::STEP_Y[d];
            if (atlas::terrain(scenario_, nx, ny) == atlas::WALL || occupied(nx, ny) >= 0) {
                continue;
            }
            i = ny * GRID_WIDTH + nx;
            if (distance_[i] != 255) {
                continue;
            }
            distance_[i] = (unsigned char)(distance_[at] + 1);
            queue_[tail++] = (unsigned char)i;
        }
    }
}

/* Steps from every tile to the nearest ally, around the walls: what an enemy that cannot strike yet
 * walks down. Straight line distance would leave it pressed against a wall for ever. */
void Campaign::routes()
{
    int i, head, tail = 0, at, nx, ny, d;
    for (i = 0; i < GRID_CELLS; ++i) {
        route_[i] = 255;
    }
    for (i = 0; i < count_; ++i) {
        if (units_[i].side || !units_[i].hp) {
            continue;
        }
        at = units_[i].y * GRID_WIDTH + units_[i].x;
        route_[at] = 0;
        queue_[tail++] = (unsigned char)at;
    }
    for (head = 0; head < tail; ++head) {
        at = queue_[head];
        for (d = 0; d < 4; ++d) {
            nx = at % GRID_WIDTH + atlas::STEP_X[d];
            ny = at / GRID_WIDTH + atlas::STEP_Y[d];
            if (atlas::terrain(scenario_, nx, ny) == atlas::WALL) {
                continue;
            }
            i = ny * GRID_WIDTH + nx;
            if (route_[i] != 255) {
                continue;
            }
            route_[i] = (unsigned char)(route_[at] + 1);
            queue_[tail++] = (unsigned char)i;
        }
    }
}

int Campaign::cover(int x, int y) const
{
    return terrain_rules[atlas::terrain(scenario_, x, y)].cover;
}

int Campaign::damage(const Unit &attacker, const Unit &target) const
{
    return greater(1, classes[attacker.kind].power - cover(target.x, target.y));
}

void Campaign::strike(Unit &attacker, Unit &target)
{
    target.hp = (unsigned char)greater(0, target.hp - damage(attacker, target));
    attacker.spent = 2;
    play(expedition::CUE_HIT);
}

/* An enemy takes the best cell it can reach: cover, the way to an ally, and a blow when in range. */
void Campaign::enemy_order(Unit &unit)
{
    int i, x, y, value, best, best_x, best_y, target, best_target, walk;
    routes();
    reachable(unit);
    best = -30000;
    best_x = unit.x;
    best_y = unit.y;
    best_target = -1;
    for (y = 0; y < atlas::height(scenario_); ++y) {
        for (x = 0; x < atlas::width(scenario_); ++x) {
            if (distance_[y * GRID_WIDTH + x] == 255) {
                continue;
            }
            walk = route_[y * GRID_WIDTH + x];
            for (i = 0; i < count_; ++i) {
                if (units_[i].side || !units_[i].hp) {
                    continue;
                }
                target = distance(x, y, units_[i]) <= classes[unit.kind].range ? i : -1;
                value = cover(x, y) - walk * 3;
                if (target >= 0) {
                    value += 30 + damage(unit, units_[i]) * 2;
                    if (damage(unit, units_[i]) >= units_[i].hp) {
                        value += 20;
                    }
                }
                if (value > best) {
                    best = value;
                    best_x = x;
                    best_y = y;
                    best_target = target;
                }
            }
        }
    }
    unit.x = (unsigned char)best_x;
    unit.y = (unsigned char)best_y;
    if (best_target >= 0) {
        strike(unit, units_[best_target]);
    }
}

void Campaign::check_objective()
{
    int i, allies = 0, foes = 0;
    bool flag = false;
    for (i = 0; i < count_; ++i) {
        if (!units_[i].hp) {
            continue;
        }
        if (units_[i].side) {
            ++foes;
        } else {
            ++allies;
            if (atlas::terrain(scenario_, units_[i].x, units_[i].y) == 4) {
                flag = true;
            }
        }
    }
    if (!allies || turn_ > scenarios[scenario_].limit) {
        end(expedition::LOSE);
    } else if (scenarios[scenario_].flag ? flag : !foes) {
        if (scenario_ + 1 == SCENARIOS_COUNT) {
            end(expedition::WIN);
        } else {
            ++scenario_;
            load_scenario();
            play(expedition::CUE_PICKUP);
        }
    }
}

void Campaign::move_cursor(unsigned input)
{
    int d = CMS_DIRECTION(input);
    if (d < 0) {
        return;
    }
    int x = cursor_x_ + atlas::STEP_X[d];
    int y = cursor_y_ + atlas::STEP_Y[d];
    if (x >= 0 && x < atlas::width(scenario_) && y >= 0 && y < atlas::height(scenario_)) {
        cursor_x_ = x;
        cursor_y_ = y;
    }
}

void Campaign::end_turn()
{
    int i;
    for (i = 0; i < count_; ++i) {
        if (units_[i].hp && units_[i].side) {
            enemy_order(units_[i]);
        }
    }
    for (i = 0; i < count_; ++i) {
        units_[i].spent = 0;
    }
    selected_ = -1;
    ++turn_;
    notice_ = "New turn. Select an ally.";
    if (turn_ == scenarios[scenario_].limit) {
        play(expedition::CUE_ALARM);
    }
}

/* The act key at the cursor: select an ally, or give the selected one a target or a tile. */
void Campaign::order()
{
    int at = occupied(cursor_x_, cursor_y_);
    if (at >= 0 && !units_[at].side && units_[at].spent < 2) {
        selected_ = at;
        notice_ = "Choose a tile or a target.";
        play(expedition::CUE_UI);
        return;
    }
    if (selected_ < 0) {
        return;
    }
    Unit &unit = units_[selected_];
    if (at >= 0 && units_[at].side &&
        distance(cursor_x_, cursor_y_, unit) <= classes[unit.kind].range) {
        strike(unit, units_[at]);
        selected_ = -1;
        notice_ = "Order complete.";
    } else if (at < 0 && !unit.spent) {
        reachable(unit);
        if (distance_[cursor_y_ * GRID_WIDTH + cursor_x_] != 255) {
            unit.x = (unsigned char)cursor_x_;
            unit.y = (unsigned char)cursor_y_;
            notice_ = "Moved. Attack or end turn.";
            unit.spent = 1;
        } else {
            notice_ = "Tile out of move range.";
        }
    }
}

bool Campaign::step(unsigned input, unsigned)
{
    if (!input) {
        return false;
    }
    move_cursor(input);
    if (CMS_HAS(input, end)) {
        end_turn();
    } else if (CMS_HAS(input, act)) {
        order();
    }
    check_objective();
    return true;
}

} // namespace floodplain

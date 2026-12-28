/* Mars Conquest: units, buildings, the economy, fighting and the clock. */
#include "world.hpp"

#include <stdlib.h>
#include <string.h>

#include "mars_maps.h"

namespace mars
{

unsigned char World::distance(unsigned int a, unsigned int b) const
{
    return static_cast<unsigned char>(abs(static_cast<int>(cell_x(a)) - cell_x(b)) +
                                      abs(static_cast<int>(cell_y(a)) - cell_y(b)));
}

bool World::beacon_at(unsigned int id) const
{
    return objective_ == MARS_GOAL_REACH && id == cell(map_->beacon_x, map_->beacon_y);
}

/* Steps from a cell to the nearest cell of a unit or building. */
unsigned char World::gap(unsigned int from, unsigned char index) const
{
    const Actor &o = actors_[index];
    const MarsStat &st = mars_stats[o.type];
    unsigned char x = cell_x(from), y = cell_y(from), dx = 0, dy = 0;
    if (x < o.x) {
        dx = static_cast<unsigned char>(o.x - x);
    } else if (x >= o.x + st.w) {
        dx = static_cast<unsigned char>(x - o.x - st.w + 1);
    }
    if (y < o.y) {
        dy = static_cast<unsigned char>(o.y - y);
    } else if (y >= o.y + st.h) {
        dy = static_cast<unsigned char>(y - o.y - st.h + 1);
    }
    return static_cast<unsigned char>(dx + dy);
}

void World::reveal(const Actor &a)
{
    int x, y, left = a.x, top = a.y;
    int radius = a.type == MARS_CURSOR || a.type == MARS_SPECULA ? 6 : 4;
    for (y = top - radius; y <= top + radius; ++y) {
        if (y < 0 || y >= size_) {
            continue;
        }
        for (x = left - radius; x <= left + radius; ++x) {
            if (x >= 0 && x < size_ && abs(left - x) + abs(top - y) <= radius) {
                set_bit(fog_[a.team],
                        cell(static_cast<unsigned char>(x), static_cast<unsigned char>(y)));
            }
        }
    }
}

bool World::fits(unsigned char type, unsigned char x, unsigned char y, bool build) const
{
    unsigned char dx, dy;
    unsigned int at;
    const MarsStat &st = mars_stats[type];
    if (x + st.w > size_ || y + st.h > size_) {
        return false;
    }
    for (dy = 0; dy < st.h; ++dy) {
        for (dx = 0; dx < st.w; ++dx) {
            at = cell(static_cast<unsigned char>(x + dx), static_cast<unsigned char>(y + dy));
            if (occ_[at] || !ground(at) ||
                (build && (tile(at) < 3 || tile(at) == 4 || tile(at) == 7))) {
                return false;
            }
        }
    }
    return true;
}

void World::occupy(unsigned char index, unsigned char marker)
{
    const Actor &a = actors_[index];
    const MarsStat &st = mars_stats[a.type];
    unsigned char dx, dy;
    for (dy = 0; dy < st.h; ++dy) {
        for (dx = 0; dx < st.w; ++dx) {
            occ_[cell(static_cast<unsigned char>(a.x + dx), static_cast<unsigned char>(a.y + dy))] =
                marker;
        }
    }
}

void World::occupy_all()
{
    unsigned char i;
    memset(occ_, 0, CELLS);
    for (i = 0; i < MARS_CAP; ++i) {
        if (actors_[i].hp) {
            occupy(i, static_cast<unsigned char>(
                          i + 1 + (mars_stats[actors_[i].type].structure ? 128 : 0)));
        }
    }
}

/* Sets where a unit walks. A small change (a target that moved a step) keeps the route it has. */
void World::go(Actor &a, unsigned int to)
{
    if (a.dest == to) {
        return;
    }
    if (a.dest == NO_CELL || to == NO_CELL || distance(a.dest, to) > 2) {
        a.flags = 0;
        a.length = 0;
    }
    a.dest = static_cast<unsigned short>(to);
}

unsigned char World::spawn(unsigned char type, unsigned char side, unsigned char x, unsigned char y)
{
    unsigned char i;
    const MarsStat &st = mars_stats[type];
    if (!fits(type, x, y, false)) {
        return NONE;
    }
    for (i = 0; i < MARS_CAP; ++i) {
        if (!actors_[i].hp) {
            break;
        }
    }
    if (i == MARS_CAP) {
        return NONE;
    }
    Actor &a = actors_[i];
    memset(&a, 0, sizeof(a));
    a.type = type;
    a.team = side;
    a.x = x;
    a.y = y;
    a.hp = st.hp;
    a.target = NONE;
    a.dest = a.goal = static_cast<unsigned short>(NO_CELL);
    a.order =
        static_cast<unsigned char>(type == MARS_FOSSOR || type == MARS_DRILL_RIG ? WORK : IDLE);
    ++sides_[side].owned[type];
    sides_[side].power = static_cast<short>(sides_[side].power + st.power);
    if (type == MARS_CASTRUM) {
        heads_[side] = i;
    }
    occupy(i, static_cast<unsigned char>(i + 1 + (st.structure ? 128 : 0)));
    reveal(a);
    return i;
}

void World::destroy(unsigned char i)
{
    Actor &a = actors_[i];
    unsigned char g;
    unsigned char mask = static_cast<unsigned char>(~(1U << (i & 7)));
    occupy(i, 0);
    a.hp = 0;
    --sides_[a.team].owned[a.type];
    sides_[a.team].power = static_cast<short>(sides_[a.team].power - mars_stats[a.type].power);
    selection_[i >> 3] = static_cast<unsigned char>(selection_[i >> 3] & mask);
    for (g = 0; g < 4; ++g) {
        groups_[g][i >> 3] = static_cast<unsigned char>(groups_[g][i >> 3] & mask);
    }
    event_ = EVENT_EXPLOSION;
}

bool World::have(const Side &side, unsigned char id)
{
    return id == NONE || side.owned[id] != 0;
}

bool World::available(unsigned char team, unsigned char type) const
{
    const Side &s = sides_[team];
    if (type >= TECH_COUNT || type == MARS_CASTRUM || !(tech_avail[type] & (1U << mission_))) {
        return false;
    }
    if (!team && (type == MARS_DRILL_RIG || type == MARS_RAIDER)) {
        return false;
    }
    return have(s, tech_requires[type][0]) && have(s, tech_requires[type][1]) &&
           (tech_any[type][0] == NONE || s.owned[tech_any[type][0]] ||
            (tech_any[type][1] != NONE && s.owned[tech_any[type][1]])) &&
           have(s, tech_producer[type]);
}

bool World::adjacent(unsigned char team, unsigned char type, unsigned char x, unsigned char y) const
{
    unsigned char i;
    const MarsStat &st = mars_stats[type];
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = actors_[i];
        const MarsStat &existing = mars_stats[a.type];
        if (!a.hp || a.team != team || !existing.structure) {
            continue;
        }
        if (static_cast<int>(a.x) + existing.w >= x && static_cast<int>(x) + st.w >= a.x &&
            static_cast<int>(a.y) + existing.h >= y && static_cast<int>(y) + st.h >= a.y) {
            return true;
        }
    }
    return false;
}

bool World::produce(unsigned char team, unsigned char type, unsigned char x, unsigned char y)
{
    Side &side = sides_[team];
    if (side.queue.type != NONE || !available(team, type)) {
        return false;
    }
    const MarsStat &s = mars_stats[type];
    if (side.credits < s.cost) {
        return false;
    }
    if (s.structure && (!fits(type, x, y, true) || !adjacent(team, type, x, y))) {
        return false;
    }
    side.credits = static_cast<unsigned short>(side.credits - s.cost);
    side.queue.type = type;
    side.queue.left = s.time;
    side.queue.x = x;
    side.queue.y = y;
    if (team == me()) {
        event_ = EVENT_PLACED;
    }
    return true;
}

unsigned char World::near_spawn(unsigned char team, unsigned char type, unsigned char producer)
{
    unsigned char i, id;
    int dx, dy, ax, ay;
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = actors_[i];
        if (!a.hp || a.team != team || a.type != producer) {
            continue;
        }
        for (dy = -1; dy <= 3; ++dy) {
            for (dx = -1; dx <= 3; ++dx) {
                ax = a.x + dx;
                ay = a.y + dy;
                if (ax < 0 || ay < 0 || ax >= size_ || ay >= size_) {
                    continue;
                }
                id = spawn(type, team, static_cast<unsigned char>(ax),
                           static_cast<unsigned char>(ay));
                if (id != NONE) {
                    return id;
                }
            }
        }
    }
    return NONE;
}

void World::build_tick(unsigned char team)
{
    Side &side = sides_[team];
    Production &q = side.queue;
    unsigned char id, type, is_structure;
    type = q.type;
    if (type == NONE) {
        return;
    }
    if (q.left && (side.power >= 0 || !(ticks_ & 1))) {
        --q.left;
    }
    if (q.left) {
        return;
    }
    is_structure = mars_stats[type].structure;
    id = is_structure ? spawn(type, team, q.x, q.y) : near_spawn(team, type, tech_producer[type]);
    if (id == NONE && is_structure) {
        side.credits = static_cast<unsigned short>(side.credits + mars_stats[type].cost);
        q.type = NONE;
    } else if (id != NONE) {
        q.type = NONE;
        /* A finished Fornax sends out its first Fossor for free, so the harvest can start. */
        if (type == MARS_FORNAX) {
            near_spawn(team, MARS_FOSSOR, MARS_FORNAX);
        }
        if (team == me()) {
            event_ = static_cast<unsigned char>(is_structure ? EVENT_COMPLETE : EVENT_READY);
        }
    }
}

unsigned char World::closest(const Actor &a, unsigned char type, unsigned char team) const
{
    unsigned char i, best = NONE, nearest = 255, d;
    unsigned int here = cell(a.x, a.y);
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &other = actors_[i];
        if (!other.hp || other.team != team || (type != NONE && other.type != type)) {
            continue;
        }
        d = gap(here, i);
        if (d < nearest) {
            best = i;
            nearest = d;
        }
    }
    return best;
}

unsigned char World::find_ore(const Actor &a) const
{
    unsigned char i, best = NONE, nearest = 255, d;
    for (i = 0; i < map_->ores; ++i) {
        unsigned int at = cell(map_->ore[i].x, map_->ore[i].y);
        if (!ore_[i] || !bit(fog_[a.team], at)) {
            continue;
        }
        d = distance(cell(a.x, a.y), at);
        if (d < nearest) {
            best = i;
            nearest = d;
        }
    }
    return best;
}

/* A harvester drives to a deposit, loads, and takes the ore to the nearest Fornax. */
void World::harvest(Actor &a)
{
    unsigned char i, deposit;
    unsigned short amount;
    unsigned int at;
    if (a.load) {
        i = closest(a, MARS_FORNAX, a.team);
        if (i == NONE) {
            return;
        }
        if (gap(cell(a.x, a.y), i) > 2) {
            go(a, cell(actors_[i].x, actors_[i].y));
            a.wait = 0;
            return;
        }
        a.dest = static_cast<unsigned short>(NO_CELL);
        a.flags = a.length = 0;
        if (++a.wait < econ_->unload) {
            return;
        }
        amount = static_cast<unsigned short>(sides_[a.team].credits + a.load);
        sides_[a.team].credits = static_cast<unsigned short>(amount > 30000U ? 30000U : amount);
        amount = static_cast<unsigned short>(sides_[a.team].mined + a.load);
        sides_[a.team].mined = static_cast<unsigned short>(amount > 30000U ? 30000U : amount);
        a.load = a.wait = 0;
        if (a.team == me()) {
            event_ = EVENT_HARVEST;
        }
        return;
    }

    deposit = a.target;
    if (deposit >= map_->ores || !ore_[deposit]) {
        deposit = find_ore(a);
    }
    if (deposit == NONE) {
        a.dest = static_cast<unsigned short>(NO_CELL);
        return;
    }
    a.target = deposit;
    at = cell(map_->ore[deposit].x, map_->ore[deposit].y);
    if (distance(at, cell(a.x, a.y)) > 2) {
        go(a, at);
        a.wait = 0;
        return;
    }
    a.dest = static_cast<unsigned short>(NO_CELL);
    a.flags = a.length = 0;
    if (++a.wait < econ_->harvest) {
        return;
    }
    amount = static_cast<unsigned short>(ore_[deposit] < econ_->load ? ore_[deposit] : econ_->load);
    ore_[deposit] = static_cast<unsigned short>(ore_[deposit] - amount);
    a.load = static_cast<unsigned char>(amount);
    a.wait = 0;
}

void World::fire(Actor &a)
{
    const MarsStat &stat = mars_stats[a.type];
    unsigned short damage;
    if (a.target == NONE || a.reload || !stat.damage || !actors_[a.target].hp) {
        return;
    }
    Actor &target = actors_[a.target];
    if (gap(cell(a.x, a.y), a.target) > stat.range) {
        return;
    }
    if (target.team == a.team) {
        return;
    }
    if (target.team) {
        threat_ = static_cast<unsigned short>(cell(a.x, a.y));
    }
    damage = stat.damage;
    if (sides_[a.team].upgrade) {
        damage = static_cast<unsigned short>(damage + damage / 4);
    }
    if (target.hp <= damage) {
        destroy(a.target);
    } else {
        target.hp = static_cast<unsigned short>(target.hp - damage);
        if (target.team == me() && target.type == MARS_CASTRUM && !(ticks_ & 7)) {
            event_ = EVENT_ALARM;
        } else if (event_ == EVENT_NONE) {
            event_ = EVENT_SHOT;
        }
    }
    a.reload = static_cast<unsigned char>(sides_[a.team].power < 0 ? 20 : 10);
}

void World::select(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1,
                   bool fleet)
{
    unsigned char i;
    memset(selection_, 0, sizeof(selection_));
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = actors_[i];
        bool inside;
        if (!a.hp || a.team != me()) {
            continue;
        }
        inside = fleet ? mars_stats[a.type].speed && mars_stats[a.type].damage
                       : a.x + mars_stats[a.type].w > x0 && a.x <= x1 &&
                             a.y + mars_stats[a.type].h > y0 && a.y <= y1;
        if (inside) {
            set_bit(selection_, i);
        }
    }
}

void World::group(unsigned char number, bool store)
{
    if (store) {
        memcpy(groups_[number], selection_, sizeof(selection_));
    } else {
        memcpy(selection_, groups_[number], sizeof(selection_));
    }
}

void World::research(unsigned char team)
{
    Side &side = sides_[team];
    if (side.owned[MARS_COLLEGIUM] && !side.upgrade && side.credits >= econ_->upgrade) {
        side.credits = static_cast<unsigned short>(side.credits - econ_->upgrade);
        side.upgrade = 1;
    }
}

/* Picks targets for one armed unit; an attack order also chases what comes near. */
void World::decide(unsigned char i)
{
    Actor &a = actors_[i];
    const MarsStat &st = mars_stats[a.type];
    unsigned char target, range_gap;
    unsigned int here;
    if (!a.hp || a.order == WORK || !st.damage) {
        return;
    }
    here = cell(a.x, a.y);
    if (a.target != NONE && actors_[a.target].hp && actors_[a.target].team != a.team &&
        gap(here, a.target) <= st.range) {
        return;
    }
    target = closest(a, NONE, static_cast<unsigned char>(1 - a.team));
    range_gap = static_cast<unsigned char>(target == NONE ? 255 : gap(here, target));
    if (range_gap <= st.range) {
        a.target = target;
    } else if (a.order == ATTACK && st.speed) {
        /* A player's order on a particular enemy follows it; otherwise chase what comes into
         * sight. */
        if (a.target != NONE && actors_[a.target].hp && actors_[a.target].team != a.team &&
            (!a.team || versus_) &&
            distance(a.goal, cell(actors_[a.target].x, actors_[a.target].y)) <= 8) {
            a.goal = static_cast<unsigned short>(cell(actors_[a.target].x, actors_[a.target].y));
            go(a, a.goal);
        } else if (range_gap <= st.range + 3 &&
                   ((a.team && !versus_) ||
                    bit(fog_[a.team], cell(actors_[target].x, actors_[target].y)))) {
            a.target = target;
            go(a, cell(actors_[target].x, actors_[target].y));
        } else {
            a.target = NONE;
            if (a.goal != NO_CELL && distance(here, a.goal) > 2) {
                go(a, a.goal);
            }
        }
    }
}

bool World::enemy_buildings() const
{
    unsigned char i;
    for (i = 0; i < TECH_COUNT; ++i) {
        if (mars_stats[i].structure && sides_[1].owned[i]) {
            return true;
        }
    }
    return false;
}

/* Has a player unit reached the beacon? */
bool World::on_beacon() const
{
    unsigned char i;
    if (map_->beacon_x == NONE) {
        return false;
    }
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = actors_[i];
        if (a.hp && !a.team && mars_stats[a.type].speed &&
            distance(cell(a.x, a.y), cell(map_->beacon_x, map_->beacon_y)) <= 2) {
            return true;
        }
    }
    return false;
}

bool World::won() const
{
    switch (objective_) {
        case MARS_GOAL_OUTPOST:
            return sides_[0].mined >= goal_value_ && !sides_[1].owned[MARS_CASTRUM];
        case MARS_GOAL_SURVIVE:
            return ticks_ >= goal_value_ * 10U;
        case MARS_GOAL_HARVEST:
            return sides_[0].mined >= goal_value_;
        case MARS_GOAL_REACH:
            return on_beacon();
        case MARS_GOAL_HEADQUARTERS:
            return !sides_[1].owned[MARS_CASTRUM];
        default:
            return !enemy_buildings();
    }
}

void World::tick()
{
    unsigned char i, n;
    ++ticks_;
    event_ = EVENT_NONE;
    rng_ = static_cast<unsigned short>(rng_ * 25173UL + 13849UL);
    search_tick();
    build_tick(0);
    build_tick(1);
    if (!versus_) {
        ai_tick();
    }

    for (n = 0; n < MARS_SLICE; ++n) {
        if (decision_ >= MARS_CAP) {
            decision_ = 0;
        }
        decide(decision_++);
    }
    for (i = 0; i < MARS_CAP; ++i) {
        Actor &a = actors_[i];
        if (!a.hp) {
            continue;
        }
        if (a.reload) {
            --a.reload;
        }
        if (a.order == WORK) {
            harvest(a);
        } else {
            fire(a);
        }
        if (a.hp) {
            move(i);
        }
    }

    if (econ_->repair && (ticks_ % 10 == 0)) {
        for (i = 0; i < 2; ++i) {
            if (sides_[i].owned[MARS_COLLEGIUM] && sides_[i].power >= 0) {
                Actor &a = actors_[heads_[i]];
                if (a.hp && a.hp < mars_stats[a.type].hp) {
                    a.hp = static_cast<unsigned short>(a.hp + econ_->repair);
                    if (a.hp > mars_stats[a.type].hp) {
                        a.hp = mars_stats[a.type].hp;
                    }
                }
            }
        }
    }
    if (versus_) {
        /* One headquarters against the other; each machine tells it from its own side. */
        if (!actors_[heads_[me_]].hp) {
            end_ = static_cast<signed char>(1 + 2 * mission_);
        } else if (!actors_[heads_[1 - me_]].hp) {
            end_ = static_cast<signed char>(2 * mission_);
        }
    } else if (!actors_[heads_[0]].hp) {
        end_ = static_cast<signed char>(1 + 2 * mission_);
    } else if (won()) {
        end_ = static_cast<signed char>(2 * mission_);
    }
}

void World::save_selection(unsigned char *selection, unsigned char (*groups)[GROUP_BYTES]) const
{
    memcpy(selection, selection_, sizeof(selection_));
    memcpy(groups, groups_, sizeof(groups_));
}

void World::load_selection(const unsigned char *selection,
                           const unsigned char (*groups)[GROUP_BYTES])
{
    memcpy(selection_, selection, sizeof(selection_));
    memcpy(groups_, groups, sizeof(groups_));
}

void World::prune_selection(unsigned char side)
{
    unsigned char i, g;
    for (i = 0; i < MARS_CAP; ++i) {
        if (!actors_[i].hp || actors_[i].team != side) {
            selection_[i >> 3] &= static_cast<unsigned char>(~(1U << (i & 7)));
            for (g = 0; g < 4; ++g) {
                groups_[g][i >> 3] &= static_cast<unsigned char>(~(1U << (i & 7)));
            }
        }
    }
}

/* Forgets searches and routes, for a new battle and after loading one. */
void World::forget_routes()
{
    unsigned char i;
    for (i = 0; i < MARS_CAP; ++i) {
        actors_[i].flags = actors_[i].length = actors_[i].blocked = 0;
    }
    memset(flow_seen_, 0, sizeof(flow_seen_));
    head_ = count_ = 0;
    flow_goal_ = 0;
    overflow_ = 0;
    searching_ = 0;
    seeker_ = 0;
}

void World::reset(unsigned char mission)
{
    unsigned char i;
    mission_ = mission;
    map_ = &mars_maps[mission];
    econ_ = &mars_economy[mission];
    enemy_ = &mars_ai[mission];
    objective_ = econ_->objective;
    goal_value_ = econ_->goal;
    size_ = map_->size;
    shift_ = static_cast<unsigned char>(size_ == 16 ? 4 : size_ == 32 ? 5 : size_ == 64 ? 6 : 0);
    load_terrain(map_->terrain);
    memset(actors_, 0, sizeof(actors_));
    memset(sides_, 0, sizeof(sides_));
    memset(occ_, 0, CELLS);
    memset(fog_, 0, sizeof(fog_));
    memset(groups_, 0, sizeof(groups_));
    memset(selection_, 0, sizeof(selection_));
    forget_routes();
    for (i = 0; i < map_->ores; ++i) {
        ore_[i] = map_->ore[i].amount;
    }
    sides_[0].credits = econ_->start;
    sides_[1].credits = enemy_->start;
    sides_[0].queue.type = sides_[1].queue.type = NONE;
    heads_[0] = heads_[1] = 0;
    for (i = 0; i < map_->spawns; ++i) {
        const MarsSpawn &s = map_->spawn[i];
        spawn(s.type, s.team, s.x, s.y);
    }
    enemy_goal_ = static_cast<unsigned short>(cell(actors_[heads_[0]].x, actors_[heads_[0]].y));
    threat_ = static_cast<unsigned short>(NO_CELL);
    ticks_ = 0;
    due_ = enemy_->first;
    rng_ = 12345;
    wave_ = call_ = decision_ = 0;
    event_ = EVENT_NONE;
    end_ = -1;
}

} // namespace mars

/* Mars Conquest: terrain, path finding and movement. A breadth-first search spreads from a
 * destination over the map and leaves a direction (2 bits) in every cell it reaches. The search is
 * time sliced; as soon as it reaches a unit that waits for this destination, the next steps of its
 * route are copied into the unit's own path, so the single field can serve the next request. */
#include "world.hpp"

#include <string.h>

namespace mars
{

/* The terrain is stored run length encoded, two cells to a byte once it is unpacked. */
void World::load_terrain(const unsigned char *data)
{
    unsigned char y;
    for (y = 0; y < size_; ++y) {
        unsigned char *out = terrain_ + static_cast<unsigned int>(y) * (size_ >> 1);
        unsigned char x = 0, run, value;
        while (x < size_) {
            value = static_cast<unsigned char>(*data & 15);
            run = static_cast<unsigned char>((*data++ >> 4) + 1);
            do {
                if (x & 1) {
                    out[x >> 1] = static_cast<unsigned char>(out[x >> 1] | (value << 4));
                } else {
                    out[x >> 1] = value;
                }
                ++x;
            } while (--run);
        }
    }
}

/* Ground that no building stands on. Units are not walls: they move out of each other's way. */
bool World::open(unsigned int id) const
{
    return !(occ_[id] & 128) && ground(id);
}

unsigned int World::neighbor(unsigned int id, unsigned char direction) const
{
    if (direction == 0) {
        return id < size_ ? NO_CELL : id - size_;
    }
    if (direction == 1) {
        return cell_x(id) == size_ - 1 ? NO_CELL : id + 1;
    }
    if (direction == 2) {
        return id + size_ >= static_cast<unsigned int>(size_) * size_ ? NO_CELL : id + size_;
    }
    return cell_x(id) ? id - 1 : NO_CELL;
}

void World::flow_source(unsigned int at)
{
    set_bit(flow_seen_, at);
    queue_[tail_] = static_cast<unsigned short>(at);
    tail_ = static_cast<unsigned short>((tail_ + 1) & (FLOW_QUEUE - 1));
    ++count_;
}

/* A destination that is a building stands for all of its cells. */
bool World::is_goal(unsigned int at) const
{
    return at == flow_goal_ || ((occ_[flow_goal_] & 128) && occ_[at] == occ_[flow_goal_]);
}

void World::flow_start(unsigned int goal)
{
    unsigned int at, limit = static_cast<unsigned int>(size_) * size_;
    memset(flow_seen_, 0, sizeof(flow_seen_));
    overflow_ = changed_ = 0;
    sweep_ = head_ = tail_ = count_ = 0;
    flow_goal_ = static_cast<unsigned short>(goal);
    if (occ_[goal] & 128) {
        for (at = goal; at < limit && at < goal + 4U * size_; ++at) {
            if (occ_[at] == occ_[goal]) {
                flow_source(at);
            }
        }
    } else {
        flow_source(goal);
    }
}

void World::flow_expand(unsigned int origin, bool enqueue)
{
    unsigned char d, shift;
    unsigned int at;
    for (d = 0; d < 4; ++d) {
        at = neighbor(origin, d);
        if (at == NO_CELL || bit(flow_seen_, at) || !open(at)) {
            continue;
        }
        shift = static_cast<unsigned char>((at & 3) << 1);
        flow_[at >> 2] = static_cast<unsigned char>((flow_[at >> 2] & ~(3U << shift)) |
                                                    (((d + 2U) & 3U) << shift));
        set_bit(flow_seen_, at);
        changed_ = 1;
        if (!enqueue) {
            continue;
        }
        if (count_ == FLOW_QUEUE) {
            overflow_ = 1;
        } else {
            queue_[tail_] = static_cast<unsigned short>(at);
            tail_ = static_cast<unsigned short>((tail_ + 1) & (FLOW_QUEUE - 1));
            ++count_;
        }
    }
}

/* Spreads the search by a slice. False once every reachable cell has its direction. */
bool World::flow_spread()
{
    unsigned int limit = static_cast<unsigned int>(size_) * size_, at;
    unsigned char budget = FLOW_BUDGET;
    while (budget-- != 0) {
        if (count_) {
            at = queue_[head_];
            head_ = static_cast<unsigned short>((head_ + 1) & (FLOW_QUEUE - 1));
            --count_;
            flow_expand(at, true);
        } else if (overflow_) {
            if (bit(flow_seen_, sweep_)) {
                flow_expand(sweep_, false);
            }
            if (++sweep_ >= limit) {
                sweep_ = 0;
                overflow_ = changed_;
                changed_ = 0;
            }
        } else {
            return false;
        }
    }
    return true;
}

unsigned char World::flow_direction(unsigned int at) const
{
    return static_cast<unsigned char>((flow_[at >> 2] >> ((at & 3) << 1)) & 3);
}

/* The neighbour one step closer in a straight line, ignoring other units; none when rock or a
 * building is in the way. */
unsigned int World::straight(unsigned int here, unsigned int goal) const
{
    unsigned int next, at;
    unsigned char d, best = distance(here, goal), cost;
    next = NO_CELL;
    for (d = 0; d < 4; ++d) {
        at = neighbor(here, d);
        if (at == NO_CELL) {
            continue;
        }
        cost = distance(at, goal);
        if (cost > best || (cost == best && next != NO_CELL)) {
            continue;
        }
        if (cost == distance(here, goal) || !open(at)) {
            continue;
        }
        /* Of two equally short steps take a free one. */
        if (cost == best && next != NO_CELL && occ_[at]) {
            continue;
        }
        best = cost;
        next = at;
    }
    return next;
}

unsigned int World::next_step(unsigned char i) const
{
    const Actor &a = actors_[i];
    if (a.dest == NO_CELL) {
        return NO_CELL;
    }
    if (a.at < a.length) {
        return neighbor(cell(a.x, a.y), static_cast<unsigned char>(
                                            (paths_[i][a.at >> 2] >> ((a.at & 3) << 1)) & 3));
    }
    return (a.flags & ROUTE) ? NO_CELL : straight(cell(a.x, a.y), a.dest);
}

void World::arrive(Actor &a)
{
    a.dest = static_cast<unsigned short>(NO_CELL);
    a.flags = a.length = a.blocked = 0;
    if (a.order == MOVE) {
        a.order = IDLE;
    }
}

void World::place_unit(unsigned char i, unsigned int to)
{
    Actor &a = actors_[i];
    a.x = cell_x(to);
    a.y = cell_y(to);
    occ_[to] = static_cast<unsigned char>(i + 1);
    reveal(a);
}

void World::move(unsigned char i)
{
    Actor &a = actors_[i];
    const MarsStat &st = mars_stats[a.type];
    unsigned int here, next;
    unsigned char j, left;
    if (!st.speed || a.dest == NO_CELL) {
        return;
    }
    if (a.order == ATTACK && a.target != NONE && actors_[a.target].hp &&
        gap(cell(a.x, a.y), a.target) <= st.range) {
        return;
    }
    here = cell(a.x, a.y);
    left = (occ_[a.dest] & 128)
               ? gap(here, static_cast<unsigned char>((occ_[a.dest] & 127) - 1))
               : distance(here, a.dest);
    /* Arrived: on the spot, or beside it when something else stands there. */
    if (a.order != WORK && (!left || (left == 1 && occ_[a.dest]))) {
        arrive(a);
        return;
    }
    if (a.phase < STEP) {
        a.phase = static_cast<unsigned char>(a.phase + st.speed);
        if (a.phase < STEP) {
            return;
        }
    }
    if (a.flags & SEEK) {
        return;
    }
    next = next_step(i);
    if (next == NO_CELL || !open(next)) {
        a.flags = static_cast<unsigned char>(a.flags | ROUTE | SEEK);
        a.length = 0;
        return;
    }
    if (occ_[next]) {
        j = static_cast<unsigned char>(occ_[next] - 1);
        Actor &other = actors_[j];
        if (other.team == a.team && other.dest == NO_CELL && other.order != WORK &&
            a.order != WORK && left <= 4) {
            arrive(a);
            return;
        }
        if (a.blocked < 255) {
            ++a.blocked;
        }
        /* Swap places with a friend that is idle or wants to come this way. One that walks the
         * same way is followed, and only something that stays put for a long time is squeezed
         * past. A harvester that is loading or unloading is left alone, or it would start
         * again. */
        if (other.order == WORK && other.dest == NO_CELL && other.wait && a.blocked < 200) {
            return;
        }
        if (other.team == a.team && other.dest == NO_CELL) {
            other.length = 0;
        } else if (other.team == a.team && next_step(j) == here) {
            if (other.at < other.length) {
                ++other.at;
            }
        } else if (a.blocked >= 40) {
            other.length = 0;
        } else {
            return;
        }
        place_unit(j, here);
        other.blocked = other.phase = 0;
    } else {
        occ_[here] = 0;
    }
    place_unit(i, next);
    if (a.at < a.length) {
        ++a.at;
    }
    a.phase = static_cast<unsigned char>(a.phase - STEP);
    a.blocked = 0;
}

/* A unit that no route leads for gives its order up instead of asking for ever. */
void World::give_up(Actor &a)
{
    if (a.order == WORK) {
        a.target = NONE;
        a.dest = static_cast<unsigned short>(NO_CELL);
        a.flags = a.length = 0;
    } else {
        a.goal = static_cast<unsigned short>(NO_CELL);
        a.order = IDLE;
        arrive(a);
    }
}

/* One search at a time; waiting units take turns to choose its destination. */
void World::search_tick()
{
    unsigned char i, n, step, direction;
    bool running;
    unsigned int at;
    if (!searching_) {
        for (n = 0; n < MARS_CAP; ++n) {
            if (++seeker_ >= MARS_CAP) {
                seeker_ = 0;
            }
            const Actor &a = actors_[seeker_];
            if (a.hp && (a.flags & SEEK) && a.dest != NO_CELL) {
                break;
            }
        }
        if (n == MARS_CAP) {
            return;
        }
        flow_start(actors_[seeker_].dest);
        searching_ = 1;
    }
    running = flow_spread();
    n = 0;
    for (i = 0; i < MARS_CAP; ++i) {
        Actor &a = actors_[i];
        if (!a.hp || !(a.flags & SEEK) || a.dest != flow_goal_) {
            continue;
        }
        at = cell(a.x, a.y);
        if (!bit(flow_seen_, at)) {
            if (running) {
                ++n;
            } else {
                give_up(a);
            }
            continue;
        }
        for (step = 0; step < PATH_STEPS && !is_goal(at); ++step) {
            direction = flow_direction(at);
            paths_[i][step >> 2] = static_cast<unsigned char>(
                (paths_[i][step >> 2] & ~(3U << ((step & 3) << 1))) |
                (direction << ((step & 3) << 1)));
            at = neighbor(at, direction);
        }
        a.length = step;
        a.at = 0;
        a.flags = static_cast<unsigned char>(a.flags & ~SEEK);
    }
    if (!n) {
        searching_ = 0;
    }
}

/* An order aimed at rock goes to the nearest ground around it. */
void World::order(unsigned char action, unsigned int at)
{
    unsigned char i, target = static_cast<unsigned char>(occ_[at] & 127);
    if (target) {
        --target;
    } else {
        target = NONE;
    }
    if (target != NONE && actors_[target].team == me()) {
        target = NONE;
    }
    if (target != NONE && action == ATTACK) {
        at = cell(actors_[target].x, actors_[target].y);
    } else if (!ground(at)) {
        int r, dx, dy, x, y;
        bool found = false;
        for (r = 1; r < 8 && !found; ++r) {
            for (dy = -r; dy <= r && !found; ++dy) {
                for (dx = -r; dx <= r && !found; ++dx) {
                    x = cell_x(at) + dx;
                    y = cell_y(at) + dy;
                    if (x >= 0 && y >= 0 && x < size_ && y < size_ &&
                        ground(cell(static_cast<unsigned char>(x),
                                    static_cast<unsigned char>(y)))) {
                        at = cell(static_cast<unsigned char>(x), static_cast<unsigned char>(y));
                        found = true;
                    }
                }
            }
        }
    }
    for (i = 0; i < MARS_CAP; ++i) {
        Actor &a = actors_[i];
        if (!a.hp || a.team != me() || !selected(i)) {
            continue;
        }
        if (action == WORK && a.type != MARS_FOSSOR && a.type != MARS_DRILL_RIG) {
            continue;
        }
        a.order = action;
        a.dest = a.goal = static_cast<unsigned short>(NO_CELL);
        a.flags = a.length = a.blocked = 0;
        a.target = action == ATTACK ? target : static_cast<unsigned char>(NONE);
        if (action == MOVE || action == ATTACK) {
            a.dest = a.goal = static_cast<unsigned short>(at);
        }
    }
}

} // namespace mars

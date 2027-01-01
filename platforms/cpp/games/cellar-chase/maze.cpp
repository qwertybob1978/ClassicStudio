#include <string.h>
#include "maze.hpp"
#include "maze2_level.h"
#include "maze3_level.h"
#include "maze_routes.h" /* the patrol routes and ghost settings of the Entities editor (maze.cments) */
#include "retro_route.h"

namespace maze
{

/* The ways to the ghosts' patrol points; they share one queue, one search at a time. */
static const int NO_FIELD = 255;
static const int ROUTE_QUEUE = 64;
static unsigned char route_field[GHOSTS][RETRO_ROUTE_FIELD_BYTES(WIDTH * HEIGHT)];
static unsigned short route_queue[ROUTE_QUEUE];
static RetroRoute route_search[GHOSTS];
static RetroRouteMap route_map;

static const signed char STEP_X[4] = {0, 1, 0, -1};
static const signed char STEP_Y[4] = {-1, 0, 1, 0};

static const char *level_row(unsigned char level, int y)
{
    return level == 0 ? maze_rows[y] : level == 1 ? maze2_rows[y] : maze3_rows[y];
}

static bool aligned(const Actor &actor)
{
    return actor.x % CELL == 0 && actor.y % CELL == 0;
}

static void move(Actor &actor)
{
    if (actor.dir >= 0) {
        actor.x += STEP_X[actor.dir];
        actor.y += STEP_Y[actor.dir];
    }
}

unsigned char Maze::random_byte()
{
    seed_ = seed_ * 1103515245ul + 12345ul;
    return (unsigned char)(seed_ >> 16);
}

bool Maze::is_free(int cx, int cy) const
{
    return cx >= 0 && cy >= 0 && cx < WIDTH && cy < HEIGHT && cell(cx, cy) != WALL_CELL;
}

void Maze::send_home(int index)
{
    ghosts_[index].x = start_x_[index + 1];
    ghosts_[index].y = start_y_[index + 1];
    ghosts_[index].dir = NONE;
}

void Maze::place()
{
    int i;
    keeper_.x = start_x_[0];
    keeper_.y = start_y_[0];
    keeper_.dir = NONE;
    for (i = 0; i < GHOSTS; ++i) {
        send_home(i);
        ghost_pause_[i] = (unsigned char)(i * (30 - level_ * 10));
        route_target_[i] = route_back_[i] = 0;
    }
    want_ = NONE;
    fright_ = 0;
    ready_ = READY_FRAMES;
    steps_ready_ = 0; /* the keeper moved: the old way leads nowhere */
    spreading_ = 0;
}

void Maze::load()
{
    int x, y, actor;
    dots_left_ = 0;
    for (y = 0; y < HEIGHT; ++y) {
        const char *row = level_row(level_, y);
        for (x = 0; x < WIDTH; ++x) {
            char c = row[x];
            cells_[y * WIDTH + x] = (unsigned char)(c == '#'   ? WALL_CELL
                                                    : c == '.' ? DOT_CELL
                                                    : c == 'o' ? PELLET_CELL
                                                               : FLOOR_CELL);
            if (c == '.' || c == 'o') {
                ++dots_left_;
            }
            actor = c == 'P' ? 0 : c == 'A' ? 1 : c == 'B' ? 2 : -1;
            if (actor >= 0) {
                start_x_[actor] = (short)(x * CELL);
                start_y_[actor] = (short)(y * CELL);
            }
        }
    }
    route_map.cells = cells_;
    route_map.width = WIDTH;
    route_map.height = HEIGHT;
    route_map.wall = WALL_CELL;
    for (actor = 0; actor < GHOSTS; ++actor) {
        route_search[actor].field = route_field[actor];
        route_search[actor].queue = route_queue;
        route_search[actor].size = ROUTE_QUEUE;
        route_built_[actor] = NO_FIELD; /* the walls changed */
    }
    route_spreading_ = NO_FIELD;
    place();
}

void Maze::reset()
{
    level_ = 0;
    score_ = 0;
    lives_ = 3;
    frame_count_ = 0;
    outcome_ = 0;
    seed_ = 12345ul;
    steps_shown_ = 0;
    load();
}

void Maze::keeper_step()
{
    if (want_ >= 0 && keeper_.dir >= 0 && want_ == ((keeper_.dir + 2) & 3)) {
        keeper_.dir = want_;
    }
    if (aligned(keeper_)) {
        int cx = keeper_.x / CELL;
        int cy = keeper_.y / CELL;
        unsigned char &here = cells_[cy * WIDTH + cx];
        if (here == DOT_CELL || here == PELLET_CELL) {
            if (here == PELLET_CELL) {
                score_ += 50;
                fright_ = (unsigned short)(FRIGHT_FRAMES - level_ * 90);
            } else {
                score_ += 10;
            }
            here = FLOOR_CELL;
            --dots_left_;
        }
        if (want_ >= 0 && is_free(cx + STEP_X[want_], cy + STEP_Y[want_])) {
            keeper_.dir = want_;
        } else if (keeper_.dir >= 0 &&
                   !is_free(cx + STEP_X[keeper_.dir], cy + STEP_Y[keeper_.dir])) {
            keeper_.dir = NONE;
        }
    }
    move(keeper_);
}

void Maze::spread_visit(unsigned char *steps, int cx, int cy, unsigned char distance)
{
    unsigned short at;
    if (!is_free(cx, cy)) {
        return;
    }
    at = (unsigned short)(cy * WIDTH + cx);
    if (steps[at] != FAR_AWAY) {
        return;
    }
    steps[at] = distance;
    queue_[queue_tail_] = at;
    queue_tail_ = (unsigned char)((queue_tail_ + 1) % QUEUE);
}

/* A breadth-first walk outwards from the keeper, continued from where the last frame left it. */
void Maze::spread_step()
{
    unsigned char *steps = steps_[steps_shown_ ^ 1];
    int count, d, cx, cy;
    if (!spreading_) {
        memset(steps, FAR_AWAY, WIDTH * HEIGHT);
        queue_head_ = queue_tail_ = 0;
        spread_visit(steps, (keeper_.x + CELL / 2) / CELL, (keeper_.y + CELL / 2) / CELL, 0);
        spreading_ = 1;
    }
    for (count = 0; count < SPREAD && queue_head_ != queue_tail_; ++count) {
        unsigned char distance;
        cx = queue_[queue_head_] % WIDTH;
        cy = queue_[queue_head_] / WIDTH;
        queue_head_ = (unsigned char)((queue_head_ + 1) % QUEUE);
        distance = steps[cy * WIDTH + cx];
        if (distance >= FAR_AWAY - 1) {
            continue;
        }
        for (d = 0; d < 4; ++d) {
            spread_visit(steps, cx + STEP_X[d], cy + STEP_Y[d], (unsigned char)(distance + 1));
        }
    }
    if (queue_head_ == queue_tail_) {
        steps_shown_ ^= 1;
        steps_ready_ = 1;
        spreading_ = 0;
    }
}

/* Whether the ghost goes after the keeper now: it has no route, or it chases and the keeper is near. */
bool Maze::ghost_hunts(int index) const
{
    const MazeRoute &route = maze_routes[index];
    long dx, dy;
    if (!route.count) {
        return true;
    }
    if (!(route.flags & MAZE_ROUTE_CHASE)) {
        return false;
    }
    if (!route.sight) {
        return true;
    }
    dx = ghosts_[index].x - keeper_.x;
    dy = ghosts_[index].y - keeper_.y;
    return dx * dx + dy * dy <= (long)route.sight * (long)route.sight;
}

/* The point after the one just reached: around a closed route, to and fro on an open one. */
void Maze::route_advance(int index)
{
    const MazeRoute &route = maze_routes[index];
    unsigned char at = route_target_[index];
    if (route.flags & MAZE_ROUTE_CLOSED) {
        at = (unsigned char)(at + 1 < route.count ? at + 1 : 0);
    } else if (route.count > 1) {
        if (route_back_[index] ? at == 0 : at + 1 >= route.count) {
            route_back_[index] ^= 1;
        }
        at = (unsigned char)(route_back_[index] ? at - 1 : at + 1);
    }
    route_target_[index] = at;
}

/* The direction of a patrolling ghost at a cell, or NONE to stay this frame. */
signed char Maze::ghost_patrol(int index, unsigned char cx, unsigned char cy)
{
    const MazeRoute &route = maze_routes[index];
    const MazeWaypoint *point = &maze_waypoints[level_][route.first + route_target_[index]];
    unsigned char d;
    if (cx == point->x && cy == point->y) {
        ghost_pause_[index] = point->wait;
        route_advance(index);
        if (ghost_pause_[index]) {
            return NONE;
        }
        point = &maze_waypoints[level_][route.first + route_target_[index]];
    }
    /* Straight on, also out of a wall that a straight walk had led into. */
    if (!(route.flags & MAZE_ROUTE_AUTO) || !is_free(cx, cy)) {
        d = retro_route_straight(cx, cy, point->x, point->y);
        return d == RETRO_ROUTE_HERE ? (signed char)NONE : (signed char)d;
    }
    if (route_built_[index] != route_target_[index]) {
        if (route_spreading_ != NO_FIELD) {
            return NONE;
        }
        retro_route_begin(&route_search[index], &route_map, point->x, point->y);
        route_built_[index] = route_target_[index];
        route_spreading_ = (unsigned char)index;
    }
    d = retro_route_next(&route_search[index], &route_map, cx, cy);
    return d < 4 ? (signed char)d : (signed char)NONE;
}

void Maze::ghost_step(int index)
{
    Actor &ghost = ghosts_[index];
    if (ghost_pause_[index]) {
        --ghost_pause_[index];
        return;
    }
    if (fright_ && (frame_count_ & 1)) {
        return;
    }
    if (aligned(ghost)) {
        int cx = ghost.x / CELL;
        int cy = ghost.y / CELL;
        int d, best = -1, options = 0;
        unsigned char best_distance = FAR_AWAY;
        unsigned char choices[4];
        /* A ghost inside a wall (a straight walk) cannot hunt or flee from there. */
        if (maze_routes[index].count && (!is_free(cx, cy) || (!fright_ && !ghost_hunts(index)))) {
            ghost.dir = ghost_patrol(index, (unsigned char)cx, (unsigned char)cy);
            move(ghost);
            return;
        }
        for (d = 0; d < 4; ++d) {
            int nx = cx + STEP_X[d];
            int ny = cy + STEP_Y[d];
            unsigned char distance;
            if (!is_free(nx, ny)) {
                continue;
            }
            distance =
                steps_ready_ ? steps_[steps_shown_][ny * WIDTH + nx] : (unsigned char)FAR_AWAY;
            if (distance < best_distance) {
                best_distance = distance;
                best = d;
            }
            if (ghost.dir >= 0 && d == ((ghost.dir + 2) & 3)) {
                continue;
            }
            choices[options++] = (unsigned char)d;
        }
        /* The first ghost always takes the shortest way. The second wanders at one crossing in
         * four, so that the two do not walk on top of each other, and both wander when they flee or
         * before the way is known. */
        if (options == 0) {
            best = ghost.dir >= 0 ? (ghost.dir + 2) & 3 : best;
        } else if (fright_ || best < 0 || (index == 1 && options > 1 && (random_byte() & 3) == 0)) {
            best = choices[random_byte() % options];
        }
        ghost.dir = (signed char)best;
    }
    move(ghost);
}

void Maze::collide()
{
    int i, dx, dy;
    for (i = 0; i < GHOSTS; ++i) {
        dx = ghosts_[i].x - keeper_.x;
        dy = ghosts_[i].y - keeper_.y;
        if (dx < 0) {
            dx = -dx;
        }
        if (dy < 0) {
            dy = -dy;
        }
        if (dx >= 6 || dy >= 6) {
            continue;
        }
        if (fright_) {
            score_ += 200;
            send_home(i);
            ghost_pause_[i] = 90;
        } else {
            if (lives_) {
                --lives_;
            }
            if (lives_ == 0) {
                outcome_ = -1;
            } else {
                place();
            }
            return;
        }
    }
}

void Maze::tick()
{
    int i;
    ++frame_count_;
    if (outcome_) {
        return;
    }
    if (ready_) {
        --ready_;
        return;
    }
    keeper_step();
    keeper_step();
    spread_step();
    if (route_spreading_ != NO_FIELD &&
        retro_route_spread(&route_search[route_spreading_], &route_map, SPREAD)) {
        route_spreading_ = NO_FIELD;
    }
    for (i = 0; i < GHOSTS; ++i) {
        ghost_step(i);
    }
    collide();
    if (fright_) {
        --fright_;
    }
    if (dots_left_ == 0 && !outcome_) {
        if (level_ + 1 >= LEVELS) {
            outcome_ = 1;
        } else {
            ++level_;
            fright_ = 0;
            load();
        }
    }
}

} // namespace maze

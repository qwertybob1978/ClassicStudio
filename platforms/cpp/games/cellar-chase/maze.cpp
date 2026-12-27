#include <string.h>
#include "maze.hpp"
#include "maze2_level.h"
#include "maze3_level.h"

namespace maze
{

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

/* The rules of Glass Archive. */
#include "heist.hpp"

#include <stdlib.h>

#include "atlas.hpp"
#include "expedition_data.h"
#include "expedition_patrols.h"

namespace atlas = expedition::atlas;
using expedition::greater;

namespace glass
{

namespace
{

/* What the terrain of the maps means. */
enum { FLOOR = 0, CARD = 2, LIFT = 3, SHADOW = 4, GRATE = 5 };

} // namespace

const char *floor_name(int floor)
{
    return floors[floor].name;
}

void Heist::start()
{
    begin();
    floor_ = turns_ = 0;
    load_floor();
}

void Heist::load_floor()
{
    int i;
    x_ = floors[floor_].start_x;
    y_ = floors[floor_].start_y;
    card_ = false;
    alarm_ = 0;
    notice_ = "Find the card. Reach the lift.";
    for (i = 0; i < PATROL_COUNT; ++i) {
        const PatrolSpec &spec = patrols[i];
        Guard &guard = guards_[i];
        guard.x = spec.points[0];
        guard.y = spec.points[1];
        guard.point = 1;
        guard.reverse = 0;
        /* Facing the second point of the round. */
        guard.facing = guard.x != spec.points[2] ? (guard.x < spec.points[2] ? 3 : 2)
                                                 : (guard.y < spec.points[3] ? 1 : 0);
    }
}

bool Heist::on_duty(int guard) const
{
    return guard < PATROL_COUNT && (floors[floor_].guards & (1 << guard)) != 0;
}

bool Heist::sight_line(int ax, int ay, int bx, int by) const
{
    int dx, dy, sx, sy, error, twice;
    dx = abs(bx - ax);
    dy = -abs(by - ay);
    sx = ax < bx ? 1 : -1;
    sy = ay < by ? 1 : -1;
    error = dx + dy;
    while (ax != bx || ay != by) {
        twice = error * 2;
        if (twice >= dy) {
            error += dy;
            ax += sx;
        }
        if (twice <= dx) {
            error += dx;
            ay += sy;
        }
        if (atlas::terrain(floor_, ax, ay) == atlas::WALL) {
            return false;
        }
    }
    return true;
}

bool Heist::sees(int index, int x, int y) const
{
    const Guard &guard = guards_[index];
    const PatrolSpec &spec = patrols[index];
    int dx, dy, forward, sideways;
    dx = x - guard.x;
    dy = y - guard.y;
    forward = dx * atlas::STEP_X[guard.facing] + dy * atlas::STEP_Y[guard.facing];
    sideways = abs(dx * atlas::STEP_Y[guard.facing] - dy * atlas::STEP_X[guard.facing]);
    return forward > 0 && forward <= spec.range && sideways * 16 <= forward * spec.slope &&
           sight_line(guard.x, guard.y, x, y);
}

bool Heist::watched(int x, int y) const
{
    int i;
    for (i = 0; i < PATROL_COUNT; ++i) {
        if (on_duty(i) && sees(i, x, y)) {
            return true;
        }
    }
    return false;
}

/* The first direction of a shortest way round the walls from (gx, gy) to (tx, ty), or -1 when there
 * is none. Walking straight at the target left guards pressed against a wall. */
int Heist::way(int gx, int gy, int tx, int ty)
{
    int width, height, head, tail, at, d, nx, ny, i;
    width = atlas::width(floor_);
    height = atlas::height(floor_);
    if (width * height > CELL_LIMIT || atlas::terrain(floor_, tx, ty) == atlas::WALL ||
        (gx == tx && gy == ty)) {
        return -1;
    }
    for (i = 0; i < width * height; ++i) {
        steps_[i] = 255;
    }
    steps_[ty * width + tx] = 0;
    frontier_[0] = (unsigned char)(ty * width + tx);
    tail = 1;
    for (head = 0; head < tail; ++head) {
        at = frontier_[head];
        for (d = 0; d < 4; ++d) {
            nx = at % width + atlas::STEP_X[d];
            ny = at / width + atlas::STEP_Y[d];
            if (atlas::terrain(floor_, nx, ny) == atlas::WALL || steps_[ny * width + nx] != 255) {
                continue;
            }
            steps_[ny * width + nx] = (unsigned char)(steps_[at] + 1);
            frontier_[tail++] = (unsigned char)(ny * width + nx);
        }
    }
    for (d = 0; d < 4; ++d) {
        nx = gx + atlas::STEP_X[d];
        ny = gy + atlas::STEP_Y[d];
        if (atlas::terrain(floor_, nx, ny) != atlas::WALL &&
            steps_[ny * width + nx] < steps_[gy * width + gx]) {
            return d;
        }
    }
    return -1;
}

/* A guard's step: along its round, or towards the thief it sees or hears. */
void Heist::follow(int index, bool noise)
{
    Guard &guard = guards_[index];
    const PatrolSpec &spec = patrols[index];
    int tx, ty, d;
    tx = spec.points[guard.point * 2];
    ty = spec.points[guard.point * 2 + 1];
    if (guard.x == tx && guard.y == ty) {
        if (spec.loop) {
            guard.point = (guard.point + 1) % spec.count;
        } else {
            if (guard.point == spec.count - 1) {
                guard.reverse = 1;
            }
            if (guard.point == 0) {
                guard.reverse = 0;
            }
            guard.point += guard.reverse ? -1 : 1;
        }
        tx = spec.points[guard.point * 2];
        ty = spec.points[guard.point * 2 + 1];
    }
    if ((alarm_ && sees(index, x_, y_) && atlas::terrain(floor_, x_, y_) != SHADOW) ||
        (noise && abs(guard.x - x_) + abs(guard.y - y_) <= floors[floor_].hearing)) {
        tx = x_;
        ty = y_;
    }
    d = way(guard.x, guard.y, tx, ty);
    if (d >= 0) {
        guard.x += atlas::STEP_X[d];
        guard.y += atlas::STEP_Y[d];
        guard.facing = d;
    }
}

/* The guards' turn, after the thief has moved onto the ground. */
void Heist::patrol(int ground, bool noise)
{
    int i;
    bool seen = false;
    for (i = 0; i < PATROL_COUNT; ++i) {
        if (!on_duty(i)) {
            continue;
        }
        if (guards_[i].x == x_ && guards_[i].y == y_) {
            end(expedition::LOSE);
            play(expedition::CUE_HIT);
            break;
        }
        follow(i, noise);
        if (guards_[i].x == x_ && guards_[i].y == y_) {
            end(expedition::LOSE);
            play(expedition::CUE_HIT);
        }
        if (ground != SHADOW && sees(i, x_, y_)) {
            seen = true;
        }
    }
    if (seen || noise) {
        if (!alarm_) {
            play(expedition::CUE_ALARM);
        }
        alarm_ = greater(alarm_, floors[floor_].alarm);
        notice_ = seen ? "Spotted! Break line of sight." : "Grate rattles. Guards turn.";
    } else if (alarm_) {
        --alarm_;
    }
}

bool Heist::step(unsigned input, unsigned)
{
    int d, ground;
    bool noise = false;
    d = CMS_DIRECTION(input);
    if (d < 0 && !CMS_HAS(input, act)) {
        return false;
    }
    if (d >= 0) {
        int nx = x_ + atlas::STEP_X[d];
        int ny = y_ + atlas::STEP_Y[d];
        ground = atlas::terrain(floor_, nx, ny);
        if (ground == atlas::WALL) {
            return false;
        }
        x_ = nx;
        y_ = ny;
        noise = ground == GRATE;
    }
    ++turns_;
    ground = atlas::terrain(floor_, x_, y_);
    if (ground == CARD && !card_) {
        card_ = true;
        notice_ = "Card acquired. Find the lift.";
        play(expedition::CUE_PICKUP);
    }
    patrol(ground, noise);
    if (ending() < 0 && ground == LIFT && card_) {
        if (floor_ + 1 == FLOORS_COUNT) {
            end(expedition::WIN);
        } else {
            ++floor_;
            load_floor();
            play(expedition::CUE_UI);
        }
    }
    return true;
}

} // namespace glass

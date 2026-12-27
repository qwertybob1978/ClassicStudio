/* The ball and the flippers of Orbit Pinball, in 8.8 fixed point. A step never moves the ball
 * further than its radius, so it cannot tunnel through a thin wall. Flippers are segments whose
 * angle moves in quarter steps; the speed of the flipper surface at the contact point is added to
 * the bounce while it swings up. */
#include "world.hpp"

#include "table_data.hpp"

namespace
{

const int RADIUS = 3;
const int FLIPPER_UP = 24;

/* Flipper tip offsets for the seven whole angle steps (rest .. up); between them it interpolates.
 */
const signed char TIP_X[7] = {22, 23, 24, 24, 24, 23, 22};
const signed char TIP_Y[7] = {10, 7, 3, 0, -3, -7, -10};

unsigned long square_root(unsigned long n)
{
    unsigned long root = 0, bit = 1UL << 30;
    while (bit > n) {
        bit >>= 2;
    }
    while (bit) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

/* The unit normal (in 1/256) of the offset dx, dy of length dist; straight up when there is none.
 */
void normal(long dx, long dy, long &dist, long &nx, long &ny)
{
    if (dist < 1) {
        nx = 0;
        ny = -256;
        dist = 0;
    } else {
        nx = dx * 256 / dist;
        ny = dy * 256 / dist;
    }
}

} // namespace

namespace pinball
{

/* Pushes the ball out of the segment a-b (pixels) and bounces it. surface is the vertical speed of
 * the far end of the segment (a rising flipper is negative), kick the extra speed along the normal,
 * rest the restitution (0..256). A one-way segment (the gate) only stops a ball on its left side as
 * seen from a towards b. */
bool World::hit_segment(int ax, int ay, int bx, int by, int rest, long kick, long surface,
                        bool one_way)
{
    long abx = (long)bx - ax, aby = (long)by - ay, length, t, dx, dy, d2, dist, nx, ny, vn;
    int px = (int)(x_ / 256), py = (int)(y_ / 256), low, high;
    low = ax < bx ? ax : bx;
    high = ax < bx ? bx : ax;
    if (px < low - RADIUS - 2 || px > high + RADIUS + 2) {
        return false;
    }
    low = ay < by ? ay : by;
    high = ay < by ? by : ay;
    if (py < low - RADIUS - 2 || py > high + RADIUS + 2) {
        return false;
    }
    if (one_way && abx * (y_ - (long)ay * 256) - aby * (x_ - (long)ax * 256) <= 0) {
        return false;
    }
    length = abx * abx + aby * aby;
    if (length == 0) {
        t = 0;
    } else {
        t = ((x_ - (long)ax * 256) * abx + (y_ - (long)ay * 256) * aby) / length;
        if (t < 0) {
            t = 0;
        }
        if (t > 256) {
            t = 256;
        }
    }
    dx = x_ - ((long)ax * 256 + abx * t);
    dy = y_ - ((long)ay * 256 + aby * t);
    if (dx > 2048 || dx < -2048 || dy > 2048 || dy < -2048) {
        return false;
    }
    d2 = dx * dx + dy * dy;
    if (d2 >= (long)RADIUS * 256 * RADIUS * 256) {
        return false;
    }
    dist = (long)square_root((unsigned long)d2);
    normal(dx, dy, dist, nx, ny);
    x_ += nx * ((long)RADIUS * 256 - dist) / 256;
    y_ += ny * ((long)RADIUS * 256 - dist) / 256;
    surface = surface * t / 256;
    vn = (vx_ * nx + (vy_ - surface) * ny) / 256;
    if (vn < 0) {
        long delta;
        if (-vn < 90) {
            rest = 0;
        }
        delta = vn * (256 + rest) / 256;
        vx_ -= delta * nx / 256;
        vy_ -= delta * ny / 256;
    }
    if (kick) {
        vx_ += kick * nx / 256;
        vy_ += kick * ny / 256;
    }
    contact_ = t;
    return true;
}

void World::hit_bumper(int index)
{
    long dx = x_ - (long)bumpers[index].x * 256, dy = y_ - (long)bumpers[index].y * 256;
    long reach = ((long)bumpers[index].r + RADIUS) * 256;
    long d2, dist, nx, ny, vn;
    if (dx > reach || dx < -reach || dy > reach || dy < -reach) {
        return;
    }
    d2 = dx * dx + dy * dy;
    if (d2 >= reach * reach) {
        return;
    }
    dist = (long)square_root((unsigned long)d2);
    normal(dx, dy, dist, nx, ny);
    x_ += nx * (reach - dist) / 256;
    y_ += ny * (reach - dist) / 256;
    vn = (vx_ * nx + vy_ * ny) / 256;
    if (vn < 0) {
        vx_ -= vn * nx / 256;
        vy_ -= vn * ny / 256;
    }
    vx_ += (long)tuning[0].bumper_kick * nx / 256;
    vy_ += (long)tuning[0].bumper_kick * ny / 256;
    if (bumper_lit_[index] == 0) {
        bumper_lit_[index] = 8;
        show_bumper(index);
        score_ += (unsigned long)scores[0].bumper * multiplier_;
        if (++bumper_hits_ % 5 == 0) {
            add_bonus(1);
        }
        event_ = BUMP;
        skill_left_ = 0;
    }
}

void World::flipper_tip(int side, int &tx, int &ty) const
{
    int i = flipper_[side] >> 2, f = flipper_[side] & 3, dx, dy;
    if (f == 0) {
        dx = TIP_X[i];
        dy = TIP_Y[i];
    } else {
        dx = (TIP_X[i] * (4 - f) + TIP_X[i + 1] * f) / 4;
        dy = (TIP_Y[i] * (4 - f) + TIP_Y[i + 1] * f) / 4;
    }
    tx = flippers[side].x + (side ? -dx : dx);
    ty = flippers[side].y + dy;
}

void World::collide()
{
    int k, side, tx, ty;
    for (k = 0; k < SEGS_COUNT; ++k) {
        bool sling = segs[k].kind == SEGMENT_SLING_LEFT || segs[k].kind == SEGMENT_SLING_RIGHT;
        if (segs[k].kind == SEGMENT_TARGET && !target_up_[segs[k].arg]) {
            continue;
        }
        if (!hit_segment(segs[k].x1, segs[k].y1, segs[k].x2, segs[k].y2, tuning[0].wall_rest,
                         sling ? (long)tuning[0].sling_kick : 0L, 0L,
                         segs[k].kind == SEGMENT_GATE)) {
            continue;
        }
        if (sling) {
            side = segs[k].kind == SEGMENT_SLING_RIGHT;
            if (sling_lit_[side] == 0) {
                sling_lit_[side] = 8;
                set_sling(side, true);
                score_ += (unsigned long)scores[0].sling * multiplier_;
                event_ = SLING;
            }
        } else if (segs[k].kind == SEGMENT_TARGET) {
            target_hit(k);
        }
    }
    for (k = 0; k < BUMPERS; ++k) {
        hit_bumper(k);
    }
    for (side = 0; side < 2; ++side) {
        long surface;
        flipper_tip(side, tx, ty);
        /* A rising flipper carries the ball: its speed grows with the distance from the pivot. */
        surface = flipper_rising_[side] ? -(long)1700 * tuning[0].flip_power / 100 : 0L;
        hit_segment(flippers[side].x, flippers[side].y, tx, ty, 120, 0L, surface, false);
    }
}

void World::move_flippers(int substeps)
{
    int side;
    int up = (8 + substeps - 1) / substeps, down = (4 + substeps - 1) / substeps;
    for (side = 0; side < 2; ++side) {
        bool wanted = !tilt_ && (side ? right_hold_ : left_hold_) > 0 && state_ != OVER;
        flipper_rising_[side] = 0;
        if (wanted) {
            if (flipper_[side] < FLIPPER_UP) {
                flipper_[side] =
                    (unsigned char)(flipper_[side] + up > FLIPPER_UP ? FLIPPER_UP
                                                                     : flipper_[side] + up);
                flipper_rising_[side] = 1;
            }
        } else if (flipper_[side] > 0) {
            flipper_[side] = (unsigned char)(flipper_[side] > down ? flipper_[side] - down : 0);
        }
    }
}

void World::limit_speed()
{
    if (vy_ > MAX_SPEED) {
        vy_ = MAX_SPEED;
    }
    if (vy_ < -MAX_SPEED) {
        vy_ = -MAX_SPEED;
    }
    if (vx_ > MAX_SPEED) {
        vx_ = MAX_SPEED;
    }
    if (vx_ < -MAX_SPEED) {
        vx_ = -MAX_SPEED;
    }
}

void World::step_ball()
{
    int s, k, substeps = tuning[0].substeps;
    vy_ += tuning[0].gravity;
    limit_speed();
    for (s = 0; s < substeps; ++s) {
        x_ += vx_ / substeps;
        y_ += vy_ / substeps;
        move_flippers(substeps);
        collide();
    }
    limit_speed();
    vx_ -= vx_ / 512;
    sense();
    for (k = 0; k < BUMPERS; ++k) {
        if (bumper_lit_[k] && --bumper_lit_[k] == 0) {
            show_bumper(k);
        }
    }
    for (k = 0; k < 2; ++k) {
        if (sling_lit_[k] && --sling_lit_[k] == 0) {
            set_sling(k, false);
        }
    }
}

} // namespace pinball

/* The rules of Ember Ledges. The screens are the "screens" table of ledge.cmdata, 21 rows of 32
 * characters for each level: # wall, = ledge, ^ spikes, $ gem, D door, P hero start, E cinder
 * start, J hopping cinder. Moving and falling are resolved one pixel at a time against the cells,
 * so fast falls never tunnel through a ledge. */
#include "world.hpp"

#include "ledge_data.h"

#if SCREENS_COUNT < 21 || SCREENS_COUNT % 21 != 0
#error The screens table needs 21 rows for each level
#endif

namespace
{

const int LEVELS = SCREENS_COUNT / 21;

/* The height of a hopping cinder over its ledge, one step every four frames: up, down, a rest. */
const unsigned char HOP[16] = {0, 4, 8, 11, 13, 14, 13, 11, 8, 4, 0, 0, 0, 0, 0, 0};

} // namespace

namespace ledges
{

void World::load()
{
    int x, y, foes = 0;
    gems_ = 0;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            char c = screens[level_ * HEIGHT + y].row[x];
            cells_[y * WIDTH + x] = (unsigned char)(c == '#'   ? WALL
                                                    : c == '=' ? LEDGE
                                                    : c == '^' ? SPIKE
                                                    : c == '$' ? GEM
                                                    : c == 'D' ? DOOR
                                                               : AIR);
            if (c == '$') {
                ++gems_;
            }
            if (c == 'P') {
                start_x_ = (short)(x * 8);
                start_y_ = (short)(y * 8);
            }
            if ((c == 'E' || c == 'J') && foes < FOES) {
                Foe &foe = foes_[foes];
                foe.hops_ = c == 'J';
                foe.floor_y_ = (short)(y * 8);
                foe.x_ = (short)(x * 8);
                foe.y_ = (short)(y * 8);
                foe.dir_ = (signed char)(foes & 1 ? 1 : -1);
                foe.alive_ = true;
                ++foes;
            }
        }
    }
    while (foes < FOES) {
        foes_[foes++].alive_ = false;
    }
    x_ = start_x_;
    y_ = start_y_;
    vy_ = 0;
    vsub_ = 0;
    move_ = 0;
    jump_ = false;
    face_ = 1;
    ground_ = true;
    pause_ = 40;
}

void World::reset()
{
    level_ = 0;
    lives_ = tuning[0].lives;
    score_ = 0;
    frame_ = 0;
    walk_ = 0;
    outcome_ = 0;
    load();
}

Cell World::cell_at(int x, int y) const
{
    if (x < 0 || y < 0 || x >= WIDTH * 8 || y >= HEIGHT * 8) {
        return WALL;
    }
    return (Cell)cells_[(y >> 3) * WIDTH + (x >> 3)];
}

bool World::solid(int x, int y) const
{
    Cell c = cell_at(x, y);
    return c == WALL || c == LEDGE;
}

void World::die()
{
    if (lives_) {
        --lives_;
    }
    if (lives_ == 0) {
        outcome_ = -1;
        return;
    }
    load();
}

void World::move_foe(Foe &foe)
{
    int ahead = foe.x_ + (foe.dir_ > 0 ? 8 : -1);
    if (solid(ahead, foe.floor_y_ + 4) || !solid(ahead, foe.floor_y_ + 8)) {
        foe.dir_ = (signed char)-foe.dir_;
    } else {
        foe.x_ = (short)(foe.x_ + foe.dir_);
    }
}

/* One pixel at a time, so a wall always stops the hero exactly at its face. */
void World::walk_hero()
{
    int step;
    face_ = move_;
    for (step = 0; step < tuning[0].walk_speed; ++step) {
        int edge = x_ + move_ + (move_ > 0 ? 6 : 1);
        if (solid(edge, y_) || solid(edge, y_ + 7)) {
            break;
        }
        x_ = (short)(x_ + move_);
    }
    if (!(frame_ & 3)) {
        walk_ ^= 1;
    }
}

void World::fall_and_jump()
{
    int step, total, dy;
    if (jump_ && ground_) {
        vy_ = (short)-tuning[0].jump_speed;
        ground_ = false;
    }
    jump_ = false;
    vy_ = (short)(vy_ + tuning[0].gravity);
    if (vy_ > 40) {
        vy_ = 40;
    }
    total = vy_ + vsub_;
    dy = total / 8;
    vsub_ = (short)(total % 8);
    ground_ = false;
    for (step = 0; step < (dy < 0 ? -dy : dy); ++step) {
        if (dy > 0) {
            if (solid(x_ + 1, y_ + 8) || solid(x_ + 6, y_ + 8)) {
                vy_ = 0;
                vsub_ = 0;
                ground_ = true;
                break;
            }
            ++y_;
        } else {
            if (solid(x_ + 1, y_ - 1) || solid(x_ + 6, y_ - 1)) {
                vy_ = 0;
                vsub_ = 0;
                break;
            }
            --y_;
        }
    }
    if (!ground_ && dy == 0 && vy_ >= 0 && (solid(x_ + 1, y_ + 8) || solid(x_ + 6, y_ + 8))) {
        vy_ = 0;
        ground_ = true;
    }
}

void World::meet_foes()
{
    int i;
    for (i = 0; i < FOES; ++i) {
        Foe &foe = foes_[i];
        int dx, dy;
        if (!foe.alive_) {
            continue;
        }
        if ((frame_ % tuning[0].foe_pace) == 0) {
            move_foe(foe);
        }
        if (foe.hops_) {
            foe.y_ = (short)(foe.floor_y_ - HOP[(frame_ >> 2) & 15]);
        }
        dx = foe.x_ - x_;
        dy = foe.y_ - y_;
        if (dx < 0) {
            dx = -dx;
        }
        if (dx >= 7 || dy >= 7 || dy <= -7) {
            continue;
        }
        if (vy_ > 0 && dy > 0) {
            foe.alive_ = false;
            vy_ = (short)(-tuning[0].jump_speed / 2);
            score_ += 50;
        } else {
            die();
            return;
        }
    }
}

void World::tick()
{
    Cell c;
    ++frame_;
    if (outcome_) {
        return;
    }
    if (pause_) {
        --pause_;
        return;
    }
    if (move_) {
        walk_hero();
    }
    fall_and_jump();

    /* Cells under the hero: gems are collected, spikes hurt, the door opens when no gem is left. */
    c = cell_at(x_ + 4, y_ + 4);
    if (c == GEM) {
        cells_[((y_ + 4) >> 3) * WIDTH + ((x_ + 4) >> 3)] = AIR;
        --gems_;
        score_ += 10;
    } else if (c == DOOR && gems_ == 0) {
        score_ += 100;
        if (level_ + 1 >= LEVELS) {
            outcome_ = 1;
            return;
        }
        ++level_;
        load();
        return;
    }
    if (cell_at(x_ + 4, y_ + 7) == SPIKE) {
        die();
        return;
    }
    meet_foes();
}

} // namespace ledges

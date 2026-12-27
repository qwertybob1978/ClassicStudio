/* The rules of Vector Arena. */
#include "arena.hpp"

#include <stdlib.h>

#include "arena_data.h"
#include "cms_mesh.hpp"

namespace
{

short wrap(short value, short range)
{
    if (value < 0) {
        return (short)(value + range);
    }
    if (value >= range) {
        return (short)(value - range);
    }
    return value;
}

/* The distance on a wrapping axis. */
int gap(short a, short b, short range)
{
    int distance = abs(a - b);
    return distance > range / 2 ? range - distance : distance;
}

} // namespace

namespace arena
{

/* A wave says how many rocks, how fast they fall and drift, and whether a hit rock splits. */
void Arena::launch_wave()
{
    const waves_row &wave = waves[wave_ - 1];
    int i, side;
    for (i = 0; i < ROCKS; ++i) {
        Rock &rock = rocks_[i];
        rock.live = 0;
        if (i >= wave.rocks) {
            continue;
        }
        side = (i + 1) / 2;
        rock.x = (short)(128 + (i & 1 ? -9 * side : 9 * side));
        rock.y = (short)(32 + (i % 4) * 18);
        rock.dx = (short)(i & 1 ? -wave.drift : wave.drift);
        rock.dy = (short)wave.fall;
        rock.live = 1;
        rock.spin = (unsigned char)(i * 43);
    }
}

void Arena::start()
{
    ship_x_ = 128;
    ship_y_ = 150;
    heading_ = 0;
    lives_ = 3;
    wave_ = 1;
    score_ = 0;
    ending_ = FLYING;
    paused_ = false;
    shot_ticks_ = 0;
    grace_ = 0;
    launch_wave();
}

void Arena::split(int index)
{
    int j;
    Rock &rock = rocks_[index];
    if (rock.live != 1 || !waves[wave_ - 1].split) {
        rock.live = 0;
        return;
    }
    rock.live = 2;
    rock.dx = (short)(rock.dx ? -rock.dx : 1);
    for (j = 0; j < ROCKS; ++j) {
        if (!rocks_[j].live) {
            rocks_[j] = rock;
            rocks_[j].dx = (short)-rock.dx;
            rocks_[j].dy = (short)(rock.dy + 1);
            break;
        }
    }
}

/* Turning, thrust, firing and the shot. */
void Arena::fly(int key)
{
    int thrust;
    if (key == 'a' || key == 'A') {
        heading_ = (unsigned char)(heading_ - 8);
    }
    if (key == 'd' || key == 'D') {
        heading_ = (unsigned char)(heading_ + 8);
    }
    thrust = key == 'w' || key == 'W' ? 3 : key == 's' || key == 'S' ? -2 : 0;
    ship_x_ = wrap((short)(ship_x_ + thrust * retro_mesh_sine[heading_] / 256), 256);
    ship_y_ = wrap(
        (short)(ship_y_ - thrust * retro_mesh_sine[(unsigned char)(heading_ + 64)] / 256), 192);
    if (key == ' ' && shot_ticks_ == 0) {
        shot_x_ = ship_x_;
        shot_y_ = ship_y_;
        shot_ticks_ = 48;
        shot_dx_ = (short)(6 * retro_mesh_sine[heading_] / 256);
        shot_dy_ = (short)(-6 * retro_mesh_sine[(unsigned char)(heading_ + 64)] / 256);
    }
    if (shot_ticks_) {
        --shot_ticks_;
        shot_x_ = wrap((short)(shot_x_ + shot_dx_), 256);
        shot_y_ = wrap((short)(shot_y_ + shot_dy_), 192);
    }
}

/* The rocks move, are shot and hit the ship; an empty field starts the next wave. */
void Arena::rocks_step()
{
    int i, left = 0;
    for (i = 0; i < ROCKS; ++i) {
        Rock &rock = rocks_[i];
        if (!rock.live) {
            continue;
        }
        rock.x = wrap((short)(rock.x + rock.dx), 256);
        rock.y = wrap((short)(rock.y + rock.dy), 192);
        rock.spin = (unsigned char)(rock.spin + 3);
        if (shot_ticks_ && gap(shot_x_, rock.x, 256) < 11 && gap(shot_y_, rock.y, 192) < 10) {
            split(i);
            shot_ticks_ = 0;
            score_ += 100;
            continue;
        }
        ++left;
        if (!grace_ && gap(ship_x_, rock.x, 256) < 13 && gap(ship_y_, rock.y, 192) < 12) {
            if (--lives_ == 0) {
                ending_ = SHIP_LOST;
                return;
            }
            grace_ = 28;
        }
    }
    if (!left) {
        if (wave_ == WAVES_COUNT) {
            ending_ = CLEARED;
        } else {
            ++wave_;
            launch_wave();
        }
    }
}

void Arena::step(int key, bool quit)
{
    if (quit || key == 27 || key == 'q' || key == 'Q') {
        ending_ = QUIT;
        return;
    }
    if (key == 'p' || key == 'P') {
        paused_ = !paused_;
    }
    if (paused_) {
        return;
    }
    fly(key);
    if (grace_) {
        --grace_;
    }
    rocks_step();
}

} // namespace arena

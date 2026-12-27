/* The rules of Crypt Delve. */
#include "delve.hpp"

#include <stdlib.h>

namespace crypt
{

void Delve::start()
{
    floor_ = 1;
    health_ = FULL_HEALTH;
    turns_ = 0;
    ending_ = EXPLORING;
    next_floor_ = false;
    object_count_ = 0;
    hero_ = -1;
}

void Delve::generate_floor()
{
    next_floor_ = false;
    retro_gen_seed(gen_crypt_SEED + (unsigned)(floor_ - 1));
    object_count_ = retro_gen_run(&gen_crypt, cells_, objects_, MAX_OBJECTS);
    hero_ = retro_gen_start(&gen_crypt, cells_);
    if (object_count_ < 0 || hero_ < 0) {
        ending_ = ENDED;
    }
}

/* The foe on a cell beside the hero, or -1. */
int Delve::enemy_near() const
{
    int i;
    for (i = 0; i < object_count_; ++i) {
        if (objects_[i].type == gen_crypt_object_enemy &&
            abs(hero_ % gen_crypt_WIDTH - objects_[i].x) +
                    abs(hero_ / gen_crypt_WIDTH - objects_[i].y) ==
                1) {
            return i;
        }
    }
    return -1;
}

int Delve::items_left() const
{
    int i, count = 0;
    for (i = 0; i < object_count_; ++i) {
        if (objects_[i].type == gen_crypt_object_item) {
            ++count;
        }
    }
    return count;
}

void Delve::step(int key, bool quit)
{
    int x = hero_ % gen_crypt_WIDTH;
    int y = hero_ / gen_crypt_WIDTH;
    if (quit || key == 27 || key == 'q' || key == 'Q') {
        ending_ = ENDED;
        return;
    }
    switch (key) {
        case 'w':
        case 'W':
            walk(x, y - 1);
            break;
        case 's':
        case 'S':
            walk(x, y + 1);
            break;
        case 'a':
        case 'A':
            walk(x - 1, y);
            break;
        case 'd':
        case 'D':
            walk(x + 1, y);
            break;
        case ' ': {
            int foe = enemy_near();
            if (foe >= 0) {
                objects_[foe].type = GONE;
            }
            ++turns_;
            break;
        }
        default:
            break;
    }
}

/* A step: walls stop it, a foe wounds instead of letting the hero pass, potions heal. */
void Delve::walk(int x, int y)
{
    int i, target;
    if (x < 0 || x >= gen_crypt_WIDTH || y < 0 || y >= gen_crypt_HEIGHT) {
        return;
    }
    target = y * gen_crypt_WIDTH + x;
    if (cells_[target] != gen_crypt.floor && cells_[target] != gen_crypt.door &&
        cells_[target] != gen_crypt.stairs) {
        return;
    }
    ++turns_;
    for (i = 0; i < object_count_; ++i) {
        if (objects_[i].x != x || objects_[i].y != y) {
            continue;
        }
        if (objects_[i].type == gen_crypt_object_enemy) {
            if (--health_ == 0) {
                ending_ = FALLEN;
            }
            return;
        }
        if (objects_[i].type == gen_crypt_object_item) {
            if (health_ < FULL_HEALTH) {
                ++health_;
            }
            objects_[i].type = GONE;
        }
    }
    hero_ = target;
    if (cells_[hero_] == gen_crypt.stairs) {
        if (floor_ == FLOORS) {
            ending_ = ESCAPED;
        } else {
            ++floor_;
            next_floor_ = true;
        }
    }
}

} // namespace crypt

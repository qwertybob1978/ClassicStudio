/* The rules of Canyon Strike. The terrain table holds 24 rows for each canyon; each further canyon
 * scrolls faster and has a tougher boss. Spawns are placed by canyon and world column. */
#include "world.hpp"

#include "canyon_data.h"

#if TERRAIN_COUNT < 24 || TERRAIN_COUNT % 24 != 0
#error The terrain table needs 24 rows for each canyon
#endif

namespace
{

const int POINTS = 24; /* terrain rows of one canyon */
const int STAGES = TERRAIN_COUNT / POINTS;
const int BOSS_SCROLL = POINTS * 8 - 32;

const signed char WAVE[16] = {0, 5, 9, 12, 14, 12, 9, 5, 0, -5, -9, -12, -14, -12, -9, -5};

int distance(int a, int b)
{
    return a < b ? b - a : a - b;
}

} // namespace

namespace canyon
{

int World::ceiling(int column) const
{
    int k, j;
    if (column < 0) {
        column = 0;
    }
    k = column >> 3;
    j = column & 7;
    if (k >= POINTS - 1) {
        return terrain[stage_ * POINTS + POINTS - 1].ceiling;
    }
    k += stage_ * POINTS;
    return (int)terrain[k].ceiling +
           ((int)terrain[k + 1].ceiling - (int)terrain[k].ceiling) * j / 8;
}

int World::ground(int column) const
{
    int k, j;
    if (column < 0) {
        column = 0;
    }
    k = column >> 3;
    j = column & 7;
    if (k >= POINTS - 1) {
        return terrain[stage_ * POINTS + POINTS - 1].ground;
    }
    k += stage_ * POINTS;
    return (int)terrain[k].ground + ((int)terrain[k + 1].ground - (int)terrain[k].ground) * j / 8;
}

/* True when the playfield pixel lies in rock. */
bool World::rock(int px, int py) const
{
    int column = (int)scroll_ + (px >> 3), row = py >> 3;
    return row < ceiling(column) || row >= ground(column);
}

void World::place()
{
    int i;
    ship_x_ = 24;
    ship_y_ = 72;
    vx_ = 0;
    vy_ = 0;
    for (i = 0; i < ENEMIES; ++i) {
        enemies_[i].on = false;
    }
    for (i = 0; i < SHOTS; ++i) {
        shots_[i].on = false;
    }
    for (i = 0; i < ENEMY_SHOTS; ++i) {
        enemy_shots_[i].on = false;
    }
    invulnerable_ = 90;
}

void World::reset()
{
    stage_ = 0;
    scroll_ = 0;
    frame_ = 0;
    score_ = 0;
    lives_ = tuning[0].lives;
    outcome_ = 0;
    boss_.on = false;
    fire_ = false;
    boss_hp_ = 0;
    phase_ = 0;
    ready_ = 60;
    dirty_ = true;
    place();
}

void World::hurt()
{
    if (invulnerable_) {
        return;
    }
    if (lives_) {
        --lives_;
    }
    if (lives_ == 0) {
        outcome_ = -1;
        return;
    }
    place();
}

void World::spawn()
{
    int i, slot;
    for (i = 0; i < SPAWNS_COUNT; ++i) {
        if (spawns[i].stage != stage_ ||
            (unsigned short)spawns[i].world_col != (unsigned short)(scroll_ + 32)) {
            continue;
        }
        for (slot = 0; slot < ENEMIES && enemies_[slot].on; ++slot) {
        }
        if (slot >= ENEMIES) {
            continue;
        }
        Enemy &enemy = enemies_[slot];
        enemy.on = true;
        enemy.kind = spawns[i].kind;
        enemy.hp = (unsigned char)(spawns[i].kind == DRONE ? 1 : 2);
        enemy.x = 256;
        enemy.base = (short)(spawns[i].row * 8);
        enemy.y = enemy.base;
    }
}

void World::enemy_shoot(int x, int y)
{
    int i;
    for (i = 0; i < ENEMY_SHOTS; ++i) {
        if (enemy_shots_[i].on) {
            continue;
        }
        enemy_shots_[i].on = true;
        enemy_shots_[i].x = (short)x;
        enemy_shots_[i].y = (short)y;
        return;
    }
}

void World::next_stage()
{
    ++stage_;
    scroll_ = 0;
    phase_ = 0;
    ready_ = 60;
    dirty_ = true;
    place();
}

void World::hit_boss(Shot &shot)
{
    if (distance(shot.x + 4, boss_.x + 8) >= 12 || distance(shot.y + 4, boss_.y + 8) >= 12) {
        return;
    }
    shot.on = false;
    if (boss_hp_) {
        --boss_hp_;
    }
    score_ += 10;
    if (boss_hp_ == 0) {
        boss_.on = false;
        score_ += 500;
        if (stage_ + 1 >= STAGES) {
            outcome_ = 1;
        } else {
            next_stage();
        }
    }
}

void World::shots_step()
{
    int i, e;
    if (fire_) {
        for (i = 0; i < SHOTS; ++i) {
            if (shots_[i].on) {
                continue;
            }
            shots_[i].on = true;
            shots_[i].x = (short)(ship_x_ + 14);
            shots_[i].y = ship_y_;
            break;
        }
        fire_ = false;
    }
    for (i = 0; i < SHOTS; ++i) {
        Shot &shot = shots_[i];
        if (!shot.on) {
            continue;
        }
        shot.x = (short)(shot.x + tuning[0].shot_speed);
        if (shot.x > 255 || rock(shot.x + 7, shot.y + 4)) {
            shot.on = false;
            continue;
        }
        for (e = 0; e < ENEMIES; ++e) {
            Enemy &enemy = enemies_[e];
            if (!enemy.on) {
                continue;
            }
            if (distance(shot.x, enemy.x) >= 8 || distance(shot.y, enemy.y) >= 6) {
                continue;
            }
            shot.on = false;
            if (--enemy.hp == 0) {
                enemy.on = false;
                score_ += enemy.kind == DRONE ? 50 : enemy.kind == GUNNER ? 100 : 150;
            }
            break;
        }
        if (shot.on && boss_.on) {
            hit_boss(shot);
        }
    }
}

void World::enemies_step()
{
    int i;
    for (i = 0; i < ENEMIES; ++i) {
        Enemy &enemy = enemies_[i];
        if (!enemy.on) {
            continue;
        }
        enemy.x = (short)(enemy.x - 1);
        if (enemy.x < -8) {
            enemy.on = false;
            continue;
        }
        if (enemy.kind == DRONE) {
            enemy.y = (short)(enemy.base + WAVE[((frame_ >> 1) + i * 4) & 15]);
        } else if (enemy.kind == HUNTER) {
            if (frame_ & 1) {
                if (enemy.y < ship_y_) {
                    ++enemy.y;
                } else if (enemy.y > ship_y_) {
                    --enemy.y;
                }
            }
        } else if (enemy.x < 216 && ((frame_ + i * 17) & 63) == 0) {
            enemy_shoot(enemy.x - 8, enemy.y);
        }
        if (distance(enemy.x + 4, ship_x_ + 8) < 11 && distance(enemy.y + 4, ship_y_ + 4) < 7) {
            enemy.on = false;
            hurt();
            if (outcome_) {
                return;
            }
        }
    }
}

void World::enemy_shots_step()
{
    int i;
    for (i = 0; i < ENEMY_SHOTS; ++i) {
        Shot &shot = enemy_shots_[i];
        if (!shot.on) {
            continue;
        }
        shot.x = (short)(shot.x - 3);
        if (shot.x < -8) {
            shot.on = false;
            continue;
        }
        if (distance(shot.x + 4, ship_x_ + 8) < 10 && distance(shot.y + 4, ship_y_ + 4) < 6) {
            shot.on = false;
            hurt();
            if (outcome_) {
                return;
            }
        }
    }
}

void World::boss_step()
{
    if (boss_.x > 208) {
        boss_.x = (short)(boss_.x - 1);
        return;
    }
    if (boss_direction_) {
        boss_.y = (short)(boss_.y + 1);
        if (boss_.y > 120) {
            boss_direction_ = 0;
        }
    } else {
        boss_.y = (short)(boss_.y - 1);
        if (boss_.y < 16) {
            boss_direction_ = 1;
        }
    }
    if ((frame_ & 31) == 0) {
        enemy_shoot(boss_.x - 8, boss_.y + 4);
    }
    if ((frame_ & 31) == 16) {
        enemy_shoot(boss_.x - 8, boss_.y + 12);
    }
    if (distance(boss_.x + 8, ship_x_ + 8) < 16 && distance(boss_.y + 8, ship_y_ + 4) < 12) {
        hurt();
    }
}

void World::move_ship()
{
    ship_x_ = (short)(ship_x_ + vx_ * tuning[0].ship_speed);
    ship_y_ = (short)(ship_y_ + vy_ * tuning[0].ship_speed);
    if (ship_x_ < 0) {
        ship_x_ = 0;
    }
    if (ship_x_ > 232) {
        ship_x_ = 232;
    }
    if (ship_y_ < 0) {
        ship_y_ = 0;
    }
    if (ship_y_ > 152) {
        ship_y_ = 152;
    }
}

void World::tick()
{
    ++frame_;
    if (outcome_) {
        return;
    }
    if (ready_) {
        --ready_;
        return;
    }
    if (invulnerable_) {
        --invulnerable_;
    }
    move_ship();
    if (!boss_.on && scroll_ < BOSS_SCROLL && ++phase_ + stage_ >= tuning[0].scroll_frames) {
        phase_ = 0;
        ++scroll_;
        dirty_ = true;
        spawn();
    }
    if (!boss_.on && scroll_ >= BOSS_SCROLL && outcome_ == 0 && boss_hp_ == 0) {
        boss_.on = true;
        boss_hp_ = (unsigned char)(tuning[0].boss_hp + stage_ * 6);
        boss_.x = 256;
        boss_.y = 64;
        boss_direction_ = 1;
    }
    if (rock(ship_x_ + 2, ship_y_ + 1) || rock(ship_x_ + 13, ship_y_ + 1) ||
        rock(ship_x_ + 2, ship_y_ + 6) || rock(ship_x_ + 13, ship_y_ + 6)) {
        hurt();
        if (outcome_) {
            return;
        }
    }
    shots_step();
    enemies_step();
    if (outcome_) {
        return;
    }
    enemy_shots_step();
    if (outcome_) {
        return;
    }
    if (boss_.on) {
        boss_step();
    }
}

} // namespace canyon

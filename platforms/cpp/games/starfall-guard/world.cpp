/* The rules of Starfall Guard. A row of the "waves" table is one wave: r0 to r3 are its four rows
 * of eight places ('#' an invader, '2' an armoured one that takes two hits, '.' nobody), drop is
 * how many rows lower it starts, haste speeds up its march and pace is the shortest wait between
 * two bombs in frames. */
#include "world.hpp"

#include "arcade_data.h"

namespace
{

const int FIRST_ROW = 3;
const int LAST_ROW = 19;
const int READY_FRAMES = 60;

} // namespace

namespace starfall
{

unsigned char World::random()
{
    seed_ = seed_ * 1103515245ul + 12345ul;
    return (unsigned char)(seed_ >> 16);
}

int World::delay() const
{
    int d = (int)tuning[0].step_base + alive_count_ / 2 - (int)waves[wave_ - 1].haste;
    return d < 2 ? 2 : d;
}

void World::new_wave()
{
    int i, r;
    const waves_row &wave = waves[wave_ - 1];
    alive_count_ = 0;
    for (r = 0; r < ROWS; ++r) {
        const char *row = r == 0 ? wave.r0 : r == 1 ? wave.r1 : r == 2 ? wave.r2 : wave.r3;
        for (i = 0; i < COLUMNS; ++i) {
            alive_[r][i] = (unsigned char)(row[i] == '#' ? 1 : row[i] == '2' ? 2 : 0);
            if (alive_[r][i]) {
                ++alive_count_;
            }
        }
    }
    for (i = 0; i < SHIELDS * 3; ++i) {
        shield_[i] = 3;
    }
    fx_ = 1;
    fy_ = (unsigned char)(FIRST_ROW + (wave.drop > 4 ? 4 : wave.drop));
    dir_ = 1;
    step_timer_ = (unsigned char)delay();
    shot_.on = 0;
    for (i = 0; i < BOMBS; ++i) {
        bombs_[i].on = 0;
    }
    saucer_.on = 0;
    saucer_timer_ = 400;
    bomb_timer_ = 40;
    cannon_x_ = 124;
    move_ = 0;
    ready_ = READY_FRAMES;
    dirty_ = true;
}

void World::reset()
{
    score_ = 0;
    lives_ = tuning[0].lives;
    wave_ = 1;
    frame_ = 0;
    anim_ = 0;
    burst_.on = 0;
    outcome_ = 0;
    fire_ = false;
    seed_ = 4242ul;
    new_wave();
}

int World::invader_at(int column, int row) const
{
    int dc = column - fx_, dr = row - fy_;
    if (dc < 0 || dr < 0 || (dc & 1) || (dr & 1)) {
        return -1;
    }
    dc >>= 1;
    dr >>= 1;
    if (dc >= COLUMNS || dr >= ROWS || !alive_[dr][dc]) {
        return -1;
    }
    return dr * COLUMNS + dc;
}

/* Shield i covers columns 3 + 8 i to 5 + 8 i of the shield row. */
int World::shield_at(int column, int row) const
{
    int c = column - 3;
    if (row != SHIELD_ROW || c < 0 || (c & 7) > 2 || (c >> 3) >= SHIELDS) {
        return -1;
    }
    return (c >> 3) * 3 + (c & 7);
}

void World::burst_at(int x, int y)
{
    burst_.x = (short)x;
    burst_.y = (short)y;
    burst_.on = 8;
}

void World::march()
{
    int r, c, lowest = 0;
    int min_col = 99, max_col = -1;
    anim_ ^= 1;
    for (r = 0; r < ROWS; ++r) {
        for (c = 0; c < COLUMNS; ++c) {
            if (!alive_[r][c]) {
                continue;
            }
            if (c < min_col) {
                min_col = c;
            }
            if (c > max_col) {
                max_col = c;
            }
            lowest = r;
        }
    }
    if (max_col < 0) {
        return;
    }
    if (dir_ > 0 && fx_ + 2 * max_col >= 30) {
        ++fy_;
        dir_ = -1;
    } else if (dir_ < 0 && fx_ + 2 * min_col <= 1) {
        ++fy_;
        dir_ = 1;
    } else {
        fx_ = (unsigned char)(fx_ + dir_);
    }
    /* Invaders trample the shields they pass; reaching the cannon row ends the game. */
    for (r = 0; r < ROWS; ++r) {
        if (fy_ + 2 * r != SHIELD_ROW) {
            continue;
        }
        for (c = 0; c < COLUMNS; ++c) {
            int s;
            if (!alive_[r][c]) {
                continue;
            }
            s = shield_at(fx_ + 2 * c, SHIELD_ROW);
            if (s >= 0) {
                shield_[s] = 0;
            }
        }
    }
    if (fy_ + 2 * lowest >= LAST_ROW) {
        outcome_ = -1;
    }
    dirty_ = true;
}

void World::hit_cannon()
{
    int i;
    if (lives_) {
        --lives_;
    }
    burst_at(cannon_x_, CANNON_Y);
    if (lives_ == 0) {
        outcome_ = -1;
        return;
    }
    shot_.on = 0;
    for (i = 0; i < BOMBS; ++i) {
        bombs_[i].on = 0;
    }
    ready_ = READY_FRAMES;
}

void World::move_shot()
{
    int column, row, index;
    shot_.y = (short)(shot_.y - tuning[0].shot_speed);
    if (shot_.y < 8) {
        shot_.on = 0;
        return;
    }
    column = (shot_.x + 4) >> 3;
    row = (shot_.y + 1) >> 3;
    index = invader_at(column, row);
    if (index >= 0) {
        if (--alive_[index / COLUMNS][index % COLUMNS]) {
            /* The armour is gone: the invader marches on. */
            burst_at(column * 8, row * 8);
            shot_.on = 0;
            return;
        }
        --alive_count_;
        score_ += (index / COLUMNS) == 0 ? 30 : (index / COLUMNS) < 3 ? 20 : 10;
        burst_at(column * 8, row * 8);
        shot_.on = 0;
        dirty_ = true;
        return;
    }
    index = shield_at(column, row);
    if (index >= 0 && shield_[index]) {
        --shield_[index];
        shot_.on = 0;
        dirty_ = true;
        return;
    }
    if (saucer_.on && row == SAUCER_ROW && shot_.x + 4 >= saucer_.x &&
        shot_.x + 4 < saucer_.x + 16) {
        score_ += 50 + 50 * (random() & 3);
        burst_at(saucer_.x, SAUCER_ROW * 8);
        saucer_.on = 0;
        shot_.on = 0;
    }
}

void World::drop_bomb()
{
    int slot = 0, c, r, tries;
    int low = -1;
    while (slot < BOMBS && slot < tuning[0].bomb_limit && bombs_[slot].on) {
        ++slot;
    }
    if (slot >= BOMBS || slot >= tuning[0].bomb_limit) {
        return;
    }
    for (tries = 0; tries < 8 && low < 0; ++tries) {
        c = random() % COLUMNS;
        for (r = ROWS; r > 0; --r) {
            if (alive_[r - 1][c]) {
                low = r - 1;
                break;
            }
        }
        if (low >= 0) {
            bombs_[slot].x = (short)((fx_ + 2 * c) * 8);
            bombs_[slot].y = (short)((fy_ + 2 * low + 1) * 8);
            bombs_[slot].on = 1;
        }
    }
}

void World::move_bomb(Object &bomb)
{
    int index;
    bomb.y = (short)(bomb.y + tuning[0].bomb_speed);
    index = shield_at((bomb.x + 3) >> 3, (bomb.y + 7) >> 3);
    if (index >= 0 && shield_[index]) {
        --shield_[index];
        bomb.on = 0;
        dirty_ = true;
        return;
    }
    if (bomb.y + 7 >= CANNON_Y && bomb.y < CANNON_Y + 8) {
        int dx = bomb.x - cannon_x_;
        if (dx < 0) {
            dx = -dx;
        }
        if (dx < 7) {
            bomb.on = 0;
            hit_cannon();
            return;
        }
    }
    if (bomb.y >= CANNON_Y + 8) {
        bomb.on = 0;
    }
}

void World::tick()
{
    int i;
    ++frame_;
    if (burst_.on) {
        --burst_.on;
    }
    if (outcome_) {
        return;
    }
    cannon_x_ = (short)(cannon_x_ + move_ * tuning[0].cannon_speed);
    if (cannon_x_ < 8) {
        cannon_x_ = 8;
    }
    if (cannon_x_ > 240) {
        cannon_x_ = 240;
    }
    if (ready_) {
        --ready_;
        fire_ = false;
        return;
    }
    if (fire_ && !shot_.on) {
        shot_.on = 1;
        shot_.x = cannon_x_;
        shot_.y = CANNON_Y - 4;
    }
    fire_ = false;
    if (shot_.on) {
        move_shot();
    }
    if (--step_timer_ == 0) {
        march();
        step_timer_ = (unsigned char)delay();
    }
    if (outcome_) {
        return;
    }
    if (bomb_timer_) {
        --bomb_timer_;
    } else {
        drop_bomb();
        bomb_timer_ = (unsigned char)(random() % 24 + waves[wave_ - 1].pace);
    }
    for (i = 0; i < BOMBS; ++i) {
        if (bombs_[i].on) {
            move_bomb(bombs_[i]);
        }
    }
    if (saucer_.on) {
        saucer_.x = (short)(saucer_.x + 1);
        if (saucer_.x > 256) {
            saucer_.on = 0;
        }
    } else if (saucer_timer_) {
        --saucer_timer_;
    } else if (alive_count_ > 6) {
        saucer_.on = 1;
        saucer_.x = -16;
        saucer_timer_ = 500;
    }
    if (alive_count_ == 0) {
        score_ += 100;
        if (wave_ >= WAVES_COUNT) {
            outcome_ = 1;
            dirty_ = true;
            return;
        }
        ++wave_;
        new_wave();
    }
}

} // namespace starfall

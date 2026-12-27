/* The rules of Bellroot Caravan. */
#include "caravan.hpp"

#include <string.h>

#include "atlas.hpp"
#include "expedition_data.h"
#include "expedition_story.h"

namespace atlas = expedition::atlas;
using expedition::greater;

namespace bellroot
{

const char *hero_name(int hero)
{
    return party[hero].name;
}

const char *enemy_name(int foe)
{
    return enemies[foe].name;
}

void Caravan::start()
{
    begin();
    level_ = experience_ = tonics_ = quest_ = kills_ = map_ = 0;
    last_x_ = last_y_ = foe_health_ = active_ = skill_ = 0;
    memset(cleared_, 0, sizeof cleared_);
    seed_ = 41;
    heal_party();
    x_ = y_ = 1;
    foe_ = -1;
    coins_ = shop[0].purse;
    notice_ = "Find the bell keeper (E).";
}

bool Caravan::cleared(int x, int y) const
{
    return cleared_[map_][y * atlas::width(map_) + x] != 0;
}

void Caravan::heal_party()
{
    int i;
    for (i = 0; i < PARTY_SIZE; ++i) {
        health_[i] = party[i].hp + levels[level_].health;
    }
}

void Caravan::enemy_attack()
{
    int victim, damage, i;
    victim = (int)(expedition::random16(seed_) % PARTY_SIZE);
    for (i = 0; i < PARTY_SIZE && health_[victim] == 0; ++i) {
        victim = (victim + 1) % PARTY_SIZE;
    }
    damage = greater(1, enemies[foe_].attack - party[victim].defence - levels[level_].power);
    health_[victim] = greater(0, health_[victim] - damage);
    if (health_[0] + health_[1] + health_[2] == 0) {
        end(expedition::LOSE);
    }
    play(expedition::CUE_HIT);
}

void Caravan::next_active()
{
    while (!health_[active_]) {
        active_ = (active_ + 1) % PARTY_SIZE;
    }
}

void Caravan::finish_battle()
{
    if (foe_ == ENEMIES_warden) {
        end(expedition::WIN);
        return;
    }
    cleared_[map_][y_ * atlas::width(map_) + x_] = 1;
    experience_ += enemies[foe_].xp;
    coins_ += enemies[foe_].coins;
    if (coins_ > 999) {
        coins_ = 999;
    }
    ++kills_;
    foe_ = -1;
    notice_ = "The road clears. Spoils gained.";
    if (level_ + 1 < LEVELS_COUNT && experience_ >= levels[level_ + 1].xp) {
        ++level_;
        heal_party();
        notice_ = "Level up! The party recovers.";
        play(expedition::CUE_PICKUP);
    }
    if (quest_ == 1 && kills_ >= 2) {
        quest_ = 2;
        notice_ = bell_story_hot_use[2];
    }
}

void Caravan::fight(unsigned input)
{
    int damage;
    if (CMS_HAS(input, flee) && foe_ != ENEMIES_warden) {
        x_ = last_x_;
        y_ = last_y_;
        foe_ = -1;
        notice_ = "The caravan retreats.";
        play(expedition::CUE_UI);
        return;
    }
    if (CMS_HAS(input, flee) || (CMS_HAS(input, item) && tonics_)) {
        /* No escape from the warden; a tonic costs the turn. */
        if (!CMS_HAS(input, flee)) {
            --tonics_;
            heal_party();
        }
        enemy_attack();
        if (ending() < 0) {
            next_active();
        }
        return;
    }
    if (CMS_HAS(input, select)) {
        active_ = (active_ + 1) % PARTY_SIZE;
        play(expedition::CUE_UI);
        return;
    }
    if ((!CMS_HAS(input, act) && !CMS_HAS(input, skill)) || !health_[active_]) {
        return;
    }
    if (enemies[foe_].speed > party[active_].speed) {
        enemy_attack();
    }
    if (ending() >= 0) {
        return;
    }
    if (health_[active_]) {
        damage = party[active_].attack + levels[level_].power;
        if (CMS_HAS(input, skill) && skill_ > 0) {
            --skill_;
            damage += party[active_].skill;
        }
        foe_health_ -= greater(1, damage - enemies[foe_].defence);
        play(expedition::CUE_HIT);
    }
    if (foe_health_ <= 0) {
        finish_battle();
    } else if (enemies[foe_].speed <= party[active_].speed) {
        enemy_attack();
    }
    if (foe_ >= 0 && ending() < 0) {
        next_active();
    }
}

void Caravan::interact(int id)
{
    if (id == 3) {
        if (quest_ == 0) {
            quest_ = 1;
        }
        notice_ = bell_story_hot_use[quest_ - 1];
        play(expedition::CUE_UI);
    } else if (id == 4) {
        if (coins_ >= shop[0].price && tonics_ < 9) {
            coins_ -= shop[0].price;
            ++tonics_;
            notice_ = "Tonic packed. I uses one.";
            play(expedition::CUE_PICKUP);
        } else {
            notice_ = "Shop: purse low or pack full.";
        }
    } else if (id == 5 && map_ < atlas::maps() - 1) {
        /* The roads are the maps in walking order; the last is the cistern. */
        if (quest_ < (map_ ? 2 : 1)) {
            notice_ = "Finish the keeper's errand.";
            return;
        }
        ++map_;
        x_ = y_ = 1;
        notice_ = map_ == atlas::maps() - 1 ? "Cistern: find the Root Warden."
                  : map_ == 1               ? "Moor: clear two briar knots."
                                            : "Fen: the old road winds on.";
        play(expedition::CUE_UI);
    }
}

bool Caravan::walk(unsigned input)
{
    int d, nx, ny, id;
    d = CMS_DIRECTION(input);
    if (d < 0) {
        return true;
    }
    nx = x_ + atlas::STEP_X[d];
    ny = y_ + atlas::STEP_Y[d];
    id = atlas::terrain(map_, nx, ny);
    if (id == atlas::WALL) {
        return false;
    }
    last_x_ = x_;
    last_y_ = y_;
    x_ = nx;
    y_ = ny;
    if ((id == 6 || id == 7) && !cleared(x_, y_)) {
        foe_ = id == 7 ? ENEMIES_warden : (x_ + y_ + map_) % 3;
        foe_health_ = enemies[foe_].hp;
        skill_ = 2;
        active_ = 0;
        while (!health_[active_]) {
            ++active_;
        }
        play(expedition::CUE_ALARM);
    }
    return true;
}

bool Caravan::step(unsigned input, unsigned)
{
    if (!input) {
        return false;
    }
    if (foe_ >= 0) {
        fight(input);
        return true;
    }
    if (CMS_HAS(input, item) && tonics_) {
        --tonics_;
        heal_party();
        notice_ = "Party restored.";
        play(expedition::CUE_PICKUP);
    }
    if (CMS_HAS(input, flee) && map_ && x_ == 1 && y_ == 1) {
        --map_;
        x_ = y_ = 1;
        notice_ = "Back along the bell road.";
    }
    if (CMS_HAS(input, act)) {
        interact(atlas::terrain(map_, x_, y_));
    }
    return walk(input);
}

} // namespace bellroot

/* Mars Conquest: the Syndicate. It pays the same costs and build times as the player. It keeps its
 * base and harvesters up, gathers an army, sends it out in waves, answers attacks on its own units,
 * pulls damaged units back and moves on to the next target. */
#include "world.hpp"

namespace mars
{

bool World::ai_site(unsigned char type)
{
    unsigned char dx, dy, i;
    int x, y;
    for (i = 0; i < MARS_CAP; ++i) {
        const Actor &a = actors_[i];
        if (!a.hp || a.team != 1 || !mars_stats[a.type].structure) {
            continue;
        }
        for (dy = 0; dy < 6; ++dy) {
            for (dx = 0; dx < 6; ++dx) {
                x = static_cast<int>(a.x) + dx - 2;
                y = static_cast<int>(a.y) + dy - 2;
                if (x >= 0 && y >= 0 && x < size_ && y < size_ &&
                    produce(1, type, static_cast<unsigned char>(x),
                            static_cast<unsigned char>(y))) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool World::ai_soldier(const Actor &a)
{
    return a.hp && a.team == 1 && mars_stats[a.type].damage && mars_stats[a.type].speed;
}

bool World::ai_hurt(const Actor &a) const
{
    return 100UL * a.hp < static_cast<unsigned long>(enemy_->retreat) * mars_stats[a.type].hp;
}

void World::ai_attack(Actor &a, unsigned int at)
{
    a.order = ATTACK;
    a.goal = static_cast<unsigned short>(at);
    go(a, at);
}

/* Soldiers waiting at home for orders. */
bool World::ai_ready(const Actor &a) const
{
    return ai_soldier(a) && a.order == IDLE && !ai_hurt(a);
}

void World::ai_build()
{
    const Side &side = sides_[1];
    unsigned char type, i, army;
    if (side.queue.type != NONE) {
        return;
    }
    if (side.power < 0 && ai_site(MARS_SOLAR)) {
        return;
    }
    for (i = 0; i < 7; ++i) {
        type = enemy_->order[i];
        if (type == NONE) {
            break;
        }
        /* Also rebuilds what was lost. It saves up for the next building instead of spending on
         * soldiers. */
        if (!side.owned[type] && available(1, type)) {
            if (side.credits < mars_stats[type].cost) {
                break;
            }
            if (ai_site(type)) {
                return;
            }
        }
    }
    type = static_cast<unsigned char>(available(1, MARS_DRILL_RIG) ? MARS_DRILL_RIG : MARS_FOSSOR);
    army = static_cast<unsigned char>(
        side.owned[MARS_FOSSOR] +
        (available(1, MARS_DRILL_RIG) ? side.owned[MARS_DRILL_RIG] : 0));
    if (army < enemy_->harvesters && produce(1, type, 0, 0)) {
        return;
    }
    army = 0;
    for (i = 0; i < MARS_CAP; ++i) {
        if (ai_soldier(actors_[i])) {
            ++army;
        }
    }
    if (army >= MARS_CAP / 3) {
        return;
    }
    type = enemy_->wave[(rng_ >> 8) & 3];
    if (type == NONE || !available(1, type)) {
        type = enemy_->wave[0];
    }
    produce(1, type, 0, 0);
}

void World::ai_tick()
{
    unsigned char i, limit, ready, target;

    if (ticks_ >= due_) {
        limit = static_cast<unsigned char>(enemy_->size + wave_ * enemy_->growth);
        if (limit > MARS_CAP / 3) {
            limit = MARS_CAP / 3;
        }
        ready = 0;
        for (i = 0; i < MARS_CAP; ++i) {
            if (ai_ready(actors_[i])) {
                ++ready;
            }
        }
        /* The first wave leaves on time; later ones gather most of their number first, but not for
         * ever. */
        if (!wave_ || ready * 3 >= limit * 2 || ticks_ >= due_ + enemy_->interval / 2) {
            ++wave_;
            due_ = static_cast<unsigned short>(ticks_ + enemy_->interval);
            call_ = limit;
        }
    }

    /* Call the wave. The landing beacon is public, so it knows where the player landed. */
    i = static_cast<unsigned char>(ticks_ % MARS_CAP);
    Actor &a = actors_[i];
    if (call_) {
        for (i = 0; i < MARS_CAP && call_; ++i) {
            if (ai_ready(actors_[i])) {
                ai_attack(actors_[i], enemy_goal_);
                --call_;
            }
        }
        call_ = 0;
    } else if (ai_soldier(a)) {
        if (ai_hurt(a)) {
            if (a.order != MOVE && gap(cell(a.x, a.y), heads_[1]) > 3) {
                a.order = MOVE;
                a.goal = static_cast<unsigned short>(NO_CELL);
                a.target = NONE;
                go(a, cell(actors_[heads_[1]].x, actors_[heads_[1]].y));
            }
        } else if (a.order == ATTACK && a.dest == NO_CELL && a.target == NONE) {
            /* The objective is cleared: look for the next thing to destroy. */
            target = closest(a, NONE, 0);
            if (target != NONE) {
                ai_attack(a, cell(actors_[target].x, actors_[target].y));
            }
        }
    }

    /* Someone is shooting at Syndicate property: everyone waiting at home goes there. */
    if (threat_ != NO_CELL && ticks_ % 16 == 0) {
        for (i = 0; i < MARS_CAP; ++i) {
            if (ai_ready(actors_[i]) &&
                distance(cell(actors_[i].x, actors_[i].y), threat_) < 20) {
                ai_attack(actors_[i], threat_);
            }
        }
        threat_ = static_cast<unsigned short>(NO_CELL);
    }

    if (ticks_ % 10 == 0) {
        ai_build();
    }
}

} // namespace mars

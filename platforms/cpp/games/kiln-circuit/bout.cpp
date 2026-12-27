/* The rules of Kiln Circuit. The animation tables of the assets give the poses, their boxes and
 * what a blow does. */
#include "bout.hpp"

#include <string.h>

#include "expedition_data.h"
/* The generated table of moves is empty and written as { 0 }. */
#if defined(__GNUC__) && __GNUC__ >= 4
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "expedition_fight.h"

using expedition::greater;

namespace kiln
{

namespace
{

const RIG_Frame &pose(const Fighter &fighter)
{
    return rig_frames[rig_states[fighter.state].first_frame + fighter.frame];
}

void take_pose(Fighter &fighter, int state)
{
    fighter.state = state;
    fighter.frame = 0;
    fighter.ticks = 0;
    fighter.hit = 0;
}

/* The left edge of a box of a pose; the second fighter is mirrored. */
int box_left(const Fighter &fighter, int index, const RIG_Frame &frame, const RIG_Box &box)
{
    int offset = frame.off_x + box.x;
    return fighter.x + (index ? 8 - offset - box.w : offset);
}

/* What the fighter's pose strikes on the other one, or null. */
const RIG_Attack *contact(const Fighter *fighters, int i)
{
    const RIG_Frame &mine = pose(fighters[i]);
    const RIG_Frame &theirs = pose(fighters[1 - i]);
    int j, k;
    if (fighters[i].hit || fighters[i].stun || mine.attack == 255) {
        return 0;
    }
    for (j = 0; j < mine.box_count; ++j) {
        const RIG_Box &hit = rig_boxes[mine.first_box + j];
        if (hit.kind != 1) {
            continue;
        }
        for (k = 0; k < theirs.box_count; ++k) {
            const RIG_Box &hurt = rig_boxes[theirs.first_box + k];
            int ax = box_left(fighters[i], i, mine, hit);
            int bx = box_left(fighters[1 - i], 1 - i, theirs, hurt);
            int ay = mine.off_y + hit.y;
            int by = theirs.off_y + hurt.y;
            if (hurt.kind == 0 && ax < bx + hurt.w && bx < ax + hit.w && ay < by + hurt.h &&
                by < ay + hit.h) {
                return &rig_attacks[mine.attack];
            }
        }
    }
    return 0;
}

} // namespace

const char *competitor_name(int fighter)
{
    return competitors[fighter].name;
}

int full_health(int fighter)
{
    return competitors[fighter].hp;
}

const char *opponent_name(int difficulty)
{
    return opponents[difficulty].name;
}

void Bout::start()
{
    begin();
    memset(fighters_, 0, sizeof fighters_);
    seed_ = 261;
    tick_ = 0;
    started_ = false;
    result_ = 0;
    difficulty_ = cfg_controls_values[cfg_controls_setting_difficulty];
    versus_ = cfg_controls_values[cfg_controls_setting_opponent] != 0;
    round_start();
}

void Bout::round_start()
{
    int i;
    for (i = 0; i < 2; ++i) {
        fighters_[i].x = i ? 44 : 16;
        fighters_[i].hp = competitors[i].hp;
        fighters_[i].stun = 0;
        fighters_[i].guard = 0;
        fighters_[i].special = 2;
        take_pose(fighters_[i], RIG_STATE_IDLE);
    }
    clock_ = 900;
    pause_ = 0;
}

int Bout::sprite(int fighter) const
{
    return pose(fighters_[fighter]).sprite_frame;
}

int Bout::offset_x(int fighter) const
{
    return pose(fighters_[fighter]).off_x;
}

int Bout::offset_y(int fighter) const
{
    return pose(fighters_[fighter]).off_y;
}

/* What the computer presses this frame. */
unsigned Bout::computer()
{
    int distance, choice;
    unsigned short roll;
    if (tick_ % opponents[difficulty_].cadence) {
        return 0;
    }
    roll = expedition::random16(seed_);
    distance = fighters_[1].x - fighters_[0].x;
    /* The champion and the master also answer a blow they can see coming. */
    if (difficulty_ >= 3 && distance <= 9 && fighters_[0].state != RIG_STATE_IDLE &&
        fighters_[0].state != RIG_STATE_BLOCK && !fighters_[0].hit &&
        roll % 100U < opponents[difficulty_].guard) {
        return 1U << cfg_controls_action_block;
    }
    if (distance > 8) {
        return 1U << cfg_controls_action_left;
    }
    if (roll % 100U < opponents[difficulty_].guard) {
        return 1U << cfg_controls_action_block;
    }
    choice = (int)(roll % 3U);
    if (choice == 0 && fighters_[1].special) {
        return 1U << cfg_controls_action_special;
    }
    if (choice == 1 || distance > 7) {
        return 1U << cfg_controls_action_kick;
    }
    return 1U << cfg_controls_action_act;
}

void Bout::command(int i, unsigned input)
{
    Fighter &f = fighters_[i];
    int move = -1;
    if (f.stun) {
        --f.stun;
        return;
    }
    if (f.state != RIG_STATE_IDLE) {
        return;
    }
    if (CMS_HAS(input, left) && f.x > 3 && (i == 0 || f.x > fighters_[0].x + 5)) {
        --f.x;
    }
    if (CMS_HAS(input, right) && f.x < 57 && (i == 1 || f.x + 5 < fighters_[1].x)) {
        ++f.x;
    }
    if (CMS_HAS(input, block)) {
        f.guard = moves[MOVES_block].guard;
        take_pose(f, RIG_STATE_BLOCK);
        return;
    }
    if (CMS_HAS(input, act)) {
        move = MOVES_punch;
    }
    if (CMS_HAS(input, kick)) {
        move = MOVES_kick;
    }
    if (CMS_HAS(input, special) && f.special) {
        --f.special;
        move = MOVES_special;
    }
    if (move >= 0) {
        f.guard = 0;
        take_pose(f, moves[move].state);
    }
}

/* The blows of this frame. Both contacts are sampled before either fighter is put in stun. */
void Bout::blows()
{
    const RIG_Attack *attacks[2];
    int i, j;
    attacks[0] = contact(fighters_, 0);
    attacks[1] = contact(fighters_, 1);
    if (attacks[0] && attacks[1]) {
        fighters_[0].hp = greater(0, fighters_[0].hp - attacks[1]->damage);
        fighters_[1].hp = greater(0, fighters_[1].hp - attacks[0]->damage);
        fighters_[0].hit = fighters_[1].hit = 1;
        play(expedition::CUE_HIT);
        return;
    }
    for (i = 0; i < 2; ++i) {
        Fighter &target = fighters_[1 - i];
        int bonus = 0;
        if (!attacks[i]) {
            continue;
        }
        for (j = 0; j < MOVES_COUNT; ++j) {
            if (moves[j].state == fighters_[i].state) {
                bonus = moves[j].power;
            }
        }
        fighters_[i].hit = 1;
        target.hp = greater(0, target.hp - greater(1, attacks[i]->damage + bonus - target.guard));
        if (!target.guard) {
            target.stun = attacks[i]->hit_stun;
            take_pose(target, RIG_STATE_IDLE);
        }
        play(expedition::CUE_HIT);
    }
}

void Bout::advance(Fighter &f)
{
    if (++f.ticks < pose(f).duration) {
        return;
    }
    f.ticks = 0;
    if (++f.frame >= rig_states[f.state].frame_count) {
        f.guard = 0;
        take_pose(f, rig_states[f.state].loop ? f.state : RIG_STATE_IDLE);
    }
}

/* The title of the bout: who fights and how hard the computer is. */
void Bout::choose(unsigned input)
{
    if (CMS_HAS(input, mode)) {
        versus_ = !versus_;
        play(expedition::CUE_UI);
    }
    if (CMS_HAS(input, harder)) {
        difficulty_ = (difficulty_ + 1) % OPPONENTS_COUNT;
        play(expedition::CUE_UI);
    }
    if (CMS_HAS(input, act)) {
        started_ = true;
        play(expedition::CUE_UI);
    }
}

void Bout::end_round()
{
    if (fighters_[0].hp == fighters_[1].hp) {
        result_ = "Even heat. Replay the round.";
    } else {
        int winner = fighters_[0].hp > fighters_[1].hp ? 0 : 1;
        result_ = winner ? "Basalt takes the heat." : "Ochre takes the heat.";
        if (++fighters_[winner].rounds == 2) {
            end(winner ? expedition::LOSE : expedition::WIN);
        }
    }
    pause_ = 35;
    play(expedition::CUE_UI);
}

bool Bout::step(unsigned input, unsigned second)
{
    Fighter before[2];
    int sprite0, sprite1, seconds;
    if (CMS_HAS(second, quit)) {
        quit();
        return true;
    }
    if (!started_) {
        input |= second & ((1U << cfg_controls_action_mode) | (1U << cfg_controls_action_harder));
        choose(input);
        return input != 0;
    }
    if (pause_) {
        if (--pause_ == 0) {
            round_start();
            play(expedition::CUE_PICKUP);
        }
        return pause_ == 0;
    }
    before[0] = fighters_[0];
    before[1] = fighters_[1];
    sprite0 = sprite(0);
    sprite1 = sprite(1);
    seconds = seconds_left();
    ++tick_;
    command(0, input);
    command(1, versus_ ? second : computer());
    blows();
    advance(fighters_[0]);
    advance(fighters_[1]);
    if (--clock_ == 120) {
        play(expedition::CUE_ALARM);
    }
    if (!fighters_[0].hp || !fighters_[1].hp || !clock_) {
        end_round();
    }
    return pause_ || before[0].x != fighters_[0].x || before[1].x != fighters_[1].x ||
           before[0].hp != fighters_[0].hp || before[1].hp != fighters_[1].hp ||
           sprite0 != sprite(0) || sprite1 != sprite(1) || seconds != seconds_left();
}

} // namespace kiln

#include "reels.hpp"
#include "reels_data.h"

#if STRIPS_COUNT < 4 || SYMBOLS_COUNT < 2 || SYMBOLS_COUNT > 8
#error Lucky Reels needs 4 or more reel stops and 2 to 8 symbols in reels.cmdata
#endif

namespace reels
{

int symbol_count()
{
    return SYMBOLS_COUNT;
}

const char *symbol_name(int symbol)
{
    return symbols[symbol].name;
}

const char *symbol_letter(int symbol)
{
    return symbols[symbol].letter;
}

int pay_count()
{
    return PAYS_COUNT;
}

Pay pay(int index)
{
    Pay result;
    result.symbol = pays[index].symbol;
    result.three = pays[index].three;
    result.two = pays[index].two;
    result.one = pays[index].one;
    return result;
}

Tuning tuning()
{
    Tuning result;
    result.start_credits = ::tuning[0].start_credits;
    result.bet_min = ::tuning[0].bet_min;
    result.target = ::tuning[0].target;
    result.spin_frames = ::tuning[0].spin_frames;
    result.hold_enabled = ::tuning[0].hold_enabled != 0;
    return result;
}

static int stop_symbol(int reel, int stop)
{
    stop %= STRIPS_COUNT;
    return reel == 0 ? strips[stop].reel1 : reel == 1 ? strips[stop].reel2 : strips[stop].reel3;
}

int Machine::shown(int reel, int row) const
{
    return stop_symbol(reel, (stop_[reel] + STRIPS_COUNT + row) % STRIPS_COUNT);
}

unsigned Machine::multiplier(const int *line, int &kind)
{
    int i = 0;
    int found = 0;
    for (i = 0; i < PAYS_COUNT; ++i) {
        if (pays[i].symbol == line[0]) {
            found = i;
            break;
        }
    }
    kind = 0;
    if (line[0] == line[1] && line[1] == line[2]) {
        kind = 3;
        return pays[found].three;
    }
    if (line[0] == line[1] && pays[found].two) {
        kind = 2;
        return pays[found].two;
    }
    if (pays[found].one) {
        kind = 1;
        return pays[found].one;
    }
    return 0;
}

void Machine::clamp_bet()
{
    if (bet_ > credits_) {
        bet_ = credits_;
    }
    if (bet_ > ::tuning[0].bet_max) {
        bet_ = ::tuning[0].bet_max;
    }
    if (bet_ < ::tuning[0].bet_min) {
        bet_ = ::tuning[0].bet_min;
    }
}

void Machine::new_session(unsigned long seed)
{
    int i;
    rng_.seed(seed + ::tuning[0].seed);
    credits_ = ::tuning[0].start_credits;
    bet_ = ::tuning[0].bet_min;
    ending_ = RUNNING;
    spins_ = 0;
    last_stake_ = 0;
    last_win_ = 0;
    win_kind_ = 0;
    win_symbol_ = 255;
    hold_spent_ = 0;
    for (i = 0; i < REELS; ++i) {
        held_[i] = 0;
        stop_[i] = (unsigned char)(i * 3);
    }
}

bool Machine::change_bet(int delta)
{
    if (held_[0] || held_[1] || held_[2]) {
        return false;
    }
    bet_ += delta;
    clamp_bet();
    return true;
}

bool Machine::toggle_hold(int reel)
{
    if (ending_ != RUNNING || reel < 0 || reel >= REELS || hold_spent_ ||
        !::tuning[0].hold_enabled || spins_ == 0 || last_win_ > 0) {
        return false;
    }
    unsigned char on = (unsigned char)!held_[reel];
    for (int i = 0; i < REELS; ++i) {
        held_[i] = 0;
    }
    held_[reel] = on;
    if (on) {
        bet_ = last_stake_;
        clamp_bet();
    }
    return true;
}

bool Machine::spin()
{
    int i;
    int line[REELS];
    unsigned char any_held = 0;
    if (ending_ != RUNNING || credits_ < bet_ || bet_ < ::tuning[0].bet_min) {
        return false;
    }
    last_stake_ = bet_;
    credits_ -= bet_;
    for (i = 0; i < REELS; ++i) {
        if (held_[i] && !hold_spent_) {
            any_held = 1;
        } else {
            stop_[i] = (unsigned char)rng_.below(STRIPS_COUNT);
        }
        held_[i] = 0;
    }
    hold_spent_ = any_held;
    for (i = 0; i < REELS; ++i) {
        line[i] = shown(i, 0);
    }
    last_win_ = (long)multiplier(line, win_kind_) * bet_;
    win_symbol_ = win_kind_ ? line[0] : 255;
    credits_ += last_win_;
    ++spins_;
    if (credits_ >= (long)::tuning[0].target) {
        ending_ = JACKPOT;
    } else if (credits_ < ::tuning[0].bet_min) {
        ending_ = BROKE;
    } else {
        clamp_bet();
    }
    return true;
}

} // namespace reels

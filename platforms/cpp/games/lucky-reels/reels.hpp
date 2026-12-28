#ifndef CMS_CPP_REELS_HPP
#define CMS_CPP_REELS_HPP

/* Lucky Reels, the rules: a three-reel slot machine with one pay line. The symbols, the stops of
 * each reel, the pay table and the stakes come from reels.cmdata (reels_data.h); a seed always
 * gives the same spins. Hold one reel for the next spin, only after a
 * spin that paid nothing, never twice in a row, at the stake of the spin before. Reach the target to
 * win, run out of credits to lose. No constructor: call new_session() first. */

#include "table_rng.hpp"

namespace reels
{

const int REELS = 3;

int symbol_count();
const char *symbol_name(int symbol);
const char *symbol_letter(int symbol);

struct Pay {
    int symbol;
    unsigned three, two, one;
};
int pay_count();
Pay pay(int index);

/** The stakes of the machine. */
struct Tuning {
    unsigned start_credits, bet_min, target, spin_frames;
    bool hold_enabled;
};
Tuning tuning();

enum Ending { RUNNING, JACKPOT, BROKE };

class Machine
{
  public:
    void new_session(unsigned long seed);
    /** False when a reel is held: the bet is fixed then. */
    bool change_bet(int delta);
    /** Holds or frees a reel (one at most: another one moves the hold). False when not allowed now. */
    bool toggle_hold(int reel);
    /** Pays the bet, turns the reels that are not held and pays the line. False when it cannot. */
    bool spin();
    /** Credits won per credit bet for a pay line; kind receives 3, 2 or 1 for what paid, else 0. */
    static unsigned multiplier(const int *line, int &kind);

    /** The symbol on a row of a reel: -1 above the pay line, 0 on it, 1 below. */
    int shown(int reel, int row) const;
    bool held(int reel) const
    {
        return held_[reel] != 0;
    }
    /** True when a reel was held in the last spin: none can be held for this one. */
    bool hold_spent() const
    {
        return hold_spent_ != 0;
    }
    long credits() const
    {
        return credits_;
    }
    long bet() const
    {
        return bet_;
    }
    long last_win() const
    {
        return last_win_;
    }
    unsigned spins() const
    {
        return spins_;
    }
    /** 0 nothing paid, else how many symbols did. */
    int win_kind() const
    {
        return win_kind_;
    }
    int win_symbol() const
    {
        return win_symbol_;
    }
    Ending ending() const
    {
        return ending_;
    }

  private:
    void clamp_bet();

    table::Rng rng_;
    long credits_;
    long bet_;
    long last_stake_;
    long last_win_;
    unsigned spins_;
    unsigned char stop_[REELS]; /* the stop on the pay line of every reel */
    unsigned char held_[REELS];
    unsigned char hold_spent_;
    int win_kind_;
    int win_symbol_;
    Ending ending_;
};

} // namespace reels

#endif

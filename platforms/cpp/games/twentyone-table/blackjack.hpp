#ifndef CMS_CPP_BLACKJACK_HPP
#define CMS_CPP_BLACKJACK_HPP

/* Twenty-One Table, the rules: the public-domain game of Twenty-One (Blackjack) with a chip
 * bankroll. The deck, the stakes and the pay of a natural come from twentyone.cmrules
 * (twentyone_rules.h); a seed always deals the same cards. The dealer stands on the rules' total.
 *
 * No constructor: the program keeps the table in static memory. Call new_session() first. */

#include "table_rng.hpp"

namespace blackjack
{

const int RANKS = 13;
const int MAX_HAND = 12;

enum Seat { PLAYER, DEALER };
enum Phase { BETTING, PLAYING, ROUND_OVER, SESSION_OVER };
enum Outcome { UNDECIDED, WIN, LOSE, PUSH, NATURAL, BUST, DEALER_BUST };
enum Ending { RUNNING, GOAL_REACHED, BROKE };

const char *rank_name(int card);
/** "Clubs", "Diamonds", "Hearts" or "Spades". */
const char *suit_name(int card);
/** 11 for an ace, 10 for a face, else the number. */
int card_value(int card);
long start_chips();
long target_chips();

class Table
{
  public:
    void new_session(unsigned long seed);
    /** Raises or lowers the bet by steps, while betting. */
    void change_bet(int steps);
    /** Deals the round; a natural ends it at once. */
    bool deal();
    bool hit();
    bool stand();
    bool can_double() const;
    bool double_down();
    bool next_round();

    int hand_size(Seat seat) const
    {
        return size_[seat];
    }
    int card(Seat seat, int index) const
    {
        return hand_[seat][index];
    }
    /** Best total of a hand: aces count 11 while that does not bust. */
    int total(Seat seat) const;
    /** True when an ace still counts 11. */
    bool soft(Seat seat) const;
    long chips() const
    {
        return chips_;
    }
    long bet() const
    {
        return bet_;
    }
    Phase phase() const
    {
        return phase_;
    }
    Outcome outcome() const
    {
        return outcome_;
    }
    Ending ending() const
    {
        return ending_;
    }
    unsigned rounds() const
    {
        return rounds_;
    }

  private:
    enum { DECK = 52 };

    int count_hand(Seat seat, int &high_aces) const;
    void shuffle();
    void give(Seat seat);
    void clamp_bet();
    void settle(Outcome result);
    void dealer_plays();

    table::Rng rng_;
    unsigned char deck_[DECK];
    unsigned char deck_pos_;
    unsigned char hand_[2][MAX_HAND];
    unsigned char size_[2];
    long chips_;
    long bet_;
    Phase phase_;
    Outcome outcome_;
    Ending ending_;
    unsigned char doubled_;
    unsigned rounds_;
};

} // namespace blackjack

#endif

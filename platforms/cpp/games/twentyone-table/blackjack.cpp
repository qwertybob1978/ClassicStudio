#include "blackjack.hpp"
#include "twentyone_rules.h"

#if TWENTYONE_RANKS != 13 || TWENTYONE_SUITS < 1 || TWENTYONE_DECK != 52
#error Twenty-One Table needs a deck of 52 cards in 13 ranks in twentyone.cmrules
#endif

namespace blackjack
{

const char *rank_name(int card)
{
    return twentyone_ranks[card % RANKS];
}

const char *suit_name(int card)
{
    return twentyone_suits[card / RANKS];
}

int card_value(int card)
{
    int rank = card % RANKS;
    return rank == 0 ? 11 : rank >= 9 ? 10 : rank + 1;
}

long start_chips()
{
    return TWENTYONE_RULE_START_CHIPS;
}

long target_chips()
{
    return TWENTYONE_RULE_TARGET_CHIPS;
}

int Table::count_hand(Seat seat, int &high_aces) const
{
    int i, sum = 0;
    high_aces = 0;
    for (i = 0; i < size_[seat]; ++i) {
        sum += card_value(hand_[seat][i]);
        if (card_value(hand_[seat][i]) == 11) {
            ++high_aces;
        }
    }
    while (sum > 21 && high_aces) {
        sum -= 10;
        --high_aces;
    }
    return sum;
}

int Table::total(Seat seat) const
{
    int high_aces;
    return count_hand(seat, high_aces);
}

bool Table::soft(Seat seat) const
{
    int high_aces;
    count_hand(seat, high_aces);
    return high_aces > 0;
}

/* Fisher-Yates over the seeded generator. */
void Table::shuffle()
{
    int i;
    for (i = 0; i < DECK; ++i) {
        deck_[i] = (unsigned char)i;
    }
    for (i = DECK - 1; i > 0; --i) {
        int j = (int)rng_.below((unsigned)i + 1);
        unsigned char swap = deck_[i];
        deck_[i] = deck_[j];
        deck_[j] = swap;
    }
    deck_pos_ = 0;
}

void Table::give(Seat seat)
{
    if (deck_pos_ >= DECK) {
        shuffle();
    }
    if (size_[seat] < MAX_HAND) {
        hand_[seat][size_[seat]++] = deck_[deck_pos_];
    }
    ++deck_pos_;
}

void Table::new_session(unsigned long seed)
{
    rng_.seed(seed + TWENTYONE_RULE_SEED);
    chips_ = TWENTYONE_RULE_START_CHIPS;
    bet_ = TWENTYONE_RULE_MIN_BET;
    phase_ = BETTING;
    outcome_ = UNDECIDED;
    ending_ = RUNNING;
    size_[PLAYER] = size_[DEALER] = 0;
    doubled_ = 0;
    rounds_ = 0;
    shuffle();
}

void Table::clamp_bet()
{
    long top = chips_ < TWENTYONE_RULE_MAX_BET ? chips_ : TWENTYONE_RULE_MAX_BET;
    top -= top % TWENTYONE_RULE_BET_STEP;
    if (bet_ > top) {
        bet_ = top;
    }
    if (bet_ < TWENTYONE_RULE_MIN_BET) {
        bet_ = TWENTYONE_RULE_MIN_BET;
    }
}

void Table::change_bet(int steps)
{
    if (phase_ != BETTING) {
        return;
    }
    bet_ += (long)steps * TWENTYONE_RULE_BET_STEP;
    clamp_bet();
}

void Table::settle(Outcome result)
{
    long stake = doubled_ ? bet_ * 2 : bet_;
    outcome_ = result;
    ++rounds_;
    if (result == WIN || result == DEALER_BUST) {
        chips_ += stake;
    } else if (result == NATURAL) {
        chips_ += stake * TWENTYONE_RULE_NATURAL_NUM / TWENTYONE_RULE_NATURAL_DEN;
    } else if (result == LOSE || result == BUST) {
        chips_ -= stake;
    }
    phase_ = ROUND_OVER;
    if (chips_ >= TWENTYONE_RULE_TARGET_CHIPS) {
        phase_ = SESSION_OVER;
        ending_ = GOAL_REACHED;
    } else if (chips_ < TWENTYONE_RULE_MIN_BET) {
        phase_ = SESSION_OVER;
        ending_ = BROKE;
    }
}

bool Table::deal()
{
    if (phase_ != BETTING || bet_ > chips_) {
        return false;
    }
    if (DECK - deck_pos_ < TWENTYONE_RULE_RESHUFFLE_BELOW) {
        shuffle();
    }
    size_[PLAYER] = size_[DEALER] = 0;
    doubled_ = 0;
    outcome_ = UNDECIDED;
    give(PLAYER);
    give(DEALER);
    give(PLAYER);
    give(DEALER);
    phase_ = PLAYING;
    if (total(PLAYER) == 21 || total(DEALER) == 21) {
        settle(total(PLAYER) == 21 && total(DEALER) == 21 ? PUSH
               : total(PLAYER) == 21                      ? NATURAL
                                                          : LOSE);
    }
    return true;
}

void Table::dealer_plays()
{
    int mine = total(PLAYER);
    while (total(DEALER) < TWENTYONE_RULE_DEALER_STANDS) {
        give(DEALER);
    }
    if (total(DEALER) > 21) {
        settle(DEALER_BUST);
    } else {
        settle(mine > total(DEALER) ? WIN : mine < total(DEALER) ? LOSE : PUSH);
    }
}

bool Table::hit()
{
    if (phase_ != PLAYING) {
        return false;
    }
    give(PLAYER);
    if (total(PLAYER) > 21) {
        settle(BUST);
    } else if (total(PLAYER) == 21) {
        dealer_plays();
    }
    return true;
}

bool Table::stand()
{
    if (phase_ != PLAYING) {
        return false;
    }
    dealer_plays();
    return true;
}

bool Table::can_double() const
{
    return TWENTYONE_RULE_DOUBLE_DOWN && phase_ == PLAYING && size_[PLAYER] == 2 &&
           chips_ >= bet_ * 2;
}

bool Table::double_down()
{
    if (!can_double()) {
        return false;
    }
    doubled_ = 1;
    give(PLAYER);
    if (total(PLAYER) > 21) {
        settle(BUST);
    } else {
        dealer_plays();
    }
    return true;
}

bool Table::next_round()
{
    if (phase_ != ROUND_OVER) {
        return false;
    }
    phase_ = BETTING;
    clamp_bet();
    return true;
}

} // namespace blackjack

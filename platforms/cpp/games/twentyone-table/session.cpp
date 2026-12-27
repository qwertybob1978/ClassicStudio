#include "session.hpp"
#include "line_screen.hpp"

namespace blackjack
{

void Session::reset(Stage &stage)
{
    stage_ = &stage;
    idle_frames_ = 0;
    menu_open_ = 1;
    stage_->show_menu();
}

/* The effect of what one key did: the card or chip, then the result of a finished round or
 * session. */
void Session::announce(Phase phase_before, int hand_before, long bet_before)
{
    Phase phase = table_.phase();
    if (phase != phase_before && (phase == ROUND_OVER || phase == SESSION_OVER)) {
        Outcome outcome = table_.outcome();
        if (phase == SESSION_OVER) {
            stage_->sound(table_.ending() == GOAL_REACHED ? GOAL_SOUND : BROKE_SOUND);
        } else if (outcome == NATURAL) {
            stage_->sound(NATURAL_SOUND);
        } else if (outcome == WIN || outcome == DEALER_BUST) {
            stage_->sound(WIN_SOUND);
        } else if (outcome == PUSH) {
            stage_->sound(PUSH_SOUND);
        } else if (outcome == BUST) {
            stage_->sound(BUST_SOUND);
        } else {
            stage_->sound(LOSE_SOUND);
        }
    } else if (table_.hand_size(PLAYER) != hand_before) {
        stage_->sound(DEAL_SOUND);
    } else if (phase == BETTING && table_.bet() != bet_before) {
        stage_->sound(CHIP_SOUND);
    } else if (phase != phase_before && phase == PLAYING) {
        stage_->sound(DEAL_SOUND);
    }
}

void Session::play(int key)
{
    switch (key) {
        case 'a':
        case 'A':
            table_.change_bet(-1);
            break;
        case 'd':
        case 'D':
            if (table_.phase() == BETTING) {
                table_.change_bet(1);
            } else if (table_.double_down()) {
                stage_->sound(DOUBLE_SOUND);
            }
            break;
        case 'h':
        case 'H':
            table_.hit();
            break;
        case 's':
        case 'S':
            table_.stand();
            break;
        case 'r':
        case 'R':
            if (table_.phase() == SESSION_OVER) {
                table_.new_session(idle_frames_ + table_.rounds() + 1);
                stage_->clear();
            }
            break;
        default:
            if (table::is_confirm(key)) {
                if (table_.phase() == BETTING) {
                    table_.deal();
                } else if (table_.phase() == ROUND_OVER) {
                    table_.next_round();
                }
            }
            break;
    }
}

bool Session::key(int key)
{
    if (key == RETRO_QUIT || key == 'q' || key == 'Q') {
        return false;
    }
    if (key == RETRO_REDRAW) {
        stage_->clear();
        if (menu_open_) {
            stage_->show_menu();
        } else {
            stage_->show_table(table_);
        }
        return true;
    }
    if (menu_open_) {
        if (table::is_confirm(key)) {
            table_.new_session(idle_frames_);
            menu_open_ = 0;
            stage_->clear();
            stage_->show_table(table_);
        }
        return true;
    }
    Phase phase_before = table_.phase();
    int hand_before = table_.hand_size(PLAYER);
    long bet_before = table_.bet();
    play(key);
    announce(phase_before, hand_before, bet_before);
    if (table_.phase() == ROUND_OVER && table_.outcome() == NATURAL) {
        stage_->sound(NATURAL_SHOWN);
    }
    stage_->show_table(table_);
    return true;
}

} // namespace blackjack

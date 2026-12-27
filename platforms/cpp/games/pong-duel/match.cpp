/* The rules of Pong Duel. */
#include "match.hpp"

#include <stdlib.h>

namespace pong
{

void Match::start(const Rules &rules)
{
    rules_ = rules;
    points_[0] = points_[1] = 0;
    bats_[0] = bats_[1] = COURT_HEIGHT / 2;
    tick_ = volleys_ = 0;
    ending_ = PLAYING;
    paused_ = false;
    serve(1);
}

void Match::change(const Rules &rules)
{
    rules_ = rules;
    serve(1);
}

void Match::serve(int direction)
{
    ball_x_ = COURT_WIDTH / 2;
    ball_y_ = COURT_HEIGHT / 2;
    vx_ = (short)(direction * (int)rules_.speed);
    vy_ = (short)((points_[0] + points_[1]) % 2 == 0 ? 1 : -1);
}

void Match::move_bat(int player, int move)
{
    int y = bats_[player] + move;
    if (y < HALF_BAT) {
        y = HALF_BAT;
    }
    if (y > COURT_HEIGHT - HALF_BAT) {
        y = COURT_HEIGHT - HALF_BAT;
    }
    bats_[player] = (short)y;
}

/* The height the computer makes for: where the ball will cross its side, bounces included, or the
 * middle of the court while the ball flies away. From a long way off it only guesses the straight
 * line, so angled shots can beat it. */
int Match::computer_target() const
{
    int y;
    int period = 2 * COURT_HEIGHT;
    if (vx_ <= 0) {
        return COURT_HEIGHT / 2;
    }
    y = ball_y_;
    if (ball_x_ > COURT_WIDTH / 3) {
        y += vy_ * ((COURT_WIDTH - 2 - ball_x_) / vx_);
    }
    y %= period;
    if (y < 0) {
        y += period;
    }
    return y > COURT_HEIGHT ? period - y : y;
}

void Match::move_bats(const Controls &controls)
{
    if (controls.player_one & UP) {
        move_bat(0, -2);
    }
    if (controls.player_one & DOWN) {
        move_bat(0, 2);
    }
    if (rules_.two_players) {
        if (controls.player_two & UP) {
            move_bat(1, -2);
        }
        if (controls.player_two & DOWN) {
            move_bat(1, 2);
        }
    } else if (tick_ % 4 != 0) {
        int target = computer_target();
        if (bats_[1] < target - 1) {
            move_bat(1, 1);
        } else if (bats_[1] > target + 1) {
            move_bat(1, -1);
        }
    }
}

/* The ball is at a side: the bat there returns it, or the other player scores. */
void Match::reach_side()
{
    int side = ball_x_ <= 2 ? 0 : 1;
    if (abs(ball_y_ - bats_[side]) <= HALF_BAT) {
        ++volleys_;
        ball_x_ = (short)(side ? COURT_WIDTH - 3 : 3);
        vx_ = (short)-vx_;
        vy_ = (short)(ball_y_ > bats_[side] + 1 ? 2 : ball_y_ < bats_[side] - 1 ? -2 : vy_);
    } else {
        int scorer = 1 - side;
        if (++points_[scorer] >= rules_.points_to_win) {
            ending_ = scorer ? PLAYER_TWO_WINS : PLAYER_ONE_WINS;
        } else {
            serve(side ? -1 : 1);
        }
    }
}

void Match::step(const Controls &controls)
{
    if (controls.quit) {
        ending_ = ENDED;
        return;
    }
    if (controls.pause) {
        paused_ = !paused_;
    }
    if (paused_) {
        return;
    }
    ++tick_;
    move_bats(controls);
    /* A smash: fire while the ball crosses the middle makes it steeper. */
    if ((controls.player_one & FIRE) && ball_x_ == COURT_WIDTH / 2 && abs(vy_) == 1) {
        vy_ = (short)(vy_ * 2);
    }
    ball_x_ = (short)(ball_x_ + vx_);
    ball_y_ = (short)(ball_y_ + vy_);
    if (ball_y_ <= 0) {
        ball_y_ = (short)-ball_y_;
        vy_ = (short)-vy_;
    }
    if (ball_y_ >= COURT_HEIGHT) {
        ball_y_ = (short)(2 * COURT_HEIGHT - ball_y_);
        vy_ = (short)-vy_;
    }
    if (ball_x_ > 2 && ball_x_ < COURT_WIDTH - 2) {
        return;
    }
    reach_side();
}

} // namespace pong

#ifndef CMS_CPP_PONG_DUEL_MATCH_HPP
#define CMS_CPP_PONG_DUEL_MATCH_HPP

/* The rules of Pong Duel: the ball, the two bats, the computer opponent and the score. */

namespace pong
{

const int COURT_WIDTH = 76;
const int COURT_HEIGHT = 42;
const int HALF_BAT = 5;

enum Ending { PLAYING = -1, PLAYER_ONE_WINS = 0, PLAYER_TWO_WINS = 1, ENDED = 2 };

/* What a player holds down in one frame. */
enum Action { UP = 1, DOWN = 2, FIRE = 4 };

struct Controls {
    unsigned player_one; /* bits of Action */
    unsigned player_two;
    bool quit;
    bool pause; /* the pause key was pressed */
};

struct Rules {
    unsigned points_to_win;
    unsigned speed; /* cells a frame across */
    bool two_players;
};

class Match
{
  public:
    /** A new match: the score is 0 : 0 and player one is served to. */
    void start(const Rules &rules);
    /** Takes changed options into a running match and serves again. */
    void change(const Rules &rules);
    void step(const Controls &controls);

    int ball_x() const
    {
        return ball_x_;
    }
    int ball_y() const
    {
        return ball_y_;
    }
    int horizontal_speed() const
    {
        return vx_;
    }
    int vertical_speed() const
    {
        return vy_;
    }
    int bat(int player) const
    {
        return bats_[player];
    }
    unsigned points(int player) const
    {
        return points_[player];
    }
    unsigned ticks() const
    {
        return tick_;
    }
    unsigned volleys() const
    {
        return volleys_;
    }
    bool paused() const
    {
        return paused_;
    }
    Ending ending() const
    {
        return ending_;
    }

  private:
    void serve(int direction);
    void move_bat(int player, int move);
    int computer_target() const;
    void move_bats(const Controls &controls);
    void reach_side();

    Rules rules_;
    short ball_x_, ball_y_, vx_, vy_, bats_[2];
    unsigned char points_[2];
    unsigned tick_, volleys_;
    Ending ending_;
    bool paused_;
};

} // namespace pong

#endif

#ifndef CMS_CPP_TOUCHLINE_MATCH_HPP
#define CMS_CPP_TOUCHLINE_MATCH_HPP

/* A match of Touchline Cup: three players a side on a small pitch, one action of the user and then
 * one of the rival. Clubs, players and the length of the match come from assets through
 * touchline_data.h, which only match.cpp includes. No screen, no keys. */

namespace touchline
{

const int FIELD_W = 15;
const int FIELD_H = 9;
const int TEAM_SIZE = 3;
const int PLAYERS = 2 * TEAM_SIZE;
const int PLAYER = 0;
const int RIVAL = 1;

struct Position {
    unsigned char x, y;
};

const char *club_name(int side);
const char *athlete_name(int player);
int match_turns();

inline int side_of(int player)
{
    return player / TEAM_SIZE;
}

inline int keeper(int side)
{
    return side * TEAM_SIZE + 2;
}

class Match
{
  public:
    void reset();

    /* The user's actions with the selected player. False when it is not possible; report() then
     * says why. */
    bool step(int dx, int dy);
    bool pass();
    bool tackle();
    /** 0 not possible, 1 saved, 2 goal. */
    int shoot();
    /** Waits a turn; the user's keeper hands a held ball to the selected player. */
    void wait();
    void switch_player()
    {
        selected_ = (unsigned char)(1 - selected_);
    }
    /** Moves the shot's lane up (-1) or down (1). */
    void change_aim(int by);
    /** The rest of a turn after the user's action. */
    void advance(bool goal);

    bool over() const;
    int occupant(int x, int y) const;
    Position position(int player) const
    {
        return position_[player];
    }
    int holder() const
    {
        return holder_;
    }
    int selected() const
    {
        return selected_;
    }
    int score(int side) const
    {
        return score_[side];
    }
    int aim() const
    {
        return aim_;
    }
    unsigned elapsed() const
    {
        return elapsed_;
    }
    const char *report() const
    {
        return report_;
    }

  private:
    void kickoff(int side);
    bool move_athlete(int player, int x, int y);
    bool try_tackle(int challenger);
    int try_shot(int shooter, int lane);
    int goal_distance(int shooter) const;
    void approach(int player, int x, int y);
    void keeper_track(int side);
    void rival_turn();

    Position position_[PLAYERS];
    unsigned char holder_, selected_, score_[2], aim_;
    unsigned short elapsed_;
    const char *report_;
};

} // namespace touchline

#endif

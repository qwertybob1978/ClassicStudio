#ifndef CMS_CPP_KILN_CIRCUIT_BOUT_HPP
#define CMS_CPP_KILN_CIRCUIT_BOUT_HPP

/* The rules of Kiln Circuit: two fighters, their poses, boxes and blows, rounds and the computer.
 */

#include "expedition.hpp"

namespace kiln
{

struct Fighter {
    int x, hp, rounds, state, frame, ticks, hit, stun, guard, special;
};

const char *competitor_name(int fighter);
int full_health(int fighter);
const char *opponent_name(int difficulty);

class Bout : public expedition::Outcome
{
  public:
    void start();
    /** One frame with what both players hold; true when the picture changed. */
    bool step(unsigned input, unsigned second);

    const Fighter &fighter(int index) const
    {
        return fighters_[index];
    }
    /** The picture of the fighter's pose and where it is drawn from the fighter. */
    int sprite(int fighter) const;
    int offset_x(int fighter) const;
    int offset_y(int fighter) const;

    bool started() const
    {
        return started_;
    }
    /** A linked match is always for two. */
    void set_two_players()
    {
        versus_ = true;
    }
    unsigned ticks() const
    {
        return tick_;
    }
    bool two_players() const
    {
        return versus_;
    }
    int difficulty() const
    {
        return difficulty_;
    }
    bool between_rounds() const
    {
        return pause_ != 0;
    }
    int seconds_left() const
    {
        return (clock_ + 59) / 60;
    }
    const char *result() const
    {
        return result_;
    }

  private:
    void round_start();
    unsigned computer();
    void command(int fighter, unsigned input);
    void choose(unsigned input);
    void blows();
    void end_round();
    void advance(Fighter &fighter);

    Fighter fighters_[2];
    unsigned short seed_, tick_;
    bool started_, versus_;
    int difficulty_, pause_, clock_;
    const char *result_;
};

} // namespace kiln

#endif

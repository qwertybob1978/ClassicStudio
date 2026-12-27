#ifndef CMS_CPP_EXPEDITION_HPP
#define CMS_CPP_EXPEDITION_HPP

/*
 * What the four expedition games share on the side of the rules: the bindings of the controls, how
 * a game ends and the sounds a step asks for. A game class holds these as a base without virtual
 * functions; program.hpp runs it.
 */

extern "C" {
#include "cfg_controls.h"
}

/* True when the named action of cfg_controls.h is in the input. */
#define CMS_HAS(input, name) (((input) & (1U << cfg_controls_action_##name)) != 0)

namespace expedition
{

enum Ending { PLAYING = -1, WIN = 0, LOSE = 1, QUIT = 2 };

enum Cue { CUE_HIT, CUE_UI, CUE_PICKUP, CUE_ALARM };

class Outcome
{
  public:
    Ending ending() const
    {
        return ending_;
    }
    void quit()
    {
        ending_ = QUIT;
    }

    /* The sounds of the last step, in the order they were asked for. */
    int cues() const
    {
        return count_;
    }
    Cue cue(int index) const
    {
        return cues_[index];
    }
    void forget_cues()
    {
        count_ = 0;
    }

  protected:
    void begin()
    {
        ending_ = PLAYING;
        count_ = 0;
    }
    void play(Cue cue)
    {
        if (count_ < MAX_CUES) {
            cues_[count_++] = cue;
        }
    }
    void end(Ending ending)
    {
        ending_ = ending;
    }

  private:
    enum { MAX_CUES = 16 };

    Cue cues_[MAX_CUES];
    int count_;
    Ending ending_;
};

inline int greater(int a, int b)
{
    return a > b ? a : b;
}

/** The next number of the 16-bit generator of these games. */
inline unsigned short random16(unsigned short &seed)
{
    seed = (unsigned short)((seed * 25173UL + 13849UL) & 65535UL);
    return seed;
}

} // namespace expedition

#endif

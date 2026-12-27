#ifndef CMS_CPP_TOUCHLINE_SESSION_HPP
#define CMS_CPP_TOUCHLINE_SESSION_HPP

/* What the keys of Touchline Cup do. No screen and no sound: the caller is told what happened and
 * does those. */

#include "match.hpp"

namespace touchline
{

/** What one key led to. */
struct Result {
    enum Screen { UNCHANGED, DRAW, CLEAR_AND_DRAW, QUIT };
    enum Sound { SILENT, WHISTLE, GOAL, FULL_TIME, PASS, TACKLE, KICK };

    Screen screen;
    Sound sound;
};

class Session
{
  public:
    void start()
    {
        match_.reset();
    }
    /** A key other than the host's redraw and quit requests, which the caller passes as flags. */
    Result key(int key, bool redraw, bool quit);

    const Match &match() const
    {
        return match_;
    }

  private:
    Match match_;
};

} // namespace touchline

#endif

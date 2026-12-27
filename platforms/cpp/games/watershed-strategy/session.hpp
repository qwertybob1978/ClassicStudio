#ifndef CMS_CPP_WATERSHED_SESSION_HPP
#define CMS_CPP_WATERSHED_SESSION_HPP

/* What the keys of Watershed Councils do, the selected unit and the message line. No screen and no
 * sound: the caller is told what happened and does those. */

#include "realm.hpp"

namespace watershed
{

/** What one key led to. A move that ends the game gives both a sound and a jingle. */
struct Result {
    enum Screen { UNCHANGED, DRAW, CLEAR_AND_DRAW, QUIT };
    enum Sound { SILENT, SELECT, CLASH, ALERT, BUILD, FANFARE, DEFEAT };

    Screen screen;
    Sound sound;
    Sound jingle;
};

class Session
{
  public:
    void new_game();
    /** A key other than the host's redraw and quit requests, which the caller passes as flags. */
    Result key(int key, bool redraw, bool quit);

    const Realm &realm() const
    {
        return realm_;
    }
    int selected() const
    {
        return selected_;
    }
    const char *notice() const
    {
        return notice_;
    }

  private:
    void select_next();
    Result::Sound march(int direction);
    Result::Sound train(int type);

    Realm realm_;
    int selected_;
    const char *notice_;
};

} // namespace watershed

#endif

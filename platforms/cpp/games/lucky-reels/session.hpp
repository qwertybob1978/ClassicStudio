#ifndef CMS_CPP_REELS_SESSION_HPP
#define CMS_CPP_REELS_SESSION_HPP

/* The menu, the pay table page and the keys of Lucky Reels. No screen and no sound: key() says what
 * the caller has to do. */

#include "reels.hpp"

namespace reels
{

enum Action {
    NOTHING,
    QUIT,
    SHOW_PAYS,
    RETURN,   /* clear and show the menu or the machine again */
    BEGIN,    /* a new session: clear and show the machine */
    DRAW,     /* show the machine */
    BET,      /* the bet changed: click, then show */
    HELD,     /* a reel was held or freed: sound, then show */
    NEW_GAME, /* clear and show */
    SPIN      /* turn the reels */
};

class Session
{
  public:
    void reset()
    {
        idle_frames_ = 0;
        menu_open_ = 1;
        pays_open_ = 0;
    }
    /** A frame in which no key came; it seeds the reels while the menu is open. */
    void idle()
    {
        if (menu_open_) {
            ++idle_frames_;
        }
    }
    Action key(int key);
    bool menu_open() const
    {
        return menu_open_ != 0;
    }
    Machine &machine()
    {
        return machine_;
    }
    const Machine &machine() const
    {
        return machine_;
    }

  private:
    Machine machine_;
    unsigned long idle_frames_;
    unsigned char menu_open_;
    unsigned char pays_open_;
};

} // namespace reels

#endif

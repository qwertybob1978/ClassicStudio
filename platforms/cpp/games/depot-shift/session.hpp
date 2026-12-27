#ifndef CMS_CPP_DEPOT_SESSION_HPP
#define CMS_CPP_DEPOT_SESSION_HPP

/* What the keys of Depot Shift do, and the message under the board. No screen and no sound: the
 * caller is told what happened and does those. */

#include "depot.hpp"

namespace depot
{

/** What one key led to. */
struct Result {
    enum Screen { UNCHANGED, DRAW, CLEAR_AND_DRAW, QUIT, BAD_LEVEL };
    enum Sound { SILENT, UNDONE, RESTARTED, SOLVED, PUSHED };

    Screen screen;
    Sound sound;
};

class Session
{
  public:
    /** Starts a level. False when its data is invalid. */
    bool start(int level);
    Result key(int key);
    const Warehouse &warehouse() const
    {
        return warehouse_;
    }
    const char *notice() const
    {
        return notice_;
    }

  private:
    void enter(int level, Result &result);

    Warehouse warehouse_;
    const char *notice_;
};

} // namespace depot

#endif

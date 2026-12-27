#ifndef CMS_CPP_HARBOR_SESSION_HPP
#define CMS_CPP_HARBOR_SESSION_HPP

/* What the keys of Breakwater Ledger do, the good and route looked at, and the message line. No
 * screen and no sound: the caller is told what happened and does those. */

#include "company.hpp"

namespace harbor
{

/** What one key led to. */
struct Result {
    enum Screen { UNCHANGED, DRAW, CLEAR_AND_DRAW, QUIT };
    enum Sound { SILENT, CHARTER_DONE, ALERT, COIN, SAIL, CONFIRM };

    Screen screen;
    Sound sound;
};

class Session
{
  public:
    void start(int scenario);
    /** A key other than the host's redraw and quit requests, which the caller passes as flags. */
    Result key(int key, bool redraw, bool quit);

    const Company &company() const
    {
        return company_;
    }
    int good() const
    {
        return good_;
    }
    int destination() const
    {
        return destination_;
    }
    const char *notice() const
    {
        return notice_;
    }

  private:
    void report(Outcome outcome, const char *success);

    Company company_;
    int good_, destination_;
    const char *notice_;
    bool acted_, acted_ok_;
};

} // namespace harbor

#endif

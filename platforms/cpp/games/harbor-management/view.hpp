#ifndef CMS_CPP_HARBOR_VIEW_HPP
#define CMS_CPP_HARBOR_VIEW_HPP

/* The screen of Breakwater Ledger: gfx_view.cpp draws it with pictures, text_view.cpp in character
 * cells. The view never presents the frame. */

#include "session.hpp"

namespace harbor
{

class View
{
  public:
    bool open(const char *title);
    void clear();
    void draw(const Session &session);

#if !RETRO_GRAPHICS
  private:
    void line(int row, const char *text);

    char screen_[14][39]; /* what is on each row, so an unchanged row is not drawn again */
#endif
};

} // namespace harbor

#endif

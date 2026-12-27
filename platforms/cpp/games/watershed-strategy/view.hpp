#ifndef CMS_CPP_WATERSHED_VIEW_HPP
#define CMS_CPP_WATERSHED_VIEW_HPP

/* The screen of Watershed Councils: gfx_view.cpp draws it with pictures, text_view.cpp in
 * character cells. The view never presents the frame. */

#include "session.hpp"

namespace watershed
{

class View
{
  public:
    bool open(const char *title);
    void clear();
    void draw(const Session &session);

  private:
    void draw_map(const Session &session);
#if !RETRO_GRAPHICS
    void line(int row, const char *text);

    char screen_[16][39]; /* what is on each row, so an unchanged row is not drawn again */
#endif
};

} // namespace watershed

#endif

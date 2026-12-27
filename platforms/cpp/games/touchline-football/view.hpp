#ifndef CMS_CPP_TOUCHLINE_VIEW_HPP
#define CMS_CPP_TOUCHLINE_VIEW_HPP

/* The screen of Touchline Cup: gfx_view.cpp draws it with pictures, text_view.cpp in character
 * cells. The view never presents the frame. */

#include "match.hpp"

namespace touchline
{

class View
{
  public:
    bool open(const char *title);
    void clear();
    void draw(const Match &match);

#if !RETRO_GRAPHICS
  private:
    void line(int row, const char *text);
    void draw_pitch(const Match &match);

    char screen_[16][39]; /* what is on each row, so an unchanged row is not drawn again */
#endif
};

} // namespace touchline

#endif

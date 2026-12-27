#ifndef CMS_CPP_DEPOT_VIEW_HPP
#define CMS_CPP_DEPOT_VIEW_HPP

/* Draws Depot Shift: 16 x 16 cells on the graphics layer (gfx_view.cpp) or character cells on the
 * text layer (text_view.cpp). Both have this interface; neither shows the frame. */

#include "session.hpp"

namespace depot
{

class View
{
  public:
    bool open(const char *title);
    void clear();
    void draw(const Session &session);
    /** The message for level data that is not a puzzle. */
    void bad_level();

  private:
    void line_at(int row, const char *text);
#if !RETRO_GRAPHICS
    void draw_board(const Warehouse &warehouse);

    unsigned char drawn_[CELLS];
    char screen_[16][39]; /* the text on each row */
#endif
};

} // namespace depot

#endif

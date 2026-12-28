#ifndef CMS_CPP_FLIP_VIEW_HPP
#define CMS_CPP_FLIP_VIEW_HPP

/* The menu and the board of Flip Fields: squares of 16 x 16 pixels on the graphics layer,
 * characters on the text layer. It does not show the frame. */

#include "line_screen.hpp"
#include "session.hpp"

namespace flip
{

class View
{
  public:
    bool open(const char *title);
    void clear()
    {
        screen_.clear();
    }
    void menu(const Session &session);
    void game(const Session &session);
    void note(const char *text)
    {
        screen_.line(20, 0, table::CYAN, text);
    }

  private:
    void board(const Session &session);

    table::LineScreen screen_;
#if RETRO_GRAPHICS
    unsigned char drawn_[CELLS]; /* the picture of each square on screen */
#endif
};

} // namespace flip

#endif

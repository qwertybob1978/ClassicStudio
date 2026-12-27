#ifndef CMS_CPP_BLACKJACK_VIEW_HPP
#define CMS_CPP_BLACKJACK_VIEW_HPP

/* The menu and the table of Twenty-One: framed cards on the graphics layer, rank and suit letters
 * on the text layer. It does not show the frame. */

#include "line_screen.hpp"
#include "blackjack.hpp"

namespace blackjack
{

class View
{
  public:
    bool open(const char *title);
    void clear()
    {
        screen_.clear();
    }
    void menu();
    void table(const Table &table);

  private:
    void hand(const Table &table, Seat seat, int row);

    table::LineScreen screen_;
#if RETRO_GRAPHICS
    unsigned char drawn_[2][MAX_HAND + 1]; /* the cards on screen, 255 ends a hand */
#endif
};

} // namespace blackjack

#endif

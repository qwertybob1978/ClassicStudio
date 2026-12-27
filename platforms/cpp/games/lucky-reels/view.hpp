#ifndef CMS_CPP_REELS_VIEW_HPP
#define CMS_CPP_REELS_VIEW_HPP

/* The screens of Lucky Reels: the menu, the pay table and the machine, with reels of 16 x 16
 * symbols on the graphics layer and of letters on the character layer. None of them shows the
 * frame. */

#include "line_screen.hpp"
#include "reels.hpp"

namespace reels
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
    void pays();
    /**
     * The machine. spinning is 0 when the reels stand still, else for each reel 0 (stopped) or how
     * far it has turned. held names the reels shown as held.
     */
    void machine(const Machine &model, const char *message, const unsigned char *spinning,
                 const unsigned char *held);

  private:
    void draw_reels(const Machine &model, const unsigned char *spinning);
#if RETRO_GRAPHICS
    void draw_window(int reel, int top, int middle, int bottom);
#if !defined(__APPLE2__) && !defined(__APPLE2ENH__)
    unsigned char shown_[REELS][3]; /* the symbols on screen, to skip the unchanged ones */
#endif
#endif

    table::LineScreen screen_;
};

} // namespace reels

#endif

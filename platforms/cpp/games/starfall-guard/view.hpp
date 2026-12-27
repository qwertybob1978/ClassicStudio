#ifndef CMS_CPP_STARFALL_VIEW_HPP
#define CMS_CPP_STARFALL_VIEW_HPP

/* Starfall Guard on the graphics layer: invaders, shields and ground are opaque tiles patched when
 * they change (a shadow of the screen avoids redrawing unchanged cells); cannon, shot, bombs,
 * saucer and burst are sprites. The view never presents. */

#include "world.hpp"

namespace starfall
{

class View
{
  public:
    bool open(const char *title);
    void draw_all(World &world);
    void draw_frame(World &world, bool paused);

  private:
    enum { FIELD_TOP = 3, FIELD_ROWS = 19 };

    void draw_field(const World &world);

    unsigned char shown_[FIELD_ROWS * 32]; /* the tile of each cell + 1, 0 nothing */
};

} // namespace starfall

#endif

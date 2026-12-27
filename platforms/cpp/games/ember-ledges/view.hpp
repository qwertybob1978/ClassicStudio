#ifndef CMS_CPP_LEDGES_VIEW_HPP
#define CMS_CPP_LEDGES_VIEW_HPP

/* Ember Ledges on the graphics layer: opaque 8 x 8 level tiles drawn once and patched when a gem is
 * taken or the door opens, and four sprites moved every frame. The view never presents. */

#include "world.hpp"

namespace ledges
{

class View
{
  public:
    bool open(const char *title);
    /** Clears the screen and forgets what was drawn. */
    void draw_all();
    void draw_frame(const World &world, bool paused);

  private:
    void draw_level(const World &world);

    unsigned char shown_[WIDTH * HEIGHT]; /* the tile of each cell + 1, 0 nothing */
};

} // namespace ledges

#endif

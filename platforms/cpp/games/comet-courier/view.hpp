#ifndef CMS_CPP_COMET_VIEW_HPP
#define CMS_CPP_COMET_VIEW_HPP

/* Comet Courier on the graphics layer: a 32 x 20 window on the map, drawn where it changed; the
 * courier, the shots and up to five enemies are sprites; the status lines are text. The view never
 * presents. */

#include "world.hpp"

namespace comet
{

class View
{
  public:
    bool open(const char *title);
    void draw_all(World &world);
    void draw_frame(World &world, bool paused);

  private:
    void draw_map(const World &world);
    void draw_status(const World &world, bool paused);
    void draw_sprites(const World &world);

    unsigned char shown_[VIEW_WIDTH * VIEW_HEIGHT]; /* the tile of each cell + 1, 0 nothing */
};

} // namespace comet

#endif

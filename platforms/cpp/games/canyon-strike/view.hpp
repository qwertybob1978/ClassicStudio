#ifndef CMS_CPP_CANYON_VIEW_HPP
#define CMS_CPP_CANYON_VIEW_HPP

/* Canyon Strike on the graphics layer: the canyon is a 32 x 20 tile map (a shadow of the screen
 * means only changed cells are drawn); ship, shots, enemies and the boss are sprites. The view
 * never presents. */

#include "world.hpp"

namespace canyon
{

class View
{
  public:
    bool open(const char *title);
    void draw_all(World &world);
    void draw_frame(World &world, bool paused);

  private:
    enum { TOP = 2 };

    void draw_map(const World &world);

    unsigned char shown_[ROWS * 32]; /* the tile of each cell + 1, 0 nothing */
};

} // namespace canyon

#endif

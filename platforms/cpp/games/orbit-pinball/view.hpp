#ifndef CMS_CPP_PINBALL_VIEW_HPP
#define CMS_CPP_PINBALL_VIEW_HPP

/* Orbit Pinball on the graphics layer: 23 rows of the tile map (only changed cells are drawn), the
 * ball, the plunger head and the two flippers as sprites, and a score panel in the right 8 columns.
 * The view never presents. */

#include "world.hpp"

namespace pinball
{

class View
{
  public:
    bool open(const char *title);
    void draw_all(World &world);
    void draw_frame(World &world, bool paused);

  private:
    void panel(int row, unsigned char color, const char *text);
    void draw_map(const World &world);
    void draw_panel(const World &world, bool paused);

    unsigned char shown_[COLUMNS * VIEW_ROWS]; /* the tile of each cell + 1, 0 nothing */
    char panel_[24][9];                        /* what each row of the panel shows */
};

} // namespace pinball

#endif

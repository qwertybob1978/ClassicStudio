#ifndef CMS_CPP_CRYPT_VIEW_HPP
#define CMS_CPP_CRYPT_VIEW_HPP

/* Torchlight Crypt on the graphics layer: the room is a grid of opaque tiles drawn when it is
 * entered and patched when an item is taken; the adventurer, the sword and the monsters are
 * sprites. The view never presents. */

#include "world.hpp"

namespace crypt
{

class View
{
  public:
    bool open(const char *title);
    void draw_all(World &world);
    void draw_frame(World &world, bool paused);

  private:
    enum { TOP = 2 };

    void draw_room(const World &world);

    unsigned char shown_[WIDTH * HEIGHT]; /* the tile of each cell + 1, 0 nothing */
};

} // namespace crypt

#endif

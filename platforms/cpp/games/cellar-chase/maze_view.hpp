#ifndef CMS_CPP_MAZE_VIEW_HPP
#define CMS_CPP_MAZE_VIEW_HPP

/* Cellar Chase on the graphics layer: opaque 8 x 8 map tiles drawn once and patched when a dot is
 * eaten, and three 8 x 8 sprites (the keeper and two ghosts) moved every frame. */

#include "maze.hpp"

namespace maze
{

/** Draws a Maze. It has no constructor: call open() first, then draw_all(). */
class MazeView
{
  public:
    /** Enters the graphics mode and defines the art. */
    bool open(const char *title);
    /** The whole screen but the changing parts; draw() then repaints every cell. */
    void draw_all();
    /** Draws one frame; the caller shows it with retro_gfx_present(). */
    void draw(const Maze &model, bool paused);

  private:
    void draw_cells(const Maze &model);

    unsigned char drawn_[WIDTH * HEIGHT]; /* the cell's kind + 1 on screen, 0 unknown */
};

} // namespace maze

#endif

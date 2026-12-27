#include <stdio.h>
#include <string.h>
#include "cms_gfx.hpp"
#include "maze_view.hpp"
#include "retro_art.h"
#include "maze_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

namespace maze
{

const int MAZE_COL = 2;
const int MAZE_ROW = 3;
const int ORIGIN_X = MAZE_COL * 8;
const int ORIGIN_Y = MAZE_ROW * 8;

bool MazeView::open(const char *title)
{
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
    for (i = 0; i < MAZE_ART_COUNT; ++i) {
        art_define((unsigned char)i, art_maze[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own art */
#endif
    return true;
}

void MazeView::draw_cells(const Maze &model)
{
    int x, y;
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            unsigned char kind = model.cell(x, y);
            if (drawn_[y * WIDTH + x] == kind + 1) {
                continue;
            }
            drawn_[y * WIDTH + x] = (unsigned char)(kind + 1);
            retro_gfx_tile((unsigned char)(MAZE_COL + x), (unsigned char)(MAZE_ROW + y),
                           (unsigned char)(kind == WALL_CELL     ? MAZE_WALL
                                           : kind == DOT_CELL    ? MAZE_DOT
                                           : kind == PELLET_CELL ? MAZE_PELLET
                                                                 : MAZE_FLOOR));
        }
    }
}

void MazeView::draw_all()
{
    retro_gfx_clear(RETRO_BLACK);
    memset(drawn_, 0, sizeof drawn_);
    gfx_line(0, 0, 32, RETRO_YELLOW, "CELLAR CHASE");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "WASD STEER P PAUSE R NEW Q QUIT");
}

void MazeView::draw(const Maze &model, bool paused)
{
    char text[40];
    int i;
    int animation = (model.frame_count() >> 3) & 1;
    draw_cells(model);
    sprintf(text, "SCORE %06lu  LIVES %u", model.score(), (unsigned)model.lives());
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(0, 21, 32, RETRO_YELLOW,
             model.outcome() > 0   ? "CELLAR CLEARED! R FOR ANOTHER"
             : model.outcome() < 0 ? "THE GHOSTS WIN. R TO RETRY"
             : paused              ? "PAUSED"
             : model.ready()       ? "READY!"
             : model.fright()      ? "GHOSTS FLEE!"
                                   : "");
    retro_gfx_sprite(0, (short)(ORIGIN_X + model.keeper().x), (short)(ORIGIN_Y + model.keeper().y),
                     (unsigned char)(animation ? MAZE_PLAYER_OPEN : MAZE_PLAYER_CLOSED));
    for (i = 0; i < GHOSTS; ++i) {
        const Actor &ghost = model.ghost(i);
        bool frightened = model.fright() && (model.fright() > 90 || animation);
        retro_gfx_sprite(
            (unsigned char)(1 + i), (short)(ORIGIN_X + ghost.x), (short)(ORIGIN_Y + ghost.y),
            (unsigned char)(frightened ? MAZE_FRIGHT0 + animation
                                       : (i ? MAZE_GHOST_B0 : MAZE_GHOST_A0) + animation));
    }
}

} // namespace maze

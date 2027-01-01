#ifndef CMS_CPP_MAZE_HPP
#define CMS_CPP_MAZE_HPP

/* Cellar Chase, the rules: a fixed-screen, real-time maze chase. tick() advances the world by one
 * frame and the view reads the state afterwards. Positions are pixels inside the maze, so actors
 * glide between 8 x 8 cells. The mazes come from maze.cmlevel, maze2.cmlevel and maze3.cmlevel.
 *
 * The class has no constructor, so that the program can keep it in static memory on every target.
 * Call reset() before anything else. */

#include "maze_level.h"

namespace maze
{

const int WIDTH = MAZE_LEVEL_WIDTH;
const int HEIGHT = MAZE_LEVEL_HEIGHT;
const int CELL = 8;
const int GHOSTS = 2;
const int LEVELS = 3;
const int READY_FRAMES = 60;
const int FRIGHT_FRAMES = 300;

enum CellKind { FLOOR_CELL, WALL_CELL, DOT_CELL, PELLET_CELL };

enum Direction { NONE = -1, UP, RIGHT, DOWN, LEFT };

struct Actor {
    short x, y;
    signed char dir;
};

class Maze
{
  public:
    /** A new game on the first maze. */
    void reset();
    /** One frame. */
    void tick();
    /** The way the player wants to go; the keeper turns at the next chance. */
    void steer(Direction direction)
    {
        want_ = (signed char)direction;
    }

    unsigned char cell(int x, int y) const
    {
        return cells_[y * WIDTH + x];
    }
    const Actor &keeper() const
    {
        return keeper_;
    }
    const Actor &ghost(int index) const
    {
        return ghosts_[index];
    }
    unsigned long score() const
    {
        return score_;
    }
    unsigned char lives() const
    {
        return lives_;
    }
    unsigned short dots_left() const
    {
        return dots_left_;
    }
    unsigned short fright() const
    {
        return fright_;
    }
    unsigned short frame_count() const
    {
        return frame_count_;
    }
    bool ready() const
    {
        return ready_ != 0;
    }
    unsigned char level() const
    {
        return level_;
    }
    /** 1 won, -1 lost, 0 while the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    enum {
        FAR_AWAY = 255,
        SPREAD = 24, /* cells per frame: the whole maze within a fifth of a second */
        QUEUE = 64   /* cells waiting at the edge of the spread */
    };

    void load();
    void place();
    void send_home(int index);
    bool is_free(int cx, int cy) const;
    unsigned char random_byte();
    void keeper_step();
    void spread_visit(unsigned char *steps, int cx, int cy, unsigned char distance);
    void spread_step();
    bool ghost_hunts(int index) const;
    void route_advance(int index);
    signed char ghost_patrol(int index, unsigned char cx, unsigned char cy);
    void ghost_step(int index);
    void collide();

    unsigned char cells_[WIDTH * HEIGHT];
    Actor keeper_;
    Actor ghosts_[GHOSTS];
    short start_x_[GHOSTS + 1];
    short start_y_[GHOSTS + 1];
    unsigned char ghost_pause_[GHOSTS];
    signed char want_;
    unsigned short dots_left_;
    unsigned short frame_count_;
    unsigned short fright_;
    unsigned short ready_;
    unsigned long score_;
    unsigned char lives_;
    unsigned char level_;
    signed char outcome_;
    unsigned long seed_;
    /* The ghosts' way to the keeper: every floor cell's number of steps from the keeper's cell. It
     * is spread a few cells per frame, so a slow processor never stops to think; the ghosts follow
     * the last finished one. */
    unsigned char steps_[2][WIDTH * HEIGHT];
    unsigned short queue_[QUEUE];
    unsigned char queue_head_;
    unsigned char queue_tail_;
    unsigned char steps_ready_;
    unsigned char steps_shown_;
    unsigned char spreading_;
    /* Patrols (maze_routes.h): the point each ghost walks to and the direction along an open route. The search
     * fields of retro_route.h are in maze.cpp. */
    unsigned char route_target_[GHOSTS];
    unsigned char route_back_[GHOSTS];
    unsigned char route_built_[GHOSTS];
    unsigned char route_spreading_;
};

} // namespace maze

#endif

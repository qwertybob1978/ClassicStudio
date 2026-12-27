#ifndef CMS_CPP_STARFALL_WORLD_HPP
#define CMS_CPP_STARFALL_WORLD_HPP

/* Starfall Guard, a fixed-screen shooter: a formation of 32 invaders marches across, drops a row at
 * each edge and speeds up as it thins out; a cannon at the bottom fires one shot at a time and
 * shelters behind four crumbling shields; a saucer crosses the top now and then. A pure frame
 * stepper: tick() advances one frame and the view reads the state afterwards. Invaders and shields
 * are cells, the other things have pixel positions. Tuning and waves come from assets through
 * arcade_data.h, which only world.cpp includes. */

namespace starfall
{

const int COLUMNS = 8;
const int ROWS = 4;
const int BOMBS = 3;
const int SHIELDS = 4;
const int SHIELD_ROW = 17;
const int GROUND_ROW = 21;
const int CANNON_Y = 160;
const int SAUCER_ROW = 2;

/** Something that moves by pixels; it is drawn while it is on. */
struct Object {
    short x, y;
    unsigned char on;
};

class World
{
  public:
    void reset();
    void tick();
    /** -1, 0 or 1. */
    void steer(int direction)
    {
        move_ = (signed char)direction;
    }
    void fire()
    {
        fire_ = true;
    }

    /** The invader standing in the screen cell, or -1; its row is the result / COLUMNS. */
    int invader_at(int column, int row) const;
    /** The shield cell at the screen cell, or -1. */
    int shield_at(int column, int row) const;
    /** The hits a shield cell still takes. */
    unsigned shield(int index) const
    {
        return shield_[index];
    }
    /** The marching pose, 0 or 1. */
    unsigned pose() const
    {
        return anim_;
    }
    /** True once after the cells have changed, for drawing code that keeps what it drew. */
    bool take_dirty()
    {
        bool was = dirty_;
        dirty_ = false;
        return was;
    }
    void redraw_cells()
    {
        dirty_ = true;
    }

    short cannon_x() const
    {
        return cannon_x_;
    }
    const Object &shot() const
    {
        return shot_;
    }
    const Object &bomb(int index) const
    {
        return bombs_[index];
    }
    const Object &saucer() const
    {
        return saucer_;
    }
    /** The burst; on is the number of frames it still shows. */
    const Object &burst() const
    {
        return burst_;
    }
    bool getting_ready() const
    {
        return ready_ != 0;
    }
    unsigned frame() const
    {
        return frame_;
    }
    unsigned long score() const
    {
        return score_;
    }
    unsigned lives() const
    {
        return lives_;
    }
    unsigned wave() const
    {
        return wave_;
    }
    unsigned invaders_left() const
    {
        return alive_count_;
    }
    /** 1 every wave cleared, -1 overrun, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    unsigned char random();
    int delay() const;
    void new_wave();
    void burst_at(int x, int y);
    void march();
    void hit_cannon();
    void move_shot();
    void drop_bomb();
    void move_bomb(Object &bomb);

    unsigned char alive_[ROWS][COLUMNS]; /* the hits an invader still takes */
    unsigned char shield_[SHIELDS * 3];
    unsigned char fx_, fy_, alive_count_, anim_, step_timer_, bomb_timer_, lives_, wave_;
    signed char dir_, move_, outcome_;
    short cannon_x_;
    Object shot_, saucer_, burst_, bombs_[BOMBS];
    unsigned short ready_, frame_, saucer_timer_;
    unsigned long score_, seed_;
    bool fire_, dirty_;
};

} // namespace starfall

#endif

#ifndef CMS_CPP_CRYPT_WORLD_HPP
#define CMS_CPP_CRYPT_WORLD_HPP

/* Torchlight Crypt, a top-down action adventure: each floor has four connected rooms with monsters,
 * a key, hearts and a locked vault with the treasure. The map is swapped one room at a time, and
 * what was taken or slain stays gone. A pure frame stepper: tick() advances one frame. Positions
 * are pixels inside the 256 x 160 room. Rooms and tuning come from assets through crypt_data.h,
 * which only world.cpp includes. */

namespace crypt
{

const int WIDTH = 32;
const int HEIGHT = 20;
const int ROOMS = 4;
const int MONSTERS = 6;

enum Cell { FLOOR, WALL, TORCH, GATE, KEY, HEART, TREASURE };
enum Kind { SLIME, BAT, GHOST };

struct Monster {
    short x, y;
    unsigned char kind, hp, index;
    bool on;
};

class World
{
  public:
    void reset();
    void tick();
    /** One of the two is zero. */
    void walk(int dx, int dy)
    {
        vx_ = (signed char)dx;
        vy_ = (signed char)dy;
    }
    void swing()
    {
        swing_ = true;
    }

    Cell cell(int column, int row) const
    {
        return (Cell)cells_[row * WIDTH + column];
    }
    const Monster &monster(int index) const
    {
        return monsters_[index];
    }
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
    short x() const
    {
        return x_;
    }
    short y() const
    {
        return y_;
    }
    int face_x() const
    {
        return face_x_;
    }
    int face_y() const
    {
        return face_y_;
    }
    bool walking() const
    {
        return vx_ || vy_;
    }
    /** Frames the sword is still out. */
    unsigned attacking() const
    {
        return attack_;
    }
    bool hurting() const
    {
        return hurt_ != 0;
    }
    unsigned hearts() const
    {
        return hp_;
    }
    bool has_key() const
    {
        return key_ != 0;
    }
    unsigned room() const
    {
        return room_;
    }
    unsigned floor_number() const
    {
        return floor_;
    }
    unsigned frame() const
    {
        return frame_;
    }
    unsigned long score() const
    {
        return score_;
    }
    /** 1 the treasure of the last floor is found, -1 fallen, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    unsigned char random();
    void load_room();
    Cell cell_at(int x, int y) const;
    bool solid(int x, int y) const;
    bool blocked(int x, int y) const;
    bool gate_ahead(int x, int y) const;
    void open_gate();
    bool change_room(int x, int y);
    void clear_cell(int x, int y);
    void next_floor();
    void take();
    void hurt_player();
    void try_move(int dx, int dy);
    void wander(Monster &monster);
    void strike(Monster &monster);
    void monsters_step();

    unsigned char cells_[WIDTH * HEIGHT];
    Monster monsters_[MONSTERS];
    unsigned char room_, floor_, taken_[ROOMS], slain_[ROOMS];
    unsigned char hp_, key_, attack_;
    bool enter_, swing_, dirty_;
    signed char vx_, vy_, face_x_, face_y_, outcome_;
    short x_, y_;
    unsigned short frame_, hurt_;
    unsigned long score_, seed_;
};

} // namespace crypt

#endif

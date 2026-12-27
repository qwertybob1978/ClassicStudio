#ifndef CMS_CPP_LEDGES_WORLD_HPP
#define CMS_CPP_LEDGES_WORLD_HPP

/* Ember Ledges, a single-screen platformer: collect every gem, then step through the door; spikes
 * and walking cinders cost a life, and a cinder can be stomped from above. A pure frame stepper:
 * tick() advances the world by one frame and the view reads the state afterwards. The screens and
 * the tuning come from assets through ledge_data.h, which only world.cpp includes. */

namespace ledges
{

const int WIDTH = 32;
const int HEIGHT = 21;
const int FOES = 3;

enum Cell { AIR, WALL, LEDGE, SPIKE, GEM, DOOR };

class Foe
{
  public:
    short x() const
    {
        return x_;
    }
    short y() const
    {
        return y_;
    }
    bool alive() const
    {
        return alive_;
    }

  private:
    friend class World;

    short x_, y_;
    short floor_y_; /* the height a hopping cinder walks at; y_ is where it is now */
    signed char dir_;
    bool alive_, hops_;
};

class World
{
  public:
    void reset();
    void tick();
    /** -1, 0 or 1. */
    void walk(int direction)
    {
        move_ = (signed char)direction;
    }
    void jump()
    {
        jump_ = true;
    }

    /** True when the next tick starts a jump. */
    bool about_to_jump() const
    {
        return jump_ && ground_;
    }
    Cell cell(int column, int row) const
    {
        return (Cell)cells_[row * WIDTH + column];
    }
    const Foe &foe(int index) const
    {
        return foes_[index];
    }
    short x() const
    {
        return x_;
    }
    short y() const
    {
        return y_;
    }
    int moving() const
    {
        return move_;
    }
    int facing() const
    {
        return face_;
    }
    bool on_ground() const
    {
        return ground_;
    }
    bool getting_ready() const
    {
        return pause_ != 0;
    }
    unsigned gems() const
    {
        return gems_;
    }
    unsigned level() const
    {
        return level_;
    }
    unsigned lives() const
    {
        return lives_;
    }
    unsigned walk_step() const
    {
        return walk_;
    }
    unsigned frame() const
    {
        return frame_;
    }
    unsigned long score() const
    {
        return score_;
    }
    /** 1 every level done, -1 out of lives, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    void load();
    Cell cell_at(int x, int y) const;
    bool solid(int x, int y) const;
    void die();
    void move_foe(Foe &foe);
    void walk_hero();
    void fall_and_jump();
    void meet_foes();

    unsigned char cells_[WIDTH * HEIGHT];
    Foe foes_[FOES];
    short x_, y_, start_x_, start_y_, vy_, vsub_;
    signed char move_, face_, outcome_;
    bool jump_, ground_;
    unsigned char gems_, level_, lives_, walk_;
    unsigned short frame_, pause_;
    unsigned long score_;
};

} // namespace ledges

#endif

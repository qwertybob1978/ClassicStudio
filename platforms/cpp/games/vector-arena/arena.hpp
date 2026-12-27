#ifndef CMS_CPP_ARENA_ARENA_HPP
#define CMS_CPP_ARENA_ARENA_HPP

/* Vector Arena: a ship turns and thrusts on a wrapping field and shoots rocks that come in waves.
 * The waves come from arena.cmdata through arena_data.h, which only arena.cpp includes. */

namespace arena
{

const int ROCKS = 12;

/** How a sortie stands. */
enum Ending { FLYING = -1, CLEARED, SHIP_LOST, QUIT };

struct Rock {
    short x, y, dx, dy;
    unsigned char live, spin; /* live: 0 gone, 1 a whole rock, 2 a fragment of a split one */
};

class Arena
{
  public:
    void start();
    /** One frame with the key pressed in it, or 0; quit is the host asking to end. */
    void step(int key, bool quit);

    short ship_x() const
    {
        return ship_x_;
    }
    short ship_y() const
    {
        return ship_y_;
    }
    unsigned char heading() const
    {
        return heading_;
    }
    /** Frames the shot still flies; 0 none. */
    unsigned shot_ticks() const
    {
        return shot_ticks_;
    }
    short shot_x() const
    {
        return shot_x_;
    }
    short shot_y() const
    {
        return shot_y_;
    }
    const Rock &rock(int index) const
    {
        return rocks_[index];
    }
    unsigned wave() const
    {
        return wave_;
    }
    unsigned lives() const
    {
        return lives_;
    }
    unsigned score() const
    {
        return score_;
    }
    Ending ending() const
    {
        return (Ending)ending_;
    }
    bool paused() const
    {
        return paused_;
    }

  private:
    void launch_wave();
    void split(int index);
    void fly(int key);
    void rocks_step();

    Rock rocks_[ROCKS];
    short ship_x_, ship_y_, shot_x_, shot_y_, shot_dx_, shot_dy_;
    unsigned char heading_, shot_ticks_, wave_, lives_, grace_;
    unsigned int score_;
    int ending_;
    bool paused_;
};

} // namespace arena

#endif

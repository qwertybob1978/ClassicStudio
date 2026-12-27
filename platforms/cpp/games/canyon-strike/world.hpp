#ifndef CMS_CPP_CANYON_WORLD_HPP
#define CMS_CPP_CANYON_WORLD_HPP

/* Canyon Strike, a horizontal scrolling shooter: the ship flies through a canyon whose ceiling and
 * floor come from the terrain table; the tile map scrolls one cell at a time. Drones fly waves,
 * gunners shoot back, hunters steer at the ship, rock is deadly and every canyon ends with a boss.
 * A pure frame stepper: tick() advances one frame. Positions are pixels inside the 256 x 160
 * playfield; the world is addressed in columns. Terrain, spawns and tuning come from assets through
 * canyon_data.h, which only world.cpp includes. */

namespace canyon
{

const int ROWS = 20; /* rows of the playfield, in cells */
const int ENEMIES = 3;
const int SHOTS = 2;
const int ENEMY_SHOTS = 2;

enum Kind { DRONE, GUNNER, HUNTER };

/** A shot; it is drawn while it is on. */
struct Shot {
    short x, y;
    bool on;
};

struct Enemy {
    short x, y, base;
    unsigned char kind, hp;
    bool on;
};

class World
{
  public:
    void reset();
    void tick();
    /** -1, 0 or 1 in each direction. */
    void steer_x(int direction)
    {
        vx_ = (signed char)direction;
    }
    void steer_y(int direction)
    {
        vy_ = (signed char)direction;
    }
    void fire()
    {
        fire_ = true;
    }
    /** True while a press of fire waits for a tick to use it. */
    bool firing() const
    {
        return fire_;
    }

    /** The first rock-free row of a world column, and the first row of its floor. */
    int ceiling(int column) const;
    int ground(int column) const;
    /** The world column at the left edge of the screen. */
    unsigned scroll() const
    {
        return scroll_;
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

    short ship_x() const
    {
        return ship_x_;
    }
    short ship_y() const
    {
        return ship_y_;
    }
    /** False while the ship blinks after being hit. */
    bool ship_shown() const
    {
        return outcome_ >= 0 && (!invulnerable_ || (frame_ & 4));
    }
    const Shot &shot(int index) const
    {
        return shots_[index];
    }
    const Shot &enemy_shot(int index) const
    {
        return enemy_shots_[index];
    }
    const Enemy &enemy(int index) const
    {
        return enemies_[index];
    }
    /** The boss; on while it flies. */
    const Shot &boss() const
    {
        return boss_;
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
    unsigned stage() const
    {
        return stage_;
    }
    /** 1 every canyon cleared, -1 shot down, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    bool rock(int px, int py) const;
    void place();
    void hurt();
    void spawn();
    void enemy_shoot(int x, int y);
    void next_stage();
    void move_ship();
    void shots_step();
    void hit_boss(Shot &shot);
    void enemies_step();
    void enemy_shots_step();
    void boss_step();

    Enemy enemies_[ENEMIES];
    Shot shots_[SHOTS], enemy_shots_[ENEMY_SHOTS], boss_;
    short ship_x_, ship_y_;
    unsigned char boss_hp_, boss_direction_, lives_, phase_, stage_;
    bool fire_, dirty_;
    signed char vx_, vy_, outcome_;
    unsigned short scroll_, frame_, invulnerable_, ready_;
    unsigned long score_;
};

} // namespace canyon

#endif

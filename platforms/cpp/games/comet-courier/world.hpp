#ifndef CMS_CPP_COMET_WORLD_HPP
#define CMS_CPP_COMET_WORLD_HPP

/* Comet Courier, a side-scrolling platformer: the world is a 96 x 24 tile map seen through a
 * 32 x 20 view. The courier runs, jumps (again while rising for a high jump, down to cut it short),
 * bounces on springs and shoots with limited ammunition. Crawlers patrol, drones chase, turrets
 * shoot; spikes and pits hurt. Collect the keycard, open the door and reach the exit. A pure frame
 * stepper: tick() advances one frame. Positions are pixels and a vertical speed in 1/16 pixel per
 * frame; moving is resolved one pixel at a time. The map and tuning come from assets through
 * comet_data.h, which only world.cpp includes.
 *
 * Map legend: # stone, = platform, ^ spikes, $ gem, K keycard, A ammunition, + health, S spring,
 * F checkpoint flag, L locked door, X exit, P start, c crawler, d drone, t turret. */

namespace comet
{

const int WIDTH = 96;
const int HEIGHT = 24;
const int VIEW_WIDTH = 32;
const int VIEW_HEIGHT = 20;
const int FOES = 10;
const int PLAYER_SHOTS = 3;
const int SHOTS = 5; /* three blaster shots, then two turret bolts */

enum Kind { CRAWLER, DRONE, TURRET };

struct Foe {
    short x;
    unsigned char y, kind, hp, cool;
    signed char direction;
};

struct Shot {
    short x;
    unsigned char y, life;
    signed char dx;
};

struct Courier {
    short x, vy;
    unsigned char y, hp, lives, ammo, gems, gems_total;
    signed char move, face;
    bool on_ground, has_key;
};

class World
{
  public:
    void reset();
    void tick();
    /** Runs left (-1) or right (1), looking that way. */
    void run(int direction)
    {
        s_.courier.move = (signed char)direction;
        s_.courier.face = (signed char)direction;
    }
    void stop()
    {
        s_.courier.move = 0;
    }
    void jump()
    {
        s_.want_up = true;
    }
    void duck()
    {
        s_.want_down = true;
    }
    void fire()
    {
        s_.want_fire = true;
    }

    /** The tile at a map cell as the game sees it: what was collected or opened is air. */
    char cell(int column, int row) const;
    bool flag_raised(int column, int row) const
    {
        return taken(column, row);
    }
    const Courier &courier() const
    {
        return s_.courier;
    }
    const Shot &shot(int index) const
    {
        return s_.shots[index];
    }
    int foe_count() const
    {
        return s_.foe_count;
    }
    const Foe &foe(int index) const
    {
        return s_.foes[index];
    }
    int camera_x() const
    {
        return s_.camera_x;
    }
    int camera_y() const
    {
        return s_.camera_y;
    }
    bool take_dirty()
    {
        bool was = s_.dirty;
        s_.dirty = false;
        return was;
    }
    void redraw_cells()
    {
        s_.dirty = true;
    }
    bool invulnerable() const
    {
        return s_.invulnerable != 0;
    }
    bool getting_ready() const
    {
        return s_.ready != 0;
    }
    unsigned frame() const
    {
        return s_.frame;
    }
    unsigned score() const
    {
        return s_.score;
    }
    /** 1 delivered, 2 delivered with every gem, -1 out of lives, 0 the game goes on. */
    int outcome() const
    {
        return s_.outcome;
    }

  private:
    bool taken(int column, int row) const;
    void take(int column, int row);
    bool solid(int column, int row) const;
    bool blocked(int x, int y) const;
    void camera();
    void respawn();
    void lose_life();
    void hurt();
    void pickup(int column, int row);
    void step_x(int direction);
    void jumping();
    void falling();
    void touching();
    void hero();
    void shoot();
    void shots_step();
    void turret(Foe &foe, int dx, int dy);
    void foes_step();

    struct State {
        Courier courier;
        Foe foes[FOES];
        Shot shots[SHOTS];
        unsigned char taken[(WIDTH * HEIGHT + 7) / 8];
        short vsub, start_x;
        unsigned short score, frame, ready, invulnerable;
        unsigned char start_y, camera_x, camera_y, fire_cool, foe_count;
        signed char outcome;
        bool dirty, boosted, want_up, want_down, want_fire;
    } s_;
};

} // namespace comet

#endif

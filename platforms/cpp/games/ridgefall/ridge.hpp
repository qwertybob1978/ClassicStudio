/* Ridgefall: a first person shooter in an open landscape (retro_terrain.h is the renderer, a C
 * library). This is the rules half: it knows no screen and no keyboard, only the keys held during a
 * tick. Every number is a table of ridge.cmdata and every object is placed on a map of
 * assets/terrain (ridge_data.h). */
#ifndef CMS_CPP_RIDGE_HPP
#define CMS_CPP_RIDGE_HPP

#include "ridge_data.h"
extern "C" {
#include "retro_terrain.h"
}

namespace ridge
{

/* The keys held during a tick. */
enum {
    KEY_FORWARD = 1,
    KEY_BACK = 2,
    KEY_LEFT = 4,
    KEY_RIGHT = 8,
    KEY_STRAFE_LEFT = 16,
    KEY_STRAFE_RIGHT = 32,
    KEY_LOOK_UP = 64,
    KEY_LOOK_DOWN = 128,
    KEY_FIRE = 256,
    KEY_WEAPON1 = 512,
    KEY_WEAPON2 = 1024,
    KEY_WEAPON3 = 2048,
    KEY_MAP = 4096
};
enum Ending { PLAYING, WIN, DEAD, TIMEUP, QUIT };
enum {
    OBJECT_START = 1,
    OBJECT_EXTRACTION,
    OBJECT_TARGET,
    OBJECT_DRONE,
    OBJECT_AMMO,
    OBJECT_HEALTH,
    OBJECT_BOOST
};
enum {
    PIC_TURRET,
    PIC_DRONE,
    PIC_AMMO,
    PIC_HEALTH,
    PIC_BEACON,
    PIC_BOOST,
    PIC_GRENADE,
    PIC_MINE,
    PIC_WRECK,
    PIC_WEAPON
};
enum { THINGS = 48, TICK_RATE = 18 };

/** A turret, a drone, something to pick up or the beacon. */
struct Thing {
    unsigned char type, alive, picture, wait;
    int hp;
    unsigned short x, y;
    int angle;
};

/** A grenade in the air or a mine on the ground. */
struct Charge {
    unsigned short x, y;
    int live;
};

/**
 * One mission: the player, the things on the map and the clock. It has no constructor, so that it
 * can live in static storage: call start() first. Positions are cells in 8.8 fixed point.
 */
class Game
{
public:
    void start(const rt_map &map, int mission);
    void tick(const rt_map &map, int keys);

    unsigned short x() const { return x_; }
    unsigned short y() const { return y_; }
    int angle() const { return angle_; }
    int look() const { return look_; }
    int health() const { return health_; }
    int weapon() const { return weapon_; }
    int ammo(int weapon) const { return ammo_[weapon]; }
    int targets() const { return targets_; }
    int mission() const { return mission_; }
    Ending ending() const { return ending_; }
    long ticks() const { return ticks_; }
    /** Whole seconds left. */
    long seconds_left() const { return (limit_ - ticks_) / TICK_RATE; }
    bool map_shown() const { return show_map_ != 0; }
    bool flash() const { return flash_ != 0; }
    bool hurt() const { return hurt_ != 0; }
    /** The message to show, or null. */
    const char *message() const { return message_time_ ? message_ : 0; }

    int things() const { return things_; }
    const Thing &thing(int i) const { return thing_[i]; }
    const Charge &grenade() const { return grenade_; }
    /** The height of the grenade in sixteenths of a height unit. */
    int grenade_height() const { return gz_; }
    const Charge &mine() const { return mine_; }

private:
    unsigned int random();
    void say(const char *text);
    bool sight(const rt_map &map, unsigned short ax, unsigned short ay, unsigned short bx,
               unsigned short by) const;
    void hit(Thing &thing, int damage);
    void blast(unsigned short x, unsigned short y, int weapon);
    void fire(const rt_map &map);
    void move(const rt_map &map, int dx, int dy);
    void enemy(const rt_map &map, Thing &thing);
    void walk(const rt_map &map, int keys);
    void collect(Thing &thing);

    Thing thing_[THINGS];
    Charge grenade_, mine_;
    const char *message_;
    long ticks_, limit_;
    int things_, angle_, look_, health_, weapon_, ammo_[3], cooldown_, boost_;
    int targets_, mission_, show_map_, flash_, hurt_, message_time_;
    int gz_, gvz_, gvx_, gvy_;
    unsigned short x_, y_, seed_;
    Ending ending_;
};

} // namespace ridge

#endif

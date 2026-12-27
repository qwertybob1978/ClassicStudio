/* Lantern Reach: trade between the lantern ports of a small reach and fight off raiders on the way.
 * The rules, ports, goods, raiders and every message are tables of lantern.cmdata (lantern_data.h);
 * the chart is the level chart.cmlevel (chart_level.h). The rules know no screen and no keys, only
 * actions. */
#ifndef CMS_CPP_LANTERN_REACH_HPP
#define CMS_CPP_LANTERN_REACH_HPP

#include "lantern_data.h"
extern "C" {
#include "cfg_controls.h"
}
#include "chart_level.h"

namespace lantern
{

enum { BODIES = 7, GOODS = 4 };
enum Mode { MODE_TITLE, MODE_DOCK, MODE_CHART, MODE_FLIGHT };
enum Kind { BODY_NONE, BODY_RAIDER, BODY_LANCER, BODY_POD, BODY_ROCK };
enum Ending { PLAYING = -1, WON, LOST, QUIT };

/** The bit of an action of controls.cmcfg. */
#define CMS_ACT(name) (1u << cfg_controls_action_##name)

/** A raider, a cargo pod or a rock in space. */
struct Body {
    long x, y, z;
    unsigned char kind, cool, spin;
    short hp;
};

/** A position seen from the ship: x right, y up, z ahead. */
struct Sight {
    long x, y, z;
};

/** A rule of the table by its number. */
int rule(int id);

/** The longest of the three distances. */
long reach(const Sight &at);

/**
 * The trader: the ship, its hold, and the leg between two ports. It has no constructor, so that it
 * can live in static storage: call start() first.
 */
class Reach
{
public:
    /** The title page of a new game. */
    void start();
    /** One frame with the actions held down. */
    void step(unsigned int actions);
    /** Ends the game because the player left the program. */
    void quit() { ending_ = QUIT; }

    long price(unsigned char at_port, unsigned char good) const;
    int cargo_used() const;
    /** The chart cell of a port: the level holds the digit '1' + port number. */
    static void chart_place(unsigned char which, unsigned char &x, unsigned char &y);
    static int chart_distance(unsigned char a, unsigned char b);
    /** A world position as the ship sees it. */
    Sight seen(long x, long y, long z) const;
    Sight seen(const Body &body) const { return seen(body.x, body.y, body.z); }
    Sight beacon() const { return seen(beacon_x_, beacon_y_, beacon_z_); }

    Mode mode() const { return mode_; }
    int ending() const { return ending_; }
    long credits() const { return credits_; }
    int hull() const { return hull_; }
    int kills() const { return kills_; }
    int heat() const { return heat_; }
    unsigned char port() const { return port_; }
    unsigned char dest() const { return dest_; }
    unsigned char cursor() const { return cursor_; }
    unsigned char yaw() const { return yaw_; }
    unsigned char pitch() const { return pitch_; }
    unsigned char speed() const { return speed_; }
    unsigned char flash() const { return flash_; }
    unsigned char hurt() const { return hurt_; }
    unsigned char cargo(int good) const { return cargo_[good]; }
    unsigned char message() const { return message_; }
    bool message_shown() const { return message_time_ != 0; }
    const Body &body(int i) const { return bodies_[i]; }

private:
    unsigned short random(unsigned short range);
    void say(unsigned char id);
    void spawn(unsigned char kind, long x, long y, long z);
    void launch();
    void damage(int amount);
    void shoot();
    void move_bodies();
    void fly(unsigned int actions);
    void trade(unsigned int actions);

    Body bodies_[BODIES];
    long ship_x_, ship_y_, ship_z_, beacon_x_, beacon_y_, beacon_z_, credits_;
    int hull_, ending_, kills_, heat_;
    unsigned short seed_;
    unsigned char port_, dest_, cursor_, yaw_, pitch_, speed_, flash_, hurt_, turn_time_,
        tilt_time_, message_, message_time_;
    signed char turn_dir_, tilt_dir_;
    unsigned char cargo_[GOODS];
    Mode mode_;
};

} // namespace lantern

#endif

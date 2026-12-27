/* Thistle Raid: fly a lone crop-duster turned bomber up a river valley, knock out the occupiers'
 * stores and get back down on the strip. The four valleys are the levels mission1.cmlevel to
 * mission4.cmlevel (the bottom row is where the flight starts), every number and message is a table
 * of thistle.cmdata (thistle_data.h). The rules know no screen and no keys, only actions. */
#ifndef CMS_CPP_THISTLE_RAID_HPP
#define CMS_CPP_THISTLE_RAID_HPP

#include "thistle_data.h"
extern "C" {
#include "cfg_controls.h"
}
#include "mission1_level.h"
#include "mission2_level.h"
#include "mission3_level.h"
#include "mission4_level.h"

namespace thistle
{

enum {
    MAP_WIDTH = MISSION1_LEVEL_WIDTH,
    MAP_HEIGHT = MISSION1_LEVEL_HEIGHT,
    BOMBS = 4,
    SHOTS = 6,
    SHELLS = 4,
    BLASTS = 4,
    MISSIONS = 4
};
enum Mode { MODE_TITLE, MODE_PLAY, MODE_BRIEF };
enum Flight { ON_GROUND, IN_AIR };
enum Ending { PLAYING = -1, WON, LOST, QUIT };

/* The length of a valley in world units. */
const long LENGTH = static_cast<long>(MAP_HEIGHT) * 16;

/** The bit of an action of controls.cmcfg. */
#define CMS_ACT(name) (1u << cfg_controls_action_##name)

/** A bomb, a gun round, a flak burst or an explosion: along the valley, across and up. */
struct Drop {
    long along;
    short across, height;
    unsigned char live, speed, life;
};

/** The map wraps along the valley, so a missed target comes round again. */
long wrap(long along);

/** A rule of the table by its number. */
int rule(int id);

/**
 * The raid: the valley, the plane and what is in the air. It has no constructor, so that it can live
 * in static storage: call start() first.
 */
class Raid
{
public:
    /** The title page of a new raid. */
    void start();
    /** One frame with the actions held down. */
    void step(unsigned int actions);
    /** Ends the raid because the player left the program. */
    void quit() { ending_ = QUIT; }

    /** The cell `row` cells along the valley and `column` across. */
    char cell(int row, int column) const;
    /** The kind of target or obstacle of a map character, or -1. */
    static int kind_of(char c);
    int quota() const;

    Mode mode() const { return mode_; }
    Flight flight() const { return flight_; }
    int ending() const { return ending_; }
    long along() const { return along_; }
    short across() const { return across_; }
    short altitude() const { return altitude_; }
    short bomb_count() const { return bomb_count_; }
    short ammunition() const { return ammo_; }
    short fuel() const { return fuel_; }
    long score() const { return score_; }
    unsigned char mission() const { return mission_; }
    unsigned char speed() const { return speed_; }
    unsigned char armor() const { return armor_; }
    unsigned char lives() const { return lives_; }
    unsigned char done() const { return done_; }
    unsigned char message() const { return message_; }
    bool message_shown() const { return message_time_ != 0; }
    unsigned char bank() const { return bank_; }
    unsigned char hit_flash() const { return hit_flash_; }

    const Drop &bomb(int i) const { return bombs_[i]; }
    const Drop &shot(int i) const { return shots_[i]; }
    const Drop &shell(int i) const { return shells_[i]; }
    const Drop &blast(int i) const { return blasts_[i]; }

private:
    unsigned short random(unsigned short range);
    void say(unsigned char id);
    void set_cell(int row, int column, char value);
    void find_strip(int &row, int &column) const;
    void park();
    void load_mission();
    void explode(long along, short across);
    void crash();
    bool hit_cell(int row, int column, bool strafe);
    void drop_bomb();
    void fire_guns();
    void move_weapons();
    void flak();
    void fly(unsigned int actions);

    char map_[MAP_HEIGHT][MAP_WIDTH];
    Drop bombs_[BOMBS], shots_[SHOTS], shells_[SHELLS], blasts_[BLASTS];
    long along_, score_;
    short across_, altitude_, bomb_count_, ammo_, fuel_;
    unsigned short seed_;
    unsigned int ticks_;
    unsigned char mission_, speed_, armor_, lives_, done_, message_, message_time_, bank_,
        hit_flash_;
    Mode mode_;
    Flight flight_;
    int ending_;
};

} // namespace thistle

#endif

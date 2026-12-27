#ifndef CMS_CPP_RACE_WORLD_HPP
#define CMS_CPP_RACE_WORLD_HPP

/* Sunset Circuit, a pseudo-3D racing game. The road is projected band by band from the track of the
 * Track editor (race_track.h); tuning is race.cmdata (race_data.h). No floating point: positions
 * are 16-bit in sixteenths of a slice, sideways positions in 1/1024 of the road half width. The
 * clock counts frames, so a slow machine plays the same race, only slower.
 *
 * Line k below the horizon (k = 1 at the horizon, LINES at the bottom) shows the road ZK / k
 * sixteenth slices ahead. Going outwards, the curve of the segment under each band accumulates
 * twice (heading, then offset) and the hill once (height); both are scaled by k.
 *
 * The reduced edition (the Amiga, as in the C game): bands are one tile row, the road is drawn from
 * tiles, there are no hills, and fewer things are shown. */

#if !defined(RACE_REDUCED) && (defined(__amigaos__) || defined(AMIGA))
#define RACE_REDUCED 1
#endif

namespace race
{

#ifdef RACE_REDUCED
const int BAND = 8;
const int RIVAL_SPRITES = 2;
const int OBJECT_SPRITES = 5;
#else
const int BAND = 2;
const int RIVAL_SPRITES = 4;
const int OBJECT_SPRITES = 9;
#endif
const int LINES = 104;
const int HORIZON = 88;
const int BANDS = LINES / BAND;
const int MAX_RIVALS = 4;
const int MAX_OBJECTS = 128;

enum State { COUNTING, RACING, OVER };
enum Kind { PALM, SIGN, BOARD };

struct Car {
    unsigned short pos, off, speed, frac, want;
    short x, lane;
    unsigned char segment, lap, done;
};

/** One band of the projected road: nearest first. */
struct Slice {
    short center, half_width, top, bottom;
    unsigned char parity; /* bit 0: the stripe; bit 1: hidden behind a hill */
};

/** A sideways position as percent of the road half width. */
short percent(short x);

class World
{
  public:
    /** Fills what depends only on the track. Once, before the first reset(). */
    void init();
    void reset();
    void tick();
    /** Fills the road slices for the drawing. */
    void project();

    void steer(int by)
    {
        if ((by < 0 && steer_ > -3) || (by > 0 && steer_ < 3)) {
            steer_ = (signed char)(steer_ + by);
        }
    }
    /** True when the throttle was not already open. */
    bool accelerate()
    {
        bool was = throttle_ != 0;
        throttle_ = 1;
        brake_ = 0;
        return !was;
    }
    void brake()
    {
        brake_ = 5;
    }
    void coast()
    {
        throttle_ = 0;
        steer_ = 0;
    }

    /** Where something distance ahead at percent lat of the half width stands: sets the screen x of
     * its centre and y of its base and returns its line (larger is nearer), or 0 when not visible.
     */
    int screen(unsigned short distance, short lat, short &x, short &y) const;
    unsigned short distance_to(unsigned short position) const;

    const Slice &slice(int band) const
    {
        return road_[band];
    }
    const Car &player() const
    {
        return player_;
    }
    int rivals() const
    {
        return rival_count_;
    }
    const Car &rival(int index) const
    {
        return rivals_[index];
    }
    static int objects();
    unsigned short object_position(int index) const
    {
        return object_position_[index];
    }
    static short object_offset(int index);
    Kind object_kind(int index) const;
    /** The first roadside object that is not behind the player. */
    int next_object() const
    {
        return next_object_;
    }
    static int laps();
    /** 1 + the number of rivals that are ahead of the player. */
    int rank() const;

    State state() const
    {
        return (State)state_;
    }
    unsigned countdown() const
    {
        return count_;
    }
    unsigned frame() const
    {
        return frame_;
    }
    unsigned crashing() const
    {
        return crash_;
    }
    unsigned bumping() const
    {
        return bump_;
    }
    int time_left() const
    {
        return time_;
    }
    unsigned checkpoint() const
    {
        return checkpoint_;
    }
    const char *message() const
    {
        return message_;
    }
    unsigned long score() const
    {
        return score_;
    }
    /** 1 on the podium, -1 out of time, -2 not on the podium, -3 wrecked, 0 the race goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    void place(Car &car, unsigned short position);
    int advance(Car &car);
    void say(const char *text);
    void finish();
    void passed(int segment);
    void crashed();
    void drive();
    void hit_objects(bool &hit);
    void decide(int index);
    void rivals_step();
    void bump_step();

    Car player_, rivals_[MAX_RIVALS];
    Slice road_[BANDS];
    unsigned short depth_[BANDS], step_[BANDS];
    unsigned short object_position_[MAX_OBJECTS];
    unsigned char kind_[8];
    unsigned short next_object_, ignored_object_;
    unsigned short count_, frame_, crash_, message_time_, bump_;
    unsigned long score_;
    const char *message_;
    short time_;
    unsigned char state_, seconds_, checkpoint_, crashes_, lap_segment_, throttle_, brake_,
        rival_count_;
    signed char steer_, outcome_;
};

} // namespace race

#endif

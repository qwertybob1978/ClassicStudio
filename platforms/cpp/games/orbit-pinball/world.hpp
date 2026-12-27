#ifndef CMS_CPP_PINBALL_WORLD_HPP
#define CMS_CPP_PINBALL_WORLD_HPP

/* Orbit Pinball, a vertically scrolling table of 24 x 72 cells: the view follows the ball. All
 * physics is integer 8.8 fixed point (positions and speeds in 1/256 pixel, speeds per frame), so
 * the same keys on the same frames always give the same game. The tile map is what is drawn and the
 * segments are what bounces the ball; both come from pinball.cmdata through pinball_data.h, which
 * only world.cpp includes.
 *
 * Each frame is cut into substeps. In a step the ball moves by its speed / substeps and is pushed
 * out of every segment and circle it overlaps; its speed is reflected about the contact normal with
 * the restitution of the surface and, for bumpers, slingshots and a rising flipper, gets a kick. A
 * pure frame stepper: tick() advances one frame and the view reads the state. */

namespace pinball
{

const int COLUMNS = 24;
const int ROWS = 72;
const int VIEW_ROWS = 23;
const int BUMPERS = 6;
const int TARGETS = 3;
const int TOP_LANES = 3;

enum State { WAIT, PLAY, BONUS, OVER };
enum Message { NO_MESSAGE, SKILL, SAVED, TILT, MULTIPLIER, BANK, ORBIT };
/** What happened; the order of the effects of pinball.cmsound. */
enum Event { NOTHING, FLIP, BUMP, SLING, TARGET, LANE, LAUNCH, DRAIN, BONUS_COUNTED, TILTED };

/* Tile ids of the map, in the order of the art. */
enum Tile {
    FELT,
    STAR,
    SOLID,
    WALL,
    RAIL,
    SLING_PLAIN,
    SLING_LIT,
    TARGET_UP,
    TARGET_DOWN,
    LANE_OFF,
    LANE_ON,
    ORBIT_OFF,
    ORBIT_ON,
    BONUS_OFF,
    BONUS_ON,
    BUMPER /* 4 unlit tiles (top left, top right, bottom left, bottom right), then 4 lit */
};

class World
{
  public:
    void reset();
    void tick();

    /* A flipper key holds the flipper up for some frames, so key repeat keeps it up. */
    void flip_left();
    void flip_right();
    /** Charges the plunger while it is held; letting go launches. */
    void plunge();
    /** Shakes the table; too many nudges tilt it. */
    void nudge();

    /** The event of the last frames, forgotten once read. */
    Event take_event()
    {
        Event event = event_;
        event_ = NOTHING;
        return event;
    }
    const unsigned char *map_row(int row) const
    {
        return map_ + row * COLUMNS;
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
    /** The top row of the view. */
    int camera_row() const
    {
        return camera_row_;
    }
    long ball_x() const
    {
        return x_;
    }
    long ball_y() const
    {
        return y_;
    }
    unsigned charge() const
    {
        return charge_;
    }
    /** How far a flipper is up, in quarter steps (0 to 24). */
    unsigned flipper(int side) const
    {
        return flipper_[side];
    }
    static int flipper_x(int side);
    static int flipper_y(int side);
    static unsigned plunge_max();
    static unsigned balls();
    static unsigned long target_score();
    /** What the bonus is worth now. */
    unsigned long bonus_award() const;

    State state() const
    {
        return (State)state_;
    }
    Message message() const
    {
        return (Message)message_;
    }
    unsigned ball() const
    {
        return ball_;
    }
    unsigned multiplier() const
    {
        return multiplier_;
    }
    bool ball_save() const
    {
        return save_ != 0;
    }
    unsigned long score() const
    {
        return score_;
    }
    unsigned long last_bonus() const
    {
        return last_bonus_;
    }
    /** 1 the goal was reached, -1 it was not, 0 the game goes on. */
    int outcome() const
    {
        return outcome_;
    }

  private:
    void set(int column, int row, int tile);
    void set_sling(int side, bool lit);
    void show_targets();
    void show_lanes();
    void show_bumper(int index);
    void build_map();
    void new_ball();
    void add_bonus(int steps);
    void say(Message message);
    bool hit_segment(int ax, int ay, int bx, int by, int rest, long kick, long surface,
                     bool one_way);
    void hit_bumper(int index);
    void flipper_tip(int side, int &tx, int &ty) const;
    void target_hit(int segment);
    void collide();
    void move_flippers(int substeps);
    void lane_hit(int lane);
    void sense();
    void launch();
    void drain();
    void next_ball();
    void follow();
    void limit_speed();
    void step_ball();
    void timers();
    void wait_for_plunger();
    void unstick();

    unsigned char map_[COLUMNS * ROWS];
    long x_, y_, vx_, vy_, contact_; /* contact_: the position along the last segment hit, 0..256 */
    unsigned char state_, ball_, charge_, plunge_hold_, left_hold_, right_hold_, multiplier_;
    unsigned char bonus_index_, flipper_[2], flipper_rising_[2];
    unsigned char bumper_lit_[BUMPERS], sling_lit_[2], target_up_[TARGETS], lane_lit_[TOP_LANES];
    unsigned char bumper_hits_, nudges_, skill_, skill_lock_, orbit_wait_, bonus_wait_;
    unsigned char message_, stuck_direction_, camera_row_;
    Event event_;
    bool tilt_, rolled_over_, dirty_;
    unsigned short frame_, timer_, save_, skill_left_, message_timer_, nudge_decay_, stuck_;
    unsigned long score_, last_bonus_;
    signed char outcome_;
};

} // namespace pinball

#endif

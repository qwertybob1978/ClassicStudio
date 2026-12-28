/* Mars Conquest: the battle. The map, the units and buildings, harvesting, building, fighting, path
 * finding and the Syndicate. It knows no screen and no keys. The numbers come from the game's data
 * files (mars_data.h, mars_maps.h, tech_table.h, mars_edition.h). */
#ifndef CMS_CPP_MARS_WORLD_HPP
#define CMS_CPP_MARS_WORLD_HPP

#include "mars_edition.h"
#include "mars_data.h"

/* The maps (mars_maps.h) are included by world.cpp alone: they are large, and every file that
 * includes them has a copy of its own. */
struct MarsMap;

namespace mars
{

enum { NONE = 255 };
enum {
    GROUP_BYTES = (MARS_CAP + 7) / 8,
    STEP = 80,
    PATH_BYTES = 12,
    PATH_STEPS = PATH_BYTES * 4,
    ROUTE =
        1, /* a straight line was blocked: follow searched routes until the destination changes */
    SEEK = 2, /* waiting for the path search */
    CELLS = MARS_SIZE * MARS_SIZE,
    FLOW_QUEUE = 256,
    FLOW_BUDGET = 160,
    ROW_BYTES = (MARS_SIZE + 1) / 2,
    FOG_BYTES = (CELLS + 7) / 8
};
const unsigned int NO_CELL = 65535U;
/** The ending of a battle that the player left. A win is 2 * mission, a defeat 2 * mission + 1. */
const int QUIT = 2 * MARS_MISSIONS;

enum Order { IDLE, MOVE, ATTACK, WORK };
enum Event {
    EVENT_NONE,
    EVENT_HARVEST,
    EVENT_COMPLETE,
    EVENT_READY,
    EVENT_PLACED,
    EVENT_SHOT,
    EVENT_EXPLOSION,
    EVENT_ALARM
};

/* A unit stands on exactly one cell and hops to the next when its movement phase is full, so two
 * units can never be caught half way into each other's cells. dest is where it walks now, goal
 * where its attack order leads. The layout is that of the saved game. */
struct Actor {
    unsigned short hp, dest, goal;
    unsigned char x, y, type, team, order, target, phase, reload, load, wait, blocked, flags,
        length, at;
};

struct Production {
    unsigned short left;
    unsigned char type, x, y;
};

struct Side {
    unsigned short credits, mined;
    unsigned char owned[TECH_COUNT];
    short power;
    unsigned char upgrade;
    Production queue;
};

/** One mission in progress. It has no constructor, so it can live in static storage: reset() first.
 */
class World
{
  public:
    /** Before the first mission: nothing is decided yet. */
    void clear_ending()
    {
        end_ = -1;
    }
    void reset(unsigned char mission);
    /** One step of the simulation. */
    void tick();

    /* Commands of the player. */
    void select(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, bool fleet);
    /** Gives an order to the selected units, aimed at a cell. */
    void order(unsigned char action, unsigned int cell);
    bool produce(unsigned char team, unsigned char type, unsigned char x, unsigned char y);
    void leave()
    {
        end_ = QUIT;
    }
    void research(unsigned char team);
    /** Keeps (store) or recalls a group of units. */
    void group(unsigned char number, bool store);

    /* The map. */
    unsigned char size() const
    {
        return size_;
    }
    unsigned int cell(unsigned char x, unsigned char y) const;
    unsigned char cell_x(unsigned int id) const;
    unsigned char cell_y(unsigned int id) const;
    unsigned char tile(unsigned int id) const;
    bool ground(unsigned int id) const;
    bool explored(unsigned int id) const;
    bool beacon_at(unsigned int id) const;
    /** What stands on a cell: 0, or 1 + the actor, with 128 added for a building. */
    unsigned char occupant(unsigned int id) const
    {
        return occ_[id];
    }
    unsigned char distance(unsigned int a, unsigned int b) const;

    /* The armies. */
    const Actor &actor(int i) const
    {
        return actors_[i];
    }
    const Side &side(int team) const
    {
        return sides_[team];
    }
    bool selected(int i) const;
    bool available(unsigned char team, unsigned char type) const;
    unsigned char headquarters(int team) const
    {
        return heads_[team];
    }
    /** The side this machine plays. */
    unsigned char me() const
    {
        return me_;
    }
    /** Two players on two machines: no computer opponent. Call before reset(). */
    void set_players(bool versus, unsigned char me)
    {
        versus_ = versus;
        me_ = me;
    }
    bool versus() const
    {
        return versus_;
    }
    /** The random number that moves with every step, for comparing two machines. */
    unsigned short random_state() const
    {
        return rng_;
    }

    /** What one player has selected and keeps in groups; the two-machine edition swaps them. */
    void save_selection(unsigned char *selection, unsigned char (*groups)[GROUP_BYTES]) const;
    void load_selection(const unsigned char *selection, const unsigned char (*groups)[GROUP_BYTES]);
    /** The fallen and the other side leave the selection and the groups. */
    void prune_selection(unsigned char side);

    unsigned char mission() const
    {
        return mission_;
    }
    unsigned char objective() const
    {
        return objective_;
    }
    unsigned short goal() const
    {
        return goal_value_;
    }
    unsigned short ticks() const
    {
        return ticks_;
    }
    Event event() const
    {
        return static_cast<Event>(event_);
    }
    int ending() const
    {
        return end_;
    }
    const MarsMap &map() const
    {
        return *map_;
    }
    const MarsEconomy &economy() const
    {
        return *econ_;
    }

  private:
    friend class SaveFile;

    /* world.cpp */
    unsigned char gap(unsigned int cell, unsigned char index) const;
    void reveal(const Actor &a);
    bool fits(unsigned char type, unsigned char x, unsigned char y, bool build) const;
    void occupy(unsigned char index, unsigned char marker);
    void go(Actor &a, unsigned int cell);
    unsigned char spawn(unsigned char type, unsigned char side, unsigned char x, unsigned char y);
    void destroy(unsigned char i);
    static bool have(const Side &side, unsigned char id);
    bool adjacent(unsigned char team, unsigned char type, unsigned char x, unsigned char y) const;
    unsigned char near_spawn(unsigned char team, unsigned char type, unsigned char producer);
    void build_tick(unsigned char team);
    unsigned char closest(const Actor &a, unsigned char type, unsigned char team) const;
    unsigned char find_ore(const Actor &a) const;
    void harvest(Actor &a);
    void fire(Actor &a);
    void decide(unsigned char i);
    bool enemy_buildings() const;
    bool on_beacon() const;
    bool won() const;
    void forget_routes();
    void occupy_all();

    /* paths.cpp */
    void load_terrain(const unsigned char *data);
    bool open(unsigned int id) const;
    unsigned int neighbor(unsigned int id, unsigned char direction) const;
    void flow_source(unsigned int cell);
    bool is_goal(unsigned int cell) const;
    void flow_start(unsigned int goal);
    void flow_expand(unsigned int origin, bool enqueue);
    bool flow_spread();
    unsigned char flow_direction(unsigned int cell) const;
    unsigned int straight(unsigned int here, unsigned int goal) const;
    unsigned int next_step(unsigned char i) const;
    static void arrive(Actor &a);
    void place_unit(unsigned char i, unsigned int cell);
    void move(unsigned char i);
    static void give_up(Actor &a);
    void search_tick();

    /* ai.cpp */
    bool ai_site(unsigned char type);
    static bool ai_soldier(const Actor &a);
    bool ai_hurt(const Actor &a) const;
    void ai_attack(Actor &a, unsigned int cell);
    bool ai_ready(const Actor &a) const;
    void ai_build();
    void ai_tick();

    Actor actors_[MARS_CAP];
    unsigned char paths_[MARS_CAP][PATH_BYTES];
    Side sides_[2];
    unsigned short ore_[16];
    unsigned char fog_[2][FOG_BYTES];
    unsigned char selection_[GROUP_BYTES], groups_[4][GROUP_BYTES];
    unsigned char occ_[CELLS];
    unsigned char terrain_[ROW_BYTES * MARS_SIZE];
    unsigned char flow_[(CELLS + 3) / 4], flow_seen_[(CELLS + 7) / 8];
    unsigned short queue_[FLOW_QUEUE];
    const MarsMap *map_;
    const MarsEconomy *econ_;
    const MarsAi *enemy_;
    unsigned short ticks_, due_, enemy_goal_, threat_, goal_value_, rng_;
    unsigned short head_, count_, tail_, flow_goal_, sweep_;
    unsigned char mission_, objective_, decision_, wave_, call_, heads_[2], event_, seeker_,
        searching_, overflow_, changed_, size_, shift_;
    signed char end_;
    bool versus_;
    unsigned char me_;
};

/* A bit of a bit set. */
inline bool bit(const unsigned char *bits, unsigned int id)
{
    return (bits[id >> 3] & (1U << (id & 7))) != 0;
}

inline void set_bit(unsigned char *bits, unsigned int id)
{
    bits[id >> 3] = static_cast<unsigned char>(bits[id >> 3] | (1U << (id & 7)));
}

inline unsigned int World::cell(unsigned char x, unsigned char y) const
{
    return shift_ ? (static_cast<unsigned int>(y) << shift_) + x
                  : static_cast<unsigned int>(y) * size_ + x;
}

inline unsigned char World::cell_x(unsigned int id) const
{
    return static_cast<unsigned char>(shift_ ? id & (size_ - 1) : id % size_);
}

inline unsigned char World::cell_y(unsigned int id) const
{
    return static_cast<unsigned char>(shift_ ? id >> shift_ : id / size_);
}

inline unsigned char World::tile(unsigned int id) const
{
    return static_cast<unsigned char>((terrain_[id >> 1] >> ((id & 1) << 2)) & 15);
}

inline bool World::ground(unsigned int id) const
{
    unsigned char t = tile(id);
    return t != 5 && t != 6;
}

inline bool World::explored(unsigned int id) const
{
    return bit(fog_[me()], id);
}

inline bool World::selected(int i) const
{
    return bit(selection_, static_cast<unsigned int>(i));
}

} // namespace mars

#endif

/* Metro Planner: the city simulation. Integer maths only, one seeded generator, no platform calls.
 * The tables (tool costs, rates, scenarios, starting terrain) come from metro.cmdata through
 * metro_data.h, so editing the Data tables changes the rules. */
#ifndef CMS_CPP_METRO_CITY_HPP
#define CMS_CPP_METRO_CITY_HPP

#include "metro_data.h"

#ifndef RETRO_QUIT
#define RETRO_QUIT 257
#endif

namespace metro
{

enum { WIDTH = 32, HEIGHT = 18, CELLS = 576, HISTORY = 12, NOTE_LENGTH = 32 };
enum Kind {
    GRASS,
    WATER,
    FOREST,
    ROAD,
    HOUSING,
    SHOPS,
    INDUSTRY,
    WIRE,
    PLANT,
    PARK,
    POLICE,
    FIRE_DEPT,
    RUBBLE,
    BURNING
};
enum { POWERED = 1, BY_ROAD = 2, POLICED = 4, FIRE_COVERED = 8 };
enum Tool {
    TOOL_RES,
    TOOL_COM,
    TOOL_IND,
    TOOL_ROAD,
    TOOL_WIRE,
    TOOL_PLANT,
    TOOL_PARK,
    TOOL_POLICE,
    TOOL_FIRE,
    TOOL_BULL,
    TOOL_COUNT
};
enum Ending { PLAYING = -1, WIN, BANKRUPT, DISMISSED, QUIT };
/* What happened, the louder the higher: the sound of the program. */
enum Event { EVENT_NONE, EVENT_CLICK, EVENT_BUILD, EVENT_ALARM, EVENT_ERROR };
enum ViewMode {
    VIEW_NORMAL,
    VIEW_POWER,
    VIEW_POLLUTION,
    VIEW_CRIME,
    VIEW_VALUE,
    VIEW_COUNT
};

/**
 * The city and the commands of the mayor. It has no constructor, so that it can live in static
 * storage: call start() first.
 */
class City
{
public:
    void start(unsigned char scenario);
    /** One key of the player. */
    void key(int code);
    /** One month. */
    void tick();
    void move_to(unsigned char x, unsigned char y);

    unsigned char kind(unsigned short i) const { return kind_[i]; }
    unsigned char level(unsigned short i) const { return level_[i]; }
    bool has(unsigned short i, unsigned char flag) const { return (flags_[i] & flag) != 0; }
    unsigned char land_value(unsigned short i) const { return value_[i]; }
    unsigned char pollution(unsigned short i) const { return pollution_[i]; }
    unsigned char crime(unsigned short i) const;

    unsigned short months() const { return months_; }
    unsigned short population() const { return population_; }
    unsigned short shop_jobs() const { return shop_jobs_; }
    unsigned short industry_jobs() const { return industry_jobs_; }
    unsigned short roads() const { return roads_; }
    unsigned short history(int i) const { return history_[i]; }
    long funds() const { return funds_; }
    signed char housing_demand() const { return demand_res_; }
    signed char shop_demand() const { return demand_com_; }
    signed char industry_demand() const { return demand_ind_; }
    unsigned char cursor_x() const { return cursor_x_; }
    unsigned char cursor_y() const { return cursor_y_; }
    unsigned char tool() const { return tool_; }
    unsigned char scenario() const { return scenario_; }
    unsigned char view() const { return view_; }
    unsigned char approval() const { return approval_; }
    unsigned char tax() const { return tax_; }
    bool running() const { return running_ != 0; }
    bool quit() const { return quit_ != 0; }
    int ending() const { return ending_; }
    const char *note() const { return note_; }
    unsigned char event() const { return event_; }

    /** The loudest event since the last call. */
    unsigned char take_event();
    /** True when the picture changed since the last call. */
    bool take_dirty();
    void touch() { dirty_ = 1; }

private:
    unsigned char random_byte();
    unsigned short random_word();
    unsigned char random_percent();
    void say(const char *text, unsigned char event);
    void refresh_network();
    void update_maps();
    void splat(unsigned char *map, unsigned char x, unsigned char y, unsigned char radius,
               int strength, int sign);
    void cover(unsigned char x, unsigned char y, unsigned char radius, unsigned char flag);
    void count();
    void compute_demand();
    void grow(unsigned char cap);
    void burn();
    void disaster();
    void finance();
    void judge();
    void apply_tool();
    void move(int dx, int dy);

    unsigned char kind_[CELLS];
    unsigned char level_[CELLS];
    unsigned char flags_[CELLS];
    unsigned char value_[CELLS];
    unsigned char pollution_[CELLS];
    unsigned short queue_[CELLS];
    unsigned short rng_, months_, population_, shop_jobs_, industry_jobs_, roads_;
    unsigned short history_[HISTORY];
    long funds_, income_, upkeep_;
    signed char demand_res_, demand_com_, demand_ind_;
    unsigned char cursor_x_, cursor_y_, tool_, scenario_, view_, low_months_;
    unsigned char pollution_average_, crime_average_, approval_, jam_, unemployment_;
    unsigned char tax_, running_, dirty_, plants_, event_, quit_;
    int ending_;
    char note_[NOTE_LENGTH + 1];
};

} // namespace metro

#endif

/* Metro Planner: the rules. The order of the steps of a month is documented in the developer
 * manual. */
#include "city.hpp"

#include <stdio.h>

#if TOOLS_COUNT != 10 || SCENARIOS_COUNT < 1 || TERRAIN_COUNT != 18 * SCENARIOS_COUNT ||           \
    TUNING_COUNT != 1
#error Metro Planner needs 10 tools, 18 terrain rows for each scenario, 1 tuning row and a scenario
#endif

namespace metro
{

namespace
{

const unsigned char TOOL_KIND[TOOL_COUNT] = {HOUSING, SHOPS, INDUSTRY, ROAD,      WIRE,
                                             PLANT,   PARK,  POLICE,   FIRE_DEPT, GRASS};

inline const tuning_row &tune()
{
    return tuning[0];
}

inline unsigned short index_of(int x, int y)
{
    return static_cast<unsigned short>(y * WIDTH + x);
}

inline signed char clamp100(int value)
{
    return static_cast<signed char>(value > 100 ? 100 : value < -100 ? -100 : value);
}

inline unsigned char clamp_byte(int value)
{
    return static_cast<unsigned char>(value < 0 ? 0 : value > 255 ? 255 : value);
}

inline bool is_zone(unsigned char k)
{
    return k == HOUSING || k == SHOPS || k == INDUSTRY;
}

/* Which cells carry power: plants, power lines and every building; roads, rubble and open land
 * do not. */
inline bool conducts(unsigned char k)
{
    return k == WIRE || k == PLANT || k == PARK || k == POLICE || k == FIRE_DEPT || is_zone(k);
}

inline bool burnable(unsigned char k)
{
    return conducts(k);
}

/* The neighbour of a cell in one of the four directions; false at the edge of the map. */
bool neighbour(unsigned short i, int direction, unsigned short &n)
{
    int x = i % WIDTH, y = i / WIDTH;
    if (direction == 0) {
        if (x == 0) {
            return false;
        }
        n = static_cast<unsigned short>(i - 1);
    } else if (direction == 1) {
        if (x == WIDTH - 1) {
            return false;
        }
        n = static_cast<unsigned short>(i + 1);
    } else if (direction == 2) {
        if (y == 0) {
            return false;
        }
        n = static_cast<unsigned short>(i - WIDTH);
    } else {
        if (y == HEIGHT - 1) {
            return false;
        }
        n = static_cast<unsigned short>(i + WIDTH);
    }
    return true;
}

unsigned short people(unsigned char k, unsigned char l)
{
    const tuning_row &t = tune();
    if (l == 0) {
        return 0;
    }
    if (k == HOUSING) {
        return l == 1 ? t.res1 : l == 2 ? t.res2 : t.res3;
    }
    if (k == SHOPS) {
        return l == 1 ? t.com1 : l == 2 ? t.com2 : t.com3;
    }
    return l == 1 ? t.ind1 : l == 2 ? t.ind2 : t.ind3;
}

unsigned char upkeep_of(unsigned char k)
{
    int t;
    for (t = TOOL_ROAD; t <= TOOL_FIRE; ++t) {
        if (TOOL_KIND[t] == k) {
            return tools[t].upkeep;
        }
    }
    return 0;
}

} // namespace

unsigned char City::random_byte()
{
    rng_ = static_cast<unsigned short>(rng_ * 25173u + 13849u);
    return static_cast<unsigned char>(rng_ >> 8);
}

/* Two calls in separate statements: the order of evaluation inside one expression is open, and the
 * game must play the same on every compiler. */
unsigned short City::random_word()
{
    unsigned short high = random_byte();
    unsigned short low = random_byte();
    return static_cast<unsigned short>((high << 8) | low);
}

unsigned char City::random_percent()
{
    return static_cast<unsigned char>((static_cast<unsigned>(random_byte()) * 100u) >> 8);
}

void City::say(const char *text, unsigned char event)
{
    int i;
    for (i = 0; i < NOTE_LENGTH && text[i]; ++i) {
        note_[i] = text[i];
    }
    note_[i] = '\0';
    if (event > event_) {
        event_ = event;
    }
    dirty_ = 1;
}

unsigned char City::crime(unsigned short i) const
{
    int value = static_cast<int>(level_[i]) * 10 + (255 - value_[i]) / 8 -
                ((flags_[i] & POLICED) ? 40 : 0);
    return clamp_byte(value);
}

/* Power: a flood fill from every plant. Zones use one unit of the plants' capacity each; lines are
 * free. Then road access: a road in one of the eight neighbouring cells. */
void City::refresh_network()
{
    unsigned short i, head = 0, tail = 0, n;
    int budget, d, x, y, dx, dy;
    plants_ = 0;
    for (i = 0; i < CELLS; ++i) {
        flags_[i] &= static_cast<unsigned char>(~(POWERED | BY_ROAD));
        if (kind_[i] == PLANT) {
            flags_[i] |= POWERED;
            queue_[tail++] = i;
            ++plants_;
        }
    }
    budget = static_cast<int>(plants_) * tune().power_cap;
    while (head < tail) {
        i = queue_[head++];
        for (d = 0; d < 4; ++d) {
            if (!neighbour(i, d, n)) {
                continue;
            }
            if ((flags_[n] & POWERED) || !conducts(kind_[n])) {
                continue;
            }
            if (is_zone(kind_[n])) {
                if (budget <= 0) {
                    continue;
                }
                --budget;
            }
            flags_[n] |= POWERED;
            queue_[tail++] = n;
        }
    }
    for (i = 0; i < CELLS; ++i) {
        if (!is_zone(kind_[i])) {
            continue;
        }
        x = i % WIDTH;
        y = i / WIDTH;
        for (dy = y ? y - 1 : 0; dy <= (y < HEIGHT - 1 ? y + 1 : y); ++dy) {
            for (dx = x ? x - 1 : 0; dx <= (x < WIDTH - 1 ? x + 1 : x); ++dx) {
                if (kind_[index_of(dx, dy)] == ROAD) {
                    flags_[i] |= BY_ROAD;
                }
            }
        }
    }
}

void City::splat(unsigned char *map, unsigned char x, unsigned char y, unsigned char radius,
                 int strength, int sign)
{
    int x0 = x > radius ? x - radius : 0, y0 = y > radius ? y - radius : 0;
    int x1 = x + radius < WIDTH ? x + radius : WIDTH - 1;
    int y1 = y + radius < HEIGHT ? y + radius : HEIGHT - 1;
    int dx, dy;
    for (dy = y0; dy <= y1; ++dy) {
        for (dx = x0; dx <= x1; ++dx) {
            int ax = dx > x ? dx - x : x - dx;
            int ay = dy > y ? dy - y : y - dy;
            int distance = ax > ay ? ax : ay;
            int value = static_cast<int>(map[index_of(dx, dy)]) +
                        sign * (strength / (distance + 1));
            map[index_of(dx, dy)] = clamp_byte(value);
        }
    }
}

void City::cover(unsigned char x, unsigned char y, unsigned char radius, unsigned char flag)
{
    int x1 = x + radius < WIDTH ? x + radius : WIDTH - 1;
    int y1 = y + radius < HEIGHT ? y + radius : HEIGHT - 1;
    int dx, dy;
    for (dy = y > radius ? y - radius : 0; dy <= y1; ++dy) {
        for (dx = x > radius ? x - radius : 0; dx <= x1; ++dx) {
            flags_[index_of(dx, dy)] |= flag;
        }
    }
}

/* Pollution, land value and the police and fire coverage flags. */
void City::update_maps()
{
    unsigned short i;
    long sum_pollution = 0, sum_crime = 0, zones = 0;
    for (i = 0; i < CELLS; ++i) {
        pollution_[i] = 0;
        flags_[i] &= static_cast<unsigned char>(~(POLICED | FIRE_COVERED));
        value_[i] = static_cast<unsigned char>(tune().land_base);
    }
    for (i = 0; i < CELLS; ++i) {
        unsigned char x = static_cast<unsigned char>(i % WIDTH);
        unsigned char y = static_cast<unsigned char>(i / WIDTH);
        unsigned char k = kind_[i];
        if (k == INDUSTRY && level_[i]) {
            splat(pollution_, x, y, 3, 20 + level_[i] * 20, 1);
        } else if (k == PLANT) {
            splat(pollution_, x, y, 3, 80, 1);
        } else if (k == POLICE) {
            cover(x, y, tools[TOOL_POLICE].radius, POLICED);
        } else if (k == FIRE_DEPT) {
            cover(x, y, tools[TOOL_FIRE].radius, FIRE_COVERED);
        }
    }
    for (i = 0; i < CELLS; ++i) {
        unsigned char x = static_cast<unsigned char>(i % WIDTH);
        unsigned char y = static_cast<unsigned char>(i / WIDTH);
        unsigned char k = kind_[i];
        if (k == PARK) {
            splat(pollution_, x, y, 2, 40, -1);
            splat(value_, x, y, tools[TOOL_PARK].radius, tune().park_bonus, 1);
        } else if (k == WATER) {
            splat(value_, x, y, 2, tune().water_bonus, 1);
        }
    }
    for (i = 0; i < CELLS; ++i) {
        int value = static_cast<int>(value_[i]) - pollution_[i] / 4 +
                    ((flags_[i] & POLICED) ? 8 : 0);
        value_[i] = clamp_byte(value);
        if (is_zone(kind_[i])) {
            sum_pollution += pollution_[i];
            sum_crime += crime(i);
            ++zones;
        }
    }
    pollution_average_ = zones ? static_cast<unsigned char>(sum_pollution / zones) : static_cast<unsigned char>(0);
    crime_average_ = zones ? static_cast<unsigned char>(sum_crime / zones) : static_cast<unsigned char>(0);
}

void City::count()
{
    unsigned short i;
    population_ = shop_jobs_ = industry_jobs_ = roads_ = 0;
    for (i = 0; i < CELLS; ++i) {
        unsigned char k = kind_[i];
        if (k == ROAD) {
            ++roads_;
        } else if (k == HOUSING) {
            population_ = static_cast<unsigned short>(population_ + people(k, level_[i]));
        } else if (k == SHOPS) {
            shop_jobs_ = static_cast<unsigned short>(shop_jobs_ + people(k, level_[i]));
        } else if (k == INDUSTRY) {
            industry_jobs_ = static_cast<unsigned short>(industry_jobs_ + people(k, level_[i]));
        }
    }
}

void City::compute_demand()
{
    int penalty = (static_cast<int>(tax_) - static_cast<int>(tune().tax_default)) * 4;
    int jobs = static_cast<int>(shop_jobs_) + static_cast<int>(industry_jobs_);
    int p = static_cast<int>(population_);
    int trips, capacity;
    demand_res_ = clamp100((jobs * 4 / 3 + 30 - p) * 2 - penalty);
    demand_com_ = clamp100((p / 4 - static_cast<int>(shop_jobs_) + 6) * 3 - penalty);
    demand_ind_ = clamp100((p / 2 - static_cast<int>(industry_jobs_) + 6) * 3 - penalty);
    trips = p / 6 + jobs / 6;
    capacity = static_cast<int>(roads_) * tune().road_cap;
    jam_ = static_cast<unsigned char>(
        capacity > 0 ? (trips * 100 / capacity > 250 ? 250 : trips * 100 / capacity)
                     : (trips > 0 ? 250 : 0));
    unemployment_ = static_cast<unsigned char>(
        p > 60 && p > jobs * 4 / 3 ? (p - jobs * 4 / 3) * 100 / p : 0);
}

void City::grow(unsigned char cap)
{
    unsigned short i, n, first = static_cast<unsigned short>(random_word() % CELLS);
    unsigned char promotions = 0;
    unsigned char flow = static_cast<unsigned char>(jam_ <= 100 ? 100 : 10000 / jam_);
    for (n = 0; n < CELLS; ++n) {
        unsigned char k;
        signed char demand;
        i = static_cast<unsigned short>(first + n);
        if (i >= CELLS) {
            i = static_cast<unsigned short>(i - CELLS);
        }
        k = kind_[i];
        if (!is_zone(k)) {
            continue;
        }
        demand = k == HOUSING ? demand_res_ : k == SHOPS ? demand_com_ : demand_ind_;
        if (!(flags_[i] & POWERED) || !(flags_[i] & BY_ROAD)) {
            if (level_[i] && random_percent() < 20) {
                --level_[i];
            }
            continue;
        }
        if (demand > 0) {
            if (level_[i] >= 3 || promotions >= cap ||
                random_percent() >=
                    static_cast<unsigned char>(static_cast<int>(demand) * flow / 100)) {
                continue;
            }
            if (k != INDUSTRY && level_[i] == 1 && value_[i] < tune().need2) {
                continue;
            }
            if (k != INDUSTRY && level_[i] == 2 && value_[i] < tune().need3) {
                continue;
            }
            if (k == HOUSING && level_[i] >= 1 && pollution_[i] > tune().res_pollution) {
                continue;
            }
            ++level_[i];
            ++promotions;
        } else if (demand < 0 && level_[i] &&
                   random_percent() < static_cast<unsigned char>(-demand / 2)) {
            --level_[i];
        }
    }
}

void City::burn()
{
    unsigned short i, n;
    int d;
    for (i = 0; i < CELLS; ++i) {
        unsigned char chance, step;
        if (kind_[i] != BURNING) {
            continue;
        }
        if (level_[i] > 3) {
            --level_[i];
            continue;
        }
        chance = (flags_[i] & FIRE_COVERED) ? 3 : 10;
        for (d = 0; d < 4; ++d) {
            if (level_[i] < 2) {
                break;
            }
            if (!neighbour(i, d, n)) {
                continue;
            }
            if (burnable(kind_[n]) && random_percent() < chance) {
                kind_[n] = BURNING;
                level_[n] = 4;
            }
        }
        step = (flags_[i] & FIRE_COVERED) ? 2 : 1;
        if (level_[i] <= step) {
            kind_[i] = RUBBLE;
            level_[i] = 0;
        } else {
            level_[i] = static_cast<unsigned char>(level_[i] - step);
        }
    }
}

void City::disaster()
{
    unsigned short i, n, first = static_cast<unsigned short>(random_word() % CELLS);
    int x, y, dx, dy;
    char text[NOTE_LENGTH + 1];
    if (random_percent() >= scenarios[scenario_].disaster) {
        return;
    }
    if (random_percent() < 70) {
        for (n = 0; n < CELLS; ++n) {
            i = static_cast<unsigned short>(first + n);
            if (i >= CELLS) {
                i = static_cast<unsigned short>(i - CELLS);
            }
            if (burnable(kind_[i])) {
                kind_[i] = BURNING;
                level_[i] = 4;
                sprintf(text, "FIRE AT %u,%u!", static_cast<unsigned>(i % WIDTH),
                        static_cast<unsigned>(i / WIDTH));
                say(text, EVENT_ALARM);
                return;
            }
        }
        return;
    }
    for (n = 0; n < CELLS; ++n) {
        i = static_cast<unsigned short>(first + n);
        if (i >= CELLS) {
            i = static_cast<unsigned short>(i - CELLS);
        }
        if (kind_[i] != WATER) {
            continue;
        }
        x = i % WIDTH;
        y = i / WIDTH;
        for (dy = y > 2 ? y - 2 : 0; dy <= (y + 2 < HEIGHT ? y + 2 : HEIGHT - 1); ++dy) {
            for (dx = x > 2 ? x - 2 : 0; dx <= (x + 2 < WIDTH ? x + 2 : WIDTH - 1); ++dx) {
                unsigned char k = kind_[index_of(dx, dy)];
                if (k != WATER && k != GRASS && k != FOREST) {
                    kind_[index_of(dx, dy)] = RUBBLE;
                    level_[index_of(dx, dy)] = 0;
                }
            }
        }
        sprintf(text, "FLOOD NEAR %u,%u!", static_cast<unsigned>(x), static_cast<unsigned>(y));
        say(text, EVENT_ALARM);
        return;
    }
}

void City::finance()
{
    unsigned short i;
    long base, value_sum = 0, zones = 0, factor;
    upkeep_ = 0;
    for (i = 0; i < CELLS; ++i) {
        upkeep_ += upkeep_of(kind_[i]);
        if (is_zone(kind_[i]) && level_[i]) {
            value_sum += value_[i];
            ++zones;
        }
    }
    base = static_cast<long>(population_) * tune().tax_res +
           static_cast<long>(shop_jobs_) * tune().tax_job +
           static_cast<long>(industry_jobs_) * tune().tax_job;
    factor = 60 + (zones ? value_sum / zones : 0) / 3;
    income_ = base * tax_ / tune().tax_div * factor / 100;
    funds_ += income_ - upkeep_;
}

void City::judge()
{
    int value = 100 - static_cast<int>(tax_) * 4 -
                (static_cast<int>(pollution_average_) + static_cast<int>(crime_average_)) / 8 -
                (jam_ > 100 ? (jam_ - 100) / 5 : 0) - static_cast<int>(unemployment_) / 4;
    approval_ = static_cast<unsigned char>(value < 0 ? 0 : value > 100 ? 100 : value);
    low_months_ =
        approval_ < tune().approval_floor ? static_cast<unsigned char>(low_months_ + 1) : static_cast<unsigned char>(0);
    if (population_ >= scenarios[scenario_].goal && funds_ > 0) {
        ending_ = WIN;
        say("YOUR CITY THRIVES! YOU WIN", EVENT_BUILD);
    } else if (funds_ < -static_cast<long>(tune().debt_limit)) {
        ending_ = BANKRUPT;
        say("BANKRUPT. THE BANK TAKES OVER", EVENT_ALARM);
    } else if (low_months_ >= tune().dismiss_months) {
        ending_ = DISMISSED;
        say("THE COUNCIL DISMISSES YOU", EVENT_ALARM);
    }
}

void City::tick()
{
    int i;
    refresh_network();
    update_maps();
    count();
    compute_demand();
    grow(scenarios[scenario_].growth);
    burn();
    disaster();
    refresh_network();
    update_maps();
    count();
    compute_demand();
    finance();
    ++months_;
    for (i = 0; i < HISTORY - 1; ++i) {
        history_[i] = history_[i + 1];
    }
    history_[HISTORY - 1] = population_;
    judge();
    dirty_ = 1;
}

void City::start(unsigned char scenario)
{
    unsigned short i;
    int x, y;
    scenario_ = scenario;
    rng_ = scenarios[scenario].seed;
    funds_ = static_cast<long>(scenarios[scenario].funds);
    tax_ = tune().tax_default;
    months_ = 0;
    population_ = shop_jobs_ = industry_jobs_ = 0;
    income_ = upkeep_ = 0;
    cursor_x_ = 16;
    cursor_y_ = 9;
    tool_ = TOOL_ROAD;
    view_ = VIEW_NORMAL;
    low_months_ = 0;
    running_ = 0;
    ending_ = PLAYING;
    approval_ = 100;
    event_ = EVENT_NONE;
    note_[0] = '\0';
    for (i = 0; i < HISTORY; ++i) {
        history_[i] = 0;
    }
    for (y = 0; y < HEIGHT; ++y) {
        for (x = 0; x < WIDTH; ++x) {
            char c = terrain[scenario * HEIGHT + y].row[x];
            i = index_of(x, y);
            kind_[i] = c == '~' ? WATER : c == 'T' ? FOREST : GRASS;
            level_[i] = 0;
            flags_[i] = 0;
            value_[i] = 0;
            pollution_[i] = 0;
        }
    }
    refresh_network();
    update_maps();
    count();
    compute_demand();
    dirty_ = 1;
}

void City::apply_tool()
{
    unsigned short i = index_of(cursor_x_, cursor_y_);
    unsigned char k = kind_[i];
    long cost = tools[tool_].cost;
    if (ending_ >= 0) {
        return;
    }
    if (tool_ == TOOL_BULL) {
        if (k == WATER) {
            say("CAN'T CLEAR WATER", EVENT_ERROR);
            return;
        }
        if (k == GRASS) {
            return;
        }
        if (funds_ < cost) {
            say("NOT ENOUGH FUNDS", EVENT_ERROR);
            return;
        }
        funds_ -= cost;
        kind_[i] = GRASS;
        level_[i] = 0;
        refresh_network();
        count();
        say("CLEARED", EVENT_CLICK);
        return;
    }
    if (k != GRASS && k != FOREST && k != RUBBLE) {
        say("SITE NOT CLEAR", EVENT_ERROR);
        return;
    }
    if (funds_ < cost) {
        say("NOT ENOUGH FUNDS", EVENT_ERROR);
        return;
    }
    funds_ -= cost;
    kind_[i] = TOOL_KIND[tool_];
    level_[i] = 0;
    refresh_network();
    count();
    say(tool_ == TOOL_PLANT    ? "POWER PLANT BUILT"
        : tool_ == TOOL_POLICE ? "POLICE STATION BUILT"
        : tool_ == TOOL_FIRE   ? "FIRE STATION BUILT"
                               : "BUILT",
        EVENT_BUILD);
}

void City::move(int dx, int dy)
{
    int x = static_cast<int>(cursor_x_) + dx, y = static_cast<int>(cursor_y_) + dy;
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) {
        return;
    }
    cursor_x_ = static_cast<unsigned char>(x);
    cursor_y_ = static_cast<unsigned char>(y);
    dirty_ = 1;
}

void City::move_to(unsigned char x, unsigned char y)
{
    if (cursor_x_ != x || cursor_y_ != y) {
        cursor_x_ = x;
        cursor_y_ = y;
        dirty_ = 1;
    }
}

void City::key(int code)
{
    if (code == RETRO_QUIT || code == 27 || code == 'q' || code == 'Q') {
        quit_ = 1;
        if (ending_ < 0) {
            ending_ = QUIT;
        }
        return;
    }
    if (ending_ >= 0) {
        if (code == 'r' || code == 'R') {
            start(scenario_);
        } else if (code == 'c' || code == 'C') {
            start(static_cast<unsigned char>((scenario_ + 1) % SCENARIOS_COUNT));
        }
        return;
    }
    if (code == 'w' || code == 'W') {
        move(0, -1);
    } else if (code == 's' || code == 'S') {
        move(0, 1);
    } else if (code == 'a' || code == 'A') {
        move(-1, 0);
    } else if (code == 'd' || code == 'D') {
        move(1, 0);
    } else if (code == ' ') {
        apply_tool();
    } else if (code == 'e' || code == 'E') {
        unsigned char keep = tool_;
        tool_ = TOOL_BULL;
        apply_tool();
        tool_ = keep;
    } else if ((code >= '1' && code <= '9') || code == '0') {
        tool_ = static_cast<unsigned char>(code == '0' ? TOOL_BULL : code - '1');
        event_ = EVENT_CLICK;
        dirty_ = 1;
    } else if (code == 'n' || code == 'N') {
        tick();
    } else if (code == 'p' || code == 'P') {
        running_ = static_cast<unsigned char>(!running_);
        say(running_ ? "RUNNING" : "PAUSED", EVENT_CLICK);
    } else if (code == '+' || code == '=') {
        if (tax_ < tune().tax_max) {
            ++tax_;
            say("TAX RAISED", EVENT_CLICK);
        }
    } else if (code == '-' || code == '_') {
        if (tax_ > 0) {
            --tax_;
            say("TAX LOWERED", EVENT_CLICK);
        }
    } else if (code == 'v' || code == 'V') {
        view_ = static_cast<unsigned char>((view_ + 1) % VIEW_COUNT);
        event_ = EVENT_CLICK;
        dirty_ = 1;
    } else if (code == 'R') {
        start(scenario_);
    } else if (code == 'C') {
        start(static_cast<unsigned char>((scenario_ + 1) % SCENARIOS_COUNT));
    }
}

unsigned char City::take_event()
{
    unsigned char result = event_;
    event_ = EVENT_NONE;
    return result;
}

bool City::take_dirty()
{
    bool result = dirty_ != 0;
    dirty_ = 0;
    return result;
}

} // namespace metro

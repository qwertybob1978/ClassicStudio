#include "crater_engine.h"

#include <string.h>

#define FIXED_ONE 256L
#define MAX_HEIGHT 127
#define MAX_FLIGHT_HEIGHT 512
#define MAX_RADIUS 64
#define MAX_CREDITS 9999
#define TANK_HEIGHT 3
#define TANK_HALF_WIDTH 2
#define AI_TRIALS 3
#define AI_STEPS 192

/* Sine and cosine coefficients are scaled by 16. The UI displays the angle separately. */
static const unsigned char rise[CRATER_ANGLE_COUNT] = { 4, 6, 8, 10, 11, 13, 14, 15, 15 };
static const unsigned char run[CRATER_ANGLE_COUNT] = { 15, 15, 14, 13, 11, 10, 8, 6, 4 };

typedef struct {
    unsigned short x;
    unsigned char y;
    unsigned char hit;
} Landing;

static int distance(int a, int b)
{
    return a < b ? b - a : a - b;
}

static unsigned short next_random(CraterMatch *match)
{
    match->seed = (unsigned short)((25173UL * match->seed + 13849UL) & 65535UL);
    return match->seed >> 8;
}

static void generate_ground(CraterMatch *match)
{
    unsigned short x;
    int from = next_random(match) % (1 + match->landscape.hill_height);
    int to = next_random(match) % (1 + match->landscape.hill_height);
    int spacing = match->landscape.hill_spacing;
    int offset = 0;
    for (x = 0; x < match->rules.width; ++x) {
        match->ground[x] = (unsigned char)(match->landscape.base_height +
            from + (to - from) * offset / spacing);
        if (++offset == spacing) {
            from = to;
            to = next_random(match) % (1 + match->landscape.hill_height);
            offset = 0;
        }
    }
}

static void start_round(CraterMatch *match)
{
    unsigned short x;
    unsigned char crew;
    if (match->survey) {
        memcpy(match->ground, match->survey, match->rules.width);
    } else {
        generate_ground(match);
    }
    match->highest_ground = 0;
    for (x = 0; x < match->rules.width; ++x) {
        if (match->ground[x] > match->highest_ground) {
            match->highest_ground = match->ground[x];
        }
    }

    match->wind = (signed char)((int)(next_random(match) % (2 * match->rules.wind_limit + 1)) -
        match->rules.wind_limit);
    for (crew = 0; crew < match->count; ++crew) {
        CraterCrew *tank = &match->crews[crew];
        tank->x = match->landscape.spawn[crew];
        tank->y = match->ground[tank->x];
        tank->armour = match->rules.armour;
        tank->target = CRATER_DRAW;
        tank->last_error = 0;
    }
    match->turn = match->round % match->count;
    match->shots = 0;
    match->round_winner = CRATER_DRAW;
    match->impact_x = CRATER_NO_SITE;
    match->phase = CRATER_AIM;
}

static int valid_rules(const CraterRules *rules)
{
    unsigned char shell;
    if (rules->width < 16 || rules->width > CRATER_MAX_COLUMNS || !rules->rounds ||
        !rules->armour || !rules->turn_limit || !rules->gravity || rules->wind_limit > 31 ||
        !rules->shell_count || rules->shell_count > CRATER_MAX_SHELLS ||
        rules->shells[0].price) {
        return 0;
    }
    for (shell = 0; shell < rules->shell_count; ++shell) {
        if (!rules->shells[shell].radius || rules->shells[shell].radius > MAX_RADIUS ||
            !rules->shells[shell].damage || (shell && !rules->shells[shell].price)) {
            return 0;
        }
    }
    return 1;
}

static int valid_landscape(const CraterRules *rules, const CraterLandscape *landscape,
    const unsigned char *survey, unsigned char count)
{
    unsigned short x;
    unsigned char crew, other;
    if (survey) {
        for (x = 0; x < rules->width; ++x) {
            if (survey[x] > MAX_HEIGHT) {
                return 0;
            }
        }
    } else if (!landscape->hill_spacing || landscape->base_height + landscape->hill_height >
            MAX_HEIGHT) {
        return 0;
    }

    for (crew = 0; crew < count; ++crew) {
        x = landscape->spawn[crew];
        if (x < TANK_HALF_WIDTH || x + TANK_HALF_WIDTH >= rules->width) {
            return 0;
        }
        for (other = 0; other < crew; ++other) {
            if (distance(x, landscape->spawn[other]) <= 2 * TANK_HALF_WIDTH) {
                return 0;
            }
        }
    }
    return 1;
}

int crater_init(CraterMatch *match, const CraterRules *rules, const CraterLandscape *landscape,
    const unsigned char *survey, unsigned char crew_count, unsigned short seed)
{
    unsigned char crew;
    if (crew_count < 2 || crew_count > CRATER_MAX_CREWS || !valid_rules(rules) ||
        !valid_landscape(rules, landscape, survey, crew_count)) {
        return 0;
    }
    memset(match, 0, sizeof(*match));
    match->rules = *rules;
    match->landscape = *landscape;
    match->survey = survey;
    match->count = crew_count;
    match->seed = seed;
    match->winner = CRATER_DRAW;
    for (crew = 0; crew < crew_count; ++crew) {
        match->crews[crew].credits = rules->starting_credits;
    }
    start_round(match);
    return 1;
}

static void launch(CraterShot *shot, const CraterCrew *tank, CraterAim aim)
{
    shot->x = (long)tank->x * FIXED_ONE;
    shot->y = (long)(tank->y + TANK_HEIGHT + 1) * FIXED_ONE;
    shot->dx = (long)aim.power * run[aim.angle] * 4;
    shot->dy = (long)aim.power * rise[aim.angle] * 4;
    if (aim.left) {
        shot->dx = -shot->dx;
    }
    shot->shell = aim.shell;
}

int crater_fire(CraterMatch *match, CraterAim aim)
{
    CraterCrew *tank = &match->crews[match->turn];
    if (match->phase != CRATER_AIM || aim.angle >= CRATER_ANGLE_COUNT || !aim.power ||
        aim.power > CRATER_MAX_POWER || aim.left > 1 || (aim.shell && aim.shell != tank->purchased)) {
        return 0;
    }
    if (aim.shell) {
        tank->purchased = 0;
    }
    launch(&match->shot, tank, aim);
    match->impact_x = CRATER_NO_SITE;
    match->phase = CRATER_FLIGHT;
    return 1;
}

static int tank_at(const CraterMatch *match, int x, int y)
{
    unsigned char crew;
    for (crew = 0; crew < match->count; ++crew) {
        const CraterCrew *tank = &match->crews[crew];
        if (tank->armour && y >= tank->y && y <= tank->y + TANK_HEIGHT &&
            distance(tank->x, x) <= TANK_HALF_WIDTH) {
            return 1;
        }
    }
    return 0;
}

static int sweep(const CraterMatch *match, const CraterShot *shot, Landing *landing)
{
    unsigned long horizontal = shot->dx < 0 ? -shot->dx : shot->dx;
    unsigned long vertical = shot->dy < 0 ? -shot->dy : shot->dy;
    unsigned long longest = horizontal;
    long sx = shot->x;
    long sy = shot->y;
    long stride_x, stride_y;
    unsigned int step, steps = 1, shift = 0;
    unsigned int rem_x, rem_y, error_x = 0, error_y = 0;
    int direction_x = shot->dx < 0 ? -1 : 1;
    int direction_y = shot->dy < 0 ? -1 : 1;
    int x, y;
    if (vertical > longest) {
        longest = vertical;
    }
    /* Power-of-two subdivision avoids long division inside the collision loop on the 6502. */
    while (longest >= FIXED_ONE) {
        longest >>= 1;
        steps <<= 1;
        ++shift;
    }
    rem_x = (unsigned int)(horizontal & (steps - 1));
    rem_y = (unsigned int)(vertical & (steps - 1));
    stride_x = (long)(horizontal >> shift) * direction_x;
    stride_y = (long)(vertical >> shift) * direction_y;
    for (step = 0; step < steps; ++step) {
        sx += stride_x;
        sy += stride_y;
        error_x += rem_x;
        error_y += rem_y;
        if (error_x >= steps) {
            sx += direction_x;
            error_x -= steps;
        }
        if (error_y >= steps) {
            sy += direction_y;
            error_y -= steps;
        }
        if (sx < 0 || sx >= (long)match->rules.width * FIXED_ONE ||
            sy >= MAX_FLIGHT_HEIGHT * FIXED_ONE) {
            landing->x = sx < 0 ? 0 : (sx >= (long)match->rules.width * FIXED_ONE ?
                match->rules.width - 1 : (unsigned short)(sx / FIXED_ONE));
            landing->hit = 0;
            return 1;
        }
        x = (int)(sx / FIXED_ONE);
        y = sy < 0 ? 0 : (int)(sy / FIXED_ONE);
        if (y <= match->ground[x] || tank_at(match, x, y)) {
            landing->x = (unsigned short)x;
            landing->y = (unsigned char)y;
            landing->hit = 1;
            return 1;
        }
    }
    return 0;
}

static int advance(const CraterMatch *match, CraterShot *shot, Landing *landing)
{
    long x = shot->x + shot->dx;
    long y = shot->y + shot->dy;
    long above_tanks = (long)(match->highest_ground + TANK_HEIGHT + 1) * FIXED_ONE;
    /* The original high point stays an upper bound because a blast can only lower ground. */
    if ((shot->y < above_tanks || y < above_tanks || y >= MAX_FLIGHT_HEIGHT * FIXED_ONE ||
            x < 0 || x >= (long)match->rules.width * FIXED_ONE) && sweep(match, shot, landing)) {
        return 1;
    }
    shot->x = x;
    shot->y = y;
    shot->dx += match->wind;
    shot->dy -= match->rules.gravity;
    return 0;
}

static void explode(CraterMatch *match, const Landing *landing)
{
    const CraterShell *shell = &match->rules.shells[match->shot.shell];
    int radius = shell->radius;
    int x, depth, range, damage;
    unsigned char crew;
    unsigned long credits = match->crews[match->turn].credits;
    for (x = (int)landing->x - radius; x <= (int)landing->x + radius; ++x) {
        int side = distance(x, landing->x);
        if (x >= 0 && x < match->rules.width) {
            depth = landing->y - (radius * radius - side * side) / radius;
            if (depth < match->ground[x]) {
                match->ground[x] = depth < 0 ? 0 : (unsigned char)depth;
            }
        }
    }
    for (crew = 0; crew < match->count; ++crew) {
        CraterCrew *tank = &match->crews[crew];
        range = distance(tank->x, landing->x) + distance(tank->y + 1, landing->y);
        tank->y = match->ground[tank->x];
        if (range <= radius && tank->armour) {
            damage = (int)((long)shell->damage * (radius + 1 - range) / (radius + 1));
            if (damage > tank->armour) {
                damage = tank->armour;
            }
            tank->armour -= (unsigned char)damage;
            if (crew != match->turn) {
                credits += (unsigned long)damage * match->rules.credits_per_damage;
            }
        }
    }
    match->crews[match->turn].credits = (unsigned short)(credits > MAX_CREDITS ? MAX_CREDITS : credits);
}

static unsigned char leader(const CraterMatch *match, int by_wins)
{
    unsigned char crew, best = 0, winner = CRATER_DRAW;
    for (crew = 0; crew < match->count; ++crew) {
        unsigned char score = by_wins ? match->crews[crew].wins : match->crews[crew].armour;
        if (score > best) {
            best = score;
            winner = crew;
        } else if (score == best) {
            winner = CRATER_DRAW;
        }
    }
    return winner;
}

static void finish_turn(CraterMatch *match)
{
    unsigned char crew, alive = 0;
    for (crew = 0; crew < match->count; ++crew) {
        if (match->crews[crew].armour) {
            ++alive;
        }
    }
    ++match->shots;
    if (alive > 1 && match->shots < match->rules.turn_limit) {
        do {
            match->turn = (match->turn + 1) % match->count;
        } while (!match->crews[match->turn].armour);
        match->phase = CRATER_AIM;
        return;
    }
    match->round_winner = leader(match, 0);
    if (match->round_winner != CRATER_DRAW) {
        ++match->crews[match->round_winner].wins;
    }
    ++match->round;
    if (match->round == match->rules.rounds) {
        match->winner = leader(match, 1);
        match->phase = CRATER_FINISHED;
    } else {
        match->phase = CRATER_SHOP;
    }
}

void crater_step(CraterMatch *match)
{
    Landing landing;
    CraterCrew *tank = &match->crews[match->turn];
    if (match->phase != CRATER_FLIGHT || !advance(match, &match->shot, &landing)) {
        return;
    }
    if (tank->target < match->count) {
        tank->last_error = (short)((int)match->crews[tank->target].x - (int)landing.x);
    }
    if (landing.hit) {
        match->impact_x = landing.x;
        match->impact_y = landing.y;
        explode(match, &landing);
    }
    finish_turn(match);
}

int crater_buy(CraterMatch *match, unsigned char crew, unsigned char shell)
{
    CraterCrew *tank;
    if (match->phase != CRATER_SHOP || crew >= match->count || !shell ||
        shell >= match->rules.shell_count) {
        return 0;
    }
    tank = &match->crews[crew];
    if (tank->purchased || tank->credits < match->rules.shells[shell].price) {
        return 0;
    }
    tank->credits -= match->rules.shells[shell].price;
    tank->purchased = shell;
    return 1;
}

int crater_next_round(CraterMatch *match)
{
    if (match->phase != CRATER_SHOP) {
        return 0;
    }
    start_round(match);
    return 1;
}

static unsigned char nearest_rival(const CraterMatch *match)
{
    unsigned char crew, target = CRATER_DRAW;
    int best = CRATER_MAX_COLUMNS;
    for (crew = 0; crew < match->count; ++crew) {
        int range = distance(match->crews[crew].x, match->crews[match->turn].x);
        if (crew != match->turn && match->crews[crew].armour && range < best) {
            target = crew;
            best = range;
        }
    }
    return target;
}

static int trial_error(const CraterMatch *match, const CraterCrew *tank, CraterAim aim, int target)
{
    CraterShot shot;
    Landing landing;
    int step;
    launch(&shot, tank, aim);
    for (step = 0; step < AI_STEPS; ++step) {
        if (advance(match, &shot, &landing)) {
            return distance(target, landing.x);
        }
    }
    return CRATER_MAX_COLUMNS;
}

CraterAim crater_computer_aim(CraterMatch *match)
{
    CraterAim aim = { 4, 1, 0, 0 };
    CraterAim trial;
    CraterCrew *tank = &match->crews[match->turn];
    unsigned char target;
    int range, target_x, power, best = CRATER_MAX_COLUMNS + 1;
    int offset, correction = 0;
    if (match->phase != CRATER_AIM || (target = nearest_rival(match)) == CRATER_DRAW) {
        return aim;
    }
    target_x = match->crews[target].x;
    range = distance(tank->x, target_x);
    aim.left = target_x < tank->x;
    aim.shell = tank->purchased;
    power = 4 + range / 12;
    if (tank->target == target) {
        power = tank->aim_power;
        correction = (aim.left ? -tank->last_error : tank->last_error) / 8;
        aim.angle = (tank->aim_angle + (tank->last_error ? 1 : 0)) % CRATER_ANGLE_COUNT;
    }
    power += correction;
    trial = aim;
    for (offset = -(AI_TRIALS / 2); offset <= AI_TRIALS / 2; ++offset) {
        int candidate = power + 4 * offset;
        int error;
        trial.power = (unsigned char)(candidate < 1 ? 1 : (candidate > CRATER_MAX_POWER ?
            CRATER_MAX_POWER : candidate));
        error = trial_error(match, tank, trial, target_x);
        if (error < best) {
            best = error;
            aim.power = trial.power;
        }
    }
    tank->target = target;
    tank->aim_power = aim.power;
    tank->aim_angle = aim.angle;
    return aim;
}

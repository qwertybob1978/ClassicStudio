#ifndef CRATER_ENGINE_H
#define CRATER_ENGINE_H

#define CRATER_MAX_COLUMNS 512
#define CRATER_MAX_CREWS 4
#define CRATER_MAX_SHELLS 8
#define CRATER_DRAW 255
#define CRATER_NO_SITE 65535u
#define CRATER_ANGLE_COUNT 9
#define CRATER_MAX_POWER 32

typedef enum {
    CRATER_AIM,
    CRATER_FLIGHT,
    CRATER_SHOP,
    CRATER_FINISHED
} CraterPhase;

typedef struct {
    unsigned char radius;
    unsigned char damage;
    unsigned char price;
} CraterShell;

typedef struct {
    unsigned short width;
    unsigned char armour;
    unsigned char rounds;
    unsigned char turn_limit;
    unsigned char starting_credits;
    unsigned char credits_per_damage;
    unsigned char gravity;
    unsigned char wind_limit;
    unsigned char shell_count;
    CraterShell shells[CRATER_MAX_SHELLS];
} CraterRules;

typedef struct {
    unsigned short spawn[CRATER_MAX_CREWS];
    unsigned char base_height;
    unsigned char hill_height;
    unsigned char hill_spacing;
} CraterLandscape;

typedef struct {
    unsigned char angle;
    unsigned char power;
    unsigned char left;
    unsigned char shell;
} CraterAim;

typedef struct {
    unsigned short x;
    unsigned short credits;
    unsigned char y;
    unsigned char armour;
    unsigned char wins;
    unsigned char purchased;
    unsigned char target;
    unsigned char aim_power;
    unsigned char aim_angle;
    short last_error;
} CraterCrew;

typedef struct {
    long x, y;
    long dx, dy;
    unsigned char shell;
} CraterShot;

typedef struct {
    CraterRules rules;
    CraterLandscape landscape;
    const unsigned char *survey;
    unsigned char ground[CRATER_MAX_COLUMNS];
    CraterCrew crews[CRATER_MAX_CREWS];
    CraterShot shot;
    unsigned short seed;
    unsigned short impact_x;
    unsigned char impact_y;
    unsigned char count;
    unsigned char turn;
    unsigned char round;
    unsigned char shots;
    unsigned char round_winner;
    unsigned char winner;
    unsigned char highest_ground;
    signed char wind;
    CraterPhase phase;
} CraterMatch;

/* The asset's surveyed heights can be null to select generated hills. Keep a supplied
   survey alive for the match's lifetime. Angle indexes represent 15 to 75 degrees. */
int crater_init(CraterMatch *match, const CraterRules *rules, const CraterLandscape *landscape,
    const unsigned char *survey, unsigned char crew_count, unsigned short seed);
int crater_fire(CraterMatch *match, CraterAim aim);
void crater_step(CraterMatch *match);
int crater_buy(CraterMatch *match, unsigned char crew, unsigned char shell);
int crater_next_round(CraterMatch *match);
CraterAim crater_computer_aim(CraterMatch *match);

#endif

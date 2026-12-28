#ifndef CMS_FORD_ENGINE_H
#define CMS_FORD_ENGINE_H

#define FORD_CELLS 90
#define FORD_UNITS 12
#define FORD_NONE 255
#define FORD_COMPANY 0
#define FORD_GUARD 1
#define FORD_DIRECTIONS 6

typedef struct {
    unsigned char columns, rows, terrains, classes, unit_count, objective, turns, zones;
    const unsigned char *terrain;
    const unsigned char *cost;
    const unsigned char *defence;
    const unsigned char *types;
    const unsigned char *placement;
    const unsigned char *range;
    const unsigned char *obstacle;
    const unsigned short *approach;
} FordMap;

typedef struct {
    unsigned char cell, side, type, hp, moved, fired;
} FordUnit;

typedef struct {
    const FordMap *map;
    FordUnit units[FORD_UNITS];
    unsigned char occupant[FORD_CELLS];
    unsigned char cost[FORD_CELLS];
    unsigned char round, side, winner, cells;
} FordGame;

void ford_start(FordGame *game, const FordMap *map);
unsigned char ford_neighbour(const FordGame *game, unsigned char cell, unsigned char direction);
int ford_distance(const FordGame *game, unsigned char a, unsigned char b);
int ford_visible(const FordGame *game, unsigned char a, unsigned char b);
void ford_reach(FordGame *game, unsigned char unit);
int ford_move(FordGame *game, unsigned char unit, unsigned char cell);
int ford_attack(FordGame *game, unsigned char unit, unsigned char target);
void ford_computer(FordGame *game, unsigned char unit);
void ford_end_turn(FordGame *game);

#endif

#include "ford_engine.h"

#include <string.h>

enum { UNIT_CLASS, UNIT_MOVE, UNIT_ATTACK, UNIT_DEFENCE, UNIT_FIELDS };
enum { PLACEMENT_TYPE, PLACEMENT_SIDE, PLACEMENT_STRENGTH, PLACEMENT_COL, PLACEMENT_ROW,
    PLACEMENT_ARRIVAL, PLACEMENT_FLAGS, PLACEMENT_FIELDS };

typedef struct {
    int q, r, s;
} Hex;

static int magnitude(int value)
{
    return value < 0 ? -value : value;
}

static void cube(const FordGame *game, unsigned char cell, Hex *hex)
{
    hex->r = cell / game->map->columns;
    hex->q = cell % game->map->columns - hex->r / 2;
    hex->s = -hex->q - hex->r;
}

void ford_start(FordGame *game, const FordMap *map)
{
    unsigned char i;
    memset(game, 0, sizeof(*game));
    game->map = map;
    game->cells = map->columns * map->rows;
    game->round = 1;
    game->winner = FORD_NONE;
    memset(game->occupant, FORD_NONE, sizeof(game->occupant));
    for (i = 0; i < map->unit_count; ++i) {
        const unsigned char *p = map->placement + i * PLACEMENT_FIELDS;
        FordUnit *unit = &game->units[i];
        unit->cell = p[PLACEMENT_ROW] * map->columns + p[PLACEMENT_COL];
        unit->type = p[PLACEMENT_TYPE];
        unit->side = p[PLACEMENT_SIDE];
        unit->hp = p[PLACEMENT_STRENGTH];
        game->occupant[unit->cell] = i;
    }
}

/* W, E, NW, NE, SW, SE, with odd rows shifted right. */
unsigned char ford_neighbour(const FordGame *game, unsigned char cell, unsigned char direction)
{
    static const signed char dx[] = { -1, 1, -1, 0, -1, 0 };
    static const signed char dy[] = { 0, 0, -1, -1, 1, 1 };
    int row, col;
    if (cell >= game->cells || direction >= FORD_DIRECTIONS) {
        return FORD_NONE;
    }
    row = cell / game->map->columns;
    col = cell % game->map->columns + dx[direction];
    if (direction >= 2 && (row & 1)) {
        ++col;
    }
    row += dy[direction];
    if (col < 0 || col >= game->map->columns || row < 0 || row >= game->map->rows) {
        return FORD_NONE;
    }
    return (unsigned char)(row * game->map->columns + col);
}

int ford_distance(const FordGame *game, unsigned char a, unsigned char b)
{
    Hex from, to;
    cube(game, a, &from);
    cube(game, b, &to);
    return (magnitude(to.q - from.q) + magnitude(to.r - from.r)
        + magnitude(to.s - from.s)) / 2;
}

static int round_coordinate(int numerator, int steps)
{
    return numerator < 0 ? -((-numerator + steps / 2) / steps)
        : (numerator + steps / 2) / steps;
}

int ford_visible(const FordGame *game, unsigned char a, unsigned char b)
{
    Hex start, end;
    int t, steps;
    if (a >= game->cells || b >= game->cells) {
        return 0;
    }
    /* Walk contested hex edges in the same order regardless of who is firing. */
    if (a > b) {
        unsigned char swap = a;
        a = b;
        b = swap;
    }
    steps = ford_distance(game, a, b);
    cube(game, a, &start);
    cube(game, b, &end);
    for (t = 1; t < steps; ++t) {
        int nq = start.q * (steps - t) + end.q * t;
        int nr = start.r * (steps - t) + end.r * t;
        int ns = -nq - nr;
        int q = round_coordinate(nq, steps);
        int r = round_coordinate(nr, steps);
        int s = round_coordinate(ns, steps);
        int eq = magnitude(nq - q * steps);
        int er = magnitude(nr - r * steps);
        int es = magnitude(ns - s * steps);
        int col, cell;
        if (eq >= er && eq >= es) {
            q = -r - s;
        } else if (er >= es) {
            r = -q - s;
        }
        col = q + r / 2;
        if (col < 0 || col >= game->map->columns || r < 0 || r >= game->map->rows) {
            return 0;
        }
        cell = r * game->map->columns + col;
        if (game->map->obstacle[game->map->terrain[cell]]) {
            return 0;
        }
    }
    return 1;
}

static int can_act(const FordGame *game, unsigned char i)
{
    return game->winner == FORD_NONE && i < game->map->unit_count &&
        game->units[i].hp && game->units[i].side == game->side;
}

static int in_enemy_zone(const FordGame *game, unsigned char cell, unsigned char side)
{
    unsigned char direction;
    for (direction = 0; direction < FORD_DIRECTIONS; ++direction) {
        unsigned char adjacent = ford_neighbour(game, cell, direction);
        if (adjacent != FORD_NONE && game->occupant[adjacent] != FORD_NONE &&
            game->units[game->occupant[adjacent]].side != side) {
            return 1;
        }
    }
    return 0;
}

void ford_reach(FordGame *game, unsigned char i)
{
    const FordUnit *unit;
    const unsigned char *kind, *cost;
    unsigned char cell, direction, budget;
    unsigned int spent;
    memset(game->cost, FORD_NONE, sizeof(game->cost));
    if (!can_act(game, i) || game->units[i].moved) {
        return;
    }
    unit = &game->units[i];
    kind = game->map->types + unit->type * UNIT_FIELDS;
    budget = kind[UNIT_MOVE];
    cost = game->map->cost + kind[UNIT_CLASS] * game->map->terrains;
    game->cost[unit->cell] = 0;
    /* Entry costs are positive. Scan each distance in order so a longer route never
       hides a cheaper one. The map and each unit's movement allowance bound the scan. */
    for (spent = 0; spent < budget; ++spent) {
        for (cell = 0; cell < game->cells; ++cell) {
            if (game->cost[cell] != spent ||
                (spent && game->map->zones && in_enemy_zone(game, cell, unit->side))) {
                continue;
            }
            for (direction = 0; direction < FORD_DIRECTIONS; ++direction) {
                unsigned char adjacent = ford_neighbour(game, cell, direction);
                unsigned int total;
                if (adjacent == FORD_NONE || game->occupant[adjacent] != FORD_NONE) {
                    continue;
                }
                total = spent + cost[game->map->terrain[adjacent]];
                if (total <= budget && total < game->cost[adjacent]) {
                    game->cost[adjacent] = (unsigned char)total;
                }
            }
        }
    }
}

static void place(FordGame *game, unsigned char i, unsigned char cell)
{
    game->occupant[game->units[i].cell] = FORD_NONE;
    game->units[i].cell = cell;
    game->units[i].moved = 1;
    game->occupant[cell] = i;
}

int ford_move(FordGame *game, unsigned char i, unsigned char cell)
{
    if (cell >= game->cells || game->occupant[cell] != FORD_NONE) {
        return 0;
    }
    ford_reach(game, i);
    if (game->cost[cell] == FORD_NONE) {
        return 0;
    }
    place(game, i, cell);
    return 1;
}

static int attack_damage(const FordGame *game, unsigned char i, unsigned char target)
{
    const FordUnit *unit = &game->units[i];
    const FordUnit *enemy = &game->units[target];
    int cover, damage;
    if (!enemy->hp || unit->side == enemy->side ||
        ford_distance(game, unit->cell, enemy->cell) > game->map->range[unit->type] ||
        !ford_visible(game, unit->cell, enemy->cell)) {
        return 0;
    }
    cover = game->map->defence[game->map->terrain[enemy->cell]] / 25;
    damage = game->map->types[unit->type * UNIT_FIELDS + UNIT_ATTACK] -
        (game->map->types[enemy->type * UNIT_FIELDS + UNIT_DEFENCE] + cover) / 2;
    return damage < 1 ? 1 : damage;
}

int ford_attack(FordGame *game, unsigned char i, unsigned char target)
{
    unsigned char other;
    FordUnit *enemy;
    int damage;
    if (!can_act(game, i) || game->units[i].fired || target >= game->map->unit_count) {
        return 0;
    }
    damage = attack_damage(game, i, target);
    if (!damage) {
        return 0;
    }
    game->units[i].moved = 1;
    game->units[i].fired = 1;
    enemy = &game->units[target];
    if (damage < enemy->hp) {
        enemy->hp -= (unsigned char)damage;
        return 1;
    }
    enemy->hp = 0;
    game->occupant[enemy->cell] = FORD_NONE;
    for (other = 0; other < game->map->unit_count; ++other) {
        if (game->units[other].hp && game->units[other].side != game->side) {
            return 1;
        }
    }
    game->winner = game->side;
    return 1;
}

static int position_value(const FordGame *game, const unsigned short *approach, unsigned char cell)
{
    return game->map->defence[game->map->terrain[cell]] / 25 -
        5 * (int)approach[cell];
}

void ford_computer(FordGame *game, unsigned char i)
{
    unsigned char cell, best, target = FORD_NONE;
    const unsigned short *approach;
    int best_value, target_value = 0;
    if (!can_act(game, i)) {
        return;
    }
    ford_reach(game, i);
    approach = game->map->approach + game->cells * game->map->types[game->units[i].type * UNIT_FIELDS + UNIT_CLASS];
    best = game->units[i].cell;
    best_value = position_value(game, approach, best);
    for (cell = 0; cell < game->cells; ++cell) {
        int score;
        if (game->cost[cell] == FORD_NONE) {
            continue;
        }
        score = position_value(game, approach, cell);
        if (score > best_value) {
            best = cell;
            best_value = score;
        }
    }
    if (best != game->units[i].cell) {
        place(game, i, best);
    }
    for (cell = 0; cell < game->map->unit_count; ++cell) {
        int damage = attack_damage(game, i, cell);
        int score;
        if (!damage) {
            continue;
        }
        score = damage + (damage >= game->units[cell].hp ? 24 : 0) +
            (game->units[cell].cell == game->map->objective ? 12 : 0);
        if (score > target_value) {
            target = cell;
            target_value = score;
        }
    }
    if (target != FORD_NONE) {
        ford_attack(game, i, target);
    }
}

void ford_end_turn(FordGame *game)
{
    unsigned char i;
    if (game->winner != FORD_NONE) {
        return;
    }
    if (game->side == FORD_GUARD) {
        i = game->occupant[game->map->objective];
        if (i != FORD_NONE && game->units[i].side == FORD_COMPANY) {
            game->winner = FORD_COMPANY;
            return;
        }
        if (game->round == game->map->turns) {
            game->winner = FORD_GUARD;
            return;
        }
        ++game->round;
    }
    game->side ^= 1;
    for (i = 0; i < game->map->unit_count; ++i) {
        if (game->units[i].side == game->side) {
            game->units[i].moved = 0;
            game->units[i].fired = 0;
        }
    }
}

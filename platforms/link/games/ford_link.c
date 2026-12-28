/* The active side submits an order over the shared two-machine link. Both machines
   apply the same order to the same deterministic match. */
#define CSLINK_GAME_ID 5
#include "cslink_game.h"

#define FORD_LINKED 1
#define main ford_program
#include "link_game.h"
#undef main

static unsigned int cached_hash[FORD_SCENARIOS];
static unsigned char hashed[FORD_SCENARIOS];

static unsigned int hash_bytes(unsigned int hash, const unsigned char *data, unsigned int length)
{
    unsigned int i;
    for (i = 0; i < length; ++i) {
        hash = cslink_hash(hash, data[i]);
    }
    return hash;
}

static unsigned int ford_map_hash(unsigned char index)
{
    const FordMap *map = &ford_maps[index];
    unsigned int hash;
    if (hashed[index]) {
        return cached_hash[index];
    }
    hash = cslink_hash(map->columns, map->rows);
    hash = cslink_hash(hash, map->objective);
    hash = cslink_hash(hash, map->zones);
    hash = cslink_hash(hash, map->turns);
    hash = hash_bytes(hash, map->terrain, map->columns * map->rows);
    hash = hash_bytes(hash, map->cost, map->classes * map->terrains);
    hash = hash_bytes(hash, map->types, FORD_UNIT_RULES_COUNT * 4);
    hash = hash_bytes(hash, map->range, FORD_UNIT_RULES_COUNT);
    hash = hash_bytes(hash, map->defence, map->terrains);
    hash = hash_bytes(hash, map->obstacle, map->terrains);
    cached_hash[index] = hash_bytes(hash, map->placement, map->unit_count * 7);
    hashed[index] = 1;
    return cached_hash[index];
}

static unsigned int ford_match_hash(unsigned char playing)
{
    unsigned char i;
    unsigned int hash = cslink_hash(ford_map_hash(scenario), playing);
    if (!playing) {
        return hash;
    }
    hash = cslink_hash(hash, game.round);
    hash = cslink_hash(hash, game.side);
    hash = cslink_hash(hash, game.winner);
    hash = cslink_hash(hash, cursor_cell);
    hash = cslink_hash(hash, selected);
    for (i = 0; i < game.map->unit_count; ++i) {
        const FordUnit *unit = &game.units[i];
        hash = cslink_hash(hash, unit->cell);
        hash = cslink_hash(hash, unit->hp);
        hash = cslink_hash(hash, unit->moved | (unit->fired << 1));
    }
    return hash;
}

static void ford_link_open(void)
{
    if (link_lobby(0)) {
        mode = 2;
    }
}

static const char *ford_link_role(void)
{
    if (!link_active) {
        return 0;
    }
    return link_is_host() ? WORD(company) : WORD(guard);
}

static const char *binding(unsigned char code)
{
    switch (code) {
    case 0: return KEYS.west;
    case 1: return KEYS.east;
    case 2: return KEYS.nw;
    case 3: return KEYS.ne;
    case 4: return KEYS.sw;
    case 5: return KEYS.se;
    case 6: return KEYS.order;
    default: return KEYS.end;
    }
}

static unsigned int command(int key)
{
    unsigned char i;
    if (key >= '1' && key <= '3') {
        return (unsigned int)(key - '1') + 9;
    }
    for (i = 0; i < 8; ++i) {
        if (matches(key, binding(i))) {
            return (unsigned int)i + 1;
        }
    }
    return 0;
}

static int ford_link_poll(int key, unsigned char playing)
{
    unsigned int mine, theirs, order;
    unsigned char owner;
#ifdef CSLINK_TEST_ROLE
    static unsigned char test_action;
    static const char *host_orders = "  DDD N";
#endif
    if (!link_active || key == RETRO_QUIT || matches(key, KEYS.quit) || key == RETRO_REDRAW) {
        return key;
    }

#ifdef CSLINK_TEST_ROLE
    if (playing && game.winner != FORD_NONE) {
        return RETRO_QUIT;
    }
#endif
    owner = !playing || game.winner != FORD_NONE || game.side == FORD_COMPANY ? CSLINK_HOST : CSLINK_JOIN;
    link_pump();
    link_tick();
    if (!link_session.have_local) {
        if (owner == link_session.role) {
#ifdef CSLINK_TEST_ROLE
            if (owner == CSLINK_HOST && test_action < 7) key = host_orders[test_action];
            if (owner == CSLINK_JOIN) key = 'N';
#endif
            order = command(key);
            if (order && cslink_submit(&link_session, order, ford_match_hash(playing))) {
#ifdef CSLINK_TEST_ROLE
                ++test_action;
#endif
            }
        } else {
            cslink_submit(&link_session, 0, ford_match_hash(playing));
        }
    }

    if (cslink_result(&link_session, &mine, &theirs)) {
        order = owner == link_session.role ? mine : theirs;
        if (order >= 9 && order <= 11) {
            return (int)(order - 9) + '1';
        }
        return order >= 1 && order <= 8 ? toupper((unsigned char)binding((unsigned char)(order - 1))[0]) : 0;
    }
    if (cslink_state(&link_session) != CSL_LINKED) {
        link_report();
        link_end();
        return RETRO_QUIT;
    }
    return 0;
}

int main(void)
{
    int result = ford_program();
#ifdef CSLINK_TEST_ROLE
    link_log_number("ford winner=", game.winner);
    link_log_number(" round=", game.round);
    link_log_number(" hash=", ford_match_hash(1));
    link_log_number(" link=", cslink_state(&link_session));
    link_log_number(" errors=", link_session.errors);
    link_log_write();
#endif
    link_end();
    return result;
}

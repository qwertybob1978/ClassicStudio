/* Mars Conquest, two machines. link_game.h is the game's own main file; its MARS_LINK hooks use mars_link.h. */
#define CSLINK_GAME_ID 4
#define MARS_LINK 1
#include "cslink_game.h"
#ifdef CSLINK_TEST_ROLE
static unsigned int mars_link_script(void);
#endif
#define main link_game_main
#include "link_game.h"
#undef main

#ifdef CSLINK_TEST_ROLE
/* The test players: select the force, send it around and open the build menu, each in their own way. */
static unsigned int mars_link_frames;
static unsigned int mars_link_script(void)
{
    unsigned int n = ++mars_link_frames;
    if (n >= 500) return MARS_LINK_QUIT;
    if (n == 10) return 1U << cfg_mars_action_forces;
    if (n > 20 && n < 40) return 1U << (link_is_host() ? cfg_mars_action_right : cfg_mars_action_left);
    if (n == 50) return 1U << cfg_mars_action_confirm;
    if (n == 100 || n == 101) return 1U << cfg_mars_action_build;
    if (n == 110) return 1U << cfg_mars_action_down;
    if (n == 120) return 1U << cfg_mars_action_select;
    if (n % 200 == 150) return 1U << cfg_mars_action_forces;
    if (n % 200 == 170) return 1U << cfg_mars_action_attack;
    return 0;
}
#endif

int main(void)
{
    int result = link_game_main();
#ifdef CSLINK_TEST_ROLE
    {
        char line[96];
        sprintf(line, "mars ticks=%u credits=%u/%u hq=%u/%u hash=%u link=%u errors=%u", (unsigned)mars_ticks,
                (unsigned)mars_sides[0].credits, (unsigned)mars_sides[1].credits,
                (unsigned)mars_actors[mars_heads[0]].hp, (unsigned)mars_actors[mars_heads[1]].hp, mars_link_hash(),
                (unsigned)cslink_state(&link_session), link_session.errors);
        link_test_log(line);
    }
#endif
    link_end();
    return result;
}

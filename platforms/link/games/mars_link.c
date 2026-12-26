/* Mars Conquest, two machines. link_game.h is the game's own main file; its MARS_LINK hooks use mars_link.h. */
#define CSLINK_GAME_ID 4
#define MARS_LINK 1
/* The 1-bit editions have a smaller map and fewer units than the colour ones: they cannot share a battle, so the
 * map size is the game version and the connect screen refuses such a pair. */
#include "mars_edition.h"
#define CSLINK_GAME_VERSION MARS_SIZE
#ifdef MARS_NATIVE_MONO
/* The 1-bit editions have no character layer: the connect screen is drawn with the game's own text. */
static void mars_link_text(unsigned char col, unsigned char row, const char *text);
static void mars_link_clear(void);
#define LINK_TEXT(x, y, s) mars_link_text(x, y, s)
#define LINK_CLEAR() mars_link_clear()
#endif
#include "cslink_game.h"
#ifdef CSLINK_TEST_ROLE
static unsigned int mars_link_script(void);
#endif
#define main link_game_main
#include "link_game.h"
#undef main

#ifdef MARS_NATIVE_MONO
static void mars_link_text(unsigned char col, unsigned char row, const char *text)
{
    mono_text((short)(col * 8), (short)(row * 8), text, 0, 0);
}

static void mars_link_clear(void)
{
    mono_clear();
}
#endif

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
    link_log_number("mars ticks=", (unsigned)mars_ticks);
    link_log_number(" credits=", (unsigned)mars_sides[0].credits);
    link_log_number("/", (unsigned)mars_sides[1].credits);
    link_log_number(" hq=", (unsigned)mars_actors[mars_heads[0]].hp);
    link_log_number("/", (unsigned)mars_actors[mars_heads[1]].hp);
    link_log_number(" hash=", (unsigned)mars_link_hash());
    link_log_number(" link=", (unsigned)cslink_state(&link_session));
    link_log_number(" errors=", (unsigned)link_session.errors);
    link_log_write();
#endif
    link_end();
    return result;
}

/* Kiln Circuit on two machines: one boxer each. link_game.h is the unchanged single machine main file (with its
 * engine); this file puts the link between it and the input layer. */
#define CSLINK_GAME_ID 2
#include "cslink_game.h"
#include "retro_input.h"
#include "cfg_controls.h"

static void kiln_link_init(const RetroCfg *cfg);
static void kiln_link_poll(void);
static unsigned int kiln_link_actions(unsigned char player);
static int kiln_link_key(void);
static int kiln_link_quit(void);

#define retro_input_init kiln_link_init
#define retro_input_poll kiln_link_poll
#define retro_input_actions kiln_link_actions
#define retro_input_key kiln_link_key
#define retro_input_quit kiln_link_quit
#define main link_game_main
#include "link_game.h"
#undef main
#undef retro_input_init
#undef retro_input_poll
#undef retro_input_actions
#undef retro_input_key
#undef retro_input_quit

#define LINK_QUIT 0x8000u
/* The buttons that act once: each player's E starts, and M and H (settings) belong to the host. */
#define LINK_BITS 0x7FFFu

static unsigned int link_first, link_second;
static int link_key_now;
static unsigned char link_quit_now;
#ifdef CSLINK_TEST_ROLE
static unsigned int link_test_tick;
#endif

static void kiln_link_init(const RetroCfg *cfg)
{
    retro_input_init(cfg);
    if (link_lobby((unsigned char)cfg_controls_values[cfg_controls_setting_difficulty]))
        cfg_controls_values[cfg_controls_setting_opponent] = 1;
}

static unsigned int kiln_link_hash(void)
{
    unsigned int h = (unsigned int)started;
    unsigned char i;
    for (i = 0; i < 2; ++i) {
        h = cslink_hash(h, (unsigned char)fighters[i].x);
        h = cslink_hash(h, (unsigned char)fighters[i].hp);
        h = cslink_hash(h, (unsigned char)fighters[i].rounds);
        h = cslink_hash(h, (unsigned char)fighters[i].state);
        h = cslink_hash(h, (unsigned char)fighters[i].frame);
    }
    return h;
}

static void kiln_link_poll(void)
{
    unsigned int mine, theirs;
    int key;
    retro_input_poll();
    key = retro_input_key();
    link_key_now = key;
    if (!link_active || ending >= 0) {
#ifdef CSLINK_TEST_ROLE
        if (ending >= 0) link_key_now = RETRO_QUIT;
#endif
        return;
    }
    versus = 1;
    mine = (retro_input_actions(1) | retro_input_actions(2)) & LINK_BITS;
    if (retro_input_quit()) mine |= LINK_QUIT;
#ifdef CSLINK_TEST_ROLE
    ++link_test_tick;
    mine = 0;
    if (link_test_tick == 3) mine = ACTION(act);
    else if (link_test_tick % 7 == 0) mine = link_is_host() ? ACTION(right) : ACTION(left);
    else if (link_test_tick % 31 == (link_is_host() ? 0 : 5)) mine = link_is_host() ? ACTION(kick) : ACTION(act);
    if (link_test_tick > 2000) mine = LINK_QUIT;
#endif
    if (!link_exchange(mine, kiln_link_hash(), &theirs)) {
        link_report();
        link_quit_now = 1;
        return;
    }
    link_first = link_is_host() ? mine : theirs;
    link_second = link_is_host() ? theirs : mine;
    link_quit_now = (unsigned char)(((mine | theirs) & LINK_QUIT) != 0);
}

static unsigned int kiln_link_actions(unsigned char player)
{
    if (!link_active || ending >= 0) return retro_input_actions(player);
    return (player == 1 ? link_first : player == 2 ? link_second : 0) & LINK_BITS;
}

/* The loop uses the key only for the sound switch, redraws and quitting: those stay local. */
static int kiln_link_key(void)
{
    if (!link_active || ending >= 0) return link_key_now;
    return link_key_now == RETRO_REDRAW || link_key_now == RETRO_SOUND_MUTE_KEY || link_key_now == 'V' ? link_key_now : 0;
}

static int kiln_link_quit(void)
{
    if (!link_active || ending >= 0) return retro_input_quit();
    return link_quit_now;
}

int main(void)
{
    int result = link_game_main();
#ifdef CSLINK_TEST_ROLE
    link_log_number("kiln ", (unsigned)fighters[0].rounds);
    link_log_number(":", (unsigned)fighters[1].rounds);
    link_log_number(" hp ", (unsigned)fighters[0].hp);
    link_log_number(" ", (unsigned)fighters[1].hp);
    link_log_number(" x ", (unsigned)fighters[0].x);
    link_log_number(" ", (unsigned)fighters[1].x);
    link_log_number(" ticks=", (unsigned)tick);
    link_log_number(" hash=", (unsigned)kiln_link_hash());
    link_log_number(" link=", (unsigned)cslink_state(&link_session));
    link_log_number(" errors=", (unsigned)link_session.errors);
    link_log_write();
#endif
    link_end();
    return result;
}

/* Pong Duel on two machines: each player has a bat on their own screen; the two run the same game in lockstep.
 * The game itself is link_game.h (the unchanged single machine Pong Duel); this file puts the link between it
 * and the input layer. */
#define CSLINK_GAME_ID 1
#include "cslink_game.h"
#include "retro_input.h"
#include "cfg_options.h"

static void pong_link_init(const RetroCfg *cfg);
static void pong_link_poll(void);
static unsigned int pong_link_actions(unsigned char player);
static int pong_link_key(void);
static int pong_link_quit(void);
static int pong_link_pause(void);
static int pong_link_load(const RetroCfg *cfg, const char *path);

#define retro_input_init pong_link_init
#define retro_input_poll pong_link_poll
#define retro_input_actions pong_link_actions
#define retro_input_key pong_link_key
#define retro_input_quit pong_link_quit
#define retro_input_pause pong_link_pause
#define retro_options_load pong_link_load
#define main link_game_main
#include "link_game.h"
#undef main
#undef retro_input_init
#undef retro_input_poll
#undef retro_input_actions
#undef retro_input_key
#undef retro_input_quit
#undef retro_input_pause
#undef retro_options_load

#define LINK_QUIT 0x8000u
#define LINK_PAUSE 0x4000u

static unsigned int link_first, link_second;
static int link_key_now;
static unsigned char link_quit_now, link_pause_now;
#ifdef CSLINK_TEST_ROLE
static unsigned int link_test_tick;
#endif

static void pong_link_init(const RetroCfg *cfg)
{
    retro_input_init(cfg);
}

/* The settings load before the first frame: connect here, and let the host's settings count on both sides. */
static int pong_link_load(const RetroCfg *cfg, const char *path)
{
    int result = 0;
#ifndef CSLINK_TEST_ROLE
    result = retro_options_load(cfg, path);
#else
    (void)path;
    retro_options_defaults(cfg);
#endif
    if (link_lobby((unsigned char)(cfg_options_values[cfg_options_setting_speed] |
                                   (cfg_options_values[cfg_options_setting_points] << 3)))) {
        cfg_options_values[cfg_options_setting_two_players] = 1;
        cfg_options_values[cfg_options_setting_speed] = (unsigned short)(link_session.options & 7);
        cfg_options_values[cfg_options_setting_points] = (unsigned short)(link_session.options >> 3);
    }
    return result;
}

static unsigned int pong_link_hash(void)
{
    unsigned int h = 0;
    h = cslink_hash(h, (unsigned char)ball_x);
    h = cslink_hash(h, (unsigned char)ball_y);
    h = cslink_hash(h, (unsigned char)vx);
    h = cslink_hash(h, (unsigned char)vy);
    h = cslink_hash(h, (unsigned char)bats[0]);
    h = cslink_hash(h, (unsigned char)bats[1]);
    h = cslink_hash(h, points[0]);
    h = cslink_hash(h, points[1]);
    return h;
}

static void pong_link_poll(void)
{
    unsigned int mine, theirs;
    int key;
    retro_input_poll();
    key = retro_input_key();
    link_key_now = key;
    if (!link_active || ending >= 0) {
#ifdef CSLINK_TEST_ROLE
        if (ending >= 0) link_key_now = 'Q';
#endif
        return;
    }
    mine = (retro_input_actions(1) | retro_input_actions(2)) & 0x3FFFu;
    if (retro_input_quit() || key == 'Q') mine |= LINK_QUIT;
    if (retro_input_pause()) mine |= LINK_PAUSE;
#ifdef CSLINK_TEST_ROLE
    /* Each test machine moves its own bat by a fixed pattern, so both see two moving bats. */
    ++link_test_tick;
    mine = (link_test_tick / (link_is_host() ? 9 : 13)) & 1 ? (1U << cfg_options_action_up)
                                                          : (1U << cfg_options_action_down);
#endif
    if (!link_exchange(mine, pong_link_hash(), &theirs)) {
        link_report();
        link_quit_now = 1;
        link_key_now = 'Q';
        return;
    }
    link_first = link_is_host() ? mine : theirs;
    link_second = link_is_host() ? theirs : mine;
    link_quit_now = (unsigned char)(((mine | theirs) & LINK_QUIT) != 0);
    link_pause_now = (unsigned char)(((mine | theirs) & LINK_PAUSE) != 0);
    if (link_quit_now) link_key_now = 'Q';
    else if (link_pause_now) link_key_now = 'P';
    else if (key == 'O' || key == 'P' || key == 'Q' || key == 27) link_key_now = 0;
}

static unsigned int pong_link_actions(unsigned char player)
{
    if (!link_active || ending >= 0) return retro_input_actions(player);
    return (player == 1 ? link_first : player == 2 ? link_second : 0) & 0x3FFFu;
}

static int pong_link_key(void)
{
    return link_key_now;
}

static int pong_link_quit(void)
{
    if (!link_active || ending >= 0) return retro_input_quit();
    return link_quit_now;
}

static int pong_link_pause(void)
{
    if (!link_active || ending >= 0) return retro_input_pause();
    return link_pause_now;
}

int main(void)
{
    int result = link_game_main();
#ifdef CSLINK_TEST_ROLE
    link_log_number("pong ", points[0]);
    link_log_number(":", points[1]);
    link_log_number(" volleys=", volleys);
    link_log_number(" ticks=", tick);
    link_log_number(" hash=", pong_link_hash());
    link_log_number(" link=", cslink_state(&link_session));
    link_log_number(" errors=", link_session.errors);
    link_log_write();
#endif
    link_end();
    return result;
}

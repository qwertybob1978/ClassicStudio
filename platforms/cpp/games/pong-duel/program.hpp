#ifndef CMS_CPP_PONG_PROGRAM_HPP
#define CMS_CPP_PONG_PROGRAM_HPP

/* The screen, the sounds and the main loop of Pong Duel, for the file with main() only: the sounds
 * of game_sound.h advance with each frame it presents. */

#include "view.hpp"

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#include "game_sound.h"
#endif
extern "C" {
#if !RETRO_GRAPHICS
#include "retro_game.h"
#endif
#include "cfg_options.h"
}

#if !RETRO_GRAPHICS
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#define retro_sound_key(key) (key)
#endif

namespace pong
{

const int OPTIONS_KEY = 79; /* O */
const int QUIT_KEY = 81;    /* Q */

inline bool open_screen()
{
#if RETRO_GRAPHICS
    if (retro_gfx_open("Pong Duel") != 0) {
        return false;
    }
#ifdef RETRO_GFX_MONO_ART
    retro_gfx_mono_begin(); /* Hercules and compact Macintosh: the whole native screen */
#endif
    return true;
#else
    return retro_open("Pong Duel") != 0;
#endif
}

inline void present()
{
#if RETRO_GRAPHICS
    retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
#else
    retro_wait_frame();
#endif
}

inline void close_screen()
{
#if RETRO_GRAPHICS
    retro_gfx_close();
#else
    retro_close();
#endif
}

/** Where the program's input comes from: this machine's keys and joysticks. */
class Pads
{
  public:
    virtual void init()
    {
        retro_input_init(&cfg_options);
    }
    virtual void load()
    {
        retro_options_load(&cfg_options, "PONG.CFG");
    }
    virtual void poll(const Match &match)
    {
        (void)match;
        retro_input_poll();
    }
    virtual unsigned actions(unsigned char player)
    {
        return retro_input_actions(player);
    }
    virtual int key()
    {
        return retro_input_key();
    }
    virtual bool quit()
    {
        return retro_input_quit() != 0;
    }
    virtual bool pause()
    {
        return retro_input_pause() != 0;
    }
};

inline Rules chosen_rules()
{
    Rules rules;
    rules.two_players = cfg_options_values[cfg_options_setting_two_players] != 0;
    rules.speed = (unsigned char)(cfg_options_values[cfg_options_setting_speed] + 1);
    rules.points_to_win = cfg_options_values[cfg_options_setting_points];
    return rules;
}

inline unsigned held(Pads &pads, unsigned char player)
{
    unsigned actions = pads.actions(player);
    unsigned result = 0;
    if (actions & (1U << cfg_options_action_up)) {
        result |= UP;
    }
    if (actions & (1U << cfg_options_action_down)) {
        result |= DOWN;
    }
    if (actions & (1U << cfg_options_action_fire)) {
        result |= FIRE;
    }
    return result;
}

/** One frame and the sound of what happened in it. */
inline void step(Match &match, Pads &pads)
{
    Controls controls;
    unsigned volleys = match.volleys();
    unsigned points = match.points(0) + match.points(1);
    int vertical = match.vertical_speed();
    controls.player_one = held(pads, 1);
    controls.player_two = held(pads, 2);
    controls.quit = pads.quit() || pads.key() == QUIT_KEY;
    controls.pause = pads.pause();
    match.step(controls);
    if (match.ending() == PLAYER_ONE_WINS || match.ending() == PLAYER_TWO_WINS) {
        retro_sfx(SFX_JINGLE_MATCH_WON);
    } else if (match.points(0) + match.points(1) != points) {
        retro_sfx(SFX_SCORE);
    } else if (match.volleys() != volleys) {
        retro_sfx(SFX_BAT);
    } else if (match.vertical_speed() != vertical) {
        retro_sfx(SFX_WALL);
    }
}

inline void options(Match &match)
{
    if (!retro_options_run(&cfg_options)) {
        return;
    }
#ifndef RETRO_TEST_HOOKS
    retro_options_save(&cfg_options, "PONG.CFG");
#endif
    match.change(chosen_rules());
}

inline int run(Match &match, Pads &pads)
{
    if (!open_screen()) {
        return 1;
    }
    pads.init();
#ifdef RETRO_TEST_HOOKS
    retro_options_defaults(&cfg_options);
#else
    pads.load();
#endif
    match.start(chosen_rules());
    retro_music(1);
    while (match.ending() == PLAYING) {
        draw(match);
        present();
        pads.poll(match);
#ifdef RETRO_TEST_HOOKS
        if (pads.key() == RETRO_QUIT) {
            break;
        }
#endif
        (void)retro_sound_key(pads.key());
        if (pads.key() == OPTIONS_KEY) {
            options(match);
        } else {
            step(match, pads);
        }
    }
    draw(match);
    present();
#ifndef RETRO_TEST_HOOKS
    if (match.ending() != ENDED) {
        do {
            present();
            pads.poll(match);
        } while (!pads.key() || pads.key() == RETRO_REDRAW);
    }
#endif
    close_screen();
    return 0;
}

} // namespace pong

#endif

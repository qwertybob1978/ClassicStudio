/* Pong Duel: the program. The rules are in match.cpp and the drawing in view.cpp; the key bindings,
 * the joysticks and the options screen are the C library retro_input.h. */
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

namespace
{

/* Static memory: the programs of the small targets have little stack. */
pong::Match match;

const int OPTIONS_KEY = 79; /* O */
const int QUIT_KEY = 81;    /* Q */

bool open_screen()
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

void present()
{
#if RETRO_GRAPHICS
    retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
#else
    retro_wait_frame();
#endif
}

void close_screen()
{
#if RETRO_GRAPHICS
    retro_gfx_close();
#else
    retro_close();
#endif
}

pong::Rules chosen_rules()
{
    pong::Rules rules;
    rules.two_players = cfg_options_values[cfg_options_setting_two_players] != 0;
    rules.speed = (unsigned char)(cfg_options_values[cfg_options_setting_speed] + 1);
    rules.points_to_win = cfg_options_values[cfg_options_setting_points];
    return rules;
}

unsigned held(unsigned char player)
{
    unsigned actions = retro_input_actions(player);
    unsigned result = 0;
    if (actions & (1U << cfg_options_action_up)) {
        result |= pong::UP;
    }
    if (actions & (1U << cfg_options_action_down)) {
        result |= pong::DOWN;
    }
    if (actions & (1U << cfg_options_action_fire)) {
        result |= pong::FIRE;
    }
    return result;
}

/** One frame and the sound of what happened in it. */
void step()
{
    pong::Controls controls;
    unsigned volleys = match.volleys();
    unsigned points = match.points(0) + match.points(1);
    int vertical = match.vertical_speed();
    controls.player_one = held(1);
    controls.player_two = held(2);
    controls.quit = retro_input_quit() || retro_input_key() == QUIT_KEY;
    controls.pause = retro_input_pause() != 0;
    match.step(controls);
    if (match.ending() == pong::PLAYER_ONE_WINS || match.ending() == pong::PLAYER_TWO_WINS) {
        retro_sfx(SFX_JINGLE_MATCH_WON);
    } else if (match.points(0) + match.points(1) != points) {
        retro_sfx(SFX_SCORE);
    } else if (match.volleys() != volleys) {
        retro_sfx(SFX_BAT);
    } else if (match.vertical_speed() != vertical) {
        retro_sfx(SFX_WALL);
    }
}

void options()
{
    if (!retro_options_run(&cfg_options)) {
        return;
    }
#ifndef RETRO_TEST_HOOKS
    retro_options_save(&cfg_options, "PONG.CFG");
#endif
    match.change(chosen_rules());
}

} // namespace

int main()
{
    if (!open_screen()) {
        return 1;
    }
    retro_input_init(&cfg_options);
#ifdef RETRO_TEST_HOOKS
    retro_options_defaults(&cfg_options);
#else
    retro_options_load(&cfg_options, "PONG.CFG");
#endif
    match.start(chosen_rules());
    retro_music(1);
    while (match.ending() == pong::PLAYING) {
        pong::draw(match);
        present();
        retro_input_poll();
#ifdef RETRO_TEST_HOOKS
        if (retro_input_key() == RETRO_QUIT) {
            break;
        }
#endif
        (void)retro_sound_key(retro_input_key());
        if (retro_input_key() == OPTIONS_KEY) {
            options();
        } else {
            step();
        }
    }
    pong::draw(match);
    present();
#ifndef RETRO_TEST_HOOKS
    if (match.ending() != pong::ENDED) {
        do {
            present();
            retro_input_poll();
        } while (!retro_input_key() || retro_input_key() == RETRO_REDRAW);
    }
#endif
    close_screen();
    return 0;
}

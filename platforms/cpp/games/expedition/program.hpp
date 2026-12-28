#ifndef CMS_CPP_EXPEDITION_PROGRAM_HPP
#define CMS_CPP_EXPEDITION_PROGRAM_HPP

/*
 * The main loop of the expedition games, for main.cpp only (the sounds of game_sound.h advance with
 * each frame it presents). The game has: start(), bool step(input, second), ending(), quit(), the
 * cues of Outcome, and main names the function that draws it.
 */

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#else
extern "C" {
#include "retro_game.h"
}
#endif
#include "game_sound.h"
#include "expedition.hpp"
#include "screen.hpp"

namespace expedition
{

/* Called here and not in screen.cpp: the macro of retro_sound.h advances the tune with the frame,
 * and it only reaches the files that include game_sound.h. */
inline void next_frame()
{
#if RETRO_GRAPHICS
    retro_gfx_present();
#else
    retro_wait_frame();
#endif
}

template <class Game> void sound(const Game &game)
{
    int i;
    for (i = 0; i < game.cues(); ++i) {
        switch (game.cue(i)) {
            case CUE_HIT:
                retro_sfx(SFX_HIT);
                break;
            case CUE_UI:
                retro_sfx(SFX_UI);
                break;
            case CUE_PICKUP:
                retro_sfx(SFX_PICKUP);
                break;
            case CUE_ALARM:
                retro_sfx(SFX_ALARM);
                break;
        }
    }
}

/** Where the loop's input comes from: this machine's keys and joysticks. A two-machine edition
 * passes its own, with the same members, to run(). */
class LocalPads
{
  public:
    void init()
    {
        retro_input_init(&cfg_controls);
    }
    void poll()
    {
        retro_input_poll();
    }
    unsigned actions(unsigned char player)
    {
        return retro_input_actions(player);
    }
    int key()
    {
        return retro_input_key();
    }
    bool quit()
    {
        return retro_input_quit() != 0;
    }
};

/* The closing jingle plays out; then a key leaves. */
template <class Game, class Pads> void farewell(const Game &game, Pads &pads)
{
    int hold = 0;
    int key;
    retro_music(0);
    if (game.ending() == WIN) {
        retro_sfx(SFX_JINGLE_VICTORY);
    } else if (game.ending() == LOSE) {
        retro_sfx(SFX_JINGLE_DEFEAT);
    } else {
        retro_sfx(SFX_JINGLE_QUIT);
    }
    for (;;) {
        pads.poll();
        key = retro_sound_key(pads.key());
        if (pads.quit() ||
            (hold == 105 && (game.ending() == QUIT || (key && key != RETRO_REDRAW)))) {
            break;
        }
        next_frame();
        if (hold < 105) {
            ++hold;
        }
    }
}

template <class Game, class Pads>
int run(Game &game, const char *title, void (*draw)(const Game &), Pads &pads)
{
    int key;
    bool redraw;
    unsigned input;
    if (!screen::open(title)) {
        return 1;
    }
    screen::define_art();
    pads.init();
    game.start();
    retro_music(1);
#ifdef RETRO_SOUND
    if (!cfg_controls_values[cfg_controls_setting_sound]) {
        retro_sound_key(RETRO_SOUND_MUTE_KEY);
    }
#endif
    draw(game);
    next_frame();
    while (game.ending() == PLAYING) {
        pads.poll();
#ifdef RETRO_TEST_HOOKS
        if (pads.key() == RETRO_QUIT) {
            break;
        }
#endif
        key = pads.key();
        input = pads.actions(1);
        if (key && !retro_sound_key(key)) {
            input = 0;
        }
        game.forget_cues();
        if (pads.quit() || CMS_HAS(input, quit)) {
            game.quit();
            redraw = true;
        } else {
            redraw = game.step(input, pads.actions(2));
            sound(game);
        }
        if (redraw || pads.key() == RETRO_REDRAW) {
            draw(game);
        }
        next_frame();
    }
#ifndef RETRO_TEST_HOOKS
    if (pads.key() != RETRO_QUIT) {
        farewell(game, pads);
    }
#endif
    screen::close();
    return 0;
}

template <class Game> int run(Game &game, const char *title, void (*draw)(const Game &))
{
    LocalPads pads;
    return run(game, title, draw, pads);
}

} // namespace expedition

#endif

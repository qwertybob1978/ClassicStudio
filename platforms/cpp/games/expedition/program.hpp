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

/* The closing jingle plays out; then a key leaves. */
template <class Game> void farewell(const Game &game)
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
        retro_input_poll();
        key = retro_sound_key(retro_input_key());
        if (retro_input_quit() ||
            (hold == 105 && (game.ending() == QUIT || (key && key != RETRO_REDRAW)))) {
            break;
        }
        next_frame();
        if (hold < 105) {
            ++hold;
        }
    }
}

template <class Game> int run(Game &game, const char *title, void (*draw)(const Game &))
{
    int key;
    bool redraw;
    unsigned input;
    if (!screen::open(title)) {
        return 1;
    }
    screen::define_art();
    retro_input_init(&cfg_controls);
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
        retro_input_poll();
#ifdef RETRO_TEST_HOOKS
        if (retro_input_key() == RETRO_QUIT) {
            break;
        }
#endif
        key = retro_input_key();
        input = retro_input_actions(1);
        if (key && !retro_sound_key(key)) {
            input = 0;
        }
        game.forget_cues();
        if (retro_input_quit() || CMS_HAS(input, quit)) {
            game.quit();
            redraw = true;
        } else {
            redraw = game.step(input, retro_input_actions(2));
            sound(game);
        }
        if (redraw || retro_input_key() == RETRO_REDRAW) {
            draw(game);
        }
        next_frame();
    }
#ifndef RETRO_TEST_HOOKS
    if (retro_input_key() != RETRO_QUIT) {
        farewell(game);
    }
#endif
    screen::close();
    return 0;
}

} // namespace expedition

#endif

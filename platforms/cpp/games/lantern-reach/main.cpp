/* Lantern Reach: the program. The rules are in reach.cpp, the drawing in view.cpp. */
#include "reach.hpp"
#include "view.hpp"

extern "C" {
#include "retro_game.h"
}
#include "cms_gfx.hpp"
/* game_sound.h before flight.hpp: it wraps the present call that flight_present() makes. */
#include "game_sound.h"
#include "flight.hpp"
extern "C" {
#include "retro_input.h"
}

namespace
{

/* Static memory: too large for the stack of the small targets. */
lantern::Reach game;
lantern::View view;

/** One frame of the game and the sound of what happened in it. */
void step(unsigned int actions)
{
    int hull = game.hull(), kills = game.kills(), ending = game.ending();
    lantern::Mode mode = game.mode();
    game.step(actions);
    if (game.ending() >= 0 && ending < 0) {
        if (game.ending() == lantern::WON) {
            retro_sfx(SFX_JINGLE_CONTRACT_PAID);
        } else if (game.ending() == lantern::LOST) {
            retro_sfx(SFX_JINGLE_SKIFF_LOST);
        }
    } else if (game.hull() < hull) {
        retro_sfx(SFX_HIT);
    } else if (game.kills() != kills) {
        retro_sfx(SFX_EXPLODE);
    } else if (game.mode() == lantern::MODE_DOCK && mode == lantern::MODE_FLIGHT) {
        retro_sfx(SFX_JINGLE_DOCKED);
    } else if (game.mode() == lantern::MODE_FLIGHT && (actions & CMS_ACT(fire)) &&
               game.flash() == 2) {
        retro_sfx(SFX_SHOT);
    }
}

} // namespace

int main()
{
    int key;
    if (retro_gfx_open("Lantern Reach") != 0) {
        return 1;
    }
    flight_no_pointer();
    game.start();
    view.start();
    retro_input_init(&cfg_controls);
    retro_music(1);
    do {
        unsigned int actions;
        view.draw(game);
        flight_present();
        retro_input_poll();
        key = retro_input_key();
        actions = retro_input_actions(1);
        if (key == RETRO_QUIT || key == 27) {
            game.quit();
        }
        step(actions);
    } while (game.ending() < 0);
    view.draw(game);
    retro_gfx_fill(0, (FLIGHT_ROWS / 2 - 3) * 8, FLIGHT_W, 5 * 8, RETRO_BLACK);
    flight_center(FLIGHT_ROWS / 2 - 2, RETRO_YELLOW,
                  text[game.ending() == lantern::WON    ? TEXT_won
                       : game.ending() == lantern::LOST ? TEXT_lost
                                                        : TEXT_quit]
                      .line);
    flight_center(FLIGHT_ROWS / 2, RETRO_WHITE, "PRESS A KEY");
    flight_present();
    if (game.ending() < lantern::QUIT) {
        for (key = 0; key < 40; ++key) {
            retro_input_poll();
            retro_gfx_present();
        }
        do {
            key = retro_gfx_poll_key();
            retro_gfx_present();
        } while (key == 0 || key == RETRO_REDRAW);
    }
    retro_music(0);
    retro_gfx_close();
    return 0;
}

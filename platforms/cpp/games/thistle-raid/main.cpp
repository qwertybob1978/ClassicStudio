/* Thistle Raid: the program. The rules are in raid.cpp, the drawing in view.cpp. */
#include "raid.hpp"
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
thistle::Raid raid;
thistle::View view;

/** One frame of the raid and the sound of what happened in it. */
void step(unsigned int actions)
{
    int ending = raid.ending();
    unsigned char lives = raid.lives(), done = raid.done(), armor = raid.armor();
    short bombs = raid.bomb_count(), ammunition = raid.ammunition();
    raid.step(actions);
    if (raid.ending() >= 0 && ending < 0) {
        if (raid.ending() == thistle::WON) {
            retro_sfx(SFX_JINGLE_HOME_AGAIN);
        } else if (raid.ending() == thistle::LOST) {
            retro_sfx(SFX_JINGLE_DOWNED);
        }
    } else if (raid.lives() != lives || raid.done() != done) {
        retro_sfx(SFX_EXPLODE);
    } else if (raid.armor() < armor) {
        retro_sfx(SFX_HIT);
    } else if (raid.bomb_count() < bombs) {
        retro_sfx(SFX_BOMB);
    } else if (raid.ammunition() < ammunition) {
        retro_sfx(SFX_GUNS);
    }
}

} // namespace

int main()
{
    int key;
    if (retro_gfx_open("Thistle Raid") != 0) {
        return 1;
    }
    flight_no_pointer();
    raid.start();
    view.start();
    retro_input_init(&cfg_controls);
    retro_music(1);
    do {
        unsigned int actions;
        view.draw(raid);
        flight_present();
        retro_input_poll();
        key = retro_input_key();
        actions = retro_input_actions(1);
        if (key == RETRO_QUIT || key == 27) {
            raid.quit();
        }
        step(actions);
    } while (raid.ending() < 0);
    view.draw(raid);
    retro_gfx_fill(0, (FLIGHT_ROWS / 2 - 3) * 8, FLIGHT_W, 5 * 8, RETRO_BLACK);
    flight_center(FLIGHT_ROWS / 2 - 2, RETRO_YELLOW,
                  text[raid.ending() == thistle::WON    ? TEXT_won
                       : raid.ending() == thistle::LOST ? TEXT_lost
                                                        : TEXT_quit]
                      .line);
    flight_center(FLIGHT_ROWS / 2, RETRO_WHITE, "PRESS A KEY");
    flight_present();
    if (raid.ending() < thistle::QUIT) {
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

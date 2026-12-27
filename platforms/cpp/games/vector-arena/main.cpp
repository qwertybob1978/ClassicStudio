/* Vector Arena: the program. The rules are in arena.cpp and the drawing in view.cpp. */
#include "view.hpp"

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
arena::Arena sortie;

void show()
{
    arena::draw(sortie);
    retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
}

/** One frame and the sound of what happened in it. */
void step(int key)
{
    unsigned shot = sortie.shot_ticks();
    unsigned score = sortie.score();
    unsigned lives = sortie.lives();
    unsigned wave = sortie.wave();
    arena::Ending before = sortie.ending();
    sortie.step(key, key == RETRO_QUIT);
    if (sortie.ending() >= 0 && before < 0) {
        if (sortie.ending() == arena::CLEARED) {
            retro_sfx(SFX_JINGLE_ARENA_CLEARED);
        } else if (sortie.ending() == arena::SHIP_LOST) {
            retro_sfx(SFX_JINGLE_SHIP_LOST);
        }
    } else if (sortie.lives() != lives) {
        retro_sfx(SFX_HIT);
    } else if (sortie.wave() != wave) {
        retro_sfx(SFX_JINGLE_WAVE_CLEAR);
    } else if (sortie.score() != score) {
        retro_sfx(SFX_EXPLODE);
    } else if (sortie.shot_ticks() && !shot) {
        retro_sfx(SFX_SHOT);
    }
}

} // namespace

int main()
{
    int key;
    if (retro_gfx_open("Vector Arena") != 0) {
        return 1;
    }
#ifdef RETRO_GFX_MONO_ART
    retro_gfx_mono_begin(); /* Hercules and compact Macintosh: the whole native screen */
#endif
    sortie.start();
    retro_music(1);
    do {
        show();
        key = retro_gfx_poll_key();
        step(key);
    } while (sortie.ending() < 0);
    show();
    if (sortie.ending() != arena::QUIT) {
        while ((key = retro_gfx_poll_key()) == 0 || key == RETRO_REDRAW) {
            retro_gfx_present();
        }
    }
    retro_gfx_close();
    return 0;
}

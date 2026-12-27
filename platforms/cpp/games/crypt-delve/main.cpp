/* Crypt Delve: the program. The rules are in delve.cpp and the drawing in view.cpp. */
#include "view.hpp"

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#include "game_sound.h"
#else
extern "C" {
#include "retro_game.h"
}
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace
{

/* Static memory: the floor is too large for the stack of the small targets. */
crypt::Delve delve;

bool open_screen()
{
#if RETRO_GRAPHICS
    if (retro_gfx_open("Crypt Delve") != 0) {
        return false;
    }
#ifdef RETRO_GFX_MONO_ART
    retro_gfx_mono_begin(); /* Hercules and compact Macintosh: the whole native screen */
#endif
    return true;
#else
    return retro_open("Crypt Delve") != 0;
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

int read_key()
{
#if RETRO_GRAPHICS
    return retro_gfx_poll_key();
#else
    return retro_poll_key();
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

void show()
{
    crypt::draw(delve);
    present();
}

void generate_floor()
{
    crypt::draw_generating();
    present();
    delve.generate_floor();
}

/** One key and the sound of what it did. */
void step(int key)
{
    bool struck = key == ' ' && delve.foe_beside();
    int health = delve.health();
    int items = delve.items_left();
    int floor = delve.floor_number();
    delve.step(key, key == RETRO_QUIT);
    if (delve.ending() == crypt::ESCAPED) {
        retro_sfx(SFX_JINGLE_ESCAPED);
    } else if (delve.ending() == crypt::FALLEN) {
        retro_sfx(SFX_JINGLE_FALLEN);
    } else if (delve.health() < health) {
        retro_sfx(SFX_HURT);
    } else if (struck) {
        retro_sfx(SFX_STRIKE);
    } else if (delve.floor_number() != floor) {
        retro_sfx(SFX_STAIRS);
    } else if (delve.items_left() < items) {
        retro_sfx(SFX_PICKUP);
    }
}

} // namespace

int main()
{
    int key;
    if (!open_screen()) {
        return 1;
    }
    delve.start();
    generate_floor();
    show();
    retro_music(1);
    while (delve.ending() == crypt::EXPLORING) {
        key = read_key();
#ifdef RETRO_TEST_HOOKS
        if (key == RETRO_QUIT) {
            break;
        }
#endif
        if (key) {
            step(key);
            if (delve.wants_floor()) {
                generate_floor();
            }
            show();
        } else {
            present();
        }
    }
#ifndef RETRO_TEST_HOOKS
    if (delve.ending() != crypt::ENDED) {
        while ((key = read_key()) == 0 || key == RETRO_REDRAW) {
            present();
        }
    }
#endif
    close_screen();
    return 0;
}

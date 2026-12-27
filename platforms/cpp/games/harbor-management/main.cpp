/* Breakwater Ledger: the program. The rules are in company.cpp, the keys in session.cpp and the
 * drawing in gfx_view.cpp or text_view.cpp. */
#include "view.hpp"

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
/* M repairs the hull in this game, so the sound is muted with X. */
#define RETRO_SOUND_MUTE_KEY 'x'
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

/* Static memory: the row cache of the text view is large for the small targets' stack. */
harbor::Session session;
harbor::View view;

void sound(harbor::Result::Sound event)
{
    (void)event; /* the text editions are silent */
    switch (event) {
        case harbor::Result::CHARTER_DONE:
            retro_sfx(SFX_JINGLE_CHARTER_DONE);
#if !RETRO_GRAPHICS
            retro_beep();
#endif
            break;
        case harbor::Result::ALERT:
            retro_sfx(SFX_ALERT);
            break;
        case harbor::Result::COIN:
            retro_sfx(SFX_COIN);
            break;
        case harbor::Result::SAIL:
            retro_sfx(SFX_SAIL);
            break;
        case harbor::Result::CONFIRM:
            retro_sfx(SFX_CONFIRM);
            break;
        case harbor::Result::SILENT:
            break;
    }
}

void show()
{
    view.draw(session);
#if RETRO_GRAPHICS
    retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
#endif
}

} // namespace

int main()
{
    if (!view.open("Breakwater Ledger")) {
        return 1;
    }
    retro_music(1);
    session.start(0);
    view.clear();
    show();
    for (;;) {
        int key = retro_poll_key();
        if (!key) {
            retro_wait_frame();
            continue;
        }
        harbor::Result result = session.key(key, key == RETRO_REDRAW, key == RETRO_QUIT);
        if (result.screen == harbor::Result::UNCHANGED) {
            continue;
        }
        if (result.screen == harbor::Result::QUIT) {
            break;
        }
        if (result.screen == harbor::Result::CLEAR_AND_DRAW) {
            view.clear();
        }
        sound(result.sound);
        show();
    }
    retro_close();
    return 0;
}

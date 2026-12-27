/* Touchline Cup: a compact turn-based football match. The rules are in match.cpp, the keys in
 * session.cpp and the drawing in gfx_view.cpp or text_view.cpp. */
#include "session.hpp"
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

/* Static memory: the row cache of the text view is large for the small targets' stack. */
touchline::Session session;
touchline::View view;

void sound(touchline::Result::Sound event)
{
    (void)event; /* the text editions are silent */
    switch (event) {
        case touchline::Result::WHISTLE:
            retro_sfx(SFX_WHISTLE);
            break;
        case touchline::Result::GOAL:
            retro_sfx(SFX_JINGLE_GOAL);
#if !RETRO_GRAPHICS
            retro_beep();
#endif
            break;
        case touchline::Result::FULL_TIME:
            retro_sfx(SFX_JINGLE_FULL_TIME);
            break;
        case touchline::Result::PASS:
            retro_sfx(SFX_PASS);
            break;
        case touchline::Result::TACKLE:
            retro_sfx(SFX_TACKLE);
            break;
        case touchline::Result::KICK:
            retro_sfx(SFX_KICK);
            break;
        case touchline::Result::SILENT:
            break;
    }
}

void show()
{
    view.draw(session.match());
#if RETRO_GRAPHICS
    retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
#endif
}

} // namespace

int main()
{
    if (!view.open("Touchline Cup")) {
        return 1;
    }
    retro_music(1);
    retro_sfx(SFX_WHISTLE);
    session.start();
    view.clear();
    show();
    for (;;) {
        int key = retro_poll_key();
        if (!key) {
            retro_wait_frame();
            continue;
        }
        touchline::Result result = session.key(key, key == RETRO_REDRAW, key == RETRO_QUIT);
        if (result.screen == touchline::Result::UNCHANGED) {
            continue;
        }
        if (result.screen == touchline::Result::QUIT) {
            break;
        }
        if (result.screen == touchline::Result::CLEAR_AND_DRAW) {
            view.clear();
        }
        sound(result.sound);
        show();
    }
    retro_close();
    return 0;
}

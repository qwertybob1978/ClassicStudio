/* Watershed Councils: settle the basin or capture the Highland capital. The rules are in realm.cpp,
 * the keys in session.cpp and the drawing in gfx_view.cpp or text_view.cpp. */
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

/* Static memory: too large for the stack of the small targets. */
watershed::Session session;
watershed::View view;

void sound(watershed::Result::Sound event)
{
    (void)event; /* the text editions are silent */
    switch (event) {
        case watershed::Result::SELECT:
            retro_sfx(SFX_SELECT);
            break;
        case watershed::Result::CLASH:
            retro_sfx(SFX_CLASH);
            break;
        case watershed::Result::ALERT:
            retro_sfx(SFX_ALERT);
            break;
        case watershed::Result::BUILD:
            retro_sfx(SFX_BUILD);
            break;
        case watershed::Result::FANFARE:
            retro_sfx(SFX_JINGLE_FANFARE);
#if !RETRO_GRAPHICS
            retro_beep();
#endif
            break;
        case watershed::Result::DEFEAT:
            retro_sfx(SFX_JINGLE_DEFEAT);
            break;
        case watershed::Result::SILENT:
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
    if (!view.open("Watershed Councils")) {
        return 1;
    }
    retro_music(1);
    session.new_game();
    view.clear();
    show();
    for (;;) {
        int key = retro_poll_key();
        if (!key) {
            retro_wait_frame();
            continue;
        }
        watershed::Result result = session.key(key, key == RETRO_REDRAW, key == RETRO_QUIT);
        if (result.screen == watershed::Result::UNCHANGED) {
            continue;
        }
        if (result.screen == watershed::Result::QUIT) {
            break;
        }
        if (result.screen == watershed::Result::CLEAR_AND_DRAW) {
            view.clear();
        }
        sound(result.sound);
        sound(result.jingle);
        show();
    }
    retro_close();
    return 0;
}

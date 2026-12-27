/* Depot Shift: the program. The rules are in depot.cpp, the keys in session.cpp and the drawing in
 * gfx_view.cpp or text_view.cpp. */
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
depot::Session session;
depot::View view;

void sound(depot::Result::Sound event)
{
    (void)event; /* the text editions are silent */
    switch (event) {
        case depot::Result::UNDONE:
            retro_sfx(SFX_UNDO);
            break;
        case depot::Result::RESTARTED:
            retro_sfx(SFX_RESET);
            break;
        case depot::Result::SOLVED:
            retro_sfx(SFX_JINGLE_LEVEL_CLEAR);
#if !RETRO_GRAPHICS
            retro_beep();
#endif
            break;
        case depot::Result::PUSHED:
            retro_sfx(SFX_PUSH);
            break;
        case depot::Result::SILENT:
            break;
    }
}

/** Shows the data error until the player quits. */
void refuse()
{
    view.clear();
    view.bad_level();
    for (;;) {
        int key = retro_poll_key();
        if (key == 'q' || key == 'Q' || key == RETRO_QUIT) {
            return;
        }
        retro_wait_frame();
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
    bool running;
    if (!view.open("Depot Shift")) {
        return 1;
    }
    retro_music(1);
    running = session.start(0);
    if (running) {
        view.clear();
        show();
    } else {
        refuse();
    }
    while (running) {
        int key = retro_poll_key();
        if (!key) {
            retro_wait_frame();
            continue;
        }
        depot::Result result = session.key(key);
        switch (result.screen) {
            case depot::Result::UNCHANGED:
                continue;
            case depot::Result::BAD_LEVEL:
                refuse();
                running = false;
                break;
            case depot::Result::QUIT:
                running = false;
                break;
            case depot::Result::CLEAR_AND_DRAW:
                view.clear();
                break;
            case depot::Result::DRAW:
                break;
        }
        sound(result.sound);
        if (running) {
            show();
        }
    }
    retro_close();
    return 0;
}

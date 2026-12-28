/* Tune Deck: the PanelsPP version of platforms/dos/desktop/apps/app_deck.c. */
#include "desktop_music.hpp"
#include "deck_window.hpp"
#include "dwm_backend.hpp"

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    deck::DesktopMusic music;
    deck::DeckWindow *window = new deck::DeckWindow(backend, music);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

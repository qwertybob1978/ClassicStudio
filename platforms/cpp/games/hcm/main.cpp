/* HCM: the program. The rules are in museum.cpp, the pages in view.cpp and the screen in screen.cpp. */
#include "view.hpp"

#if defined(CMS_HCM_PICTURES)
/* Sound: M is the key of the sound mute here; the tune and effects come from hcm.cmsound. */
#include "cms_gfx.hpp"
#include "game_sound.h"
#else
#if defined(RETRO_GRAPHICS)
#include "cms_gfx.hpp"
#else
extern "C" {
#include "retro_game.h"
}
#endif
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace
{

/* Static memory: too large for the stack of the small targets. */
hcm::Museum museum;

bool open_screen()
{
#if defined(RETRO_GRAPHICS)
    return retro_gfx_open("HCM") == 0;
#else
    return retro_open("HCM") != 0;
#endif
}

/** A key that changed something: draws the page and plays what it sounds like. */
void press(int key)
{
    int found = museum.collected_count();
    hcm::Ending before = museum.ending();
    if (key == RETRO_REDRAW) {
        hcm::draw(museum);
    } else if (museum.step(key)) {
        if (museum.ending() != before) {
            retro_sfx(museum.ending() == hcm::WIN      ? SFX_JINGLE_SOLVED
                      : museum.ending() == hcm::CLOSED ? SFX_JINGLE_CLOSING_TIME
                                                       : SFX_WRONG);
        } else {
            retro_sfx(museum.collected_count() != found ? SFX_CLUE : SFX_CLICK);
        }
        hcm::draw(museum);
    }
    (void)found;
    (void)before;
}

} // namespace

int main()
{
    int key;
    if (!open_screen()) {
        return 1;
    }
    museum.start();
    hcm::draw(museum);
    retro_music(1);
    for (;;) {
        retro_wait_frame();
        museum.tick();
        key = retro_poll_key();
        if (key == RETRO_QUIT || key == 'q' || key == 'Q') {
            break;
        }
        if (key >= 'A' && key <= 'Z') {
            key += 'a' - 'A';
        }
        if (key) {
            press(key);
        }
    }
    retro_close();
    return 0;
}

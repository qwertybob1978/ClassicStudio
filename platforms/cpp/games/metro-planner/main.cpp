/* Metro Planner: the program. The rules are in city.cpp, the drawing in view.cpp. */
#include "city.hpp"
#include "view.hpp"

#if !RETRO_GRAPHICS
#error Metro Planner needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"
#if defined(__DOS__)
/* The C header narrows in a conditional expression, which wpp reports. */
#pragma disable_message(716)
#include "dos_mouse.h"
#pragma enable_message(716)
#endif

namespace
{

/* Static memory: too large for the stack of the small targets. */
metro::City city;
metro::View view;

#if defined(__DOS__)
/* The pointer moves the cursor over the map; the left button uses the tool, the right button
 * clears. A click in the tool row picks that tool, a click in the help row gives the key printed
 * there. */
void mouse()
{
    RetroGfxMouse pointer;
    int column, row;
    if (!retro_gfx_mouse(&pointer) || !pointer.inside) {
        return;
    }
    column = pointer.x / 8;
    row = pointer.y / 8;
    if (row >= metro::MAP_ROW && row < metro::MAP_ROW + metro::HEIGHT) {
        city.move_to(static_cast<unsigned char>(column),
                     static_cast<unsigned char>(row - metro::MAP_ROW));
        if (pointer.pressed & DOSMOUSE_LEFT) {
            city.key(' ');
        }
        if (pointer.pressed & DOSMOUSE_RIGHT) {
            city.key('e');
        }
    } else if (pointer.pressed & DOSMOUSE_LEFT) {
        if (row == metro::TOOLBAR_ROW && column < 30) {
            city.key(column / 3 == 9 ? '0' : '1' + column / 3);
        } else if (row == 23) {
            int code;
            if (city.ending() >= 0) {
                code = column < 10 ? 'r' : column < 23 ? 'c' : 'q';
            } else {
                code = column < 8    ? 'n'
                       : column < 14 ? 'p'
                       : column < 21 ? 'v'
                       : column < 27 ? '+'
                                     : 'q';
            }
            city.key(code);
        }
    }
}
#endif

/* The effect of an event; the end of a game plays its jingle once. */
void sound(unsigned char event)
{
    static bool ended = false;
    if (city.ending() >= 0 && !ended) {
        ended = true;
        if (city.ending() != metro::QUIT) {
            retro_sfx(city.ending() == metro::WIN ? SFX_JINGLE_CITY_THRIVES
                                                  : SFX_JINGLE_CITY_FALLS);
        }
        return;
    }
    if (city.ending() < 0) {
        ended = false;
    }
    if (event == metro::EVENT_CLICK) {
        retro_sfx(SFX_CLICK);
    } else if (event == metro::EVENT_BUILD) {
        retro_sfx(SFX_BUILD);
    } else if (event == metro::EVENT_ALARM) {
        retro_sfx(SFX_ALARM);
    } else if (event == metro::EVENT_ERROR) {
        retro_sfx(SFX_ERROR);
    }
}

} // namespace

int main()
{
    unsigned short wait = 0;
    if (!view.open("Metro Planner")) {
        return 1;
    }
    city.start(0);
    retro_music(1);
    for (;;) {
        int key;
#if defined(__DOS__)
        mouse();
#endif
        key = retro_gfx_poll_key();
        if (key == RETRO_REDRAW) {
            city.touch();
        } else if (key) {
            city.key(key);
        }
        if (city.running() && city.ending() < 0 && ++wait >= tuning[0].month_frames) {
            wait = 0;
            city.tick();
        }
        sound(city.take_event());
        if (city.take_dirty()) {
            view.draw(city);
        }
        view.draw_cursor(city);
        retro_gfx_present();
        if (city.quit()) {
            break;
        }
    }
    retro_gfx_close();
    return 0;
}

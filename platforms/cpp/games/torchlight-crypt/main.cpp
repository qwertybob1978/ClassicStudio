/* Torchlight Crypt: the program. The rules are in world.cpp and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Torchlight Crypt needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
crypt::World world;
crypt::View view;

/** One frame of the world and the sound of what happened in it. */
void step()
{
    unsigned hearts = world.hearts();
    unsigned room = world.room();
    unsigned long score = world.score();
    bool key = world.has_key();
    bool swinging = world.attacking() != 0;
    world.tick();
    if (world.outcome()) {
        retro_sfx(world.outcome() > 0 ? SFX_JINGLE_VAULT : SFX_JINGLE_YOU_DIED);
    } else if (world.hearts() < hearts) {
        retro_sfx(SFX_HURT);
    } else if (world.room() != room) {
        retro_sfx(SFX_DOOR);
    } else if (world.has_key() && !key) {
        retro_sfx(SFX_JINGLE_KEY);
    } else if (world.score() != score) {
        retro_sfx(SFX_HIT);
    } else if (world.attacking() && !swinging) {
        retro_sfx(SFX_SWING);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Torchlight Crypt")) {
        return 1;
    }
    retro_music(1);
    world.reset();
    view.draw_all(world);
    while (running) {
        int key = retro_poll_key();
        switch (key) {
            case 'a':
            case 'A':
                world.walk(-1, 0);
                break;
            case 'd':
            case 'D':
                world.walk(1, 0);
                break;
            case 'w':
            case 'W':
                world.walk(0, -1);
                break;
            case 's':
            case 'S':
                world.walk(0, 1);
                break;
            case 'x':
            case 'X':
                world.walk(0, 0);
                break;
            case ' ':
            case 'e':
            case 'E':
                world.swing();
                break;
            case 'p':
            case 'P':
                paused = !paused;
                break;
            case 'r':
            case 'R':
                world.reset();
                view.draw_all(world);
                paused = false;
                break;
            case RETRO_REDRAW:
                view.draw_all(world);
                break;
            case 'q':
            case 'Q':
            case RETRO_QUIT:
                running = false;
                break;
            default:
                break;
        }
        if (!running) {
            break;
        }
        if (!paused) {
            step();
        }
        view.draw_frame(world, paused);
        retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
    }
    retro_close();
    return 0;
}

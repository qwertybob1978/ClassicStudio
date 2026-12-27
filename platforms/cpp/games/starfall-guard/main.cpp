/* Starfall Guard: the program. The rules are in world.cpp and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Starfall Guard needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
starfall::World world;
starfall::View view;

/** One frame of the world and the sound of what happened in it. */
void step()
{
    unsigned lives = world.lives();
    unsigned wave = world.wave();
    bool shot = world.shot().on != 0;
    bool saucer = world.saucer().on != 0;
    unsigned long score = world.score();
    world.tick();
    if (world.outcome()) {
        retro_sfx(world.outcome() > 0 ? SFX_JINGLE_WAVE_CLEAR : SFX_JINGLE_GAME_OVER);
    } else if (world.lives() != lives) {
        retro_sfx(SFX_HIT);
    } else if (world.wave() != wave) {
        retro_sfx(SFX_JINGLE_WAVE_CLEAR);
    } else if (world.score() != score) {
        retro_sfx(SFX_EXPLODE);
    } else if (world.shot().on && !shot) {
        retro_sfx(SFX_SHOT);
    } else if (world.saucer().on && !saucer) {
        retro_sfx(SFX_SAUCER);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Starfall Guard")) {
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
                world.steer(-1);
                break;
            case 'd':
            case 'D':
                world.steer(1);
                break;
            case 's':
            case 'S':
                world.steer(0);
                break;
            case ' ':
            case 'w':
            case 'W':
            case 'e':
            case 'E':
                world.fire();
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

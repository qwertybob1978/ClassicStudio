/* Orbit Pinball: the program. The rules are in world.cpp and physics.cpp, the drawing in view.cpp.
 */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Orbit Pinball needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
/* M is a flipper key here, so the sound is muted with X. */
#define RETRO_SOUND_MUTE_KEY 'x'
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
pinball::World world;
pinball::View view;

/* The effect of each table event, from the Sound editor's pinball.cmsound. */
const unsigned char SOUND[10] = {0,        SFX_FLIPPER, SFX_BUMPER, SFX_SLING, SFX_TARGET,
                                 SFX_LANE, SFX_LAUNCH,  SFX_DRAIN,  SFX_BONUS, SFX_TILT};

/** One frame of the table and the sound of what happened on it. */
void step()
{
    pinball::Event event;
    world.tick();
    event = world.take_event();
    if (event != pinball::NOTHING) {
        retro_sfx(SOUND[event]);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Orbit Pinball")) {
        return 1;
    }
    world.reset();
    view.draw_all(world);
    retro_music(1);
    while (running) {
        int key = retro_poll_key();
        switch (key) {
            case 'a':
            case 'A':
            case 'z':
            case 'Z':
                world.flip_left();
                retro_sfx(SFX_FLIPPER);
                break;
            case 'd':
            case 'D':
            case 'm':
            case 'M':
                world.flip_right();
                retro_sfx(SFX_FLIPPER);
                break;
            case ' ':
            case 'e':
            case 'E':
                world.plunge();
                break;
            case 'w':
            case 'W':
            case 's':
            case 'S':
                world.nudge();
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

/* Sunset Circuit: the program. The rules are in world.cpp, the projection of the road in road.cpp
 * and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Sunset Circuit needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
race::World world;
race::View view;

/** One frame of the race and the sound of what happened in it. */
void step()
{
    race::State state = world.state();
    unsigned lap = world.player().lap;
    unsigned checkpoint = world.checkpoint();
    bool crashing = world.crashing() != 0;
    bool bumping = world.bumping() != 0;
    world.tick();
#ifdef RACE_REDUCED
    world.tick(); /* the slow machines draw every second frame: two steps per picture */
#endif
    if (world.state() == race::OVER && state != race::OVER) {
        retro_sfx(world.outcome() == 1 ? SFX_JINGLE_FINISH : SFX_JINGLE_RACE_OVER);
    } else if (world.crashing() && !crashing) {
        retro_sfx(SFX_CRASH);
    } else if (world.player().lap != lap) {
        retro_sfx(SFX_JINGLE_LAP);
    } else if (world.checkpoint() != checkpoint) {
        retro_sfx(SFX_CHECKPOINT);
    } else if (state == race::COUNTING && world.state() == race::RACING) {
        retro_sfx(SFX_GO);
    } else if (world.bumping() && !bumping) {
        retro_sfx(SFX_BUMP);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Sunset Circuit")) {
        return 1;
    }
    world.init();
    world.reset();
    view.draw_all();
    retro_music(1);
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
            case 'w':
            case 'W':
                if (world.accelerate()) {
                    retro_sfx(SFX_REV);
                }
                break;
            case 's':
            case 'S':
                if (world.player().speed > 160) {
                    retro_sfx(SFX_BRAKE);
                }
                world.brake();
                break;
            case 'x':
            case 'X':
                world.coast();
                break;
            case 'p':
            case 'P':
                paused = !paused;
                break;
            case 'r':
            case 'R':
                world.reset();
                view.draw_all();
                paused = false;
                break;
            case RETRO_REDRAW:
                view.draw_all();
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

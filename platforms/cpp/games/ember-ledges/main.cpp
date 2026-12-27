/* Ember Ledges: the program. The rules are in world.cpp and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Ember Ledges needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
ledges::World world;
ledges::View view;

/** One frame of the world and the sound of what happened in it. */
void step()
{
    unsigned gems = world.gems();
    unsigned lives = world.lives();
    unsigned level = world.level();
    unsigned long score = world.score();
    bool jumped = world.about_to_jump();
    world.tick();
    if (world.outcome()) {
        retro_sfx(world.outcome() > 0 ? SFX_JINGLE_DOOR : SFX_JINGLE_GAME_OVER);
    } else if (world.lives() != lives) {
        retro_sfx(SFX_HURT);
    } else if (world.level() != level) {
        retro_sfx(SFX_JINGLE_DOOR);
    } else if (world.gems() != gems) {
        retro_sfx(SFX_GEM);
    } else if (world.score() != score) {
        retro_sfx(SFX_STOMP);
    } else if (jumped) {
        retro_sfx(SFX_JUMP);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Ember Ledges")) {
        return 1;
    }
    retro_music(1);
    world.reset();
    view.draw_all();
    while (running) {
        int key = retro_poll_key();
        switch (key) {
            case 'a':
            case 'A':
                world.walk(-1);
                break;
            case 'd':
            case 'D':
                world.walk(1);
                break;
            case 's':
            case 'S':
                world.walk(0);
                break;
            case 'w':
            case 'W':
            case ' ':
            case 'e':
            case 'E':
                world.jump();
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

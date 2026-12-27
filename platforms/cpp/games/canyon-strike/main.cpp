/* Canyon Strike: the program. The rules are in world.cpp and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Canyon Strike needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
canyon::World world;
canyon::View view;

/** One frame of the world and the sound of what happened in it. */
void step()
{
    unsigned lives = world.lives();
    unsigned long score = world.score();
    bool fired = world.firing();
    bool boss = world.boss().on;
    world.tick();
    if (world.outcome()) {
        retro_sfx(world.outcome() > 0 ? SFX_JINGLE_BOSS_DOWN : SFX_JINGLE_GAME_OVER);
    } else if (world.lives() != lives) {
        retro_sfx(SFX_HIT);
    } else if (world.boss().on && !boss) {
        retro_sfx(SFX_BOSS);
    } else if (world.score() != score) {
        retro_sfx(SFX_BLAST);
    } else if (fired && !world.firing()) {
        retro_sfx(SFX_SHOT);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Canyon Strike")) {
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
                world.steer_x(-1);
                break;
            case 'd':
            case 'D':
                world.steer_x(1);
                break;
            case 'w':
            case 'W':
                world.steer_y(-1);
                break;
            case 's':
            case 'S':
                world.steer_y(1);
                break;
            case 'x':
            case 'X':
                world.steer_x(0);
                world.steer_y(0);
                break;
            case ' ':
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

/* Comet Courier: the program. The rules are in world.cpp and the drawing in view.cpp. */
#include "view.hpp"
#include "world.hpp"

#if !RETRO_GRAPHICS
#error Comet Courier needs the graphics layer: build it with -DRETRO_GRAPHICS=1
#endif

#include "cms_gfx.hpp"
#include "game_sound.h"

namespace
{

/* Static memory: too large for the stack of the small targets. */
comet::World world;
comet::View view;

void command(int key)
{
    switch (key) {
        case 'a':
        case 'A':
            world.run(-1);
            break;
        case 'd':
        case 'D':
            world.run(1);
            break;
        case 'w':
        case 'W':
            world.jump();
            break;
        case 's':
        case 'S':
            world.duck();
            break;
        case 'x':
        case 'X':
            world.stop();
            break;
        case ' ':
        case 'e':
        case 'E':
            world.fire();
            break;
        default:
            break;
    }
}

/** One frame of the world and the sound of what happened in it. */
void step()
{
    const comet::Courier &courier = world.courier();
    comet::Courier before = courier;
    unsigned score = world.score();
    world.tick();
    if (world.outcome()) {
        retro_sfx(world.outcome() > 0 ? SFX_JINGLE_WIN : SFX_JINGLE_LOSE);
    } else if (courier.lives < before.lives || courier.hp < before.hp) {
        retro_sfx(SFX_HURT);
    } else if (courier.gems != before.gems) {
        retro_sfx(SFX_GEM);
    } else if (before.has_key && !courier.has_key) {
        retro_sfx(SFX_DOOR);
    } else if ((courier.has_key && !before.has_key) || courier.ammo > before.ammo ||
               courier.hp > before.hp) {
        retro_sfx(SFX_PICKUP);
    } else if (courier.ammo < before.ammo) {
        retro_sfx(SFX_FIRE);
    } else if (world.score() != score) {
        retro_sfx(SFX_ZAP);
    } else if (before.on_ground && !courier.on_ground && courier.vy < 0) {
        retro_sfx(SFX_JUMP);
    }
}

} // namespace

int main()
{
    bool paused = false, running = true;
    if (!view.open("Comet Courier")) {
        return 1;
    }
    world.reset();
    view.draw_all(world);
    retro_music(1);
    while (running) {
        int key = retro_poll_key();
        switch (key) {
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
                command(key);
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

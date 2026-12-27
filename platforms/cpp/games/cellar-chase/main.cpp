/* Cellar Chase: a real-time maze chase on the portable graphics layer (retro_gfx.h). The keys and
 * the sounds are here; the rules are in maze.cpp and the drawing in maze_view.cpp. */
#include "cms_gfx.hpp"
#include "game_sound.h"
#include "maze_view.hpp"

#if !RETRO_GRAPHICS
#error Cellar Chase needs the graphics layer: build it with -DRETRO_GRAPHICS=1 and a retro_gfx_<platform>.c backend
#endif

namespace
{

/** One frame of the rules, and the sound that tells what happened in it. */
void play(maze::Maze &model)
{
    unsigned char lives = model.lives();
    unsigned short dots = model.dots_left();
    unsigned long score = model.score();
    model.tick();
    if (model.outcome()) {
        retro_sfx(model.outcome() > 0 ? SFX_JINGLE_CLEARED : SFX_JINGLE_GAME_OVER);
    } else if (model.lives() != lives) {
        retro_sfx(SFX_CAUGHT);
    } else if (model.fright() == maze::FRIGHT_FRAMES - 1) {
        retro_sfx(SFX_POWER);
    } else if (model.score() != score && model.dots_left() == dots) {
        retro_sfx(SFX_BITE);
    }
#if RETRO_GFX_VOICES > 1
    else if (model.dots_left() != dots) {
        retro_sfx(SFX_DOT);
    }
#endif
}

/* Static memory: too large for the stack of the small targets. */
maze::Maze model;
maze::MazeView view;

} // namespace

int main()
{
    bool paused = false;
    bool running = true;
    if (!view.open("Cellar Chase")) {
        return 1;
    }
    retro_music(1);
    model.reset();
    view.draw_all();
    while (running) {
        switch (retro_poll_key()) {
            case 'w':
            case 'W':
                model.steer(maze::UP);
                break;
            case 'd':
            case 'D':
                model.steer(maze::RIGHT);
                break;
            case 's':
            case 'S':
                model.steer(maze::DOWN);
                break;
            case 'a':
            case 'A':
                model.steer(maze::LEFT);
                break;
            case 'p':
            case 'P':
                paused = !paused;
                break;
            case 'r':
            case 'R':
                model.reset();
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
            play(model);
        }
        view.draw(model, paused);
        retro_gfx_present(); /* here, not in the view: retro_sound.h advances the tune with it */
    }
    retro_close();
    return 0;
}

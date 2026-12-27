/* Mars Conquest: the program. The battle is World (world.cpp, paths.cpp, ai.cpp), the screen and
 * the keys are Console. Present at the machine's refresh rate; the simulation takes one step every
 * few frames. */
#include "console.hpp"

extern "C" {
#include "retro_game.h"
}
#include "cms_gfx.hpp"
extern "C" {
#include "retro_input.h"
}

namespace
{

/* Static memory: too large for the stack of the small targets. */
mars::World world;
mars::Console console;

int wait_key()
{
    for (;;) {
        retro_input_poll();
        if (retro_input_key()) {
            return retro_input_key();
        }
        console.sound_frame();
        retro_gfx_present();
    }
}

bool leaving(int key)
{
    return key == 81 || key == 27;
}

/* The frames of one mission until it ends; false when the window was closed. */
bool play()
{
    unsigned char phase = 0;
    bool open = true;
    while (world.ending() < 0) {
        unsigned int actions;
        int key;
        retro_input_poll();
        key = retro_input_key();
        if (key == RETRO_QUIT) {
            world.leave();
            open = false;
            break;
        }
        actions = retro_input_actions(1);
        console.input(actions, key);
        if (world.ending() >= 0) {
            break;
        }
        if (++phase >= console.frame_divisor()) {
            phase = 0;
            world.tick();
            console.after_tick();
        }
        console.frame(!phase || key != 0 || actions != 0);
        console.sound_frame();
        retro_gfx_present();
    }
    return open;
}

/* The missions from the chosen one: a victory leads on, the last one or a defeat ends it. */
void campaign(unsigned char mission)
{
    for (;;) {
        int key;
        console.briefing(mars_story_briefs[mission]);
        key = wait_key();
        if (leaving(key) || key == RETRO_QUIT) {
            world.leave();
            return;
        }
        world.reset(mission);
        console.start_mission(mission);
        if (!play()) {
            return;
        }
        if (world.ending() < mars::QUIT && !(world.ending() & 1) && mission + 1 < MARS_MISSIONS) {
            ++mission;
        } else {
            return;
        }
    }
}

} // namespace

int main()
{
    int key;
    unsigned char mission = 0;
    if (retro_gfx_open("Mars Conquest") != 0) {
        return 1;
    }
    world.clear_ending();
    retro_input_init(&cfg_mars);
    console.open(world);
    console.briefing(mars_story_intro);
    key = wait_key();
    if (leaving(key)) {
        world.leave();
    } else if (key != RETRO_QUIT) {
        if (key >= 49 && key < 49 + MARS_MISSIONS) {
            mission = static_cast<unsigned char>(key - 49);
        }
        campaign(mission);
    }
    if (world.ending() >= 0 && world.ending() != mars::QUIT) {
        bool defeat = (world.ending() & 1) != 0;
        console.hide_cursor();
        console.briefing(defeat ? mars_story_defeat : mars_story_victory);
        console.victory_or_defeat(defeat);
        wait_key();
    }
    retro_gfx_close();
    return 0;
}

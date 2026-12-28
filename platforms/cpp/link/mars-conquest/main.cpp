/* Mars Conquest on two machines: the host leads the legion, the guest the Syndicate, one
 * headquarters against the other (no computer opponent). Both machines simulate the whole battle.
 * Every frame each sends the buttons it pressed; both apply the host's and then the guest's to that
 * player's own cursor, menus and selection. */
#include "console.hpp"

extern "C" {
#include "retro_game.h"
}
#include "cms_gfx.hpp"
extern "C" {
#include "retro_input.h"
}
#include "mars_edition.h"
#include "cms_link.hpp"

namespace
{

const int GAME_ID = 4;
/* Sent in place of the survey map bit, which each machine handles for itself. */
const unsigned LINK_QUIT = 1U << cfg_mars_action_overview;
/* Frames per simulation step while two machines play: the editions differ on their own, but both
 * machines run in lockstep and must step on the same frame. */
const unsigned char LINK_DIVISOR = 5;

/* The 1-bit editions have no character layer: the connect screen is drawn with the game's own text.
 */
class DeskScreen : public cms::LinkScreen
{
  public:
    virtual void clear()
    {
        mars::Console::plain_clear();
    }
    virtual void text(int column, int row, const char *line)
    {
        mars::Console::plain_text(column, row, line);
    }
};

/* Static memory: too large for the stack of the small targets. */
mars::World world;
mars::Console console;
mars::Console::Seat seats[2];
cms::Link linked;
#ifdef CSLINK_TEST_ROLE
unsigned frames;

/* The test players: select the force, send it around and open the build menu, each in their way. */
unsigned script()
{
    unsigned n = ++frames;
    if (n >= 500) {
        return LINK_QUIT;
    }
    if (n == 10) {
        return 1U << cfg_mars_action_forces;
    }
    if (n > 20 && n < 40) {
        return 1U << (linked.host() ? cfg_mars_action_right : cfg_mars_action_left);
    }
    if (n == 50) {
        return 1U << cfg_mars_action_confirm;
    }
    if (n == 100 || n == 101) {
        return 1U << cfg_mars_action_build;
    }
    if (n == 110) {
        return 1U << cfg_mars_action_down;
    }
    if (n == 120) {
        return 1U << cfg_mars_action_select;
    }
    if (n % 200 == 150) {
        return 1U << cfg_mars_action_forces;
    }
    if (n % 200 == 170) {
        return 1U << cfg_mars_action_attack;
    }
    return 0;
}
#endif

unsigned state_hash()
{
    unsigned h = world.random_state();
    int i;
    h = cms::Link::hash(h, (unsigned char)world.ticks());
    for (i = 0; i < 2; ++i) {
        h = cms::Link::hash(h, (unsigned char)world.side(i).credits);
        h = cms::Link::hash(h, (unsigned char)(world.side(i).credits >> 8));
    }
    for (i = 0; i < MARS_CAP; ++i) {
        if (!world.actor(i).hp) {
            continue;
        }
        h = cms::Link::hash(h, world.actor(i).x);
        h = cms::Link::hash(h, world.actor(i).y);
        h = cms::Link::hash(h, (unsigned char)world.actor(i).hp);
    }
    return h;
}

/* While a briefing waits for a key the other machine must still be answered. The test build presses
 * Enter itself. */
int wait_key()
{
    for (;;) {
        retro_input_poll();
        if (retro_input_key()) {
            return retro_input_key();
        }
        if (world.versus()) {
            linked.pump();
            linked.tick();
#ifdef CSLINK_TEST_ROLE
            return 13;
#endif
        }
        console.sound_frame();
        retro_gfx_present();
    }
}

bool leaving(int key)
{
    return key == 81 || key == 27;
}

/* Both players begin at their own headquarters. */
void begin_seats()
{
    unsigned char side, mine = world.me();
    for (side = 0; side < 2; ++side) {
        console.first_seat(seats[side], side);
    }
    console.sit(seats[mine], mine);
}

/* One frame of input. False when the battle cannot go on (the link ended). */
bool link_step(unsigned actions, int key)
{
    unsigned mine, theirs = 0, inputs[2];
    unsigned char side, self = world.me();
    bool overview = console.overview();
    if (key == 77) {
        console.toggle_mute();
    }
    mine = actions & ~LINK_QUIT;
    if (key == 81 || key == 27) {
        mine |= LINK_QUIT;
    }
#ifdef CSLINK_TEST_ROLE
    mine = script();
#endif
    if (!linked.exchange(mine, state_hash(), theirs)) {
        linked.report();
        world.leave();
        return false;
    }
    inputs[self] = mine;
    inputs[1 - self] = theirs;
    if (actions & (1U << cfg_mars_action_overview)) {
        overview = !overview;
        console.clear_screen();
    }
    console.save(seats[self]);
    for (side = 0; side < 2; ++side) {
        if (inputs[side] & LINK_QUIT) {
            world.leave();
        }
        console.sit(seats[side], side);
        console.set_overview(false);
        console.input(inputs[side] & ~LINK_QUIT, 0);
        console.save(seats[side]);
    }
    console.sit(seats[self], self);
    console.show_overview(overview);
    return world.ending() < 0;
}

/* The frames of one mission until it ends; false when the window was closed. */
bool play()
{
    unsigned char phase = 0;
    while (world.ending() < 0) {
        unsigned actions;
        int key;
        retro_input_poll();
        key = retro_input_key();
        if (key == RETRO_QUIT) {
            world.leave();
            return false;
        }
        actions = retro_input_actions(1);
        if (world.versus()) {
            if (!link_step(actions, key)) {
                break;
            }
        } else {
            console.input(actions, key);
        }
        if (world.ending() >= 0) {
            break;
        }
        if (++phase >= (world.versus() ? LINK_DIVISOR : console.frame_divisor())) {
            phase = 0;
            world.tick();
            console.after_tick();
        }
        console.frame(!phase || key != 0 || actions != 0);
        console.sound_frame();
        retro_gfx_present();
    }
    return true;
}

/* The missions from the chosen one: a victory leads on, but not between two players. */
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
        if (world.versus()) {
            begin_seats();
        }
        if (!play()) {
            return;
        }
        if (!world.versus() && world.ending() < mars::QUIT && !(world.ending() & 1) &&
            mission + 1 < MARS_MISSIONS) {
            ++mission;
        } else {
            return;
        }
    }
}

/* The host's choice of battle counts. */
unsigned char chosen_mission(unsigned char mission)
{
    unsigned theirs = 0;
    if (world.versus() && linked.exchange(mission, 0, theirs) && !linked.host()) {
        mission = (unsigned char)theirs;
    }
    return mission < MARS_MISSIONS ? mission : 0;
}

#ifdef CSLINK_TEST_ROLE
void log_result()
{
    static cms::LinkLog log;
    log.clear();
    log.number("mars ticks=", world.ticks());
    log.number(" credits=", world.side(0).credits);
    log.number("/", world.side(1).credits);
    log.number(" hq=", world.actor(world.headquarters(0)).hp);
    log.number("/", world.actor(world.headquarters(1)).hp);
    log.number(" hash=", state_hash());
    log.number(" link=", (unsigned)linked.state());
    log.number(" errors=", linked.errors());
    log.write();
}
#endif

} // namespace

int main()
{
    DeskScreen screen;
    int key;
    unsigned char mission = 0;
    bool versus;
    if (retro_gfx_open("Mars Conquest") != 0) {
        return 1;
    }
    world.clear_ending();
    retro_input_init(&cfg_mars);
    console.open(world);
    /* The 1-bit editions have a smaller map than the colour ones: the map size is the version, and
     * the connect screen refuses such a pair. */
    linked.set(screen, GAME_ID, MARS_SIZE);
    versus = linked.lobby(0);
    world.set_players(versus, (unsigned char)(versus && !linked.host()));
    console.briefing(mars_story_intro);
    key = wait_key();
    if (leaving(key)) {
        world.leave();
    } else if (key != RETRO_QUIT) {
        if (key >= 49 && key < 49 + MARS_MISSIONS) {
            mission = static_cast<unsigned char>(key - 49);
        }
        campaign(chosen_mission(mission));
    }
    if (world.ending() >= 0 && world.ending() != mars::QUIT) {
        bool defeat = (world.ending() & 1) != 0;
        console.hide_cursor();
        console.briefing(defeat ? mars_story_defeat : mars_story_victory);
        console.victory_or_defeat(defeat);
        wait_key();
    }
    retro_gfx_close();
#ifdef CSLINK_TEST_ROLE
    log_result();
#endif
    linked.end();
    return 0;
}

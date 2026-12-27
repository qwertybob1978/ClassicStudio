/* Lucky Reels: the program. The rules are in reels.cpp, the keys in session.cpp and the drawing in
 * view.cpp; the sounds and the turning of the reels are here. */
#include <stdio.h>
#include <string.h>
#include "view.hpp"
#include "session.hpp"
#if RETRO_GRAPHICS
#include "game_sound.h"
#else
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#endif

namespace
{

/* Static memory: too large for the stack of the small targets. */
reels::Session session;
reels::View view;

/* Here and not in the view: retro_sound.h advances the tune with every presented frame. */
void present()
{
#if RETRO_GRAPHICS
    retro_gfx_present();
#endif
}

void win_text(char *text)
{
    static const char *const names[] = {"", "ONE", "TWO", "THREE"};
    const reels::Machine &machine = session.machine();
    if (!machine.win_kind()) {
        strcpy(text, machine.spins() ? "NO WIN" : "SPIN TO PLAY");
    } else {
        sprintf(text, "%s %s: WIN %ld", names[machine.win_kind()],
                reels::symbol_name(machine.win_symbol()), machine.last_win());
    }
}

void draw(const char *message, const unsigned char *spinning, const unsigned char *held)
{
    view.machine(session.machine(), message, spinning, held);
    present();
}

void draw_current(const char *message)
{
    unsigned char held[reels::REELS];
    int i;
    for (i = 0; i < reels::REELS; ++i) {
        held[i] = session.machine().held(i);
    }
    draw(message, 0, held);
}

void show_again()
{
    char text[48];
    view.clear();
    if (session.menu_open()) {
        view.menu();
        present();
    } else {
        win_text(text);
        draw_current(text);
    }
}

/* The reels turn for a moment and stop from left to right. */
void animate(const unsigned char *held)
{
    unsigned char spinning[reels::REELS], was[reels::REELS];
    int reel, frame;
    int frames = (unsigned char)reels::tuning().spin_frames;
    for (reel = 0; reel < reels::REELS; ++reel) {
        was[reel] = 0;
    }
    for (frame = 0; frame < frames; ++frame) {
        for (reel = 0; reel < reels::REELS; ++reel) {
            bool stopped = held[reel] || frame >= frames / 2 + reel * (frames / 6 + 1);
            spinning[reel] = (unsigned char)(stopped ? 0 : frame + 1);
        }
        draw("SPINNING...", spinning, held);
        for (reel = 0; reel < reels::REELS; ++reel) {
            if (!held[reel] && !spinning[reel] && was[reel]) {
                retro_sfx(SFX_STOP);
            }
        }
        for (reel = 0; reel < reels::REELS; ++reel) {
            was[reel] = spinning[reel];
        }
    }
}

void spin()
{
    reels::Machine &machine = session.machine();
    char text[48];
    unsigned char held[reels::REELS];
    unsigned char none[reels::REELS] = {0, 0, 0};
    int i;
    for (i = 0; i < reels::REELS; ++i) {
        held[i] = machine.held(i);
    }
    if (!machine.spin()) {
        retro_sfx(SFX_ERROR);
        return;
    }
    retro_sfx(SFX_SPIN);
    for (i = 0; i < reels::REELS; ++i) {
        held[i] = (unsigned char)(held[i] && machine.hold_spent());
    }
    animate(held);
    win_text(text);
    draw(text, 0, none);
    if (machine.ending() != reels::RUNNING) {
        retro_sfx(machine.ending() == reels::JACKPOT ? SFX_JINGLE_JACKPOT
                                                     : SFX_JINGLE_OUT_OF_CREDITS);
    } else if (machine.last_win() > 0) {
        retro_sfx(machine.win_kind() == 3 ? SFX_JINGLE_BIG_WIN : SFX_WIN);
    }
#if !RETRO_GRAPHICS
    if (machine.last_win() > 0) {
        retro_beep();
    }
#endif
}

} // namespace

int main()
{
    bool running = true;
    char text[48];
    if (!view.open("Lucky Reels")) {
        return 1;
    }
    session.reset();
    view.menu();
    present();
    retro_music(1);
    while (running) {
        int key = retro_poll_key();
        if (!key) {
            session.idle();
            retro_wait_frame();
            continue;
        }
        switch (session.key(key)) {
            case reels::QUIT:
                running = false;
                break;
            case reels::NOTHING:
                break;
            case reels::SHOW_PAYS:
                view.pays();
                present();
                break;
            case reels::RETURN:
                show_again();
                break;
            case reels::BEGIN:
                view.clear();
                draw_current("SPIN TO PLAY");
                break;
            case reels::SPIN:
                spin();
                break;
            case reels::BET:
                retro_sfx(SFX_CLICK);
                win_text(text);
                draw_current(text);
                break;
            case reels::HELD:
                retro_sfx(SFX_HOLD);
                win_text(text);
                draw_current(text);
                break;
            case reels::NEW_GAME:
                view.clear();
                win_text(text);
                draw_current(text);
                break;
            case reels::DRAW:
                win_text(text);
                draw_current(text);
                break;
        }
    }
    retro_close();
    return 0;
}

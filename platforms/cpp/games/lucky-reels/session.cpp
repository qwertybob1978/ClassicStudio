#include "session.hpp"
#include "line_screen.hpp"

namespace reels
{

Action Session::key(int key)
{
    if (key == RETRO_QUIT || key == 'q' || key == 'Q') {
        return QUIT;
    }
    if (pays_open_) {
        pays_open_ = 0;
        return RETURN;
    }
    if (key == 'p' || key == 'P') {
        pays_open_ = 1;
        return SHOW_PAYS;
    }
    if (key == RETRO_REDRAW) {
        return RETURN;
    }
    if (menu_open_) {
        if (!table::is_confirm(key)) {
            return NOTHING;
        }
        machine_.new_session(idle_frames_);
        menu_open_ = 0;
        return BEGIN;
    }
    switch (key) {
        case 'w':
        case 'W':
            machine_.change_bet(1);
            return BET;
        case 's':
        case 'S':
            machine_.change_bet(-1);
            return BET;
        case '1':
        case '2':
        case '3':
            return machine_.toggle_hold(key - '1') ? HELD : DRAW;
        case 'r':
        case 'R':
            if (machine_.ending() == RUNNING) {
                return DRAW;
            }
            machine_.new_session(idle_frames_ + machine_.spins() + 1);
            return NEW_GAME;
        default:
            return table::is_confirm(key) ? SPIN : DRAW;
    }
}

} // namespace reels

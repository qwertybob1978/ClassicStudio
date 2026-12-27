/* The keys of Touchline Cup. */
#include "session.hpp"

namespace touchline
{

Result Session::key(int key, bool redraw, bool quit)
{
    Result result;
    int action = 0;
    bool playing = !match_.over();
    int goals = match_.score(PLAYER) + match_.score(RIVAL);
    result.screen = Result::DRAW;
    result.sound = Result::SILENT;
    if (quit || key == 'q' || key == 'Q') {
        result.screen = Result::QUIT;
        return result;
    }
    if (key == 'r' || key == 'R') {
        match_.reset();
        result.sound = Result::WHISTLE;
    } else if (redraw) {
        result.screen = Result::CLEAR_AND_DRAW;
    } else if (playing) {
        switch (key) {
            case 'w':
            case 'W':
                action = match_.step(0, -1);
                break;
            case 's':
            case 'S':
                action = match_.step(0, 1);
                break;
            case 'a':
            case 'A':
                action = match_.step(-1, 0);
                break;
            case 'd':
            case 'D':
                action = match_.step(1, 0);
                break;
            case 'g':
            case 'G':
                match_.switch_player();
                break;
            case 'i':
            case 'I':
                match_.change_aim(-1);
                break;
            case 'k':
            case 'K':
                match_.change_aim(1);
                break;
            case 'p':
            case 'P':
                action = match_.pass();
                break;
            case 't':
            case 'T':
                action = match_.tackle();
                break;
            case ' ':
                action = match_.shoot();
                break;
            case 'e':
            case 'E':
                match_.wait();
                action = 1;
                break;
            default:
                result.screen = Result::UNCHANGED;
                return result;
        }
    }
    if (action) {
        match_.advance(action == 2);
        if (match_.score(PLAYER) + match_.score(RIVAL) != goals) {
            result.sound = Result::GOAL;
        } else if (playing && match_.over()) {
            result.sound = Result::FULL_TIME;
        } else if (key == 'p' || key == 'P') {
            result.sound = Result::PASS;
        } else if (key == 't' || key == 'T') {
            result.sound = Result::TACKLE;
        } else if (key == ' ') {
            result.sound = Result::KICK;
        }
    }
    return result;
}

} // namespace touchline

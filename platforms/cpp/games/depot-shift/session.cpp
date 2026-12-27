#include "session.hpp"

#if RETRO_GRAPHICS
#include "retro_gfx.h"
#endif
#ifndef RETRO_REDRAW
#define RETRO_REDRAW 256
#define RETRO_QUIT 257
#endif

namespace depot
{

static const char *const NOTICE_PUSH = "PUSH EACH CRATE ONTO A GOAL";

bool Session::start(int level)
{
    if (!warehouse_.load(level)) {
        return false;
    }
    notice_ = NOTICE_PUSH;
    return true;
}

void Session::enter(int level, Result &result)
{
    result.screen = start(level) ? Result::CLEAR_AND_DRAW : Result::BAD_LEVEL;
}

Result Session::key(int key)
{
    Result result;
    bool moved = false;
    unsigned long pushes = warehouse_.pushes();
    result.screen = Result::DRAW;
    result.sound = Result::SILENT;
    switch (key) {
        case 'w':
        case 'W':
            moved = warehouse_.move(0, -1);
            break;
        case 's':
        case 'S':
            moved = warehouse_.move(0, 1);
            break;
        case 'a':
        case 'A':
            moved = warehouse_.move(-1, 0);
            break;
        case 'd':
        case 'D':
            moved = warehouse_.move(1, 0);
            break;
        case 'u':
        case 'U':
            if (warehouse_.undo()) {
                notice_ = "MOVE UNDONE";
                result.sound = Result::UNDONE;
            } else {
                notice_ = "NO MOVES TO UNDO";
            }
            break;
        case 'r':
        case 'R':
            enter(warehouse_.level(), result);
            result.sound = Result::RESTARTED;
            break;
        case 'n':
        case 'N':
            if (warehouse_.solved() && !warehouse_.last_level()) {
                enter(warehouse_.level() + 1, result);
            } else {
                notice_ = "COMPLETE THIS LEVEL FIRST";
            }
            break;
        case RETRO_REDRAW:
            result.screen = Result::CLEAR_AND_DRAW;
            break;
        case 'q':
        case 'Q':
        case RETRO_QUIT:
            result.screen = Result::QUIT;
            break;
        default:
            result.screen = Result::UNCHANGED;
            break;
    }
    if (moved) {
        notice_ = NOTICE_PUSH;
        if (warehouse_.solved()) {
            result.sound = Result::SOLVED;
        } else if (warehouse_.pushes() != pushes) {
            result.sound = Result::PUSHED;
        }
    }
    return result;
}

} // namespace depot

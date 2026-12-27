/* The keys of Watershed Councils. */
#include "session.hpp"

namespace watershed
{

void Session::select_next()
{
    int attempt;
    for (attempt = 0; attempt < UNIT_LIMIT; ++attempt) {
        selected_ = (selected_ + 1) % UNIT_LIMIT;
        if (realm_.player_unit(selected_)) {
            return;
        }
    }
    selected_ = UNIT_LIMIT;
}

void Session::new_game()
{
    realm_.reset();
    selected_ = 0;
    if (!realm_.player_unit(selected_)) {
        select_next();
    }
    notice_ = "FOUND TOWNS, TAKE RIVAL CAPITAL";
}

Result::Sound Session::march(int direction)
{
    MoveResult result;
    if (!realm_.player_unit(selected_)) {
        notice_ = "RECRUIT A UNIT AT THE CAPITAL";
        return Result::SILENT;
    }
    result = realm_.move_unit(selected_, direction);
    switch (result) {
        case MOVED:
            notice_ = "UNIT MOVED";
            break;
        case CANNOT_ENTER:
            notice_ = "THAT TERRAIN IS IMPASSABLE";
            break;
        case NEED_MOVES:
            notice_ = "END TURN TO RESTORE MOVEMENT";
            break;
        case UNIT_BLOCKED:
            notice_ = "CELL BLOCKED OR SCOUT CANNOT FIGHT";
            break;
        case DEFEATED:
            notice_ = "UNIT DEFEATED";
            select_next();
            break;
    }
    realm_.refresh_sight();
    return result == MOVED ? Result::SELECT : result == DEFEATED ? Result::CLASH : Result::ALERT;
}

Result::Sound Session::train(int type)
{
    int index = realm_.recruit(PLAYER, type);
    if (index < 0) {
        notice_ = "NEED GOLD AND AN EMPTY CAPITAL";
        return Result::ALERT;
    }
    selected_ = index;
    notice_ = "UNIT JOINS NEXT TURN";
    realm_.refresh_sight();
    return Result::BUILD;
}

Result Session::key(int key, bool redraw, bool quit)
{
    Result result;
    result.screen = Result::DRAW;
    result.sound = Result::SILENT;
    result.jingle = Result::SILENT;
    if (quit || key == 'q' || key == 'Q') {
        result.screen = Result::QUIT;
        return result;
    }
    if (key == '1') {
        new_game();
        result.screen = Result::CLEAR_AND_DRAW;
    } else if (redraw) {
        result.screen = Result::CLEAR_AND_DRAW;
    } else if (!realm_.outcome()) {
        switch (key) {
            case 'w':
            case 'W':
                result.sound = march(NORTH);
                break;
            case 'd':
            case 'D':
                result.sound = march(EAST);
                break;
            case 's':
            case 'S':
                result.sound = march(SOUTH);
                break;
            case 'a':
            case 'A':
                result.sound = march(WEST);
                break;
            case 'g':
            case 'G':
                select_next();
                result.sound = Result::SELECT;
                break;
            case 'f':
            case 'F':
                if (realm_.player_unit(selected_) && realm_.found_town(selected_)) {
                    notice_ = "TOWN FOUNDED";
                    select_next();
                    realm_.refresh_sight();
                    result.sound = Result::BUILD;
                } else {
                    notice_ = "SCOUT + 4 GOLD + OPEN LAND NEEDED";
                    result.sound = Result::ALERT;
                }
                break;
            case 'b':
            case 'B':
                result.sound = train(GUARD);
                break;
            case 'n':
            case 'N':
                result.sound = train(SCOUT);
                break;
            case 'r':
            case 'R':
                realm_.change_study();
                notice_ = "ONE ADVANCE COSTS NINE SCIENCE";
                result.sound = Result::SELECT;
                break;
            case 'e':
            case 'E':
                realm_.end_turn();
                if (!realm_.player_unit(selected_)) {
                    select_next();
                }
                notice_ = "TOWNS GREW; THE RIVAL HAS MOVED";
                result.sound = Result::BUILD;
                break;
            default:
                result.screen = Result::UNCHANGED;
                return result;
        }
        if (realm_.outcome()) {
            result.jingle = realm_.outcome() > 0 ? Result::FANFARE : Result::DEFEAT;
        }
    }
    return result;
}

} // namespace watershed

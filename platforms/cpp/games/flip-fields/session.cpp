#include "session.hpp"
#include "line_screen.hpp"

namespace flip
{

void Session::reset(Stage &stage)
{
    stage_ = &stage;
    notice_ = "";
    start_ = 0;
    cursor_ = 27;
    hints_ = (unsigned char)hints_by_default();
    menu_open_ = 1;
    stage_->show_menu(*this);
}

void Session::move_cursor(int dx, int dy)
{
    int x = cursor_ % SIZE + dx, y = cursor_ / SIZE + dy;
    if (x >= 0 && x < SIZE && y >= 0 && y < SIZE) {
        cursor_ = (unsigned char)(y * SIZE + x);
    }
}

void Session::computer_turns()
{
    while (game_.players() == 1 && !game_.finished() && game_.turn() == LIGHT) {
        int cell;
        notice_ = "COMPUTER THINKS...";
        stage_->show_game(*this);
        cell = computer_.choose(game_.board(), LIGHT, level_);
        if (cell == NONE || !game_.play(cell)) {
            break;
        }
        stage_->sound(FLIP_SOUND);
    }
    if (game_.passed() != EMPTY && !game_.finished()) {
        stage_->sound(PASS_SOUND);
    }
    if (game_.passed() != EMPTY) {
        notice_ = game_.passed() == LIGHT && game_.players() == 1  ? "COMPUTER PASSES"
                  : game_.passed() == DARK && game_.players() == 1 ? "YOU HAVE NO MOVE: PASS"
                                                                   : "NO MOVE: PASS";
    } else if (!game_.finished()) {
        notice_ = "";
    }
    if (game_.finished()) {
        if (game_.ending() == DRAW) {
            stage_->sound(DRAW_SOUND);
        } else if (game_.players() == 2 || game_.ending() == DARK_WINS) {
            stage_->sound(WIN_SOUND);
        } else {
            stage_->sound(LOSE_SOUND);
        }
    }
}

void Session::begin(int players, int level)
{
    game_.start(start_, players);
    level_ = (unsigned char)level;
    cursor_ = 27;
    menu_open_ = 0;
    notice_ = "";
    stage_->clear();
    computer_turns();
}

void Session::menu_key(int key)
{
    switch (key) {
        case '1':
        case '2':
        case '3':
            begin(1, key - '0');
            break;
        case 'p':
        case 'P':
            begin(2, 1);
            break;
        case 'n':
        case 'N':
            start_ = (unsigned char)((start_ + 1) % start_count());
            break;
        default:
            break;
    }
    if (menu_open_) {
        stage_->show_menu(*this);
    } else {
        stage_->show_game(*this);
    }
}

bool Session::key(int key)
{
    if (key == RETRO_QUIT || key == 'q' || key == 'Q') {
        return false;
    }
    if (key == RETRO_REDRAW) {
        if (menu_open_) {
            stage_->show_menu(*this);
        } else {
            stage_->clear();
            stage_->show_game(*this);
        }
        return true;
    }
    if (key == 'h' || key == 'H') {
        hints_ = (unsigned char)!hints_;
    }
    if (menu_open_) {
        menu_key(key);
        return true;
    }
    switch (key) {
        case 'w':
        case 'W':
            move_cursor(0, -1);
            break;
        case 's':
        case 'S':
            move_cursor(0, 1);
            break;
        case 'a':
        case 'A':
            move_cursor(-1, 0);
            break;
        case 'd':
        case 'D':
            move_cursor(1, 0);
            break;
        case 'm':
        case 'M':
            menu_open_ = 1;
            stage_->clear();
            stage_->show_menu(*this);
            return true;
        default:
            if (table::is_confirm(key) && !game_.finished()) {
                if (game_.play(cursor_)) {
                    stage_->sound(PLACE_SOUND);
                    computer_turns();
                } else {
                    notice_ = "NOT A LEGAL MOVE";
                    stage_->sound(ILLEGAL_SOUND);
                }
            }
            break;
    }
    stage_->show_game(*this);
    return true;
}

} // namespace flip

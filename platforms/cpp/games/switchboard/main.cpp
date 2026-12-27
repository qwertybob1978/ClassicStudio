/* Switchboard: turn off the whole board by toggling cells and their neighbours. */
extern "C" {
#include "retro_game.h"
}
#include "board.hpp"

namespace
{

const unsigned char LIT[8] = {0, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0x3c, 0};
const unsigned char DARK[8] = {0, 0, 0, 0x18, 0x18, 0, 0, 0};
const unsigned char CURSOR[8] = {0xff, 0x81, 0x81, 0x81, 0x81, 0x81, 0x81, 0xff};

void draw(const switchboard::Board &board)
{
    int x, y;
    for (y = 0; y < switchboard::SIZE; ++y) {
        for (x = 0; x < switchboard::SIZE; ++x) {
            bool on = board.lit(x, y);
            bool here = x == board.x() && y == board.y();
            unsigned char column = (unsigned char)(2 + x * 3);
            unsigned char row = (unsigned char)(4 + y);
            retro_tile(column, row, on ? LIT : DARK, on ? '*' : '.');
            if (here) {
                retro_sprite(column, row, CURSOR, on ? '*' : '.');
            }
            retro_text((unsigned char)(column - 1), row, here ? "[" : " ");
            retro_text((unsigned char)(column + 1), row, here ? "]" : " ");
        }
    }
    retro_text(2, 9, board.solved() ? "SOLVED! R TO REPLAY" : "TURN OFF ALL LIGHTS");
}

void draw_screen(const switchboard::Board &board)
{
    retro_clear();
    retro_text(2, 1, "SWITCHBOARD");
    retro_text(2, 11, "WASD MOVE, SPACE TOGGLE");
    retro_text(2, 12, "R RESTART, Q QUIT");
    draw(board);
}

/** The next key; a mouse click on a lamp moves the cursor there and toggles it. */
int next_key(switchboard::Board &board)
{
#if defined(__DOS__)
    unsigned char x, y;
    if (retro_mouse_click(&x, &y) && x >= 1 && x < 1 + 3 * switchboard::SIZE && y >= 4 &&
        y < 4 + switchboard::SIZE) {
        board.point((x - 1) / 3, y - 4);
        return ' ';
    }
#else
    (void)board;
#endif
    return retro_poll_key();
}

} // namespace

int main()
{
    switchboard::Board board;
    if (!retro_open("Switchboard")) {
        return 1;
    }
    board.restart();
    draw_screen(board);
    for (;;) {
        int key = next_key(board);
        if (!key) {
            retro_wait_frame();
            continue;
        }
        switch (key) {
            case 'w':
            case 'W':
                board.move_cursor(0, -1);
                break;
            case 's':
            case 'S':
                board.move_cursor(0, 1);
                break;
            case 'a':
            case 'A':
                board.move_cursor(-1, 0);
                break;
            case 'd':
            case 'D':
                board.move_cursor(1, 0);
                break;
            case ' ':
                if (board.toggle()) {
                    retro_beep();
                }
                break;
            case 'r':
            case 'R':
                board.restart();
                break;
            case RETRO_REDRAW:
                draw_screen(board);
                continue;
            case 'q':
            case 'Q':
            case RETRO_QUIT:
                retro_close();
                return 0;
            default:
                continue;
        }
        draw(board);
    }
}

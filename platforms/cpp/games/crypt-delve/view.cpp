/* The drawing of Crypt Delve: the floor in characters, on the graphics or the character layer. */
#include "view.hpp"

#if RETRO_GRAPHICS
#include "cms_gfx.hpp"
#define TEXT(x, y, c, s) retro_gfx_text(x, y, c, s)
#else
extern "C" {
#include "retro_game.h"
}
#define TEXT(x, y, c, s) retro_text(x, y, s)
#endif

namespace crypt
{

namespace
{

#if RETRO_GRAPHICS
const int VISIBLE_ROWS = 21;
#else
const int VISIBLE_ROWS = 13;
#endif

void clear()
{
#if RETRO_GRAPHICS
    retro_gfx_clear(0);
#else
    retro_clear();
#endif
}

/* One row of the floor with the objects and the hero on it. */
void row(const Delve &delve, int y, char *line)
{
    int x, i;
    for (x = 0; x < gen_crypt_WIDTH; ++x) {
        unsigned char cell = delve.cell(x, y);
        /* Not one chained ?: expression: cc65 compiles that into the wrong characters. */
        if (cell == gen_crypt.floor) {
            line[x] = '.';
        } else if (cell == gen_crypt.door) {
            line[x] = '+';
        } else if (cell == gen_crypt.stairs) {
            line[x] = '>';
        } else {
            line[x] = '#';
        }
    }
    for (i = 0; i < delve.object_count(); ++i) {
        const RetroGenObject &object = delve.object(i);
        if (object.y == y && object.type != GONE) {
            line[object.x] = object.type == gen_crypt_object_enemy ? 'E' : '*';
        }
    }
    if (delve.hero() >= 0 && delve.hero() / gen_crypt_WIDTH == y) {
        line[delve.hero() % gen_crypt_WIDTH] = '@';
    }
    line[gen_crypt_WIDTH] = '\0';
}

void message(Ending ending)
{
    switch (ending) {
        case ESCAPED:
            TEXT(0, VISIBLE_ROWS + 1, 7, "You escaped the crypt.");
            break;
        case FALLEN:
            TEXT(0, VISIBLE_ROWS + 1, 2, "The crypt claims you.");
            break;
        case ENDED:
            TEXT(0, VISIBLE_ROWS + 1, 1, "Expedition ended.");
            break;
        default:
            TEXT(0, VISIBLE_ROWS + 1, 1, "WASD move  Space strike  Q quit");
            break;
    }
}

} // namespace

void draw_generating()
{
    clear();
    TEXT(0, 0, 1, "Generating floor...");
}

void draw(const Delve &delve)
{
    int y, screen_row;
    int top = 0;
    char line[gen_crypt_WIDTH + 1];
    char status[] = "Crypt Delve  Floor 0  HP 0";
    /* A floor taller than the screen shows the half the hero is in. */
#if gen_crypt_HEIGHT > 13
    if (delve.hero() / gen_crypt_WIDTH >= VISIBLE_ROWS && gen_crypt_HEIGHT > VISIBLE_ROWS) {
        top = gen_crypt_HEIGHT - VISIBLE_ROWS;
    }
#endif
    clear();
    status[19] = (char)('0' + delve.floor_number());
    status[25] = (char)('0' + delve.health());
    TEXT(0, 0, 1, status);
    for (y = top, screen_row = 1; y < gen_crypt_HEIGHT && screen_row <= VISIBLE_ROWS;
         ++y, ++screen_row) {
        row(delve, y, line);
        TEXT(0, (unsigned char)screen_row, 1, line);
    }
    message(delve.ending());
}

} // namespace crypt

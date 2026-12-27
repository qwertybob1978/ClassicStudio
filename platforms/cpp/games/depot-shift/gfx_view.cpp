#include "view.hpp"

#if RETRO_GRAPHICS

#include <stdio.h>
#include "cms_gfx.hpp"
#define RETRO_ART_DEPOT
#include "retro_art.h"
#ifdef RETRO_GFX_MONO_ART
#include "mono_art.h"
#endif

namespace depot
{

const int BOARD_COL = 7;
const int BOARD_ROW = 4;

#if defined(__DOS__)
/* With a mouse the help lines are clickable: each hotspot stands for the key printed there. */
static const RetroGfxHotspot hotspots[] = {
    RETRO_GFX_HOT(1, 19, 1, 'w'), RETRO_GFX_HOT(2, 19, 1, 'a'),  RETRO_GFX_HOT(3, 19, 1, 's'),
    RETRO_GFX_HOT(4, 19, 1, 'd'), RETRO_GFX_HOT(12, 19, 6, 'u'), RETRO_GFX_HOT(20, 19, 7, 'r'),
    RETRO_GFX_HOT(1, 20, 6, 'q'), RETRO_GFX_HOT(1, 22, 30, 'n')};
#endif

bool View::open(const char *title)
{
    int i;
    if (retro_gfx_open(title)) {
        return false;
    }
#if defined(__DOS__)
    retro_gfx_mouse_hotspots(hotspots, (unsigned char)(sizeof hotspots / sizeof hotspots[0]));
#endif
    for (i = 0; i < ART_DEPOT_COUNT; ++i) {
        art_define2x((unsigned char)(4 * i), art_depot[i]);
    }
#ifdef RETRO_GFX_MONO_ART
    mono_art_register(); /* Hercules and compact Macintosh: the native screen with its own art */
#endif
    return true;
}

void View::clear()
{
    retro_gfx_clear(RETRO_BLACK);
    retro_gfx_frame(BOARD_COL * 8 - 5, BOARD_ROW * 8 - 5, WIDTH * 16 + 10, HEIGHT * 16 + 10,
                    RETRO_GREY);
    retro_gfx_frame(BOARD_COL * 8 - 3, BOARD_ROW * 8 - 3, WIDTH * 16 + 6, HEIGHT * 16 + 6,
                    RETRO_DARK_GREY);
}

void View::line_at(int row, const char *text)
{
    gfx_line(1, (unsigned char)row, 30, RETRO_WHITE, text);
}

void View::bad_level()
{
    line_at(1, "INVALID LEVEL DATA. Q QUITS.");
}

static int picture(const Warehouse &warehouse, int cell)
{
    unsigned char bits = warehouse.cell(cell);
    if (cell == warehouse.worker()) {
        return (bits & GOAL) ? ART_DEPOT_WORKER_GOAL : ART_DEPOT_WORKER;
    }
    if (bits == WALL) {
        return ART_DEPOT_WALL;
    }
    if (bits == (CRATE | GOAL)) {
        return ART_DEPOT_CRATE_DONE;
    }
    if (bits == CRATE) {
        return ART_DEPOT_CRATE;
    }
    return (bits & GOAL) ? ART_DEPOT_GOAL : ART_DEPOT_FLOOR;
}

void View::draw(const Session &session)
{
    const Warehouse &warehouse = session.warehouse();
    char text[40];
    int cell;
    gfx_line(1, 0, 30, RETRO_YELLOW, "DEPOT SHIFT");
    sprintf(text, "LEVEL %u/%u  %s", (unsigned)warehouse.level() + 1, (unsigned)level_count(),
            level_name(warehouse.level()));
    gfx_line(1, 1, 30, RETRO_LIGHT_GREEN, text);
    sprintf(text, "MOVES %lu  PUSHES %lu", warehouse.moves(), warehouse.pushes());
    gfx_line(1, 2, 30, RETRO_WHITE, text);
    for (cell = 0; cell < CELLS; ++cell) {
        art_cell2x((unsigned char)(BOARD_COL + 2 * (cell % WIDTH)),
                   (unsigned char)(BOARD_ROW + 2 * (cell / WIDTH)),
                   (unsigned char)(4 * picture(warehouse, cell)));
    }
    gfx_line(1, 19, 30, RETRO_LIGHT_GREY, "WASD MOVE  U UNDO  R RESET");
    gfx_line(1, 20, 30, RETRO_LIGHT_GREY, "Q QUIT");
    gfx_line(1, 22, 30, RETRO_YELLOW,
             warehouse.solved()
                 ? (warehouse.last_level() ? "ALL LEVELS CLEAR!" : "LEVEL CLEAR! N FOR NEXT LEVEL")
                 : session.notice());
}

} // namespace depot

#endif

/* CMS_VARIANT DRAW_MAZE */
static unsigned char nes_row, nes_full = 1;

static void draw_maze(void)
{
    static unsigned char x, y, rows;
    static unsigned char *cell, *shown;
    rows = nes_full ? MAZE_H : 1;
    nes_full = 0;
    while (rows--) {
        y = nes_row;
        if (++nes_row == MAZE_H) nes_row = 0;
        cell = maze_cells + y * MAZE_W;
        shown = drawn_cells + y * MAZE_W;
        for (x = 0; x < MAZE_W; ++x, ++cell, ++shown) {
            if (*shown == (unsigned char)(*cell + 1)) continue;
            *shown = (unsigned char)(*cell + 1);
            draw_cell(x, y);
        }
    }
}

static void nes_unused_draw_maze(void)
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_ALL */
    nes_full = 1;
    gfx_line(0, 0, 32, RETRO_YELLOW, "CELLAR CHASE");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD STEER  START PAUSE  SEL NEW");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 21, 32, RETRO_YELLOW, maze_outcome > 0 ? "CELLAR CLEARED! PRESS SELECT" :
             maze_outcome < 0 ? "THE GHOSTS WIN. PRESS SELECT" : paused ? "PAUSED" : ready ? "READY!" : fright ? "GHOSTS FLEE!" : "");
/* CMS_END_VARIANT */

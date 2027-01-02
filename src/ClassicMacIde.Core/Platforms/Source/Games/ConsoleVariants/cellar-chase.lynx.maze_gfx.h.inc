/* CMS_VARIANT DRAW_MAZE_2 */
    unsigned char *cell = maze_cells, *shown = drawn_cells;
    for (y = 0; y < MAZE_H; ++y) {
        for (x = 0; x < MAZE_W; ++x, ++cell, ++shown) {
            if (*shown == (unsigned char)(*cell + 1)) continue;
            *shown = (unsigned char)(*cell + 1);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 21, 32, RETRO_YELLOW, maze_outcome > 0 ? "CELLAR CLEARED! PRESS OPT 2" :
             maze_outcome < 0 ? "THE GHOSTS WIN. OPT 2: AGAIN" : paused ? "PAUSED" : ready ? "READY!" : fright ? "GHOSTS FLEE!" : "");
/* CMS_END_VARIANT */

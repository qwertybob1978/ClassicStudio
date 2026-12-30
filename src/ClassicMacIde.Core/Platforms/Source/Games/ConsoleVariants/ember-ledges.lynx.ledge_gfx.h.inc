/* CMS_VARIANT DRAW_LEVEL_2 */
    unsigned char *cell = ledge_cells, *shown = ledge_shown;
    for (y = 0; y < LEDGE_H; ++y) {
        for (x = 0; x < LEDGE_W; ++x, ++cell, ++shown) {
            id = ledge_tile(*cell);
            if (*shown == (unsigned char)(id + 1)) continue;
            *shown = (unsigned char)(id + 1);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(14, 0, 18, RETRO_YELLOW, ledge_outcome > 0 ? "ALL LEVELS DONE!" : ledge_outcome < 0 ? "OUT OF LIVES" :
/* CMS_END_VARIANT */

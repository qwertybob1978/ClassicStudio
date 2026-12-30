/* CMS_VARIANT DRAW_LEVEL */
static unsigned char sega_row, sega_full = 1;

static void draw_level(void)
{
    static unsigned char x, y, rows, id;
    static unsigned char *cell, *shown;
    rows = sega_full ? LEDGE_H : 1;
    sega_full = 0;
    while (rows--) {
        y = sega_row;
        if (++sega_row == LEDGE_H) sega_row = 0;
        cell = ledge_cells + y * LEDGE_W;
        shown = ledge_shown + y * LEDGE_W;
        for (x = 0; x < LEDGE_W; ++x, ++cell, ++shown) {
            id = ledge_tile(*cell);
            if (*shown == (unsigned char)(id + 1)) continue;
            *shown = (unsigned char)(id + 1);
            retro_gfx_tile(x, (unsigned char)(LEDGE_ROW + y), id);
        }
    }
}

static void sega_unused_draw_level(void)
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_ALL */
    sega_full = 1;
    gfx_line(0, 0, 32, RETRO_YELLOW, "EMBER LEDGES");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD WALK  1 JUMP  PAUSE");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(14, 0, 18, RETRO_YELLOW, ledge_outcome > 0 ? "ALL LEVELS DONE!" : ledge_outcome < 0 ? "OUT OF LIVES" :
/* CMS_END_VARIANT */

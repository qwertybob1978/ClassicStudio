/* CMS_VARIANT CAN_DRAW_MAP */
{
    static unsigned char col, row, id, star, ceil, ground;
    static unsigned world;
    static unsigned char *shown;
    for (col = 0; col < 32; ++col) {
        world = can_scroll + col;
        ceil = (unsigned char)can_ceiling((int)world);
        ground = (unsigned char)can_ground((int)world);
        star = (unsigned char)((world * 5u) % 23u);
        shown = can_shown + col;
        for (row = 0; row < CAN_ROWS; ++row, shown += 32) {
            /* row + 1 against ceil: a column without a ceiling has ceil 0 */
            if ((unsigned char)(row + 1) < ceil || row > ground) id = CAN_ROCK;
            else if ((unsigned char)(row + 1) == ceil) id = CAN_CEIL_EDGE;
            else if (row == ground) id = CAN_FLOOR_EDGE;
            else id = star ? CAN_SKY : CAN_STAR;
            star = (unsigned char)(star < 12 ? star + 11 : star - 12);
            if (*shown == (unsigned char)(id + 1)) continue;
            *shown = (unsigned char)(id + 1);
            retro_gfx_tile(col, (unsigned char)(CAN_TOP + row), id);
        }
    }
}

static void nes_unused_draw_map(void)
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_ALL */
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD FLY  A FIRE  START  SELECT");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(16, 0, 16, RETRO_YELLOW, can_outcome > 0 ? "CANYON CLEARED!" : can_outcome < 0 ? "SHOT DOWN" :
/* CMS_END_VARIANT */

/* CMS_VARIANT DRAW_2 */
    gfx_line(1, 19, 30, RETRO_LIGHT_GREY, "PAD MOVE  B UNDO  OPT2 RESET");
    gfx_line(1, 20, 30, RETRO_LIGHT_GREY, "");
    gfx_line(1, 22, 30, RETRO_YELLOW, solved() ? (level_index + 1 == LEVELS_COUNT ? "ALL LEVELS CLEAR!" : "LEVEL CLEAR! OPT1: NEXT") : notice);
/* CMS_END_VARIANT */

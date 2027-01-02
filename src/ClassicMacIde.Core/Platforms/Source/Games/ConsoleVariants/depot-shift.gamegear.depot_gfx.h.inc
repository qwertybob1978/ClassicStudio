/* CMS_VARIANT DEPOT_BOARD_COL */
#define DEPOT_BOARD_COL 1
#define DEPOT_BOARD_ROW 2
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW */
    sprintf(text, "L%u/%u M%lu P%lu", (unsigned)level_index + 1, (unsigned)LEVELS_COUNT, moves, pushes);
    gfx_line(0, 0, 20, RETRO_LIGHT_GREEN, text);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_2 */
    gfx_line(0, 17, 20, RETRO_YELLOW, solved() ? (level_index + 1 == LEVELS_COUNT ? "ALL LEVELS CLEAR!" : "CLEAR! PRESS START") :
             *notice ? notice : "2 UNDO  1+ST RESET");
/* CMS_END_VARIANT */

/* CMS_VARIANT BOARD_ROW */
#define BOARD_ROW 1
#define NOTICE_ROW 17
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_BOARD */
        art_cell2x((unsigned char)(2 + 2 * (cell % FLIP_N)), (unsigned char)(BOARD_ROW + 2 * (cell / FLIP_N)), (unsigned char)(4 * kind));
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "TRAP YOUR RIVAL'S");
    ui_line(0, 3, UI_WHITE, "DISCS BETWEEN TWO");
    ui_line(0, 4, UI_WHITE, "OF YOURS. MOST");
    ui_line(0, 5, UI_WHITE, "DISCS WINS. YOU X.");
    ui_line(0, 7, UI_GREEN, "START: PLAY");
    ui_line(0, 9, UI_GREY, "2  HINTS ON/OFF");
    sprintf(text, "OPENING %s", flip_names[start_index]);
    ui_line(0, 11, UI_CYAN, text);
    ui_line(0, 13, UI_GREY, hints ? "HINTS ARE ON" : "HINTS ARE OFF");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW */
    sprintf(text, "X %u  O %u", (unsigned)flip_discs(board, FLIP_DARK), (unsigned)flip_discs(board, FLIP_LIGHT));
    ui_line(0, 0, UI_WHITE, text);
    draw_board();
    if (finished) result_text(text);
    else strcpy(text, *notice ? notice : status_text());
    ui_line(0, NOTICE_ROW, UI_YELLOW, text);
/* CMS_END_VARIANT */

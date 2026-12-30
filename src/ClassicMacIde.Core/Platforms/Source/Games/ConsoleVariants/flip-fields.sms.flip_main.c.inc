/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "TRAP YOUR RIVAL'S DISCS BETWEEN");
    ui_line(0, 3, UI_WHITE, "TWO OF YOURS AND FLIP THEM.");
    ui_line(0, 4, UI_WHITE, "MOST DISCS WHEN THE BOARD IS");
    ui_line(0, 5, UI_WHITE, "FULL WINS. YOU PLAY DARK (X).");
    ui_line(0, 7, UI_GREEN, "PRESS PAUSE TO PLAY THE");
    ui_line(0, 8, UI_GREEN, "COMPUTER.");
    ui_line(0, 9, UI_GREEN, "");
    ui_line(0, 10, UI_GREEN, "");
    sprintf(text, "OPENING: %s", flip_names[start_index]);
    ui_line(0, 12, UI_CYAN, text);
    ui_line(0, 14, UI_GREY, "2 HINTS ON/OFF  1+PAUSE MENU");
    ui_line(0, 15, UI_GREY, hints ? "HINTS ARE ON" : "HINTS ARE OFF");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW */
    sprintf(text, "DARK X %u   LIGHT O %u", (unsigned)flip_discs(board, FLIP_DARK), (unsigned)flip_discs(board, FLIP_LIGHT));
    ui_line(0, 0, UI_YELLOW, "FLIP FIELDS");
    ui_line(0, 1, UI_WHITE, text);
    ui_line(0, 2, UI_GREEN, status_text());
    draw_board();
    ui_line(0, NOTICE_ROW, UI_YELLOW, notice);
    ui_line(0, HELP_ROW, UI_GREY, "PAD MOVE  1 PLAY  2 HINTS");
    ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "1+PAUSE MENU");
    if (finished) {
        result_text(text);
        ui_line(0, RESULT_ROW, UI_YELLOW, text);
    } else {
        ui_line(0, RESULT_ROW, UI_YELLOW, "");
    }
/* CMS_END_VARIANT */

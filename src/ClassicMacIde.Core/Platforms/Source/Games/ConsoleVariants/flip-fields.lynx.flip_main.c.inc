/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "TRAP YOUR RIVAL'S DISCS BETWEEN");
    ui_line(0, 3, UI_WHITE, "TWO OF YOURS AND FLIP THEM.");
    ui_line(0, 4, UI_WHITE, "MOST DISCS WHEN THE BOARD IS");
    ui_line(0, 5, UI_WHITE, "FULL WINS. YOU PLAY DARK (X).");
    ui_line(0, 7, UI_GREEN, "OPT 1 PLAYS THE COMPUTER");
    ui_line(0, 8, UI_GREEN, "PAUSE FOR TWO PLAYERS");
    ui_line(0, 9, UI_GREEN, "");
    ui_line(0, 10, UI_GREEN, "");
    sprintf(text, "OPENING: %s", flip_names[start_index]);
    ui_line(0, 12, UI_CYAN, text);
    ui_line(0, 14, UI_GREY, "B HINTS ON/OFF  OPT 2 MENU");
    ui_line(0, 15, UI_GREY, hints ? "HINTS ARE ON" : "HINTS ARE OFF");
/* CMS_END_VARIANT */

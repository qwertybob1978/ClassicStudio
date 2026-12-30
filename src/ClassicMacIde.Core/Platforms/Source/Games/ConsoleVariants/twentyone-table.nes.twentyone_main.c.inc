/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "BEAT THE DEALER TO 21 WITHOUT");
    ui_line(0, 3, UI_WHITE, "GOING OVER. ACES COUNT 1 OR 11,");
    ui_line(0, 4, UI_WHITE, "FACES 10. DEALER STANDS ON 17.");
    sprintf(text, "START WITH %ld CHIPS, REACH %ld.", (long)TWENTYONE_RULE_START_CHIPS, (long)TWENTYONE_RULE_TARGET_CHIPS);
    ui_line(0, 6, UI_WHITE, text);
    ui_line(0, 7, UI_WHITE, "A NATURAL 21 PAYS 3 TO 2.");
    ui_line(0, 10, UI_GREEN, "A SIT DOWN AND DEAL");
    ui_line(0, 12, UI_GREY, "THE WAIT BEFORE YOUR FIRST KEY");
    ui_line(0, 13, UI_GREY, "SEEDS THE SHUFFLE.");
    ui_line(0, 15, UI_GREY, "");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_3 */
        ui_line(0, HELP_ROW, UI_GREY, "LEFT/RIGHT BET   A DEAL");
        ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "");
    } else if (phase == BJ_PLAY) {
        ui_line(0, HELP_ROW, UI_GREY, bj_can_double() ? "B HIT  DOWN STAND  RIGHT DOUBLE" : "B HIT  DOWN STAND");
        ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "");
    } else {
        ui_line(0, HELP_ROW, UI_GREY, phase == BJ_SESSION_OVER ? "R NEW GAME  Q QUIT" : "SPACE NEXT HAND  Q QUIT");
/* CMS_END_VARIANT */

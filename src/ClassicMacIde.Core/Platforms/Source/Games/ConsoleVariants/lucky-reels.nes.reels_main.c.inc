/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "THREE REELS, ONE PAY LINE.");
    sprintf(text, "START WITH %u CREDITS.", (unsigned)tuning[0].start_credits);
    ui_line(0, 3, UI_WHITE, text);
    sprintf(text, "REACH %u CREDITS TO WIN.", (unsigned)tuning[0].target);
    ui_line(0, 4, UI_WHITE, text);
    ui_line(0, 5, UI_WHITE, "RUN OUT AND THE MACHINE WINS.");
    ui_line(0, 8, UI_GREEN, "A START PLAYING");
    ui_line(0, 9, UI_GREEN, "START PAY TABLE");
    ui_line(0, 11, UI_GREY, "THE WAIT BEFORE YOUR FIRST KEY");
    ui_line(0, 12, UI_GREY, "SEEDS THE REELS.");
    ui_line(0, 14, UI_GREY, "");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_2 */
    ui_line(0, HELP_ROW, UI_GREY, "UP/B BET  A SPIN");
    ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "LEFT DOWN RIGHT HOLD  START PAYS");
    if (phase == REELS_OVER) ui_line(0, (unsigned char)(HELP_ROW + 2), UI_GREEN, session_end == REELS_END_WIN ? "JACKPOT TARGET! R NEW GAME" : "OUT OF CREDITS. R NEW GAME");
    else ui_line(0, (unsigned char)(HELP_ROW + 2), UI_GREEN, "");
/* CMS_END_VARIANT */

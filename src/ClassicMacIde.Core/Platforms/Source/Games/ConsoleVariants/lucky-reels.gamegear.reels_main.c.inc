/* CMS_VARIANT MSG_ROW */
#define MSG_ROW 10
#define HELP_ROW 13
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_PAYS */
    strcpy(text, " SYMBOL  3   2   1");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_PAYS_2 */
        sprintf(text, "%s%-7s%4u%4u%4u", symbols[pays[i].symbol].letter, symbols[pays[i].symbol].name,
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_PAYS_3 */
    ui_line(0, 12, UI_GREY, "PAYS TIMES THE BET,");
    ui_line(0, 13, UI_GREY, "FROM THE LEFT REEL.");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "3 REELS, 1 LINE.");
    sprintf(text, "START %u CREDITS", (unsigned)tuning[0].start_credits);
    ui_line(0, 4, UI_WHITE, text);
    sprintf(text, "REACH %u TO WIN", (unsigned)tuning[0].target);
    ui_line(0, 5, UI_WHITE, text);
    ui_line(0, 8, UI_GREEN, "1 START PLAYING");
    ui_line(0, 9, UI_GREEN, "START: PAY TABLE");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_REELS */
    gfx_line(0, 5, 2, UI_RED, ">>");
    gfx_line(18, 5, 2, UI_RED, "<<");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW */
    sprintf(text, "CREDITS %ld BET %ld", credits, bet);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_2 */
    ui_line(0, HELP_ROW, UI_GREY, "UP/2 BET  1 SPIN");
    ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "LEFT DOWN RIGHT HOLD");
    ui_line(0, (unsigned char)(HELP_ROW + 2), UI_GREY, "START PAY TABLE");
    if (phase == REELS_OVER) ui_line(0, (unsigned char)(HELP_ROW + 3), UI_GREEN, session_end == REELS_END_WIN ? "JACKPOT! 1+ST NEW" : "NO CREDITS 1+ST NEW");
    else ui_line(0, (unsigned char)(HELP_ROW + 3), UI_GREEN, "");
/* CMS_END_VARIANT */

/* CMS_VARIANT TOTAL_ROW_DEALER */
#define TOTAL_ROW_DEALER 2
#define DEALER_ROW 4
#define TOTAL_ROW_YOU 7
#define YOU_ROW 9
#define MSG_ROW 12
#define HELP_ROW 15
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_CODE */
    case BJ_PUSH: return "PUSH: BET RETURNED";
    case BJ_NATURAL: return "TWENTY-ONE! BIG WIN";
    case BJ_BUST: return "BUST: YOU LOSE";
    case BJ_DEALER_BUST: return "DEALER BUSTS: WIN";
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_HAND */
    for (i = 0; i < hand_size[who] && i < 6; ++i)
        draw_card((unsigned char)(1 + (hand_size[who] > 5 ? 3 : 4) * i), row, hand[who][i], (unsigned char)(who == 1 && i == 1 && phase == BJ_PLAY));
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_MENU */
    ui_line(0, 2, UI_WHITE, "BEAT THE DEALER TO");
    ui_line(0, 3, UI_WHITE, "21. ACES 1 OR 11,");
    ui_line(0, 4, UI_WHITE, "FACES 10. DEALER");
    ui_line(0, 5, UI_WHITE, "STANDS ON 17.");
    sprintf(text, "%ld CHIPS, GOAL %ld", (long)TWENTYONE_RULE_START_CHIPS, (long)TWENTYONE_RULE_TARGET_CHIPS);
    ui_line(0, 7, UI_WHITE, text);
    ui_line(0, 9, UI_WHITE, "NATURAL 21 PAYS 3:2");
    ui_line(0, 12, UI_GREEN, "1 SIT DOWN AND DEAL");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW */
    sprintf(text, "CHIPS %ld BET %ld", chips, bet);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_2 */
        ui_line(0, MSG_ROW + 1, UI_YELLOW, "");
    if (phase == BJ_BET) ui_line(0, MSG_ROW, UI_YELLOW, "PLACE YOUR BET");
    else if (phase == BJ_SESSION_OVER) ui_line(0, MSG_ROW, UI_YELLOW, session_end == BJ_END_WIN ? "GOAL! YOU WIN" : "NO CHIPS. GAME OVER");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_3 */
        ui_line(0, HELP_ROW, UI_GREY, "LEFT/RIGHT: BET");
        ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, "1: DEAL");
    } else if (phase == BJ_PLAY) {
        ui_line(0, HELP_ROW, UI_GREY, "2 HIT  DOWN STAND");
        ui_line(0, (unsigned char)(HELP_ROW + 1), UI_GREY, bj_can_double() ? "RIGHT DOUBLE" : "");
    } else {
        ui_line(0, HELP_ROW, UI_GREY, phase == BJ_SESSION_OVER ? "1+START NEW GAME" : "1: NEXT HAND");
/* CMS_END_VARIANT */

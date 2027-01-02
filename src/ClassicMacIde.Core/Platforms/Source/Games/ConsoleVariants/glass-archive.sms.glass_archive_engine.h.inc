/* CMS_VARIANT GAME_DRAW */
    TEXT(EXP_ROW(17, 1), EXP_ROW(3, 19), 1, card ? "Card: held" : "Card: missing");
    TEXT(17, EXP_ROW(5, 19), 2, alarm ? "ALARM" : "Quiet");
    if (alarm) number(23, EXP_ROW(5, 19), alarm);
    TEXT(1, EXP_ROW(12, 21), 1, "PAD move  1 wait");
    TEXT(1, EXP_ROW(13, 22), 3, notice);
    if (ending == GAME_WIN) TEXT(1, EXP_ROW(15, 23), 7, "Archive secured. You slip out.");
    if (ending == GAME_LOSE) TEXT(1, EXP_ROW(15, 23), 2, "Caught in the gallery.");
    if (ending == GAME_QUIT) TEXT(1, EXP_ROW(15, 23), 1, "The archive stays sealed.");
/* CMS_END_VARIANT */

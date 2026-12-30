/* CMS_VARIANT GAME_DRAW */
    TEXT(14, 2, 1, "Card");
    TEXT(14, 3, 1, card ? "held" : "none");
    TEXT(14, 5, 2, alarm ? "ALARM" : "Quiet");
    if (alarm) number(14, 6, alarm);
    TEXT(1, 11, 1, "Pad move  1 wait");
    retro_sega_wrap(1, 13, 3, notice, 2);
    if (ending == GAME_WIN) TEXT(1, 16, 7, "You slip out!");
    if (ending == GAME_LOSE) TEXT(1, 16, 2, "Caught.");
    if (ending == GAME_QUIT) TEXT(1, 16, 1, "Sealed.");
/* CMS_END_VARIANT */

/* CMS_VARIANT LOAD_SCENARIO */
    notice = "1 act 2 end turn";
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW */
    TEXT(10, 2, 1, "Turn");
    number(15, 2, turn);
    TEXT(10, 3, 7, scenarios[scenario].flag ? "Reach flag" : "Rout rival");
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW_2 */
        TEXT(10, 5, 3, classes[units[at].kind].name);
        TEXT(10, 6, 1, "HP");
        number(15, 6, units[at].hp);
        TEXT(10, 7, 1, "Move");
        number(15, 7, classes[units[at].kind].move);
        TEXT(10, 8, 1, "Reach");
        number(16, 8, classes[units[at].kind].range);
    }
    retro_sega_wrap(1, 13, 1, notice, 3);
    if (ending == GAME_WIN) TEXT(1, 17, 7, "Signals restored.");
    if (ending == GAME_LOSE) TEXT(1, 17, 2, "The plain is dark.");
    if (ending == GAME_QUIT) TEXT(1, 17, 1, "Command withdrawn.");
/* CMS_END_VARIANT */

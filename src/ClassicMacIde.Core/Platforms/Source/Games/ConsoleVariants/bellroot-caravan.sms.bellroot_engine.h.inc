/* CMS_VARIANT GAME_INIT */
    notice = "Find the bell keeper (1).";
/* CMS_END_VARIANT */
/* CMS_VARIANT INTERACT */
            notice = "Tonic packed: PAUSE uses.";
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW */
        TEXT(1, EXP_ROW(10, 19), 3, notice);
        TEXT(1, EXP_ROW(11, 20), 1, "PAD move 1 use 1+PAUSE back");
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW_3 */
        TEXT(1, 9, 1, "1 hit  2 skill  PAUSE tonic");
        TEXT(1, 10, 1, "1+P flee 2+P next  Chg");
        number(29, 10, skill);
    }
    TEXT(1, EXP_ROW(13, 22), 1, "Lv    XP      Gold    Tonic");
    number(4, EXP_ROW(13, 22), level + 1);
    number(10, EXP_ROW(13, 22), xp);
    number(20, EXP_ROW(13, 22), coins);
    number(29, EXP_ROW(13, 22), tonics);
    if (ending == GAME_WIN) TEXT(1, EXP_ROW(15, 23), 7, "The bell rings over the moor.");
    if (ending == GAME_LOSE) TEXT(1, EXP_ROW(15, 23), 2, "The caravan has fallen.");
    if (ending == GAME_QUIT) TEXT(1, EXP_ROW(15, 23), 1, "The caravan turns back.");
/* CMS_END_VARIANT */

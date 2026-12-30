/* CMS_VARIANT GAME_INIT */
    notice = "Find the keeper (1).";
/* CMS_END_VARIANT */
/* CMS_VARIANT INTERACT */
            notice = "Tonic: START uses.";
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_ENEMY */
    retro_gfx_frame(99, 16, 56, 48, 11);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_ENEMY_2 */
            if (color) retro_gfx_fill((short)(104 + px * 5), (short)(20 + py * 5), 5, 5, (unsigned char)color);
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW */
        retro_sega_wrap(1, 10, 3, notice, 2);
        TEXT(1, 12, 1, "1 use  1+ST back");
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW_2 */
            row = 8 + i;
/* CMS_END_VARIANT */
/* CMS_VARIANT GAME_DRAW_3 */
        TEXT(1, 11, 1, "Charges");
        number(10, 11, skill);
        TEXT(1, 12, 1, "1 hit  2 skill");
        TEXT(1, 13, 1, "START tonic");
        TEXT(1, 14, 1, "1+ST flee 2+ST next");
    }
    TEXT(1, 15, 1, "Lv  XP   Gold Tonic");
    number(1, 16, level + 1);
    number(5, 16, xp);
    number(10, 16, coins);
    number(15, 16, tonics);
    if (ending == GAME_WIN) TEXT(1, 17, 7, "The bell rings!");
    if (ending == GAME_LOSE) TEXT(1, 17, 2, "Caravan fallen.");
    if (ending == GAME_QUIT) TEXT(1, 17, 1, "Turned back.");
/* CMS_END_VARIANT */

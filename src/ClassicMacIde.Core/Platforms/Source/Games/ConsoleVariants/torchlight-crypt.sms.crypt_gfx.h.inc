/* CMS_VARIANT DRAW_ALL */
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD WALK  1 SWORD  PAUSE");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(16, 0, 16, RETRO_YELLOW, td_outcome > 0 ? "TREASURE FOUND!" : td_outcome < 0 ? "YOU FELL: 1+PAUSE" : paused ? "PAUSED" : "");
/* CMS_END_VARIANT */

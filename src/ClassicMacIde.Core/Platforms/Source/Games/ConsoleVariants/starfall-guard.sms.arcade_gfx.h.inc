/* CMS_VARIANT DRAW_ALL */
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD MOVE  1 FIRE  PAUSE");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 22, 32, RETRO_YELLOW, arc_outcome > 0 ? "EARTH IS SAFE! 1+PAUSE: AGAIN" :
             arc_outcome < 0 ? "OVERRUN. PRESS 1+PAUSE" : paused ? "PAUSED" : arc_ready ? "GET READY" : "");
/* CMS_END_VARIANT */

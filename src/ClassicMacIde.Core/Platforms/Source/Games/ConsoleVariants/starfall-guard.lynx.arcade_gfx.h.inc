/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 22, 32, RETRO_YELLOW, arc_outcome > 0 ? "EARTH IS SAFE! OPT 2: AGAIN" :
             arc_outcome < 0 ? "OVERRUN. OPT 2: AGAIN" : paused ? "PAUSED" : arc_ready ? "GET READY" : "");
/* CMS_END_VARIANT */

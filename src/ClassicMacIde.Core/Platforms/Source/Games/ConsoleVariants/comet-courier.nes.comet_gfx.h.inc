/* CMS_VARIANT DRAW_ALL */
    gfx_line(0, 0, 32, RETRO_YELLOW, "COMET COURIER");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD RUN  A JUMP  B FIRE");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    text[16] = 'G';
    cmt_digits(text + 17, cm.gems, 2);
    text[19] = '/';
    cmt_digits(text + 20, cm.gems_total, 2);
    if (cm.key) memcpy(text + 23, "KEY", 3);
    gfx_line(0, 1, 32, RETRO_WHITE, text);
    gfx_line(14, 0, 18, RETRO_YELLOW, cm.outcome > 0 ? (cm.outcome > 1 ? "PERFECT RUN!" : "COURIER DONE!") : cm.outcome < 0 ? "OUT OF LIVES" :
             paused ? "PAUSED" : cm.ready ? "GET READY" : "");
/* CMS_END_VARIANT */

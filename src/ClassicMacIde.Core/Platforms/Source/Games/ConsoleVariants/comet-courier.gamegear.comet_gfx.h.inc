/* CMS_VARIANT DRAW_ALL */

/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 1, 20, RETRO_WHITE, text);
    memset(text, ' ', 20);
    text[20] = 0;
    text[0] = 'G';
    cmt_digits(text + 1, cm.gems, 2);
    text[3] = '/';
    cmt_digits(text + 4, cm.gems_total, 2);
    if (cm.key) memcpy(text + 7, "KEY", 3);
    gfx_line(0, 0, 20, RETRO_YELLOW, cm.outcome > 0 ? (cm.outcome > 1 ? "PERFECT RUN!" : "COURIER DONE!") : cm.outcome < 0 ? "OUT OF LIVES" :
             paused ? "PAUSED" : cm.ready ? "GET READY" : text);
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME_2 */
        if (!f->hp || (unsigned short)(x + 8) > 168 || (unsigned short)y > 128) continue;
/* CMS_END_VARIANT */

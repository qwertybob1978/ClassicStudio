/* CMS_VARIANT DRAW_ALL */
    gfx_line(0, 0, 32, RETRO_YELLOW, "CELLAR CHASE");
    gfx_line(0, 23, 32, RETRO_LIGHT_GREY, "PAD STEER  START PAUSE  C NEW");
/* CMS_END_VARIANT */
/* CMS_VARIANT DRAW_FRAME */
    gfx_line(0, 21, 32, RETRO_YELLOW, maze_outcome > 0 ? "CELLAR CLEARED! PRESS C" :
             maze_outcome < 0 ? "THE GHOSTS WIN. PRESS C" : paused ? "PAUSED" : ready ? "READY!" : fright ? "GHOSTS FLEE!" : "");
/* CMS_END_VARIANT */

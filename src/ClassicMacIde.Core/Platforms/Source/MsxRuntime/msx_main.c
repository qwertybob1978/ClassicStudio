/* /*@TITLE@*/ - a text screen program for MSX1 and MSX2 (Z88DK). */
#include "retro_game.h"

int main(void)
{
    retro_open("/*@TITLE@*/");
    retro_text(2, 2, "HELLO FROM");
    retro_text(2, 3, "/*@TITLE@*/");
    retro_text(2, 5, "PRESS A KEY");
    while (!retro_poll_key()) retro_wait_frame();
    retro_text(2, 7, "GOODBYE");
    for (;;) retro_wait_frame();
    return 0;
}

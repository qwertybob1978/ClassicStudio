/* /*@TITLE@*/ - a text program for the NES. The background layer is used as a 32 x 24 text screen. */
#include "retro_gfx.h"

int main(void)
{
    retro_gfx_open("/*@TITLE@*/");
    retro_gfx_text(2, 2, RETRO_YELLOW, "HELLO FROM");
    retro_gfx_text(2, 4, RETRO_WHITE, "/*@TITLE@*/");
    retro_gfx_text(2, 7, RETRO_WHITE, "PRESS A");
    while (retro_gfx_poll_key() != ' ') retro_gfx_present();
    retro_gfx_text(2, 9, RETRO_WHITE, "THANK YOU");
    for (;;) retro_gfx_present();
}

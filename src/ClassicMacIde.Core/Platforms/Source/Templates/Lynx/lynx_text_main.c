/* /*@TITLE@*/ - a text program for the Atari Lynx. The screen shows 17 lines of 32 characters. */
#include "retro_gfx.h"

int main(void)
{
    retro_gfx_open("/*@TITLE@*/");
    retro_gfx_text(2, 2, RETRO_YELLOW, "HELLO FROM");
    retro_gfx_text(2, 3, RETRO_WHITE, "/*@TITLE@*/");
    retro_gfx_text(2, 6, RETRO_WHITE, "PRESS A");
    while (retro_gfx_poll_key() != ' ') retro_gfx_present();
    retro_gfx_text(2, 8, RETRO_LIGHT_GREEN, "THANK YOU");
    for (;;) retro_gfx_present();
}

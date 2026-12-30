/* /*@COMMENT_TITLE@*/ - a text screen program for the ZX Spectrum (Z88DK). */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    putchar(12); /* clear the screen */
    puts("HELLO FROM");
    puts("/*@SCREEN_TITLE@*/");
    puts("");
    puts("PRESS A KEY");
    fgetc_cons();
    puts("GOODBYE");
    return 0;
}

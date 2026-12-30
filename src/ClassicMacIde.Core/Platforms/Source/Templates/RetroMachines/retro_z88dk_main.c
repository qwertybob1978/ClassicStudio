/* /*@TITLE@*/ - a text screen program for the /*@MACHINE_NAME@*/ (Z88DK). */
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    putchar(12); /* clear the screen */
    puts("HELLO FROM");
    puts("/*@TITLE@*/");
    puts("");
    puts("PRESS A KEY");
    fgetc_cons();
    return 0;
}

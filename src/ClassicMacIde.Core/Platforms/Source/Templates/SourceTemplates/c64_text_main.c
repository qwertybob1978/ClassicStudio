/* /*@PROJECT_NAME@*/ - a text program for the Commodore 64 (cc65). */
#include <conio.h>
#include <stdio.h>

int main(void)
{
    clrscr();
    cputsxy(4, 4, "HELLO FROM /*@UPPER_PROJECT_NAME@*/");
    cputsxy(4, 6, "PRESS ANY KEY");
    cgetc();
    return 0;
}

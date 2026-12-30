/* /*@PROJECT_NAME@*/ - an 80-column text program for the Apple II (cc65). */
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

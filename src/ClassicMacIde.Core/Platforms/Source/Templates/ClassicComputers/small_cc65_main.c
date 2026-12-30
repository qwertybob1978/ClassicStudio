/* /*@COMMENT_TITLE@*/ - a text screen program for the /*@MACHINE_NAME@*/ (cc65). */
#include <conio.h>

int main(void)
{
    clrscr();
    cputsxy(1, 2, "HELLO FROM");
    cputsxy(1, 3, "/*@SCREEN_TITLE@*/");
    cputsxy(1, 5, "PRESS A KEY");
    cgetc();
    return 0;
}

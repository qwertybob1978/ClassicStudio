/* /*@TITLE@*/ - a TOS console program for the Atari ST and STE (m68k-atari-mintelf GCC). */
#include <stdio.h>
#include <osbind.h>

int main(void)
{
    printf("\033EHello from /*@TITLE@*/\r\n\r\n");
    printf("Resolution %d\r\n", (int)Getrez());
    printf("Press a key to leave.\r\n");
    (void)Cnecin();
    return 0;
}

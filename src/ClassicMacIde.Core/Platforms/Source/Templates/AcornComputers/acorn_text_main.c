/* A full-screen RISC OS text program. printf and puts write to the screen; riscos.h has the system calls. */
#include <stdio.h>
#include "riscos.h"

int main(void)
{
    puts("/*@TITLE@*/");
    puts("");
    puts("Press any key to return to RISC OS.");
    while (riscos_inkey() < 0) {
        riscos_wait_vsync();
    }
    return 0;
}

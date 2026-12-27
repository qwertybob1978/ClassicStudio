/* riscos_serial.c - see riscos_serial.h. */
#include "riscos.h"
#include "riscos_serial.h"

/* XOS_SerialOp. Returns r1; *flag is the carry (no byte, or buffer full) or 2 for an error. */
static int serial_op(int reason, int r1, int r2, int *flag)
{
    register int a asm("r0") = reason;
    register int b asm("r1") = r1;
    register int c asm("r2") = r2;
    int result;
    asm volatile("swi 0x20057\n\tmovvc %0, #0\n\tmovcs %0, #1\n\tmovvs %0, #2"
                 : "=r"(result), "+r"(a), "+r"(b), "+r"(c) : : "lr", "cc", "memory");
    if (flag) *flag = result;
    return b;
}

int riscos_serial_open(long baud)
{
    static const long speeds[] = { 1200, 2400, 4800, 9600, 19200 };
    static const int codes[] = { 4, 5, 6, 7, 8 };      /* the system's numbers for those speeds */
    int i, flag;
    for (i = 0; i < 5 && speeds[i] != baud; ++i) {}
    if (i == 5) return 0;
    serial_op(1, 0, 0, &flag);                         /* data format: 8 bits, 1 stop bit, no parity */
    if (flag == 2) return 0;
    serial_op(5, codes[i], 0, &flag);                  /* receive speed */
    if (flag == 2) return 0;
    serial_op(6, codes[i], 0, &flag);                  /* transmit speed */
    if (flag == 2) return 0;
    riscos_byte(2, 2, 0);                              /* *FX2,2: the keyboard stays the input, serial is buffered */
    riscos_byte(21, 1, 0);                             /* empty the receive buffer */
    return 1;
}

void riscos_serial_close(void)
{
    riscos_byte(2, 0, 0);
}

int riscos_serial_read(void)
{
    int flag, value = serial_op(4, 0, 0, &flag);
    return flag ? -1 : value & 0xff;
}

int riscos_serial_write(const unsigned char *data, int length)
{
    int i, flag;
    unsigned long start = riscos_time();
    for (i = 0; i < length; ++i) {
        for (;;) {
            serial_op(3, data[i], 0, &flag);
            if (!flag) break;
            /* a port that takes nothing for two seconds must not hang the desktop */
            if (flag == 2 || riscos_time() - start > 200) return 0;
        }
    }
    return 1;
}

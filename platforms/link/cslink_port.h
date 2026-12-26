/* The serial driver of cslink: 8 data bits, no parity, 1 stop bit, receive buffered by interrupt, send by polling.
 * One source (cslink_port.c) covers MS-DOS (8250/16550), the cc65 machines (the cc65 serial drivers), the Amiga
 * (Paula), the Atari ST (TOS device 1) and the classic Macintosh (Serial Manager). */
#ifndef CSLINK_PORT_H
#define CSLINK_PORT_H

/* `port` is 1 or 2 (MS-DOS: COM1 or COM2; Macintosh: modem or printer port); other machines ignore it.
 * Returns 0 on success, non-zero when there is no usable serial hardware or driver. */
int cslink_port_open(unsigned char port, unsigned long baud);
void cslink_port_put(const unsigned char *data, unsigned char length);
/* The next received byte, or -1 when there is none. */
int cslink_port_get(void);
void cslink_port_close(void);

/* The speed every machine can keep up with. */
#define CSLINK_BAUD 9600UL

#endif

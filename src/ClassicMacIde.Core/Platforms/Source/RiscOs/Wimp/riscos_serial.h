/*
 * riscos_serial.h - the serial port of an Archimedes or Risc PC through OS_SerialOp (RISC OS 3.1 and 5): 8N1, the
 * operating system's own buffers and RTS/CTS handshake. Not tested with a connected port.
 */
#ifndef CMS_RISCOS_SERIAL_H
#define CMS_RISCOS_SERIAL_H

/* baud: 1200, 2400, 4800, 9600 or 19200. Returns 0 when the speed is not one of these or the system refuses. */
int riscos_serial_open(long baud);
void riscos_serial_close(void);
int riscos_serial_read(void);                          /* the next received byte, or -1 */
int riscos_serial_write(const unsigned char *data, int length);    /* 0 when the port did not take everything */

#endif

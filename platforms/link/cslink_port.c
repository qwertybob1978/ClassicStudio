/* cslink serial drivers. See cslink_port.h; wiring in docs/serial-link.md. */
#include "cslink_port.h"

#if defined(__DOS__)
/* ---- MS-DOS: 8250/16550, receive interrupt, COM1 ($3F8, IRQ4) or COM2 ($2F8, IRQ3). ---- */
#include <conio.h>
#include <dos.h>
#include <i86.h>

#define RING 256
static unsigned int uart;
static unsigned char irq, old_mask, old_ier, old_lcr, old_mcr, opened;
static void (__interrupt __far *old_vector)(void);
static volatile unsigned char ring[RING];
static volatile unsigned char ring_head;
static unsigned char ring_tail;

static void __interrupt __far serial_interrupt(void)
{
    while (inp(uart + 5) & 0x01) {
        unsigned char value = (unsigned char)inp(uart);
        unsigned char next = (unsigned char)(ring_head + 1);
        if (next != ring_tail) {
            ring[ring_head] = value;
            ring_head = next;
        }
    }
    outp(0x20, 0x20);
}

int cslink_port_open(unsigned char port, unsigned long baud)
{
    unsigned int divisor = (unsigned int)(115200UL / baud);
    uart = port == 2 ? 0x2F8 : 0x3F8;
    irq = port == 2 ? 3 : 4;
    /* A missing UART reads as all ones. */
    if (inp(uart + 5) == 0xFF) return 1;
    _disable();
    old_vector = _dos_getvect(8 + irq);
    old_mask = (unsigned char)inp(0x21);
    old_ier = (unsigned char)inp(uart + 1);
    old_lcr = (unsigned char)inp(uart + 3);
    old_mcr = (unsigned char)inp(uart + 4);
    outp(uart + 1, 0);
    outp(uart + 3, 0x80);
    outp(uart, divisor & 0xFF);
    outp(uart + 1, divisor >> 8);
    outp(uart + 3, 0x03);             /* 8N1 */
    outp(uart + 2, 0x07);             /* FIFO on a 16550 */
    outp(uart + 4, 0x0B);             /* DTR, RTS, OUT2 (gates the IRQ) */
    ring_head = ring_tail = 0;
    _dos_setvect(8 + irq, serial_interrupt);
    (void)inp(uart);
    outp(0x21, old_mask & ~(1 << irq));
    outp(uart + 1, 0x01);             /* receive interrupt */
    _enable();
    opened = 1;
    return 0;
}

void cslink_port_put(const unsigned char *data, unsigned char length)
{
    unsigned int spin;
    while (length--) {
        for (spin = 0; spin < 60000u && !(inp(uart + 5) & 0x20); ++spin) {
        }
        outp(uart, *data++);
    }
}

int cslink_port_get(void)
{
    int value;
    if (ring_tail == ring_head) return -1;
    value = ring[ring_tail];
    ring_tail = (unsigned char)(ring_tail + 1);
    return value;
}

void cslink_port_close(void)
{
    if (!opened) return;
    _disable();
    outp(uart + 1, 0);
    outp(0x21, (inp(0x21) & ~(1 << irq)) | (old_mask & (1 << irq)));
    _dos_setvect(8 + irq, old_vector);
    outp(uart + 3, old_lcr);
    outp(uart + 4, old_mcr);
    outp(uart + 1, old_ier);
    _enable();
    opened = 0;
}

#elif defined(__CC65__) && (defined(__C64__) || defined(__C128__) || defined(__PLUS4__) || defined(__APPLE2__) || \
                            defined(__APPLE2ENH__) || defined(__ATARI__) || defined(__ATMOS__))
/* ---- cc65: the toolchain's own serial drivers, linked into the program.
 * C64 and C128: SwiftLink or Turbo232 compatible ACIA cartridge at $DE00. Plus/4: built in ACIA. Apple II: Super
 * Serial Card in slot 2 (IIc: the modem port). Atari 8-bit: the R: device of an 850 interface (load its handler
 * first). Oric: ACIA cartridge at $031C. ---- */
#include <serial.h>
#if defined(__C64__)
#include <c64.h>
#define DRIVER c64_swlink_ser
#elif defined(__C128__)
#include <c128.h>
#define DRIVER c128_swlink_ser
#elif defined(__PLUS4__)
#include <plus4.h>
#define DRIVER plus4_stdser_ser
#elif defined(__APPLE2ENH__)
#include <apple2enh.h>
#define DRIVER a2e_ssc_ser
#elif defined(__APPLE2__)
#include <apple2.h>
#define DRIVER a2_ssc_ser
#elif defined(__ATMOS__)
#include <atmos.h>
#define DRIVER atmos_acia_ser
#else
#include <atari.h>
#define DRIVER atrrdev_ser
#endif

static unsigned char opened;

int cslink_port_open(unsigned char port, unsigned long baud)
{
    static struct ser_params params;
    (void)port;
    params.baudrate = baud == 2400UL ? SER_BAUD_2400 : SER_BAUD_9600;
    params.databits = SER_BITS_8;
    params.stopbits = SER_STOP_1;
    params.parity = SER_PAR_NONE;
#if defined(__ATARI__)
    params.handshake = SER_HS_NONE;
#else
    /* The 6551 drivers accept only the hardware handshake: cross or loop RTS and CTS (see the wiring). */
    params.handshake = SER_HS_HW;
#endif
    if (ser_install(DRIVER) != SER_ERR_OK) return 1;
    if (ser_open(&params) != SER_ERR_OK) {
        ser_uninstall();
        return 1;
    }
    opened = 1;
    return 0;
}

void cslink_port_put(const unsigned char *data, unsigned char length)
{
    unsigned int spin;
    while (length--) {
        for (spin = 0; spin < 2000u && ser_put((char)*data) == SER_ERR_OVERFLOW; ++spin) {
        }
        ++data;
    }
}

int cslink_port_get(void)
{
    char value;
    if (ser_get(&value) != SER_ERR_OK) return -1;
    return (unsigned char)value;
}

void cslink_port_close(void)
{
    if (!opened) return;
    ser_close();
    ser_uninstall();
    opened = 0;
}

#elif defined(__AMIGA__) || defined(__amigaos__) || defined(AMIGA)
/* ---- Amiga: Paula's UART with its receive interrupt. No serial.device, so a boot floppy needs no DEVS: drawer.
 * The interrupt vector is taken from the system for as long as the port is open. ---- */
#include <exec/types.h>
#include <exec/interrupts.h>
#include <exec/memory.h>
#include <hardware/intbits.h>
#include <proto/exec.h>
#include <stdlib.h>

#define RING 256
#define CUSTOM_WORD(offset) (*(volatile unsigned short *)(0xDFF000UL + (offset)))
#define SERDATR CUSTOM_WORD(0x018)
#define INTENAR CUSTOM_WORD(0x01C)
#define SERDAT CUSTOM_WORD(0x030)
#define SERPER CUSTOM_WORD(0x032)
#define INTENA CUSTOM_WORD(0x09A)
#define INTREQ CUSTOM_WORD(0x09C)
#define RBF_BIT 0x0800u
#define CIAB_PRA (*(volatile unsigned char *)0xBFD000UL)

static volatile unsigned char ring[RING];
static volatile unsigned char ring_head;
static unsigned char ring_tail, opened, was_enabled;
static struct Interrupt handler;
static struct Interrupt *previous;

/* Exec calls an interrupt handler with A1 = is_Data; this one needs no argument. It returns with RTS. */
static void __saveds rbf_interrupt(void)
{
    unsigned short data = SERDATR;
    unsigned char next = (unsigned char)(ring_head + 1);
    INTREQ = RBF_BIT;
    if (next != ring_tail) {
        ring[ring_head] = (unsigned char)data;
        ring_head = next;
    }
}

int cslink_port_open(unsigned char port, unsigned long baud)
{
    (void)port;
    handler.is_Node.ln_Type = NT_INTERRUPT;
    handler.is_Node.ln_Pri = 0;
    handler.is_Node.ln_Name = (char *)"cslink";
    handler.is_Data = 0;
    handler.is_Code = (void (*)(void))rbf_interrupt;
    ring_head = ring_tail = 0;
    was_enabled = (unsigned char)((INTENAR & RBF_BIT) != 0);
    INTENA = RBF_BIT;
    /* Paula counts the colour clock: 3,546,895 Hz on PAL (NTSC is 0.9 % off, within tolerance). 8 data bits. */
    SERPER = (unsigned short)(3546895UL / baud - 1);
    CIAB_PRA &= (unsigned char)~0xC0; /* DTR and RTS on (the lines are active low) */
    previous = SetIntVector(INTB_RBF, &handler);
    INTREQ = RBF_BIT;
    INTENA = 0x8000u | RBF_BIT;
    opened = 1;
    return 0;
}

void cslink_port_put(const unsigned char *data, unsigned char length)
{
    unsigned long spin;
    while (length--) {
        for (spin = 0; spin < 100000UL && !(SERDATR & 0x2000u); ++spin) {
        }
        SERDAT = (unsigned short)(0x100u | *data++); /* one stop bit */
    }
}

int cslink_port_get(void)
{
    int value;
    if (ring_tail == ring_head) return -1;
    value = ring[ring_tail];
    ring_tail = (unsigned char)(ring_tail + 1);
    return value;
}

void cslink_port_close(void)
{
    if (!opened) return;
    INTENA = RBF_BIT;
    SetIntVector(INTB_RBF, previous);
    if (was_enabled) INTENA = 0x8000u | RBF_BIT;
    opened = 0;
}

#elif defined(__atarist__)
/* ---- Atari ST: TOS device 1 (AUX, the MFP's serial port). TOS buffers received bytes by interrupt. ---- */
#include <mint/osbind.h>

int cslink_port_open(unsigned char port, unsigned long baud)
{
    (void)port;
    /* Timer D values: 9600 = 1, 19200 = 0, 4800 = 2, 2400 = 4. No handshake, 8N1 (USART control $88). */
    Rsconf(baud == 2400UL ? 4 : baud == 4800UL ? 2 : baud == 19200UL ? 0 : 1, 0, 0x88, -1, -1, -1);
    return 0;
}

void cslink_port_put(const unsigned char *data, unsigned char length)
{
    while (length--) Bconout(1, *data++);
}

int cslink_port_get(void)
{
    if (!Bconstat(1)) return -1;
    return (int)(Bconin(1) & 0xFF);
}

void cslink_port_close(void)
{
}

#elif defined(macintosh)
/* ---- Classic Macintosh: the Serial Manager (.AOut/.AIn modem port, .BOut/.BIn printer port). ---- */
#include <Devices.h>
#include <Files.h>
#include <Serial.h>
#include <string.h>

static short ref_in, ref_out;
static char buffer[1024];
static unsigned char opened;

int cslink_port_open(unsigned char port, unsigned long baud)
{
    short rate = (short)(baud == 2400UL ? baud2400 : baud == 19200UL ? baud19200 : baud9600);
    SerShk handshake;
    if (OpenDriver(port == 2 ? "\p.BOut" : "\p.AOut", &ref_out) != noErr) return 1;
    if (OpenDriver(port == 2 ? "\p.BIn" : "\p.AIn", &ref_in) != noErr) return 1;
    SerSetBuf(ref_in, buffer, (short)sizeof(buffer));
    SerReset(ref_in, (short)(rate + data8 + noParity + stop10));
    SerReset(ref_out, (short)(rate + data8 + noParity + stop10));
    /* No handshake: the writes are synchronous, and with CTS flow control (which the driver may still have from
     * another program) a peer that is not ready would stop the game in FSWrite for ever. */
    memset(&handshake, 0, sizeof(handshake));
    SerHShake(ref_out, &handshake);
    opened = 1;
    return 0;
}

void cslink_port_put(const unsigned char *data, unsigned char length)
{
    long count = length;
    FSWrite(ref_out, &count, data);
}

int cslink_port_get(void)
{
    long count = 0;
    unsigned char value;
    if (SerGetBuf(ref_in, &count) != noErr || count < 1) return -1;
    count = 1;
    if (FSRead(ref_in, &count, &value) != noErr) return -1;
    return value;
}

void cslink_port_close(void)
{
    if (!opened) return;
    /* Every read and write here is synchronous, so nothing is pending (and Retro68 has no KillIO). */
    SerSetBuf(ref_in, buffer, 0);
    CloseDriver(ref_in);
    CloseDriver(ref_out);
    /* A file the game wrote just before (the test build's log) reaches the disk even if the machine is switched off
     * next. */
    FlushVol(0, 0);
    opened = 0;
}

#else
/* ---- No driver for this machine: the game reports that and plays alone. ---- */
int cslink_port_open(unsigned char port, unsigned long baud)
{
    (void)port;
    (void)baud;
    return 1;
}
void cslink_port_put(const unsigned char *data, unsigned char length)
{
    (void)data;
    (void)length;
}
int cslink_port_get(void)
{
    return -1;
}
void cslink_port_close(void)
{
}
#endif

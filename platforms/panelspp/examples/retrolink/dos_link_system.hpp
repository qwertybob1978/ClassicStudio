#ifndef CMS_PP_EX_DOS_LINK_SYSTEM_HPP
#define CMS_PP_EX_DOS_LINK_SYSTEM_HPP

/*
 * LinkSystem on a PC under DOS: a 16550 with its interrupt collecting the bytes, and DOS calls
 * made with the scheduler suspended.
 */

#include <conio.h>
#include <dos.h>
#include <i86.h>
#include <stdio.h>
#include <string.h>

#include "link_system.hpp"

/* The kernel's headers narrow numbers in places, which -we would stop at. */
#pragma disable_message(389, 716)
extern "C" {
#include "FreeRTOS.h"
#include "task.h"
}
#pragma enable_message(389, 716)

namespace link
{

/* What the interrupt fills; there is one serial link at a time. */
enum { RING_SIZE = 2048 };
static unsigned int uart_base;
static volatile unsigned char ring[RING_SIZE];
static volatile unsigned int ring_head;
static volatile unsigned int ring_tail;

static void __interrupt __far serial_interrupt()
{
    while (inp(uart_base + 5) & 0x01) {
        unsigned char value = static_cast<unsigned char>(inp(uart_base));
        unsigned int next = (ring_head + 1) % RING_SIZE;

        if (next != ring_tail) {
            ring[ring_head] = value;
            ring_head = next;
        }
    }
    outp(0x20, 0x20);
}

class DosLinkSystem : public LinkSystem
{
  public:
    DosLinkSystem() : file_(-1), irq_(0), old_mask_(0), old_ier_(0), old_mcr_(0), old_lcr_(0),
                      old_vector_(0)
    {
    }

    virtual bool open_port(int number, unsigned long baud)
    {
        unsigned int divisor = static_cast<unsigned int>(115200ul / baud);

        /* The BIOS lists the ports it found at 0040:0000. */
        uart_base = *static_cast<unsigned int __far *>(MK_FP(0x40, (number - 1) * 2));
        if (uart_base == 0) {
            return false;
        }
        irq_ = static_cast<unsigned char>(number == 1 ? 4 : 3);
        ring_head = ring_tail = 0;

        _disable();
        old_vector_ = _dos_getvect(8 + irq_);
        old_mask_ = static_cast<unsigned char>(inp(0x21));
        old_ier_ = static_cast<unsigned char>(inp(uart_base + 1));
        old_lcr_ = static_cast<unsigned char>(inp(uart_base + 3));
        old_mcr_ = static_cast<unsigned char>(inp(uart_base + 4));
        outp(uart_base + 1, 0);
        outp(uart_base + 3, 0x80);
        outp(uart_base, divisor & 0xFF);
        outp(uart_base + 1, divisor >> 8);
        outp(uart_base + 3, 0x03); /* 8N1 */
        outp(uart_base + 2, 0x07); /* the FIFO of a 16550 */
        outp(uart_base + 4, 0x0B); /* DTR, RTS, OUT2 (lets the interrupt through) */
        _dos_setvect(8 + irq_, serial_interrupt);
        outp(0x21, old_mask_ & ~(1 << irq_));
        (void)inp(uart_base);
        outp(uart_base + 1, 0x01);
        _enable();
        return true;
    }

    virtual void close_port()
    {
        _disable();
        outp(uart_base + 1, 0);
        outp(0x21, (inp(0x21) & ~(1 << irq_)) | (old_mask_ & (1 << irq_)));
        _dos_setvect(8 + irq_, old_vector_);
        outp(uart_base + 3, old_lcr_);
        outp(uart_base + 4, old_mcr_);
        outp(uart_base + 1, old_ier_);
        _enable();
    }

    virtual bool receive(unsigned char &byte)
    {
        if (ring_tail == ring_head) {
            return false;
        }
        byte = ring[ring_tail];
        ring_tail = (ring_tail + 1) % RING_SIZE;
        return true;
    }

    virtual void send(const unsigned char *data, unsigned int length)
    {
        for (unsigned int i = 0; i < length; ++i) {
            unsigned long patience = 200000ul;

            while ((inp(uart_base + 5) & 0x20) == 0) {
                if (--patience == 0) {
                    return; /* a port that never becomes ready must not hang the desktop */
                }
            }
            outp(uart_base, data[i]);
        }
    }

    virtual bool file_create()
    {
        unsigned error;

        vTaskSuspendAll();
        error = _dos_creat(temporary(), _A_NORMAL, &file_);
        (void)xTaskResumeAll();
        if (error != 0) {
            file_ = -1;
        }
        return error == 0;
    }

    virtual bool file_write(const unsigned char *data, unsigned int length)
    {
        unsigned written = 0;
        unsigned error;

        vTaskSuspendAll();
        error = _dos_write(file_, data, length, &written);
        (void)xTaskResumeAll();
        return error == 0 && written == length;
    }

    virtual bool file_keep(const char *name)
    {
        bool kept;

        vTaskSuspendAll();
        kept = _dos_close(file_) == 0;
        if (kept) {
            (void)remove(name);
            kept = rename(temporary(), name) == 0;
        }
        (void)xTaskResumeAll();
        file_ = -1;
        return kept;
    }

    virtual void file_discard()
    {
        if (file_ < 0) {
            return;
        }
        vTaskSuspendAll();
        (void)_dos_close(file_);
        (void)remove(temporary());
        (void)xTaskResumeAll();
        file_ = -1;
    }

    virtual bool memory_read(unsigned long address, unsigned char *out, unsigned int length)
    {
        if (!in_reach(address, length)) {
            return false;
        }
        _fmemcpy(out, far_pointer(address), length);
        return true;
    }

    virtual bool memory_write(unsigned long address, const unsigned char *data, unsigned int length)
    {
        if (!in_reach(address, length)) {
            return false;
        }
        _fmemcpy(far_pointer(address), data, length);
        return true;
    }

  private:
    static const char *temporary()
    {
        return "RETROLNK.$$$";
    }
    static bool in_reach(unsigned long address, unsigned int length)
    {
        return address < 0x100000ul && length <= 0x100000ul - address;
    }
    static void __far *far_pointer(unsigned long address)
    {
        return MK_FP(static_cast<unsigned int>(address >> 4),
                     static_cast<unsigned int>(address & 0x0F));
    }

    int file_;
    unsigned char irq_;
    unsigned char old_mask_;
    unsigned char old_ier_;
    unsigned char old_mcr_;
    unsigned char old_lcr_;
    void(__interrupt __far *old_vector_)();
};

} // namespace link

#endif

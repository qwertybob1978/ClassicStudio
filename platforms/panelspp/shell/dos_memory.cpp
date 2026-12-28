// What belongs to the PC: the far heap, the free memory figure and the kernel's clock and stack check. The Amiga has
// these in panels_amiga.c.
#include "shell.hpp"

#ifndef __amigaos__
#include <conio.h>
#endif

extern "C" {

void *dwm_lv_alloc(size_t size) { return pvPortMalloc(size); }
void dwm_lv_free(void *block) { vPortFree(block); }

void *dwm_lv_realloc(void *block, size_t size)
{
    void *moved;
    vTaskSuspendAll();
    moved = realloc(block, size);
    (void)xTaskResumeAll();
    return moved;
}

#ifndef __amigaos__
// Free conventional memory in bytes: what the far heap can still hand out, found by allocating and releasing blocks
// (the heap holds all memory DOS has, so there is no list to ask).
#if defined(__386__)
unsigned long dwm_free_memory(void) { return flat_free_memory(); }
#else
unsigned long dwm_free_memory(void)
{
    static void __far *blocks[48];
    unsigned long bytes = 0;
    unsigned size = 32768U;
    int count = 0;
    vTaskSuspendAll();
    while (count < 48 && size >= 1024U) {
        blocks[count] = malloc(size);
        if (blocks[count] == 0) {
            size >>= 1;
            continue;
        }
        bytes += size;
        ++count;
    }
    while (count > 0) free(blocks[--count]);
    (void)xTaskResumeAll();
    return bytes;
}
#endif

// A 32-bit clock of PIT counts / 16 (about 13 us): the tick count plus the current position of timer channel 0.
unsigned long dwm_run_time_counter(void)
{
    static unsigned short last_tick;
    static unsigned long ticks, last_value;
    const unsigned divisor = static_cast<unsigned>(1193180UL / configTICK_RATE_HZ);
    unsigned short now, count;
    unsigned long value;

    _asm pushf
    _asm cli
    now = static_cast<unsigned short>(xTaskGetTickCountFromISR());
    outp(0x43, 0x00);
    count = static_cast<unsigned char>(inp(0x40));
    count |= static_cast<unsigned short>(inp(0x40) << 8);
    _asm popf
    ticks += static_cast<unsigned short>(now - last_tick);
    last_tick = now;
    value = ticks * (divisor >> 4) + (static_cast<unsigned short>(divisor - count) >> 4);
    if (static_cast<long>(value - last_value) < 0) value = last_value; // a tick is pending and not counted yet
    last_value = value;
    return value;
}

void vApplicationStackOverflowHook(TaskHandle_t, char *name)
{
    _disable();
    if (dwm_music_halt != 0) dwm_music_halt();
    dwm_video_shutdown();
    cprintf("DWM: stack overflow in task %s. Please restart the computer.\r\n", name);
    for (;;) {
    }
}
#endif

} // extern "C"

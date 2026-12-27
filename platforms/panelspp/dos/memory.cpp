/*
 * new and delete on the desktop: the far heap that LVGL uses, which is safe to call from any task.
 * new returns null when memory is short (there are no exceptions); callers check.
 */
#include <stddef.h>

extern "C" {
#include "dwm_mem.h"
}

void *operator new(size_t size)
{
    return dwm_lv_alloc(size);
}

void *operator new[](size_t size)
{
    return dwm_lv_alloc(size);
}

void operator delete(void *block)
{
    if (block != 0) {
        dwm_lv_free(block);
    }
}

void operator delete[](void *block)
{
    if (block != 0) {
        dwm_lv_free(block);
    }
}

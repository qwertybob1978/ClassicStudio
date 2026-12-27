/* Linked into both the C and the C++ program of a golden run (build.py golden), with the linker's
 * --wrap: writes one line per frame (screen checksum) and per tone to the file named by CMS_TRACE. */
#include <stdio.h>
#include <stdlib.h>
#include "retro_gfx.h"
#include "retro_gfx_host.h"

void __real_retro_gfx_tone(unsigned char voice, unsigned char note, unsigned char noise);
void __real_retro_gfx_present(void);

static FILE *trace(void)
{
    static FILE *file;
    if (!file) {
        const char *path = getenv("CMS_TRACE");
        file = fopen(path ? path : "trace.txt", "wb");
    }
    return file;
}

void __wrap_retro_gfx_tone(unsigned char voice, unsigned char note, unsigned char noise)
{
    fprintf(trace(), "tone %u %u %u\n", voice, note, noise);
    __real_retro_gfx_tone(voice, note, noise);
}

void __wrap_retro_gfx_present(void)
{
    __real_retro_gfx_present();
    fprintf(trace(), "frame %08lx\n", retro_gfx_host_checksum());
}

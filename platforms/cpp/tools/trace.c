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

#ifdef CMS_MARS_POINTER
/* The pointer of Mars Conquest's colour screens on the Amiga, the Macintosh and the Atari ST. */
unsigned char retro_mars_pointer(short *x, short *y) { (void)x; (void)y; return 0; }
#endif

#ifdef CMS_MONO_BYTES
/* The flight games' native 1-bit editions draw into a packed screen of their own. */
static unsigned char mono[CMS_MONO_BYTES];
unsigned char *mars_mono_screen(void) { return mono; }
unsigned char mars_mono_pointer(short *x, short *y) { (void)x; (void)y; return 0; }
void mars_mono_dirty(short top, short bottom) { (void)top; (void)bottom; }
#endif

void __wrap_retro_gfx_present(void)
{
    __real_retro_gfx_present();
    fprintf(trace(), "frame %08lx\n", retro_gfx_host_checksum());
#ifdef CMS_MONO_BYTES
    {
        unsigned long sum = 2166136261ul, i;
        for (i = 0; i < CMS_MONO_BYTES; ++i) sum = ((sum ^ mono[i]) * 16777619ul) & 0xfffffffful;
        fprintf(trace(), "mono %08lx\n", sum);
    }
#endif
}

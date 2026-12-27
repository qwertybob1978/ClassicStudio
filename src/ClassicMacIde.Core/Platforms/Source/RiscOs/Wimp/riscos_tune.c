/* riscos_tune.c - see riscos_tune.h. */
#include <string.h>
#include "riscos.h"
#include "riscos_tune.h"

/* XSound_Configure: channels, samples per channel, sample period, two handlers; 0 keeps. Returns the old channels. */
static int configure(int channels)
{
    register int r0 asm("r0") = channels;
    register int r1 asm("r1") = 0;
    register int r2 asm("r2") = 0;
    register int r3 asm("r3") = 0;
    register int r4 asm("r4") = 0;
    asm volatile("swi 0x60140" : "+r"(r0), "+r"(r1), "+r"(r2), "+r"(r3), "+r"(r4) : : "lr", "cc", "memory");
    return r0;
}

/* XSound_Control */
static void control(int channel, int amplitude, int pitch, int duration)
{
    register int r0 asm("r0") = channel;
    register int r1 asm("r1") = amplitude;
    register int r2 asm("r2") = pitch;
    register int r3 asm("r3") = duration;
    asm volatile("swi 0x60189" : "+r"(r0), "+r"(r1), "+r"(r2), "+r"(r3) : : "lr", "cc", "memory");
}

static int old_channels;

void riscos_tune_open(void)
{
    static char command[] = "ChannelVoice 1 1";
    int i;
    old_channels = configure(RISCOS_TUNE_CHANNELS);
    for (i = 0; i < RISCOS_TUNE_CHANNELS; ++i) {
        command[13] = (char)('1' + i);
        riscos_cli(command);
    }
}

void riscos_tune_close(void)
{
    int i;
    for (i = 0; i < RISCOS_TUNE_CHANNELS; ++i) riscos_tune_off(i);
    if (old_channels > 0) configure(old_channels);
    old_channels = 0;
}

void riscos_tune_note(int channel, int volume, int pitch, int duration)
{
    /* Sound pitch: &4000 is middle C (MIDI note 60), &1000 an octave; values below &100 mean something else. */
    long units = 0x4000 + (long)(pitch - 60 * 16) * 0x1000 / (12 * 16);
    if (units < 0x100) units = 0x100;
    if (units > 0x7fff) units = 0x7fff;
    if (volume > 64) volume = 64;
    if (volume < 1) { riscos_tune_off(channel); return; }
    control(channel + 1, 0x13f + volume, (int)units, duration);     /* &100..&17F: logarithmic loudness */
}

void riscos_tune_off(int channel)
{
    control(channel + 1, 0x100, 0x4000, 0);
}

int riscos_dir_next(const char *directory, int *offset, char *name, int size)
{
    static char buffer[64];
    int tries;
    for (tries = 0; tries < 256 && *offset != -1; ++tries) {
        register int r0 asm("r0") = 9;                  /* OS_GBPB 9: names of the entries of a directory */
        register const char *r1 asm("r1") = directory;
        register char *r2 asm("r2") = buffer;
        register int r3 asm("r3") = 1;
        register int r4 asm("r4") = *offset;
        register int r5 asm("r5") = sizeof buffer;
        register const char *r6 asm("r6") = 0;
        int failed;
        asm volatile("swi 0x2000c\n\tmovvs %0, #1\n\tmovvc %0, #0"
                     : "=r"(failed), "+r"(r0), "+r"(r1), "+r"(r2), "+r"(r3), "+r"(r4), "+r"(r5), "+r"(r6)
                     : : "lr", "cc", "memory");
        if (failed) return 0;
        *offset = r4;
        if (r3 > 0) {
            strncpy(name, buffer, size - 1);
            name[size - 1] = 0;
            return 1;
        }
    }
    return 0;
}

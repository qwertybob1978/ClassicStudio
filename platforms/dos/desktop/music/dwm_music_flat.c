/*
 * The 32-bit (386) build of MS-DOS Panels plays on the synthesizer cards only (dossynth.c: OPL2/OPL3, MIDI, PC speaker).
 * The digital drivers of dospcm.c program DMA and interrupts from real mode and are not part of it; this file stands in
 * for what the others take from there.
 */
#include "dosaudio.h"

Driver pcm_drivers[] = { { "none", "none", 0, 1, NULL, NULL, NULL, NULL } };
int pcm_driver_count = 0;
volatile unsigned long irq_count;
unsigned long played_samples, mixed_samples, underruns;
int sb_dsp_major;
unsigned char sound_late;

/* A program that runs here has a 386 or better. */
int cpu_class(void) { return 3; }

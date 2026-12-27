/*
 * riscos_tune.h - what a music program needs from RISC OS: the sound system's eight channels (Sound_Control on the
 * built-in WaveSynth voice) and the files of a folder. Works on RISC OS 3.1 (26-bit) and RISC OS 5 (32-bit).
 */
#ifndef CMS_RISCOS_TUNE_H
#define CMS_RISCOS_TUNE_H

#define RISCOS_TUNE_CHANNELS 8

/* Takes eight channels with the first voice; riscos_tune_close gives the old number of channels back. */
void riscos_tune_open(void);
void riscos_tune_close(void);
/* channel 0..7, volume 1..64, pitch as MIDI note * 16, duration in twentieths of a second (255: until stopped). */
void riscos_tune_note(int channel, int volume, int pitch, int duration);
void riscos_tune_off(int channel);

/* The names of the objects in a directory, one call a name: offset starts at 0 and is updated. Returns 0 at the end
 * or when there is no such directory. Names are at most size - 1 characters. */
int riscos_dir_next(const char *directory, int *offset, char *name, int size);

#endif

/*
 * st_music.h - the music engine of the ST Panels: one song at a time from the *.CTS files next to the program, sequenced by
 * the DOS tracker's sequencer (sequencer.c) and played on the YM2149. MFP Timer A drives it, so a song keeps time while windows are
 * drawn and menus are open. The Tracker and Tune Deck windows are two views of it, as in MS-DOS Panels.
 *
 * The YM2149 has three tone channels and one noise generator. A song may have up to 16 tracks: on every tick the engine
 * gives the channels to the bass and the loudest, highest notes, and a drum takes the third channel as noise.
 */
#ifndef PANELS_MUSIC_H
#define PANELS_MUSIC_H

#include "dosaudio.h"

#define MUSIC_MAX_SONGS 32

enum { MUSIC_STOPPED, MUSIC_PLAYING, MUSIC_PAUSED };

void music_start(void);                 /* once: finds the songs */
void music_quit(void);                  /* silent, timer and keyclick restored */

int music_count(void);
const char *music_title(int index);
int music_current(void);                /* the song in memory, -1: none */
int music_load(int index);              /* stops, then loads; 0 when the file or the memory fails */
int music_play(void);
void music_pause(void);                 /* and resume */
void music_stop(void);
int music_state(void);
void music_step(int delta);             /* previous or next song, playing when it played */
void music_seek(int order);
void music_toggle_mute(int track);

void music_set_volume(int volume);      /* 0..64 */
int music_volume(void);
int music_repeat(void);
void music_set_repeat(int repeat);

/* What plays now; moves on at the end of a song. */
unsigned long music_view(SongState *view);
unsigned long music_seconds(void);
const unsigned char *music_cell(int pattern, int row, int track);
int music_rows(int pattern);
int music_voice(int track);             /* the YM channel 0..2 (A..C) a track sounds on, -1 none */
const char *music_message(void);        /* the last problem, "" when none */

#endif

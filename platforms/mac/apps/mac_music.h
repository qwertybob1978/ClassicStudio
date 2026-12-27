#ifndef MAC_MUSIC_H
#define MAC_MUSIC_H

/*
 * The music engine of the Macintosh Tracker and Tune Deck windows: one song at a time out of the application's 'CtsS'
 * resources, walked by the sequencer of the DOS tracker (dosplayer.c) and mixed in software into buffers that the
 * Sound Manager plays. The same calls as the engine of MS-DOS Panels (dwm_music.h). music_pump() must be called
 * often: from the event loop and from the menu and drag hooks. Everything runs at application level.
 */
#include "dosaudio.h"

#define MUSIC_MAX_SONGS 32

enum { MUSIC_STOPPED, MUSIC_PLAYING, MUSIC_PAUSED };

void music_initialize(int fast_processor);   /* a 68020 or better mixes more voices at a higher rate */
void music_shutdown(void);                   /* silent, channel and buffers released */
void music_pump(void);

int music_count(void);
const char *music_title(int index);
int music_current(void);                     /* the song in memory, -1: none */

int music_load(int index);
int music_play(void);                        /* 0: the Sound Manager gave no channel */
void music_pause(void);                      /* and resume */
void music_stop(void);
int music_state(void);
void music_step(int delta);
void music_seek(int order);
void music_toggle_mute(int track);

void music_set_volume(int volume);           /* 0..64 */
int music_volume(void);
int music_repeat(void);
void music_set_repeat(int repeat);           /* 1: the same song again, 0: the next one */

/* What is heard now; returns the song's ticks, so a change can be seen. Also moves on at the end of a song. */
unsigned long music_view(SongState *view);
unsigned long music_seconds(void);
const unsigned char *music_cell(int pattern, int row, int track);
int music_rows(int pattern);
int music_tracks(void);
int music_orders(void);
const char *music_track_name(int track);
const char *music_message(void);             /* the last problem, "" when none */

#endif

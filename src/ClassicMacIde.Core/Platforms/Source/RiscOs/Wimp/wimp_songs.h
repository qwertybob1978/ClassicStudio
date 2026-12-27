/*
 * wimp_songs.h - the playlist of the Wimp music program: the .CTS songs (see dossongs.c for the layout) in one folder,
 * one of them loaded at a time. Sample data in a file is skipped.
 */
#ifndef CMS_WIMP_SONGS_H
#define CMS_WIMP_SONGS_H

#define SONGS_MAX 32

int songs_scan(const char *directory);              /* lists the folder, sorted by title; returns the number of songs */
int songs_add(const char *path);                    /* one more file (dragged to the window); its index or -1 */
int songs_count(void);
const char *songs_title(int index);
int songs_load(int index);                          /* 0 = not a song or too large; no song is loaded then */

#endif

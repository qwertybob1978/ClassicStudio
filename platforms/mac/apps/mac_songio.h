/*
 * dossongs.c reads a .CTS song with fopen, getc, fread and fclose. On the Macintosh the songs are resources of the
 * application (type 'CtsS'), so this header, forced into dossongs.c, gives it those four functions for resources:
 * the "path" is the resource's ID as a decimal number.
 */
#ifndef MAC_SONGIO_H
#define MAC_SONGIO_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAC_SONG_TYPE 'CtsS'

typedef struct MacSongFile MacSongFile;
MacSongFile *mac_song_open(const char *path, const char *mode);
size_t mac_song_read(void *to, size_t size, size_t count, MacSongFile *file);
int mac_song_getc(MacSongFile *file);
int mac_song_close(MacSongFile *file);

#ifndef MAC_SONGIO_NO_REMAP
#undef getc
#define FILE MacSongFile
#define fopen mac_song_open
#define fread mac_song_read
#define getc mac_song_getc
#define fclose mac_song_close
#endif
#endif

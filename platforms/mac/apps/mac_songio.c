/* The songs of the application as files: see mac_songio.h. */
#define MAC_SONGIO_NO_REMAP
#include "mac_songio.h"

#include <Resources.h>
#include <MacMemory.h>

struct MacSongFile {
    Handle data;
    long at, size;
};

static struct MacSongFile file;              /* one song is read at a time */

MacSongFile *mac_song_open(const char *path, const char *mode)
{
    (void)mode;
    file.data = Get1Resource(MAC_SONG_TYPE, (short)atoi(path));
    if (file.data == NULL) return NULL;
    HLock(file.data);
    file.at = 0;
    file.size = GetHandleSize(file.data);
    return &file;
}

size_t mac_song_read(void *to, size_t size, size_t count, MacSongFile *f)
{
    long wanted = (long)(size * count), left = f->size - f->at;
    if (wanted > left) wanted = left;
    memcpy(to, *f->data + f->at, (size_t)wanted);
    f->at += wanted;
    return size ? (size_t)wanted / size : 0;
}

int mac_song_getc(MacSongFile *f)
{
    return f->at < f->size ? (unsigned char)(*f->data)[f->at++] : -1;
}

int mac_song_close(MacSongFile *f)
{
    HUnlock(f->data);
    ReleaseResource(f->data);
    f->data = NULL;
    return 0;
}

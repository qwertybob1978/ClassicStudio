/* wimp_songs.c - see wimp_songs.h. */
#include <stdio.h>
#include <string.h>
#include "riscos_tune.h"
#include "song_data.h"
#include "wimp_songs.h"

#define FILE_ROOM (96 * 1024)       /* a .CTS file */
#define CELL_ROOM (256 * 1024)      /* the unpacked patterns */
#define MAX_PATTERNS 128

/* The sequencer's table of the frequencies of one octave and a third (linked, the Wimp player uses pitches). */
const unsigned long song_frequencies[192] = {
    535809UL,537747UL,539692UL,541644UL,543603UL,545569UL,547542UL,549522UL,
    551510UL,553504UL,555506UL,557515UL,559531UL,561555UL,563586UL,565624UL,
    567670UL,569723UL,571784UL,573852UL,575927UL,578010UL,580100UL,582198UL,
    584304UL,586417UL,588538UL,590667UL,592803UL,594947UL,597099UL,599258UL,
    601425UL,603601UL,605784UL,607975UL,610173UL,612380UL,614595UL,616818UL,
    619049UL,621287UL,623534UL,625790UL,628053UL,630324UL,632604UL,634892UL,
    637188UL,639493UL,641805UL,644127UL,646456UL,648794UL,651141UL,653496UL,
    655859UL,658231UL,660612UL,663001UL,665399UL,667805UL,670221UL,672645UL,
    675077UL,677519UL,679969UL,682428UL,684896UL,687374UL,689860UL,692354UL,
    694859UL,697372UL,699894UL,702425UL,704965UL,707515UL,710074UL,712642UL,
    715219UL,717806UL,720402UL,723008UL,725623UL,728247UL,730881UL,733524UL,
    736177UL,738839UL,741512UL,744193UL,746885UL,749586UL,752297UL,755018UL,
    757749UL,760489UL,763240UL,766000UL,768770UL,771551UL,774341UL,777142UL,
    779952UL,782773UL,785604UL,788445UL,791297UL,794159UL,797031UL,799914UL,
    802807UL,805710UL,808624UL,811549UL,814484UL,817429UL,820386UL,823353UL,
    826331UL,829319UL,832319UL,835329UL,838350UL,841382UL,844425UL,847479UL,
    850544UL,853620UL,856707UL,859806UL,862915UL,866036UL,869169UL,872312UL,
    875467UL,878633UL,881811UL,885000UL,888201UL,891413UL,894637UL,897873UL,
    901120UL,904379UL,907650UL,910933UL,914227UL,917534UL,920852UL,924182UL,
    927525UL,930879UL,934246UL,937625UL,941016UL,944419UL,947835UL,951263UL,
    954703UL,958156UL,961622UL,965099UL,968590UL,972093UL,975609UL,979137UL,
    982678UL,986232UL,989799UL,993379UL,996972UL,1000577UL,1004196UL,1007828UL,
    1011473UL,1015131UL,1018803UL,1022487UL,1026185UL,1029897UL,1033621UL,1037360UL,
    1041111UL,1044877UL,1048656UL,1052448UL,1056255UL,1060075UL,1063909UL,1067757UL,
};

SongInfo song;

static unsigned char file[FILE_ROOM];
static unsigned char cells[CELL_ROOM];
static unsigned char orders[256], rows[MAX_PATTERNS];
static const unsigned char *patterns[MAX_PATTERNS];
static Instrument instruments[SONG_MAX_INSTRUMENTS];
static char names[TRACKS][9];
static const char *name_list[TRACKS];

static struct { char path[96]; char title[41]; } list[SONGS_MAX];
static int count;

static long at, end;

static int byte(void) { return at < end ? file[at++] : (at++, 0); }
static unsigned int word(void) { unsigned int low = byte(); return low | ((unsigned int)byte() << 8); }

static void text(char *to, int length)
{
    int i;
    for (i = 0; i < length; ++i) to[i] = (char)byte();
    to[length - 1] = 0;
}

static long read_file(const char *path)
{
    FILE *in = fopen(path, "rb");
    long length;
    if (!in) return 0;
    length = (long)fread(file, 1, FILE_ROOM, in);
    fclose(in);
    return length;
}

/* The header and the title; 0 when the file is no song. */
static int header(SongInfo *info)
{
    at = 0;
    if (end < 53 || memcmp(file, "CTS1", 4)) return 0;
    at = 4;
    info->tracks = byte();
    info->hz = byte();
    info->speed = byte();
    info->speed_fixed = byte();
    info->rows_per_beat = byte();
    info->loop = byte();
    info->orders = byte();
    info->patterns = byte();
    info->instruments = byte();
    text(info->title, 40);
    return info->tracks >= 1 && info->tracks <= TRACKS && info->hz >= 50 && info->speed >= 1 && info->orders >= 1 &&
           info->loop < info->orders && info->patterns >= 1 && info->patterns <= MAX_PATTERNS &&
           info->instruments >= 1 && info->instruments <= SONG_MAX_INSTRUMENTS;
}

int songs_count(void) { return count; }
const char *songs_title(int index) { return index >= 0 && index < count ? list[index].title : ""; }

int songs_add(const char *path)
{
    SongInfo info;
    int i;
    if (strlen(path) >= sizeof list[0].path) return -1;
    for (i = 0; i < count; ++i)
        if (!strcmp(list[i].path, path)) return i;
    if (count >= SONGS_MAX) return -1;
    /* Reading another file overwrites the buffer, not the loaded song: that has its own memory. */
    end = read_file(path);
    memset(&info, 0, sizeof info);
    if (!header(&info)) return -1;
    strcpy(list[count].path, path);
    strcpy(list[count].title, info.title);
    return count++;
}

int songs_scan(const char *directory)
{
    char name[32], path[96];
    int offset = 0, i, j;
    count = 0;
    while (riscos_dir_next(directory, &offset, name, sizeof name)) {
        if (strlen(directory) + strlen(name) + 2 > sizeof path) continue;
        sprintf(path, "%s.%s", directory, name);
        (void)songs_add(path);
    }
    for (i = 1; i < count; ++i)
        for (j = i; j > 0 && strcmp(list[j - 1].title, list[j].title) > 0; --j) {
            char swap[sizeof list[0]];
            memcpy(swap, &list[j], sizeof swap);
            memcpy(&list[j], &list[j - 1], sizeof swap);
            memcpy(&list[j - 1], swap, sizeof swap);
        }
    return count;
}

static int instrument(Instrument *to)
{
    unsigned int length;
    int i;
    static const signed char silent[2] = { 0, 0 };
    memset(to, 0, sizeof *to);
    text(to->name, 9);
    to->wave = (unsigned char)byte();
    to->attack = word();
    to->decay = word();
    to->release = word();
    to->sustain = (unsigned char)byte();
    for (i = 0; i < 11; ++i) to->opl[i] = (unsigned char)byte();
    to->program = (unsigned char)byte();
    to->drum = (unsigned char)byte();
    to->sid_wave = (unsigned char)byte();
    to->sid_ad = (unsigned char)byte();
    to->sid_sr = (unsigned char)byte();
    to->sid_pulse = word();
    length = word();
    (void)word();                                   /* loop start and length */
    (void)word();
    (void)word();                                   /* samples per cycle */
    (void)word();
    at += length;                                   /* the sample is not played here */
    to->sample = silent;
    return at <= end;
}

static int parse(void)
{
    SongInfo info;
    long used = 0;
    int i;
    memset(&info, 0, sizeof info);
    if (!header(&info)) return 0;
    for (i = 0; i < info.tracks; ++i) {
        text(names[i], 9);
        name_list[i] = names[i];
    }
    for (i = 0; i < info.orders; ++i) orders[i] = (unsigned char)byte();
    for (i = 0; i < info.patterns; ++i) {
        rows[i] = (unsigned char)byte();
        if (rows[i] < 1 || rows[i] > 128) return 0;
    }
    for (i = 0; i < info.orders; ++i)
        if (orders[i] >= info.patterns) return 0;
    for (i = 0; i < info.instruments; ++i)
        if (!instrument(&instruments[i])) return 0;
    for (i = 0; i < info.patterns; ++i) {
        int cell = 0, total = rows[i] * info.tracks;
        unsigned char *to = cells + used;
        if (used + total * 5L > CELL_ROOM) return 0;
        patterns[i] = to;
        used += total * 5L;
        while (cell < total) {
            int first;
            if (at >= end) return 0;
            first = byte();
            if (first >= 128) {
                int run = first - 127;
                for (; run && cell < total; --run, ++cell, to += 5) {
                    to[0] = 0; to[1] = 0; to[2] = 0xFF; to[3] = 0; to[4] = 15;
                }
            } else {
                to[0] = (unsigned char)first;
                to[1] = (unsigned char)byte();
                to[2] = (unsigned char)byte();
                to[3] = (unsigned char)byte();
                to[4] = (unsigned char)byte();
                ++cell;
                to += 5;
            }
        }
    }
    info.order = orders;
    info.pattern_rows = rows;
    info.pattern_data = patterns;
    info.instrument_data = instruments;
    info.track_names = name_list;
    song = info;
    return 1;
}

int songs_load(int index)
{
    memset(&song, 0, sizeof song);
    if (index < 0 || index >= count) return 0;
    end = read_file(list[index].path);
    if (end <= 0 || end >= FILE_ROOM || !parse()) {
        memset(&song, 0, sizeof song);
        return 0;
    }
    return 1;
}

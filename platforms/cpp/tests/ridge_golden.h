/* Shared by the two halves of the Ridgefall comparison (build.py golden): reads a MAPn.DAT and
 * makes the same key presses from a seed. Plain C that C++ accepts too. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char heights[256 * 256], surfaces[256 * 256], pixels[160 * 200], rgb[768];

static void read_map(const char *path, rt_map *map)
{
    unsigned char header[8];
    size_t bytes;
    FILE *file = fopen(path, "rb");
    if (!file || fread(header, 1, 8, file) != 8) exit(2);
    map->size = header[4] ? header[4] : 256;
    map->water = header[5];
    map->wade = header[6];
    bytes = (size_t)map->size * map->size;
    if (fread(heights, 1, bytes, file) != bytes || fread(surfaces, 1, bytes, file) != bytes) exit(2);
    fclose(file);
    map->height = heights;
    map->surface = surfaces;
}

/* A key pattern held for a few ticks; mostly forward, sometimes anything. */
static int next_keys(unsigned long *state, long tick)
{
    static int held;
    if (tick % 6 == 0) {
        *state = (*state * 1103515245ul + 12345ul) & 0xfffffffful;
        held = (int)((*state >> 8) & 8191);
        if ((*state >> 28) < 10) held = 1 | (held & (4 | 8 | 256 | 512 | 1024 | 2048));
    }
    return held;
}

static unsigned long checksum(const unsigned char *data, size_t bytes)
{
    unsigned long sum = 2166136261ul;
    size_t i;
    for (i = 0; i < bytes; ++i) sum = ((sum ^ data[i]) * 16777619ul) & 0xfffffffful;
    return sum;
}

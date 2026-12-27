/* A text layer (retro_game.h) for the golden runs of the text editions (build.py golden): the keys
 * come from RETRO_HOST_KEYS and every call is written to the file named by CMS_TRACE. */
#include <stdio.h>
#include <stdlib.h>
#include "retro_game.h"

static const char *keys;
static FILE *out;

int retro_open(const char *title)
{
    const char *path = getenv("CMS_TRACE");
    keys = getenv("RETRO_HOST_KEYS");
    out = fopen(path ? path : "trace.txt", "wb");
    fprintf(out, "open %s\n", title);
    return 1;
}

void retro_close(void)
{
    fprintf(out, "close\n");
    fclose(out);
}

void retro_clear(void)
{
    fprintf(out, "clear\n");
}

void retro_text(unsigned char x, unsigned char y, const char *text)
{
    fprintf(out, "text %u %u %s\n", x, y, text);
}

static void cell(const char *what, unsigned char x, unsigned char y, const unsigned char *rows, char fallback)
{
    int i;
    fprintf(out, "%s %u %u %c ", what, x, y, fallback);
    for (i = 0; i < 8; ++i) {
        fprintf(out, "%02x", rows[i]);
    }
    fprintf(out, "\n");
}

void retro_tile(unsigned char x, unsigned char y, const unsigned char rows[8], char fallback)
{
    cell("tile", x, y, rows, fallback);
}

void retro_sprite(unsigned char x, unsigned char y, const unsigned char rows[8], char fallback)
{
    cell("sprite", x, y, rows, fallback);
}

void retro_wait_frame(void)
{
    fprintf(out, "frame \n");
}

void retro_beep(void)
{
    fprintf(out, "beep\n");
}

int retro_poll_key(void)
{
    char key;
    if (!keys || !*keys) {
        return RETRO_QUIT;
    }
    key = *keys++;
    return key == '.' ? 0 : (unsigned char)key;
}

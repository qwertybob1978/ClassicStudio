#include <stdio.h>
#include <stdlib.h>
#define main game_main
#include "main.c"
#undef main
#include "retro_gfx_host.h"
int main(int argc, char **argv)
{
    int code, i, n = (int)(sizeof test_endings / sizeof test_endings[0]);
    char *keys = (char *)calloc(1, 1);
    if (argc > 1) {
        FILE *file = fopen(argv[1], "rb");
        long size;
        if (file) {
            fseek(file, 0, SEEK_END);
            size = ftell(file);
            fseek(file, 0, SEEK_SET);
            keys = (char *)realloc(keys, (size_t)size + 1);
            size = (long)fread(keys, 1, (size_t)size, file);
            keys[size] = 0;
            fclose(file);
        }
    }
    retro_gfx_host_script(keys);
    code = game_main();
    printf("exit=%d\n", code);
    printf("frames=%lu\n", retro_gfx_host_frames());
    printf("endings=");
    for (i = 0; i < n; ++i) printf("%s%s", i ? "," : "", test_endings[i]);
    printf("\n");
    i = test_ending();
    printf("ending=%s\n", i >= 0 && i < n ? test_endings[i] : "none");
    test_dump();
    for (i = 0; i < RETRO_GFX_ROWS; ++i) printf("text.%d=%s\n", i, retro_gfx_host_text((unsigned char)i));
    return 0;
}

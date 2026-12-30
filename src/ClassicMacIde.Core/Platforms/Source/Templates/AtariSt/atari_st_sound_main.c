/* /*@TITLE@*/ - the sound hardware: a YM2149 scale on three channels and, on an STE, a DMA sample. */
#include <stdio.h>
#include <osbind.h>
#include "st_sound.h"

static signed char sample[6144];

int main(void)
{
    static const unsigned char scale[8] = { 60, 62, 64, 65, 67, 69, 71, 72 };
    unsigned i, f;

    printf("\033E/*@TITLE@*/\r\n\r\nYM2149 scale\r\n");
    for (i = 0; i < 8; ++i) {
        st_tone(0, scale[i], 0, 13);
        st_tone(1, (unsigned char)(scale[i] - 12), 0, 10);
        for (f = 0; f < 12; ++f) Vsync();
    }
    st_sound_off();

    if (st_is_ste()) {
        printf("STE: DMA sample (12.5 kHz)\r\n");
        for (i = 0; i < sizeof sample; ++i) sample[i] = (signed char)(((i / 14) & 1) ? 64 - (int)(i / 100) : -64 + (int)(i / 100));
        st_dma_play(sample, sizeof sample, 1);
        for (f = 0; f < 40; ++f) Vsync();
        st_dma_stop();
    } else {
        printf("This is an ST: there is no DMA sound.\r\n");
    }

    printf("\r\nPress a key to leave.\r\n");
    (void)Cnecin();
    return 0;
}

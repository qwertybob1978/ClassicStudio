void retro_gfx_beep(void)
{
    sound(880);
    delay(80);
    nosound();
}

#ifndef RETRO_NO_SOUND
/* Background tones (retro_sound.h) on the PC speaker, one voice for tune and effects. dos_hz holds the frequency of the
 * notes C..B of octave 8 in MIDI numbering (MIDI 96..107); other octaves shift it. Noise is a rattle: the pitch
 * jumps about by a pseudo-random amount on every call. */
static const unsigned short dos_hz[12] = { 2093, 2217, 2349, 2489, 2637, 2794, 2960, 3136, 3322, 3520, 3729, 3951 };

void retro_gfx_tone(unsigned char voice, unsigned char note, unsigned char noise)
{
    static unsigned short seed = 12345;
    unsigned long hz;
    unsigned char octave;
    (void)voice;
    if (!note) { nosound(); return; }
    octave = (unsigned char)(note / 12);
    hz = dos_hz[note % 12];
    hz = octave >= 8 ? hz << (octave - 8) : hz >> (8 - octave);
    if (noise) {
        seed = (unsigned short)(seed * 25173u + 13849u);
        hz = hz / 2 + (seed >> 7);
    }
    if (hz < 40) hz = 40;
    if (hz > 12000) hz = 12000;
    sound((unsigned)hz);
}
#endif

static int poll_key(int physical)
{
    unsigned key, ascii, scan;
    if (_bios_keybrd(_KEYBRD_READY))
    {
        key = _bios_keybrd(_KEYBRD_READ);
        ascii = key & 0xFF;
        scan = key >> 8;
        if (physical) {
            if (ascii != 0 && ascii != 0xE0) return (int)ascii;
            if (scan >= 0x3B && scan <= 0x44) return 276 + scan - 0x3B;
            switch (scan) {
            case 0x48: return 272;
            case 0x50: return 273;
            case 0x4B: return 274;
            case 0x4D: return 275;
            }
            return 0;
        }
        if (ascii == 27) return RETRO_QUIT;
        if (ascii == 0 || ascii == 0xE0)
        {
            switch (scan)
            {
#if defined(GFX_HERC)
            case 0x43:   /* F9: calibration, emulators only (not offered on real hardware) */
                if (gfx_emulator && gfx_mouse.present) { (void)retro_gfx_mouse_calibrate(); return RETRO_REDRAW; }
                return 0;
#endif
            case 0x48: return 'w';
            case 0x4B: return 'a';
            case 0x50: return 's';
            case 0x4D: return 'd';
            }
            return 0;
        }
        return (int)ascii;
    }
    if (!physical && gfx_mouse.present)
    {
        gfx_mouse_update();
        if (gfx_mouse_pending & DOSMOUSE_LEFT)
        {
            gfx_mouse_pending &= (unsigned char)~DOSMOUSE_LEFT;
            if (!gfx_mouse_inside) return 0;
            key = (unsigned)dosmouse_find_hotspot((const DosMouseHotspot *)gfx_hotspots, gfx_hotspot_count,
                                                  gfx_mouse_lx / 8, gfx_mouse_ly / 8);
            return key ? (int)key : ' ';
        }
        if (gfx_mouse_pending & DOSMOUSE_RIGHT)
        {
            gfx_mouse_pending &= (unsigned char)~DOSMOUSE_RIGHT;
            return 'e';
        }
        gfx_mouse_pending = 0;
    }
    return 0;
}

int retro_gfx_poll_key(void) { return poll_key(0); }
int retro_gfx_input_key(void) { return poll_key(1); }

/* Game sound of sound1.cmsound, exported by the Music designer (Game sound). Do not edit: change the sound
 * document, export again and keep this file in src/. Pairs of { note, frames }; see retro_sound.h. */
#ifndef CMS_GAME_SOUND_H
#define CMS_GAME_SOUND_H

enum {
    SFX_BLIP = 0,
    SFX_TOTAL = 1
};

#if defined(RETRO_NO_SOUND) || defined(RETRO_TEST_HOOKS) || !RETRO_GRAPHICS
/* Text builds, silent builds and the game test host: no sound code, no data. */
#define retro_sfx(id) ((void)0)
#define retro_music(on) ((void)0)
#define retro_sound_key(key) (key)
#else
#include "retro_gfx.h"
#define RETRO_SOUND 1
#define RETRO_SOUND_SFX_COUNT 1
static const unsigned char snd_sfx0[] = { 81, 2, 78, 2, 74, 2, 71, 2, 67, 2, 64, 2, 60, 2, 57, 1, 255, 0 }; /* Blip */
static const unsigned char *const snd_sfx[] = { snd_sfx0 };
#include "retro_sound.h"
#endif
#endif

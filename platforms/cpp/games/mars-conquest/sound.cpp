/* Mars Conquest: the mission's song on one voice and the effects on the other. */
#include "console.hpp"

#include "cms_gfx.hpp"
#include "mars_sound.h"

namespace mars
{

const unsigned char *Console::mission_song() const
{
    return (mission_ & 1) ? mars_song_1 : mars_song_0;
}

void Console::start_song()
{
    song_at_ = mission_song();
    song_wait_ = 0;
}

void Console::sound_frame()
{
    unsigned char note;
    if (fx_at_) {
        if (fx_wait_) {
            --fx_wait_;
        } else if (*fx_at_ == 255) {
            fx_at_ = 0;
            retro_gfx_tone(1, 0, 0);
        } else {
            note = *fx_at_++;
            fx_wait_ = *fx_at_++;
            retro_gfx_tone(1, static_cast<unsigned char>(note & 127),
                           static_cast<unsigned char>(note >> 7));
        }
    }
    if (song_at_ && !fx_at_ && !mute_) {
        if (song_wait_) {
            --song_wait_;
        } else {
            if (*song_at_ == 255) {
                song_at_ = mission_song();
            }
            if (song_at_ && *song_at_ != 255) {
                note = *song_at_++;
                song_wait_ = *song_at_++;
                retro_gfx_tone(0, static_cast<unsigned char>(note & 127),
                               static_cast<unsigned char>(note >> 7));
            }
        }
    }
}

void Console::cue(unsigned char event)
{
    static const unsigned char cues[] = {0,
                                         MARS_SFX_HARVEST,
                                         MARS_SFX_COMPLETE,
                                         MARS_SFX_READY,
                                         MARS_SFX_PLACED,
                                         MARS_SFX_SHOT,
                                         MARS_SFX_EXPLOSION,
                                         MARS_SFX_UNDER_ATTACK};
    if (event != EVENT_NONE) {
        fx_at_ = mars_cues[cues[event]];
        fx_wait_ = 0;
    }
    if (event == EVENT_ALARM) {
        alert_ = 16;
    }
}

void Console::victory_or_defeat(bool defeat)
{
    fx_at_ = mars_cues[defeat ? MARS_SFX_JINGLE_DEFEAT : MARS_SFX_JINGLE_VICTORY];
    fx_wait_ = 0;
}

} // namespace mars

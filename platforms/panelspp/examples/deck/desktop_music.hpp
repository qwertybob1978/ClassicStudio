#ifndef CMS_PP_EX_DESKTOP_MUSIC_HPP
#define CMS_PP_EX_DESKTOP_MUSIC_HPP

/* MusicEngine over the desktop's engine (platforms/dos/desktop/music), shared with the Tracker. */

#include "music_engine.hpp"

/* The engine's and the desktop's headers narrow numbers in places, which -we would stop at. */
#pragma disable_message(389, 716)
extern "C" {
#include "dwm_music.h"
#include "song_data.h"
}
#pragma enable_message(389, 716)

namespace deck
{

class DesktopMusic : public MusicEngine
{
  public:
    virtual void attach()
    {
        music_attach();
    }
    virtual int count()
    {
        return music_count();
    }
    virtual const char *title(int index)
    {
        return music_title(index);
    }
    virtual int current()
    {
        return music_current();
    }
    virtual bool load(int index)
    {
        return music_load(index) != 0;
    }
    virtual void play()
    {
        (void)music_play();
    }
    virtual void pause()
    {
        music_pause();
    }
    virtual void stop()
    {
        music_stop();
    }
    virtual State state()
    {
        int now = music_state();

        return now == MUSIC_PLAYING ? PLAYING : now == MUSIC_PAUSED ? PAUSED : STOPPED;
    }
    virtual void step(int delta)
    {
        music_step(delta);
    }
    virtual void seek(int order)
    {
        music_seek(order);
    }
    virtual int orders()
    {
        return SONG_ORDERS;
    }
    virtual int volume()
    {
        return music_volume();
    }
    virtual void set_volume(int volume)
    {
        music_set_volume(volume);
    }
    virtual bool repeat()
    {
        return music_repeat() != 0;
    }
    virtual void set_repeat(bool repeat)
    {
        music_set_repeat(repeat ? 1 : 0);
    }
    virtual void listen(Sound &sound)
    {
        SongState now;

        (void)music_view(&now);
        sound.order = now.order;
        for (int i = 0; i < TRACKS && i < SONG_TRACKS; ++i) {
            int instrument = now.instruments[i] < song.instruments ? now.instruments[i] : 0;

            sound.level[i] = now.levels[i];
            sound.pitch[i] = now.pitches[i];
            sound.noise[i] = song_instruments[instrument].wave == WAVE_NOISE;
        }
    }
    virtual unsigned long seconds()
    {
        return music_seconds();
    }
    virtual const char *message()
    {
        return music_message();
    }
};

} // namespace deck

#endif

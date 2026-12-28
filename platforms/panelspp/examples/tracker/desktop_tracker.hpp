#ifndef CMS_PP_EX_DESKTOP_TRACKER_HPP
#define CMS_PP_EX_DESKTOP_TRACKER_HPP

/* TrackerEngine over the desktop's music engine (platforms/dos/desktop/music). */

#include "tracker_engine.hpp"

/* The engine's and the desktop's headers narrow numbers in places, which -we would stop at. */
#pragma disable_message(389, 716)
extern "C" {
#include "dwm_music.h"
#include "song_data.h"
}
#pragma enable_message(389, 716)

namespace tracker
{

class DesktopTracker : public TrackerEngine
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
    virtual void toggle_mute(int track)
    {
        music_toggle_mute(track);
    }
    virtual int volume()
    {
        return music_volume();
    }
    virtual void set_volume(int volume)
    {
        music_set_volume(volume);
    }
    virtual unsigned long view(Position &position)
    {
        SongState now;
        unsigned long ticks = music_view(&now);

        position.order = now.order;
        position.pattern = now.pattern;
        position.row = now.row;
        position.speed = now.speed;
        for (int i = 0; i < TRACKS && i < SONG_TRACKS; ++i) {
            position.level[i] = now.levels[i];
            position.muted[i] = now.muted[i] != 0;
        }
        return ticks;
    }
    virtual unsigned long seconds()
    {
        return music_seconds();
    }
    virtual int tracks()
    {
        return SONG_TRACKS < TRACKS ? SONG_TRACKS : TRACKS;
    }
    virtual int orders()
    {
        return SONG_ORDERS;
    }
    virtual const char *track_name(int track)
    {
        return song_track_names[track];
    }
    virtual int rows(int pattern)
    {
        return music_rows(pattern);
    }
    virtual void cell(int pattern, int row, int track, char *text)
    {
        format_cell(text, music_cell(pattern, row, track));
        text[CELL] = '\0';
    }
    virtual const char *device()
    {
        return music_device();
    }
    virtual const char *message()
    {
        return music_message();
    }
};

} // namespace tracker

#endif

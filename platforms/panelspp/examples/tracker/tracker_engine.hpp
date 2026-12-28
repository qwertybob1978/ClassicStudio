#ifndef CMS_PP_EX_TRACKER_ENGINE_HPP
#define CMS_PP_EX_TRACKER_ENGINE_HPP

/* What the Tracker needs from the music engine of the desktop. */

#include "pp/text.hpp"

namespace tracker
{

/** The most tracks a song has, and the characters of one pattern cell as shown. */
enum { TRACKS = 16, CELL = 10 };

enum State { STOPPED, PLAYING, PAUSED };

/** Where the song is and what is heard now. */
struct Position {
    Position() : order(0), pattern(0), row(0), speed(0)
    {
        for (int i = 0; i < TRACKS; ++i) {
            level[i] = 0;
            muted[i] = false;
        }
    }

    bool same(const Position &other) const
    {
        if (order != other.order || pattern != other.pattern || row != other.row) {
            return false;
        }
        for (int i = 0; i < TRACKS; ++i) {
            if (level[i] != other.level[i] || muted[i] != other.muted[i]) {
                return false;
            }
        }
        return true;
    }

    int order;
    int pattern;
    int row;
    int speed;
    int level[TRACKS]; /* 0 to 64 */
    bool muted[TRACKS];
};

class TrackerEngine
{
  public:
    virtual ~TrackerEngine()
    {
    }

    virtual void attach() = 0;
    virtual int count() = 0;
    virtual const char *title(int index) = 0;
    /** The song in memory, -1: none. */
    virtual int current() = 0;
    virtual bool load(int index) = 0;
    virtual void play() = 0;
    /** And resume. */
    virtual void pause() = 0;
    virtual void stop() = 0;
    virtual State state() = 0;
    virtual void step(int delta) = 0;
    virtual void seek(int order) = 0;
    virtual void toggle_mute(int track) = 0;
    virtual int volume() = 0; /* 0 to 64 */
    virtual void set_volume(int volume) = 0;
    /** Also moves on at the end of a song; returns the song's ticks. */
    virtual unsigned long view(Position &position) = 0;
    virtual unsigned long seconds() = 0;
    virtual int tracks() = 0;
    virtual int orders() = 0;
    virtual const char *track_name(int track) = 0;
    virtual int rows(int pattern) = 0;
    /** The CELL characters of one place of a pattern, ended by a 0. */
    virtual void cell(int pattern, int row, int track, char *text) = 0;
    virtual const char *device() = 0;
    /** The last problem, "" when none. */
    virtual const char *message() = 0;
};

} // namespace tracker

#endif

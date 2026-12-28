#ifndef CMS_PP_EX_MUSIC_ENGINE_HPP
#define CMS_PP_EX_MUSIC_ENGINE_HPP

/* What Tune Deck needs from the music engine of the desktop. */

namespace deck
{

enum State { STOPPED, PLAYING, PAUSED };

/** The most tracks a song has. */
enum { TRACKS = 16 };

/** What is heard now. */
struct Sound {
    Sound() : order(0)
    {
        for (int i = 0; i < TRACKS; ++i) {
            level[i] = 0;
            pitch[i] = 0;
            noise[i] = false;
        }
    }

    int order;           /* the place in the song's order list */
    int level[TRACKS];   /* 0 to 64 */
    int pitch[TRACKS];   /* 16 steps a semitone */
    bool noise[TRACKS];  /* the track plays noise */
};

class MusicEngine
{
  public:
    virtual ~MusicEngine()
    {
    }

    /** The program starts to use the engine. */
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
    virtual int orders() = 0;
    virtual int volume() = 0; /* 0 to 64 */
    virtual void set_volume(int volume) = 0;
    virtual bool repeat() = 0;
    virtual void set_repeat(bool repeat) = 0;
    /** Also moves on at the end of a song. */
    virtual void listen(Sound &sound) = 0;
    virtual unsigned long seconds() = 0;
    /** The last problem, "" when none. */
    virtual const char *message() = 0;
};

} // namespace deck

#endif

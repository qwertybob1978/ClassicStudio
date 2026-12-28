#ifndef CMS_PP_EX_DECK_MODEL_HPP
#define CMS_PP_EX_DECK_MODEL_HPP

/* The model of Tune Deck: the chosen song, the turning reels, the time and the spectrum. */

#include "music_engine.hpp"

namespace deck
{

class DeckModel
{
  public:
    enum { BARS = 16, TURNS = 12 };

    explicit DeckModel(MusicEngine &engine)
        : engine_(engine), chosen_(0), list_top_(0), turn_(0), seconds_(0), last_song_(-1)
    {
        for (int i = 0; i < BARS; ++i) {
            bars_[i] = 0;
        }
    }

    void start()
    {
        engine_.attach();
        chosen_ = engine_.current() < 0 ? 0 : engine_.current();
    }

    MusicEngine &engine() const
    {
        return engine_;
    }
    int chosen() const
    {
        return chosen_;
    }
    int list_top() const
    {
        return list_top_;
    }
    /** Scrolls so that the chosen song is among rows rows. */
    void keep_in_view(int rows)
    {
        if (chosen_ < list_top_) {
            list_top_ = chosen_;
        }
        if (chosen_ >= list_top_ + rows) {
            list_top_ = chosen_ - rows + 1;
        }
    }
    int turn() const
    {
        return turn_;
    }
    unsigned long seconds() const
    {
        return seconds_;
    }
    int bar(int index) const
    {
        return bars_[index];
    }
    int order() const
    {
        return sound_.order;
    }

    /** One song up or down the list, going round. */
    void choose(int step)
    {
        int count = engine_.count();

        if (count > 0) {
            chosen_ = (chosen_ + count + step) % count;
        }
    }
    /** A click on a song selects it, a second click plays it. */
    void click_song(int index)
    {
        if (index < 0 || index >= engine_.count()) {
            return;
        }
        if (index == chosen_) {
            play_chosen();
        } else {
            chosen_ = index;
        }
    }
    void play_chosen()
    {
        if (engine_.load(chosen_)) {
            engine_.play();
        }
    }
    /** The Play button: resume, the chosen song, or from the start. */
    void play()
    {
        if (engine_.state() == PAUSED) {
            engine_.pause();
        } else if (engine_.current() != chosen_) {
            play_chosen();
        } else {
            engine_.play();
        }
    }
    void louder(int steps)
    {
        engine_.set_volume(engine_.volume() + steps * 8);
    }

    /** One look at the engine. Returns true when another song plays than at the look before. */
    bool update()
    {
        bool another = false;

        engine_.listen(sound_);
        if (engine_.current() != last_song_) {
            last_song_ = engine_.current();
            if (last_song_ >= 0) {
                chosen_ = last_song_;
            }
            another = true;
        }
        if (engine_.state() == PLAYING) {
            turn_ = (turn_ + 1) % TURNS;
            seconds_ = engine_.seconds();
        } else if (engine_.state() == STOPPED) {
            seconds_ = 0;
        }
        spectrum();
        return another;
    }

  private:
    /* The tracks' levels sorted by pitch into bars, falling slowly. */
    void spectrum()
    {
        for (int i = 0; i < BARS; ++i) {
            bars_[i] = bars_[i] > 8 ? bars_[i] - 8 : 0;
        }
        if (engine_.state() != PLAYING || engine_.current() < 0) {
            return;
        }
        for (int i = 0; i < TRACKS; ++i) {
            int band = (sound_.pitch[i] / 16 - 30) / 4;
            int level = sound_.level[i];

            if (level == 0) {
                continue;
            }
            if (sound_.noise[i]) {
                band = BARS - 2;
            }
            if (band < 0) {
                band = 0;
            }
            if (band >= BARS) {
                band = BARS - 1;
            }
            raise(band, level);
            raise(band - 1, level / 2);
            raise(band + 1, level / 2);
        }
    }
    void raise(int band, int level)
    {
        if (band >= 0 && band < BARS && bars_[band] < level) {
            bars_[band] = level;
        }
    }

    MusicEngine &engine_;
    Sound sound_;
    int chosen_;
    int list_top_;
    int turn_;
    int bars_[BARS];
    unsigned long seconds_;
    int last_song_;
};

} // namespace deck

#endif

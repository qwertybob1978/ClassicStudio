#ifndef CMS_PP_EX_STOPWATCH_HPP
#define CMS_PP_EX_STOPWATCH_HPP

/* The model of the stopwatch: it knows nothing of windows, and takes the time from its caller. */

namespace stopwatch
{

/** Counts milliseconds while running, and keeps the last three laps. */
class Stopwatch
{
  public:
    enum { LAPS = 3 };

    Stopwatch() : elapsed_(0), started_at_(0), laps_(0), running_(false)
    {
    }

    bool running() const
    {
        return running_;
    }

    /** Milliseconds counted at the moment now. */
    unsigned long elapsed(unsigned long now) const
    {
        return running_ ? elapsed_ + (now - started_at_) : elapsed_;
    }

    void toggle(unsigned long now)
    {
        if (running_) {
            elapsed_ = elapsed(now);
        } else {
            started_at_ = now;
        }
        running_ = !running_;
    }

    /** Notes the time. Only while running; the oldest lap makes room for a fourth. */
    bool lap(unsigned long now)
    {
        if (!running_) {
            return false;
        }
        if (laps_ == LAPS) {
            for (int i = 1; i < LAPS; ++i) {
                times_[i - 1] = times_[i];
            }
            --laps_;
        }
        times_[laps_++] = elapsed(now);
        return true;
    }

    void reset()
    {
        running_ = false;
        elapsed_ = 0;
        laps_ = 0;
    }

    int laps() const
    {
        return laps_;
    }
    unsigned long lap_time(int index) const
    {
        return index >= 0 && index < laps_ ? times_[index] : 0;
    }

  private:
    unsigned long times_[LAPS];
    unsigned long elapsed_;
    unsigned long started_at_;
    int laps_;
    bool running_;
};

} // namespace stopwatch

#endif

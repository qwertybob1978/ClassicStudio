#ifndef CMS_PP_EX_CLOCK_HPP
#define CMS_PP_EX_CLOCK_HPP

/* The model of the clock: turns seconds into the two lines the window shows. */

#include "pp/text.hpp"

namespace wallclock
{

typedef pp::Text<23> Line;

class Clock
{
  public:
    /** started: milliseconds when the program started. */
    explicit Clock(unsigned long started = 0) : started_(started)
    {
    }

    void restart(unsigned long now)
    {
        started_ = now;
    }

    /** "hh:mm:ss" from the seconds since midnight. */
    static Line time_text(unsigned long seconds_of_day)
    {
        Line line;

        line.append_number(static_cast<long>(seconds_of_day / 3600ul % 24ul), 2);
        line.append(':');
        line.append_number(static_cast<long>(seconds_of_day / 60ul % 60ul), 2);
        line.append(':');
        line.append_number(static_cast<long>(seconds_of_day % 60ul), 2);
        return line;
    }

    /** "up N s" for the milliseconds now. */
    Line up_text(unsigned long now) const
    {
        Line line("up ");

        line.append_number(static_cast<long>((now - started_) / 1000ul));
        line.append(" s");
        return line;
    }

  private:
    unsigned long started_;
};

} // namespace wallclock

#endif

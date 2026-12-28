// Chapter 4: constructors, destructors and invariants.
#include "cpptest.hpp"

namespace
{

int open_logs = 0; // only to see lifetimes in the test

// Invariant: 0 <= minutes_ < 60 and 0 <= hours_ < 24.
class TimeOfDay
{
  public:
    TimeOfDay(int hours, int minutes) : hours_(0), minutes_(0)
    {
        add_minutes(hours * 60L + minutes);
    }
    int hours() const
    {
        return hours_;
    }
    int minutes() const
    {
        return minutes_;
    }
    void add_minutes(long minutes)
    {
        const long day = 24L * 60L;
        long total = (hours_ * 60L + minutes_ + minutes) % day;
        if (total < 0) total += day;
        hours_ = static_cast<int>(total / 60);
        minutes_ = static_cast<int>(total % 60);
    }

  private:
    int hours_;
    int minutes_;
};

class LogSection
{
  public:
    LogSection()
    {
        ++open_logs;
    }
    ~LogSection()
    {
        --open_logs;
    }
};

void a_time_is_always_valid()
{
    TimeOfDay time(23, 59);
    time.add_minutes(2);
    CHECK_EQ(time.hours(), 0);
    CHECK_EQ(time.minutes(), 1);
    time.add_minutes(-2);
    CHECK_EQ(time.hours(), 23);
    CHECK_EQ(time.minutes(), 59);
    TimeOfDay wrapped(25, 70);
    CHECK_EQ(wrapped.hours(), 2);
    CHECK_EQ(wrapped.minutes(), 10);
}

void destructors_run_at_the_end_of_the_block()
{
    {
        LogSection outer;
        {
            LogSection inner;
            CHECK_EQ(open_logs, 2);
        }
        CHECK_EQ(open_logs, 1);
    }
    CHECK_EQ(open_logs, 0);
}

} // namespace

int main()
{
    a_time_is_always_valid();
    destructors_run_at_the_end_of_the_block();
    return cpptest::report();
}

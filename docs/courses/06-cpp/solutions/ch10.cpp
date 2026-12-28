// Chapter 10: interfaces, fakes and virtual destructors.
#include "cpptest.hpp"

namespace
{

class Clock
{
  public:
    virtual ~Clock()
    {
    }
    virtual unsigned long now() = 0; // milliseconds
};

class Cooldown
{
  public:
    Cooldown(Clock &clock, unsigned long wait) : clock_(clock), wait_(wait), last_(0), used_(false)
    {
    }
    bool try_fire()
    {
        const unsigned long now = clock_.now();
        if (used_ && now - last_ < wait_) return false;
        used_ = true;
        last_ = now;
        return true;
    }

  private:
    Clock &clock_;
    unsigned long wait_;
    unsigned long last_;
    bool used_;
};

class FakeClock : public Clock
{
  public:
    FakeClock() : time(0)
    {
    }
    virtual unsigned long now()
    {
        return time;
    }
    unsigned long time;
};

void firing_waits()
{
    FakeClock clock;
    Cooldown gun(clock, 500);
    CHECK(gun.try_fire());
    clock.time = 499;
    CHECK(!gun.try_fire());
    clock.time = 500;
    CHECK(gun.try_fire());
}

void the_clock_may_wrap_around()
{
    FakeClock clock;
    Cooldown gun(clock, 500);
    clock.time = static_cast<unsigned long>(-100);
    CHECK(gun.try_fire());
    clock.time = static_cast<unsigned long>(-50); // 50 ms later, not yet wrapped
    CHECK(!gun.try_fire());
    clock.time = 399; // 499 ms later, past the wrap
    CHECK(!gun.try_fire());
    clock.time = 400;
    CHECK(gun.try_fire());
}

} // namespace

int main()
{
    firing_waits();
    the_clock_may_wrap_around();
    return cpptest::report();
}

#ifndef CMS_PP_EX_CLOCK_WINDOW_HPP
#define CMS_PP_EX_CLOCK_WINDOW_HPP

/* The window of the clock: the time of day, and the time since the program started. */

#include "clock.hpp"
#include "pp/window.hpp"

namespace wallclock
{

class ClockWindow : public pp::Window
{
  public:
    explicit ClockWindow(pp::Backend &backend) : pp::Window(backend), time_(0), up_(0)
    {
    }

    bool start()
    {
        if (!open("Clock", 134, 40)) {
            return false;
        }
        clock_.restart(backend().now());
        time_ = add(new pp::Label(36, 8, "--:--:--"));
        up_ = add(new pp::Label(12, 24, "up 0 s"));
        if (time_ == 0 || up_ == 0 || !tick.connect(*this, &ClockWindow::show)) {
            return false;
        }
        set_tick_interval(500);
        show();
        return true;
    }

  private:
    void show()
    {
        time_->set_text(Clock::time_text(backend().time_of_day()).c_str());
        up_->set_text(clock_.up_text(backend().now()).c_str());
    }

    Clock clock_;
    pp::Label *time_;
    pp::Label *up_;
};

} // namespace wallclock

#endif

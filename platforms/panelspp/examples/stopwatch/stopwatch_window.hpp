#ifndef CMS_PP_EX_STOPWATCH_WINDOW_HPP
#define CMS_PP_EX_STOPWATCH_WINDOW_HPP

/* The window of the stopwatch: it shows the model and turns clicks into calls on it. */

#include "pp/window.hpp"
#include "stopwatch.hpp"

namespace stopwatch
{

class StopwatchWindow : public pp::Window
{
  public:
    explicit StopwatchWindow(pp::Backend &backend) : pp::Window(backend), time_(0), start_(0)
    {
        for (int i = 0; i < Stopwatch::LAPS; ++i) {
            lap_labels_[i] = 0;
        }
    }

    /** Opens the window. Returns false when there is not enough memory. */
    bool start()
    {
        if (!open("Stopwatch", 168, 90)) {
            return false;
        }
        time_ = add(new pp::Label(52, 4, ""));
        start_ = add(new pp::Button(pp::Rect(4, 20, 52, 16), "Start"));
        pp::Button *lap = add(new pp::Button(pp::Rect(58, 20, 52, 16), "Lap"));
        pp::Button *reset = add(new pp::Button(pp::Rect(112, 20, 52, 16), "Reset"));

        for (int i = 0; i < Stopwatch::LAPS; ++i) {
            lap_labels_[i] = add(new pp::Label(20, 42 + i * 12, ""));
            if (lap_labels_[i] == 0) {
                return false;
            }
        }
        if (time_ == 0 || start_ == 0 || lap == 0 || reset == 0) {
            return false;
        }
        set_tick_interval(100);
        if (!start_->clicked.connect(*this, &StopwatchWindow::on_start) ||
            !lap->clicked.connect(*this, &StopwatchWindow::on_lap) ||
            !reset->clicked.connect(*this, &StopwatchWindow::on_reset) ||
            !tick.connect(*this, &StopwatchWindow::show_time)) {
            return false;
        }
        show_time();
        return true;
    }

  private:
    typedef pp::Text<pp::Label::CAPACITY> Line;

    static void append_time(Line &line, unsigned long ms)
    {
        line.append_number(static_cast<long>(ms / 60000u), 2);
        line.append(':');
        line.append_number(static_cast<long>(ms / 1000u % 60u), 2);
        line.append('.');
        line.append_number(static_cast<long>(ms / 100u % 10u));
    }

    void show_time()
    {
        Line line;

        append_time(line, watch_.elapsed(backend().now()));
        time_->set_text(line.c_str());
    }

    void show_laps()
    {
        for (int i = 0; i < Stopwatch::LAPS; ++i) {
            Line line;

            if (i < watch_.laps()) {
                line.append("Lap ");
                line.append_number(i + 1);
                line.append("  ");
                append_time(line, watch_.lap_time(i));
            }
            lap_labels_[i]->set_text(line.c_str());
        }
    }

    void on_start()
    {
        watch_.toggle(backend().now());
        start_->set_text(watch_.running() ? "Stop" : "Start");
        show_time();
    }

    void on_lap()
    {
        if (watch_.lap(backend().now())) {
            show_laps();
        }
    }

    void on_reset()
    {
        watch_.reset();
        start_->set_text("Start");
        show_time();
        show_laps();
    }

    Stopwatch watch_;
    pp::Label *time_;
    pp::Button *start_;
    pp::Label *lap_labels_[Stopwatch::LAPS];
};

} // namespace stopwatch

#endif

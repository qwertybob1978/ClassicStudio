#ifndef CMS_PP_EX_TRACKER_WINDOW_HPP
#define CMS_PP_EX_TRACKER_WINDOW_HPP

/*
 * The window of the Tracker. Keys: Space play or pause, S stop, N / B next or previous song, + / -
 * order, Left / Right channels, 1-9 0 mute, L the list of songs (Up, Down, Enter, Esc), < / >
 * volume. Mouse: a channel's head mutes it, a song in the list plays it.
 */

#include "pp/window.hpp"
#include "tracker_view.hpp"

namespace tracker
{

class TrackerWindow : public pp::Window
{
  public:
    enum { TOOLBAR = 22, WIDTH = 560, BUTTONS = 9 };

    TrackerWindow(pp::Backend &backend, TrackerEngine &engine)
        : pp::Window(backend), model_(engine), view_(0), play_(0), shown_state_(STOPPED),
          last_ticks_(0)
    {
    }

    bool start()
    {
        static const pp::Icon ICONS[BUTTONS] = {
            pp::ICON_PREVIOUS, pp::ICON_PLAY,      pp::ICON_STOP,
            pp::ICON_NEXT,     pp::ICON_PAGE_UP,   pp::ICON_PAGE_DOWN,
            pp::ICON_LEFT,     pp::ICON_RIGHT,     pp::ICON_DECK};
        static void (TrackerWindow::*const SLOTS[BUTTONS])() = {
            &TrackerWindow::previous,   &TrackerWindow::play,     &TrackerWindow::stop,
            &TrackerWindow::next,       &TrackerWindow::order_down, &TrackerWindow::order_up,
            &TrackerWindow::left,       &TrackerWindow::right,    &TrackerWindow::list};
        int screen_width = 0;
        int screen_height = 0;

        backend().screen_size(screen_width, screen_height);
        int height = screen_height - 12 - 16;

        if (height > 300) {
            height = 300;
        }
        if (!open("Tracker", WIDTH, height)) {
            return false;
        }
        model_.engine().attach();
        if (model_.engine().current() < 0 && model_.engine().count() > 0) {
            (void)model_.engine().load(0);
        }
        for (int i = 0; i < BUTTONS; ++i) {
            pp::IconButton *button = add(
                new pp::IconButton(pp::Rect(2 + i * 22 + (i / 4) * 4, 1, 20, 20), ICONS[i]));

            if (button == 0 || !button->clicked.connect(*this, SLOTS[i])) {
                return false;
            }
            if (i == 1) {
                play_ = button;
            }
        }
        view_ = add(new TrackerView(pp::Rect(0, TOOLBAR, WIDTH, height - TOOLBAR), model_));
        if (view_ == 0 || !tick.connect(*this, &TrackerWindow::follow)) {
            return false;
        }
        model_.listen();
        set_tick_interval(60);
        return true;
    }

    TrackerModel &model()
    {
        return model_;
    }

  protected:
    virtual void key_pressed(int code)
    {
        model_.key(code);
        changed();
    }

    virtual void mouse_pressed(int x, int y)
    {
        model_.click(x, y - TOOLBAR);
        changed();
    }

    virtual void resized(int width, int height)
    {
        model_.set_width(width);
        view_->set_bounds(pp::Rect(0, TOOLBAR, width, height > TOOLBAR ? height - TOOLBAR : 1));
        changed();
    }

  private:
    void act(Action action)
    {
        model_.act(action);
        changed();
    }
    void previous()
    {
        act(PREVIOUS);
    }
    void play()
    {
        act(PLAY);
    }
    void stop()
    {
        act(STOP);
    }
    void next()
    {
        act(NEXT);
    }
    void order_down()
    {
        act(ORDER_DOWN);
    }
    void order_up()
    {
        act(ORDER_UP);
    }
    void left()
    {
        act(CHANNELS_LEFT);
    }
    void right()
    {
        act(CHANNELS_RIGHT);
    }
    void list()
    {
        act(LIST);
    }

    void show_state()
    {
        shown_state_ = model_.engine().state();
        play_->set_icon(shown_state_ == PLAYING ? pp::ICON_PAUSE : pp::ICON_PLAY);
    }

    /* Something the user did: show it at once. */
    void changed()
    {
        model_.listen();
        show_state();
        view_->invalidate();
    }

    /* The song moves by itself: draw again when something in it did. */
    void follow()
    {
        Position now;
        unsigned long ticks = model_.engine().view(now);
        bool state = model_.engine().state() != shown_state_;

        if (ticks == last_ticks_ && !state) {
            return;
        }
        last_ticks_ = ticks;
        bool moved = model_.listen();

        if (state) {
            show_state();
        }
        if ((moved || state) && !model_.listing()) {
            view_->invalidate();
        }
    }

    TrackerModel model_;
    TrackerView *view_;
    pp::IconButton *play_;
    State shown_state_;
    unsigned long last_ticks_;
};

} // namespace tracker

#endif

#ifndef CMS_PP_EX_LINK_WINDOW_HPP
#define CMS_PP_EX_LINK_WINDOW_HPP

/* The window of RetroLink. Enter starts and stops; p chooses the port, s the speed. */

#include "pp/window.hpp"
#include "link_session.hpp"

namespace link
{

class LinkWindow : public pp::Window
{
  public:
    enum { WIDTH = 328, HEIGHT = 40 + LinkSession::LOG_LINES * 10 + 4, KEY_ENTER = 13 };

    LinkWindow(pp::Backend &backend, LinkSystem &system)
        : pp::Window(backend), session_(system), start_(0), port_(0), speed_(0), status_(0),
          shown_(0)
    {
        for (int i = 0; i < LinkSession::LOG_LINES; ++i) {
            log_[i] = 0;
        }
    }

    bool start()
    {
        if (!open("RetroLink", WIDTH, HEIGHT)) {
            return false;
        }
        start_ = add(new pp::IconButton(pp::Rect(4, 2, 24, 19), pp::ICON_PLAY));
        port_ = add(new pp::Button(pp::Rect(36, 4, 48, 15), "COM1"));
        speed_ = add(new pp::Button(pp::Rect(90, 4, 64, 15), "9600"));
        status_ = add(new pp::Label(6, 26, ""));
        for (int i = 0; i < LinkSession::LOG_LINES; ++i) {
            log_[i] = add(new pp::Label(6, 40 + i * 10, ""));
            if (log_[i] == 0) {
                return false;
            }
        }
        if (start_ == 0 || port_ == 0 || speed_ == 0 || status_ == 0 ||
            !start_->clicked.connect(*this, &LinkWindow::toggle) ||
            !port_->clicked.connect(*this, &LinkWindow::choose_port) ||
            !speed_->clicked.connect(*this, &LinkWindow::choose_speed) ||
            !tick.connect(*this, &LinkWindow::serve)) {
            return false;
        }
        show();
        return true;
    }

    LinkSession &session()
    {
        return session_;
    }

  protected:
    virtual void key_pressed(int code)
    {
        if (code == KEY_ENTER) {
            toggle();
        } else if (code == 'p') {
            choose_port();
        } else if (code == 's') {
            choose_speed();
        }
    }

  private:
    void toggle()
    {
        session_.toggle();
        /* Received bytes are taken up thirty times a second; a stopped link needs no ticks. */
        set_tick_interval(session_.running() ? 30 : 0);
        show();
    }
    void choose_port()
    {
        (void)session_.next_port();
        show();
    }
    void choose_speed()
    {
        (void)session_.next_speed();
        show();
    }
    void serve()
    {
        session_.serve();
        if (session_.changes() != shown_) {
            show();
        }
    }

    void show()
    {
        pp::Text<12> text("COM");

        shown_ = session_.changes();
        text.append_number(session_.port());
        port_->set_text(text.c_str());
        text.clear();
        text.append_number(static_cast<long>(session_.speed()));
        speed_->set_text(text.c_str());
        start_->set_icon(session_.running() ? pp::ICON_STOP : pp::ICON_PLAY);
        status_->set_text(session_.status());
        for (int i = 0; i < LinkSession::LOG_LINES; ++i) {
            log_[i]->set_text(session_.line(i).c_str());
        }
    }

    LinkSession session_;
    pp::IconButton *start_;
    pp::Button *port_;
    pp::Button *speed_;
    pp::Label *status_;
    pp::Label *log_[LinkSession::LOG_LINES];
    unsigned long shown_;
};

} // namespace link

#endif

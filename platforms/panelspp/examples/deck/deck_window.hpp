#ifndef CMS_PP_EX_DECK_WINDOW_HPP
#define CMS_PP_EX_DECK_WINDOW_HPP

/*
 * The window of Tune Deck. Keys: Enter or Space play the chosen song, P pause, S stop, N / B next or
 * previous, R repeat one, + / - volume, Left / Right order, Up / Down choose a song. Mouse: the bars
 * set position and volume; a click selects a song, a second click plays it.
 */

#include "deck_views.hpp"
#include "pp/window.hpp"

namespace deck
{

class DeckWindow : public pp::Window
{
  public:
    enum { KEY_UP = 0x148, KEY_LEFT = 0x14B, KEY_RIGHT = 0x14D, KEY_DOWN = 0x150, KEY_ENTER = 13 };
    enum { WIDTH = 320 };

    DeckWindow(pp::Backend &backend, MusicEngine &engine)
        : pp::Window(backend), model_(engine), display_(0), seek_(0), volume_(0), list_(0),
          width_(WIDTH), height_(0), last_order_(-1), last_state_(-1), frame_(0)
    {
    }

    bool start()
    {
        static const pp::Icon icons[] = { pp::ICON_PREVIOUS, pp::ICON_PLAY, pp::ICON_PAUSE,
                                          pp::ICON_STOP,     pp::ICON_NEXT, pp::ICON_REPEAT };
        static void (DeckWindow::*const actions[])() = {
            &DeckWindow::on_previous, &DeckWindow::on_play, &DeckWindow::on_pause,
            &DeckWindow::on_stop,     &DeckWindow::on_next, &DeckWindow::on_repeat
        };
        int screen_width = 0;
        int screen_height = 0;

        backend().screen_size(screen_width, screen_height);
        height_ = screen_height >= 340 ? 250 : 170;
        if (!open("Tune Deck", width_, height_)) {
            return false;
        }
        model_.start();
        display_ = add(new Display(pp::Rect(0, 0, width_, DISPLAY_H), model_));
        seek_ = add(new SeekBar(pp::Rect(0, SEEK_Y, width_, SEEK_H), model_));
        for (int i = 0; i < 6; ++i) {
            pp::IconButton *button =
                add(new pp::IconButton(pp::Rect(2 + i * 26, BUTTON_Y, 24, 20), icons[i]));

            if (button == 0 || !button->clicked.connect(*this, actions[i])) {
                return false;
            }
        }
        volume_ = add(new VolumeBar(pp::Rect(VOLUME_X, BUTTON_Y, 82, 20), model_));
        list_ = add(new SongList(pp::Rect(0, LIST_Y, width_, height_ - LIST_Y), model_));
        if (display_ == 0 || seek_ == 0 || volume_ == 0 || list_ == 0 ||
            !tick.connect(*this, &DeckWindow::on_tick)) {
            return false;
        }
        set_tick_interval(100);
        return true;
    }

    const DeckModel &model() const
    {
        return model_;
    }

  protected:
    virtual void key_pressed(int code)
    {
        MusicEngine &engine = model_.engine();

        switch (code) {
            case KEY_UP:
                model_.choose(-1);
                break;
            case KEY_DOWN:
                model_.choose(1);
                break;
            case KEY_ENTER:
            case ' ':
                model_.play_chosen();
                break;
            case 'p':
            case 'P':
                engine.pause();
                break;
            case 's':
            case 'S':
                engine.stop();
                break;
            case 'n':
            case 'N':
                engine.step(1);
                break;
            case 'b':
            case 'B':
                engine.step(-1);
                break;
            case 'r':
            case 'R':
                on_repeat();
                break;
            case '+':
            case '=':
                model_.louder(1);
                break;
            case '-':
                model_.louder(-1);
                break;
            case KEY_LEFT:
                engine.seek(model_.order() - 1);
                break;
            case KEY_RIGHT:
                engine.seek(model_.order() + 1);
                break;
            default:
                break;
        }
        show_all();
    }

    virtual void mouse_pressed(int x, int y)
    {
        MusicEngine &engine = model_.engine();

        if (y >= SEEK_Y && y < SEEK_Y + SEEK_H + 1 && engine.current() >= 0) {
            if (x < width_ - 54) {
                engine.seek(static_cast<int>(static_cast<long>(x) * engine.orders() / (width_ - 54)));
            }
        } else if (y >= BUTTON_Y && y < BUTTON_Y + 20 && x >= VOLUME_X + VolumeBar::STEPS_X &&
                   x < VOLUME_X + VolumeBar::STEPS_X + 64) {
            engine.set_volume(((x - VOLUME_X - VolumeBar::STEPS_X) / 8 + 1) * 8);
        } else if (y >= LIST_Y + 1) {
            model_.click_song(model_.list_top() + (y - LIST_Y - 1) / ITEM_H);
        }
        show_all();
    }

    virtual void resized(int width, int height)
    {
        width_ = width;
        height_ = height;
        display_->set_bounds(pp::Rect(0, 0, width, DISPLAY_H));
        seek_->set_bounds(pp::Rect(0, SEEK_Y, width, SEEK_H));
        list_->set_bounds(
            pp::Rect(0, LIST_Y, width, height > LIST_Y + 12 ? height - LIST_Y : 12));
        show_all();
    }

  private:
    /* Draws what changed. A slow machine: the reels and bars every other pass. */
    void on_tick()
    {
        MusicEngine &engine = model_.engine();
        bool another = model_.update();

        if (another) {
            show_all();
        } else {
            if (engine.state() != last_state_ || (engine.state() == PLAYING && ++frame_ % 2 == 0)) {
                display_->invalidate();
            }
            if (model_.order() != last_order_) {
                seek_->invalidate();
            }
        }
        last_order_ = model_.order();
        last_state_ = engine.state();
    }

    void show_all()
    {
        display_->invalidate();
        seek_->invalidate();
        volume_->invalidate();
        list_->invalidate();
    }

    void on_previous()
    {
        model_.engine().step(-1);
        show_all();
    }
    void on_play()
    {
        model_.play();
        show_all();
    }
    void on_pause()
    {
        model_.engine().pause();
        show_all();
    }
    void on_stop()
    {
        model_.engine().stop();
        show_all();
    }
    void on_next()
    {
        model_.engine().step(1);
        show_all();
    }
    void on_repeat()
    {
        model_.engine().set_repeat(!model_.engine().repeat());
        show_all();
    }

    DeckModel model_;
    Display *display_;
    SeekBar *seek_;
    VolumeBar *volume_;
    SongList *list_;
    int width_;
    int height_;
    int last_order_;
    int last_state_;
    int frame_;
};

} // namespace deck

#endif

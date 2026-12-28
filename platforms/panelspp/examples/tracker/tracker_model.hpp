#ifndef CMS_PP_EX_TRACKER_MODEL_HPP
#define CMS_PP_EX_TRACKER_MODEL_HPP

/* What the Tracker's window shows and what its keys, buttons and clicks do. */

#include "tracker_engine.hpp"

namespace tracker
{

/* The layout of the view, in pixels from its top left corner. */
enum {
    HEAD_Y = 10, /* under the status line */
    ROWS_Y = 34,
    ROW_H = 9,
    CHANNEL_W = 88,
    NUMBER_W = 24
};

enum Action {
    NOTHING,
    PREVIOUS,
    PLAY,
    STOP,
    NEXT,
    ORDER_DOWN,
    ORDER_UP,
    CHANNELS_LEFT,
    CHANNELS_RIGHT,
    LIST
};

class TrackerModel
{
  public:
    enum { KEY_UP = 0x148, KEY_DOWN = 0x150, KEY_LEFT = 0x14B, KEY_RIGHT = 0x14D, KEY_ENTER = 13,
           KEY_ESC = 27 };

    explicit TrackerModel(TrackerEngine &engine)
        : engine_(engine), width_(560), first_(0), chosen_(0), top_(0), listing_(false)
    {
    }

    TrackerEngine &engine()
    {
        return engine_;
    }
    const Position &position() const
    {
        return position_;
    }
    int first_channel() const
    {
        return first_;
    }
    bool listing() const
    {
        return listing_;
    }
    int chosen() const
    {
        return chosen_;
    }
    int top() const
    {
        return top_;
    }
    void set_width(int width)
    {
        width_ = width;
    }
    int channels_shown() const
    {
        int shown = (width_ - NUMBER_W) / CHANNEL_W;

        return shown < 1 ? 1 : shown > 8 ? 8 : shown;
    }

    /** Takes what is heard now; true when rows or meters moved. */
    bool listen()
    {
        Position now;

        (void)engine_.view(now);
        bool moved = !now.same(position_);

        position_ = now;
        if (engine_.current() >= 0 && first_ >= engine_.tracks()) {
            first_ = 0;
        }
        return moved;
    }

    /** Keeps the chosen song among the rows of the list that fit. */
    void scroll_list(int rows)
    {
        if (chosen_ < top_) {
            top_ = chosen_;
        }
        if (chosen_ >= top_ + rows) {
            top_ = chosen_ - rows + 1;
        }
    }

    void act(Action action)
    {
        switch (action) {
        case PREVIOUS:
            engine_.step(-1);
            break;
        case PLAY:
            if (engine_.state() == STOPPED) {
                engine_.play();
            } else {
                engine_.pause();
            }
            break;
        case STOP:
            engine_.stop();
            break;
        case NEXT:
            engine_.step(1);
            break;
        case ORDER_DOWN:
            engine_.seek(position_.order - 1);
            break;
        case ORDER_UP:
            engine_.seek(position_.order + 1);
            break;
        case CHANNELS_LEFT:
            if (first_ > 0) {
                --first_;
            }
            break;
        case CHANNELS_RIGHT:
            if (engine_.current() >= 0 && first_ + channels_shown() < engine_.tracks()) {
                ++first_;
            }
            break;
        case LIST:
            if (listing_) {
                listing_ = false;
            } else {
                listing_ = true;
                chosen_ = engine_.current() < 0 ? 0 : engine_.current();
                top_ = 0;
            }
            break;
        default:
            break;
        }
    }

    void key(int code)
    {
        if (listing_) {
            int count = engine_.count();

            if (code == KEY_UP && count != 0) {
                chosen_ = (chosen_ + count - 1) % count;
            } else if (code == KEY_DOWN && count != 0) {
                chosen_ = (chosen_ + 1) % count;
            } else if (code == KEY_ENTER) {
                play_chosen();
            } else if (code == KEY_ESC || code == 'l' || code == 'L') {
                listing_ = false;
            }
            return;
        }
        if (code == '<' || code == ',') {
            engine_.set_volume(engine_.volume() - 8);
        } else if (code == '>' || code == '.') {
            engine_.set_volume(engine_.volume() + 8);
        } else if (code >= '1' && code <= '9') {
            engine_.toggle_mute(code - '1');
        } else if (code == '0') {
            engine_.toggle_mute(9);
        } else {
            act(action_of(code));
        }
    }

    /** A click at a place of the view: a song of the list, or a channel's head. */
    void click(int x, int y)
    {
        if (listing_ && y >= HEAD_Y + 2) {
            int at = top_ + (y - HEAD_Y - 2) / ROW_H;

            if (at >= 0 && at < engine_.count()) {
                chosen_ = at;
                play_chosen();
            }
        } else if (y >= HEAD_Y && y < ROWS_Y && x >= NUMBER_W) {
            engine_.toggle_mute(first_ + (x - NUMBER_W) / CHANNEL_W);
        }
    }

  private:
    static Action action_of(int code)
    {
        switch (code) {
        case ' ':
            return PLAY;
        case 's':
        case 'S':
            return STOP;
        case 'n':
        case 'N':
            return NEXT;
        case 'b':
        case 'B':
            return PREVIOUS;
        case '+':
        case '=':
            return ORDER_UP;
        case '-':
            return ORDER_DOWN;
        case KEY_LEFT:
            return CHANNELS_LEFT;
        case KEY_RIGHT:
            return CHANNELS_RIGHT;
        case 'l':
        case 'L':
            return LIST;
        default:
            return NOTHING;
        }
    }

    void play_chosen()
    {
        listing_ = false;
        if (engine_.load(chosen_)) {
            engine_.play();
        }
    }

    TrackerEngine &engine_;
    Position position_;
    int width_;
    int first_;
    int chosen_;
    int top_;
    bool listing_;
};

} // namespace tracker

#endif

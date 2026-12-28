#ifndef CMS_PP_EX_TRACKER_VIEW_HPP
#define CMS_PP_EX_TRACKER_VIEW_HPP

/* The picture of the Tracker: a status line, then the channels of the pattern or the list of songs. */

#include "pp/widget.hpp"
#include "tracker_model.hpp"

namespace tracker
{

class TrackerView : public pp::Canvas
{
  public:
    TrackerView(const pp::Rect &bounds, TrackerModel &model) : pp::Canvas(bounds), model_(model)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        colours(painter.mono());
        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), back_);
        status(painter);
        if (model_.listing()) {
            list(painter);
        } else if (model_.engine().current() < 0) {
            const char *message = model_.engine().message();

            painter.text(8, ROWS_Y,
                         message[0] != '\0' ? message : "No song loaded. L lists them.", ink_);
        } else {
            heads(painter);
            rows(painter);
        }
    }

  private:
    void colours(bool mono)
    {
        if (mono) {
            back_ = pp::INK_FACE;
            ink_ = dim_ = bar_ = pp::INK_TEXT;
            bar_ink_ = pp::INK_FACE;
        } else {
            back_ = pp::BLACK;
            ink_ = pp::SILVER;
            dim_ = pp::TEAL;
            bar_ = pp::NAVY;
            bar_ink_ = pp::WHITE;
        }
    }

    static void append_hex(pp::Text<127> &line, int value)
    {
        line.append("0123456789ABCDEF"[(value >> 4) & 15]);
        line.append("0123456789ABCDEF"[value & 15]);
    }

    void status(pp::Painter &painter)
    {
        TrackerEngine &engine = model_.engine();
        const Position &at = model_.position();
        pp::Text<127> line(engine.message());

        if (line.empty()) {
            unsigned long seconds = engine.seconds();

            line.append("ORD ");
            append_hex(line, at.order);
            line.append('/');
            append_hex(line, engine.current() >= 0 ? engine.orders() : 0);
            line.append(" PAT ");
            append_hex(line, at.pattern);
            line.append(" ROW ");
            append_hex(line, at.row);
            line.append(" SPD ");
            append_hex(line, at.speed);
            line.append(' ');
            line.append_number(static_cast<long>(seconds / 60));
            line.append(':');
            line.append_number(static_cast<long>(seconds % 60), 2);
            line.append(' ');
            line.append(engine.state() == PAUSED ? "PAUSED" : engine.device());
        }
        painter.text(2, 1, line.c_str(), ink_);
    }

    void list(pp::Painter &painter)
    {
        TrackerEngine &engine = model_.engine();
        int fit = (painter.height() - HEAD_Y - 2) / ROW_H;

        model_.scroll_list(fit);
        for (int i = 0; i < fit && model_.top() + i < engine.count(); ++i) {
            int y = HEAD_Y + 2 + i * ROW_H;
            int at = model_.top() + i;
            int colour = at == model_.chosen() ? bar_ink_ : ink_;

            if (at == model_.chosen()) {
                painter.fill(pp::Rect(0, y, painter.width(), ROW_H), bar_);
            }
            painter.text(8, y, at == engine.current() ? ">" : " ", colour);
            painter.text(24, y, engine.title(at), colour);
        }
        if (engine.count() == 0) {
            painter.text(8, HEAD_Y + 2, engine.message(), ink_);
        }
    }

    bool shown(int column) const
    {
        return column < model_.channels_shown() &&
               model_.first_channel() + column < model_.engine().tracks();
    }

    void heads(pp::Painter &painter)
    {
        TrackerEngine &engine = model_.engine();
        const Position &at = model_.position();
        const int full = CHANNEL_W - 10;

        for (int i = 0; shown(i); ++i) {
            int channel = model_.first_channel() + i;
            int x = NUMBER_W + i * CHANNEL_W;
            int length = (at.level[channel] * full) / 64;
            pp::Text<15> name;
            pp::Text<7> short_name(at.muted[channel] ? "(muted)" : engine.track_name(channel));

            name.append_right(channel + 1, 2);
            name.append(' ');
            name.append(short_name.c_str());
            painter.text(x + 2, HEAD_Y + 2, name.c_str(), dim_);
            /* The meter: a frame, filled with green, then yellow, then red. */
            painter.fill(pp::Rect(x + 2, HEAD_Y + 12, CHANNEL_W - 6, 10), dim_);
            painter.fill(pp::Rect(x + 3, HEAD_Y + 13, CHANNEL_W - 8, 8), back_);
            if (length > full) {
                length = full;
            }
            if (painter.mono()) {
                for (int k = 0; k + 3 <= length; k += 4) {
                    painter.fill(pp::Rect(x + 4 + k, HEAD_Y + 14, 3, 6), ink_);
                }
            } else {
                int green = full * 6 / 10;
                int yellow = full * 85 / 100;

                painter.fill(pp::Rect(x + 4, HEAD_Y + 14, length < green ? length : green, 6),
                             pp::LIME);
                if (length > green) {
                    painter.fill(pp::Rect(x + 4 + green, HEAD_Y + 14,
                                          (length < yellow ? length : yellow) - green, 6),
                                 pp::YELLOW);
                }
                if (length > yellow) {
                    painter.fill(pp::Rect(x + 4 + yellow, HEAD_Y + 14, length - yellow, 6),
                                 pp::RED);
                }
            }
        }
    }

    void rows(pp::Painter &painter)
    {
        TrackerEngine &engine = model_.engine();
        const Position &at = model_.position();
        const bool mono = painter.mono();
        int fit = (painter.height() - ROWS_Y) / ROW_H;

        for (int i = 0; i < fit; ++i) {
            int row = at.row - fit / 2 + i;
            int y = ROWS_Y + i * ROW_H;
            bool current = i == fit / 2;
            int colour = current ? bar_ink_ : !mono && (row & 3) == 0 ? pp::WHITE : ink_;

            if (current) {
                painter.fill(pp::Rect(0, y, painter.width(), ROW_H), bar_);
            }
            if (row < 0 || row >= engine.rows(at.pattern)) {
                continue;
            }
            pp::Text<127> line;

            append_hex(line, row);
            line.append(' ');
            for (int k = 0; shown(k); ++k) {
                char cell[CELL + 1];

                engine.cell(at.pattern, row, model_.first_channel() + k, cell);
                line.append_left(cell, CELL + 1);
            }
            painter.text(2, y, line.c_str(), colour);
        }
        for (int i = 0; shown(i); ++i) {
            painter.fill(pp::Rect(NUMBER_W - 2 + i * CHANNEL_W, HEAD_Y, 1,
                                  painter.height() - HEAD_Y),
                         dim_);
        }
    }

    TrackerModel &model_;
    int back_;
    int ink_;
    int dim_;
    int bar_;
    int bar_ink_;
};

} // namespace tracker

#endif

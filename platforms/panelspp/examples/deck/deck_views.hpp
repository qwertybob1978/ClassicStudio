#ifndef CMS_PP_EX_DECK_VIEWS_HPP
#define CMS_PP_EX_DECK_VIEWS_HPP

/* The drawn parts of Tune Deck: the deck's display, the position, the volume and the songs. */

#include "deck_model.hpp"
#include "pp/text.hpp"
#include "pp/widget.hpp"

namespace deck
{

enum { DISPLAY_H = 56, SEEK_Y = 58, SEEK_H = 9, BUTTON_Y = 69, LIST_Y = 92, ITEM_H = 10 };
enum { VOLUME_X = 172 };

/** The tape deck: two reels, the time, a spectrum and the song's name. */
class Display : public pp::Canvas
{
  public:
    Display(const pp::Rect &bounds, const DeckModel &model) : pp::Canvas(bounds), model_(model)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        bool mono = painter.mono();
        int back = mono ? pp::INK_TEXT : pp::BLACK;
        int ink = mono ? pp::INK_FACE : pp::LIME;
        int soft = mono ? pp::INK_FACE : pp::AQUA;
        int spectrum = painter.width() - DeckModel::BARS * 6 - 4;
        MusicEngine &engine = model_.engine();
        unsigned long seconds = model_.seconds();

        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), back);
        reel(painter, 18, 21, model_.turn(), soft);
        reel(painter, 52, 21, (model_.turn() + 2) % DeckModel::TURNS, soft);
        painter.line(18, 36, 52, 36, soft); /* the tape */

        digit(painter, 76, 8, static_cast<int>(seconds / 600 % 6), ink);
        digit(painter, 92, 8, static_cast<int>(seconds / 60 % 10), ink);
        painter.fill(pp::Rect(108, 14, 2, 3), ink);
        painter.fill(pp::Rect(108, 22, 2, 3), ink);
        digit(painter, 114, 8, static_cast<int>(seconds / 10 % 6), ink);
        digit(painter, 130, 8, static_cast<int>(seconds % 10), ink);
        painter.text(76, 33,
                     engine.state() == PLAYING  ? "PLAY"
                     : engine.state() == PAUSED ? "PAUSE"
                                                : "STOP",
                     soft);
        if (engine.repeat()) {
            painter.text(122, 33, "REP", soft);
        }

        for (int i = 0; i < DeckModel::BARS && spectrum > 150; ++i) {
            int height = model_.bar(i) / 2; /* 0..64 -> 0..32 */

            for (int k = 0; k < height; k += 3) {
                painter.fill(pp::Rect(spectrum + i * 6, 34 - k, 5, 2), mono     ? ink
                                                                       : k > 24 ? pp::RED
                                                                       : k > 17 ? pp::YELLOW
                                                                                : pp::LIME);
            }
            painter.fill(pp::Rect(spectrum + i * 6, 37, 5, 1), soft);
        }
        painter.text(4, 46, tape_label(engine).c_str(), ink);
    }

    static pp::Text<63> tape_label(MusicEngine &engine)
    {
        pp::Text<63> text;

        if (engine.message()[0] != '\0') {
            text.assign(engine.message());
        } else if (engine.current() >= 0) {
            text.append_number(engine.current() + 1);
            text.append(". ");
            text.append(engine.title(engine.current()));
        } else {
            text.assign("No tape in the deck");
        }
        return text;
    }

  private:
    /* The deck's digits: seven segments, a bit each: top, upper right, lower right, bottom, lower
     * left, upper left, middle. */
    static void digit(pp::Painter &painter, int x, int y, int value, int ink)
    {
        static const unsigned char segments[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66,
                                                   0x6D, 0x7D, 0x07, 0x7F, 0x6F};
        unsigned char lit = segments[value % 10];

        if ((lit & 0x01) != 0) {
            painter.fill(pp::Rect(x + 2, y, 8, 2), ink);
        }
        if ((lit & 0x02) != 0) {
            painter.fill(pp::Rect(x + 10, y + 2, 2, 8), ink);
        }
        if ((lit & 0x04) != 0) {
            painter.fill(pp::Rect(x + 10, y + 12, 2, 8), ink);
        }
        if ((lit & 0x08) != 0) {
            painter.fill(pp::Rect(x + 2, y + 20, 8, 2), ink);
        }
        if ((lit & 0x10) != 0) {
            painter.fill(pp::Rect(x, y + 12, 2, 8), ink);
        }
        if ((lit & 0x20) != 0) {
            painter.fill(pp::Rect(x, y + 2, 2, 8), ink);
        }
        if ((lit & 0x40) != 0) {
            painter.fill(pp::Rect(x + 2, y + 10, 8, 2), ink);
        }
    }

    static void reel(pp::Painter &painter, int x, int y, int step, int ink)
    {
        /* Three spokes, twelve positions of a turn. */
        static const signed char dx[DeckModel::TURNS] = {0, 6,  10,  12,  10,  6,
                                                         0, -6, -10, -12, -10, -6};

        painter.circle(x, y, 14, ink);
        painter.circle(x, y, 4, ink);
        for (int k = 0; k < 3; ++k) {
            int at = (step + k * 4) % DeckModel::TURNS;
            int side = dx[(at + 9) % DeckModel::TURNS];

            painter.line(x + dx[at] * 4 / 12, y + side * 4 / 12, x + dx[at], y + side, ink);
        }
    }

    const DeckModel &model_;
};

/** The position in the song's order list, with a knob and its number. */
class SeekBar : public pp::Canvas
{
  public:
    SeekBar(const pp::Rect &bounds, const DeckModel &model) : pp::Canvas(bounds), model_(model)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        MusicEngine &engine = model_.engine();
        int orders = engine.current() >= 0 ? engine.orders() : 1;
        int width = painter.width() - 56; /* the bar; the order's number follows it */
        int position = static_cast<int>(static_cast<long>(width - 10) * model_.order() /
                                        (orders > 1 ? orders - 1 : 1));
        pp::Text<23> text;

        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::INK_FACE);
        painter.fill(pp::Rect(2, 1, width, SEEK_H - 2), pp::INK_TEXT);
        painter.fill(pp::Rect(3, 2, width - 2, SEEK_H - 4), pp::INK_FACE);
        painter.fill(pp::Rect(3, 2, position + 4, SEEK_H - 4),
                     painter.mono() ? pp::INK_TEXT : pp::NAVY);
        painter.fill(pp::Rect(3 + position, 0, 8, SEEK_H), pp::INK_TEXT);
        text.append_number(model_.order() + 1);
        text.append('/');
        text.append_number(orders);
        painter.text(width + 6, 0, text.c_str(), pp::INK_TEXT);
    }

  private:
    const DeckModel &model_;
};

/** A loudspeaker and eight steps of loudness. */
class VolumeBar : public pp::Canvas
{
  public:
    enum { STEPS_X = 18 };

    VolumeBar(const pp::Rect &bounds, const DeckModel &model) : pp::Canvas(bounds), model_(model)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        int lit = model_.engine().volume() / 8;

        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::INK_FACE);
        painter.icon(0, 4, pp::ICON_VOLUME, 12, pp::INK_TEXT);
        for (int i = 0; i < 8; ++i) {
            int height = 4 + i * 2;
            int x = STEPS_X + i * 8;

            painter.fill(pp::Rect(x, 19 - height, 6, height), pp::INK_TEXT);
            if (i >= lit) {
                painter.fill(pp::Rect(x + 1, 20 - height, 4, height - 2), pp::INK_FACE);
            }
        }
    }

  private:
    const DeckModel &model_;
};

/** The songs, the chosen one highlighted and the playing one marked. */
class SongList : public pp::Canvas
{
  public:
    SongList(const pp::Rect &bounds, DeckModel &model) : pp::Canvas(bounds), model_(model)
    {
    }

    static int rows_in(int height)
    {
        int rows = (height - 2) / ITEM_H;

        return rows < 1 ? 1 : rows;
    }

    virtual void paint(pp::Painter &painter)
    {
        int back = painter.mono() ? pp::INK_FACE : pp::WHITE;
        int bar = painter.mono() ? pp::INK_TEXT : pp::NAVY;
        int bar_ink = painter.mono() ? back : pp::WHITE;
        MusicEngine &engine = model_.engine();
        int count = engine.count();
        int rows = rows_in(painter.height());

        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::INK_TEXT);
        painter.fill(pp::Rect(1, 1, painter.width() - 2, painter.height() - 2), back);
        model_.keep_in_view(rows);
        for (int i = 0; i < rows && model_.list_top() + i < count; ++i) {
            int at = model_.list_top() + i;
            int y = 2 + i * ITEM_H;
            pp::Text<63> text;

            if (at == model_.chosen()) {
                painter.fill(pp::Rect(2, y - 1, painter.width() - 8, ITEM_H), bar);
            }
            text.append(at == engine.current() ? '>' : ' ');
            text.append_right(at + 1, 2);
            text.append(' ');
            text.append(engine.title(at));
            painter.text(4, y, text.c_str(), at == model_.chosen() ? bar_ink : pp::INK_TEXT);
        }
        if (count > rows) { /* where in the list the window is */
            int length = (painter.height() - 2) * rows / count;
            int from = (painter.height() - 2 - length) * model_.list_top() / (count - rows);

            painter.fill(pp::Rect(painter.width() - 5, 1 + from, 4, length), pp::INK_TEXT);
        }
    }

  private:
    DeckModel &model_;
};

} // namespace deck

#endif

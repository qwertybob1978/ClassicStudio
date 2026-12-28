#ifndef CMS_PP_EX_GRID_HPP
#define CMS_PP_EX_GRID_HPP

/* The grid: column and row headers, the cells and the frame of the current one. */

#include <string.h>

#include "pp/widget.hpp"
#include "sheet_editor.hpp"

namespace spreadsheet
{

class Grid : public pp::Canvas
{
  public:
    Grid(const pp::Rect &bounds, const SheetEditor &editor) : pp::Canvas(bounds), editor_(editor)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        int line = painter.mono() ? pp::BLACK : pp::SILVER;
        int negative = painter.mono() ? pp::BLACK : pp::MAROON;
        int rows = (painter.height() - ROW_H + ROW_H - 1) / ROW_H;
        Area marked = editor_.selection();
        char cell[SS_MAX_INPUT + 1];
        int x = HEAD_W;

        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::WHITE);
        header(painter, 0, 0, HEAD_W, "", false);
        for (int c = editor_.left(); c < SS_COLS && x < painter.width(); ++c) {
            char name[2] = {static_cast<char>('A' + c), '\0'};
            int w = SheetEditor::column_pixels(c);

            header(painter, x, 0, w, name, c >= marked.first_column && c <= marked.last_column);
            x += w;
        }
        for (int r = editor_.top(); r < SS_ROWS && r < editor_.top() + rows; ++r) {
            int y = ROW_H + (r - editor_.top()) * ROW_H;
            pp::Text<7> number;

            number.append_number(r + 1);
            header(painter, 0, y, HEAD_W, number.c_str(),
                   r >= marked.first_row && r <= marked.last_row);
            x = HEAD_W;
            for (int c = editor_.left(); c < SS_COLS && x < painter.width(); ++c) {
                int w = SheetEditor::column_pixels(c);
                bool inside = c >= marked.first_column && c <= marked.last_column &&
                              r >= marked.first_row && r <= marked.last_row;
                bool current = c == editor_.column() && r == editor_.row();
                int ink = pp::BLACK;

                if (inside && !current) {
                    painter.fill(pp::Rect(x, y, w, ROW_H), pp::INK_SELECT);
                    ink = pp::INK_SELECT_TEXT;
                }
                painter.fill(pp::Rect(x, y + ROW_H - 1, w, 1), line);
                painter.fill(pp::Rect(x + w - 1, y, 1, ROW_H), line);
                if (ss_kind(c, r) != SS_EMPTY) {
                    int right = ss_display(c, r, cell, ss_col_width(c));
                    int pixels = static_cast<int>(strlen(cell)) * 8;

                    if (ink == pp::BLACK && ss_kind(c, r) != SS_TEXT && ss_value(c, r) < 0) {
                        ink = negative;
                    }
                    painter.boxed_text(
                        pp::Rect(right && pixels < w - 3 ? x + w - 2 - pixels : x + 2, y + 2, w - 3,
                                 ROW_H - 2),
                        cell, ink);
                }
                if (current) { /* the frame of the cell */
                    painter.fill(pp::Rect(x - 1, y - 1, w + 1, 2), pp::BLACK);
                    painter.fill(pp::Rect(x - 1, y + ROW_H - 2, w + 1, 2), pp::BLACK);
                    painter.fill(pp::Rect(x - 1, y - 1, 2, ROW_H + 1), pp::BLACK);
                    painter.fill(pp::Rect(x + w - 2, y - 1, 2, ROW_H + 1), pp::BLACK);
                }
                x += w;
            }
        }
    }

  private:
    static void header(pp::Painter &painter, int x, int y, int w, const char *text, bool marked)
    {
        painter.fill(pp::Rect(x, y, w, ROW_H), marked ? pp::INK_SELECT : pp::INK_FACE);
        if (!marked) {
            painter.fill(pp::Rect(x, y, w, 1), pp::INK_LIGHT);
            painter.fill(pp::Rect(x, y, 1, ROW_H), pp::INK_LIGHT);
        }
        painter.fill(pp::Rect(x, y + ROW_H - 1, w, 1), pp::INK_SHADOW);
        painter.fill(pp::Rect(x + w - 1, y, 1, ROW_H), pp::INK_SHADOW);
        painter.boxed_text(
            pp::Rect(x + (w - static_cast<int>(strlen(text)) * 8) / 2, y + 2, w, ROW_H - 2), text,
            marked ? pp::INK_SELECT_TEXT : pp::INK_TEXT);
    }

    const SheetEditor &editor_;
};

} // namespace spreadsheet

#endif

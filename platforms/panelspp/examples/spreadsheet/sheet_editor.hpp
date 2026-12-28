#ifndef CMS_PP_EX_SHEET_EDITOR_HPP
#define CMS_PP_EX_SHEET_EDITOR_HPP

/*
 * The model of the spreadsheet window: the selected cells, what is shown, the entry line and the
 * commands. The cells themselves and the formulas are the engine's.
 */

#include "engine.h"
#include "pp/text.hpp"

namespace spreadsheet
{

/* The measures of the grid in pixels. */
enum { ROW_H = 12, HEAD_W = 28, BAR_Y = 23, GRID_Y = 37 };

/** What the editor needs from the program around it. */
class SheetHost
{
  public:
    virtual ~SheetHost()
    {
    }
    virtual void message(const char *text) = 0;
    /* Around every use of a file: DOS is not re-entrant. */
    virtual void begin_file() = 0;
    virtual void end_file() = 0;
};

typedef pp::Text<SS_MAX_INPUT> Entry;

struct Area {
    int first_column;
    int first_row;
    int last_column;
    int last_row;
};

class SheetEditor
{
  public:
    enum Mode { GRID, ENTRY, SAVE, OPEN };

    explicit SheetEditor(SheetHost &host)
        : host_(host), column_(0), row_(0), mark_column_(0), mark_row_(0), left_(0), top_(0),
          width_(0), height_(0), mode_(GRID), file_name_("SHEET.SHT"), has_copy_(false)
    {
        copy_.first_column = copy_.first_row = copy_.last_column = copy_.last_row = 0;
    }

    /** An example sheet: a small bill. */
    void start()
    {
        static const char *const cells[] = {
            "A1", "Item",   "B1", "Count",  "C1", "Price",       "D1", "Total",  "A2", "Disks",
            "B2", "10",     "C2", "0.50",   "D2", "=B2*C2",      "A3", "Paper",  "B3", "3",
            "C3", "4.25",   "D3", "=B3*C3", "A4", "Ribbon",      "B4", "2",      "C4", "7.95",
            "D4", "=B4*C4", "A6", "Sum",    "D6", "=SUM(D2:D4)", "A7", "Budget", "D7", "30",
            "A8", "Left",   "D8", "=D7-D6", 0};
        int column;
        int row;

        ss_init();
        for (int i = 0; cells[i] != 0; i += 2) {
            if (ss_parse_ref(cells[i], &column, &row)) {
                (void)ss_set(column, row, cells[i + 1]);
            }
        }
        for (row = 1; row < 8; ++row) {
            ss_set_format(2, row, 2);
            ss_set_format(3, row, 2);
        }
        ss_recalc();
    }

    int column() const
    {
        return column_;
    }
    int row() const
    {
        return row_;
    }
    int left() const
    {
        return left_;
    }
    int top() const
    {
        return top_;
    }
    Mode mode() const
    {
        return mode_;
    }
    const char *entry() const
    {
        return entry_.c_str();
    }
    const char *file_name() const
    {
        return file_name_.c_str();
    }
    Area selection() const
    {
        Area area;

        area.first_column = low(column_, mark_column_);
        area.last_column = high(column_, mark_column_);
        area.first_row = low(row_, mark_row_);
        area.last_row = high(row_, mark_row_);
        return area;
    }
    static int column_pixels(int column)
    {
        return ss_col_width(column) * 8 + 4;
    }

    /** The window's client area is this large. */
    void set_view(int width, int height)
    {
        width_ = width;
        height_ = height;
        follow();
    }

    int visible_rows() const
    {
        return high(1, (height_ - GRID_Y) / ROW_H - 1);
    }

    void move_to(int column, int row, bool extend)
    {
        column_ = high(0, low(SS_COLS - 1, column));
        row_ = high(0, low(SS_ROWS - 1, row));
        if (!extend) {
            mark_column_ = column_;
            mark_row_ = row_;
        }
        follow();
    }
    void move_by(int columns, int rows)
    {
        move_to(column_ + columns, row_ + rows, false);
    }
    /** The other corner of the selection, without scrolling: false when it is there already. */
    bool mark(int column, int row)
    {
        if (column == mark_column_ && row == mark_row_) {
            return false;
        }
        mark_column_ = column;
        mark_row_ = row;
        return true;
    }
    void select_column(int column)
    {
        move_to(column, 0, false);
        mark_row_ = SS_ROWS - 1;
    }
    void select_row(int row)
    {
        move_to(0, row, false);
        mark_column_ = SS_COLS - 1;
    }
    /** One cell selected, and this is it. */
    bool alone_on(int column, int row) const
    {
        return column == column_ && row == row_ && column_ == mark_column_ && row_ == mark_row_;
    }

    /** The column under x, with its right edge; -1 on the row headers. */
    int column_at(int x, int &edge) const
    {
        int at = HEAD_W;

        if (x < HEAD_W) {
            return -1;
        }
        for (int c = left_; c < SS_COLS; ++c) {
            at += column_pixels(c);
            if (x < at + 3) {
                edge = at;
                return c;
            }
        }
        edge = at;
        return SS_COLS - 1;
    }

    /* The entry line. */
    void begin(Mode what, const char *text)
    {
        mode_ = what;
        entry_.assign(text);
    }
    void edit()
    {
        char text[SS_MAX_INPUT + 1];

        (void)ss_source(column_, row_, text, sizeof text);
        begin(ENTRY, text);
    }
    void type(char character)
    {
        entry_.append(character);
    }
    void rub_out()
    {
        entry_.truncate(entry_.length() - 1);
    }
    void finish(bool accept)
    {
        Mode what = mode_;

        mode_ = GRID;
        if (!accept) {
            return;
        }
        if (what == ENTRY) {
            set_cell(column_, row_, entry_.c_str());
        } else if (!entry_.empty()) {
            file_name_.assign(entry_.c_str());
            use_file(what == SAVE);
        }
    }

    /** The name of the cell, or what the entry line is for. */
    pp::Text<23> bar_name() const
    {
        pp::Text<23> name;

        if (mode_ == SAVE) {
            name.assign("Save");
        } else if (mode_ == OPEN) {
            name.assign("Open");
        } else {
            char cell[8];

            ss_cell_name(column_, row_, cell);
            name.assign(cell);
        }
        return name;
    }

    /** The formula bar: the cell's source, or the entry with its cursor. */
    pp::Text<SS_MAX_INPUT + 1> bar_text() const
    {
        pp::Text<SS_MAX_INPUT + 1> text;

        if (mode_ == GRID) {
            char source[SS_MAX_INPUT + 1];

            (void)ss_source(column_, row_, source, sizeof source);
            text.assign(source);
        } else {
            int room = width_ / 8 - 16;
            int skip = entry_.length() > room && room > 0 ? entry_.length() - room : 0;

            /* The end of a long entry is what is being typed. */
            text.assign(entry_.c_str() + skip);
            text.append('_');
        }
        return text;
    }

    /* Commands. */
    void clear_all()
    {
        ss_clear_all();
        ss_recalc();
        move_to(0, 0, false);
    }
    void copy()
    {
        copy_ = selection();
        has_copy_ = true;
    }
    void paste()
    {
        if (!has_copy_) {
            host_.message("Copy something first.");
            return;
        }
        /* Away from the source, so an overlapping paste reads cells before it writes over them. */
        bool backwards_c = column_ > copy_.first_column;
        bool backwards_r = row_ > copy_.first_row;

        for (int i = 0; i <= copy_.last_column - copy_.first_column; ++i) {
            for (int j = 0; j <= copy_.last_row - copy_.first_row; ++j) {
                int c = backwards_c ? copy_.last_column - i : copy_.first_column + i;
                int r = backwards_r ? copy_.last_row - j : copy_.first_row + j;
                int to_c = column_ + c - copy_.first_column;
                int to_r = row_ + r - copy_.first_row;

                if (to_c < SS_COLS && to_r < SS_ROWS) {
                    (void)ss_copy(c, r, to_c, to_r);
                }
            }
        }
        ss_recalc();
    }
    void clear_selection()
    {
        Area area = selection();

        for (int c = area.first_column; c <= area.last_column; ++c) {
            for (int r = area.first_row; r <= area.last_row; ++r) {
                ss_clear(c, r);
            }
        }
        ss_recalc();
    }
    /* =SUM() of the selected cells below each column; of the numbers above for a single empty cell.
     */
    void sum()
    {
        Area area = selection();

        if (column_ == mark_column_ && row_ == mark_row_) {
            int first = row_;

            while (first > 0 && is_number(column_, first - 1)) {
                --first;
            }
            if (first == row_) {
                host_.message("Select the cells to add up.");
                return;
            }
            set_sum(column_, row_, first, row_ - 1);
            return;
        }
        if (area.last_row + 1 >= SS_ROWS) {
            return;
        }
        for (int c = area.first_column; c <= area.last_column; ++c) {
            bool numbers = false;

            for (int r = area.first_row; r <= area.last_row; ++r) {
                if (is_number(c, r)) {
                    numbers = true;
                }
            }
            if (numbers) { /* a column of names gets no total */
                set_sum(c, area.last_row + 1, area.first_row, area.last_row);
            }
        }
    }

  private:
    static int low(int a, int b)
    {
        return a < b ? a : b;
    }
    static int high(int a, int b)
    {
        return a > b ? a : b;
    }
    static bool is_number(int column, int row)
    {
        return ss_kind(column, row) == SS_NUMBER || ss_kind(column, row) == SS_FORMULA;
    }

    bool column_shown(int column) const
    {
        int x = HEAD_W;

        for (int i = left_; i <= column; ++i) {
            x += column_pixels(i);
        }
        return x <= width_;
    }
    /* Scrolls so that the cell can be seen. */
    void follow()
    {
        if (column_ < left_) {
            left_ = column_;
        }
        while (left_ < column_ && !column_shown(column_)) {
            ++left_;
        }
        if (row_ < top_) {
            top_ = row_;
        }
        if (row_ >= top_ + visible_rows()) {
            top_ = row_ - visible_rows() + 1;
        }
    }

    void set_cell(int column, int row, const char *input)
    {
        if (ss_set(column, row, input) == -2) {
            host_.message("The sheet is full.");
        }
        ss_recalc();
    }
    void set_sum(int column, int row, int first, int last)
    {
        char from[8];
        char to[8];
        pp::Text<23> formula("=SUM(");

        ss_cell_name(column, first, from);
        ss_cell_name(column, last, to);
        formula.append(from);
        formula.append(':');
        formula.append(to);
        formula.append(')');
        set_cell(column, row, formula.c_str());
    }

    void use_file(bool write)
    {
        bool done = false;

        host_.begin_file();
        ss_file file = ss_fopen(file_name_.c_str(), write ? 1 : 0);

        if (ss_fvalid(file)) {
            done = write ? ss_save(file) == 0 : ss_load(file) >= 0;
            if (ss_fclose(file) != 0 && write) {
                done = false;
            }
        }
        host_.end_file();
        ss_recalc();
        if (!done) {
            host_.message(write ? "The sheet could not be saved."
                                : "That is not a sheet that can be read.");
        }
    }

    SheetHost &host_;
    int column_;
    int row_;
    int mark_column_; /* the other corner of the selection */
    int mark_row_;
    int left_; /* first column and row shown */
    int top_;
    int width_;
    int height_;
    Mode mode_;
    Entry entry_;
    pp::Text<63> file_name_;
    Area copy_;
    bool has_copy_;
};

} // namespace spreadsheet

#endif

#ifndef CMS_PP_EX_SHEET_WINDOW_HPP
#define CMS_PP_EX_SHEET_WINDOW_HPP

/*
 * The spreadsheet window. Mouse: click selects a cell, dragging selects a range, dragging the right
 * edge of a column header sets its width, a second click edits. Keys: arrows, PgUp, PgDn and Home
 * move; typing or Enter starts an entry, F2 edits, Esc gives up; Del clears; Ctrl+C and Ctrl+V copy
 * and paste; Ctrl+S saves and Ctrl+O opens.
 *
 * The shell draws the grid from the sheet, so the sheet changes only under the drawing lock.
 */

#include "grid.hpp"
#include "pp/window.hpp"

namespace spreadsheet
{

class SheetWindow : public pp::Window
{
  public:
    enum {
        KEY_BACKSPACE = 8,
        KEY_TAB = 9,
        KEY_ENTER = 13,
        KEY_ESCAPE = 27,
        KEY_CTRL_C = 3,
        KEY_CTRL_O = 15,
        KEY_CTRL_S = 19,
        KEY_CTRL_V = 22,
        KEY_F2 = 0x13C,
        KEY_HOME = 0x147,
        KEY_UP = 0x148,
        KEY_PAGE_UP = 0x149,
        KEY_LEFT = 0x14B,
        KEY_RIGHT = 0x14D,
        KEY_DOWN = 0x150,
        KEY_PAGE_DOWN = 0x151,
        KEY_DELETE = 0x153
    };

    SheetWindow(pp::Backend &backend, SheetHost &host)
        : pp::Window(backend), editor_(host), grid_(0), name_(0), text_(0), ok_(0), cancel_(0),
          width_(0), height_(0)
    {
    }

    bool start()
    {
        static const pp::Icon icons[] = {pp::ICON_NEW,  pp::ICON_OPEN,  pp::ICON_SAVE,
                                         pp::ICON_COPY, pp::ICON_PASTE, pp::ICON_DELETE,
                                         pp::ICON_SUM};
        static void (SheetWindow::*const actions[])() = {
            &SheetWindow::on_new,  &SheetWindow::on_open,  &SheetWindow::on_save,
            &SheetWindow::on_copy, &SheetWindow::on_paste, &SheetWindow::on_clear,
            &SheetWindow::on_sum};
        int screen_width = 0;
        int screen_height = 0;

        backend().screen_size(screen_width, screen_height);
        width_ = screen_width - 72;
        height_ = screen_height - 44;
        if (!open("Spreadsheet", width_, height_)) {
            return false;
        }
        editor_.start();
        for (int i = 0, x = 2; i < 7; ++i) {
            pp::IconButton *button = add(new pp::IconButton(pp::Rect(x, 1, 24, 19), icons[i]));

            if (button == 0 || !button->clicked.connect(*this, actions[i])) {
                return false;
            }
            x += i == 2 || i == 5 ? 30 : 25;
        }
        name_ = add(new pp::Label(4, BAR_Y + 2, ""));
        text_ = add(new pp::Label(42, BAR_Y + 2, ""));
        ok_ = add(new pp::Button(pp::Rect(0, BAR_Y, 28, 12), "OK"));
        cancel_ = add(new pp::Button(pp::Rect(0, BAR_Y, 60, 12), "Cancel"));
        grid_ = add(new Grid(pp::Rect(0, GRID_Y, width_, height_ - GRID_Y), editor_));
        if (name_ == 0 || text_ == 0 || ok_ == 0 || cancel_ == 0 || grid_ == 0 ||
            !ok_->clicked.connect(*this, &SheetWindow::on_ok) ||
            !cancel_->clicked.connect(*this, &SheetWindow::on_cancel)) {
            return false;
        }
        lay_out(width_, height_);
        show();
        return true;
    }

    const SheetEditor &editor() const
    {
        return editor_;
    }

  protected:
    virtual void key_pressed(int code)
    {
        {
            pp::UiLock lock(backend());

            if (editor_.mode() != SheetEditor::GRID) {
                entry_key(code);
            } else {
                grid_key(code);
            }
        }
        show();
    }

    virtual void mouse_pressed(int x, int y)
    {
        int edge = 0;
        int column;

        y -= GRID_Y;
        if (y < 0) {
            return;
        }
        column = editor_.column_at(x, edge);
        if (y < ROW_H) { /* the column headers: the right edge sets the width */
            if (column >= 0) {
                if (x >= edge - 4) {
                    drag_width(column, edge - SheetEditor::column_pixels(column));
                } else {
                    pp::UiLock lock(backend());

                    editor_.select_column(column);
                }
            }
        } else {
            click_cell(column, editor_.top() + (y - ROW_H) / ROW_H);
        }
        show();
    }

    virtual void resized(int width, int height)
    {
        lay_out(width, height);
        show();
    }

  private:
    void drag_width(int column, int start)
    {
        int x = 0;
        int y = 0;

        while (backend().pointer(x, y) == 1) {
            int characters = (x - start - 4) / 8;

            if (characters >= 3 && characters <= 30 && characters != ss_col_width(column)) {
                pp::UiLock lock(backend());

                ss_set_col_width(column, characters);
                grid_->invalidate();
            }
            backend().sleep(60);
        }
    }

    void click_cell(int column, int row)
    {
        int x = 0;
        int y = 0;

        if (editor_.mode() != SheetEditor::GRID) {
            pp::UiLock lock(backend());

            editor_.finish(true);
        }
        if (column < 0) {
            editor_.select_row(row);
            return;
        }
        /* A click on the selected cell edits it, unless it turns into a drag. */
        bool again = editor_.alone_on(column, row);
        bool dragged = false;

        editor_.move_to(column, row, false);
        show();
        while (backend().pointer(x, y) == 1) { /* dragged: the selection grows */
            int edge = 0;
            int to_column = editor_.column_at(x, edge);
            int to_row = editor_.top() + (y - GRID_Y - ROW_H) / ROW_H;

            if (to_column >= 0 && y - GRID_Y >= ROW_H && to_row < SS_ROWS &&
                editor_.mark(to_column, to_row)) {
                dragged = true;
                show();
            }
            backend().sleep(60);
        }
        if (again && !dragged) {
            editor_.edit();
        }
    }

    void entry_key(int code)
    {
        SheetEditor::Mode mode = editor_.mode();

        if (code == KEY_ENTER) {
            editor_.finish(true);
            if (mode == SheetEditor::ENTRY) {
                editor_.move_by(0, 1);
            }
        } else if (code == KEY_ESCAPE) {
            editor_.finish(false);
        } else if (code == KEY_BACKSPACE) {
            editor_.rub_out();
        } else if (code >= 32 && code < 127) {
            editor_.type(static_cast<char>(code));
        } else if (mode == SheetEditor::ENTRY &&
                   (code == KEY_UP || code == KEY_DOWN || code == KEY_TAB)) {
            editor_.finish(true);
            editor_.move_by(code == KEY_TAB ? 1 : 0,
                            (code == KEY_DOWN ? 1 : 0) - (code == KEY_UP ? 1 : 0));
        }
    }

    void grid_key(int code)
    {
        switch (code) {
            case KEY_UP:
                editor_.move_by(0, -1);
                break;
            case KEY_DOWN:
                editor_.move_by(0, 1);
                break;
            case KEY_LEFT:
                editor_.move_by(-1, 0);
                break;
            case KEY_RIGHT:
            case KEY_TAB:
                editor_.move_by(1, 0);
                break;
            case KEY_PAGE_UP:
                editor_.move_by(0, -editor_.visible_rows());
                break;
            case KEY_PAGE_DOWN:
                editor_.move_by(0, editor_.visible_rows());
                break;
            case KEY_HOME:
                editor_.move_to(0, 0, false);
                break;
            case KEY_DELETE:
            case KEY_BACKSPACE:
                editor_.clear_selection();
                break;
            case KEY_CTRL_C:
                editor_.copy();
                break;
            case KEY_CTRL_V:
                editor_.paste();
                break;
            case KEY_CTRL_S:
                editor_.begin(SheetEditor::SAVE, editor_.file_name());
                break;
            case KEY_CTRL_O:
                editor_.begin(SheetEditor::OPEN, editor_.file_name());
                break;
            case KEY_ENTER:
            case KEY_F2:
                editor_.edit();
                break;
            default:
                if (code >= 32 && code < 127) {
                    editor_.begin(SheetEditor::ENTRY, "");
                    editor_.type(static_cast<char>(code));
                }
                break;
        }
    }

    void lay_out(int width, int height)
    {
        width_ = width;
        height_ = height;
        grid_->set_bounds(pp::Rect(0, GRID_Y, width, height - GRID_Y));
        ok_->set_bounds(pp::Rect(width - 92, BAR_Y, 28, 12));
        cancel_->set_bounds(pp::Rect(width - 62, BAR_Y, 60, 12));
        editor_.set_view(width, height);
    }

    void show()
    {
        bool entering = editor_.mode() != SheetEditor::GRID;

        name_->set_text(editor_.bar_name().c_str());
        /* A label holds 63 characters: what does not fit the window is cut off anyway. */
        text_->set_text(editor_.bar_text().c_str());
        ok_->set_visible(entering);
        cancel_->set_visible(entering);
        grid_->invalidate();
    }

    /* A tool button. */
    void act(void (SheetEditor::*command)())
    {
        {
            pp::UiLock lock(backend());

            (editor_.*command)();
        }
        show();
    }
    void on_new()
    {
        act(&SheetEditor::clear_all);
    }
    void on_open()
    {
        editor_.begin(SheetEditor::OPEN, editor_.file_name());
        show();
    }
    void on_save()
    {
        editor_.begin(SheetEditor::SAVE, editor_.file_name());
        show();
    }
    void on_copy()
    {
        act(&SheetEditor::copy);
    }
    void on_paste()
    {
        act(&SheetEditor::paste);
    }
    void on_clear()
    {
        act(&SheetEditor::clear_selection);
    }
    void on_sum()
    {
        act(&SheetEditor::sum);
    }
    void finish(bool accept)
    {
        {
            pp::UiLock lock(backend());

            editor_.finish(accept);
        }
        show();
    }
    void on_ok()
    {
        finish(true);
    }
    void on_cancel()
    {
        finish(false);
    }

    SheetEditor editor_;
    Grid *grid_;
    pp::Label *name_;
    pp::Label *text_;
    pp::Button *ok_;
    pp::Button *cancel_;
    int width_;
    int height_;
};

} // namespace spreadsheet

#endif

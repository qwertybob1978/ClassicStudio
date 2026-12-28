#ifndef CMS_PP_EX_FILES_WINDOW_HPP
#define CMS_PP_EX_FILES_WINDOW_HPP

/*
 * The window of the File Manager. Mouse: a click selects, a second click opens a folder; the buttons
 * do the rest. Keys: Up, Down, PgUp, PgDn, Home, End select; Enter opens; Backspace goes up; Ctrl+C
 * copies, Ctrl+V pastes, Del deletes, F5 reads again; Esc stops a copy that is running.
 */

#include "file_manager.hpp"
#include "pp/window.hpp"

namespace files
{

enum { ROW_HEIGHT = 10, LIST_Y = 34, WIDTH = 336 };

/** The rows of the list: an icon and a line each, the selected one highlighted. */
class FileList : public pp::Canvas
{
  public:
    FileList(const pp::Rect &bounds, const FileManager &model) : pp::Canvas(bounds), model_(model)
    {
    }

    virtual void paint(pp::Painter &painter)
    {
        painter.fill(pp::Rect(0, 0, painter.width(), painter.height()), pp::INK_FACE);
        for (int row = 0; row < model_.rows(); ++row) {
            int index = model_.top() + row;

            if (index >= model_.count()) {
                break;
            }
            int y = row * ROW_HEIGHT;
            bool chosen = index == model_.selected();
            int ink = chosen ? pp::INK_SELECT_TEXT : pp::INK_TEXT;
            pp::Icon icon = model_.showing_drives()                        ? pp::ICON_DRIVE
                            : (model_.entry(index).attribute & DIRECTORY) != 0 ? pp::ICON_FOLDER
                                                                               : pp::ICON_FILE;

            if (chosen) {
                painter.fill(pp::Rect(14, y, painter.width() - 14, ROW_HEIGHT), pp::INK_SELECT);
            }
            painter.icon(0, y - 1 < 0 ? 0 : y - 1, icon, 12, pp::INK_TEXT);
            painter.text(15, y + 1, model_.row_text(index).c_str(), ink);
        }
    }

  private:
    const FileManager &model_;
};

class FilesWindow : public pp::Window, public CopyProgress
{
  public:
    enum {
        KEY_ESCAPE = 27,
        KEY_ENTER = 13,
        KEY_BACKSPACE = 8,
        KEY_CTRL_C = 3,
        KEY_CTRL_V = 22,
        KEY_F5 = 0x13F,
        KEY_HOME = 0x147,
        KEY_UP = 0x148,
        KEY_PAGE_UP = 0x149,
        KEY_END = 0x14F,
        KEY_DOWN = 0x150,
        KEY_PAGE_DOWN = 0x151,
        KEY_DELETE = 0x153
    };
    enum { DOUBLE_CLICK = 3000 };

    FilesWindow(pp::Backend &backend, FileSystem &system)
        : pp::Window(backend), model_(system), list_(0), path_(0), status_(0), yes_(0), no_(0),
          clicked_at_(0), height_(0), click_row_(-1), stopped_(false)
    {
        model_.set_progress(*this);
    }

    bool start()
    {
        static const pp::Icon tools[] = { pp::ICON_UP,      pp::ICON_DRIVE,    pp::ICON_COPY,
                                          pp::ICON_PASTE,   pp::ICON_DELETE,   pp::ICON_PAGE_UP,
                                          pp::ICON_PAGE_DOWN };
        static void (FilesWindow::*const actions[])() = {
            &FilesWindow::on_up,     &FilesWindow::on_drives, &FilesWindow::on_copy,
            &FilesWindow::on_paste,  &FilesWindow::on_delete, &FilesWindow::on_page_up,
            &FilesWindow::on_page_down
        };
        int screen_width = 0;
        int screen_height = 0;

        backend().screen_size(screen_width, screen_height);

        int height = screen_height - 52;

        if (height > 260) {
            height = 260;
        }
        if (!open("File Manager", WIDTH, height)) {
            return false;
        }
        for (int i = 0, x = 2; i < 7; ++i) {
            pp::IconButton *button = add(new pp::IconButton(pp::Rect(x, 1, 24, 19), tools[i]));

            if (button == 0 || !button->clicked.connect(*this, actions[i])) {
                return false;
            }
            x += i == 1 || i == 4 ? 30 : 25;
        }
        path_ = add(new pp::Label(4, 23, ""));
        list_ = add(new FileList(pp::Rect(3, LIST_Y, WIDTH - 6, ROW_HEIGHT), model_));
        status_ = add(new pp::Label(4, 0, ""));
        yes_ = add(new pp::Button(pp::Rect(0, 0, 34, 14), "Yes"));
        no_ = add(new pp::Button(pp::Rect(0, 0, 34, 14), "No"));
        if (path_ == 0 || list_ == 0 || status_ == 0 || yes_ == 0 || no_ == 0 ||
            !yes_->clicked.connect(*this, &FilesWindow::on_yes) ||
            !no_->clicked.connect(*this, &FilesWindow::on_no)) {
            return false;
        }
        lay_out(WIDTH, height);
        model_.start();
        show();
        return true;
    }

    const FileManager &model() const
    {
        return model_;
    }

    /* CopyProgress */
    virtual void copying(const char *source)
    {
        pp::Text<79> line("Copying ");

        line.append(FileManager::name_of(source));
        line.append(" (Esc stops)");
        model_.set_status(line.c_str());
        show();
    }

    virtual bool keep_going()
    {
        pp::Event event;

        backend().wait(event, 0);
        if (event.type == pp::Event::CLOSE ||
            (event.type == pp::Event::KEY && event.code == KEY_ESCAPE)) {
            stopped_ = true;
        }
        if (event.type == pp::Event::RESIZE) {
            lay_out(event.x, event.y);
        }
        return !stopped_;
    }

  protected:
    virtual void key_pressed(int code)
    {
        stopped_ = false;
        if (model_.question() != FileManager::NO_QUESTION) {
            if (code == 'y' || code == 'Y') {
                on_yes();
            } else if (code == 'n' || code == 'N' || code == KEY_ESCAPE) {
                on_no();
            }
            return;
        }
        switch (code) {
            case KEY_UP:
                model_.select(model_.selected() - 1);
                break;
            case KEY_DOWN:
                model_.select(model_.selected() + 1);
                break;
            case KEY_HOME:
                model_.select(0);
                break;
            case KEY_END:
                model_.select(model_.count() - 1);
                break;
            case KEY_PAGE_UP:
                model_.page_up();
                break;
            case KEY_PAGE_DOWN:
                model_.page_down();
                break;
            case KEY_DELETE:
                model_.remove();
                break;
            case KEY_F5:
                model_.read_directory();
                break;
            case KEY_ENTER:
                model_.open_selected();
                break;
            case KEY_BACKSPACE:
                model_.up();
                break;
            case KEY_CTRL_C:
                model_.copy();
                break;
            case KEY_CTRL_V:
                model_.paste();
                break;
            default:
                break;
        }
        show();
    }

    virtual void mouse_pressed(int x, int y)
    {
        (void)x;
        if (model_.question() != FileManager::NO_QUESTION || y < LIST_Y) {
            return;
        }
        int row = (y - LIST_Y) / ROW_HEIGHT;
        int index = model_.top() + row;

        if (row < model_.rows() && index < model_.count()) {
            unsigned long now = backend().now();
            bool again = index == click_row_ && index == model_.selected() &&
                         now - clicked_at_ < DOUBLE_CLICK;

            model_.select(index);
            click_row_ = index;
            clicked_at_ = now;
            if (again) {
                click_row_ = -1;
                model_.open_selected();
            }
        }
        show();
    }

    virtual void resized(int width, int height)
    {
        lay_out(width, height);
        show();
    }

  private:
    void lay_out(int width, int height)
    {
        int rows = (height - LIST_Y - 16) / ROW_HEIGHT;

        height_ = height;
        model_.set_rows(rows);
        list_->set_bounds(pp::Rect(3, LIST_Y, width - 6, model_.rows() * ROW_HEIGHT));
        status_->set_bounds(pp::Rect(4, height - 12, 0, 0));
        yes_->set_bounds(pp::Rect(width - 76, height - 15, 34, 14));
        no_->set_bounds(pp::Rect(width - 38, height - 15, 34, 14));
    }

    void show()
    {
        bool asking = model_.question() != FileManager::NO_QUESTION;

        path_->set_text(model_.title());
        status_->set_text(model_.status());
        yes_->set_visible(asking);
        no_->set_visible(asking);
        list_->invalidate();
    }

    /* A tool button; nothing happens while a question waits. */
    void act(void (FileManager::*step)())
    {
        stopped_ = false;
        if (model_.question() == FileManager::NO_QUESTION) {
            (model_.*step)();
            show();
        }
    }
    void on_up()
    {
        act(&FileManager::up);
    }
    void on_drives()
    {
        act(&FileManager::drives);
    }
    void on_copy()
    {
        act(&FileManager::copy);
    }
    void on_paste()
    {
        act(&FileManager::paste);
    }
    void on_delete()
    {
        act(&FileManager::remove);
    }
    void on_page_up()
    {
        act(&FileManager::page_up);
    }
    void on_page_down()
    {
        act(&FileManager::page_down);
    }
    void on_yes()
    {
        stopped_ = false;
        model_.answer(true);
        show();
    }
    void on_no()
    {
        model_.answer(false);
        show();
    }

    FileManager model_;
    FileList *list_;
    pp::Label *path_;
    pp::Label *status_;
    pp::Button *yes_;
    pp::Button *no_;
    unsigned long clicked_at_;
    int height_;
    int click_row_;
    bool stopped_;
};

} // namespace files

#endif

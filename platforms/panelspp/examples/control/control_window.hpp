#ifndef CMS_PP_EX_CONTROL_WINDOW_HPP
#define CMS_PP_EX_CONTROL_WINDOW_HPP

/* The window of the Control Panel. Up/Down select; Enter, Right, space or a click change. */

#include "pp/window.hpp"
#include "control_panel.hpp"

namespace control
{

class ControlWindow : public pp::Window
{
  public:
    enum { ROW_HEIGHT = 12, WIDTH = 302 };
    enum { KEY_UP = 0x148, KEY_DOWN = 0x150, KEY_RIGHT = 0x14D, KEY_ENTER = 13 };

    ControlWindow(pp::Backend &backend, ControlSystem &system)
        : pp::Window(backend), system_(system), panel_(system)
    {
        for (int i = 0; i < ControlPanel::ITEMS; ++i) {
            rows_[i] = 0;
        }
    }

    bool start()
    {
        const int items = panel_.items();

        if (!open("Control Panel", WIDTH, items * ROW_HEIGHT + 40)) {
            return false;
        }
        for (int i = 0; i < items; ++i) {
            rows_[i] = add(new pp::Label(6, 4 + i * ROW_HEIGHT, ""));
            if (rows_[i] == 0) {
                return false;
            }
        }
        for (int i = 0; i < 3; ++i) {
            Line text;

            system_.information(i, text);
            if (add(new pp::Label(6, items * ROW_HEIGHT + 8 + i * 10, text.c_str())) == 0) {
                return false;
            }
        }
        refresh();
        return true;
    }

  protected:
    virtual void key_pressed(int code)
    {
        if (code == KEY_UP || code == KEY_DOWN) {
            panel_.move(code == KEY_UP ? -1 : 1);
        } else if (code == KEY_ENTER || code == KEY_RIGHT || code == ' ') {
            panel_.change();
        }
        refresh();
    }

    virtual void mouse_pressed(int x, int y)
    {
        (void)x;
        if (y >= 2 && y < 2 + panel_.items() * ROW_HEIGHT) {
            panel_.select((y - 2) / ROW_HEIGHT);
            panel_.change();
            refresh();
        }
    }

  private:
    void refresh()
    {
        for (int i = 0; i < panel_.items(); ++i) {
            rows_[i]->set_text(panel_.row(i).c_str());
        }
    }

    ControlSystem &system_;
    ControlPanel panel_;
    pp::Label *rows_[ControlPanel::ITEMS];
};

} // namespace control

#endif

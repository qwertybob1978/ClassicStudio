#ifndef CMS_PP_DWM_BACKEND_HPP
#define CMS_PP_DWM_BACKEND_HPP

/* PanelsPP on the DOS desktop: the Backend interface over dwm.h and LVGL. */

#include "pp/backend.hpp"

extern "C" {
#include "dwm.h"
}

namespace pp
{

class DwmBackend : public Backend
{
  public:
    DwmBackend() : window_(0)
    {
    }

    virtual bool open(const char *title, int width, int height);
    virtual void screen_size(int &width, int &height);
    virtual void set_title(const char *title);
    virtual Handle create_label(int x, int y, const char *text);
    virtual Handle create_button(const Rect &bounds, const char *text, int command);
    virtual Handle create_slider(const Rect &bounds, int low, int high, int command);
    virtual Handle create_bar(const Rect &bounds, int low, int high);
    virtual Handle create_canvas(const Rect &bounds, PaintSource &source);
    virtual void redraw(Handle canvas);
    virtual Handle create_icon_button(const Rect &bounds, Icon icon, int command);
    virtual void set_icon(Handle button, Icon icon);
    virtual int value(Handle widget);
    virtual void set_value(Handle widget, int value);
    virtual void set_label_text(Handle label, const char *text);
    virtual void set_button_text(Handle button, const char *text);
    virtual void set_bounds(Handle widget, const Rect &bounds);
    virtual void set_visible(Handle widget, bool visible);
    virtual void set_enabled(Handle widget, bool enabled);
    virtual Event::Type wait(Event &event, long milliseconds);
    virtual int pointer(int &x, int &y);
    virtual void sleep(unsigned milliseconds);
    virtual void refuse_close();
    virtual unsigned long now();
    virtual unsigned long time_of_day();
    virtual void lock();
    virtual void unlock();

  private:
    DwmWindow *window_;
};

} // namespace pp

/*
 * Makes a class derived from pp::Window a program of the desktop. The class takes a Backend in its
 * constructor and has "bool start()", which opens the window and adds the widgets. The build names
 * the entry point (PP_ENTRY).
 */
#define PP_PROGRAM(WindowClass)                                                                    \
    extern "C" int PP_ENTRY(void)                                                                  \
    {                                                                                              \
        pp::DwmBackend backend;                                                                    \
        /* On the heap: a program's stack is small, and a window can hold much. */                 \
        WindowClass *window = new WindowClass(backend);                                            \
        int result = 1;                                                                            \
                                                                                                   \
        if (window != 0 && window->start()) {                                                      \
            window->run();                                                                         \
            result = 0;                                                                            \
        }                                                                                          \
        delete window;                                                                             \
        return result;                                                                             \
    }

#endif

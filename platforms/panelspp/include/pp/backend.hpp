#ifndef CMS_PP_BACKEND_HPP
#define CMS_PP_BACKEND_HPP

/*
 * What PanelsPP needs from the system under it (the adapter pattern). The DOS desktop implements it
 * with dwm.h and LVGL; the tests implement it with plain memory. One backend serves one window.
 */

#include "core.hpp"

namespace pp
{

/** What the system reports to a window. */
struct Event {
    enum Type { NONE, KEY, CLICK, COMMAND, RESIZE, CLOSE };

    Event() : type(NONE), code(0), x(0), y(0)
    {
    }

    Type type;
    int code; /* key code, or the number of the button that was pressed */
    int x;
    int y;
};

class Backend
{
  public:
    typedef void *Handle;

    virtual ~Backend()
    {
    }

    virtual bool open(const char *title, int width, int height) = 0;
    virtual void set_title(const char *title) = 0;
    virtual Handle create_label(int x, int y, const char *text) = 0;
    virtual Handle create_button(const Rect &bounds, const char *text, int command) = 0;
    virtual Handle create_slider(const Rect &bounds, int low, int high, int command) = 0;
    virtual Handle create_bar(const Rect &bounds, int low, int high) = 0;
    /** The position of a slider or a bar. */
    virtual int value(Handle widget) = 0;
    virtual void set_value(Handle widget, int value) = 0;
    virtual void set_label_text(Handle label, const char *text) = 0;
    virtual void set_button_text(Handle button, const char *text) = 0;
    virtual void set_bounds(Handle widget, const Rect &bounds) = 0;
    virtual void set_visible(Handle widget, bool visible) = 0;
    virtual void set_enabled(Handle widget, bool enabled) = 0;

    /** Waits for the next event: milliseconds < 0 waits for ever. */
    virtual Event::Type wait(Event &event, long milliseconds) = 0;
    /** The window is not closing yet, although it was asked to. */
    virtual void refuse_close() = 0;
    /** Milliseconds since an arbitrary start. */
    virtual unsigned long now() = 0;

    /* Only one task may draw at a time. */
    virtual void lock() = 0;
    virtual void unlock() = 0;
};

/** Holds the drawing lock for as long as it exists (RAII). */
class UiLock : private NonCopyable
{
  public:
    explicit UiLock(Backend &backend) : backend_(backend)
    {
        backend_.lock();
    }
    ~UiLock()
    {
        backend_.unlock();
    }

  private:
    Backend &backend_;
};

} // namespace pp

#endif

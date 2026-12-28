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

/*
 * Colours for drawing. 0 to 15 are the sixteen colours every colour desktop has; the negative ones
 * follow the colour scheme the user chose.
 */
enum Ink {
    BLACK = 0,
    MAROON = 1,
    GREEN = 2,
    OLIVE = 3,
    NAVY = 4,
    PURPLE = 5,
    TEAL = 6,
    SILVER = 7,
    GREY = 8,
    RED = 9,
    LIME = 10,
    YELLOW = 11,
    BLUE = 12,
    FUCHSIA = 13,
    AQUA = 14,
    WHITE = 15,
    INK_FACE = -1,
    INK_TEXT = -2,
    INK_SELECT = -3,
    INK_SELECT_TEXT = -4,
    INK_LIGHT = -5,
    INK_SHADOW = -6
};

/** The pictures of tool buttons and lists. */
enum Icon {
    ICON_UP,
    ICON_DRIVE,
    ICON_COPY,
    ICON_PASTE,
    ICON_DELETE,
    ICON_PAGE_UP,
    ICON_PAGE_DOWN,
    ICON_FILE,
    ICON_FOLDER,
    ICON_PREVIOUS,
    ICON_PLAY,
    ICON_PAUSE,
    ICON_STOP,
    ICON_NEXT,
    ICON_REPEAT,
    ICON_VOLUME,
    ICON_NEW,
    ICON_OPEN,
    ICON_SAVE,
    ICON_SUM,
    ICON_LEFT,
    ICON_RIGHT,
    ICON_DECK
};

/** What a canvas draws on. Coordinates are those of the canvas. */
class Painter
{
  public:
    virtual ~Painter()
    {
    }

    virtual int width() const = 0;
    virtual int height() const = 0;
    /** A black and white screen. */
    virtual bool mono() const = 0;
    virtual void fill(const Rect &area, int ink) = 0;
    /** One line of text; the characters are 8 pixels wide. */
    virtual void text(int x, int y, const char *text, int ink) = 0;
    /** Text cut off at the edges of an area. */
    virtual void boxed_text(const Rect &area, const char *text, int ink) = 0;
    virtual void line(int x1, int y1, int x2, int y2, int ink) = 0;
    virtual void circle(int x, int y, int radius, int ink) = 0;
    /** A picture of 12 or 16 pixels square. */
    virtual void icon(int x, int y, Icon icon, int size, int ink) = 0;
};

/** Something that can draw itself when the system asks. */
class PaintSource
{
  public:
    virtual ~PaintSource()
    {
    }
    virtual void paint(Painter &painter) = 0;
};

class Backend
{
  public:
    typedef void *Handle;

    virtual ~Backend()
    {
    }

    virtual bool open(const char *title, int width, int height) = 0;
    /** The size of the screen in pixels. */
    virtual void screen_size(int &width, int &height) = 0;
    virtual void set_title(const char *title) = 0;
    virtual Handle create_label(int x, int y, const char *text) = 0;
    virtual Handle create_button(const Rect &bounds, const char *text, int command) = 0;
    virtual Handle create_slider(const Rect &bounds, int low, int high, int command) = 0;
    virtual Handle create_bar(const Rect &bounds, int low, int high) = 0;
    /** An area the program draws itself. A click on it reaches the window. */
    virtual Handle create_canvas(const Rect &bounds, PaintSource &source) = 0;
    /** The canvas must be drawn again. */
    virtual void redraw(Handle canvas) = 0;
    virtual Handle create_icon_button(const Rect &bounds, Icon icon, int command) = 0;
    virtual void set_icon(Handle button, Icon icon) = 0;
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
    /** The held mouse buttons (1 left, 2 right) and the place in the client area; -1: not over it.
     */
    virtual int pointer(int &x, int &y) = 0;
    /** Lets the other programs run for a while. */
    virtual void sleep(unsigned milliseconds) = 0;
    /** The window is not closing yet, although it was asked to. */
    virtual void refuse_close() = 0;
    /** Milliseconds since an arbitrary start. */
    virtual unsigned long now() = 0;
    /** Seconds since midnight. */
    virtual unsigned long time_of_day() = 0;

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

#ifndef CMS_PP_WINDOW_HPP
#define CMS_PP_WINDOW_HPP

/*
 * A window of a program. Derive from it, add widgets in the constructor or in build(), and call
 * run().
 */

#include "widget.hpp"

namespace pp
{

class Window : private NonCopyable
{
  public:
    explicit Window(Backend &backend);
    virtual ~Window();

    bool open(const char *title, int width, int height);
    void set_title(const char *title);
    const char *title() const
    {
        return title_.c_str();
    }

    /**
     * Takes ownership of a widget and shows it. Returns the widget, or null when there was no
     * memory or the system could not create it; a null argument is passed through.
     */
    template <class W> W *add(W *widget)
    {
        return adopt(widget) ? widget : 0;
    }

    /** A tick is emitted each time this many milliseconds passed without it; 0: no ticks. */
    void set_tick_interval(unsigned milliseconds)
    {
        tick_interval_ = milliseconds;
    }

    /** Handles events until the window is closed. */
    void run();
    /** Waits for one event and handles it. Returns false when the window should close. */
    bool step();
    /** Ends run(). */
    void close();

    Backend &backend()
    {
        return backend_;
    }

    Signal tick;
    /** The user asked to close. Call refuse_close() in the slot to stay open. */
    Signal closing;
    void refuse_close()
    {
        refused_ = true;
    }

  protected:
    /** A key was pressed. code: a character, or 0x100 + the scan code of an extended key. */
    virtual void key_pressed(int code)
    {
        (void)code;
    }
    /** The mouse was pressed at this place of the client area (not on a button). */
    virtual void mouse_pressed(int x, int y)
    {
        (void)x;
        (void)y;
    }
    /** The user gave the client area a new size. */
    virtual void resized(int width, int height)
    {
        (void)width;
        (void)height;
    }

  private:
    bool adopt(Widget *widget);
    void emit_due_tick();

    Backend &backend_;
    Widget *first_;
    Widget *last_;
    Text<31> title_;
    unsigned long last_tick_;
    unsigned tick_interval_;
    int next_command_;
    bool open_;
    bool refused_;
};

} // namespace pp

#endif

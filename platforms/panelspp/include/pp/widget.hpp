#ifndef CMS_PP_WIDGET_HPP
#define CMS_PP_WIDGET_HPP

/*
 * The things in a window. A window owns its widgets and deletes them. A widget keeps its own state
 * and passes changes to the backend only when something really changed.
 */

#include "backend.hpp"
#include "signal.hpp"
#include "text.hpp"

namespace pp
{

class Window;

/** Base class of everything that can be put in a window. */
class Widget : private NonCopyable
{
  public:
    virtual ~Widget()
    {
    }

    const Rect &bounds() const
    {
        return bounds_;
    }
    void set_bounds(const Rect &bounds);
    bool visible() const
    {
        return visible_;
    }
    void set_visible(bool visible);
    bool enabled() const
    {
        return enabled_;
    }
    void set_enabled(bool enabled);

  protected:
    explicit Widget(const Rect &bounds);

    /** Creates the system's widget. Called once, by the window that takes the widget. */
    virtual Backend::Handle create(Backend &backend, int command) = 0;
    /** The button with this command number was pressed. */
    virtual void activate()
    {
    }

    Backend *backend() const
    {
        return backend_;
    }
    Backend::Handle handle() const
    {
        return handle_;
    }

  private:
    friend class Window;

    bool attach(Backend &backend, int command);

    Rect bounds_;
    Backend *backend_;
    Backend::Handle handle_;
    Widget *next_;
    int command_;
    bool visible_;
    bool enabled_;
};

/** A line of text. */
class Label : public Widget
{
  public:
    enum { CAPACITY = 63 };

    Label(int x, int y, const char *text = "");

    const char *text() const
    {
        return text_.c_str();
    }
    void set_text(const char *text);

  protected:
    virtual Backend::Handle create(Backend &backend, int command);

  private:
    Text<CAPACITY> text_;
};

/** A push button. Connect to clicked. */
class Button : public Widget
{
  public:
    enum { CAPACITY = 31 };

    Button(const Rect &bounds, const char *text);

    const char *text() const
    {
        return text_.c_str();
    }
    void set_text(const char *text);
    /** Presses the button from the program, as a click would. A disabled button does nothing. */
    void click();

    Signal clicked;

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
    virtual void activate();
    void show_text(const char *text);

  private:
    Text<CAPACITY> text_;
};

/** A button that is on or off, shown with a mark before its text. */
class CheckBox : public Button
{
  public:
    CheckBox(const Rect &bounds, const char *caption, bool checked = false);

    bool checked() const
    {
        return checked_;
    }
    void set_checked(bool checked);

    /** The mark changed, by a click or by set_checked. */
    Signal toggled;

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
    virtual void activate();

  private:
    void refresh();

    Text<CAPACITY> caption_;
    bool checked_;
};

/** A whole number between two limits, shown as a position. */
class RangeWidget : public Widget
{
  public:
    int low() const
    {
        return low_;
    }
    int high() const
    {
        return high_;
    }
    int value() const
    {
        return value_;
    }
    /** A value outside the limits becomes the nearer limit. */
    void set_value(int value);

  protected:
    RangeWidget(const Rect &bounds, int low, int high);
    /** The value is new, by set_value or by the user. */
    virtual void value_was_set()
    {
    }
    void show_value(Backend &backend, Backend::Handle created);
    /** Takes a value the user chose: the system's widget shows it already. */
    void take(int value);

  private:
    int clamped(int value) const;

    int low_;
    int high_;
    int value_;
};

/** A bar that shows how far something is. */
class ProgressBar : public RangeWidget
{
  public:
    ProgressBar(const Rect &bounds, int low, int high) : RangeWidget(bounds, low, high)
    {
    }

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
};

/** A knob the user drags. */
class Slider : public RangeWidget
{
  public:
    Slider(const Rect &bounds, int low, int high) : RangeWidget(bounds, low, high)
    {
    }

    /** The value changed. */
    Signal changed;

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
    virtual void activate();
    virtual void value_was_set();
};

/**
 * An area the program draws itself: derive and give it paint(). Call invalidate() when what it
 * shows has changed. paint() runs when the system draws, so it only reads and draws.
 */
class Canvas : public Widget, public PaintSource
{
  public:
    explicit Canvas(const Rect &bounds) : Widget(bounds)
    {
    }

    void invalidate();

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
};

/** A tool button with a picture. Connect to clicked. */
class IconButton : public Widget
{
  public:
    IconButton(const Rect &bounds, Icon icon) : Widget(bounds), icon_(icon)
    {
    }

    Icon icon() const
    {
        return icon_;
    }
    void set_icon(Icon icon);

    Signal clicked;

  protected:
    virtual Backend::Handle create(Backend &backend, int command);
    virtual void activate();

  private:
    Icon icon_;
};

} // namespace pp

#endif

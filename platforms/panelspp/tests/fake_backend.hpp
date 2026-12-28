#ifndef CMS_PP_FAKE_BACKEND_HPP
#define CMS_PP_FAKE_BACKEND_HPP

/* A backend in memory (a test double): it records what the classes ask for and plays events back.
 */

#include "pp/backend.hpp"
#include "pp/list.hpp"
#include "pp/text.hpp"

namespace pp
{

struct FakeWidget {
    FakeWidget() : source(0), command(0), value(0), visible(true), enabled(true), changes(0)
    {
    }

    PaintSource *source;
    Text<79> text;
    Rect bounds;
    int command;
    int value;
    bool visible;
    bool enabled;
    int changes; /* how often it was changed after its creation */
};

class FakeBackend : public Backend
{
  public:
    enum { WIDGETS = 90, EVENTS = 16 };

    FakeBackend()
        : widgets(0), locks(0), unbalanced(false), refused(0), time(0), seconds_of_day(0),
          fail_create(false)
    {
    }

    virtual bool open(const char *title, int width, int height)
    {
        (void)width;
        (void)height;
        caption.assign(title);
        return true;
    }
    virtual void screen_size(int &width, int &height)
    {
        width = 720;
        height = 348;
    }
    virtual void set_title(const char *title)
    {
        caption.assign(title);
    }
    virtual Handle create_label(int x, int y, const char *text)
    {
        return create(Rect(x, y, 0, 0), text, 0);
    }
    virtual Handle create_button(const Rect &bounds, const char *text, int command)
    {
        return create(bounds, text, command);
    }
    virtual Handle create_slider(const Rect &bounds, int low, int high, int command)
    {
        (void)low;
        (void)high;
        return create(bounds, "<slider>", command);
    }
    virtual Handle create_bar(const Rect &bounds, int low, int high)
    {
        (void)low;
        (void)high;
        return create(bounds, "<bar>", 0);
    }
    virtual Handle create_canvas(const Rect &bounds, PaintSource &source)
    {
        Handle made = create(bounds, "<canvas>", 0);

        if (made != 0) {
            of(made).source = &source;
        }
        return made;
    }
    virtual void redraw(Handle canvas)
    {
        ++of(canvas).changes;
    }
    virtual Handle create_icon_button(const Rect &bounds, Icon icon, int command)
    {
        Handle made = create(bounds, "<icon>", command);

        if (made != 0) {
            of(made).value = icon;
        }
        return made;
    }
    virtual void set_icon(Handle button, Icon icon)
    {
        of(button).value = icon;
        ++of(button).changes;
    }
    virtual unsigned long time_of_day()
    {
        return seconds_of_day;
    }
    virtual int value(Handle widget)
    {
        return of(widget).value;
    }
    virtual void set_value(Handle widget, int value)
    {
        of(widget).value = value;
    }
    virtual void set_label_text(Handle label, const char *text)
    {
        of(label).text.assign(text);
        ++of(label).changes;
    }
    virtual void set_button_text(Handle button, const char *text)
    {
        set_label_text(button, text);
    }
    virtual void set_bounds(Handle widget, const Rect &bounds)
    {
        of(widget).bounds = bounds;
        ++of(widget).changes;
    }
    virtual void set_visible(Handle widget, bool visible)
    {
        of(widget).visible = visible;
        ++of(widget).changes;
    }
    virtual void set_enabled(Handle widget, bool enabled)
    {
        of(widget).enabled = enabled;
        ++of(widget).changes;
    }
    virtual Event::Type wait(Event &event, long milliseconds)
    {
        event = Event();
        if (events.size() > 0) {
            event = events.at(0);
            events.remove_at(0);
        } else if (milliseconds >= 0) {
            time += static_cast<unsigned long>(milliseconds);
        } else {
            event.type = Event::CLOSE; /* nothing left to wait for: end the program */
        }
        return event.type;
    }
    virtual int pointer(int &x, int &y)
    {
        x = 0;
        y = 0;
        return -1;
    }
    virtual void sleep(unsigned milliseconds)
    {
        time += milliseconds;
    }
    virtual void refuse_close()
    {
        ++refused;
    }
    virtual unsigned long now()
    {
        return time;
    }
    virtual void lock()
    {
        ++locks;
    }
    virtual void unlock()
    {
        if (--locks < 0) {
            unbalanced = true;
        }
    }

    /* What the tests do. */
    void post_at(Event::Type type, int x, int y)
    {
        Event event;

        event.type = type;
        event.x = x;
        event.y = y;
        events.add(event);
    }
    /** Presses the tool button with this picture. */
    bool click_icon(Icon icon)
    {
        for (int i = 0; i < widgets; ++i) {
            if (all[i].text.equals("<icon>") && all[i].value == icon) {
                post(Event::COMMAND, all[i].command);
                return true;
            }
        }
        return false;
    }
    void post(Event::Type type, int code = 0)
    {
        Event event;

        event.type = type;
        event.code = code;
        events.add(event);
    }
    /** The widget that shows exactly this text, or null. */
    const FakeWidget *find(const char *text) const
    {
        for (int i = 0; i < widgets; ++i) {
            if (all[i].text.equals(text)) {
                return &all[i];
            }
        }
        return 0;
    }
    /** Moves the slider, as the user would. */
    bool slide(int value)
    {
        for (int i = 0; i < widgets; ++i) {
            if (all[i].text.equals("<slider>")) {
                all[i].value = value;
                post(Event::COMMAND, all[i].command);
                return true;
            }
        }
        return false;
    }
    /** Clicks the button with this text. */
    bool click(const char *text)
    {
        const FakeWidget *widget = find(text);

        if (widget == 0 || widget->command == 0) {
            return false;
        }
        post(Event::COMMAND, widget->command);
        return true;
    }

    FakeWidget all[WIDGETS];
    List<Event, EVENTS> events;
    Text<31> caption;
    int widgets;
    int locks;
    bool unbalanced;
    int refused;
    unsigned long time;
    unsigned long seconds_of_day;
    bool fail_create;

  private:
    Handle create(const Rect &bounds, const char *text, int command)
    {
        if (fail_create || widgets == WIDGETS) {
            return 0;
        }
        all[widgets].bounds = bounds;
        all[widgets].text.assign(text);
        all[widgets].command = command;
        return &all[widgets++];
    }
    static FakeWidget &of(Handle handle)
    {
        return *static_cast<FakeWidget *>(handle);
    }
};

} // namespace pp

#endif

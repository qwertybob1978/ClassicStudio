/* The window: owns the widgets and turns the system's events into signals. */
#include "pp/window.hpp"

namespace pp
{

Window::Window(Backend &backend)
    : backend_(backend), first_(0), last_(0), last_tick_(0), tick_interval_(0), next_command_(1),
      open_(false), refused_(false)
{
}

Window::~Window()
{
    while (first_ != 0) {
        Widget *next = first_->next_;

        delete first_;
        first_ = next;
    }
}

bool Window::open(const char *title, int width, int height)
{
    title_.assign(title);
    open_ = backend_.open(title_.c_str(), width, height);
    if (open_) {
        last_tick_ = backend_.now();
    }
    return open_;
}

void Window::set_title(const char *title)
{
    title_.assign(title);
    if (open_) {
        UiLock lock(backend_);

        backend_.set_title(title_.c_str());
    }
}

bool Window::adopt(Widget *widget)
{
    if (widget == 0) {
        return false;
    }
    if (!open_ || !widget->attach(backend_, next_command_)) {
        delete widget;
        return false;
    }
    ++next_command_;
    if (last_ == 0) {
        first_ = widget;
    } else {
        last_->next_ = widget;
    }
    last_ = widget;
    return true;
}

void Window::emit_due_tick()
{
    if (tick_interval_ != 0 && backend_.now() - last_tick_ >= tick_interval_) {
        last_tick_ = backend_.now();
        tick.emit();
    }
}

bool Window::step()
{
    Event event;
    long wait = -1;

    if (!open_) {
        return false;
    }
    if (tick_interval_ != 0) {
        unsigned long passed = backend_.now() - last_tick_;

        wait = passed >= tick_interval_ ? 0L : static_cast<long>(tick_interval_ - passed);
    }
    switch (backend_.wait(event, wait)) {
        case Event::COMMAND:
            for (Widget *widget = first_; widget != 0; widget = widget->next_) {
                if (widget->command_ == event.code) {
                    if (widget->enabled() && widget->visible()) {
                        widget->activate();
                    }
                    break;
                }
            }
            break;
        case Event::KEY:
            key_pressed(event.code);
            break;
        case Event::CLICK:
            mouse_pressed(event.x, event.y);
            break;
        case Event::RESIZE:
            resized(event.x, event.y);
            break;
        case Event::CLOSE:
            refused_ = false;
            closing.emit();
            if (refused_) {
                backend_.refuse_close();
            } else {
                open_ = false;
            }
            break;
        default:
            break;
    }
    emit_due_tick();
    return open_;
}

void Window::run()
{
    while (step()) {
    }
}

void Window::close()
{
    open_ = false;
}

} // namespace pp

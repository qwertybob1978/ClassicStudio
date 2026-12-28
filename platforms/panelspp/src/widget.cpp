/* Widgets: state, and telling the backend about changes. */
#include "pp/widget.hpp"

namespace pp
{

Widget::Widget(const Rect &bounds)
    : bounds_(bounds), backend_(0), handle_(0), next_(0), command_(0), visible_(true),
      enabled_(true)
{
}

bool Widget::attach(Backend &backend, int command)
{
    UiLock lock(backend);

    handle_ = create(backend, command);
    if (handle_ == 0) {
        return false;
    }
    backend_ = &backend;
    command_ = command;
    if (!visible_) {
        backend.set_visible(handle_, false);
    }
    if (!enabled_) {
        backend.set_enabled(handle_, false);
    }
    return true;
}

void Widget::set_bounds(const Rect &bounds)
{
    if (bounds == bounds_) {
        return;
    }
    bounds_ = bounds;
    if (backend_ != 0) {
        UiLock lock(*backend_);

        backend_->set_bounds(handle_, bounds_);
    }
}

void Widget::set_visible(bool visible)
{
    if (visible == visible_) {
        return;
    }
    visible_ = visible;
    if (backend_ != 0) {
        UiLock lock(*backend_);

        backend_->set_visible(handle_, visible_);
    }
}

void Widget::set_enabled(bool enabled)
{
    if (enabled == enabled_) {
        return;
    }
    enabled_ = enabled;
    if (backend_ != 0) {
        UiLock lock(*backend_);

        backend_->set_enabled(handle_, enabled_);
    }
}

Label::Label(int x, int y, const char *text) : Widget(Rect(x, y, 0, 0)), text_(text)
{
}

Backend::Handle Label::create(Backend &backend, int command)
{
    (void)command;
    return backend.create_label(bounds().x, bounds().y, text_.c_str());
}

void Label::set_text(const char *text)
{
    if (text_.equals(text)) {
        return;
    }
    text_.assign(text);
    if (backend() != 0) {
        UiLock lock(*backend());

        backend()->set_label_text(handle(), text_.c_str());
    }
}

Button::Button(const Rect &bounds, const char *text) : Widget(bounds), text_(text)
{
}

Backend::Handle Button::create(Backend &backend, int command)
{
    return backend.create_button(bounds(), text_.c_str(), command);
}

void Button::set_text(const char *text)
{
    if (text_.equals(text)) {
        return;
    }
    text_.assign(text);
    show_text(text_.c_str());
}

void Button::show_text(const char *text)
{
    if (backend() != 0) {
        UiLock lock(*backend());

        backend()->set_button_text(handle(), text);
    }
}

void Button::click()
{
    if (enabled() && visible()) {
        activate();
    }
}

void Button::activate()
{
    clicked.emit();
}

CheckBox::CheckBox(const Rect &bounds, const char *caption, bool checked)
    : Button(bounds, ""), caption_(caption), checked_(checked)
{
}

Backend::Handle CheckBox::create(Backend &backend, int command)
{
    Backend::Handle created = Button::create(backend, command);

    if (created != 0) {
        Text<CAPACITY> shown(checked_ ? "[x] " : "[ ] ");

        shown.append(caption_.c_str());
        backend.set_button_text(created, shown.c_str());
    }
    return created;
}

void CheckBox::refresh()
{
    Text<CAPACITY> shown(checked_ ? "[x] " : "[ ] ");

    shown.append(caption_.c_str());
    show_text(shown.c_str());
}

void CheckBox::set_checked(bool checked)
{
    if (checked == checked_) {
        return;
    }
    checked_ = checked;
    refresh();
    toggled.emit();
}

void CheckBox::activate()
{
    set_checked(!checked_);
    Button::activate();
}

RangeWidget::RangeWidget(const Rect &bounds, int low, int high)
    : Widget(bounds), low_(low), high_(high < low ? low : high), value_(low)
{
}

int RangeWidget::clamped(int value) const
{
    return value < low_ ? low_ : value > high_ ? high_ : value;
}

void RangeWidget::set_value(int value)
{
    value = clamped(value);
    if (value == value_) {
        return;
    }
    value_ = value;
    if (backend() != 0) {
        UiLock lock(*backend());

        backend()->set_value(handle(), value_);
    }
    value_was_set();
}

void RangeWidget::take(int value)
{
    value = clamped(value);
    if (value != value_) {
        value_ = value;
        value_was_set();
    }
}

void RangeWidget::show_value(Backend &backend, Backend::Handle created)
{
    if (created != 0) {
        backend.set_value(created, value_);
    }
}

Backend::Handle ProgressBar::create(Backend &backend, int command)
{
    (void)command;
    Backend::Handle created = backend.create_bar(bounds(), low(), high());

    show_value(backend, created);
    return created;
}

Backend::Handle Slider::create(Backend &backend, int command)
{
    Backend::Handle created = backend.create_slider(bounds(), low(), high(), command);

    show_value(backend, created);
    return created;
}

void Slider::activate()
{
    int chosen;

    {
        UiLock lock(*backend());

        chosen = backend()->value(handle());
    }
    take(chosen);
}

void Slider::value_was_set()
{
    changed.emit();
}

void Canvas::invalidate()
{
    if (backend() != 0) {
        UiLock lock(*backend());

        backend()->redraw(handle());
    }
}

Backend::Handle Canvas::create(Backend &backend, int command)
{
    (void)command;
    return backend.create_canvas(bounds(), *this);
}

void IconButton::set_icon(Icon icon)
{
    if (icon == icon_) {
        return;
    }
    icon_ = icon;
    if (backend() != 0) {
        UiLock lock(*backend());

        backend()->set_icon(handle(), icon_);
    }
}

Backend::Handle IconButton::create(Backend &backend, int command)
{
    return backend.create_icon_button(bounds(), icon_, command);
}

void IconButton::activate()
{
    clicked.emit();
}

} // namespace pp

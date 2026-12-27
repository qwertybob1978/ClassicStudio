/* The Backend of PanelsPP over the DOS desktop. */
#include "dwm_backend.hpp"

#include <string.h>

extern "C" {
#include "lvgl.h"
#include "dwm_internal.h"
}

namespace pp
{

namespace
{

lv_obj_t *object(Backend::Handle handle)
{
    return static_cast<lv_obj_t *>(handle);
}

/* A slider was moved: tell the window like a button press, with its command number. */
void on_slider(lv_event_t *event)
{
    lv_obj_t *slider = lv_event_get_target(event);
    DwmWindow *window = static_cast<DwmWindow *>(lv_event_get_user_data(event));
    long command = reinterpret_cast<long>(lv_obj_get_user_data(slider));

    dwm_post(window, DWM_EV_COMMAND, static_cast<int>(command), 0, 0);
}

} // namespace

bool DwmBackend::open(const char *title, int width, int height)
{
    window_ = dwm_open(title, width, height);
    return window_ != 0;
}

void DwmBackend::set_title(const char *title)
{
    dwm_title(window_, title);
}

Backend::Handle DwmBackend::create_label(int x, int y, const char *text)
{
    return dwm_label(window_, x, y, text);
}

Backend::Handle DwmBackend::create_button(const Rect &bounds, const char *text, int command)
{
    return dwm_button(window_, bounds.x, bounds.y, bounds.width, bounds.height, text, command);
}

Backend::Handle DwmBackend::create_slider(const Rect &bounds, int low, int high, int command)
{
    lv_obj_t *slider = lv_slider_create(object(dwm_client(window_)));

    if (slider != 0) {
        set_bounds(slider, bounds);
        lv_slider_set_range(slider, low, high);
        lv_obj_set_user_data(slider, reinterpret_cast<void *>(static_cast<long>(command)));
        lv_obj_add_event_cb(slider, on_slider, LV_EVENT_VALUE_CHANGED, window_);
    }
    return slider;
}

Backend::Handle DwmBackend::create_bar(const Rect &bounds, int low, int high)
{
    lv_obj_t *bar = lv_bar_create(object(dwm_client(window_)));

    if (bar != 0) {
        set_bounds(bar, bounds);
        lv_bar_set_range(bar, low, high);
    }
    return bar;
}

int DwmBackend::value(Handle widget)
{
    /* A slider is a bar with a knob, so one call reads both. */
    return static_cast<int>(lv_bar_get_value(object(widget)));
}

void DwmBackend::set_value(Handle widget, int value)
{
    lv_bar_set_value(object(widget), value, LV_ANIM_OFF);
}

void DwmBackend::set_label_text(Handle label, const char *text)
{
    dwm_set_text(label, text);
}

void DwmBackend::set_button_text(Handle button, const char *text)
{
    /* The desktop's button holds one label, as wide as its text and centred. */
    lv_obj_t *label = lv_obj_get_child(object(button), 0);
    int room = lv_obj_get_width(object(button)) - 2;
    int width = static_cast<int>(strlen(text)) * 8;

    lv_label_set_text(label, text);
    lv_obj_set_width(label, static_cast<lv_coord_t>(room > 0 && width > room ? room : width));
    lv_obj_center(label);
}

void DwmBackend::set_bounds(Handle widget, const Rect &bounds)
{
    lv_obj_set_pos(object(widget), static_cast<lv_coord_t>(bounds.x),
                   static_cast<lv_coord_t>(bounds.y));
    if (bounds.width > 0 && bounds.height > 0) {
        lv_obj_set_size(object(widget), static_cast<lv_coord_t>(bounds.width),
                        static_cast<lv_coord_t>(bounds.height));
    }
}

void DwmBackend::set_visible(Handle widget, bool visible)
{
    if (visible) {
        lv_obj_clear_flag(object(widget), LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(object(widget), LV_OBJ_FLAG_HIDDEN);
    }
}

void DwmBackend::set_enabled(Handle widget, bool enabled)
{
    if (enabled) {
        lv_obj_clear_state(object(widget), LV_STATE_DISABLED);
    } else {
        lv_obj_add_state(object(widget), LV_STATE_DISABLED);
    }
}

Event::Type DwmBackend::wait(Event &event, long milliseconds)
{
    DwmEvent received;

    event = Event();
    switch (dwm_wait(window_, &received, milliseconds)) {
        case DWM_EV_KEY:
            event.type = Event::KEY;
            break;
        case DWM_EV_CLICK:
            event.type = Event::CLICK;
            break;
        case DWM_EV_COMMAND:
            event.type = Event::COMMAND;
            break;
        case DWM_EV_RESIZE:
            event.type = Event::RESIZE;
            break;
        case DWM_EV_CLOSE:
            event.type = Event::CLOSE;
            break;
        default:
            return Event::NONE;
    }
    event.code = received.code;
    event.x = received.x;
    event.y = received.y;
    return event.type;
}

void DwmBackend::refuse_close()
{
    dwm_close_refuse(window_);
}

unsigned long DwmBackend::now()
{
    return lv_tick_get();
}

void DwmBackend::lock()
{
    dwm_lock();
}

void DwmBackend::unlock()
{
    dwm_unlock();
}

} // namespace pp

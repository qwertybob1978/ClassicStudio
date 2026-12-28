/* The Backend of PanelsPP over the DOS desktop. */
#include "dwm_backend.hpp"

#include <string.h>

extern "C" {
#include <bios.h> /* the Amiga's stand-in has no linkage guard of its own */
}

/* LVGL's inline functions narrow numbers, which -we would stop at: quiet for its headers only. */
#pragma disable_message(389, 716)
extern "C" {
#include "lvgl.h"
#include "dwm_internal.h"
#include "dwm_icon.h"
#include "dwm_video.h"
}
#pragma enable_message(389, 716)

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

const unsigned char icons[] = {
    DWM_ICON_UP,      DWM_ICON_DRIVE,     DWM_ICON_COPY,        DWM_ICON_PASTE,  DWM_ICON_DELETE,
    DWM_ICON_PAGE_UP, DWM_ICON_PAGE_DOWN, DWM_ICON_FILE,        DWM_ICON_FOLDER, DWM_ICON_PREV,
    DWM_ICON_PLAY,    DWM_ICON_PAUSE,     DWM_ICON_STOP,        DWM_ICON_NEXT,   DWM_ICON_REPEAT,
    DWM_ICON_VOLUME,  DWM_ICON_NEW,       DWM_ICON_FOLDER_OPEN, DWM_ICON_SAVE,   DWM_ICON_SUM,
    DWM_ICON_LEFT,    DWM_ICON_RIGHT,     DWM_ICON_DECK};

/* The painter of one draw event: LVGL's drawing, in the canvas's coordinates. */
class LvPainter : public Painter
{
  public:
    LvPainter(lv_event_t *event) : ctx_(lv_event_get_draw_ctx(event))
    {
        lv_obj_get_coords(lv_event_get_target(event), &area_);
    }

    virtual int width() const
    {
        return lv_area_get_width(&area_);
    }
    virtual int height() const
    {
        return lv_area_get_height(&area_);
    }
    virtual bool mono() const
    {
        return dwm_video_depth() == 1;
    }
    virtual void fill(const Rect &area, int ink)
    {
        lv_draw_rect_dsc_t box;
        lv_area_t place;

        if (area.width <= 0 || area.height <= 0) {
            return;
        }
        place_of(area.x, area.y, area.width, area.height, place);
        lv_draw_rect_dsc_init(&box);
        box.bg_color = colour(ink);
        lv_draw_rect(ctx_, &box, &place);
    }
    virtual void text(int x, int y, const char *text, int ink)
    {
        lv_draw_label_dsc_t label;
        lv_area_t place;

        if (x >= width() || y >= height()) {
            return;
        }
        place_of(x, y, width() - x + 400, 9, place); /* wide: never wrapped; the parent clips */
        lv_draw_label_dsc_init(&label);
        label.font = LV_FONT_DEFAULT;
        label.color = colour(ink);
        lv_draw_label(ctx_, &label, &place, text, NULL);
    }
    virtual void boxed_text(const Rect &area, const char *text, int ink)
    {
        lv_draw_label_dsc_t label;
        lv_area_t place;
        lv_area_t clip;
        const lv_area_t *outer = ctx_->clip_area;

        if (area.width <= 0 || area.height <= 0) {
            return;
        }
        place_of(area.x, area.y, area.width, area.height, place);
        if (!_lv_area_intersect(&clip, outer, &place)) {
            return;
        }
        lv_draw_label_dsc_init(&label);
        label.font = LV_FONT_DEFAULT;
        label.color = colour(ink);
        label.flag = LV_TEXT_FLAG_EXPAND; /* one line, however narrow the box */
        ctx_->clip_area = &clip;
        lv_draw_label(ctx_, &label, &place, text, NULL);
        ctx_->clip_area = outer;
    }
    virtual void line(int x1, int y1, int x2, int y2, int ink)
    {
        lv_draw_line_dsc_t pen;
        lv_point_t from;
        lv_point_t to;

        from.x = static_cast<lv_coord_t>(area_.x1 + x1);
        from.y = static_cast<lv_coord_t>(area_.y1 + y1);
        to.x = static_cast<lv_coord_t>(area_.x1 + x2);
        to.y = static_cast<lv_coord_t>(area_.y1 + y2);
        lv_draw_line_dsc_init(&pen);
        pen.color = colour(ink);
        pen.width = 1;
        lv_draw_line(ctx_, &pen, &from, &to);
    }
    virtual void circle(int x, int y, int radius, int ink)
    {
        lv_draw_rect_dsc_t ring;
        lv_area_t place;

        place_of(x - radius, y - radius, radius * 2 + 1, radius * 2 + 1, place);
        lv_draw_rect_dsc_init(&ring);
        ring.bg_opa = LV_OPA_TRANSP;
        ring.radius = LV_RADIUS_CIRCLE;
        ring.border_width = 1;
        ring.border_color = colour(ink);
        lv_draw_rect(ctx_, &ring, &place);
    }
    virtual void icon(int x, int y, Icon icon, int size, int ink)
    {
        const unsigned char *const *set = size > 12 ? dwm_icons_16 : dwm_icons_12;

        dwm_icon_draw(ctx_, static_cast<lv_coord_t>(area_.x1 + x),
                      static_cast<lv_coord_t>(area_.y1 + y), set[icons[icon]], size > 12 ? 16 : 12,
                      colour(ink));
    }

  private:
    static lv_color_t colour(int ink)
    {
        lv_color_t result;

        result.full =
            static_cast<unsigned char>(ink >= 0                 ? ink
                                       : ink == INK_FACE        ? dwm_theme[DWM_C_FACE]
                                       : ink == INK_TEXT        ? dwm_theme[DWM_C_TEXT]
                                       : ink == INK_SELECT      ? dwm_theme[DWM_C_SELECT]
                                       : ink == INK_SELECT_TEXT ? dwm_theme[DWM_C_SELECTTEXT]
                                       : ink == INK_LIGHT       ? dwm_theme[DWM_C_LIGHT]
                                                                : dwm_theme[DWM_C_SHADOW]);
        return result;
    }
    void place_of(int x, int y, int w, int h, lv_area_t &place) const
    {
        place.x1 = static_cast<lv_coord_t>(area_.x1 + x);
        place.y1 = static_cast<lv_coord_t>(area_.y1 + y);
        place.x2 = static_cast<lv_coord_t>(place.x1 + w - 1);
        place.y2 = static_cast<lv_coord_t>(place.y1 + h - 1);
    }

    lv_draw_ctx_t *ctx_;
    lv_area_t area_;
};

void on_paint(lv_event_t *event)
{
    PaintSource *source = static_cast<PaintSource *>(lv_event_get_user_data(event));
    LvPainter painter(event);

    source->paint(painter);
}

} // namespace

Backend::Handle DwmBackend::create_canvas(const Rect &bounds, PaintSource &source)
{
    lv_obj_t *canvas = lv_obj_create(object(dwm_client(window_)));

    if (canvas != 0) {
        lv_obj_remove_style_all(canvas);
        lv_obj_clear_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(canvas, LV_OBJ_FLAG_SCROLLABLE);
        set_bounds(canvas, bounds);
        lv_obj_add_event_cb(canvas, on_paint, LV_EVENT_DRAW_MAIN, &source);
    }
    return canvas;
}

void DwmBackend::redraw(Handle canvas)
{
    lv_obj_invalidate(object(canvas));
}

Backend::Handle DwmBackend::create_icon_button(const Rect &bounds, Icon icon, int command)
{
    return dwm_icon_button(window_, bounds.x, bounds.y, bounds.width, bounds.height, icons[icon],
                           command);
}

void DwmBackend::set_icon(Handle button, Icon icon)
{
    /* The picture is the button's last child. */
    dwm_icon_change(lv_obj_get_child(object(button), -1), icons[icon]);
}

unsigned long DwmBackend::time_of_day()
{
    long ticks = 0;

    _bios_timeofday(_TIME_GETCLOCK, &ticks);
    return static_cast<unsigned long>(ticks) * 10ul / 182ul; /* 18.2 ticks a second */
}

bool DwmBackend::open(const char *title, int width, int height)
{
    window_ = dwm_open(title, width, height);
    return window_ != 0;
}

void DwmBackend::screen_size(int &width, int &height)
{
    width = dwm_screen()->width;
    height = dwm_screen()->height;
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

int DwmBackend::pointer(int &x, int &y)
{
    return dwm_pointer(window_, &x, &y);
}

void DwmBackend::sleep(unsigned milliseconds)
{
    dwm_sleep(milliseconds);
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

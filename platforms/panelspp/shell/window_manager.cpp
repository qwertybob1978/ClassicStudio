#include "shell.hpp"

#if defined(__386__)
#define _fmemset memset
#endif

namespace ppshell {

// model.hpp repeats a few of the desktop's numbers so that the PC tests need no kernel or LVGL.
typedef char check_model_constants[kTitleHeight == DWM_TITLE_HEIGHT && kItemHeight == DWM_ITEM_HEIGHT &&
                                           kBorder == DWM_BORDER && kGrip == DWM_GRIP && kMinWidth == DWM_MIN_WIDTH &&
                                           kMinHeight == DWM_MIN_HEIGHT && kEdgeLeft == EDGE_LEFT &&
                                           kEdgeRight == EDGE_RIGHT && kEdgeBottom == EDGE_BOTTOM
                                       ? 1
                                       : -1];

namespace {

int cursor_of(int edges)
{
    switch (shape_of(edges)) {
    case kSizeHorizontal: return DWM_CURSOR_SIZE_X;
    case kSizeVertical: return DWM_CURSOR_SIZE_Y;
    case kSizeNwse: return DWM_CURSOR_SIZE_NWSE;
    case kSizeNesw: return DWM_CURSOR_SIZE_NESW;
    default: return DWM_CURSOR_ARROW;
    }
}

DwmWindow *window_of(lv_event_t *e) { return static_cast<DwmWindow *>(lv_event_get_user_data(e)); }

} // namespace

void WindowManager::init()
{
    order_.clear();
    placement_.clear();
    sizing_edges_ = 0;
}

Frame WindowManager::frame_of(const DwmWindow *window)
{
    lv_area_t a;
    Frame frame;
    lv_obj_get_coords(window->frame, &a);
    frame.x = a.x1;
    frame.y = a.y1;
    frame.width = a.x2 - a.x1 + 1;
    frame.height = a.y2 - a.y1 + 1;
    return frame;
}

void WindowManager::style_titles()
{
    const DwmWindow *front = top();
    for (int i = 0; i < order_.count(); ++i) {
        DwmWindow *window = order_.at(i);
        if (window->title_bar == 0) continue;
        lv_obj_remove_style(window->title_bar, &desktop.theme.title_style, 0);
        lv_obj_remove_style(window->title_bar, &desktop.theme.title_off_style, 0);
        lv_obj_add_style(window->title_bar,
                         window == front ? &desktop.theme.title_style : &desktop.theme.title_off_style, 0);
        lv_obj_invalidate(window->title_bar);
    }
    desktop.bar.invalidate();
}

void WindowManager::focus(DwmWindow *window)
{
    if (window == 0 || !window->used) return;
    if (window == top() && !window->minimised) return;
    order_.raise(window);
    window->minimised = 0;
    lv_obj_clear_flag(window->frame, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(window->frame);
    style_titles();
}

void WindowManager::minimise(DwmWindow *window)
{
    if (window == 0) return;
    window->minimised = 1;
    lv_obj_add_flag(window->frame, LV_OBJ_FLAG_HIDDEN);
    style_titles();
}

void WindowManager::post(DwmWindow *window, int type, int code, int x, int y)
{
    DwmEvent event;
    if (window == 0 || window->queue == 0) return;
    event.type = static_cast<unsigned char>(type);
    event.code = code;
    event.x = x;
    event.y = y;
    if (type == DWM_EV_CLOSE) {
        window->closing = 1;
        window->close_tick = xTaskGetTickCount();
        (void)xQueueSendToFront(window->queue, &event, 0);
        return;
    }
    (void)xQueueSend(window->queue, &event, 0);
}

int WindowManager::pointer(DwmWindow *window, int *x, int *y)
{
    GuiMouseState mouse;
    lv_area_t area;
    int buttons = -1;
    if (window == 0 || !dwm_focused(window) || gui_mouse_poll(&mouse) != GUI_OK) return -1;
    desktop.lock();
    lv_obj_get_coords(window->client, &area);
    if (static_cast<int>(mouse.x) >= area.x1 && static_cast<int>(mouse.x) <= area.x2 &&
        static_cast<int>(mouse.y) >= area.y1 && static_cast<int>(mouse.y) <= area.y2) {
        *x = static_cast<int>(mouse.x) - area.x1;
        *y = static_cast<int>(mouse.y) - area.y1;
        buttons = mouse.buttons;
    }
    desktop.unlock();
    return buttons;
}

int WindowManager::wait(DwmWindow *window, DwmEvent *event, long milliseconds)
{
    const TickType_t ticks =
        milliseconds < 0 ? portMAX_DELAY
                         : static_cast<TickType_t>((milliseconds * static_cast<long>(configTICK_RATE_HZ) + 999L) / 1000L);
    event->type = DWM_EV_NONE;
    if (window == 0) {
        event->type = DWM_EV_CLOSE;
        return DWM_EV_CLOSE;
    }
    if (xQueueReceive(window->queue, event, ticks) != pdTRUE) event->type = DWM_EV_NONE;
    // Once asked to close, a window keeps saying so: programs with nested loops all get out.
    if (window->closing) event->type = DWM_EV_CLOSE;
    return event->type;
}

void WindowManager::on_close(lv_event_t *e) { desktop.windows.post(window_of(e), DWM_EV_CLOSE, 0, 0, 0); }
void WindowManager::on_minimise(lv_event_t *e) { desktop.windows.minimise(window_of(e)); }

void WindowManager::on_command(lv_event_t *e)
{
    lv_obj_t *button = lv_event_get_target(e);
    DwmWindow *window = window_of(e);
    desktop.windows.focus(window);
    desktop.windows.post(window, DWM_EV_COMMAND, static_cast<int>(reinterpret_cast<long>(lv_obj_get_user_data(button))), 0,
                         0);
}

void *WindowManager::command_button(DwmWindow *window, int x, int y, int width, int height, const char *text, int id)
{
    lv_obj_t *button = desktop.theme.button(window->client, x, y, width, height, text, on_command, window);
    lv_obj_set_user_data(button, reinterpret_cast<void *>(static_cast<long>(id)));
    return button;
}

// Moves a window by copying its picture on the card (S3) and redrawing only what it uncovers. 0 when that cannot be
// done: no engine, the window partly off the screen, or something on top of it.
int WindowManager::move_on_card(DwmWindow *window, int x, int y)
{
#ifdef __amigaos__
    (void)window;
    (void)x;
    (void)y;
    return 0;
#else
    lv_disp_t *disp = lv_disp_get_default();
    lv_area_t old, strip;
    lv_point_t at = { 0, 0 };
    lv_indev_t *indev = lv_indev_get_act();
    const ScreenSize screen = desktop.size();

    if (!dwm_video_accelerated() || window != top() || desktop.menu.is_open()) return 0;
    lv_obj_get_coords(window->frame, &old);
    const int width = lv_area_get_width(&old);
    const int height = lv_area_get_height(&old);
    const int dx = x - old.x1;
    const int dy = y - old.y1;
    if (dx == 0 && dy == 0) return 0;
    if (old.x1 < 0 || old.y1 < screen.menu_height || old.x2 >= screen.width || old.y2 >= screen.height) return 0;
    if (x < 0 || x + width > screen.width || y + height > screen.height) return 0;

    outline_.remove();
    lv_refr_now(disp); // the screen without the outline
    if (!dwm_video_move(old.x1, old.y1, width, height, x, y)) return 0;
    lv_disp_enable_invalidation(disp, false);
    lv_obj_set_pos(window->frame, static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y));
    lv_obj_update_layout(window->frame);
    lv_disp_enable_invalidation(disp, true);
    // What the window covered and no longer does: a strip beside and one above or below the new place.
    if (dx != 0) {
        strip = old;
        if (dx > 0) strip.x2 = static_cast<lv_coord_t>(LV_MIN(old.x2, x - 1));
        else strip.x1 = static_cast<lv_coord_t>(LV_MAX(old.x1, x + width));
        lv_obj_invalidate_area(lv_scr_act(), &strip);
    }
    if (dy != 0) {
        strip = old;
        if (dy > 0) strip.y2 = static_cast<lv_coord_t>(LV_MIN(old.y2, y - 1));
        else strip.y1 = static_cast<lv_coord_t>(LV_MAX(old.y1, y + height));
        lv_obj_invalidate_area(lv_scr_act(), &strip);
    }
    // The pointer was part of the picture: redraw where it is and where its copy went.
    if (indev != 0) lv_indev_get_point(indev, &at);
    for (int i = 0; i < 2; ++i) {
        strip.x1 = static_cast<lv_coord_t>(at.x + i * dx - 16);
        strip.y1 = static_cast<lv_coord_t>(at.y + i * dy - 16);
        strip.x2 = static_cast<lv_coord_t>(strip.x1 + 32);
        strip.y2 = static_cast<lv_coord_t>(strip.y1 + 32);
        lv_obj_invalidate_area(lv_scr_act(), &strip);
    }
    return 1;
#endif
}

void WindowManager::on_title_drag(lv_event_t *e) { desktop.windows.drag(window_of(e), e); }

void WindowManager::drag(DwmWindow *window, lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_get_act();
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        focus(window);
        window->drag_x = lv_obj_get_x(window->frame);
        window->drag_y = lv_obj_get_y(window->frame);
        dwm_cursor_set(DWM_CURSOR_MOVE);
        return;
    }
    const int width = lv_obj_get_width(window->frame);
    if (code == LV_EVENT_PRESSING) {
        lv_point_t vector;
        if (indev == 0) return;
        lv_indev_get_vect(indev, &vector);
        if (vector.x == 0 && vector.y == 0) return;
        window->drag_x += vector.x;
        window->drag_y += vector.y;
    }
    int x = window->drag_x, y = window->drag_y;
    clamp_drag(desktop.size(), width, x, y);
    if (code == LV_EVENT_PRESSING) {
        outline_.show(x, y, width, lv_obj_get_height(window->frame));
        return;
    }
    if (outline_.visible() && !move_on_card(window, x, y)) // released after moving
        lv_obj_set_pos(window->frame, static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y));
    outline_.remove();
}

void WindowManager::resize(DwmWindow *window, int x, int width, int height)
{
    if (width == window->client_width && height == window->client_height) return;
    lv_obj_set_x(window->frame, static_cast<lv_coord_t>(x));
    lv_obj_set_size(window->frame, static_cast<lv_coord_t>(width + 2 * DWM_BORDER),
                    static_cast<lv_coord_t>(height + DWM_TITLE_HEIGHT + 1 + DWM_BORDER));
    lv_obj_set_width(window->title_bar, static_cast<lv_coord_t>(width));
    lv_obj_set_width(window->title_label, static_cast<lv_coord_t>(width - 43));
    lv_obj_set_x(window->minimise_button, static_cast<lv_coord_t>(width - 24));
    lv_obj_set_x(window->close_button, static_cast<lv_coord_t>(width - 12));
    lv_obj_set_size(window->client, static_cast<lv_coord_t>(width), static_cast<lv_coord_t>(height));
    window->client_width = width;
    window->client_height = height;
    post(window, DWM_EV_RESIZE, 0, width, height);
}

void WindowManager::on_frame(lv_event_t *e) { desktop.windows.size(window_of(e), e); }

// A border being dragged: like a moved window, only the outline follows until the button is let go.
void WindowManager::size(DwmWindow *window, lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_get_act();
    lv_point_t point;
    const lv_event_code_t code = lv_event_get_code(e);

    if (indev == 0 || lv_event_get_target(e) != window->frame) return;
    lv_indev_get_point(indev, &point);
    if (code == LV_EVENT_PRESSED) {
        focus(window);
        sizing_edges_ = edges_at(frame_of(window), point.x, point.y);
        sizing_from_ = point;
        if (sizing_edges_) dwm_cursor_set(cursor_of(sizing_edges_));
        return;
    }
    if (!sizing_edges_) return;
    Frame frame = frame_of(window);
    frame.x = lv_obj_get_x(window->frame);
    frame.y = lv_obj_get_y(window->frame);
    int x, width, height;
    sized(desktop.size(), frame, window->client_width, window->client_height, sizing_edges_, point.x - sizing_from_.x,
          point.y - sizing_from_.y, x, width, height);
    if (code == LV_EVENT_PRESSING) {
        if (outline_.visible() || point.x != sizing_from_.x || point.y != sizing_from_.y)
            outline_.show(x, frame.y, width + 2 * DWM_BORDER, height + DWM_TITLE_HEIGHT + 1 + DWM_BORDER);
        return;
    }
    if (outline_.visible()) resize(window, x, width, height);
    outline_.remove();
    sizing_edges_ = 0;
}

void WindowManager::on_client_press(lv_event_t *e)
{
    DwmWindow *window = window_of(e);
    lv_indev_t *indev = lv_indev_get_act();
    lv_point_t point;
    lv_area_t area;
    desktop.windows.focus(window);
    if (indev == 0) return;
    lv_indev_get_point(indev, &point);
    lv_obj_get_coords(window->client, &area);
    desktop.windows.post(window, DWM_EV_CLICK, 1, point.x - area.x1, point.y - area.y1);
}

void WindowManager::on_client_draw(lv_event_t *e) { desktop.windows.draw_client(window_of(e), e); }

// Copies the program's surface into the LVGL draw buffer (used when the window is covered or first drawn).
void WindowManager::draw_client(DwmWindow *window, lv_event_t *e)
{
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_area_t area, clip;

    if (window->bits == 0) return;
    dwm_memory_map(window->slot); // the surface may be in the program's EMS pages
    lv_obj_get_coords(window->client, &area);
    clip = *ctx->clip_area;
    if (clip.x1 < area.x1) clip.x1 = area.x1;
    if (clip.y1 < area.y1) clip.y1 = area.y1;
    if (clip.x2 > area.x2) clip.x2 = area.x2;
    if (clip.y2 > area.y2) clip.y2 = area.y2;
    if (clip.x2 - area.x1 >= window->surface_width)
        clip.x2 = static_cast<lv_coord_t>(area.x1 + window->surface_width - 1);
    if (clip.y2 - area.y1 >= window->surface_height)
        clip.y2 = static_cast<lv_coord_t>(area.y1 + window->surface_height - 1);
    const int buffer_width = lv_area_get_width(ctx->buf_area);
    if (clip.x1 > clip.x2) return;
    for (int y = clip.y1; y <= clip.y2; ++y) {
        const unsigned char __far *row =
            window->bits + static_cast<unsigned>(y - area.y1) * static_cast<unsigned>(window->stride);
        lv_color_t *out = static_cast<lv_color_t *>(ctx->buf) +
                          static_cast<unsigned>(y - ctx->buf_area->y1) * static_cast<unsigned>(buffer_width) +
                          static_cast<unsigned>(clip.x1 - ctx->buf_area->x1);
        if (dwm_mono) {
            dwm_mono_bits(ctx, static_cast<lv_coord_t>(y), clip.x1, clip.x2, row, area.x1);
            continue;
        }
        for (int x = clip.x1 - area.x1; x <= clip.x2 - area.x1; ++x, ++out)
            out->full = static_cast<unsigned char>(((row[x >> 3] >> (7 - (x & 7))) & 1) ? 255 : 0);
    }
}

void WindowManager::add_decorations(DwmWindow *window, int width, int icon)
{
    Theme &theme = desktop.theme;
    Theme::bevel(window->frame);
    lv_obj_set_style_pad_top(window->frame, 1, 0);
    lv_obj_set_style_pad_left(window->frame, DWM_BORDER, 0);
    lv_obj_set_style_pad_right(window->frame, DWM_BORDER, 0);
    lv_obj_set_style_pad_bottom(window->frame, DWM_BORDER, 0);
    lv_obj_add_event_cb(window->frame, on_frame, LV_EVENT_PRESSED, window);
    lv_obj_add_event_cb(window->frame, on_frame, LV_EVENT_PRESSING, window);
    lv_obj_add_event_cb(window->frame, on_frame, LV_EVENT_RELEASED, window);
    lv_obj_add_event_cb(window->frame, on_frame, LV_EVENT_PRESS_LOST, window);

    window->title_bar = Theme::box(window->frame, 0, 0, width, DWM_TITLE_HEIGHT, &theme.bar_style);
    lv_obj_add_flag(window->title_bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(window->title_bar, on_title_drag, LV_EVENT_PRESSED, window);
    lv_obj_add_event_cb(window->title_bar, on_title_drag, LV_EVENT_PRESSING, window);
    lv_obj_add_event_cb(window->title_bar, on_title_drag, LV_EVENT_RELEASED, window);
    lv_obj_add_event_cb(window->title_bar, on_title_drag, LV_EVENT_PRESS_LOST, window);
    (void)dwm_icon_create(window->title_bar, 1, 0, icon, DWM_ICON_SMALL);
    window->title_label = Theme::text(window->title_bar, 16, 2, window->title);
    lv_label_set_long_mode(window->title_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(window->title_label, static_cast<lv_coord_t>(width - 43));
    window->minimise_button = theme.button(window->title_bar, width - 24, 0, 12, 11, "_", on_minimise, window);
    window->close_button = theme.button(window->title_bar, width - 12, 0, 12, 11, "x", on_close, window);
}

DwmWindow *WindowManager::open(DwmSlot *slot, const char *title, int width, int height)
{
    DwmWindow *window = 0;
    const ScreenSize screen = desktop.size();
    const int work = screen.height - screen.menu_height;
    bool framed;

    for (int i = 0; i < DWM_MAX_WINDOWS; ++i)
        if (!windows_[i].used) {
            window = &windows_[i];
            break;
        }
    if (window == 0 || slot == 0) return 0;
    memset(window, 0, sizeof *window);
    window->queue = xQueueCreate(12, sizeof(DwmEvent));
    if (window->queue == 0) return 0;
    window->used = 1;
    window->slot = slot;
    strncpy(window->title, title, sizeof window->title - 1);
    if (width <= 0 || width > screen.width) width = screen.width;
    if (height <= 0 || height > work) height = work;
    int right = 0;
    for (int i = 0; i < order_.count(); ++i) {
        const int edge = lv_obj_get_x(order_.at(i)->frame) + lv_obj_get_width(order_.at(i)->frame);
        if (edge > right) right = edge;
    }
    const Frame frame = placement_.place(screen, width, height, right, framed);

    desktop.lock();
    window->frame = Theme::box(lv_scr_act(), frame.x, frame.y, frame.width, frame.height,
                               framed ? &desktop.theme.frame_style : &desktop.theme.plain_style);
    window->title_bar = 0;
    if (framed) add_decorations(window, width, slot->app->icon);
    window->client = Theme::box(window->frame, 0, framed ? DWM_TITLE_HEIGHT : 0, width, height,
                                &desktop.theme.plain_style);
    lv_obj_add_flag(window->client, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(window->client, on_client_press, LV_EVENT_PRESSED, window);
    lv_obj_add_event_cb(window->client, on_client_draw, LV_EVENT_DRAW_MAIN_END, window);
    window->client_width = width;
    window->client_height = height;
    order_.raise(window);
    slot->window = window;
    style_titles();
    desktop.unlock();
    return window;
}

void WindowManager::destroy(DwmWindow *window)
{
    if (window == 0 || !window->used) return;
    if (dwm_music_released != 0) dwm_music_released(window->slot);
    order_.remove(window);
    dwm_form_release(window->slot);
    lv_obj_del(window->frame);
    vQueueDelete(window->queue);
    window->queue = 0;
    window->used = 0;
    style_titles();
}

void WindowManager::retitle(DwmWindow *window, const char *title)
{
    if (window == 0) return;
    desktop.lock();
    strncpy(window->title, title, sizeof window->title - 1);
    if (window->title_label != 0) lv_label_set_text(window->title_label, window->title);
    desktop.bar.invalidate();
    desktop.unlock();
}

unsigned char __far *WindowManager::surface(DwmWindow *window, unsigned char __far *bits, int width, int height,
                                            int stride)
{
    if (window == 0) return 0;
    if (bits == 0) {
        bits = static_cast<unsigned char __far *>(dwm_alloc(static_cast<unsigned>(stride) * static_cast<unsigned>(height)));
        if (bits == 0) return 0;
        _fmemset(bits, 0, static_cast<unsigned>(stride) * static_cast<unsigned>(height));
    }
    desktop.lock();
    window->bits = bits;
    window->surface_width = width;
    window->surface_height = height;
    window->stride = stride;
    lv_obj_invalidate(window->client);
    desktop.unlock();
    return bits;
}

int WindowManager::shown_width(const DwmWindow *window) const
{
    return window->surface_width < window->client_width ? window->surface_width : window->client_width;
}

void WindowManager::copy_rows(DwmWindow *window, int left, int top_row, int bottom)
{
    const unsigned bytes = static_cast<unsigned>(shown_width(window) >> 3);
    const ScreenSize screen = desktop.size();
    if (bottom > window->client_height) bottom = window->client_height;
    for (int row = top_row; row < bottom; ++row) {
        const unsigned char __far *source =
            window->bits + static_cast<unsigned>(row) * static_cast<unsigned>(window->stride);
        const int y = lv_obj_get_y(window->frame) + lv_obj_get_y(window->client) + (window->title_bar != 0 ? 1 : 0) + row;
        if (y < screen.menu_height || y >= screen.height) continue;
        dwm_video_copy_row(static_cast<unsigned short>(y), static_cast<unsigned short>(left >> 3), source, bytes);
    }
}

void WindowManager::present(DwmWindow *window, int from, int to)
{
    lv_area_t area;
    if (window == 0 || window->bits == 0 || window->closing) return;
    if (from < 0) from = 0;
    if (to > window->surface_height) to = window->surface_height;
    if (from >= to) return;
    desktop.lock();
    if (!window->minimised) {
        lv_obj_get_coords(window->client, &area);
        if (window == top() && !desktop.menu.is_open() && (area.x1 & 7) == 0 && area.x1 >= 0 &&
            (window->surface_width & 7) == 0 && area.x1 + shown_width(window) <= desktop.size().width) {
            // The front window is not covered: its rows go straight to the screen.
            lv_area_t cursor;
            copy_rows(window, area.x1, from, to);
            dwm_bench_presented();
            if (dwm_cursor_area(&cursor) && cursor.x2 >= area.x1 && cursor.x1 <= area.x2 &&
                cursor.y2 >= area.y1 + from && cursor.y1 <= area.y1 + to)
                dwm_cursor_redraw();
        } else {
            lv_area_t changed = area;
            changed.y1 = static_cast<lv_coord_t>(area.y1 + from);
            changed.y2 = static_cast<lv_coord_t>(area.y1 + to - 1);
            lv_obj_invalidate_area(window->client, &changed);
        }
    }
    desktop.unlock();
}

void Outline::remove()
{
    for (int i = 0; i < 4; ++i) {
        if (edge_[i] != 0) lv_obj_del(edge_[i]);
        edge_[i] = 0;
    }
}

void Outline::show(int x, int y, int width, int height)
{
    for (int i = 0; i < 4; ++i)
        if (edge_[i] == 0) edge_[i] = Theme::box(lv_layer_top(), 0, 0, 1, 1, &desktop.theme.plain_style);
    for (int i = 0; i < 4; ++i) {
        lv_obj_set_pos(edge_[i], static_cast<lv_coord_t>(i == 3 ? x + width - 2 : x),
                       static_cast<lv_coord_t>(i == 1 ? y + height - 2 : y));
        lv_obj_set_size(edge_[i], static_cast<lv_coord_t>(i < 2 ? width : 2),
                        static_cast<lv_coord_t>(i < 2 ? 2 : height));
    }
}

} // namespace ppshell

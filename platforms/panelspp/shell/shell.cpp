// The shell task, input, start up and the C interface of dwm.h. The counterpart of dwm_shell.c.
#include "shell.hpp"

extern "C" {
DwmSlot dwm_slots[DWM_MAX_TASKS];
DwmSettings dwm_settings = { 0, 1, 0, 0, "auto", 0, { 0 }, "blaster", 0, -1, -1, 0 };
}

namespace ppshell {

Desktop desktop;

ScreenSize Desktop::size() const
{
    ScreenSize size;
    size.width = screen_.width;
    size.height = screen_.height;
    size.menu_height = screen_.menu_height;
    return size;
}

void Input::key(int key)
{
    DwmWindow *top = desktop.windows.top();
    if (desktop.menu.is_open()) {
        desktop.menu.key(key);
        return;
    }
    switch (key) {
    case DWM_KEY_F10: desktop.menu.toggle(); return;
    case DWM_KEY_F6:
        if (desktop.windows.count() > 1 || (desktop.windows.count() == 1 && desktop.windows.at(0)->minimised))
            desktop.windows.focus(desktop.windows.at(0));
        return;
    case DWM_KEY_F9: desktop.windows.minimise(top); return;
    case DWM_KEY_ALT_F4:
        if (top != 0) desktop.windows.post(top, DWM_EV_CLOSE, 0, 0, 0);
        return;
    default: break;
    }
    if (top != 0) desktop.windows.post(top, DWM_EV_KEY, key, 0, 0);
    else if (key == 13) desktop.menu.toggle();
}

// What the pointer is over: the cursor shape, the highlighted Start menu entry, and closing the menu or a message by
// clicking elsewhere.
void Input::track(const GuiMouseState &mouse, bool pressed)
{
    lv_point_t point;
    point.x = static_cast<lv_coord_t>(mouse.x);
    point.y = static_cast<lv_coord_t>(mouse.y);
    if (pressed) desktop.message.dismiss();
    desktop.menu.pointer(point.x, point.y, point.x != last_.x || point.y != last_.y, pressed,
                         desktop.screen().menu_height);
    last_ = point;
    if (mouse.buttons & GUI_MOUSE_LEFT) return; // a drag keeps its cursor
    lv_obj_t *over = lv_indev_search_obj(lv_layer_top(), &point);
    if (over == 0 || over == lv_layer_top()) over = lv_indev_search_obj(lv_scr_act(), &point);
    for (int i = 0; i < desktop.windows.count(); ++i) {
        DwmWindow *window = desktop.windows.at(i);
        if (window->frame == over && window->title_bar != 0) {
            switch (shape_of(edges_at(WindowManager::frame_of(window), point.x, point.y))) {
            case kSizeHorizontal: dwm_cursor_set(DWM_CURSOR_SIZE_X); break;
            case kSizeVertical: dwm_cursor_set(DWM_CURSOR_SIZE_Y); break;
            case kSizeNwse: dwm_cursor_set(DWM_CURSOR_SIZE_NWSE); break;
            case kSizeNesw: dwm_cursor_set(DWM_CURSOR_SIZE_NESW); break;
            default: dwm_cursor_set(DWM_CURSOR_ARROW); break;
            }
            return;
        }
    }
    dwm_cursor_set(DWM_CURSOR_ARROW);
}

void Input::poll()
{
    GuiMouseState mouse;
    while (_bios_keybrd(_KEYBRD_READY) != 0) {
        const unsigned value = _bios_keybrd(_KEYBRD_READ);
        const unsigned ascii = value & 0xFF, scan = value >> 8;
        key((ascii == 0 || ascii == 0xE0) ? static_cast<int>(0x100 | scan) : static_cast<int>(ascii));
    }
    if (gui_mouse_poll(&mouse) != GUI_OK) return;
    track(mouse, (mouse.buttons & ~buttons_) != 0);
    if ((mouse.buttons & GUI_MOUSE_RIGHT) && !(buttons_ & GUI_MOUSE_RIGHT)) {
        DwmWindow *top = desktop.windows.top();
        if (top != 0 && top->used) {
            lv_area_t area;
            lv_obj_get_coords(top->client, &area);
            if (static_cast<int>(mouse.x) >= area.x1 && static_cast<int>(mouse.x) <= area.x2 &&
                static_cast<int>(mouse.y) >= area.y1 && static_cast<int>(mouse.y) <= area.y2)
                desktop.windows.post(top, DWM_EV_CLICK, 2, static_cast<int>(mouse.x) - area.x1,
                                     static_cast<int>(mouse.y) - area.y1);
        }
    }
    buttons_ = mouse.buttons;
}

// The desktop: black, a sparse grid of dots, or grey (every other pixel).
void Desktop::on_desktop_draw(lv_event_t *e)
{
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    if (dwm_settings.pattern == 0) return;
    const int step = dwm_settings.pattern == 1 ? 8 : 2;
    const int row_step = dwm_settings.pattern == 1 ? 6 : 1;
    const int width = lv_area_get_width(ctx->buf_area);
    const int colour = dwm_settings.pattern == 1 ? DWM_C_LIGHT : DWM_C_SHADOW;
    for (int y = ctx->clip_area->y1; y <= ctx->clip_area->y2; ++y) {
        lv_color_t *row = static_cast<lv_color_t *>(ctx->buf) +
                          static_cast<unsigned>(y - ctx->buf_area->y1) * static_cast<unsigned>(width);
        if (y % row_step) continue;
        if (dwm_mono) {
            dwm_mono_dots(ctx, static_cast<lv_coord_t>(y), ctx->clip_area->x1, ctx->clip_area->x2, Theme::ink(colour),
                          static_cast<unsigned char>(dwm_settings.pattern == 1 ? 0x80 : y & 1 ? 0x55 : 0xAA));
            continue;
        }
        int x = (ctx->clip_area->x1 / step) * step + (dwm_settings.pattern == 2 ? (y & 1) : 0);
        if (x < ctx->clip_area->x1) x += step;
        for (; x <= ctx->clip_area->x2; x += step) row[x - ctx->buf_area->x1] = Theme::ink(colour);
    }
}

void Desktop::refresh()
{
    lock();
    bar.invalidate();
    lv_obj_invalidate(lv_scr_act());
    unlock();
}

void Desktop::build()
{
    lv_obj_t *root = lv_scr_act();
    dwm_lvgl_initialize();
    theme.init();
    lv_obj_remove_style_all(root);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    theme.apply();
    lv_obj_add_event_cb(root, on_desktop_draw, LV_EVENT_DRAW_MAIN_END, 0);
    windows.init();
    menu.init();
    message.init();
    input.init();
    bar.init();
}

void Desktop::loop()
{
    unsigned long remainder = 0;
    int waited = 0;

#ifndef __amigaos__
    // The kernel port programs the timer as a square wave, whose count cannot be read back usefully.
    const unsigned divisor = static_cast<unsigned>(1193180UL / configTICK_RATE_HZ);
    _disable();
    outp(0x43, 0x34);
    outp(0x40, divisor & 0xFF);
    outp(0x40, divisor >> 8);
    _enable();
#endif
    lock();
    programs.autostart();
    unlock();
    TickType_t last = xTaskGetTickCount();
    for (;;) {
        lock();
        const TickType_t now = xTaskGetTickCount();
        remainder += static_cast<unsigned long>(static_cast<TickType_t>(now - last)) * 1000UL;
        last = now;
        lv_tick_inc(static_cast<uint32_t>(remainder / configTICK_RATE_HZ));
        remainder %= configTICK_RATE_HZ;
        input.poll();
        dwm_script_step();
        programs.reap();
        message.expire(now);
        bar.update();
        lv_timer_handler();
        if (quitting_ && (programs.close_all() == 0 || ++waited > 10 * configTICK_RATE_HZ)) {
            unlock();
            vTaskEndScheduler();
        }
        unlock();
        vTaskDelay(1);
    }
}

void Desktop::task(void *) { desktop.loop(); }

#ifndef __amigaos__
namespace {
// A drive without a disk must not ask "Abort, Retry, Fail?" across the graphics screen: the call just fails.
int __far no_critical_prompt(unsigned, unsigned, unsigned __far *) { return _HARDERR_FAIL; }
} // namespace
#endif

int Desktop::run(int argc, char **argv)
{
    const char *video = 0;
#if defined(__386__)
    void(__interrupt __far * critical)() = _dos_getvect(0x24); // put back at the end: the extender checks it
#endif
#ifndef __amigaos__
    _harderr(no_critical_prompt);
    // Ctrl-C and Ctrl-Break would leave DOS in the middle of a sound card's transfer and interrupt.
    signal(SIGINT, SIG_IGN);
    signal(SIGBREAK, SIG_IGN);
#endif
    dwm_settings_load();
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] != '/' && argv[i][0] != '-') continue;
        if ((argv[i][1] == 's' || argv[i][1] == 'S') && i + 1 < argc) dwm_script_open(argv[++i]);
        else if ((argv[i][1] == 'v' || argv[i][1] == 'V') && argv[i][2] == ':') video = argv[i] + 3;
#ifndef __amigaos__
        else if (stricmp(argv[i] + 1, "noaccel") == 0) dwm_video_no_acceleration = 1;
#endif
    }
    if (!dwm_video_select(video != 0 ? video : dwm_settings.video)) {
        puts("DWM: no graphics display. MDA is text only; otherwise use /v:hercules, cga, olivetti, t3100, compaq, ega,");
        puts("     vga, svga800, svga256, svga256-800, genius or wyse700.");
        return 1;
    }
    dwm_memory_initialize();
    dwm_sound_initialize();
    dwm_palette_load("PANELS.PAL");
    if (gui_initialize() != GUI_OK) {
        gui_shutdown();
        dwm_memory_shutdown();
        puts("DWM: the display could not be initialised.");
        return 1;
    }
    dwm_video_palette();
    dwm_mono_install();
    screen_.width = GUI_WIDTH;
    screen_.height = GUI_HEIGHT;
    screen_.display = dwm_video_title();
    screen_.menu_height = DWM_MENU_HEIGHT;
    gui_set_escape_exits(0);
    mutex_ = xSemaphoreCreateRecursiveMutex();
    build();
    dwm_cursor_initialize();
    if (mutex_ == 0 || xTaskCreate(task, "Shell", 3072, 0, 2, &task_) != pdPASS) {
        gui_shutdown();
        puts("DWM: not enough memory.");
        return 1;
    }
    vTaskStartScheduler();
    dwm_sound_shutdown();
    gui_shutdown();
    dwm_memory_shutdown();
    dwm_script_close();
#if defined(__386__)
    _dos_setvect(0x24, critical);
#endif
    puts("Panels closed.");
    return 0;
}

} // namespace ppshell

using ppshell::desktop;

extern "C" {

void dwm_bevel(lv_obj_t *obj) { ppshell::Theme::bevel(obj); }
void dwm_lock(void) { desktop.lock(); }
void dwm_unlock(void) { desktop.unlock(); }
const DwmScreen *dwm_screen(void) { return &desktop.screen(); }
DwmSlot *dwm_self(void) { return desktop.programs.self(); }
DwmWindow *dwm_top_window(void) { return desktop.windows.top(); }

int dwm_focused(DwmWindow *window)
{
    return window != 0 && window == desktop.windows.top() && !desktop.menu.is_open();
}

void dwm_focus(DwmWindow *window) { desktop.windows.focus(window); }
void dwm_post(DwmWindow *window, int type, int code, int x, int y) { desktop.windows.post(window, type, code, x, y); }
int dwm_pointer(DwmWindow *window, int *x, int *y) { return desktop.windows.pointer(window, x, y); }

DwmWindow *dwm_open(const char *title, int width, int height)
{
    return desktop.windows.open(desktop.programs.self(), title, width, height);
}

void dwm_title(DwmWindow *window, const char *title) { desktop.windows.retitle(window, title); }
void *dwm_client(DwmWindow *window) { return window->client; }

void *dwm_label(DwmWindow *window, int x, int y, const char *text)
{
    return ppshell::Theme::text(window->client, x, y, text);
}

void *dwm_button(DwmWindow *window, int x, int y, int width, int height, const char *text, int id)
{
    return desktop.windows.command_button(window, x, y, width, height, text, id);
}

void *dwm_icon_button(DwmWindow *window, int x, int y, int width, int height, int icon, int id)
{
    lv_obj_t *button = static_cast<lv_obj_t *>(desktop.windows.command_button(window, x, y, width, height, "", id));
    (void)dwm_icon_create(button, (width - DWM_ICON_LARGE) / 2, (height - DWM_ICON_LARGE) / 2, icon, DWM_ICON_LARGE);
    return button;
}

void *dwm_icon_label(DwmWindow *window, int x, int y, int icon, int size)
{
    return dwm_icon_create(window->client, x, y, icon, size);
}

void dwm_set_text(void *label, const char *text)
{
    lv_obj_t *obj = static_cast<lv_obj_t *>(label);
    if (strcmp(lv_label_get_text(obj), text) != 0) lv_label_set_text(obj, text);
}

int dwm_wait(DwmWindow *window, DwmEvent *event, long milliseconds)
{
    return desktop.windows.wait(window, event, milliseconds);
}

void dwm_close_refuse(DwmWindow *window)
{
    if (window != 0) window->closing = 0;
}

void dwm_sleep(unsigned milliseconds)
{
    vTaskDelay(static_cast<TickType_t>((static_cast<long>(milliseconds) * configTICK_RATE_HZ + 999L) / 1000L));
}

unsigned char __far *dwm_surface(DwmWindow *window, unsigned char __far *bits, int width, int height, int stride)
{
    return desktop.windows.surface(window, bits, width, height, stride);
}

void dwm_present(DwmWindow *window, int top, int bottom) { desktop.windows.present(window, top, bottom); }

void __far *dwm_alloc(unsigned size)
{
    DwmSlot *slot = desktop.programs.self();
    return slot == 0 ? 0 : dwm_memory_alloc(slot, size);
}

void dwm_exit(void) { desktop.programs.exit_current(); }
DwmSlot *dwm_running(const DwmApp *app) { return desktop.programs.running(app); }
int dwm_launch(const DwmApp *app) { return desktop.programs.launch(app); }
void dwm_end(DwmSlot *slot) { desktop.programs.end(slot); }
void dwm_message(const char *text) { desktop.message.show(text); }
void dwm_refresh_screen(void) { desktop.refresh(); }
void dwm_apply_colours(void) { desktop.theme.apply(); }
void dwm_key(int key) { desktop.input.key(key); }
void dwm_quit(void) { desktop.quit(); }

} // extern "C"

int main(int argc, char **argv) { return ppshell::desktop.run(argc, argv); }

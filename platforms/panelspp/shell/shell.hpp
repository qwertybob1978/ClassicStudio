// The Panels desktop shell as C++ classes: the screen's look, the windows, the running programs, the menu bar, the
// Start menu and the input. It implements the same C interface as platforms/dos/desktop/dwm_shell.c (dwm.h and
// dwm_internal.h), so the same programs run on either. Every object is static and has no constructor: init() sets it up.
#ifndef PP_SHELL_HPP
#define PP_SHELL_HPP

extern "C" {
#include <bios.h>
#include <dos.h>
#include <i86.h>
#include <malloc.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// LVGL's own headers assign wider values to narrower fields, which -we would stop at.
#if defined(__WATCOMC__)
#pragma disable_message(389, 716)
#endif
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "lvgl.h"
#include "gui.h"
#include "dwm_internal.h"
#include "dwm_video.h"
#include "dwm_cursor.h"
#include "dwm_icon.h"
#include "dwm_bench.h"
#include "dwm_mono.h"
#if defined(__WATCOMC__)
#pragma enable_message(389, 716)
#endif
#if defined(__386__)
#include "port32/flat.h"
#endif
}

#include "model.hpp"

namespace ppshell {

// Styles, the raised edge of Windows 95 and the small building blocks of the desktop.
class Theme {
public:
    void init();
    void apply();
    static lv_color_t ink(int which);
    static void bevel(lv_obj_t *obj);
    static lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, lv_style_t *style);
    static lv_obj_t *text(lv_obj_t *parent, int x, int y, const char *text);
    lv_obj_t *button(lv_obj_t *parent, int x, int y, int w, int h, const char *text, lv_event_cb_t cb, void *data);

    lv_style_t box_style, bar_style, inverse_style, plain_style, frame_style, title_style, title_off_style;

private:
    static void on_bevel(lv_event_t *e);
    void fill(lv_style_t &style, int back, int text);
};

// The outline that stands for a window while it is dragged or sized: redrawing the whole window at every step would
// be far too slow on an 8088.
class Outline {
public:
    void show(int x, int y, int width, int height);
    void remove();
    bool visible() const { return edge_[0] != 0; }

private:
    lv_obj_t *edge_[4];
};

// The windows: opening and closing them, their order, focus, dragging, sizing and what they show.
class WindowManager {
public:
    void init();
    DwmWindow *open(DwmSlot *slot, const char *title, int width, int height);
    void destroy(DwmWindow *window);
    void focus(DwmWindow *window);
    void minimise(DwmWindow *window);
    void retitle(DwmWindow *window, const char *title);
    DwmWindow *top() const { return order_.top(); }
    int count() const { return order_.count(); }
    DwmWindow *at(int index) const { return order_.at(index); }
    void post(DwmWindow *window, int type, int code, int x, int y);
    int pointer(DwmWindow *window, int *x, int *y);
    int wait(DwmWindow *window, DwmEvent *event, long milliseconds);
    void *command_button(DwmWindow *window, int x, int y, int width, int height, const char *text, int id);
    unsigned char __far *surface(DwmWindow *window, unsigned char __far *bits, int width, int height, int stride);
    void present(DwmWindow *window, int top, int bottom);
    static Frame frame_of(const DwmWindow *window);

private:
    static void on_close(lv_event_t *e);
    static void on_minimise(lv_event_t *e);
    static void on_command(lv_event_t *e);
    static void on_title_drag(lv_event_t *e);
    static void on_frame(lv_event_t *e);
    static void on_client_press(lv_event_t *e);
    static void on_client_draw(lv_event_t *e);
    void drag(DwmWindow *window, lv_event_t *e);
    void size(DwmWindow *window, lv_event_t *e);
    void draw_client(DwmWindow *window, lv_event_t *e);
    void add_decorations(DwmWindow *window, int width, int icon);
    void resize(DwmWindow *window, int x, int width, int height);
    int move_on_card(DwmWindow *window, int x, int y);
    void style_titles();
    int shown_width(const DwmWindow *window) const;
    void copy_rows(DwmWindow *window, int left, int top, int bottom);

    DwmWindow windows_[DWM_MAX_WINDOWS];
    ZOrder<DwmWindow, DWM_MAX_WINDOWS> order_;
    Placement placement_;
    Outline outline_;
    int sizing_edges_;
    lv_point_t sizing_from_;
};

// The programs, each a FreeRTOS task in one of the slots (dwm_slots).
class Programs {
public:
    DwmSlot *self() const;
    DwmSlot *running(const DwmApp *app) const;
    int launch(const DwmApp *app);
    void autostart();
    void end(DwmSlot *slot);
    void exit_current();
    // Deletes the programs that did not answer a close within three seconds.
    void reap();
    // Asks every program to close; the number still running.
    int close_all();

private:
    static void task(void *parameter);
    void forget(DwmSlot &slot);
};

class StartMenu {
public:
    void init() { menu_ = 0; }
    bool is_open() const { return menu_ != 0; }
    void toggle();
    void close();
    void key(int key);
    void pointer(int x, int y, bool moved, bool pressed, int menu_height);

private:
    static void on_item(lv_event_t *e);
    void select(int index);
    void run(int index);

    lv_obj_t *menu_;
    lv_obj_t *items_[DWM_MAX_MENU];
    MenuModel model_;
};

// The bar at the top: Start, a button for each running program, the close button of a full screen one and the clock.
class TaskBar {
public:
    void init();
    void invalidate() { dirty_ = true; }
    void update();

private:
    static void on_start(lv_event_t *e);
    static void on_task(lv_event_t *e);
    static void on_close(lv_event_t *e);
    void rebuild();
    void update_clock();

    lv_obj_t *bar_, *close_, *clock_;
    lv_obj_t *buttons_[DWM_MAX_WINDOWS];
    DwmWindow *button_window_[DWM_MAX_WINDOWS];
    TickType_t clock_read_;
    char clock_text_[12];
    bool dirty_;
};

// A line in a box in the middle of the screen, gone after three seconds or at a click.
class Message {
public:
    void init() { box_ = 0; }
    void show(const char *text);
    void dismiss();
    void expire(TickType_t now);

private:
    lv_obj_t *box_;
    TickType_t shown_at_;
};

// Keys and the pointer, on their way to the menu, the shell or the front program.
class Input {
public:
    void init() { buttons_ = 0; }
    void key(int key);
    void poll();

private:
    void track(const GuiMouseState &mouse, bool pressed);

    unsigned char buttons_;
    lv_point_t last_;
};

class Desktop {
public:
    int run(int argc, char **argv);
    void lock() { (void)xSemaphoreTakeRecursive(mutex_, portMAX_DELAY); }
    void unlock() { (void)xSemaphoreGiveRecursive(mutex_); }
    void refresh();
    void quit() { quitting_ = true; }
    const DwmScreen &screen() const { return screen_; }
    ScreenSize size() const;

    Theme theme;
    WindowManager windows;
    Programs programs;
    StartMenu menu;
    TaskBar bar;
    Message message;
    Input input;

private:
    static void task(void *parameter);
    static void on_desktop_draw(lv_event_t *e);
    void loop();
    void build();

    SemaphoreHandle_t mutex_;
    TaskHandle_t task_;
    DwmScreen screen_;
    bool quitting_;
};

extern Desktop desktop;

} // namespace ppshell

#endif

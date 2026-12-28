// The menu bar, the Start menu and the message box.
#include "shell.hpp"

#ifdef __amigaos__
#define EXIT_TITLE "Exit to AmigaDOS"
#else
#define EXIT_TITLE "Exit to DOS"
#endif

namespace ppshell {

void StartMenu::close()
{
    if (menu_ == 0) return;
    lv_obj_del(menu_);
    menu_ = 0;
}

void StartMenu::select(int index)
{
    if (menu_ == 0 || model_.count() == 0) return;
    lv_obj_remove_style(items_[model_.selected()], &desktop.theme.inverse_style, 0);
    model_.select(index);
    lv_obj_add_style(items_[model_.selected()], &desktop.theme.inverse_style, 0);
}

void StartMenu::run(int index)
{
    const bool exit = model_.is_exit(index);
    close();
    if (!exit) (void)desktop.programs.launch(&dwm_apps[index]);
    else desktop.quit();
}

void StartMenu::on_item(lv_event_t *e)
{
    desktop.menu.run(static_cast<int>(reinterpret_cast<long>(lv_event_get_user_data(e))));
}

void StartMenu::toggle()
{
    int programs = 0;
    if (menu_ != 0) {
        close();
        return;
    }
    while (dwm_apps[programs].id != 0 && programs < DWM_MAX_MENU - 1) ++programs;
    model_.open(programs);
    menu_ = Theme::box(lv_layer_top(), 0, desktop.screen().menu_height, 202, model_.count() * DWM_ITEM_HEIGHT + 2,
                       &desktop.theme.box_style);
    Theme::bevel(menu_);
    for (int i = 0; i < model_.count(); ++i) {
        const bool exit = model_.is_exit(i);
        items_[i] = Theme::box(menu_, 0, i * DWM_ITEM_HEIGHT, 200, DWM_ITEM_HEIGHT, &desktop.theme.plain_style);
        lv_obj_add_flag(items_[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(items_[i], on_item, LV_EVENT_CLICKED, reinterpret_cast<void *>(static_cast<long>(i)));
        (void)dwm_icon_create(items_[i], 3, 0, exit ? DWM_ICON_EXIT : dwm_apps[i].icon, DWM_ICON_SMALL);
        Theme::text(items_[i], 19, 2, exit ? EXIT_TITLE : dwm_apps[i].title);
    }
    select(0);
}

void StartMenu::key(int key)
{
    if (key == DWM_KEY_UP) select(model_.selected() - 1);
    else if (key == DWM_KEY_DOWN) select(model_.selected() + 1);
    else if (key == 13) run(model_.selected());
    else if (key == 27 || key == DWM_KEY_F10) close();
}

// The entry under a moving pointer is highlighted; a click elsewhere below the bar closes the menu.
void StartMenu::pointer(int x, int y, bool moved, bool pressed, int menu_height)
{
    lv_area_t a;
    if (menu_ == 0) return;
    lv_obj_get_coords(menu_, &a);
    if (x >= a.x1 && x <= a.x2 && y > a.y1 && y < a.y2) {
        const int entry = model_.entry_at(y - a.y1);
        if (moved && entry >= 0 && entry != model_.selected()) select(entry);
    } else if (pressed && y >= menu_height) {
        close();
    }
}

void TaskBar::on_start(lv_event_t *) { desktop.menu.toggle(); }

void TaskBar::on_task(lv_event_t *e)
{
    const int index = static_cast<int>(reinterpret_cast<long>(lv_event_get_user_data(e)));
    DwmWindow *window = desktop.bar.button_window_[index];
    desktop.menu.close();
    if (window == 0 || !window->used) return;
    if (window == desktop.windows.top()) desktop.windows.minimise(window);
    else desktop.windows.focus(window);
}

void TaskBar::on_close(lv_event_t *)
{
    DwmWindow *top = desktop.windows.top();
    if (top != 0) desktop.windows.post(top, DWM_EV_CLOSE, 0, 0, 0);
}

void TaskBar::init()
{
    const DwmScreen &screen = desktop.screen();
    bar_ = Theme::box(lv_layer_top(), 0, 0, screen.width, screen.menu_height, &desktop.theme.bar_style);
    desktop.theme.button(bar_, 0, 0, 48, screen.menu_height - 1, "Start", on_start, 0);
    close_ = desktop.theme.button(bar_, screen.width - 64, 0, 12, screen.menu_height - 1, "x", on_close, 0);
    clock_ = Theme::text(bar_, screen.width - 50, 2, "");
    for (int i = 0; i < DWM_MAX_WINDOWS; ++i) buttons_[i] = 0;
    clock_text_[0] = 0;
    dirty_ = true;
}

// A button for each running program, in the order of their task slots.
void TaskBar::rebuild()
{
    const DwmScreen &screen = desktop.screen();
    DwmWindow *top = desktop.windows.top();
    int i, count = 0;
    for (i = 0; i < DWM_MAX_WINDOWS; ++i) {
        if (buttons_[i] != 0) lv_obj_del(buttons_[i]);
        buttons_[i] = 0;
        button_window_[i] = 0;
    }
    for (i = 0; i < DWM_MAX_TASKS; ++i)
        if (dwm_slots[i].app != 0 && dwm_slots[i].window != 0) button_window_[count++] = dwm_slots[i].window;
    const int width = task_button_width(screen.width, count);
    for (i = 0; i < count; ++i) {
        buttons_[i] = desktop.theme.button(bar_, 52 + i * width, 0, width - 2, screen.menu_height - 1,
                                           button_window_[i]->title, on_task,
                                           reinterpret_cast<void *>(static_cast<long>(i)));
        if (button_window_[i] == top) lv_obj_add_style(buttons_[i], &desktop.theme.inverse_style, 0);
    }
    if (top != 0 && top->title_bar == 0) lv_obj_clear_flag(close_, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(close_, LV_OBJ_FLAG_HIDDEN);
    dirty_ = false;
}

// BIOS time (int 1Ah): DOS itself is not re-entrant and programs may be using it.
void TaskBar::update_clock()
{
    char now[12];
    unsigned long count = 0;
    const TickType_t ticks = xTaskGetTickCount();
    if (clock_text_[0] && static_cast<TickType_t>(ticks - clock_read_) < configTICK_RATE_HZ) return;
    clock_read_ = ticks;
    _bios_timeofday(_TIME_GETCLOCK, reinterpret_cast<long *>(&count));
    format_clock((count * 10UL) / 182UL, dwm_settings.clock12 != 0, now);
    if (strcmp(now, clock_text_) != 0) {
        strcpy(clock_text_, now);
        lv_label_set_text(clock_, clock_text_);
    }
}

void TaskBar::update()
{
    if (dirty_) rebuild();
    update_clock();
}

void Message::show(const char *text)
{
    const DwmScreen &screen = desktop.screen();
    desktop.lock();
    if (box_ != 0) lv_obj_del(box_);
    box_ = Theme::box(lv_layer_top(), (screen.width - 376) / 2, screen.height / 2 - 12, 376, 24,
                      &desktop.theme.box_style);
    lv_obj_center(Theme::text(box_, 0, 0, text));
    shown_at_ = xTaskGetTickCount();
    desktop.unlock();
}

void Message::dismiss()
{
    if (box_ == 0) return;
    lv_obj_del(box_);
    box_ = 0;
}

void Message::expire(TickType_t now)
{
    if (box_ != 0 && static_cast<TickType_t>(now - shown_at_) > 3 * configTICK_RATE_HZ) dismiss();
}

} // namespace ppshell

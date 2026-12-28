#include "shell.hpp"

namespace ppshell {

DwmSlot *Programs::self() const { return static_cast<DwmSlot *>(pvTaskGetThreadLocalStoragePointer(0, 0)); }

DwmSlot *Programs::running(const DwmApp *app) const
{
    for (int i = 0; i < DWM_MAX_TASKS; ++i)
        if (dwm_slots[i].app == app) return &dwm_slots[i];
    return 0;
}

void Programs::task(void *parameter)
{
    DwmSlot *slot = static_cast<DwmSlot *>(parameter);
    vTaskSetThreadLocalStoragePointer(0, 0, slot);
    dwm_memory_open(slot);
    slot->app->entry();
    desktop.programs.exit_current();
}

// One copy of each program: a second launch brings it to the front.
int Programs::launch(const DwmApp *app)
{
    DwmSlot *slot = running(app);
    if (slot != 0) {
        desktop.windows.focus(slot->window);
        return 1;
    }
    for (int i = 0; i < DWM_MAX_TASKS; ++i)
        if (dwm_slots[i].app == 0) {
            slot = &dwm_slots[i];
            break;
        }
    if (slot == 0) return 0;
    slot->app = app;
    slot->window = 0;
    if (xTaskCreate(task, app->id, app->stack_words, slot, 1, &slot->task) != pdPASS) {
        slot->app = 0;
        slot->task = 0;
        desktop.message.show("Not enough memory to start the program.");
        return 0;
    }
    desktop.bar.invalidate();
    return 1;
}

void Programs::autostart()
{
    for (int i = 0; dwm_apps[i].id != 0; ++i)
        if (dwm_apps[i].flags & DWM_APP_AUTOSTART) (void)launch(&dwm_apps[i]);
}

void Programs::forget(DwmSlot &slot)
{
    slot.window = 0;
    dwm_memory_close(&slot);
    slot.task = 0;
    slot.app = 0;
    desktop.bar.invalidate();
}

// Ask a program to close; one that does not answer within three seconds is deleted by reap().
void Programs::end(DwmSlot *slot)
{
    if (slot == 0 || slot->app == 0) return;
    if (slot->window != 0 && !slot->window->closing) desktop.windows.post(slot->window, DWM_EV_CLOSE, 0, 0, 0);
}

void Programs::exit_current()
{
    DwmSlot *slot = self();
    dwm_tone(0, 0, 0);
    dwm_tone(1, 0, 0);
    desktop.lock();
    desktop.windows.destroy(slot->window);
    forget(*slot);
    desktop.unlock();
    vTaskDelete(0);
}

void Programs::reap()
{
    const TickType_t now = xTaskGetTickCount();
    for (int i = 0; i < DWM_MAX_TASKS; ++i) {
        DwmSlot &slot = dwm_slots[i];
        if (slot.app == 0 || slot.window == 0 || !slot.window->closing) continue;
        if (static_cast<TickType_t>(now - slot.window->close_tick) < static_cast<TickType_t>(3 * configTICK_RATE_HZ))
            continue;
        // The shell holds the lock here, so the program cannot be inside LVGL while it is deleted.
        vTaskDelete(slot.task);
        desktop.windows.destroy(slot.window);
        forget(slot);
    }
}

int Programs::close_all()
{
    int open = 0;
    for (int i = 0; i < DWM_MAX_TASKS; ++i)
        if (dwm_slots[i].app != 0) {
            ++open;
            end(&dwm_slots[i]);
        }
    return open;
}

} // namespace ppshell

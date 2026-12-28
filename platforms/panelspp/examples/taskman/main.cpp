/* Task Manager: the PanelsPP version of platforms/dos/desktop/apps/app_taskman.c. */
#include "dwm_backend.hpp"
#include "taskman_window.hpp"

/* The kernel's and the desktop's headers narrow numbers in places, which -we would stop at. */
#pragma disable_message(389, 716)
extern "C" {
#include "FreeRTOS.h"
#include "task.h"
#include "dwm_internal.h"
}
#pragma enable_message(389, 716)

namespace
{

/** The tasks of the DOS desktop: the kernel's, and the desktop's programs. */
class DesktopTasks : public taskman::TaskSystem
{
  public:
    virtual int read(taskman::TaskInfo *rows, int capacity, unsigned long &total)
    {
        static TaskStatus_t status[taskman::TaskMonitor::ROWS];
        int count =
            static_cast<int>(uxTaskGetSystemState(status, taskman::TaskMonitor::ROWS, &total));

        if (count > capacity) {
            count = capacity;
        }
        for (int i = 0; i < count; ++i) {
            rows[i].id = status[i].xHandle;
            rows[i].number = status[i].xTaskNumber;
            rows[i].name.assign(status[i].pcTaskName);
            rows[i].state = static_cast<int>(status[i].eCurrentState);
            rows[i].priority = static_cast<unsigned>(status[i].uxCurrentPriority);
            rows[i].run_time = status[i].ulRunTimeCounter;
            rows[i].stack_free = static_cast<unsigned>(status[i].usStackHighWaterMark);
            rows[i].idle = status[i].xHandle == xTaskGetIdleTaskHandle();
        }
        return count;
    }

    virtual bool command(const void *id, bool end)
    {
        bool found = false;

        dwm_lock();
        for (int i = 0; i < DWM_MAX_TASKS; ++i) {
            if (dwm_slots[i].app != 0 && dwm_slots[i].task == id) {
                if (end) {
                    dwm_end(&dwm_slots[i]);
                } else {
                    dwm_focus(dwm_slots[i].window);
                }
                found = true;
                break;
            }
        }
        dwm_unlock();
        return found;
    }

    virtual void memory(taskman::Line &line)
    {
        unsigned pages = 0;
        unsigned free_pages = 0;
        unsigned frame = 0;

        dwm_ems_status(&pages, &free_pages, &frame);
        line.clear();
        line.append("Free ");
        line.append_number(static_cast<long>(dwm_free_memory() / 1024ul));
        if (dwm_ems_present()) {
            line.append("K  EMS ");
            line.append_number(static_cast<long>(free_pages) * 16l);
            line.append(" of ");
            line.append_number(static_cast<long>(pages) * 16l);
            line.append("K free");
        } else {
            line.append("K  no expanded memory");
        }
    }

    virtual void message(const char *text)
    {
        dwm_lock();
        dwm_message(text);
        dwm_unlock();
    }
};

} // namespace

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    DesktopTasks system;
    taskman::TaskManagerWindow *window = new taskman::TaskManagerWindow(backend, system);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

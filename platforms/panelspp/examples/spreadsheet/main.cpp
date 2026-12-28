/* Spreadsheet: the PanelsPP version of platforms/dos/desktop/apps/grid_sheet.c. */
#include "dwm_backend.hpp"
#include "sheet_window.hpp"

#pragma disable_message(389, 716)
extern "C" {
#include "FreeRTOS.h"
#include "task.h"
#include "dwm_internal.h"
}
#pragma enable_message(389, 716)

namespace
{

class DesktopHost : public spreadsheet::SheetHost
{
  public:
    virtual void message(const char *text)
    {
        dwm_lock();
        dwm_message(text);
        dwm_unlock();
    }
    virtual void begin_file()
    {
        vTaskSuspendAll();
    }
    virtual void end_file()
    {
        (void)xTaskResumeAll();
    }
};

} // namespace

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    DesktopHost host;
    spreadsheet::SheetWindow *window = new spreadsheet::SheetWindow(backend, host);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

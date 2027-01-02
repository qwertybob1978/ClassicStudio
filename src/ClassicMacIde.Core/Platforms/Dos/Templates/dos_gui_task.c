#include "FreeRTOS.h"
#include "task.h"
#include "dos_agent.h"
#include "gui.h"
#include "core/lv_disp.h"
#include "core/lv_obj.h"
/*@WIDGET_HEADERS@*/#include "user_events.h"

/*@FORM@*//*@HANDLERS@*/void vFreeRTOSx86GuiTask(void * pvParameters)
{
    (void)pvParameters;

    if (gui_initialize() != GUI_OK)
    {
        for (;;)
        {
            vTaskDelay((TickType_t)1U);
        }
    }

    gui_clear();
    prvDrawForm();
    user_app_init();
    gui_mark_form_drawn();
    dos_agent_log(1U, "LVGL GUI initialized");
    for (;;)
    {
        gui_process();
        user_app_poll();
        vTaskDelay((TickType_t)1U);
    }
}

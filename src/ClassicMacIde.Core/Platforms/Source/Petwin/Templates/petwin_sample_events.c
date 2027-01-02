#include "petwin_form.h"
#include "user_events.h"

/* Your code for the form. The designer binds widget events to the handlers below. */

void user_app_init(void)
{
    pw_set_text(&pwf_Status, "/*@STATUS@*/");
}

void user_app_poll(void)
{
}

void user_app_shutdown(void)
{
}

void OnMenuSelect(void)
{
    if (pw_menu_index == 0 && pw_item_index == 2) {
        pw_quit();
    } else if (pw_menu_index == 1) {
        pw_msgbox("About", "/*@ABOUT@*/");
    }
}

void OnOkClick(void)
{
    pw_msgbox("Settings", "Settings saved.");
}

void OnQuitClick(void)
{
    if (pw_confirm("Quit", "Leave the form?")) {
        pw_quit();
    }
}

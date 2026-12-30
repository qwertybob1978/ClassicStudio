#include "gfxwin_form.h"
#include "user_events.h"

/* Your code for the form. The designer binds widget events to the handlers below. */

void user_app_init(void)
{
}

void user_app_poll(void)
{
}

void user_app_shutdown(void)
{
}

void OnMenuSelect(void)
{
    if (gw_menu_index == 0 && gw_item_index == 2) {
        gw_quit();
    } else if (gw_menu_index == 1) {
        gw_msgbox("About", "gfxwin graphical form\nbuilt in the designer");
    }
}

void OnDiskClick(void)
{
    gw_msgbox("Disk", "The disk icon was opened.");
}

void OnVolumeChange(void)
{
    /* The progress bar follows the slider (0..15 -> 0..100). */
    gw_set_value(&gwf_Load, gw_get_value(&gwf_Volume) * 100 / 15);
}

void OnOkClick(void)
{
    gw_msgbox("Settings", "Settings saved.");
}

void OnQuitClick(void)
{
    if (gw_confirm("Quit", "Leave the form?")) {
        gw_quit();
    }
}

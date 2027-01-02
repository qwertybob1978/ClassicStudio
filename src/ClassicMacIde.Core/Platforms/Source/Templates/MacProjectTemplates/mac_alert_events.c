#include "designer_form.h"

void ShowButtonClick(MainForm form, short item)
{
    (void)form;
    (void)item;
    /* Returns 1 for OK. Pass a string to override the designed message. */
    (void)MacStudioAlertShowGreeting(NULL);
}

void MacStudioUserControlClicked(MainForm form, const char *controlId, short item)
{
    (void)form;
    (void)controlId;
    (void)item;
}

#include <stdio.h>
#include <string.h>
#include "designer_form.h"

void ReloadButtonClick(MainForm form, short item)
{
    unsigned char text[64];
    int length;

    (void)item;
    /* Change the value without saving, then reload it from the preferences file. */
    gMacStudioPrefsSettings.launches += 100;
    (void)MacStudioPrefsLoadSettings();
    length = sprintf((char *)text + 1, "Launches: %ld", gMacStudioPrefsSettings.launches);
    text[0] = (unsigned char)length;
    MacStudioSetControlLaunchLabelText(form, text);
}

void MacStudioUserControlClicked(MainForm form, const char *controlId, short item)
{
    (void)form;
    (void)controlId;
    (void)item;
}

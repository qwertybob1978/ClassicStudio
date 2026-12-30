#include <stdio.h>
#include <string.h>
#include "designer_form.h"

static void ShowLaunches(MainForm form)
{
    unsigned char text[64];
    int length = sprintf((char *)text + 1, "Launches: %ld", gMacStudioPrefsSettings.launches);

    text[0] = (unsigned char)length;
    MacStudioSetControlLaunchLabelText(form, text);
}

int main(void)
{
    return MacStudioRunForm();
}

void MacStudioFormDidLoad(MainForm form)
{
    /* The Preferences component has already loaded the saved settings. */
    gMacStudioPrefsSettings.launches++;
    (void)MacStudioPrefsSaveSettings();
    ShowLaunches(form);
}

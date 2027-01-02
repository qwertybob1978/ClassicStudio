#include <stdio.h>
#include <string.h>
#include "designer_form.h"

static int gClicks = 0;

void CounterButtonClick(MainForm form, short item)
{
    unsigned char text[64];
    int length;

    (void)item;
    gClicks++;
    length = sprintf((char *)text + 1, "Clicked %d time%s", gClicks, gClicks == 1 ? "" : "s");
    text[0] = (unsigned char)length;
    MacStudioSetControlCounterLabelText(form, text);
}

void MacStudioUserControlClicked(MainForm form, const char *controlId, short item)
{
    (void)form;
    (void)controlId;
    (void)item;
}

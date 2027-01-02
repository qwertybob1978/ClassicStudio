#include <stdio.h>
#include <string.h>
#include "designer_form.h"

static int gSeconds = 0;
static int gRunning = 1;

void TickerTick(MainForm form, short item)
{
    unsigned char text[64];
    int length;

    (void)item;
    gSeconds++;
    length = sprintf((char *)text + 1, "Seconds: %d", gSeconds);
    text[0] = (unsigned char)length;
    MacStudioSetControlSecondsLabelText(form, text);
}

void PauseButtonClick(MainForm form, short item)
{
    (void)form;
    (void)item;
    if (gRunning)
    {
        MacStudioTimerStopTicker();
        gRunning = 0;
    }
    else
    {
        MacStudioTimerStartTicker();
        gRunning = 1;
    }
}

void MacStudioUserControlClicked(MainForm form, const char *controlId, short item)
{
    (void)form;
    (void)controlId;
    (void)item;
}

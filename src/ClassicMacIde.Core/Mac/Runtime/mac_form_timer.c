void MacStudioTimerStart/*@ID@*/(void)
{
    gMacStudioTimerEnabled/*@INDEX@*/ = 1;
    gMacStudioTimerNext/*@INDEX@*/ = TickCount() + gMacStudioTimerInterval/*@INDEX@*/;
}

void MacStudioTimerStop/*@ID@*/(void)
{
    gMacStudioTimerEnabled/*@INDEX@*/ = 0;
}

void MacStudioTimerSetInterval/*@ID@*/(long milliseconds)
{
    long ticks;
    if (milliseconds < 1)
        milliseconds = 1;
    ticks = (milliseconds * 60 + 999) / 1000;
    if (ticks < 1)
        ticks = 1;
    gMacStudioTimerInterval/*@INDEX@*/ = (unsigned long)ticks;
    if (gMacStudioTimerEnabled/*@INDEX@*/)
        gMacStudioTimerNext/*@INDEX@*/ = TickCount() + gMacStudioTimerInterval/*@INDEX@*/;
}


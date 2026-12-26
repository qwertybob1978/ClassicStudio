/* The programs of the Amiga desktop: the built-in ones that need no DOS calls. */
#include "dwm.h"

extern void app_taskman(void);
extern void app_control(void);
extern void app_clock(void);
extern void app_calc(void);
extern void app_tracker(void);
extern void app_deck(void);

const DwmApp dwm_apps[] = {
    { "taskman", "Task Manager", app_taskman, 1536, 0, DWM_ICON_TASKMAN },
    { "control", "Control Panel", app_control, 1536, 0, DWM_ICON_CONTROL },
    { "clock", "Clock", app_clock, 1024, 0, DWM_ICON_CLOCK },
    { "calc", "Calculator", app_calc, 1024, 0, DWM_ICON_CALCULATOR },
    { "tracker", "Tracker", app_tracker, 3072, 0, DWM_ICON_TRACKER },
    { "deck", "Tune Deck", app_deck, 3072, 0, DWM_ICON_DECK },
    { 0, 0, 0, 0, 0, 0 }
};

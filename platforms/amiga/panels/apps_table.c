/* The programs of the Amiga desktop: the built-in ones that need no DOS calls. */
#include "dwm.h"

extern void app_taskman(void);
extern void app_control(void);
extern void app_clock(void);
extern void app_calc(void);
extern void app_tracker(void);
extern void app_deck(void);

#ifdef PANELS_PP
/* The C++ programs on PanelsPP (build.sh PANELSPP=1). */
#define PP_PROGRAM_ENTRY(id)                                                                       \
    extern int app_pp_##id##_main(void);                                                           \
    static void entry_pp_##id(void)                                                                \
    {                                                                                              \
        (void)app_pp_##id##_main();                                                                \
    }
PP_PROGRAM_ENTRY(stopwatch)
PP_PROGRAM_ENTRY(temperature)
PP_PROGRAM_ENTRY(calculator)
PP_PROGRAM_ENTRY(clock)
PP_PROGRAM_ENTRY(tasks)
PP_PROGRAM_ENTRY(mixer)
PP_PROGRAM_ENTRY(taskman)
PP_PROGRAM_ENTRY(deck)
PP_PROGRAM_ENTRY(sheet)
#endif

const DwmApp dwm_apps[] = {
    { "taskman", "Task Manager", app_taskman, 1536, 0, DWM_ICON_TASKMAN },
    { "control", "Control Panel", app_control, 1536, 0, DWM_ICON_CONTROL },
    { "clock", "Clock", app_clock, 1024, 0, DWM_ICON_CLOCK },
    { "calc", "Calculator", app_calc, 1024, 0, DWM_ICON_CALCULATOR },
    { "tracker", "Tracker", app_tracker, 3072, 0, DWM_ICON_TRACKER },
    { "deck", "Tune Deck", app_deck, 3072, 0, DWM_ICON_DECK },
#ifdef PANELS_PP
    { "pp_stopwatch", "Stopwatch C++", entry_pp_stopwatch, 3072, 0, DWM_ICON_CLOCK },
    { "pp_temp", "Temperature C++", entry_pp_temperature, 3072, 0, DWM_ICON_APP },
    { "pp_calc", "Calculator C++", entry_pp_calculator, 3072, 0, DWM_ICON_CALCULATOR },
    { "pp_clock", "Clock C++", entry_pp_clock, 3072, 0, DWM_ICON_CLOCK },
    { "pp_tasks", "Task list C++", entry_pp_tasks, 3072, 0, DWM_ICON_APP },
    { "pp_mixer", "Colour mixer C++", entry_pp_mixer, 3072, 0, DWM_ICON_APP },
    { "pp_taskman", "Task Manager C++", entry_pp_taskman, 3072, 0, DWM_ICON_TASKMAN },
    { "pp_deck", "Tune Deck C++", entry_pp_deck, 4096, 0, DWM_ICON_DECK },
    { "pp_sheet", "Spreadsheet C++", entry_pp_sheet, 4096, 0, DWM_ICON_APP },
#endif
    { 0, 0, 0, 0, 0, 0 }
};

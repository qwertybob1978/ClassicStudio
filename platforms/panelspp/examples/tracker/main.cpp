/* Tracker: the PanelsPP version of platforms/dos/desktop/apps/app_tracker.c. */
#include "desktop_tracker.hpp"
#include "dwm_backend.hpp"
#include "tracker_window.hpp"

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    tracker::DesktopTracker music;
    tracker::TrackerWindow *window = new tracker::TrackerWindow(backend, music);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

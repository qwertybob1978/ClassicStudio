/* RetroLink: the PanelsPP version of platforms/dos/desktop/apps/app_retrolink.c. */
#include "dos_link_system.hpp"
#include "dwm_backend.hpp"
#include "link_window.hpp"

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    link::DosLinkSystem system;
    link::LinkWindow *window = new link::LinkWindow(backend, system);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

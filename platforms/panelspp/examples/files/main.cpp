/* File Manager: the PanelsPP version of platforms/dos/desktop/apps/app_files.c. */
#include "dos_file_system.hpp"
#include "dwm_backend.hpp"
#include "files_window.hpp"

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    files::DosFileSystem system;
    files::FilesWindow *window = new files::FilesWindow(backend, system);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

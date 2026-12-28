/* Control Panel: the PanelsPP version of platforms/dos/desktop/apps/app_control.c. */
#include "dwm_backend.hpp"
#include "control_window.hpp"

#include <dos.h>
#include <i86.h>
#include <stdlib.h>

/* The kernel's and the desktop's headers narrow numbers in places, which -we would stop at. */
#pragma disable_message(389, 716)
extern "C" {
#include "FreeRTOS.h"
#include "task.h"
#include "dwm_internal.h"
#include "dwm_video.h"
}
#pragma enable_message(389, 716)

namespace
{

#if defined(__386__)
static const char *processor()
{
    return "80386 or later, protected";
}
#else
/* 8086/8088 (and the 80186 and NEC V20) push SP after decrementing it, a 286 before. AAD with base
 * 16 is obeyed by Intel chips and ignored (base ten is used) by the NEC V20 and V30. */
unsigned pushed_difference(void);
#pragma aux pushed_difference = "push sp" "pop ax" "sub ax, sp" value[ax];
unsigned aad_sixteen(void);
#pragma aux aad_sixteen = "mov ax, 0103h" 0xD5 0x10 value[ax];

static const char *processor()
{
    if (pushed_difference() == 0) {
        return "80286 or later";
    }
    return (aad_sixteen() & 0xFF) == 0x13 ? "8086/8088/80186" : "NEC V20/V30";
}
#endif

/** The settings of the DOS desktop. */
class DesktopControl : public control::ControlSystem
{
  public:
    virtual void read(control::Settings &settings)
    {
        settings.clock12 = dwm_settings.clock12 != 0;
        settings.pattern = dwm_settings.pattern % 3;
        settings.sound = dwm_settings.sound != 0;
        settings.scheme = dwm_settings.scheme;
        settings.desktop = dwm_theme[DWM_C_DESKTOP];
        settings.music_port = dwm_settings.music_port;
        settings.music_irq = dwm_settings.music_irq;
        settings.music_dma = dwm_settings.music_dma;
        settings.music_card.assign(dwm_settings.music_card);
    }

    virtual void write(const control::Settings &settings)
    {
        dwm_settings.clock12 = settings.clock12;
        dwm_settings.pattern = settings.pattern;
        dwm_settings.sound = settings.sound;
        dwm_settings.scheme = settings.scheme;
        /* A colour is kept only once the user chose one; else the scheme's colour stays. */
        if (settings.desktop != dwm_theme[DWM_C_DESKTOP]) {
            dwm_settings.colour[DWM_C_DESKTOP] = settings.desktop;
        }
        dwm_settings.music_port = settings.music_port;
        dwm_settings.music_irq = settings.music_irq;
        dwm_settings.music_dma = settings.music_dma;
        strncpy(dwm_settings.music_card, settings.music_card.c_str(),
                sizeof dwm_settings.music_card - 1);
        dwm_settings_save();
    }

    virtual void repaint()
    {
        dwm_refresh_screen();
    }
    virtual void recolour()
    {
        dwm_lock();
        dwm_apply_colours();
        dwm_refresh_screen();
        dwm_unlock();
    }
    virtual void silence()
    {
        dwm_tone(0, 0, 0);
        dwm_tone(1, 0, 0);
    }
    virtual void next_device()
    {
        int card = dwm_settings.sound_card;

        do {
            card = (card + 1) % dwm_sound_cards();
        } while (!dwm_sound_available(card));
        dwm_sound_select(card);
    }
    virtual const char *device_name()
    {
        return dwm_sound_name(dwm_settings.sound_card);
    }
    virtual void test_sound()
    {
        dwm_sound_test();
    }
    virtual bool mono()
    {
        return dwm_video_depth() == 1;
    }
    virtual const char *scheme_name(int scheme)
    {
        return dwm_scheme_names[scheme];
    }
    virtual int schemes()
    {
        return DWM_SCHEMES;
    }
    virtual bool has_music_cards()
    {
        return true;
    }

    virtual void information(int line, control::Line &text)
    {
        if (line == 0) {
            text.assign("Processor ");
            text.append(processor());
        } else if (line == 1) {
            union REGS regs;
            unsigned pages = 0;
            unsigned free_pages = 0;
            unsigned frame = 0;

            int86(0x12, &regs, &regs);
            dwm_ems_status(&pages, &free_pages, &frame);
            text.assign("Memory ");
#if defined(__386__)
            text.append_number(regs.w.ax);
#else
            text.append_number(regs.x.ax);
#endif
            text.append("K, EMS ");
            text.append_number(static_cast<long>(pages) * 16l);
            text.append("K, DOS ");
            text.append_number(_osmajor);
            text.append('.');
            text.append_number(_osminor, 2);
        } else {
            text.assign("Display ");
            text.append(dwm_screen()->display);
        }
    }
};

} // namespace

extern "C" int PP_ENTRY(void)
{
    pp::DwmBackend backend;
    DesktopControl system;
    control::ControlWindow *window = new control::ControlWindow(backend, system);
    int result = 1;

    if (window != 0 && window->start()) {
        window->run();
        result = 0;
    }
    delete window;
    return result;
}

/*
 * RetroLink for the Macintosh: the target side of the IDE's serial link (platforms/retrolink) in a window, for System 6
 * and 7. Choose the modem or the printer port and the speed and press Start; the IDE can then send files into the
 * folder the application is in, read and write memory, and exchange console lines. Received files are data forks of
 * type TEXT: the Finder is the file manager. It cannot run what it received and has no breakpoints.
 *
 * NOT tested over a serial link, neither in an emulator nor on real hardware.
 */
#include <Devices.h>
#include <Dialogs.h>
#include <Events.h>
#include <Files.h>
#include <Fonts.h>
#include <MacMemory.h>
#include <Menus.h>
#include <OSUtils.h>
#include <Quickdraw.h>
#include <Serial.h>
#include <TextEdit.h>
#include <ToolUtils.h>
#include <Windows.h>
#include <stdio.h>
#include <string.h>

#include "retrolink.h"

#define WIDTH 440
#define LOG_LINES 10
#define LINE_HEIGHT 12
#define LOG_Y 68
#define HEIGHT (LOG_Y + LOG_LINES * LINE_HEIGHT + 10)
#define RING_SIZE 8192

enum { MENU_APPLE = 128, MENU_FILE, MENU_LINK };

static WindowPtr window;
static ControlHandle start_button, port_button, speed_button;
static MenuHandle apple_menu, file_menu, link_menu;
static short ref_in, ref_out;
static char ring[RING_SIZE];
static rl_agent agent;
static Boolean running = true, listening;
static int port = 1;
static unsigned speed_index;
static short file_ref;
static unsigned long received;
static Str255 final_name;
static const unsigned char temporary_name[] = "\pRetroLink.part";
static char lines[LOG_LINES][64];

static const unsigned long speeds[] = { 9600UL, 19200UL, 38400UL, 57600UL };
static const short speed_codes[] = { baud9600, baud19200, 1 /* 38400 */, 0 /* 57600 */ };
static const unsigned long speed_flags[] = { 1, 2, 4, 8 };

/* ---- the window --------------------------------------------------------------------------------------------- */

static void c_to_p(const char *c, unsigned char *p)
{
    size_t n = strlen(c);
    if (n > 255) n = 255;
    p[0] = (unsigned char)n;
    memcpy(p + 1, c, n);
}

static void text_line(int x, int baseline, int width, const char *text)
{
    Rect r;
    SetRect(&r, x, baseline - 10, x + width, baseline + 3);
    EraseRect(&r);
    MoveTo(x, baseline);
    DrawText((Ptr)text, 0, (short)strlen(text));
}

static void draw_status(void)
{
    SetPort(window);
    TextFont(systemFont);
    TextSize(12);
    text_line(10, 48, WIDTH - 20, !listening ? "Stopped. Press Start to listen."
              : agent.version ? "Connected to the IDE." : "Listening: connect from the IDE.");
}

static void draw_log(void)
{
    int i;
    Rect r;
    SetPort(window);
    TextFont(4 /* Monaco */);
    TextSize(9);
    SetRect(&r, 8, LOG_Y - 12, WIDTH - 8, LOG_Y + LOG_LINES * LINE_HEIGHT);
    FrameRect(&r);
    for (i = 0; i < LOG_LINES; ++i) text_line(12, LOG_Y + i * LINE_HEIGHT, WIDTH - 24, lines[i]);
}

static void note(const char *text)
{
    memmove(lines[0], lines[1], sizeof lines - sizeof lines[0]);
    strncpy(lines[LOG_LINES - 1], text, sizeof lines[0] - 1);
    lines[LOG_LINES - 1][sizeof lines[0] - 1] = 0;
    draw_log();
}

static void show(void)
{
    char text[24];
    Str255 title;
    c_to_p(listening ? "Stop" : "Start", title);
    SetControlTitle(start_button, title);
    c_to_p(port == 1 ? "Modem port" : "Printer port", title);
    SetControlTitle(port_button, title);
    sprintf(text, "%lu baud", speeds[speed_index]);
    c_to_p(text, title);
    SetControlTitle(speed_button, title);
    HiliteControl(port_button, listening ? 255 : 0);
    HiliteControl(speed_button, listening ? 255 : 0);
    draw_status();
}

/* ---- the agent's callbacks ---------------------------------------------------------------------------------- */

static void link_write(void *user, const unsigned char *data, unsigned int length)
{
    long count = length;
    (void)user;
    FSWrite(ref_out, &count, data);
}

/* Only the machine's RAM: an address beyond it would stop the Macintosh with a bus error. */
static Boolean in_ram(unsigned long address, unsigned int length)
{
    unsigned long top = (unsigned long)LMGetMemTop();
    return address < top && length <= top - address;
}

static unsigned char mem_read(void *user, unsigned long address, unsigned char *out, unsigned int length)
{
    (void)user;
    if (!in_ram(address, length)) return RL_INVALID;
    BlockMove((Ptr)address, (Ptr)out, length);
    return RL_OK;
}

static unsigned char mem_write(void *user, unsigned long address, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!in_ram(address, length)) return RL_INVALID;
    BlockMove((Ptr)data, (Ptr)address, length);
    return RL_OK;
}

static unsigned char file_begin(void *user, const char *name, unsigned long length)
{
    char text[64];
    size_t n = strlen(name);
    (void)user;
    /* A file name of this folder: no path. */
    if (n == 0 || n > 31 || name[0] == '.' || strchr(name, ':') || strchr(name, '/') || strchr(name, '\\'))
        return RL_INVALID;
    c_to_p(name, final_name);
    (void)FSDelete(temporary_name, 0);
    if (Create(temporary_name, 0, 'CSRL', 'TEXT') != noErr || FSOpen(temporary_name, 0, &file_ref) != noErr) {
        file_ref = 0;
        return RL_FAILED;
    }
    received = 0;
    sprintf(text, "Receiving %s, %lu bytes", name, length);
    note(text);
    return RL_OK;
}

static unsigned char file_write(void *user, const unsigned char *data, unsigned int length)
{
    long count = length;
    (void)user;
    if (FSWrite(file_ref, &count, data) != noErr || count != (long)length) return RL_NO_SPACE;
    received += length;
    return RL_OK;
}

static unsigned char file_commit(void *user)
{
    char text[64];
    Boolean ok;
    (void)user;
    ok = FSClose(file_ref) == noErr;
    file_ref = 0;
    if (ok) {
        (void)FSDelete(final_name, 0);
        ok = Rename(temporary_name, 0, final_name) == noErr && FlushVol(NULL, 0) == noErr;
    }
    sprintf(text, ok ? "Saved %.*s (%lu bytes)" : "Could not save %.*s", final_name[0], (char *)final_name + 1, received);
    note(text);
    return ok ? RL_OK : RL_FAILED;
}

static void file_abort(void *user)
{
    (void)user;
    if (!file_ref) return;
    FSClose(file_ref);
    file_ref = 0;
    (void)FSDelete(temporary_name, 0);
}

static const rl_platform platform = {
    0, link_write, mem_read, mem_write,
    0, 0, 0, 0, 0,                                  /* no exec, resume, breakpoints or registers */
    file_begin, file_write, file_commit, file_abort,
    0, 0                                            /* no run, no stop */
};

/* ---- the port ----------------------------------------------------------------------------------------------- */

static void stop_listening(void)
{
    if (!listening) return;
    file_abort(0);
    /* Every read and write here is synchronous, so nothing is pending. */
    SerSetBuf(ref_in, ring, 0);
    CloseDriver(ref_in);
    CloseDriver(ref_out);
    listening = false;
    agent.version = 0;
}

static void start_listening(void)
{
    char text[64];
    short setting = (short)(speed_codes[speed_index] + data8 + noParity + stop10);
    rl_agent_init(&agent, &platform, "Macintosh", 0x6800);
    agent.extra_capabilities = RL_CAP_CONSOLE;
    agent.baud_flags = speed_flags[speed_index];
    if (OpenDriver(port == 1 ? "\p.AOut" : "\p.BOut", &ref_out) != noErr ||
        OpenDriver(port == 1 ? "\p.AIn" : "\p.BIn", &ref_in) != noErr) {
        note("The serial port could not be opened");
        return;
    }
    SerSetBuf(ref_in, ring, RING_SIZE);
    SerReset(ref_in, setting);
    SerReset(ref_out, setting);
    listening = true;
    sprintf(text, "%s at %lu, 8N1", port == 1 ? "Modem port" : "Printer port", speeds[speed_index]);
    note(text);
}

/* Feeds what has arrived to the agent and shows what the IDE typed. */
static void serve(void)
{
    static unsigned char version;
    unsigned char block[256];
    char line[60], value;
    unsigned int length = 0;
    long count = 0, i;

    while (SerGetBuf(ref_in, &count) == noErr && count > 0) {
        if (count > (long)sizeof block) count = sizeof block;
        if (FSRead(ref_in, &count, block) != noErr) break;
        for (i = 0; i < count; ++i) rl_agent_feed(&agent, block[i]);
    }
    if (agent.version != version) {
        version = agent.version;
        note(version ? "Host connected" : "Host disconnected");
        if (version) (void)rl_agent_log(&agent, 1, "Macintosh agent ready");
        draw_status();
    }
    while (length < sizeof line - 1 && rl_agent_console_read(&agent, &value)) line[length++] = value;
    if (length) {
        line[length] = 0;
        note(line);
        (void)rl_agent_log(&agent, 1, line);
    }
}

/* ---- commands ----------------------------------------------------------------------------------------------- */

static void toggle(void)
{
    if (listening) {
        stop_listening();
        note("Stopped");
    } else {
        start_listening();
    }
    show();
}

static void next_setting(Boolean port_setting)
{
    if (listening) return;
    if (port_setting) port = 3 - port;
    else speed_index = (speed_index + 1) % (sizeof speeds / sizeof speeds[0]);
    show();
}

static void menu_command(long choice)
{
    short menu = HiWord(choice), item = LoWord(choice);
    if (menu == MENU_APPLE && item > 0) {
        Str255 name;
        GetMenuItemText(apple_menu, item, name);
        OpenDeskAcc(name);
        SetPort(window);
    } else if (menu == MENU_FILE && item == 1) {
        running = false;
    } else if (menu == MENU_LINK) {
        if (item == 1) toggle();
        else if (item == 2) next_setting(true);
        else if (item == 3) next_setting(false);
    }
    HiliteMenu(0);
}

static void make_menus(void)
{
    apple_menu = NewMenu(MENU_APPLE, "\p\024");
    AppendResMenu(apple_menu, 'DRVR');
    file_menu = NewMenu(MENU_FILE, "\pFile");
    AppendMenu(file_menu, "\pQuit/Q");
    link_menu = NewMenu(MENU_LINK, "\pLink");
    AppendMenu(link_menu, "\pStart or Stop/G;Other Port/P;Other Speed/S");
    InsertMenu(apple_menu, 0);
    InsertMenu(file_menu, 0);
    InsertMenu(link_menu, 0);
    DrawMenuBar();
}

static ControlHandle push_button(int left, int width)
{
    Rect r;
    SetRect(&r, left, 8, left + width, 28);
    return NewControl(window, &r, "\p", true, 0, 0, 1, pushButProc, 0);
}

static void mouse_down(EventRecord *event)
{
    WindowPtr hit;
    short part = FindWindow(event->where, &hit);
    Point where = event->where;
    ControlHandle control;
    switch (part) {
    case inMenuBar: menu_command(MenuSelect(event->where)); break;
    case inSysWindow: SystemClick(event, hit); break;
    case inDrag: DragWindow(hit, event->where, &qd.screenBits.bounds); break;
    case inGoAway: if (TrackGoAway(hit, event->where)) running = false; break;
    case inContent:
        SetPort(window);
        GlobalToLocal(&where);
        if (FindControl(where, window, &control) && TrackControl(control, where, NULL)) {
            if (control == start_button) toggle();
            else next_setting(control == port_button);
        }
        break;
    }
}

int main(void)
{
    EventRecord event;
    Rect r;
    int left;

    MaxApplZone();
    InitGraf(&qd.thePort);
    InitFonts();
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    make_menus();
    left = (qd.screenBits.bounds.right - WIDTH) / 2;
    SetRect(&r, left, 50, left + WIDTH, 50 + HEIGHT);
    window = NewWindow(NULL, &r, "\pRetroLink", true, noGrowDocProc, (WindowPtr)-1, true, 0);
    SetPort(window);
    start_button = push_button(10, 70);
    port_button = push_button(92, 110);
    speed_button = push_button(214, 110);
    show();

    while (running) {
        if (WaitNextEvent(everyEvent, &event, listening ? 1 : 30, NULL)) {
            switch (event.what) {
            case mouseDown: mouse_down(&event); break;
            case keyDown:
                if (event.modifiers & cmdKey) menu_command(MenuKey((char)(event.message & charCodeMask)));
                else if ((char)(event.message & charCodeMask) == 13) toggle();
                break;
            case updateEvt:
                SetPort(window);
                BeginUpdate(window);
                EraseRect(&window->portRect);
                DrawControls(window);
                draw_status();
                draw_log();
                EndUpdate(window);
                break;
            }
        }
        if (listening) serve();
    }
    stop_listening();
    return 0;
}

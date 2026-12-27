/*
 * RetroLink window: the target side of the IDE's serial link (platforms/retrolink) on the ST's serial port (MFP, BIOS
 * device 1). Choose the speed and press Start; the IDE can then send files into the program's folder, read and write
 * memory, and exchange console lines. It cannot run what it received: the desktop owns the machine.
 *
 * Keys: Return start or stop, S speed. NOT tested on real hardware.
 */
#include <mint/osbind.h>
#include <stdio.h>
#include <string.h>

#include "panels.h"
#include "retrolink.h"

#define BUFFER_SIZE 4096
#define LOG_LINES 8

static const long speeds[] = { 19200L, 9600L, 4800L, 2400L };
static const short speed_codes[] = { 0, 1, 2, 4 };          /* of Rsconf */
static const unsigned long speed_flags[] = { 2, 1, 0, 0 };

static rl_agent agent;
static int running, speed_index = 1;
static short file = -1;
static unsigned long received;
static char final_name[13];
static const char temporary_name[] = "RETROLNK.$$$";
static char lines[LOG_LINES][64];

/* The BIOS's serial receive buffer is 256 bytes; a frame is up to 1052, so a larger one takes its place. */
static char receive_buffer[BUFFER_SIZE];
static _IOREC old_iorec;

static void note(const char *text)
{
    int i;
    for (i = 0; i + 1 < LOG_LINES; ++i) strcpy(lines[i], lines[i + 1]);
    strncpy(lines[LOG_LINES - 1], text, sizeof lines[0] - 1);
    lines[LOG_LINES - 1][sizeof lines[0] - 1] = 0;
    ui_redraw(&link_window, 2);
}

/* ---- the agent's callbacks ---- */

static void link_write(void *user, const unsigned char *data, unsigned int length)
{
    unsigned int index;
    long patience;
    (void)user;
    for (index = 0; index < length; ++index) {
        for (patience = 200000L; !Bcostat(1); --patience)
            if (patience == 0) return;          /* a port that never becomes ready must not hang the desktop */
        Bconout(1, data[index]);
    }
}

static struct { unsigned char *to; const unsigned char *from; unsigned int length; } copying;

static long copy_memory(void)
{
    memcpy(copying.to, copying.from, copying.length);
    return 0;
}

/* RAM up to phystop and the ROMs; anything else would end in a bus error. The copy is made in supervisor mode. */
static long top_of_ram(void) { return *(volatile long *)0x42EL; }

static int readable(unsigned long address, unsigned int length, int writing)
{
    unsigned long top = (unsigned long)Supexec(top_of_ram), end = address + length;
    if (end < address) return 0;
    if (end <= top) return !writing || address >= 0x800UL;
    return !writing && ((address >= 0xE00000UL && end <= 0xF00000UL) || (address >= 0xFC0000UL && end <= 0xFF0000UL));
}

static unsigned char mem_read(void *user, unsigned long address, unsigned char *out, unsigned int length)
{
    (void)user;
    if (!readable(address, length, 0)) return RL_INVALID;
    copying.to = out;
    copying.from = (const unsigned char *)address;
    copying.length = length;
    (void)Supexec(copy_memory);
    return RL_OK;
}

static unsigned char mem_write(void *user, unsigned long address, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!readable(address, length, 1)) return RL_INVALID;
    copying.to = (unsigned char *)address;
    copying.from = data;
    copying.length = length;
    (void)Supexec(copy_memory);
    return RL_OK;
}

static unsigned char file_begin(void *user, const char *name, unsigned long length)
{
    const char *dot = strchr(name, '.');
    size_t base = dot ? (size_t)(dot - name) : strlen(name);
    long handle;
    static char text[64];
    (void)user;
    /* 8.3 names in this folder only. */
    if (base == 0 || base > 8 || (dot && (strlen(dot + 1) > 3 || strchr(dot + 1, '.'))) || strchr(name, '\\') ||
        strchr(name, '/') || strchr(name, ':'))
        return RL_INVALID;
    strcpy(final_name, name);
    handle = Fcreate(temporary_name, 0);
    if (handle < 0) return RL_FAILED;
    file = (short)handle;
    received = 0;
    snprintf(text, sizeof text, "Receiving %s, %lu bytes", name, length);
    note(text);
    return RL_OK;
}

static unsigned char file_write(void *user, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (Fwrite(file, (long)length, data) != (long)length) return RL_NO_SPACE;
    received += length;
    return RL_OK;
}

static unsigned char file_commit(void *user)
{
    static char text[64];
    int ok;
    (void)user;
    ok = Fclose(file) == 0;
    file = -1;
    if (ok) {
        (void)Fdelete(final_name);
        ok = Frename(0, temporary_name, final_name) == 0;
    }
    snprintf(text, sizeof text, ok ? "Saved %s (%lu bytes)" : "Could not save %s", final_name, received);
    note(text);
    return ok ? RL_OK : RL_FAILED;
}

static void file_abort(void *user)
{
    (void)user;
    if (file < 0) return;
    (void)Fclose(file);
    (void)Fdelete(temporary_name);
    file = -1;
}

static const rl_platform platform = {
    0, link_write, mem_read, mem_write,
    0, 0, 0, 0, 0,                                  /* no exec, resume, breakpoints or registers */
    file_begin, file_write, file_commit, file_abort,
    0, 0                                            /* no run, no stop */
};

/* ---- the port ---- */

static void stop(void)
{
    _IOREC *iorec;
    if (!running) return;
    file_abort(0);
    iorec = (_IOREC *)Iorec(0);
    *iorec = old_iorec;
    iorec->ibufhd = iorec->ibuftl = 0;
    running = 0;
}

static void start(void)
{
    _IOREC *iorec = (_IOREC *)Iorec(0);
    static char text[48];
    rl_agent_init(&agent, &platform, "Atari ST", 0x6800);
    agent.extra_capabilities = RL_CAP_CONSOLE;
    agent.baud_flags = speed_flags[speed_index];
    old_iorec = *iorec;
    iorec->ibufhd = iorec->ibuftl = 0;
    iorec->ibuf = receive_buffer;
    iorec->ibufsiz = BUFFER_SIZE;
    iorec->ibuflow = BUFFER_SIZE / 4;
    iorec->ibufhi = BUFFER_SIZE * 3 / 4;
    Rsconf(speed_codes[speed_index], 0, 0x88, -1, -1, -1);       /* 8N1, no handshake */
    running = 1;
    snprintf(text, sizeof text, "Serial port at %ld, 8N1", speeds[speed_index]);
    note(text);
}

int link_poll(void)
{
    static unsigned char version;
    static char line[64];
    char value;
    unsigned int length = 0, budget = BUFFER_SIZE;

    if (!running) return 0;
    while (budget-- && Bconstat(1)) rl_agent_feed(&agent, (unsigned char)Bconin(1));
    if (agent.version != version) {
        version = agent.version;
        note(version ? "Host connected" : "Host disconnected");
        if (version) (void)rl_agent_log(&agent, 1, "ST agent ready");
        ui_redraw(&link_window, 1);
    }
    while (length < sizeof line - 1 && rl_agent_console_read(&agent, &value)) line[length++] = value;
    if (length) {
        line[length] = 0;
        note(line);
        (void)rl_agent_log(&agent, 1, line);
    }
    return 1;
}

/* ---- the window ---- */

static int button_y(void) { return 4; }
static int button_h(void) { return ui_ch + 4; }

static void draw(int parts)
{
    static char text[64];
    int i, y = button_y() + button_h() + 6, columns = ui_width() / ui_cw - 1;
    if (parts & 1) {
        ui_button(4, button_y(), 9 * ui_cw, button_h(), ICON_NONE, running ? "Stop" : "Start", 0);
        snprintf(text, sizeof text, "%ld", speeds[speed_index]);
        ui_button(8 + 9 * ui_cw, button_y(), 9 * ui_cw, button_h(), ICON_NONE, text, 0);
        ui_line_text(8, y, columns, !running ? "Stopped. Start listens on the serial port."
                                    : agent.version ? "Connected to the IDE" : "Listening: connect from the IDE");
        ui_fill(0, y + ui_ch + 2, ui_width(), 1, 1);
    }
    if (parts & 2)
        for (i = 0; i < LOG_LINES; ++i) ui_line_text(8, y + ui_ch + 6 + i * ui_ch, columns, lines[i]);
}

static void toggle(void)
{
    if (running) {
        stop();
        note("Stopped");
    } else {
        start();
    }
    ui_redraw(&link_window, 1);
}

static void next_speed(void)
{
    if (running) { note("Stop first to change the speed"); return; }
    speed_index = (speed_index + 1) % (int)(sizeof speeds / sizeof speeds[0]);
    ui_redraw(&link_window, 1);
}

static void key(int scan, int ascii, int shift)
{
    (void)scan;
    (void)shift;
    if (ascii == 13) toggle();
    else if (ascii == 's' || ascii == 'S') next_speed();
}

static void click(int x, int y)
{
    if (y < button_y() || y >= button_y() + button_h()) return;
    if (x >= 4 && x < 4 + 9 * ui_cw) toggle();
    else if (x >= 8 + 9 * ui_cw && x < 8 + 18 * ui_cw) next_speed();
}

static void closed(void)
{
    stop();
}

void link_quit(void) { stop(); }

void link_setup(void)
{
    link_window.title = " RetroLink ";
    link_window.draw = draw;
    link_window.key = key;
    link_window.click = click;
    link_window.closed = closed;
    link_window.min_width = 34 * ui_cw;
    link_window.min_height = 8 * ui_ch;
    ui_window_add(&link_window);
}

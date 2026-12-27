/*
 * RetroLink agent for the RISC OS desktop: the target side of the IDE's serial link (retrolink.h) in a window. Choose
 * the speed and press Start; the IDE can then send files (saved beside the application), read and write the memory of
 * this program's slot and exchange console lines. It cannot run what it received. NOT tested over a real serial line:
 * RPCEmu and ArcEm were not connected to one.
 *
 * Keys: Return start or stop, B the next speed.
 */
#include <stdio.h>
#include <string.h>
#include "desk.h"
#include "riscos.h"
#include "riscos_serial.h"
#include "retrolink.h"

#define LOG_LINES 10
#define LINE 60
#define SLOT_END 0xA8000UL          /* &8000 + the 640 KB slot that !Run asks for */

enum { M_START = 1, M_1200, M_2400, M_4800, M_9600, M_19200 };

static const long speeds[] = { 1200, 2400, 4800, 9600, 19200 };
static int speed = 3, running;
static rl_agent agent;
static char lines[LOG_LINES][LINE];
static FILE *file;
static unsigned long received;
static char final_name[96], temporary_name[] = "<CStudio$Dir>.^.RLTemp";

static void note(const char *text)
{
    int i;
    for (i = 0; i + 1 < LOG_LINES; ++i) strcpy(lines[i], lines[i + 1]);
    strncpy(lines[LOG_LINES - 1], text, LINE - 1);
    lines[LOG_LINES - 1][LINE - 1] = 0;
}

/* ---- the agent's callbacks ---- */

static void link_write(void *user, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!riscos_serial_write(data, (int)length)) note("The serial port does not send");
}

static int in_slot(unsigned long address, unsigned int length)
{
    return address >= 0x8000UL && address < SLOT_END && length <= SLOT_END - address;
}

static unsigned char mem_read(void *user, unsigned long address, unsigned char *out, unsigned int length)
{
    (void)user;
    if (!in_slot(address, length)) return RL_INVALID;
    memcpy(out, (const void *)address, length);
    return RL_OK;
}

static unsigned char mem_write(void *user, unsigned long address, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!in_slot(address, length)) return RL_INVALID;
    memcpy((void *)address, data, length);
    return RL_OK;
}

static unsigned char file_begin(void *user, const char *name, unsigned long length)
{
    char text[LINE];
    int i, n = (int)strlen(name);
    (void)user;
    /* ten characters in the folder that holds the application; name.ext becomes name/ext, as RISC OS writes it */
    if (n < 1 || n > 10) return RL_INVALID;
    for (i = 0; i < n; ++i)
        if (name[i] <= ' ' || strchr(":$&%@^#*\"|<>\\/", name[i])) return RL_INVALID;
    sprintf(final_name, "<CStudio$Dir>.^.%s", name);
    for (i = (int)strlen(final_name) - n; final_name[i]; ++i)
        if (final_name[i] == '.') final_name[i] = '/';
    file = fopen(temporary_name, "wb");
    if (!file) return RL_FAILED;
    received = 0;
    snprintf(text, sizeof text, "Receiving %s, %lu bytes", name, length);
    note(text);
    return RL_OK;
}

static unsigned char file_write(void *user, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!file || fwrite(data, 1, length, file) != length) return RL_NO_SPACE;
    received += length;
    return RL_OK;
}

/* OS_FSControl 25: rename; 0 on success. */
static int rename_file(const char *from, const char *to)
{
    register int r0 asm("r0") = 25;
    register const char *r1 asm("r1") = from;
    register const char *r2 asm("r2") = to;
    int failed;
    asm volatile("swi 0x20029\n\tmovvs %0, #1\n\tmovvc %0, #0"
                 : "=r"(failed), "+r"(r0), "+r"(r1), "+r"(r2) : : "r3", "lr", "cc", "memory");
    return failed;
}

static unsigned char file_commit(void *user)
{
    char text[LINE];
    int ok;
    (void)user;
    if (!file) return RL_FAILED;
    fclose(file);
    file = 0;
    (void)remove(final_name);
    ok = !rename_file(temporary_name, final_name);
    snprintf(text, sizeof text, ok ? "Saved %s (%lu bytes)" : "Could not save %s", strrchr(final_name, '.') + 1, received);
    note(text);
    return ok ? RL_OK : RL_FAILED;
}

static void file_abort(void *user)
{
    (void)user;
    if (!file) return;
    fclose(file);
    file = 0;
    (void)remove(temporary_name);
}

static const rl_platform platform = {
    0, link_write, mem_read, mem_write,
    0, 0, 0, 0, 0,                                  /* no exec, resume, breakpoints or registers */
    file_begin, file_write, file_commit, file_abort,
    0, 0                                            /* no run, no stop */
};

/* ---- the window ---- */

static void draw(void)
{
    int width, height, i;
    char text[64];
    desk_size(&width, &height);
    desk_fill(0, 0, width, height, DESK_WHITE);
    desk_fill(8, 8, 64, 20, DESK_BLACK);
    desk_fill(9, 9, 62, 18, running ? DESK_BLUE : DESK_GREY);
    desk_text(20, 10, running ? "Stop" : "Start", -1, running ? DESK_WHITE : DESK_BLACK, 0);
    desk_fill(80, 8, 104, 20, DESK_BLACK);
    desk_fill(81, 9, 102, 18, DESK_GREY);
    sprintf(text, "%ld baud", speeds[speed]);
    desk_text(92, 10, text, -1, DESK_BLACK, 0);
    desk_text(8, 36, !running ? "Stopped. Press Start to listen on the serial port."
                              : agent.version ? "Connected to the IDE" : "Listening: connect from the IDE", -1,
              DESK_BLUE, DESK_BOLD);
    for (i = 0; i < LOG_LINES; ++i) desk_text(8, 60 + i * 16, lines[i], -1, DESK_BLACK, 0);
}

static void show(void)
{
    int width, height;
    desk_size(&width, &height);
    desk_refresh(0, 0, width, height);
}

static void stop(void)
{
    if (!running) return;
    file_abort(0);
    riscos_serial_close();
    running = 0;
    note("Stopped");
}

static void start(void)
{
    char text[LINE];
    rl_agent_init(&agent, &platform, "RISC OS", 0x0A12);
    agent.extra_capabilities = RL_CAP_CONSOLE;
    agent.baud_flags = speed == 3 ? 1 : speed == 4 ? 2 : 0;
    if (!riscos_serial_open(speeds[speed])) {
        note("The serial port could not be set up");
        return;
    }
    running = 1;
    sprintf(text, "Serial port at %ld, 8N1", speeds[speed]);
    note(text);
}

/* Feeds what has arrived to the agent and shows what the IDE typed; 1 when the window changed. */
static int serve(void)
{
    static unsigned char version;
    char line[LINE], value;
    unsigned int length = 0;
    int byte, budget = 4096, changed = 0;
    char first[LINE];

    strcpy(first, lines[LOG_LINES - 1]);
    while (budget-- && (byte = riscos_serial_read()) >= 0) rl_agent_feed(&agent, (unsigned char)byte);
    if (agent.version != version) {
        version = agent.version;
        note(version ? "Host connected" : "Host disconnected");
        if (version) (void)rl_agent_log(&agent, 1, "RISC OS agent ready");
        changed = 1;
    }
    while (length < sizeof line - 1 && rl_agent_console_read(&agent, &value)) line[length++] = value;
    if (length) {
        line[length] = 0;
        note(line);
        (void)rl_agent_log(&agent, 1, line);
        changed = 1;
    }
    return changed || strcmp(first, lines[LOG_LINES - 1]);
}

static void command(int id)
{
    if (id == M_START) {
        if (running) stop();
        else start();
    } else if (id >= M_1200 && id <= M_19200) {
        if (running) note("Stop first to change the speed");
        else speed = id - M_1200;
    } else return;
    show();
}

static const desk_item link_items[] = { { "Start or stop", M_START }, { 0, 0 } };
static const desk_item speed_items[] = {
    { "1200", M_1200 }, { "2400", M_2400 }, { "4800", M_4800 }, { "9600", M_9600 }, { "19200", M_19200 }, { 0, 0 } };
static const desk_menu menus[] = { { "Link", link_items }, { "Speed", speed_items }, { 0, 0 } };

int main(void)
{
    desk_event event;
    desk_draw_handler(draw);
    if (desk_open("RetroLink", menus, 496, 232, 0)) return 1;
    for (;;) {
        (void)desk_wait(&event, running ? 20 : -1);
        if (event.type == DESK_QUIT) break;
        else if (event.type == DESK_MENU) command(event.id);
        else if (event.type == DESK_KEY) {
            if (event.key == DESK_K_ENTER) command(M_START);
            else if (event.key == 'b' || event.key == 'B') command(M_1200 + (speed + 1) % 5);
        } else if (event.type == DESK_CLICK && event.y >= 8 && event.y < 28) {
            if (event.x >= 8 && event.x < 72) command(M_START);
            else if (event.x >= 80 && event.x < 184) command(M_1200 + (speed + 1) % 5);
        }
        if (running && serve()) show();
    }
    stop();
    desk_close();
    return 0;
}

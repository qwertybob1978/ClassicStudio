/*
 * main.c - RetroLink in a Workbench window (Amiga, Kickstart 1.3 and later): the target side of the IDE's serial link
 * (retrolink.c). Choose the speed and press Start; the IDE can then send files into the program's drawer, read and write
 * memory, and exchange console lines. It does not run what it received.
 *
 * The serial port is Paula's own. The program asks misc.resource for it, so it does not fight with serial.device or
 * another program, and it needs no file from the Workbench disks. Received bytes are collected by interrupt.
 *
 * Keys: Return or S start and stop, B the next speed, Q or Esc quit. From a shell or a startup script,
 * "<program> start" listens at once.
 */
#include <exec/execbase.h>
#include <exec/interrupts.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <graphics/gfxbase.h>
#include <hardware/cia.h>
#include <hardware/custom.h>
#include <hardware/intbits.h>
#include <resources/misc.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/misc.h>
#include <string.h>
#include "retro_wb.h"
#include "retrolink.h"

extern struct GfxBase *GfxBase;          /* opened by retro_wb.c */
struct Library *MiscBase;

#define HW      ((volatile struct Custom *)0xDFF000)
#define CIAB_HW ((volatile struct CIA *)0xBFD000)

#define RING_SIZE 4096
#define LOG_LINES 24
#define LOG_CHARS 60
#define NAME "ClassicStudio RetroLink"

enum { M_START = 1, M_SPEED, M_QUIT };

static const RwbMenuItem menu[] =
{
    RWB_MENU("Link"),
        RWB_ITEM("Start or stop", 'S', M_START),
        RWB_ITEM("Next speed", 'B', M_SPEED),
        RWB_ITEM("Quit", 'Q', M_QUIT),
    RWB_END
};

/* The speeds the IDE offers and the bits that name them in HELLO_ACK. */
static const unsigned long speeds[] = { 9600, 19200, 38400, 57600, 2400 };
static const unsigned long speed_flags[] = { 1, 2, 4, 8, 0 };
#define SPEEDS 5

static RwbWindow *window;
static rl_agent agent;
static int running;
#ifndef RL_START_SPEED
#define RL_START_SPEED 0                 /* the speed the window opens with: an index into speeds */
#endif
static unsigned speed_index = RL_START_SPEED;

static volatile unsigned char ring[RING_SIZE];
static volatile unsigned int ring_head, ring_tail;
static struct Task *me;
static ULONG signal_mask;
static BYTE signal_bit = -1;
static struct Interrupt receiver, *old_receiver;

static BPTR file;
static char final_name[RL_NAME_SIZE];
static const char temporary_name[] = "RetroLink.tmp";
static unsigned long received;
static char lines[LOG_LINES][LOG_CHARS + 1];
static short button_x[2], button_width[2];

/* ---- the port ----------------------------------------------------------------------------------------------- */

static void on_receive(void)
{
    unsigned short data = HW->serdatr;
    unsigned int next = (ring_head + 1) % RING_SIZE;
    int idle = ring_head == ring_tail;
    HW->intreq = INTF_RBF;
    if (next != ring_tail) {
        ring[ring_head] = (unsigned char)data;
        ring_head = next;
    }
    if (idle) Signal(me, signal_mask);
}

static void note(const char *text);

static int port_open(unsigned long baud)
{
    unsigned long clock = (GfxBase->DisplayFlags & NTSC) ? 3579545UL : 3546895UL;
    static char owner_line[LOG_CHARS + 1];
    const char *owner;

    MiscBase = (struct Library *)OpenResource((STRPTR)MISCNAME);
    if (!MiscBase) { note("This Amiga has no misc.resource"); return 0; }
    owner = (const char *)AllocMiscResource(MR_SERIALPORT, (STRPTR)NAME);
    if (!owner) {
        owner = (const char *)AllocMiscResource(MR_SERIALBITS, (STRPTR)NAME);
        if (owner) FreeMiscResource(MR_SERIALPORT);
    }
    if (owner) {
        (void)rwb_append(rwb_append(owner_line, "The serial port is used by ", 27), owner, LOG_CHARS - 27);
        note(owner_line);
        return 0;
    }

    ring_head = ring_tail = 0;
    HW->intena = INTF_RBF;
    HW->serper = (UWORD)((clock + baud / 2) / baud - 1);     /* 8 data bits */
    receiver.is_Node.ln_Type = NT_INTERRUPT;
    receiver.is_Node.ln_Name = (char *)NAME;
    receiver.is_Code = (void (*)())on_receive;
    old_receiver = SetIntVector(INTB_RBF, &receiver);
    CIAB_HW->ciapra &= ~(CIAF_COMDTR | CIAF_COMRTS);         /* active low: ready for data */
    HW->intreq = INTF_RBF;
    HW->intena = INTF_SETCLR | INTF_RBF;
    return 1;
}

static void port_close(void)
{
    HW->intena = INTF_RBF;
    HW->intreq = INTF_RBF;
    (void)SetIntVector(INTB_RBF, old_receiver);
    CIAB_HW->ciapra |= CIAF_COMDTR | CIAF_COMRTS;
    FreeMiscResource(MR_SERIALBITS);
    FreeMiscResource(MR_SERIALPORT);
}

/* ---- the agent's callbacks ---------------------------------------------------------------------------------- */

static void link_write(void *user, const unsigned char *data, unsigned int length)
{
    unsigned int index;
    unsigned long patience;
    (void)user;
    for (index = 0; index < length; ++index) {
        for (patience = 400000UL; !(HW->serdatr & 0x2000); --patience)   /* transmit buffer empty */
            if (!patience) return;                           /* a port that never becomes ready must not hang */
        HW->serdat = (UWORD)(0x100 | data[index]);           /* the stop bit */
    }
}

static unsigned char mem_read(void *user, unsigned long address, unsigned char *out, unsigned int length)
{
    (void)user;
    if (address + length < address || address + length > 0x1000000UL) return RL_INVALID;   /* the 24 bit space */
    memcpy(out, (const void *)address, length);
    return RL_OK;
}

static unsigned char mem_write(void *user, unsigned long address, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (address + length < address || address + length > 0x1000000UL) return RL_INVALID;
    memcpy((void *)address, data, length);
    return RL_OK;
}

static unsigned char file_begin(void *user, const char *name, unsigned long length)
{
    static char text[LOG_CHARS + 1];
    char *end;
    (void)user;
    /* A name in this drawer only. */
    if (!name[0] || strlen(name) > 30 || strchr(name, ':') || strchr(name, '/')) return RL_INVALID;
    strcpy(final_name, name);
    file = Open((STRPTR)temporary_name, MODE_NEWFILE);
    if (!file) return RL_FAILED;
    received = 0;
    end = rwb_append(rwb_append(text, "Receiving ", 10), name, 30);
    end = rwb_append(end, ", ", 2);
    end = rwb_append_number(end, length);
    (void)rwb_append(end, " bytes", 6);
    note(text);
    return RL_OK;
}

static unsigned char file_write(void *user, const unsigned char *data, unsigned int length)
{
    (void)user;
    if (!file || Write(file, (APTR)data, length) != (LONG)length) return RL_NO_SPACE;
    received += length;
    return RL_OK;
}

static unsigned char file_commit(void *user)
{
    static char text[LOG_CHARS + 1];
    char *end;
    int ok;
    (void)user;
    if (!file) return RL_FAILED;
    Close(file);
    file = 0;
    (void)DeleteFile((STRPTR)final_name);
    ok = Rename((STRPTR)temporary_name, (STRPTR)final_name) != 0;
    end = rwb_append(rwb_append(text, ok ? "Saved " : "Could not save ", 15), final_name, 30);
    if (ok) (void)rwb_append(rwb_append_number(rwb_append(end, ", ", 2), received), " bytes", 6);
    note(text);
    return ok ? RL_OK : RL_FAILED;
}

static void file_abort(void *user)
{
    (void)user;
    if (!file) return;
    Close(file);
    file = 0;
    (void)DeleteFile((STRPTR)temporary_name);
}

static const rl_platform platform =
{
    0, link_write, mem_read, mem_write,
    0, 0, 0, 0, 0,                                           /* no exec, resume, breakpoints or registers */
    file_begin, file_write, file_commit, file_abort,
    0, 0                                                     /* no run, no stop */
};

/* ---- the window --------------------------------------------------------------------------------------------- */

static void draw_line(int y, const char *text, int pen, int paper)
{
    static char line[84];
    int chars = (window->width - 12) / 8, length = (int)strlen(text);
    if (chars > 80) chars = 80;
    if (chars < 1) return;
    if (length > chars) length = chars;
    memset(line, ' ', sizeof line);
    memcpy(line, text, length);
    rwb_text(window, 6, (short)y, line, chars, pen, paper);
}

static void draw_log(void)
{
    int rows = (window->height - 40) / 9, i;
    if (rows > LOG_LINES) rows = LOG_LINES;
    if (rows < 1) return;
    rwb_fill(window, 4, 33, (short)(window->width - 8), (short)(rows * 9 + 3), window->pens.paper);
    rwb_box(window, 4, 33, (short)(window->width - 8), (short)(rows * 9 + 3), 0);
    for (i = 0; i < rows; ++i) draw_line(35 + i * 9, lines[LOG_LINES - rows + i], window->pens.ink, window->pens.paper);
}

static void draw_button(int which, int x, const char *label)
{
    int length = (int)strlen(label), width = which ? 14 * 8 : 8 * 8;
    button_x[which] = (short)x;
    button_width[which] = (short)width;
    rwb_fill(window, (short)x, 3, (short)width, 14, window->pens.background);
    rwb_box(window, (short)x, 3, (short)width, 14, 1);
    rwb_text(window, (short)(x + (width - length * 8) / 2), 6, label, length, window->pens.text, window->pens.background);
}

static void draw_top(void)
{
    static char speed[20];
    (void)rwb_append(rwb_append_number(speed, speeds[speed_index]), " baud", 5);
    draw_button(0, 4, running ? "Stop" : "Start");
    draw_button(1, 74, speed);
    draw_line(21, !running ? "Stopped. Press Start to listen on the serial port."
                  : agent.version ? "Connected to the IDE." : "Listening: connect from the IDE.",
              window->pens.text, window->pens.background);
}

static void note(const char *text)
{
    int i;
    for (i = 0; i + 1 < LOG_LINES; ++i) strcpy(lines[i], lines[i + 1]);
    memset(lines[LOG_LINES - 1], 0, sizeof lines[0]);
    strncpy(lines[LOG_LINES - 1], text, LOG_CHARS);
    draw_log();
}

static void stop(void)
{
    if (!running) return;
    file_abort(0);
    port_close();
    running = 0;
}

static void start(void)
{
    static char text[40];
    rl_agent_init(&agent, &platform, "Amiga Workbench", 0x6800);
    agent.extra_capabilities = RL_CAP_CONSOLE;
    agent.baud_flags = speed_flags[speed_index];
    agent.free_bytes = AvailMem(MEMF_PUBLIC);
    if (!port_open(speeds[speed_index])) return;
    running = 1;
    (void)rwb_append(rwb_append_number(rwb_append(text, "Serial port at ", 15), speeds[speed_index]), ", 8N1", 5);
    note(text);
}

/* Feeds what has arrived to the agent and shows what the IDE typed. */
static void serve(void)
{
    static unsigned char version;
    static char line[LOG_CHARS + 1];
    char value;
    unsigned int length = 0, budget = RING_SIZE;

    while (ring_tail != ring_head && budget--) {
        unsigned char byte = ring[ring_tail];
        ring_tail = (ring_tail + 1) % RING_SIZE;
        rl_agent_feed(&agent, byte);
    }
    if (agent.version != version) {
        version = agent.version;
        note(version ? "Host connected" : "Host disconnected");
        if (version) (void)rl_agent_log(&agent, 1, "Amiga Workbench agent ready");
        draw_top();
    }
    while (length < LOG_CHARS && rl_agent_console_read(&agent, &value)) line[length++] = value;
    if (length) {
        line[length] = 0;
        note(line);
        (void)rl_agent_log(&agent, 1, line);
    }
}

/* Makes the drawer of a program started as "Volume:drawer/program" the current one, so that files arrive beside it.
   Returns 1 when it did, with the lock to go back to in *before. */
static int enter_program_drawer(const char *program, BPTR *before)
{
    static char drawer[108];
    int i, end = 0;
    BPTR lock;
    for (i = 0; program[i]; ++i) {
        if (program[i] == ':') end = i + 1;
        else if (program[i] == '/') end = i;
    }
    if (!end || end >= (int)sizeof drawer) return 0;
    memcpy(drawer, program, end);
    drawer[end] = 0;
    lock = Lock((STRPTR)drawer, ACCESS_READ);
    if (!lock) return 0;
    *before = CurrentDir(lock);
    return 1;
}

static int command(int id)
{
    if (id == M_QUIT) return 0;
    if (id == M_START) {
        if (running) { stop(); note("Stopped"); }
        else start();
    } else if (id == M_SPEED) {
        if (running) note("Stop first to change the speed");
        else speed_index = (speed_index + 1) % SPEEDS;
    }
    draw_top();
    return 1;
}

int main(int argc, char **argv)
{
    static const RwbSpec spec = { "RetroLink", 500, 150, 300, 80, RWB_SIZABLE, menu };
    int open = 1, moved;
    BPTR before = 0;

    me = FindTask(0);
    signal_bit = AllocSignal(-1);
    if (signal_bit < 0) return 20;
    signal_mask = 1UL << signal_bit;
    window = rwb_open(&spec);
    if (!window) { FreeSignal(signal_bit); return 20; }
    note("Start listens. Files arrive in this drawer.");
    draw_top();
    moved = argc > 0 && enter_program_drawer(argv[0], &before);
    if (argc > 1 && !strcmp(argv[1], "start")) open = command(M_START);

    while (open) {
        RwbEvent event;
        if (window->pending_menu == MENUNULL)
            (void)Wait((1UL << window->window->UserPort->mp_SigBit) | signal_mask);
        if (running) serve();
        while (open && rwb_next_event(window, &event)) {
            switch (event.type) {
            case RWB_EV_CLOSE: open = 0; break;
            case RWB_EV_REFRESH:
            case RWB_EV_RESIZE:
                rwb_fill(window, 0, 0, window->width, window->height, window->pens.background);
                draw_top();
                draw_log();
                break;
            case RWB_EV_MENU: open = command(event.id); break;
            case RWB_EV_KEY:
                if (event.ascii == 13 || event.ascii == 's' || event.ascii == 'S') open = command(M_START);
                else if (event.ascii == 'b' || event.ascii == 'B') open = command(M_SPEED);
                else if (event.ascii == 'q' || event.ascii == 'Q' || event.ascii == 27) open = command(M_QUIT);
                break;
            case RWB_EV_MOUSEDOWN:
                if (event.button == 1 && event.y >= 3 && event.y < 17) {
                    if (event.x >= button_x[0] && event.x < button_x[0] + button_width[0]) open = command(M_START);
                    else if (event.x >= button_x[1] && event.x < button_x[1] + button_width[1]) open = command(M_SPEED);
                }
                break;
            default: break;
            }
        }
    }

    stop();
    if (moved) UnLock(CurrentDir(before));
    rwb_close(window);
    FreeSignal(signal_bit);
    return 0;
}

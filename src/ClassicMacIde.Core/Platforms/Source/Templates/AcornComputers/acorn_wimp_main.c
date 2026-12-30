/* A RISC OS desktop application: an icon on the icon bar (Menu button: its menu), and a window.
 * The program cooperates with the other tasks: it only runs when the Window Manager gives it an event. */
#include <string.h>
#include "riscos_wimp.h"

#define WIDTH 640
#define HEIGHT 320

static int window;
static int clicks;

static void draw(int left, int top)
{
    char line[32] = "Clicks in the window: ";
    int n = (int)strlen(line), value = clicks, digits = 1;
    while (value >= 10) { value /= 10; ++digits; }
    value = clicks;
    line[n + digits] = 0;
    while (digits > 0) { line[n + --digits] = (char)('0' + value % 10); value /= 10; }
    wimp_colour(7);
    wimp_text(left + 32, top - 48, "/*@TITLE@*/", (int)strlen("/*@TITLE@*/"));
    wimp_text(left + 32, top - 112, line, (int)strlen(line));
}

int main(void)
{
    static const char *const items[] = { "Open", "Quit" };
    WimpBlock block;
    int running = 1, x, y, more;

    wimp_start("/*@TITLE@*/");
    window = wimp_create_window("/*@TITLE@*/", WIDTH, HEIGHT);
    wimp_iconbar("application");
    wimp_open_centred(window, WIDTH, HEIGHT);
    while (running) {
        switch (wimp_poll(&block)) {
        case WIMP_REDRAW:
            for (more = wimp_redraw(&block, &x, &y); more; more = wimp_next_rectangle(&block)) draw(x, y);
            break;
        case WIMP_OPEN:
            wimp_open(&block);
            break;
        case WIMP_CLOSE:
            wimp_close(window);
            break;
        case WIMP_CLICK:
            if (block.w[3] == window) {
                ++clicks;
                wimp_force_redraw(window, 0, -HEIGHT, WIDTH, 0);
            } else if (block.w[2] == 2) {          /* Menu button on the icon */
                wimp_menu("/*@TITLE@*/", items, 2, block.w[0], 96 + 2 * 44);
            } else {
                wimp_open_centred(window, WIDTH, HEIGHT);
            }
            break;
        case WIMP_MENU:
            if (block.w[0] == 0) wimp_open_centred(window, WIDTH, HEIGHT);
            if (block.w[0] == 1) running = 0;
            break;
        case WIMP_MESSAGE:
            if (wimp_quit_requested(&block)) running = 0;
            break;
        }
    }
    wimp_stop();
    return 0;
}

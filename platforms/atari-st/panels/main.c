/*
 * Panels for the Atari ST and STE: the Tracker, the Tune Deck and a RetroLink window on the GEM desktop, with their menu
 * bar. It needs a screen of 640 lines: monochrome (640 x 400) or medium resolution (640 x 200). See docs/platforms/atari-st.md.
 *
 * Keys everywhere: Space play or pause, S stop, N / B next or previous song, R repeat one, < / > volume (+ / - too in
 * the Tune Deck), Control-1 / 2 / 3 the windows, Control-W the next window, Control-Q quit.
 */
#include <gem.h>
#include <mint/osbind.h>
#include <string.h>

#include "panels.h"
#include "st_music.h"

Window tracker_window, deck_window, link_window;

static int quitting;

static const MenuItem file_items[] = { { "Quit          ^Q", C_QUIT }, { 0, 0 } };
static const MenuItem music_items[] = {
    { "Play/Pause  Space", C_PLAY }, { "Stop            S", C_STOP }, { "Next song       N", C_NEXT },
    { "Previous song   B", C_PREVIOUS }, { "-", 0 }, { "Repeat one      R", C_REPEAT }, { "Louder          >", C_LOUDER },
    { "Softer          <", C_SOFTER }, { 0, 0 } };
static const MenuItem window_items[] = {
    { "Tracker       ^1", C_TRACKER }, { "Tune Deck     ^2", C_DECK }, { "RetroLink     ^3", C_LINK }, { 0, 0 } };
static const Menu menus[] = { { "File", file_items }, { "Music", music_items }, { "Windows", window_items }, { 0, 0 } };

void panels_command(int command)
{
    switch (command) {
    case C_QUIT: quitting = 1; break;
    case C_PLAY:
        if (music_state() == MUSIC_STOPPED) (void)music_play();
        else music_pause();
        break;
    case C_STOP: music_stop(); break;
    case C_NEXT: music_step(1); break;
    case C_PREVIOUS: music_step(-1); break;
    case C_REPEAT: music_set_repeat(!music_repeat()); break;
    case C_LOUDER: music_set_volume(music_volume() + 8); break;
    case C_SOFTER: music_set_volume(music_volume() - 8); break;
    case C_TRACKER: ui_window_open(&tracker_window); break;
    case C_DECK: ui_window_open(&deck_window); break;
    case C_LINK: ui_window_open(&link_window); break;
    }
}

static void next_window(void)
{
    Window *order[3] = { &tracker_window, &deck_window, &link_window };
    Window *top = ui_top();
    int at = 0, i;
    for (i = 0; i < 3; ++i)
        if (order[i] == top) at = i;
    for (i = 1; i <= 3; ++i)
        if (order[(at + i) % 3]->handle >= 0) { ui_window_open(order[(at + i) % 3]); return; }
}

static void keyboard(int key, int state)
{
    int scan = (key >> 8) & 0xFF, ascii = key & 0xFF, control = (state & 4) != 0;
    Window *top = ui_top();

    if (control) {
        if (scan == 0x10) panels_command(C_QUIT);                       /* Control-Q */
        else if (scan == 0x11) next_window();                           /* Control-W */
        else if (scan >= 0x02 && scan <= 0x04) panels_command(C_TRACKER + scan - 0x02);
        return;
    }
    if (!top) return;
    if (top != &link_window) {
        if (ascii == ' ') { panels_command(C_PLAY); return; }
        if (ascii == 's' || ascii == 'S') { panels_command(C_STOP); return; }
        if (ascii == 'n' || ascii == 'N') { panels_command(C_NEXT); return; }
        if (ascii == 'b' || ascii == 'B') { panels_command(C_PREVIOUS); return; }
        if (ascii == 'r' || ascii == 'R') { panels_command(C_REPEAT); return; }
        if (ascii == '<' || ascii == ',') { panels_command(C_SOFTER); return; }
        if (ascii == '>' || ascii == '.') { panels_command(C_LOUDER); return; }
        if (top == &deck_window && (ascii == '+' || ascii == '=')) { panels_command(C_LOUDER); return; }
        if (top == &deck_window && ascii == '-') { panels_command(C_SOFTER); return; }
    }
    if (top->key) top->key(scan, ascii, (state & 3) != 0);
}

/* Where the windows open: the Tracker left, the Tune Deck right of it, RetroLink over their lower part. */
static void place(void)
{
    int half = ui_desktop.g_w / 2;
    tracker_window.outer.g_x = ui_desktop.g_x;
    tracker_window.outer.g_y = ui_desktop.g_y;
    tracker_window.outer.g_w = half;
    tracker_window.outer.g_h = ui_desktop.g_h;
    deck_window.outer = tracker_window.outer;
    deck_window.outer.g_x = ui_desktop.g_x + half;
    deck_window.outer.g_w = ui_desktop.g_w - half;
    link_window.outer.g_x = ui_desktop.g_x + ui_desktop.g_w / 6;
    link_window.outer.g_y = ui_desktop.g_y + ui_desktop.g_h / 4;
    link_window.outer.g_w = ui_desktop.g_w * 2 / 3;
    link_window.outer.g_h = ui_desktop.g_h * 2 / 3;
}

int main(void)
{
    short message[8], mx, my, buttons, state, key, clicks, what, unused;

    if (!ui_start()) return 1;
    if (Getrez() == 0) {
        form_alert(1, "[3][Panels needs 640 columns:|medium or high resolution.][ Quit ]");
        ui_end();
        return 1;
    }
    graf_mouse(BUSYBEE, 0);
    music_start();
    graf_mouse(ARROW, 0);
    ui_menu(menus, "Panels");
    tracker_setup();
    deck_setup();
    link_setup();
    place();
    ui_window_open(&deck_window);
    ui_window_open(&tracker_window);

    while (!quitting) {
        /* Often while the serial link listens, else often enough for the meters. */
        unsigned long wait = link_poll() ? 5 : 40;
        what = evnt_multi(MU_KEYBD | MU_BUTTON | MU_MESAG | MU_TIMER, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, message,
                          wait, &mx, &my, &buttons, &state, &key, &clicks);
        if (what & MU_MESAG) {
            if (message[0] == MN_SELECTED) {
                int id = ui_menu_selected(message);
                if (id < 0) form_alert(1, "[1][Panels: Tracker, Tune Deck|and RetroLink for the ST.|Made with ClassicStudio.][ OK ]");
                else if (id) panels_command(id);
            } else if (message[0] == AP_TERM) {
                quitting = 1;
            } else {
                (void)ui_message(message);
            }
        }
        if (what & MU_KEYBD) keyboard((unsigned short)key, state);
        if (what & MU_BUTTON) {
            Window *window = ui_window_of(wind_find(mx, my));
            if (window && window == ui_top() && window->click && mx >= window->work.g_x && my >= window->work.g_y &&
                mx < window->work.g_x + window->work.g_w && my < window->work.g_y + window->work.g_h)
                window->click(mx - window->work.g_x, my - window->work.g_y);
            (void)evnt_button(1, 1, 0, &unused, &unused, &unused, &unused);    /* until it is released */
        }
        tracker_poll();
        deck_poll();
    }

    link_quit();
    music_quit();
    menu_bar(0, MENU_REMOVE);
    ui_end();
    return 0;
}

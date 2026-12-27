/*
 * gemui.h - the small layer of the Panels windows on GEM: several AES windows, each with its own drawing, keys and
 * clicks, and the drawing calls they use. Coordinates are those of the window's work area. A screen of 640 x 400
 * (monochrome) has 8 x 16 character cells, medium resolution 8 x 8.
 */
#ifndef PANELS_GEMUI_H
#define PANELS_GEMUI_H

#include <gem.h>

typedef struct Window Window;
struct Window {
    const char *title;
    short handle;                       /* -1: closed */
    GRECT outer;                        /* where it opens, kept while it is closed */
    GRECT work;
    int min_width, min_height;
    void (*draw)(int parts);            /* parts: the window's own bits, -1 everything */
    void (*key)(int scan, int ascii, int shift);
    void (*click)(int x, int y);
    void (*opened)(void);
    void (*closed)(void);
    int full;
};

#define UI_ALL (-1)

extern short ui_vdi, ui_cw, ui_ch, ui_planes;
extern GRECT ui_desktop;

int ui_start(void);                             /* 0: no GEM or no screen for it */
void ui_end(void);

void ui_window_open(Window *window);            /* or brings it to the top */
void ui_window_close(Window *window);
Window *ui_window_of(short handle);
Window *ui_top(void);
void ui_window_add(Window *window);             /* registers a window, closed */
int ui_message(const short *message);           /* 1: a window message was handled */
void ui_redraw(Window *window, int parts);      /* draws the parts, clipped to what is visible */

/* Drawing, only inside a window's draw function. */
int ui_width(void);
int ui_height(void);
void ui_fill(int x, int y, int width, int height, int colour);      /* 0 white, 1 black */
void ui_pattern(int x, int y, int width, int height, int style);    /* a fill pattern 1 (light) .. 8 */
void ui_invert(int x, int y, int width, int height);
void ui_frame(int x, int y, int width, int height);
void ui_line(int x1, int y1, int x2, int y2);
void ui_ring(int x, int y, int radius);                              /* an eight sided circle */
void ui_triangle(int x1, int y1, int x2, int y2, int x3, int y3);
void ui_text(int x, int y, const char *text);                       /* black on white, opaque */
void ui_text_white(int x, int y, const char *text);                 /* white, transparent */
/* text padded with spaces to columns characters, so that drawing it again needs no clearing */
void ui_line_text(int x, int y, int columns, const char *text);

/* Moves the area's lines up by up pixels by copying the screen, far faster than drawing text again. 0 when the window
 * is partly covered or off the screen: then the caller draws everything. */
int ui_scroll(int x, int y, int width, int height, int up);

/* A push button with an icon or a label. */
enum { ICON_NONE, ICON_PREVIOUS, ICON_PLAY, ICON_PAUSE, ICON_STOP, ICON_NEXT, ICON_UP, ICON_DOWN, ICON_LEFT, ICON_RIGHT,
       ICON_LIST, ICON_REPEAT };
void ui_button(int x, int y, int width, int height, int icon, const char *label, int pressed);

/* The menu bar: menus of item texts with ids; "-" is a line. */
typedef struct { const char *text; int id; } MenuItem;
typedef struct { const char *title; const MenuItem *items; } Menu;
void ui_menu(const Menu *menus, const char *about);
int ui_menu_selected(const short *message);     /* the id of MN_SELECTED, 0 none, -1 About */

#endif

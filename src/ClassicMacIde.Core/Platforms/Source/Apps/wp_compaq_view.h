/*
 * wp_compaq_view.h - the screen of the word processor on the Compaq Portable III and 386, included by wp_dos_text.c when
 * WP_COMPAQ is set. The program keeps its 80 x 25 cells; here a cell is 8 x 16 dots of the 640 x 400 one-bit panel:
 * dark text on lit paper with the real bold, italic and underline, menus in frames, a toolbar of pictures and a ruler.
 */
#include "cpq_screen.h"
#include "cpq_icons.h"

#define ROWS 25
#define A_TOOL 0xEE            /* a cell of the toolbar and ruler band; its character says what is pressed */

static unsigned char screen_open;
static int caret_px = -1, caret_py;
static int pointer_x = -1, pointer_y;
/* What the program has written, and what is on the screen: only the difference is drawn. */
static unsigned short cells[ROWS][COLS], shown[ROWS][COLS];
static int menu_left, menu_width, menu_height;   /* the frame of an open menu, in dots; no frame when the width is 0 */

static void paint_band(void);

static void render(void)
{
    int x, y, band = 0;
    for (y = 1; y <= 2; y++)
        for (x = 0; x < COLS; x++)
            if ((cells[y][x] >> 8) == A_TOOL && cells[y][x] != shown[y][x]) band = 1;
    if (band) paint_band();
    for (y = 0; y < ROWS; y++) {
        for (x = 0; x < COLS; x++) {
            unsigned short cell = cells[y][x];
            unsigned char ch = (unsigned char)cell, attr = (unsigned char)(cell >> 8);
            int style = 0;
            if (attr == A_TOOL) { shown[y][x] = cell; continue; }
            /* The band was just painted over every cell of its rows: a menu there is drawn again. */
            if (cell == shown[y][x] && !(band && y <= 2)) continue;
            shown[y][x] = cell;
            if (attr & A_STYLED && attr != A_REV)
                style = ((attr & WP_BOLD) ? CPQ_BOLD : 0) | ((attr & WP_ITALIC) ? CPQ_ITALIC : 0) |
                        ((attr & WP_UNDERLINE) ? CPQ_UNDERLINE : 0);
            else if (attr == A_BAR) style = CPQ_BOLD;
            cpq_cell(x, y, ch, style, attr == A_REV);
            if (attr == A_BAR && (y == 0 || y == ROWS - 1)) cpq_fill(x * 8, y == 0 ? 15 : y * 16, 8, 1, CPQ_INK);  /* a rule between bar and page */
        }
    }
    if (menu_width) cpq_frame(menu_left, 16, menu_width, menu_height, CPQ_INK);
}

static void present(void)
{
    render();
    cpq_present(mouse.present ? pointer_x : -1, pointer_y, caret_px, caret_py);
}

/* The driver counts 640 x 200 in the CGA mode, the panel has two lines for each. */
static void follow_pointer(void)
{
    int x = (int)mouse.x, y = (int)mouse.y * 2;
    if (x != pointer_x || y != pointer_y) { pointer_x = x; pointer_y = y; present(); }
}

/* One cell. The attribute says what it is: text with styles, a selection or prompt, the bars and the menus. */
static void put(unsigned char x, unsigned char y, char c, unsigned char attr)
{
    cells[y][x] = (unsigned short)((unsigned)attr << 8 | (unsigned char)c);
}

static void write(unsigned char x, unsigned char y, const char *s, unsigned char attr)
{
    while (*s && x < COLS) put(x++, y, *s++, attr);
}

static void fill(unsigned char x, unsigned char y, unsigned char w, unsigned char attr)
{
    while (w-- && x < COLS) put(x++, y, ' ', attr);
}

static void set_cursor(unsigned char x, unsigned char y)
{
    caret_px = x * 8;
    caret_py = y * 16;
}

static void init_video(void)
{
    screen_open = (unsigned char)!cpq_open();
    if (screen_open) dosmouse_reset(&mouse);
}

/* A toolbar button of three cells with its picture; a button that is on is shown dark. */
static unsigned char pressed_style, pressed_align;

static void picture(unsigned char x, const char *const *icon, int on)
{
    int px = x * 8;
    cpq_fill(px, 16, 22, 16, CPQ_PAPER);
    cpq_icon(px + 3, 16, icon);
    cpq_frame(px, 16, 22, 16, CPQ_INK);
    if (on) cpq_invert(px + 1, 17, 20, 14);
}

static const unsigned char tool_x[11] = { 1, 4, 8, 11, 14, 18, 21, 24, 28, 31, 34 };

static void paint_band(void)
{
    int i;
    cpq_fill(0, 16, CPQ_W, 16, CPQ_LIGHT);
    picture(tool_x[0], icon_open, 0);
    picture(tool_x[1], icon_save, 0);
    picture(tool_x[2], icon_bold, pressed_style & WP_BOLD);
    picture(tool_x[3], icon_italic, pressed_style & WP_ITALIC);
    picture(tool_x[4], icon_underline, pressed_style & WP_UNDERLINE);
    picture(tool_x[5], icon_left, pressed_align == WP_LEFT);
    picture(tool_x[6], icon_center, pressed_align == WP_CENTER);
    picture(tool_x[7], icon_right, pressed_align == WP_RIGHT);
    picture(tool_x[8], icon_find, 0);
    picture(tool_x[9], icon_replace, 0);
    picture(tool_x[10], icon_count, 0);
    /* The ruler: a tick for each column of the page, numbered every ten. */
    cpq_fill(0, 32, CPQ_W, 16, CPQ_PAPER);
    cpq_fill(8, 46, WIDTH * 8, 1, CPQ_INK);
    for (i = 0; i <= WIDTH; i++) cpq_fill(8 + i * 8, i % 10 == 0 ? 36 : i % 5 == 0 ? 41 : 43, 1, i % 10 == 0 ? 10 : i % 5 == 0 ? 5 : 3, CPQ_INK);
    for (i = 10; i < WIDTH; i += 10) {
        char number_text[4];
        sprintf(number_text, "%d", i);
        cpq_text(8 + i * 8 + 3, 31, number_text, 0, CPQ_INK);
    }
}

static void draw_toolbar(void)
{
    unsigned char x, state;
    int i;
    pressed_style = wp_current_style(&doc);
    pressed_align = doc.align;
    state = (unsigned char)((pressed_style & 7) | (pressed_align << 3));
    for (i = 0; i < 11; i++) toolbar_x[i] = tool_x[i];
    toolbar_x[11] = 37;
    for (x = 0; x < COLS; x++) {
        cells[1][x] = (unsigned short)((unsigned)A_TOOL << 8 | state);
        cells[2][x] = (unsigned short)((unsigned)A_TOOL << 8 | state);
    }
}

/*
 * ss_compaq_view.h - the screen of the spreadsheet on the Compaq Portable III and 386: 640 x 400 in one bit on the amber
 * plasma panel. Included by ss_dos.c when SS_COMPAQ is set; it draws the same parts as the VGA screen there with dark
 * dots on lit paper: a title bar, a toolbar of pictures, the formula bar, the grid with dotted lines, a bar chart with
 * screens of dots and a status line.
 */
#include "cpq_screen.h"
#include "cpq_icons.h"

static int pointer_x = -1, pointer_y;

/*
 * Only what changed is drawn: each part of the screen keeps a mark of what it shows (a hash of it). A change of the
 * columns or of the chart's place forgets all marks.
 */
#define GRID_SLOTS ((SCREEN_H - GRID_Y - STATUS_H) / ROW_H + 1)
static unsigned long layout_mark, title_mark, tools_mark, chart_mark;
static unsigned long cell_mark[GRID_SLOTS][SS_COLS + 1];       /* [screen row][0 = row heading, else column + 1] */
static unsigned long column_mark[SS_COLS];

static unsigned long mark(unsigned long hash, const void *data, unsigned size)
{
    const unsigned char *at = (const unsigned char *)data;
    while (size--) hash = (hash ^ *at++) * 16777619UL;
    return hash;
}

static unsigned long mark_int(unsigned long hash, int value) { return mark(hash, &value, sizeof value); }

/* 1 when the part has to be drawn: its mark differs from the one kept, which takes the new value. */
static int changed(unsigned long *kept, unsigned long value)
{
    value |= 1;                                                 /* 0 means "never drawn" */
    if (*kept == value) return 0;
    *kept = value;
    return 1;
}

static void present(void)
{
    cpq_present(mouse.present ? pointer_x : -1, pointer_y, -1, -1);
}

/* Shows the pointer where the mouse is now. */
static void follow_pointer(void)
{
    int x, y;
    if (!mouse.present) return;
    mouse_state(&x, &y);
    if (x != pointer_x || y != pointer_y) { pointer_x = x; pointer_y = y; present(); }
}

/* Text in a field of len characters, on paper or (inverse) on ink. */
static void put_field(int x, int y, const char *text, int len, int inverse, int style, int right)
{
    char line[82];
    int n = (int)strlen(text), i;
    if (len > 80) len = 80;
    if (n > len) n = len;
    for (i = 0; i < len; i++) line[i] = ' ';
    memcpy(line + (right ? len - n : 0), text, (size_t)n);
    line[len] = 0;
    cpq_fill(x, y, len * CHAR_W, CHAR_H, inverse ? CPQ_INK : CPQ_PAPER);
    cpq_text(x, y, line, style, inverse ? CPQ_PAPER : CPQ_INK);
}

static void draw_menu(void)
{
    char title[70];
    strcpy(title, " SHEET  -  ");
    strcat(title, filename[0] ? filename : "untitled");
    if (!changed(&title_mark, mark(2166136261UL, title, strlen(title)))) return;
    cpq_fill(0, 0, SCREEN_W, MENU_H, CPQ_INK);
    cpq_text(0, 0, title, CPQ_BOLD, CPQ_PAPER);
    cpq_text(SCREEN_W - 37 * CHAR_W, 0, "F2 Edit  F5 GoTo  F9 Chart  Esc Quit", 0, CPQ_PAPER);
}

static const char *const *tool_icon(int command)
{
    switch (command) {
    case CMD_NEW: return icon_new;
    case CMD_OPEN: return icon_open;
    case CMD_SAVE: return icon_save;
    case CMD_SUM: return icon_sum;
    case CMD_CLEAR: return icon_clear;
    case CMD_DOWN: return icon_down;
    case CMD_RIGHT: return icon_right_fill;
    case CMD_NARROW: return icon_narrow;
    case CMD_WIDE: return icon_wide;
    case CMD_CHART: return icon_chart;
    case CMD_QUIT: return icon_quit;
    default: return 0;                                  /* the number formats keep their words */
    }
}

static void draw_toolbar(void)
{
    int i, x = 6;
    if (!changed(&tools_mark, mark_int(2166136261UL, show_chart))) return;
    cpq_fill(0, TOOL_Y, SCREEN_W, TOOL_H, CPQ_LIGHT);
    cpq_fill(0, TOOL_Y + TOOL_H - 1, SCREEN_W, 1, CPQ_INK);
    for (i = 0; i < TOOL_COUNT; i++) {
        if (tools[i].label == 0) { x += tools[i].width; continue; }
        cpq_fill(x, TOOL_Y + 4, 24, 24, CPQ_PAPER);
        cpq_frame(x, TOOL_Y + 4, 24, 24, CPQ_INK);
        cpq_fill(x + 1, TOOL_Y + 28, 24, 1, CPQ_INK);    /* a shadow */
        cpq_fill(x + 24, TOOL_Y + 5, 1, 24, CPQ_INK);
        if (tool_icon(tools[i].command)) cpq_icon(x + 4, TOOL_Y + 8, tool_icon(tools[i].command));
        else cpq_text(x + (24 - (int)strlen(tools[i].label) * CHAR_W) / 2, TOOL_Y + 8, tools[i].label, 0, CPQ_INK);
        if (tools[i].command == CMD_CHART && show_chart) cpq_invert(x + 1, TOOL_Y + 5, 22, 22);
        x += tool_w(i) + 4;
    }
}

static void draw_formula_bar(void)
{
    char name[8], text[SS_MAX_INPUT + 8];
    const char *label = prompt_mode == 1 ? "Save as" : prompt_mode == 2 ? "Open" : prompt_mode == 3 ? "Go to" : "";
    cpq_fill(0, FORMULA_Y, SCREEN_W, 16, CPQ_PAPER);
    ss_cell_name(cur_c, cur_r, name);
    put_field(8, FORMULA_Y, name, 4, 1, CPQ_BOLD, 0);
    cpq_text(48, FORMULA_Y, "=", CPQ_BOLD, CPQ_INK);
    if (prompt_mode || editing) { strcpy(text, edit_buf); strcat(text, "_"); }
    else { ss_source(cur_c, cur_r, text, (int)sizeof(text)); }
    put_field(64, FORMULA_Y, text, 62, 0, 0, 0);
    if (label[0]) put_field(SCREEN_W - 8 * CHAR_W, FORMULA_Y, label, 7, 1, 0, 0);
    cpq_fill(0, FORMULA_Y + 15, SCREEN_W, 1, CPQ_INK);
}

/* A column or row heading: framed, and dark when it is part of the selection. */
static void heading(int x, int y, int w, const char *text, int selected, unsigned long *kept)
{
    if (!changed(kept, mark_int(mark(2166136261UL, text, strlen(text)), selected))) return;
    cpq_fill(x, y, w, ROW_H, selected ? CPQ_INK : CPQ_LIGHT);
    cpq_fill(x + w - 1, y, 1, ROW_H, CPQ_INK);
    cpq_fill(x, y + ROW_H - 1, w, 1, CPQ_INK);
    {
        int tx = x + (w - (int)strlen(text) * CHAR_W) / 2;
        if (!selected) cpq_fill(tx - 1, y + 1, (int)strlen(text) * CHAR_W + 2, ROW_H - 2, CPQ_PAPER);
        cpq_text(tx, y, text, CPQ_BOLD, selected ? CPQ_PAPER : CPQ_INK);
    }
}

/* Cells: numbers right aligned, formulas in italic, errors bold; the selection dotted, the current cell dark. */
static void draw_cell(int c, int r, int x, int y, int selected, int active)
{
    char text[44];
    int right = ss_display(c, r, text, ss_col_width(c));
    int width = col_px(c), style = 0, length = (int)strlen(text), tx;
    if (ss_error(c, r) != SS_OK) style = CPQ_BOLD;
    else if (ss_kind(c, r) == SS_FORMULA) style = CPQ_ITALIC;
    if (length > ss_col_width(c)) length = ss_col_width(c);
    text[length] = 0;
    tx = right ? x + width - length * CHAR_W : x;       /* whole bytes: the last dot column of a glyph is blank */
    if (!changed(&cell_mark[(y - GRID_Y) / ROW_H][c - left_c + 1],
                 mark_int(mark_int(mark_int(mark(2166136261UL, text, (unsigned)length), style), selected * 2 + active), tx))) return;
    cpq_fill(x, y, width, ROW_H, active ? CPQ_INK : CPQ_PAPER);
    cpq_text(tx, y, text, style, active ? CPQ_PAPER : CPQ_INK);
    if (selected && !active) cpq_invert(x, y, width - 1, ROW_H - 1);
    cpq_fill(x, y + ROW_H - 1, width, 1, CPQ_GRAY);     /* dotted grid lines */
    cpq_fill(x + width - 1, y, 1, ROW_H, CPQ_GRAY);
}

static void draw_grid(void)
{
    int c, r, x, y, c0, r0, c1, r1, rows = grid_rows();
    char num[8], head[2];
    unsigned long layout;
    static unsigned long corner_mark;
    sel_bounds(&c0, &r0, &c1, &r1);
    layout = mark_int(mark_int(2166136261UL, left_c), show_chart);
    for (c = 0; c < SS_COLS; c++) layout = mark_int(layout, ss_col_width(c));
    if (changed(&layout_mark, layout)) {
        memset(cell_mark, 0, sizeof cell_mark);
        memset(column_mark, 0, sizeof column_mark);
        corner_mark = 0;
        chart_mark = 0;
    }
    heading(0, HEAD_Y, ROWHDR_W, "", 0, &corner_mark);
    x = ROWHDR_W;
    head[1] = 0;
    for (c = left_c; c < SS_COLS && x + col_px(c) <= SCREEN_W; c++) {
        head[0] = (char)('A' + c);
        heading(x, HEAD_Y, col_px(c), head, c >= c0 && c <= c1, &column_mark[c]);
        x += col_px(c);
    }
    if (x < SCREEN_W) cpq_fill(x, HEAD_Y, SCREEN_W - x, ROW_H, CPQ_GRAY);
    for (r = top_r; r < top_r + rows; r++) {
        y = GRID_Y + (r - top_r) * ROW_H;
        if (r >= SS_ROWS) { cpq_fill(0, y, SCREEN_W, ROW_H, CPQ_GRAY); continue; }
        sprintf(num, "%d", r + 1);
        heading(0, y, ROWHDR_W, num, r >= r0 && r <= r1, &cell_mark[r - top_r][0]);
        x = ROWHDR_W;
        for (c = left_c; c < SS_COLS && x + col_px(c) <= SCREEN_W; c++) {
            draw_cell(c, r, x, y, c >= c0 && c <= c1 && r >= r0 && r <= r1, c == cur_c && r == cur_r);
            x += col_px(c);
        }
        if (x < SCREEN_W) cpq_fill(x, y, SCREEN_W - x, ROW_H, CPQ_GRAY);
    }
}

/* Bar chart of the selection, or of the numbers of the current column when only one cell is selected. */
static void draw_chart(void)
{
    static const int paints[] = { CPQ_INK, CPQ_GRAY, CPQ_LIGHT };
    int c0, r0, c1, r1, r, c, n = 0, count = 0, top_y, bottom_y, left_x, slot, plot_h;
    double top = 0;
    char title[24], label[12], value[20];
    int y0 = grid_bottom();
    int bottom = SCREEN_H - STATUS_H;
    unsigned long shows = 2166136261UL;
    if (!show_chart) {
        if (y0 < bottom && changed(&chart_mark, shows)) cpq_fill(0, y0, SCREEN_W, bottom - y0, CPQ_PAPER);
        return;
    }
    sel_bounds(&c0, &r0, &c1, &r1);
    if (c0 == c1 && r0 == r1) {
        c0 = cur_c;
        r0 = 0;
        for (;;) {
            r1 = SS_ROWS - 1;
            while (r1 > 0 && !is_number(c0, r1)) r1--;
            if (r1 > 0 || is_number(c0, 0) || c0 >= SS_COLS - 1) break;
            c0++;   /* a text column: chart the next column that holds numbers */
        }
        c1 = c0;
    }
    shows = mark_int(mark_int(mark_int(mark_int(shows, c0), r0), c1), r1);
    for (r = r0; r <= r1; r++) { for (c = c0; c <= c1; c++) {
        if (is_number(c, r)) { ss_num v = ss_value(c, r); shows = mark(mark_int(shows, r * SS_COLS + c), &v, sizeof v); }
        if (c0 > 0 && ss_kind(c0 - 1, r) == SS_TEXT) { ss_display(c0 - 1, r, label, 8); shows = mark(shows, label, strlen(label)); }
    } }
    if (!changed(&chart_mark, shows)) return;
    cpq_fill(0, y0, SCREEN_W, bottom - y0, CPQ_PAPER);
    cpq_fill(0, y0, SCREEN_W, 1, CPQ_INK);
    ss_cell_name(c0, r0, title);
    strcat(title, ":");
    ss_cell_name(c1, r1, title + strlen(title));
    y0 += 1;
    cpq_text(8, y0, "Chart", CPQ_BOLD, CPQ_INK);
    cpq_text(8 + 6 * CHAR_W, y0, title, 0, CPQ_INK);
    for (r = r0; r <= r1; r++) { for (c = c0; c <= c1; c++) {
        if (is_number(c, r)) { count++; if ((double)ss_value(c, r) > top) top = (double)ss_value(c, r); }
    } }
    if (count == 0) { cpq_text(8, y0 + 24, "No numbers in the selection.", 0, CPQ_INK); return; }
    top_y = y0 + 32;
    bottom_y = bottom - 18;
    left_x = 48;
    plot_h = bottom_y - top_y;
    cpq_fill(left_x, y0 + 16, 1, bottom_y - y0 - 15, CPQ_INK);
    cpq_fill(left_x, bottom_y, SCREEN_W - 8 - left_x, 1, CPQ_INK);
    slot = (SCREEN_W - 8 - left_x - 8) / count;
    if (slot > 72) slot = 72;
    if (slot < 16) slot = 16;
    for (r = r0; r <= r1; r++) {
        for (c = c0; c <= c1; c++) {
            int height, bx;
            double v;
            if (!is_number(c, r) || n >= count) continue;
            v = (double)ss_value(c, r);
            height = top > 0 && v > 0 ? (int)(v * plot_h / top) : 0;
            bx = left_x + 8 + n * slot;
            if (bx + slot > SCREEN_W) break;
            cpq_fill(bx, bottom_y - height, slot - 8, height, paints[n % 3]);
            cpq_frame(bx, bottom_y - height, slot - 8, height + 1, CPQ_INK);
            ss_format_number(ss_value(c, r), SS_FMT_GENERAL, value);
            if ((int)strlen(value) * CHAR_W <= slot) cpq_text(bx, bottom_y - height - 16, value, 0, CPQ_INK);
            if (c0 > 0 && ss_kind(c0 - 1, r) == SS_TEXT) ss_display(c0 - 1, r, label, slot / CHAR_W > 8 ? 8 : slot / CHAR_W);
            else ss_cell_name(c, r, label);
            cpq_text(bx, bottom_y + 2, label, 0, CPQ_INK);
            n++;
        }
    }
}

static void draw_status(void)
{
    cpq_fill(0, SCREEN_H - STATUS_H, SCREEN_W, 1, CPQ_INK);
    put_field(0, SCREEN_H - STATUS_H + 1, status[0] ? status : "Type a number, text or =formula.  Drag to select a range.",
              80, 0, 0, 0);
}

static void draw_all(void)
{
    draw_menu();
    draw_toolbar();
    draw_formula_bar();
    draw_grid();
    draw_chart();
    draw_status();
    present();
}

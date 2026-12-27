/* gemui.h: several GEM windows, their rectangle lists, drawing and the menu bar. */
#include <mint/osbind.h>
#include <string.h>
#include "gemui.h"

short ui_vdi, ui_cw, ui_ch, ui_planes;
GRECT ui_desktop;

#define MAX_WINDOWS 4
static Window *windows[MAX_WINDOWS];
static int window_count;
static Window *drawing;
static GRECT clipped;                   /* the visible rectangle being drawn */
/* The ROM font of the screen's cell height, for writing lines of text straight into the screen. */
static const unsigned char *font;
static unsigned short font_width;
static int screen_width;
static const short KIND = NAME | CLOSER | MOVER | SIZER | FULLER;

/* Line-A's table of ROM fonts: 0 is 6 x 6, 1 is 8 x 8, 2 is 8 x 16. */
static void find_font(void)
{
    register void **headers __asm__("a1");
    const unsigned char *header;
    __asm__ volatile(".dc.w 0xa000" : "=r"(headers) :: "d0", "d1", "d2", "a0", "a2", "cc", "memory");
    header = (const unsigned char *)headers[ui_ch >= 16 ? 2 : 1];
    font = *(const unsigned char *const *)(header + 76);
    font_width = *(const unsigned short *)(header + 80);
}

int ui_start(void)
{
    short work_in[11], work_out[57], box_w, box_h, i;
    if (appl_init() < 0) return 0;
    ui_vdi = graf_handle(&ui_cw, &ui_ch, &box_w, &box_h);
    for (i = 0; i < 10; ++i) work_in[i] = 1;
    work_in[10] = 2;
    v_opnvwk(work_in, &ui_vdi, work_out);
    if (!ui_vdi) return 0;
    vq_extnd(ui_vdi, 1, work_out);
    ui_planes = work_out[4];
    vq_extnd(ui_vdi, 0, work_out);
    screen_width = work_out[0] + 1;
    if (screen_width == 640 && ui_cw == 8 && ui_planes <= 2) find_font();
    vst_alignment(ui_vdi, 0, 5, &i, &i);            /* text is placed by its top left corner */
    wind_get_grect(0, WF_WORKXYWH, &ui_desktop);
    graf_mouse(ARROW, 0);
    return 1;
}

void ui_end(void)
{
    int i;
    for (i = 0; i < window_count; ++i) ui_window_close(windows[i]);
    v_clsvwk(ui_vdi);
    appl_exit();
}

void ui_window_add(Window *window)
{
    window->handle = -1;
    if (window_count < MAX_WINDOWS) windows[window_count++] = window;
}

Window *ui_window_of(short handle)
{
    int i;
    for (i = 0; i < window_count; ++i)
        if (windows[i]->handle >= 0 && windows[i]->handle == handle) return windows[i];
    return 0;
}

Window *ui_top(void)
{
    short top = 0, a, b, c;
    wind_get(0, WF_TOP, &top, &a, &b, &c);
    return ui_window_of(top);
}

/* Text on a byte boundary is several times faster (the VDI then copies the font straight into the screen), so a window's
 * work area always starts on one. */
static void align(GRECT *outer)
{
    GRECT work;
    short shift;
    wind_calc_grect(WC_WORK, KIND, outer, &work);
    shift = (short)(((work.g_x + 7) & ~7) - work.g_x);
    outer->g_x += shift;
    if (outer->g_x + outer->g_w > ui_desktop.g_x + ui_desktop.g_w && outer->g_w - shift >= 0) outer->g_w -= shift;
}

void ui_window_open(Window *window)
{
    if (window->handle >= 0) {
        wind_set(window->handle, WF_TOP, 0, 0, 0, 0);
        return;
    }
    window->handle = wind_create_grect(KIND, &ui_desktop);
    if (window->handle < 0) {
        form_alert(1, "[1][No more windows.][ OK ]");
        return;
    }
    wind_set_str(window->handle, WF_NAME, (char *)window->title);
    align(&window->outer);
    wind_open_grect(window->handle, &window->outer);
    wind_get_grect(window->handle, WF_WORKXYWH, &window->work);
    if (window->opened) window->opened();
}

void ui_window_close(Window *window)
{
    if (window->handle < 0) return;
    wind_get_grect(window->handle, WF_CURRXYWH, &window->outer);
    wind_close(window->handle);
    wind_delete(window->handle);
    window->handle = -1;
    if (window->closed) window->closed();
}

/* ---- drawing ---- */

static int clip_to(const GRECT *a, const GRECT *b, GRECT *out)
{
    short x = a->g_x > b->g_x ? a->g_x : b->g_x, y = a->g_y > b->g_y ? a->g_y : b->g_y;
    short right = a->g_x + a->g_w < b->g_x + b->g_w ? a->g_x + a->g_w : b->g_x + b->g_w;
    short bottom = a->g_y + a->g_h < b->g_y + b->g_h ? a->g_y + a->g_h : b->g_y + b->g_h;
    out->g_x = x;
    out->g_y = y;
    out->g_w = right - x;
    out->g_h = bottom - y;
    return out->g_w > 0 && out->g_h > 0;
}

static void paint(Window *window, const GRECT *area, int parts)
{
    GRECT list, part, visible;
    short clip[4];
    if (window->handle < 0 || !window->draw) return;
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, 0);
    wind_get_grect(window->handle, WF_FIRSTXYWH, &list);
    drawing = window;
    while (list.g_w && list.g_h) {
        if (clip_to(&list, area, &part) && clip_to(&part, &ui_desktop, &visible)) {
            clip[0] = visible.g_x;
            clip[1] = visible.g_y;
            clip[2] = visible.g_x + visible.g_w - 1;
            clip[3] = visible.g_y + visible.g_h - 1;
            vs_clip(ui_vdi, 1, clip);
            clipped = visible;
            if (parts == UI_ALL) ui_fill(0, 0, window->work.g_w, window->work.g_h, 0);
            window->draw(parts);
        }
        wind_get_grect(window->handle, WF_NEXTXYWH, &list);
    }
    drawing = 0;
    vs_clip(ui_vdi, 0, clip);
    graf_mouse(M_ON, 0);
    wind_update(END_UPDATE);
}

void ui_redraw(Window *window, int parts)
{
    if (window->handle >= 0) paint(window, &window->work, parts);
}

int ui_message(const short *message)
{
    Window *window = ui_window_of(message[3]);
    GRECT r;
    switch (message[0]) {
    case WM_REDRAW:
        if (window) {
            r.g_x = message[4];
            r.g_y = message[5];
            r.g_w = message[6];
            r.g_h = message[7];
            paint(window, &r, UI_ALL);
        }
        return 1;
    case WM_TOPPED:
    case WM_NEWTOP:
        if (window) wind_set(window->handle, WF_TOP, 0, 0, 0, 0);
        return 1;
    case WM_CLOSED:
        if (window) ui_window_close(window);
        return 1;
    case WM_MOVED:
    case WM_SIZED:
    case WM_FULLED:
        if (!window) return 1;
        r.g_x = message[4];
        r.g_y = message[5];
        r.g_w = message[6];
        r.g_h = message[7];
        if (message[0] == WM_FULLED) {
            if (window->full) r = window->outer;
            else {
                wind_get_grect(window->handle, WF_CURRXYWH, &window->outer);
                r = ui_desktop;
            }
            window->full = !window->full;
        } else {
            window->full = 0;
            if (r.g_w < window->min_width) r.g_w = window->min_width;
            if (r.g_h < window->min_height) r.g_h = window->min_height;
        }
        if (!window->full) align(&r);
        {
            short old_w = window->work.g_w, old_h = window->work.g_h;
            wind_set_grect(window->handle, WF_CURRXYWH, &r);
            wind_get_grect(window->handle, WF_WORKXYWH, &window->work);
            /* GEM sends no redraw when a window only shrinks: draw the new layout ourselves. */
            if (old_w != window->work.g_w || old_h != window->work.g_h) paint(window, &window->work, UI_ALL);
        }
        return 1;
    default:
        return 0;
    }
}

int ui_width(void) { return drawing->work.g_w; }
int ui_height(void) { return drawing->work.g_h; }

static void box(int x, int y, int width, int height, short *points)
{
    points[0] = drawing->work.g_x + x;
    points[1] = drawing->work.g_y + y;
    points[2] = points[0] + width - 1;
    points[3] = points[1] + height - 1;
}

static void area(int x, int y, int width, int height, short interior, short style, short colour, short mode)
{
    short points[4];
    if (width <= 0 || height <= 0) return;
    box(x, y, width, height, points);
    vswr_mode(ui_vdi, mode);
    vsf_perimeter(ui_vdi, 0);
    vsf_color(ui_vdi, colour);
    vsf_interior(ui_vdi, interior);
    vsf_style(ui_vdi, style);
    vr_recfl(ui_vdi, points);
    vswr_mode(ui_vdi, MD_REPLACE);
}

void ui_fill(int x, int y, int width, int height, int colour)
{
    area(x, y, width, height, FIS_SOLID, 1, colour ? 1 : 0, MD_REPLACE);
}

void ui_pattern(int x, int y, int width, int height, int style)
{
    area(x, y, width, height, FIS_PATTERN, style, 1, MD_REPLACE);
}

void ui_invert(int x, int y, int width, int height)
{
    area(x, y, width, height, FIS_SOLID, 1, 1, MD_XOR);
}

void ui_line(int x1, int y1, int x2, int y2)
{
    short points[4];
    points[0] = drawing->work.g_x + x1;
    points[1] = drawing->work.g_y + y1;
    points[2] = drawing->work.g_x + x2;
    points[3] = drawing->work.g_y + y2;
    vsl_color(ui_vdi, 1);
    v_pline(ui_vdi, 2, points);
}

void ui_frame(int x, int y, int width, int height)
{
    ui_fill(x, y, width, 1, 1);
    ui_fill(x, y + height - 1, width, 1, 1);
    ui_fill(x, y, 1, height, 1);
    ui_fill(x + width - 1, y, 1, height, 1);
}

/* Eight straight lines: v_circle computes its outline every time and is far slower. */
void ui_ring(int x, int y, int radius)
{
    short points[18], cx = drawing->work.g_x + x, cy = drawing->work.g_y + y, a = (short)(radius * 2 / 5), r = (short)radius;
    points[0] = cx - a; points[1] = cy - r;
    points[2] = cx + a; points[3] = cy - r;
    points[4] = cx + r; points[5] = cy - a;
    points[6] = cx + r; points[7] = cy + a;
    points[8] = cx + a; points[9] = cy + r;
    points[10] = cx - a; points[11] = cy + r;
    points[12] = cx - r; points[13] = cy + a;
    points[14] = cx - r; points[15] = cy - a;
    points[16] = cx - a; points[17] = cy - r;
    vsl_color(ui_vdi, 1);
    v_pline(ui_vdi, 9, points);
}

void ui_triangle(int x1, int y1, int x2, int y2, int x3, int y3)
{
    short points[8];
    points[0] = drawing->work.g_x + x1;
    points[1] = drawing->work.g_y + y1;
    points[2] = drawing->work.g_x + x2;
    points[3] = drawing->work.g_y + y2;
    points[4] = drawing->work.g_x + x3;
    points[5] = drawing->work.g_y + y3;
    vsf_color(ui_vdi, 1);
    vsf_interior(ui_vdi, FIS_SOLID);
    vsf_perimeter(ui_vdi, 1);
    v_fillarea(ui_vdi, 3, points);
}

static void text_at(int x, int y, const char *text, short colour, short mode)
{
    vswr_mode(ui_vdi, mode);
    vst_color(ui_vdi, colour);
    v_gtext(ui_vdi, (drawing->work.g_x + x + 4) & ~7, drawing->work.g_y + y, (char *)text);
    vswr_mode(ui_vdi, MD_REPLACE);
}

void ui_text(int x, int y, const char *text) { text_at(x, y, text, 1, MD_REPLACE); }
void ui_text_white(int x, int y, const char *text) { text_at(x, y, text, 0, MD_TRANS); }

/* A line of black on white text on a byte boundary, written into the screen: many times faster than v_gtext, which a
 * tracker that redraws thirty lines needs. Only when the whole line is visible; the mouse pointer is already off. */
static int fast_line(int x, int y, int columns, const char *text)
{
    int sx = (drawing->work.g_x + x + 4) & ~7, sy = drawing->work.g_y + y, column, row, pitch;
    unsigned char *screen;
    if (!font || sx < clipped.g_x || sy < clipped.g_y || sx + columns * 8 > clipped.g_x + clipped.g_w ||
        sy + ui_ch > clipped.g_y + clipped.g_h)
        return 0;
    pitch = ui_planes == 1 ? 80 : 160;
    screen = (unsigned char *)Logbase() + (long)sy * pitch;
    for (column = 0; column < columns; ++column) {
        int at = (sx >> 3) + column;
        const unsigned char *glyph = font + (unsigned char)text[column];
        unsigned char *to = screen + (ui_planes == 1 ? at : ((at >> 1) << 2) + (at & 1));
        for (row = 0; row < ui_ch; ++row, to += pitch, glyph += font_width) {
            to[0] = *glyph;
            if (ui_planes == 2) to[2] = *glyph;
        }
    }
    return 1;
}

void ui_line_text(int x, int y, int columns, const char *text)
{
    static char line[90];
    int i = 0;
    if (columns > 88) columns = 88;
    if (columns <= 0) return;
    while (i < columns && text[i]) { line[i] = text[i]; ++i; }
    while (i < columns) line[i++] = ' ';
    line[i] = 0;
    if (!fast_line(x, y, columns, line)) ui_text(x, y, line);
}

int ui_scroll(int x, int y, int width, int height, int up)
{
    GRECT first, want, part;
    MFDB screen;
    short points[8];
    want.g_x = drawing->work.g_x + x;
    want.g_y = drawing->work.g_y + y;
    want.g_w = width;
    want.g_h = height;
    if (up <= 0 || up >= height) return 0;
    wind_get_grect(drawing->handle, WF_FIRSTXYWH, &first);
    if (!clip_to(&want, &first, &part) || part.g_w != want.g_w || part.g_h != want.g_h) return 0;
    if (!clip_to(&want, &ui_desktop, &part) || part.g_w != want.g_w || part.g_h != want.g_h) return 0;
    screen.fd_addr = 0;
    points[0] = want.g_x;
    points[1] = want.g_y + up;
    points[2] = want.g_x + width - 1;
    points[3] = want.g_y + height - 1;
    points[4] = want.g_x;
    points[5] = want.g_y;
    points[6] = points[2];
    points[7] = want.g_y + height - 1 - up;
    vro_cpyfm(ui_vdi, S_ONLY, points, &screen, &screen);
    return 1;
}

void ui_button(int x, int y, int width, int height, int icon, const char *label, int pressed)
{
    int cx = x + width / 2, cy = y + height / 2, h = height / 4 + 1, w = h;
    ui_fill(x, y, width, height, 0);
    ui_frame(x, y, width, height);
    ui_fill(x + 2, y + height, width - 1, 1, 1);        /* a shadow below and to the right */
    ui_fill(x + width, y + 2, 1, height - 1, 1);
    switch (icon) {
    case ICON_PLAY: ui_triangle(cx - w, cy - h, cx + w, cy, cx - w, cy + h); break;
    case ICON_PAUSE: ui_fill(cx - w, cy - h, 3, 2 * h + 1, 1); ui_fill(cx + w - 2, cy - h, 3, 2 * h + 1, 1); break;
    case ICON_STOP: ui_fill(cx - h, cy - h, 2 * h + 1, 2 * h + 1, 1); break;
    case ICON_NEXT: ui_triangle(cx - w - 2, cy - h, cx + w - 2, cy, cx - w - 2, cy + h); ui_fill(cx + w - 1, cy - h, 2, 2 * h + 1, 1); break;
    case ICON_PREVIOUS: ui_triangle(cx + w + 2, cy - h, cx - w + 2, cy, cx + w + 2, cy + h); ui_fill(cx - w, cy - h, 2, 2 * h + 1, 1); break;
    case ICON_UP: ui_triangle(cx, cy - h, cx + w, cy + h, cx - w, cy + h); break;
    case ICON_DOWN: ui_triangle(cx, cy + h, cx + w, cy - h, cx - w, cy - h); break;
    case ICON_LEFT: ui_triangle(cx - w, cy, cx + w, cy - h, cx + w, cy + h); break;
    case ICON_RIGHT: ui_triangle(cx + w, cy, cx - w, cy - h, cx - w, cy + h); break;
    case ICON_LIST: { int i; for (i = -1; i <= 1; ++i) { ui_fill(cx - w - 1, cy + i * h, 2, 2, 1); ui_fill(cx - w + 3, cy + i * h, 2 * w - 1, 2, 1); } } break;
    case ICON_REPEAT:
        ui_frame(cx - w - 1, cy - h + 1, 2 * w + 3, 2 * h - 1);
        ui_fill(cx - 2, cy - h - 1, 5, 4, 0);
        ui_triangle(cx - 1, cy - h - 2, cx + 4, cy - h + 1, cx - 1, cy - h + 4);
        break;
    default: break;
    }
    if (label) ui_text(cx - (int)strlen(label) * ui_cw / 2, cy - ui_ch / 2, label);
    if (pressed) ui_invert(x + 1, y + 1, width - 2, height - 2);
}

/* ---- the menu bar ---- */

#define MAX_OBJECTS 64
static OBJECT tree[MAX_OBJECTS];
static int object_count;
static int item_ids[MAX_OBJECTS];
static char item_text[MAX_OBJECTS][28];
static char about_text[28];
static int about_object;

static int add_object(int parent, unsigned short type, long spec, int x, int y, int w, int h)
{
    int i = object_count++;
    OBJECT *o = &tree[i];
    o->ob_next = o->ob_head = o->ob_tail = -1;
    o->ob_type = type;
    o->ob_flags = 0;
    o->ob_state = 0;
    o->ob_spec.index = spec;
    o->ob_x = (short)x;
    o->ob_y = (short)y;
    o->ob_width = (short)w;
    o->ob_height = (short)h;
    if (parent >= 0) {
        o->ob_next = (short)parent;
        if (tree[parent].ob_head < 0) tree[parent].ob_head = (short)i;
        else tree[tree[parent].ob_tail].ob_next = (short)i;
        tree[parent].ob_tail = (short)i;
    }
    return i;
}

static char *keep_text(const char *before, const char *text, const char *after)
{
    char *kept = item_text[object_count];
    strcpy(kept, before);
    strncat(kept, text, 24);
    strncat(kept, after, 27 - strlen(kept));
    return kept;
}

void ui_menu(const Menu *menus, const char *about)
{
    static char line[] = "----------------------------------------";
    short screen_x, screen_y, screen_w, screen_h, char_w = ui_cw, char_h = ui_ch, box_w, box_h, a;
    int bar, active, screen, m, i, x, box_object, n, width;
    int title_x[8], title_w[8];
    graf_handle(&a, &a, &box_w, &box_h);
    wind_get(0, WF_CURRXYWH, &screen_x, &screen_y, &screen_w, &screen_h);
    object_count = 0;
    add_object(-1, G_IBOX, 0, 0, 0, screen_w, screen_h);
    bar = add_object(0, G_BOX, 0x00001100L, 0, 0, screen_w, box_h);
    active = add_object(bar, G_IBOX, 0, char_w, 0, 0, box_h);
    title_w[0] = 6 * char_w;
    title_x[0] = 0;
    add_object(active, G_TITLE, (long)keep_text(" ", "Desk", " "), 0, 0, title_w[0], box_h);
    x = title_w[0];
    for (m = 0; menus[m].title && m < 6; ++m) {
        title_w[m + 1] = (int)(strlen(menus[m].title) + 2) * char_w;
        title_x[m + 1] = x;
        add_object(active, G_TITLE, (long)keep_text(" ", menus[m].title, " "), x, 0, title_w[m + 1], box_h);
        x += title_w[m + 1];
    }
    tree[active].ob_width = (short)x;
    screen = add_object(0, G_IBOX, 0, 0, box_h, screen_w, screen_h - box_h);

    width = 20 * char_w;
    box_object = add_object(screen, G_BOX, 0x00FF1100L, char_w, 0, width, 8 * char_h);
    strcpy(about_text, "  About ");
    strncat(about_text, about, 14);
    about_object = add_object(box_object, G_STRING, (long)about_text, 0, 0, width, char_h);
    i = add_object(box_object, G_STRING, (long)"--------------------", 0, char_h, width, char_h);
    tree[i].ob_state = OS_DISABLED;
    for (n = 0; n < 6; ++n) add_object(box_object, G_STRING, (long)keep_text("  ", "Desk Accessory", ""), 0, (2 + n) * char_h, width, char_h);

    for (m = 0; menus[m].title && m < 6; ++m) {
        const MenuItem *items = menus[m].items;
        int left, longest = 8, rows = 0;
        for (i = 0; items[i].text; ++i, ++rows)
            if ((int)strlen(items[i].text) + 3 > longest) longest = (int)strlen(items[i].text) + 3;
        width = longest * char_w;
        left = char_w + title_x[m + 1];
        if (left + width > screen_w - char_w) left = screen_w - char_w - width;
        box_object = add_object(screen, G_BOX, 0x00FF1100L, left, 0, width, rows * char_h);
        for (i = 0; i < rows && object_count < MAX_OBJECTS - 1; ++i) {
            int object;
            if (items[i].text[0] == '-') {
                object = add_object(box_object, G_STRING, (long)line + 40 - longest, 0, i * char_h, width, char_h);
                tree[object].ob_state = OS_DISABLED;
            } else {
                object = add_object(box_object, G_STRING, (long)keep_text("  ", items[i].text, ""), 0, i * char_h, width, char_h);
                item_ids[object] = items[i].id;
            }
        }
    }
    tree[object_count - 1].ob_flags |= OF_LASTOB;
    menu_bar(tree, MENU_INSTALL);
}

int ui_menu_selected(const short *message)
{
    int object = message[4];
    menu_tnormal(tree, message[3], 1);
    if (object == about_object) return -1;
    return object > 0 && object < MAX_OBJECTS ? item_ids[object] : 0;
}

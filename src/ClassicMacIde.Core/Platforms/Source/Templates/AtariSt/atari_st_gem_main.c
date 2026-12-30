/* /*@TITLE@*/ - a GEM application: one window that redraws itself and closes with its close box. */
#include <gem.h>
#include <mint/osbind.h>

static short vdi_handle, window;

static void open_workstation(void)
{
    short work_in[11], work_out[57];
    short i;
    short cw, ch, bw, bh;
    for (i = 0; i < 10; ++i) work_in[i] = 1;
    work_in[10] = 2;
    vdi_handle = graf_handle(&cw, &ch, &bw, &bh);
    v_opnvwk(work_in, &vdi_handle, work_out);
}

static void draw(short x, short y, short w, short h)
{
    short clip[4], box[4];
    short bx, by, bw, bh, list[4];
    wind_update(BEG_UPDATE);
    v_hide_c(vdi_handle);
    wind_get(window, WF_FIRSTXYWH, &list[0], &list[1], &list[2], &list[3]);
    while (list[2] && list[3]) {
        short left = list[0] > x ? list[0] : x, top = list[1] > y ? list[1] : y;
        short right = list[0] + list[2] < x + w ? list[0] + list[2] : x + w;
        short bottom = list[1] + list[3] < y + h ? list[1] + list[3] : y + h;
        if (right > left && bottom > top) {
            clip[0] = left; clip[1] = top; clip[2] = right - 1; clip[3] = bottom - 1;
            vs_clip(vdi_handle, 1, clip);
            wind_get(window, WF_WORKXYWH, &bx, &by, &bw, &bh);
            box[0] = bx; box[1] = by; box[2] = bx + bw - 1; box[3] = by + bh - 1;
            vsf_color(vdi_handle, 0);
            vsf_interior(vdi_handle, 1);
            v_bar(vdi_handle, box);
            v_gtext(vdi_handle, bx + 8, by + 24, "Hello from /*@TITLE@*/");
            v_gtext(vdi_handle, bx + 8, by + 48, "Close the window to quit.");
        }
        wind_get(window, WF_NEXTXYWH, &list[0], &list[1], &list[2], &list[3]);
    }
    v_show_c(vdi_handle, 1);
    wind_update(END_UPDATE);
}

int main(void)
{
    short dx, dy, dw, dh, message[8];
    short kind = NAME | CLOSER | MOVER;
    static char title[] = " /*@TITLE@*/ ";

    if (appl_init() < 0) return 1;
    graf_mouse(ARROW, 0);
    open_workstation();
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    window = wind_create(kind, dx, dy, dw, dh);
    if (window >= 0) {
        wind_set(window, WF_NAME, (short)((long)title >> 16), (short)((long)title & 0xFFFF), 0, 0);
        wind_open(window, dx + 16, dy + 16, dw - 32, dh - 32);
        for (;;) {
            evnt_mesag(message);
            if (message[0] == WM_REDRAW) draw(message[4], message[5], message[6], message[7]);
            else if (message[0] == WM_TOPPED) wind_set(window, WF_TOP, 0, 0, 0, 0);
            else if (message[0] == WM_MOVED) wind_set(window, WF_CURRXYWH, message[4], message[5], message[6], message[7]);
            else if (message[0] == WM_CLOSED) break;
        }
        wind_close(window);
        wind_delete(window);
    }
    v_clsvwk(vdi_handle);
    appl_exit();
    return 0;
}

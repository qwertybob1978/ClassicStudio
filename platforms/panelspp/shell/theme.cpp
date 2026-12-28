#include "shell.hpp"

namespace ppshell {

lv_color_t Theme::ink(int which)
{
    lv_color_t colour;
    colour.full = dwm_theme[which];
    return colour;
}

// Light above and to the left, shadow below and to the right; pressed the other way round. 1-bit displays get a plain
// black outline, which the dithered greys would swallow.
void Theme::on_bevel(lv_event_t *e)
{
    lv_obj_t *obj = lv_event_get_target(e);
    lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
    lv_draw_rect_dsc_t edge;
    lv_area_t a, side;
    const bool mono = dwm_video_depth() == 1;
    lv_obj_get_coords(obj, &a);
    const bool pressed = (lv_obj_get_state(obj) & LV_STATE_PRESSED) != 0;
    lv_draw_rect_dsc_init(&edge);
    edge.bg_color = mono ? lv_color_black() : ink(pressed ? DWM_C_SHADOW : DWM_C_LIGHT);
    side = a; side.y2 = a.y1; lv_draw_rect(ctx, &edge, &side);
    side = a; side.x2 = a.x1; lv_draw_rect(ctx, &edge, &side);
    edge.bg_color = mono ? lv_color_black() : ink(pressed ? DWM_C_LIGHT : DWM_C_SHADOW);
    side = a; side.y1 = a.y2; lv_draw_rect(ctx, &edge, &side);
    side = a; side.x1 = a.x2; lv_draw_rect(ctx, &edge, &side);
}

void Theme::bevel(lv_obj_t *obj) { lv_obj_add_event_cb(obj, on_bevel, LV_EVENT_DRAW_POST, 0); }

lv_obj_t *Theme::box(lv_obj_t *parent, int x, int y, int w, int h, lv_style_t *style)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_add_style(obj, style, 0);
    lv_obj_set_pos(obj, static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y));
    lv_obj_set_size(obj, static_cast<lv_coord_t>(w), static_cast<lv_coord_t>(h));
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

lv_obj_t *Theme::text(lv_obj_t *parent, int x, int y, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_pos(label, static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y));
    return label;
}

lv_obj_t *Theme::button(lv_obj_t *parent, int x, int y, int w, int h, const char *text, lv_event_cb_t cb, void *data)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_remove_style_all(button);
    lv_obj_add_style(button, &box_style, 0);
    lv_obj_add_style(button, &inverse_style, LV_STATE_PRESSED);
    lv_obj_set_pos(button, static_cast<lv_coord_t>(x), static_cast<lv_coord_t>(y));
    lv_obj_set_size(button, static_cast<lv_coord_t>(w), static_cast<lv_coord_t>(h));
    lv_obj_t *label = lv_label_create(button);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(label, text);
    const unsigned wide = strlen(text) * 8;
    lv_obj_set_width(label, static_cast<lv_coord_t>(wide < static_cast<unsigned>(w) - 2 ? wide : w - 2));
    lv_obj_center(label);
    if (cb != 0) lv_obj_add_event_cb(button, cb, LV_EVENT_CLICKED, data);
    bevel(button);
    return button;
}

void Theme::fill(lv_style_t &style, int back, int text)
{
    lv_style_set_bg_opa(&style, LV_OPA_COVER);
    lv_style_set_bg_color(&style, ink(back));
    lv_style_set_text_color(&style, ink(text));
    lv_style_set_border_width(&style, 0);
    lv_style_set_pad_all(&style, 0);
}

void Theme::init()
{
    lv_style_init(&box_style);
    lv_style_init(&frame_style);
    lv_style_init(&plain_style);
    lv_style_init(&bar_style);
    lv_style_init(&title_style);
    lv_style_init(&title_off_style);
    lv_style_init(&inverse_style);
}

void Theme::apply()
{
    dwm_theme_set(dwm_settings.scheme, dwm_video_depth());
    for (int i = 0; i < DWM_COLOURS; ++i)
        if (dwm_settings.colour[i] >= 0) dwm_theme[i] = static_cast<unsigned char>(dwm_settings.colour[i]);
    fill(box_style, DWM_C_FACE, DWM_C_TEXT);
    fill(frame_style, DWM_C_FACE, DWM_C_TEXT);
    fill(plain_style, DWM_C_FACE, DWM_C_TEXT);
    fill(bar_style, DWM_C_FACE, DWM_C_TEXT);
    fill(title_style, DWM_C_TITLE, DWM_C_TITLETEXT);
    fill(title_off_style, DWM_C_TITLEOFF, DWM_C_TITLEOFFTEXT);
    fill(inverse_style, DWM_C_SELECT, DWM_C_SELECTTEXT);
    lv_obj_set_style_bg_color(lv_scr_act(), ink(DWM_C_DESKTOP), 0);
    lv_obj_report_style_change(0);
}

} // namespace ppshell

#include "ui.h"
#include "ui_theme.h"
#include "ui_widgets.h"

static lv_obj_t *control_key(lv_obj_t *panel, int x, const char *symbol, const char *name)
{
    lv_obj_t *key = lv_button_create(panel);
    lv_obj_remove_style_all(key);
    lv_obj_set_pos(key, x, 28);
    lv_obj_set_size(key, 76, 72);
    lv_obj_set_style_radius(key, 17, 0);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(key, UI_TRACK, 0);
    lv_obj_set_style_bg_color(key, UI_CARD, LV_STATE_PRESSED);
    lv_obj_t *icon = UI_Label(key, LV_FONT_DEFAULT, symbol);
    lv_obj_align(icon, LV_ALIGN_CENTER, 0, -12);
    lv_obj_t *text = UI_Label(key, LV_FONT_DEFAULT, name);
    lv_obj_set_style_text_letter_space(text, -1, 0);
    lv_obj_align(text, LV_ALIGN_CENTER, 0, 14);
    return key;
}

void UI_ControlCreate(gg_main_t *home)
{
    /* 透明的下半页接收下拉手势，收起时不遮住时间。 */
    lv_obj_t *view = lv_tileview_create(home->screen);
    home->tileview_1 = view;
    lv_obj_set_size(view, 240, 180);
    lv_obj_set_scrollbar_mode(view, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_opa(view, LV_OPA_TRANSP, 0);
    lv_obj_t *panel = lv_tileview_add_tile(view, 0, 0, LV_DIR_VER);
    home->tileview_1_xia = home->tileview_1_xiala = panel;
    home->tileview_1_zhu = lv_tileview_add_tile(view, 0, 1, LV_DIR_VER);
    lv_obj_set_style_bg_color(panel, UI_CARD, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(panel, 18, 0);

    /* 仍交给 gg_event_init_main 绑定蓝牙双控和单击关机。 */
    lv_obj_t *bt = control_key(panel, 10, LV_SYMBOL_BLUETOOTH, "Bluetooth");
    home->xiala_button_1_copy = bt;
    lv_obj_add_flag(bt, LV_OBJ_FLAG_CHECKABLE);
    lv_obj_set_style_text_color(bt, UI_WHITE, 0);
    lv_obj_set_style_bg_color(bt, UI_MINT, LV_STATE_CHECKED);
    lv_obj_set_style_text_color(bt, UI_BLACK, LV_STATE_CHECKED);
    home->xiala_Close = control_key(panel, 93, LV_SYMBOL_POWER, "Power");
    lv_obj_set_style_text_color(home->xiala_Close, UI_CORAL, 0);

    /* 下拉菜单第 1 至 3 个预留键，后续替换图标和 NULL 回调即可。 */
    UI_Shortcut(panel, 10, 108, 49, LV_SYMBOL_PLUS, NULL);
    UI_Shortcut(panel, 65, 108, 49, LV_SYMBOL_PLUS, NULL);
    UI_Shortcut(panel, 120, 108, 49, LV_SYMBOL_PLUS, NULL);

    lv_obj_t *slider = lv_slider_create(panel);
    home->xiala_slider_1 = slider;
    lv_obj_remove_style_all(slider);
    lv_obj_set_size(slider, 48, 124);
    lv_obj_set_pos(slider, 180, 28);
    lv_slider_set_orientation(slider, LV_SLIDER_ORIENTATION_VERTICAL);
    lv_slider_set_range(slider, 5, 100);
    lv_slider_set_value(slider, 50, LV_ANIM_OFF);
    /* 指示条圆角要与底槽一致，否则高亮度时 LVGL 会分配整条 ARGB 遮罩。 */
    lv_obj_set_style_radius(slider, 12, 0);
    lv_obj_set_style_bg_color(slider, UI_TRACK, 0);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(slider, 12, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, UI_MINT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_t *eye = UI_Label(slider, LV_FONT_DEFAULT, LV_SYMBOL_EYE_OPEN);
    lv_obj_set_style_text_color(eye, UI_WHITE, 0);
    lv_obj_set_style_bg_color(eye, UI_CARD, 0);
    lv_obj_set_style_bg_opa(eye, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(eye, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_all(eye, 4, 0);
    lv_obj_align(eye, LV_ALIGN_BOTTOM_MID, 0, -6);

    lv_obj_t *handle = UI_Card(panel, 99, 164, 42, 4);
    lv_obj_set_style_bg_color(handle, UI_MUTED, 0);
    lv_obj_update_layout(view);
    lv_tileview_set_tile(view, home->tileview_1_zhu, LV_ANIM_OFF);
}

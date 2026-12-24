#include "ui_timer.h"
#include "ui_theme.h"
#include "assets/fonts/gg_font.h"
#include "assets/icons/ui_icons.h"
#include "watch_widgets.h"

lv_obj_t *UI_StopwatchCreate(lv_obj_t *screen, lv_obj_t **value, lv_event_cb_t toggle,
                             lv_event_cb_t end, lv_event_cb_t back)
{
    lv_obj_t *card = UI_Card(screen, 10, 66, 220, 86);
    *value = UI_Label(card, &lv_font_montserratMedium_22, "00:00.000");
    lv_obj_set_style_text_color(*value, UI_MINT, 0);
    lv_obj_align(*value, LV_ALIGN_CENTER, 0, -10);
    lv_obj_t *units = UI_Label(card, LV_FONT_DEFAULT, "MIN   SEC   MS");
    lv_obj_set_style_text_color(units, UI_MUTED, 0);
    lv_obj_align(units, LV_ALIGN_CENTER, 0, 18);
    lv_obj_t *start = UI_Button(screen, "Start", 106, toggle, NULL, true);
    lv_obj_set_pos(start, 10, 167);
    lv_obj_set_pos(UI_Button(screen, "End", 106, end, NULL, false), 124, 167);
    lv_obj_set_pos(UI_Button(screen, "Back", 220, back, NULL, false), 10, 222);
    return start;
}

static lv_obj_t *duration(lv_obj_t *panel, int offset, const char *unit, unsigned value)
{
    lv_obj_t *caption = UI_Label(panel, &lv_font_montserratMedium_16, unit);
    lv_obj_align(caption, LV_ALIGN_TOP_MID, offset, 0);
    lv_obj_t *roller = Watch_Roller(panel, 59, value);
    lv_obj_set_width(roller, 88);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(roller, 0, 0);
    lv_obj_set_style_text_font(roller, &lv_font_montserratMedium_18, 0);
    lv_obj_set_style_text_line_space(roller, 18, 0);
    lv_obj_set_style_text_color(roller, UI_MUTED, 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, LV_PART_SELECTED);
    lv_obj_set_style_text_font(roller, &lv_font_Alatsi_48, LV_PART_SELECTED);
    lv_obj_set_style_text_color(roller, UI_MINT, LV_PART_SELECTED);
    lv_roller_set_visible_row_count(roller, 3);
    lv_obj_align(roller, LV_ALIGN_CENTER, offset, 13);
    return roller;
}

lv_obj_t *UI_DurationPicker(lv_obj_t *screen, unsigned total, lv_obj_t **minutes, lv_obj_t **seconds)
{
    lv_obj_t *panel = lv_obj_create(screen);
    lv_obj_remove_style_all(panel);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(panel, 220, 150);
    lv_obj_set_pos(panel, 10, 59);
    lv_obj_t *band = UI_Card(panel, 0, 59, 220, 58);
    lv_obj_center(UI_Label(band, &lv_font_Alatsi_48, ":"));
    *minutes = duration(panel, -56, "Min", total / 60);
    *seconds = duration(panel, 56, "Sec", total % 60);
    return panel;
}

lv_obj_t *UI_CountdownCreate(lv_obj_t *screen, lv_obj_t **value, lv_event_cb_t toggle, lv_event_cb_t back)
{
    *value = UI_Label(screen, &lv_font_Alatsi_48, "00:00");
    lv_obj_set_style_text_color(*value, UI_MINT, 0);
    lv_obj_center(*value);
    UI_EditorAction(screen, "Back", false, back, NULL);
    return UI_EditorAction(screen, "Start", true, toggle, NULL);
}

static void draw_alarm(lv_event_t *e)
{
    lv_area_t pos;
    lv_obj_get_coords(lv_event_get_target_obj(e), &pos);
    UI_DrawIcon(lv_event_get_layer(e), pos.x1 + 120, pos.y1 + 104, 9);
}

void UI_TimerAlert(lv_obj_t *screen, lv_event_cb_t back, lv_obj_t *target)
{
    lv_obj_add_event_cb(screen, draw_alarm, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_t *message = UI_Label(screen, &lv_font_montserratMedium_22, "Time's up!");
    lv_obj_align(message, LV_ALIGN_CENTER, 0, 20);
    lv_obj_set_pos(UI_Button(screen, "OK", 220, back, target, true), 10, 222);
}

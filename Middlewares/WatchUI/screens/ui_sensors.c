#include "ui.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "assets/icons/ui_icons.h"
#include "events/gg_event.h"

static lv_obj_t *detail_page(gg_ui_t *ui, lv_obj_t **slot, const char *title)
{
    lv_obj_t *screen = *slot = lv_obj_create(NULL);
    lv_obj_set_user_data(screen, slot);
    UI_EditorTitle(screen, title);
    lv_obj_set_pos(UI_Button(screen, "Back", 220, UI_BackToMenu, ui, false), 10, 222);
    return screen;
}

static void icon(lv_event_t *event)
{
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    UI_DrawIcon(lv_event_get_layer(event), area.x1 + 110, area.y1 + 33,
                (uintptr_t)lv_event_get_user_data(event));
}

static lv_obj_t *reading(lv_obj_t *screen, int y, const char *name, lv_color_t color)
{
    lv_obj_t *card = UI_Card(screen, 10, y, 220, 68);
    lv_obj_t *caption = UI_Label(card, LV_FONT_DEFAULT, name);
    lv_obj_set_style_text_color(caption, color, 0);
    lv_obj_align(caption, LV_ALIGN_LEFT_MID, 12, 0);
    lv_obj_t *value = UI_Label(card, &lv_font_montserratMedium_22, "--");
    lv_obj_align(value, LV_ALIGN_RIGHT_MID, -12, 0);
    return value;
}

void setup_Temp_Humidity(gg_ui_t *ui)
{
    gg_Temp_Humidity_t *p = &ui->Temp_Humidity;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Climate");
    p->label_1 = reading(screen, 61, "Temp", UI_CORAL);
    p->label_2 = reading(screen, 139, "Humidity", UI_BLUE);
    gg_event_init_Temp_Humidity(ui);
}

/* 每列只刷新一个三行数值标签，轴名和传感器名保持静态。 */
static lv_obj_t *axes(lv_obj_t *screen, int x, const char *name, lv_color_t color)
{
    lv_obj_t *card = UI_Card(screen, x, 61, 106, 146);
    lv_obj_t *title = UI_Label(card, &lv_font_montserratMedium_16, name);
    lv_obj_set_style_text_color(title, color, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 12);
    lv_obj_t *xyz = UI_Label(card, &lv_font_montserratMedium_16, "X\nY\nZ");
    lv_obj_set_style_text_color(xyz, UI_MUTED, 0);
    lv_obj_set_style_text_line_space(xyz, 11, 0);
    lv_obj_set_pos(xyz, 12, 46);
    lv_obj_t *value = UI_Label(card, &lv_font_montserratMedium_16, "--\n--\n--");
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_line_space(value, 11, 0);
    lv_obj_align(value, LV_ALIGN_TOP_RIGHT, -10, 46);
    return value;
}

void setup_Attitude_Solving(gg_ui_t *ui)
{
    gg_Attitude_Solving_t *p = &ui->Attitude_Solving;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Motion");
    p->label_1_copy1 = axes(screen, 10, "Accel", UI_BLUE);
    p->label_2_copy = axes(screen, 124, "Gyro", UI_MINT);
    gg_event_init_Attitude_Solving(ui);
}

void setup_Magnetic_Measure(gg_ui_t *ui)
{
    gg_Magnetic_Measure_t *p = &ui->Magnetic_Measure;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Magnetic");
    p->label_1_copy1 = axes(screen, 10, "Mag raw", UI_BLUE);
    p->label_2_copy = axes(screen, 124, "Accel mg", UI_CORAL);
    gg_event_init_Magnetic_Measure(ui);
}

static lv_obj_t *measurement(lv_obj_t *screen, unsigned id, const char *unit)
{
    lv_obj_t *card = UI_Card(screen, 10, 61, 220, 146);
    lv_obj_add_event_cb(card, icon, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)id);
    lv_obj_t *value = UI_Label(card, &lv_font_montserratMedium_22, "--");
    lv_obj_align(value, LV_ALIGN_TOP_MID, 0, 65);
    lv_obj_t *caption = UI_Label(card, &lv_font_montserratMedium_16, unit);
    lv_obj_set_style_text_color(caption, UI_MUTED, 0);
    lv_obj_align(caption, LV_ALIGN_TOP_MID, 0, 104);
    return value;
}

void setup_Barometer_Measure(gg_ui_t *ui)
{
    gg_Barometer_Measure_t *p = &ui->Barometer_Measure;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Pressure");
    p->label_2_copy = measurement(screen, 4, "hPa");
    gg_event_init_Barometer_Measure(ui);
}

void setup_Heart_Rate_Measure(gg_ui_t *ui)
{
    gg_Heart_Rate_Measure_t *p = &ui->Heart_Rate_Measure;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Optical");
    p->label_2_copy = measurement(screen, 5, "EM7028 raw");
    gg_event_init_Heart_Rate_Measure(ui);
}

void setup_BuleTooth(gg_ui_t *ui)
{
    gg_BuleTooth_t *p = &ui->BuleTooth;
    lv_obj_t *screen = detail_page(ui, &p->screen, "Bluetooth");
    p->container_1 = UI_Card(screen, 10, 61, 220, 146);
    lv_obj_add_event_cb(p->container_1, icon, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)6);
    p->label_2 = UI_Label(p->container_1, &lv_font_montserratMedium_18, "");
    lv_obj_align(p->label_2, LV_ALIGN_TOP_MID, 0, 60);
    lv_obj_t *sw = p->container_1_switch_1 = lv_switch_create(p->container_1);
    lv_obj_set_size(sw, 80, 38);
    lv_obj_align(sw, LV_ALIGN_BOTTOM_MID, 0, -13);
    lv_obj_set_style_bg_color(sw, UI_TRACK, 0);
    lv_obj_set_style_bg_color(sw, UI_MINT, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(sw, UI_BLACK, LV_PART_KNOB | LV_STATE_CHECKED);
    gg_event_init_BuleTooth(ui);
}

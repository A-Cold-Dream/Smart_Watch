#include "ui_settings.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "watch_widgets.h"
#include "events/gg_event.h"

lv_obj_t *UI_EditorTitle(lv_obj_t *screen, const char *text)
{
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, UI_BLACK, 0);
    lv_obj_set_style_text_color(screen, UI_WHITE, 0);
    lv_obj_t *title = UI_Label(screen, &lv_font_montserratMedium_22, text);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);
    return title;
}

lv_obj_t *UI_EditorAction(lv_obj_t *screen, const char *text, bool primary,
                          lv_event_cb_t clicked, void *data)
{
    lv_obj_t *key = UI_Button(screen, text, 106, clicked, data, primary);
    lv_obj_set_pos(key, primary ? 124 : 10, 222);
    return key;
}

/* 在卡片上直接绘制时钟和日历，两个入口无需额外图标字体。 */
static void draw_icon(lv_event_t *event)
{
    gg_Setting_t *page = lv_event_get_user_data(event);
    lv_obj_t *key = lv_event_get_target_obj(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(key, &area);
    int x = area.x1 + 16, y = area.y1 + 18;
    lv_color_t bg = lv_obj_get_style_bg_color(key, 0);
    if (key == page->container_1_copy_button_1) {
        UI_Fill(layer, x, y, 30, 30, 15, UI_MINT);
        UI_Fill(layer, x + 3, y + 3, 24, 24, 12, bg);
        UI_Fill(layer, x + 14, y + 6, 3, 11, 1, UI_MINT);
        UI_Fill(layer, x + 14, y + 14, 9, 3, 1, UI_MINT);
    } else {
        UI_Fill(layer, x, y + 3, 30, 26, 5, UI_BLUE);
        UI_Fill(layer, x + 3, y + 11, 24, 15, 2, bg);
        UI_Fill(layer, x + 6, y, 4, 6, 2, UI_BLUE);
        UI_Fill(layer, x + 20, y, 4, 6, 2, UI_BLUE);
        UI_Fill(layer, x + 7, y + 15, 7, 7, 2, UI_BLUE);
    }
}

static lv_obj_t *entry(gg_Setting_t *page, int y, const char *text, lv_obj_t **label)
{
    lv_obj_t *key = UI_Card(page->screen, 10, y, 220, 66);
    lv_obj_add_flag(key, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(key, UI_TRACK, LV_STATE_PRESSED);
    lv_obj_add_event_cb(key, draw_icon, LV_EVENT_DRAW_MAIN, page);
    *label = UI_Label(key, &lv_font_montserratMedium_18, text);
    lv_obj_align(*label, LV_ALIGN_LEFT_MID, 62, 0);
    lv_obj_t *arrow = UI_Label(key, LV_FONT_DEFAULT, LV_SYMBOL_RIGHT);
    lv_obj_set_style_text_color(arrow, UI_MUTED, 0);
    lv_obj_align(arrow, LV_ALIGN_RIGHT_MID, -16, 0);
    return key;
}

void setup_Setting(gg_ui_t *ui)
{
    gg_Setting_t *page = &ui->Setting;
    page->screen = lv_obj_create(NULL);
    lv_obj_set_user_data(page->screen, &page->screen);
    page->label_1_copy = UI_EditorTitle(page->screen, "Settings");
    page->container_1_copy_button_1 = entry(page, 68, "TimeSet", &page->button_1_label_2_copy);
    page->container_1_copy_button_1_copy = entry(page, 146, "DateSet", &page->button_1_copy_label_2_copy_copy);
    page->label_2_copy = UI_Label(page->screen, &lv_font_montserratMedium_14, "Swipe to return");
    lv_obj_set_style_text_color(page->label_2_copy, UI_MUTED, 0);
    lv_obj_align(page->label_2_copy, LV_ALIGN_TOP_MID, 0, 237);
    gg_event_init_Setting(ui);
}

/* 日期页给年份留一行，两页使用同一列宽和行选中样式。 */
static void style_picker(lv_obj_t *roller, int offset, bool date)
{
    lv_obj_set_width(roller, 68);
    lv_obj_set_style_border_width(roller, 0, 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_font(roller, &lv_font_montserratMedium_18, 0);
    lv_obj_set_style_text_line_space(roller, date ? 5 : 14, 0);
    lv_obj_set_style_text_color(roller, UI_MUTED, 0);
    lv_obj_set_style_bg_color(roller, UI_CARD, LV_PART_SELECTED);
    lv_obj_set_style_radius(roller, 10, LV_PART_SELECTED);
    lv_obj_set_style_text_font(roller, &lv_font_montserratMedium_22, LV_PART_SELECTED);
    lv_obj_set_style_text_color(roller, UI_MINT, LV_PART_SELECTED);
    lv_roller_set_visible_row_count(roller, 3);
    lv_obj_align(roller, LV_ALIGN_TOP_MID, offset, date ? 77 : 88);
}

lv_obj_t *UI_TimePicker(lv_obj_t *screen, const char *unit, int offset,
                        unsigned maximum, unsigned current)
{
    lv_obj_t *caption = UI_Label(screen, &lv_font_montserratMedium_16, unit);
    lv_obj_align(caption, LV_ALIGN_TOP_MID, offset, 61);
    lv_obj_t *roller = Watch_Roller(screen, maximum, current);
    style_picker(roller, offset, false);
    return roller;
}

static lv_obj_t *date_picker(lv_obj_t *screen, int offset, const char *caption,
                              const char *options, lv_obj_t **label)
{
    *label = UI_Label(screen, &lv_font_montserratMedium_14, caption);
    lv_obj_align(*label, LV_ALIGN_TOP_MID, offset, 55);
    lv_obj_t *roller = lv_roller_create(screen);
    lv_roller_set_options(roller, options, LV_ROLLER_MODE_NORMAL);
    style_picker(roller, offset, true);
    return roller;
}

void setup_SetData(gg_ui_t *ui)
{
    gg_SetData_t *page = &ui->SetData;
    page->screen = lv_obj_create(NULL);
    lv_obj_set_user_data(page->screen, &page->screen);
    page->Top = UI_EditorTitle(page->screen, "Set Date");
    page->Mon = date_picker(page->screen, -76, "Month",
                            "Jan\nFeb\nMar\nApr\nMay\nJun\nJul\nAug\nSep\nOct\nNov\nDec", &page->label_Mon_text);
    /* 实际天数由 SetDate_Bind 在载入画面、年份或月份变化时更新。 */
    page->day = date_picker(page->screen, 0, "Day", "1", &page->label_Day_text);
    page->week = date_picker(page->screen, 76, "Week", "Mon\nTue\nWed\nThu\nFri\nSat\nSun", &page->label_Week_text);

    page->Minus = page->Minus_Minus_label = UI_Button(page->screen, "-", 68, NULL, NULL, false);
    page->Plus = page->Plus_Plus_label = UI_Button(page->screen, "+", 68, NULL, NULL, false);
    lv_obj_set_pos(page->Minus, 10, 167);
    lv_obj_set_pos(page->Plus, 162, 167);
    page->year = UI_Label(page->screen, &lv_font_montserratMedium_22, "----");
    lv_obj_align(page->year, LV_ALIGN_TOP_MID, 0, 175);
    page->Back = page->Back_Back_label = UI_EditorAction(page->screen, "Back", false, NULL, NULL);
    page->Save = page->Save_Save_label = UI_EditorAction(page->screen, "Save", true, NULL, NULL);
    gg_event_init_SetData(ui);
}

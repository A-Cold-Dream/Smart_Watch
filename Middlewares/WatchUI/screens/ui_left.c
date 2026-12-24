#include "ui.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "events/gg_event.h"

static lv_obj_t *info(lv_obj_t *parent, int y, const char *text, lv_color_t color)
{
    lv_obj_t *label = UI_Label(parent, LV_FONT_DEFAULT, text);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}

void setup_left(gg_ui_t *ui)
{
    gg_left_t *page = &ui->left;
    page->screen = lv_obj_create(NULL);
    lv_obj_set_user_data(page->screen, &page->screen);
    page->label_1 = UI_EditorTitle(page->screen, "Device");

    lv_obj_t *card = UI_Card(page->screen, 10, 58, 220, 58);
    page->label_2 = UI_Label(card, &lv_font_montserratMedium_18, "STM32F411CEU6");
    lv_obj_align(page->label_2, LV_ALIGN_TOP_MID, 0, 7);
    page->label_2_copy = info(card, 33, "LVGL 9.4.0    FreeRTOS", UI_MINT);

    /* 左页预留三个独立入口。把对应的 NULL 换成点击回调即可。 */
    UI_Shortcut(page->screen, 10, 126, 68, LV_SYMBOL_PLUS, NULL);
    UI_Shortcut(page->screen, 86, 126, 68, LV_SYMBOL_PLUS, NULL);
    UI_Shortcut(page->screen, 162, 126, 68, LV_SYMBOL_PLUS, NULL);

    page->label_2_copy1 = info(page->screen, 183,
                              "AHT21   MPU6050   SPL06\nLSM303   EM7028   BLE", UI_WHITE);
    page->label_2_copy2 = info(page->screen, 230,
                              "Hardware  F_C / SUN\nSoftware  SUN", UI_MUTED);
    gg_event_init_left(ui);
}

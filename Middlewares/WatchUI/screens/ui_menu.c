#include "ui.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "events/gg_event.h"
#include "assets/icons/ui_icons.h"
#include "watch_display.h"

static const char *const names[] = {
    "Climate", "Motion", "Magnetic", "Pressure", "Optical",
    "Bluetooth", "Settings", "Stopwatch", "Timer", "Back"
};

/* 图标和应用名共用卡片的绘制事件，十个菜单项无需再常驻二十个子控件。 */
static void draw_app(lv_event_t *event)
{
    unsigned id = (uintptr_t)lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    UI_DrawIcon(layer, area.x1 + 54, area.y1 + 26, id);
    area.y1 += 51;
    if (area.y1 > layer->buf_area.y2) return;
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.text = names[id - 1];
    d.font = &lv_font_montserratMedium_16;
    d.color = UI_WHITE;
    d.align = LV_TEXT_ALIGN_CENTER;
    lv_draw_label(layer, &d, &area);
}

void setup_right(gg_ui_t *ui)
{
    gg_right_t *page = &ui->right;
    lv_obj_t *screen = page->screen = lv_obj_create(NULL);
    lv_obj_set_user_data(screen, &page->screen);
    lv_obj_set_style_bg_color(screen, UI_BLACK, 0);
    lv_obj_set_scroll_dir(screen, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_bottom(screen, 10, 0);
    const uint8_t order[] = {1, 2, 3, 4, 8, 9, 5, 6, 7, 10};
    lv_obj_t **keys[] = {&page->butt1, &page->butt2, &page->butt3, &page->butt4, &page->butt5,
                        &page->butt6, &page->butt7, &page->butt8, &page->butt9, &page->butt10};
    for (unsigned i = 0; i < sizeof(order); ++i) {
        unsigned id = order[i];
        int y = (WATCH_SHOW_FPS ? 24 : 10) + (i / 2) * (WATCH_SHOW_FPS ? 84 : 90);
        lv_obj_t *key = UI_Card(screen, 8 + (i % 2) * 116, y, 108, WATCH_SHOW_FPS ? 77 : 81);
        *keys[id - 1] = key;
        UI_CardEnable(key);
        lv_obj_add_event_cb(key, draw_app, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)id);
    }
#if WATCH_SHOW_FPS
    /* 菜单滚动时保留顶部调试区，挡住划出屏幕的文字和触摸。 */
    lv_obj_t *top = lv_obj_create(screen);
    lv_obj_remove_style_all(top);
    lv_obj_remove_flag(top, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(top, LV_OBJ_FLAG_FLOATING);
    lv_obj_set_size(top, 240, 23);
    lv_obj_set_style_bg_color(top, UI_BLACK, 0);
    lv_obj_set_style_bg_opa(top, LV_OPA_COVER, 0);
#endif
    gg_event_init_right(ui);
}

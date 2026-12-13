#ifndef WATCH_WIDGETS_H
#define WATCH_WIDGETS_H

#include "lvgl.h"

/* 手写页面共用的控件。位置和字体由各页面自己设置。 */
static inline lv_obj_t *Watch_Button(lv_obj_t *screen, const char *text, int width,
                                     lv_event_cb_t clicked, void *data)
{
    lv_obj_t *key = lv_label_create(screen);
    lv_label_set_text_static(key, text);
    lv_obj_add_flag(key, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(key, width, 40);
    lv_obj_set_style_text_align(key, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(key, 10, 0);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(key, lv_color_hex(0x204658), 0);
    lv_obj_set_style_bg_color(key, lv_color_hex(0x397795), LV_STATE_PRESSED);
    lv_obj_add_event_cb(key, clicked, LV_EVENT_CLICKED, data);
    return key;
}

static inline lv_obj_t *Watch_Roller(lv_obj_t *parent, unsigned maximum, unsigned current)
{
    /* 时间设置保留 24 和 60 进位项，倒计时最大为 59。 */
    char options[61 * 3];
    maximum = LV_MIN(maximum, 60U);
    for (unsigned i = 0; i <= maximum; ++i) {
        options[i * 3U] = '0' + i / 10U;
        options[i * 3U + 1U] = '0' + i % 10U;
        options[i * 3U + 2U] = i == maximum ? '\0' : '\n';
    }
    lv_obj_t *roller = lv_roller_create(parent);
    lv_roller_set_options(roller, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_selected(roller, current, LV_ANIM_OFF);
    return roller;
}

#endif

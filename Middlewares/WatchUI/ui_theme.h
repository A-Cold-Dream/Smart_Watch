#ifndef WATCH_UI_THEME_H
#define WATCH_UI_THEME_H

#include "lvgl.h"

/* 共用色板，使用常量，不为每个控件额外分配一份主题。 */
#define UI_BLACK    lv_color_black()
#define UI_WHITE    lv_color_white()
#define UI_MINT     lv_color_hex(0x42F5B0)
#define UI_CORAL    lv_color_hex(0xFF8465)
#define UI_BLUE     lv_color_hex(0x7AD8FF)
#define UI_CARD_RGB  LV_COLOR_MAKE(0x1D, 0x20, 0x26)
#define UI_TRACK_RGB LV_COLOR_MAKE(0x34, 0x38, 0x3F)
#define UI_CARD     ((lv_color_t)UI_CARD_RGB)
#define UI_TRACK    ((lv_color_t)UI_TRACK_RGB)
#define UI_MUTED    lv_color_hex(0xA3AAB5)

#endif

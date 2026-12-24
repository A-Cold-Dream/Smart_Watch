#ifndef WATCH_UI_THEME_H
#define WATCH_UI_THEME_H

#include "lvgl.h"

/* 共用色板，使用常量，不为每个控件额外分配一份主题。 */
#define UI_BLACK    lv_color_black()
#define UI_WHITE    lv_color_white()
#define UI_MINT     lv_color_hex(0x42F5B0)
#define UI_CORAL    lv_color_hex(0xFF8465)
#define UI_BLUE     lv_color_hex(0x7AD8FF)
#define UI_CARD     lv_color_hex(0x1D2026)
#define UI_TRACK    lv_color_hex(0x34383F)
#define UI_MUTED    lv_color_hex(0xA3AAB5)

#endif

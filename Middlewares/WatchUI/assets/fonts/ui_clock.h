#ifndef UI_CLOCK_H
#define UI_CLOCK_H

#include "lvgl.h"

/* 224 × 76 的 24 小时时钟。控件自身的 user_data 保存当前时间。 */
lv_obj_t *UI_ClockCreate(lv_obj_t *parent);
void UI_ClockSet(lv_obj_t *clock, unsigned hours, unsigned minutes);

#endif

#ifndef WATCH_UI_TIMER_H
#define WATCH_UI_TIMER_H

#include "ui_widgets.h"

lv_obj_t *UI_StopwatchCreate(lv_obj_t *screen, lv_obj_t **value, lv_event_cb_t toggle,
                             lv_event_cb_t end, lv_event_cb_t back);
lv_obj_t *UI_DurationPicker(lv_obj_t *screen, unsigned duration, lv_obj_t **minutes, lv_obj_t **seconds);
lv_obj_t *UI_CountdownCreate(lv_obj_t *screen, lv_obj_t **value, lv_event_cb_t toggle, lv_event_cb_t back);
void UI_TimerAlert(lv_obj_t *screen, lv_event_cb_t back, lv_obj_t *target);

#endif

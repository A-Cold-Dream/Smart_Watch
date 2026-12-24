#ifndef WATCH_UI_SETTINGS_H
#define WATCH_UI_SETTINGS_H

#include "lvgl.h"

lv_obj_t *UI_EditorTitle(lv_obj_t *screen, const char *text);
lv_obj_t *UI_EditorAction(lv_obj_t *screen, const char *text, bool primary,
                          lv_event_cb_t clicked, void *data);
lv_obj_t *UI_TimePicker(lv_obj_t *screen, const char *unit, int offset,
                        unsigned maximum, unsigned current);

#endif

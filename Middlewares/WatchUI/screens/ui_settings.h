#ifndef WATCH_UI_SETTINGS_H
#define WATCH_UI_SETTINGS_H

#include "ui_widgets.h"

lv_obj_t *UI_TimePicker(lv_obj_t *screen, const char *unit, int offset,
                        unsigned maximum, unsigned current);

#endif

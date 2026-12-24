#ifndef WATCH_UI_H
#define WATCH_UI_H

#include "gui_guider.h"

/* 沿用现有控件句柄，传感器刷新和手势回调不用再保存一套指针。 */
void UI_HomeCreate(gg_main_t *home);
void UI_ControlCreate(gg_main_t *home);
void UI_BackToMenu(lv_event_t *event);

#endif

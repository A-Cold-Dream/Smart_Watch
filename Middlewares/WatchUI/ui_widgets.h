#ifndef WATCH_UI_WIDGETS_H
#define WATCH_UI_WIDGETS_H

#include "lvgl.h"

lv_obj_t *UI_Card(lv_obj_t *parent, int x, int y, int width, int height);
lv_obj_t *UI_Label(lv_obj_t *parent, const lv_font_t *font, const char *text);
void UI_Fill(lv_layer_t *layer, int x, int y, int w, int h, int radius, lv_color_t color);

#endif

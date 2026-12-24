#ifndef WATCH_UI_WIDGETS_H
#define WATCH_UI_WIDGETS_H

#include "lvgl.h"

lv_obj_t *UI_EditorTitle(lv_obj_t *screen, const char *text);
lv_obj_t *UI_EditorAction(lv_obj_t *screen, const char *text, bool primary,
                          lv_event_cb_t clicked, void *data);
lv_obj_t *UI_Card(lv_obj_t *parent, int x, int y, int width, int height);
void UI_CardEnable(lv_obj_t *card);
lv_obj_t *UI_Label(lv_obj_t *parent, const lv_font_t *font, const char *text);
lv_obj_t *UI_Button(lv_obj_t *parent, const char *text, int width,
                    lv_event_cb_t clicked, void *data, bool primary);
void UI_Shortcut(lv_obj_t *parent, int x, int y, int width, const char *icon, lv_event_cb_t action);
void UI_Fill(lv_layer_t *layer, int x, int y, int w, int h, int radius, lv_color_t color);

#endif

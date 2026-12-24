#include "ui_widgets.h"
#include "ui_theme.h"

/* 只为与当前分块相交的图形创建绘制任务。 */
void UI_Fill(lv_layer_t *layer, int x, int y, int w, int h, int radius, lv_color_t color)
{
    lv_area_t box = {x, y, x + w - 1, y + h - 1};
    const lv_area_t *clip = &layer->buf_area;
    if (box.y1 > clip->y2 || box.y2 < clip->y1 || box.x1 > clip->x2 || box.x2 < clip->x1) return;

    lv_draw_fill_dsc_t fill;
    lv_draw_fill_dsc_init(&fill);
    fill.radius = radius;
    fill.color = color;
    lv_draw_fill(layer, &fill, &box);
}

lv_obj_t *UI_Card(lv_obj_t *parent, int x, int y, int width, int height)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(card, x, y);
    lv_obj_set_size(card, width, height);
    lv_obj_set_style_radius(card, 15, 0);
    lv_obj_set_style_bg_color(card, UI_CARD, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    return card;
}

/* 初始文字使用常量，后续动态数据仍可通过 lv_label_set_text 更新。 */
lv_obj_t *UI_Label(lv_obj_t *parent, const lv_font_t *font, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_label_set_text_static(label, text);
    return label;
}

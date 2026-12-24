#include "ui_widgets.h"
#include "ui_theme.h"
#include "assets/fonts/gg_font.h"

/* 重复出现的样式保存在 Flash，卡片和预留按键共享属性表。 */
static const lv_style_const_prop_t card_props[] = {
    LV_STYLE_CONST_BG_OPA(LV_OPA_COVER), LV_STYLE_CONST_BG_COLOR(UI_CARD_RGB),
    LV_STYLE_CONST_RADIUS(15), LV_STYLE_CONST_PROPS_END
};
static LV_STYLE_CONST_INIT(card_style, card_props);

static const lv_style_const_prop_t shortcut_props[] = {
    LV_STYLE_CONST_BG_OPA(LV_OPA_COVER), LV_STYLE_CONST_BG_COLOR(UI_TRACK_RGB),
    LV_STYLE_CONST_RADIUS(14), LV_STYLE_CONST_TEXT_ALIGN(LV_TEXT_ALIGN_CENTER),
    LV_STYLE_CONST_PAD_TOP(14), LV_STYLE_CONST_PROPS_END
};
static LV_STYLE_CONST_INIT(shortcut_style, shortcut_props);

static const lv_style_const_prop_t pressed_props[] = {
    LV_STYLE_CONST_BG_COLOR(UI_TRACK_RGB), LV_STYLE_CONST_PROPS_END
};
static LV_STYLE_CONST_INIT(pressed_style, pressed_props);

lv_obj_t *UI_EditorTitle(lv_obj_t *screen, const char *text)
{
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, UI_BLACK, 0);
    lv_obj_set_style_text_color(screen, UI_WHITE, 0);
    lv_obj_t *title = UI_Label(screen, &lv_font_montserratMedium_22, text);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 24);
    return title;
}

lv_obj_t *UI_EditorAction(lv_obj_t *screen, const char *text, bool primary,
                          lv_event_cb_t clicked, void *data)
{
    lv_obj_t *key = UI_Button(screen, text, 106, clicked, data, primary);
    lv_obj_set_pos(key, primary ? 124 : 10, 222);
    return key;
}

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
    lv_obj_add_style(card, &card_style, 0);
    return card;
}

void UI_CardEnable(lv_obj_t *card)
{
    lv_obj_add_flag(card, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(card, &pressed_style, LV_STATE_PRESSED);
}

/* 初始文字使用常量，后续动态数据仍可通过 lv_label_set_text 更新。 */
lv_obj_t *UI_Label(lv_obj_t *parent, const lv_font_t *font, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_label_set_text_static(label, text);
    return label;
}

/* 一个可点击的标签同时承担按钮和文字，减少控件和样式分配。 */
lv_obj_t *UI_Button(lv_obj_t *parent, const char *text, int width,
                    lv_event_cb_t clicked, void *data, bool primary)
{
    lv_obj_t *key = UI_Label(parent, &lv_font_montserratMedium_18, text);
    lv_obj_add_flag(key, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(key, width, 44);
    lv_obj_set_style_radius(key, 15, 0);
    lv_obj_set_style_text_align(key, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_top(key, 11, 0);
    lv_obj_set_style_bg_opa(key, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(key, primary ? UI_MINT : UI_CARD, 0);
    lv_obj_set_style_bg_color(key, primary ? lv_color_hex(0x30C48C) : UI_TRACK, LV_STATE_PRESSED);
    lv_obj_set_style_text_color(key, primary ? UI_BLACK : UI_WHITE, 0);
    if (clicked) lv_obj_add_event_cb(key, clicked, LV_EVENT_CLICKED, data);
    return key;
}

/* 预留位只显示图标。传入事件函数后才允许点击。 */
void UI_Shortcut(lv_obj_t *parent, int x, int y, int width, const char *icon, lv_event_cb_t action)
{
    lv_obj_t *key = UI_Label(parent, LV_FONT_DEFAULT, icon);
    lv_obj_set_size(key, width, 44);
    lv_obj_set_pos(key, x, y);
    lv_obj_add_style(key, &shortcut_style, 0);
    lv_obj_set_style_text_color(key, action ? UI_MINT : UI_MUTED, 0);
    if (action) {
        lv_obj_add_flag(key, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_style_bg_color(key, UI_BLACK, LV_STATE_PRESSED);
        lv_obj_add_event_cb(key, action, LV_EVENT_CLICKED, NULL);
    }
}

#include "ui_clock.h"
#include "ui_widgets.h"
#include "ui_theme.h"
#include <stdint.h>

/* 每个数字占 45 × 70 像素。白色笔画和黑色留白均由 LVGL 直接绘制。 */
static const uint8_t digit_x[] = {2, 53, 126, 177};

enum { END_GLYPH, INK, HOLE, SLANT };
typedef struct {
    uint8_t kind, x, y, w, h, radius;
} stroke_t;

/* 前两种笔画记录矩形的起点、宽高、圆角。斜线则记录两端坐标和线宽。 */
static const stroke_t digits[10][5] = {
    [0] = {{INK, 0, 0, 45, 70, 17}, {HOLE, 16, 14, 13, 42, 7}},
    [1] = {{INK, 17, 0, 17, 67, 5}, {SLANT, 9, 17, 23, 7, 14}, {INK, 2, 56, 41, 14, 4}},
    [2] = {{INK, 0, 0, 45, 37, 16}, {HOLE, 15, 14, 14, 21, 7}, {HOLE, 0, 23, 28, 15, 0},
           {SLANT, 36, 26, 8, 57, 16}, {INK, 0, 55, 45, 15, 4}},
    [3] = {{INK, 1, 0, 43, 39, 15}, {INK, 0, 30, 45, 40, 15}, {HOLE, 0, 14, 28, 15, 7},
           {HOLE, 0, 41, 29, 15, 7}, {HOLE, 0, 14, 12, 42, 0}},
    [4] = {{SLANT, 7, 46, 28, 7, 14}, {INK, 26, 0, 15, 70, 4}, {INK, 0, 42, 45, 14, 4}},
    [5] = {{INK, 1, 0, 43, 14, 4}, {INK, 1, 0, 15, 38, 4}, {INK, 0, 24, 45, 46, 16},
           {HOLE, 8, 38, 21, 18, 7}, {HOLE, 0, 38, 18, 10, 0}},
    [6] = {{INK, 0, 0, 45, 70, 17}, {HOLE, 16, 13, 29, 14, 7}, {HOLE, 30, 13, 15, 19, 0},
           {INK, 0, 25, 45, 45, 16}, {HOLE, 16, 38, 13, 19, 7}},
    [7] = {{INK, 0, 0, 45, 15, 4}, {SLANT, 36, 10, 13, 61, 17}},
    [8] = {{INK, 1, 0, 43, 40, 16}, {INK, 0, 30, 45, 40, 16}, {HOLE, 16, 12, 13, 17, 7},
           {HOLE, 16, 41, 13, 17, 7}},
    [9] = {{INK, 0, 0, 45, 70, 17}, {HOLE, 0, 43, 29, 14, 7}, {HOLE, 0, 38, 15, 19, 0},
           {INK, 0, 0, 45, 45, 16}, {HOLE, 16, 13, 13, 19, 7}},
};

static void diagonal(lv_layer_t *layer, int x1, int y1, int x2, int y2, int width)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.p1 = (lv_point_precise_t){x1, y1};
    line.p2 = (lv_point_precise_t){x2, y2};
    line.width = width;
    line.color = lv_color_white();
    line.round_start = line.round_end = 1;
    lv_draw_line(layer, &line);
}

static void draw_digit(lv_layer_t *layer, int x, int y, unsigned digit)
{
    for (unsigned i = 0; i < sizeof(digits[digit]) / sizeof(stroke_t); ++i) {
        const stroke_t *pen = &digits[digit][i];
        if (pen->kind == END_GLYPH) break;
        if (pen->kind == SLANT) {
            diagonal(layer, x + pen->x, y + pen->y, x + pen->w, y + pen->h, pen->radius);
        } else {
            lv_color_t color = pen->kind == INK ? lv_color_white() : lv_color_black();
            UI_Fill(layer, x + pen->x, y + pen->y, pen->w, pen->h, pen->radius, color);
        }
    }
}

static void draw_clock(lv_event_t *event)
{
    lv_obj_t *clock = lv_event_get_target_obj(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t pos;
    lv_obj_get_coords(clock, &pos);
    unsigned value = (uintptr_t)lv_obj_get_user_data(clock);
    for (int i = 3; i >= 0; --i) {
        int x = pos.x1 + digit_x[i];
        if (x <= layer->buf_area.x2 && x + 44 >= layer->buf_area.x1)
            draw_digit(layer, x, pos.y1 + 3, value % 10);
        value /= 10;
    }
    UI_Fill(layer, pos.x1 + 104, pos.y1 + 15, 16, 16, 8, UI_MINT);
    UI_Fill(layer, pos.x1 + 104, pos.y1 + 45, 16, 16, 8, UI_MINT);
}

lv_obj_t *UI_ClockCreate(lv_obj_t *parent)
{
    lv_obj_t *clock = lv_obj_create(parent);
    lv_obj_remove_style_all(clock);
    lv_obj_set_size(clock, 224, 76);
    lv_obj_set_style_bg_color(clock, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(clock, LV_OPA_COVER, 0);
    lv_obj_remove_flag(clock, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(clock, draw_clock, LV_EVENT_DRAW_MAIN, NULL);
    return clock;
}

void UI_ClockSet(lv_obj_t *clock, unsigned hours, unsigned minutes)
{
    if (hours > 23 || minutes > 59) return;
    unsigned old = (uintptr_t)lv_obj_get_user_data(clock);
    unsigned value = hours * 100 + minutes;
    if (value == old) return;
    lv_obj_set_user_data(clock, (void *)(uintptr_t)value);

    /* 只刷新有变化的数字，通常每分钟只更新个位。 */
    lv_area_t pos;
    lv_obj_get_coords(clock, &pos);
    for (int i = 3; i >= 0; --i) {
        if (old % 10 != value % 10) {
            int x = pos.x1 + digit_x[i];
            lv_area_t box = {x, pos.y1, x + 44, pos.y2};
            lv_obj_invalidate_area(clock, &box);
        }
        old /= 10;
        value /= 10;
    }
}

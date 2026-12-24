#include "ui.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "assets/fonts/ui_clock.h"
#include "watch_display.h"
#include "src/draw/lv_draw_triangle.h"

/* 沿用旧表盘的演示数据，尚未接入电量和计步采样。 */
#define DEMO_BATTERY    70U
#define DEMO_STEPS      3421U
#define STEP_GOAL       8000U
#define STEP_SEGMENTS   20U

/* 开启调试帧率时给左上角的系统层留出位置。 */
#define HEADER_Y        (WATCH_SHOW_FPS ? 24 : 15)

static void draw_steps(lv_layer_t *layer, int x, int y)
{
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = UI_MINT;
    line.width = 10;
    line.round_start = 1;
    for (int i = 0; i < 2; ++i) {
        int left = x + 9 + 15 * i;
        int top = y + 14 - 9 * i;
        line.p1 = (lv_point_precise_t){left + 3, top};
        line.p2 = (lv_point_precise_t){left, top + 9};
        lv_draw_line(layer, &line);
        UI_Fill(layer, left - 6, top + 11, 9, 7, 3, UI_MINT);
    }

    /* 所有斜段共用绘制描述符，无需为每一格创建控件。 */
    if (y + 44 > layer->buf_area.y2 || y + 55 < layer->buf_area.y1) return;
    unsigned active = (DEMO_STEPS * STEP_SEGMENTS + STEP_GOAL / 2U) / STEP_GOAL;
    line.round_start = 0;
    line.width = 7;
    for (unsigned i = 0; i < STEP_SEGMENTS; ++i) {
        int left = x + 3 + 11 * (int)i;
        line.color = i < active ? UI_MINT : UI_TRACK;
        line.p1 = (lv_point_precise_t){left + 6, y + 42};
        line.p2 = (lv_point_precise_t){left - 1, y + 58};
        lv_draw_line(layer, &line);
    }
    /* 将倾斜笔画的两端裁平，整条进度条高 12 像素。 */
    UI_Fill(layer, x - 4, y + 38, 228, 6, 0, UI_BLACK);
    UI_Fill(layer, x - 4, y + 56, 228, 6, 0, UI_BLACK);
}

static void draw_face(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    int x = area.x1 + 149, y = area.y1 + HEADER_Y + 4;
    UI_Fill(layer, x, y, 29, 15, 4, UI_MINT);
    UI_Fill(layer, x + 2, y + 2, 25, 11, 2, UI_BLACK);
    UI_Fill(layer, x + 4, y + 4, 21 * DEMO_BATTERY / 100, 7, 1, UI_MINT);
    UI_Fill(layer, x + 30, y + 4, 3, 7, 1, UI_MINT);
    if (area.y1 + 144 <= layer->buf_area.y2 && area.y1 + 199 >= layer->buf_area.y1)
        draw_steps(layer, area.x1 + 10, area.y1 + 144);
}

/* 两个小图标直接画在卡片内，省去透明图片和解码缓冲。 */
static void draw_thermometer(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    int x = area.x1 + 22, y = area.y1 + 11;
    UI_Fill(layer, x - 6, y, 12, 26, 6, UI_CORAL);
    UI_Fill(layer, x - 10, y + 15, 20, 20, 10, UI_CORAL);
    UI_Fill(layer, x - 3, y + 3, 6, 23, 3, UI_CARD);
    UI_Fill(layer, x - 7, y + 18, 14, 14, 7, UI_CARD);
    UI_Fill(layer, x - 1, y + 12, 2, 14, 1, UI_CORAL);
    UI_Fill(layer, x - 4, y + 21, 8, 8, 4, UI_CORAL);
}

static void draw_drop(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(lv_event_get_target_obj(event), &area);
    int x = area.x1 + 23, y = area.y1 + 12;
    lv_draw_triangle_dsc_t tip;
    lv_draw_triangle_dsc_init(&tip);
    tip.color = UI_BLUE;
    tip.p[0] = (lv_point_precise_t){x, y};
    tip.p[1] = (lv_point_precise_t){x + 10, y + 16};
    tip.p[2] = (lv_point_precise_t){x - 10, y + 16};
    lv_draw_triangle(layer, &tip);
    UI_Fill(layer, x - 11, y + 10, 23, 23, 12, UI_BLUE);
}

static lv_obj_t *reading(lv_obj_t *screen, int x, lv_event_cb_t icon, const char *unit)
{
    lv_obj_t *card = UI_Card(screen, x, 212, 106, 56);
    lv_obj_add_event_cb(card, icon, LV_EVENT_DRAW_MAIN, NULL);
    lv_obj_t *value = UI_Label(card, &lv_font_montserratMedium_22, unit);
    lv_obj_align(value, LV_ALIGN_CENTER, 17, 0);
    return value;
}

void UI_HomeCreate(gg_main_t *home)
{
    lv_obj_t *screen = home->screen;
    lv_obj_add_event_cb(screen, draw_face, LV_EVENT_DRAW_MAIN, NULL);
    home->riqi = UI_Label(screen, &lv_font_montserratMedium_18, "--- --/--");
    lv_obj_set_pos(home->riqi, 12, HEADER_Y);
    home->battery_label_1 = UI_Label(screen, &lv_font_montserratMedium_18, "");
    lv_label_set_text_fmt(home->battery_label_1, "%u%%", DEMO_BATTERY);
    lv_obj_align(home->battery_label_1, LV_ALIGN_TOP_RIGHT, -10, HEADER_Y);

    home->clock = UI_ClockCreate(screen);
    lv_obj_set_pos(home->clock, 8, 53);
    home->bushu_text = UI_Label(screen, &lv_font_montserratMedium_22, "");
    lv_label_set_text_fmt(home->bushu_text, "%u,%03u", DEMO_STEPS / 1000U, DEMO_STEPS % 1000U);
    lv_obj_set_pos(home->bushu_text, 56, 147);
    lv_obj_t *goal = UI_Label(screen, &lv_font_montserratMedium_14, "");
    lv_label_set_text_fmt(goal, "/ %u,%03u", STEP_GOAL / 1000U, STEP_GOAL % 1000U);
    lv_obj_set_style_text_color(goal, UI_MUTED, 0);
    lv_obj_align(goal, LV_ALIGN_TOP_RIGHT, -12, 154);

    home->wendu_label_4 = reading(screen, 10, draw_thermometer, "--°");
    home->shidu_label_4 = reading(screen, 124, draw_drop, "--%");
}

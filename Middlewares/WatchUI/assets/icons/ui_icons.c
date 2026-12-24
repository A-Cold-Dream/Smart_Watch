#include "ui_icons.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "src/draw/lv_draw_triangle.h"

static void stroke(lv_layer_t *layer, int x1, int y1, int x2, int y2, lv_color_t color)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.p1 = (lv_point_precise_t){x1, y1};
    d.p2 = (lv_point_precise_t){x2, y2};
    d.color = color;
    d.width = 3;
    d.round_start = d.round_end = 1;
    lv_draw_line(layer, &d);
}

static void ring(lv_layer_t *layer, int x, int y, int radius, unsigned end, lv_color_t color)
{
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.center = (lv_point_t){x, y};
    d.start_angle = 180;
    d.end_angle = end;
    d.radius = radius;
    d.width = 4;
    d.color = color;
    d.rounded = true;
    lv_draw_arc(layer, &d);
}

static void needle(lv_layer_t *layer, int x, int y, int dir, lv_color_t color)
{
    lv_draw_triangle_dsc_t t;
    lv_draw_triangle_dsc_init(&t);
    t.color = color;
    t.p[0] = (lv_point_precise_t){x - 6, y - 6};
    t.p[1] = (lv_point_precise_t){x + 6, y + 6};
    t.p[2] = (lv_point_precise_t){x + dir, y - dir};
    lv_draw_triangle(layer, &t);
}

/* 图标与界面一起按 20 行分块绘制，不加载独立图片或额外图标字体。 */
void UI_DrawIcon(lv_layer_t *layer, int x, int y, unsigned id)
{
    const lv_area_t *clip = &layer->buf_area;
    if (x + 22 < clip->x1 || x - 22 > clip->x2 || y + 22 < clip->y1 || y - 22 > clip->y2) return;
    lv_color_t violet = lv_color_hex(0x98A5FF), gold = lv_color_hex(0xFFCD55);
    lv_color_t blue = lv_color_hex(0x48ADFF), red = lv_color_hex(0xFF6184);
    switch (id) {
    case 1: /* 温度计 */
        UI_Fill(layer, x-6, y-18, 13, 27, 7, UI_CORAL);
        UI_Fill(layer, x-10, y-2, 21, 21, 11, UI_CORAL);
        UI_Fill(layer, x-3, y-15, 7, 23, 4, UI_CARD);
        UI_Fill(layer, x-7, y+1, 15, 15, 8, UI_CARD);
        UI_Fill(layer, x-1, y-7, 3, 17, 1, UI_CORAL);
        UI_Fill(layer, x-4, y+5, 9, 9, 5, UI_CORAL);
        break;
    case 2: /* 三轴 */
        ring(layer, x, y, 14, 540, violet);
        stroke(layer, x-19, y, x+19, y, violet);
        stroke(layer, x, y-19, x, y+19, violet);
        UI_Fill(layer, x-5, y-5, 11, 11, 6, violet);
        break;
    case 3:
        needle(layer, x, y, -18, UI_WHITE);
        needle(layer, x, y, 18, blue);
        break;
    case 4:
        ring(layer, x, y+8, 18, 360, gold);
        stroke(layer, x, y+8, x+8, y-1, gold);
        UI_Fill(layer, x-4, y+4, 9, 9, 5, gold);
        break;
    case 5: /* 原始光学波形 */
        stroke(layer, x-19, y, x-10, y, red);
        stroke(layer, x-10, y, x-4, y-13, red);
        stroke(layer, x-4, y-13, x+3, y+13, red);
        stroke(layer, x+3, y+13, x+9, y, red);
        stroke(layer, x+9, y, x+19, y, red);
        break;
    case 6:
        stroke(layer, x-2, y-17, x-2, y+17, blue);
        stroke(layer, x-2, y-17, x+9, y-8, blue);
        stroke(layer, x-2, y+17, x+9, y+8, blue);
        stroke(layer, x-11, y-9, x+9, y+8, blue);
        stroke(layer, x-11, y+9, x+9, y-8, blue);
        break;
    case 7:
        for (int i = -1; i <= 1; ++i) {
            int row = y + i * 12;
            stroke(layer, x-15, row, x+15, row, UI_BLUE);
            UI_Fill(layer, x + (i ? -11 : 2), row-5, 11, 11, 6, UI_BLUE);
        }
        break;
    case 8:
        ring(layer, x, y+3, 16, 540, UI_MINT);
        UI_Fill(layer, x-6, y-19, 12, 4, 2, UI_MINT);
        stroke(layer, x, y-16, x, y-13, UI_MINT);
        stroke(layer, x, y+3, x+6, y-4, UI_MINT);
        break;
    case 9:
        for (int i = -1; i <= 1; i += 2) {
            int edge = y + 16 * i;
            stroke(layer, x-13, edge, x+13, edge, UI_CORAL);
            stroke(layer, x-11, edge, x-9, y+9*i, UI_CORAL);
            stroke(layer, x+11, edge, x+9, y+9*i, UI_CORAL);
            stroke(layer, x-9, y+9*i, x+9, y-9*i, UI_CORAL);
        }
        break;
    case 10:
        stroke(layer, x-16, y, x+15, y, UI_MUTED);
        stroke(layer, x-16, y, x-4, y-12, UI_MUTED);
        stroke(layer, x-16, y, x-4, y+12, UI_MUTED);
        break;
    }
}

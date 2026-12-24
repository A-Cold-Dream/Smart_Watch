#include "watch_display.h"
#include "watch_power.h"
#include "WatchTimer.h"
#include "SetTime.h"
#include "AHT21.h"
#include "CST816.h"
#include "EM7028.h"
#include "LSM303DLHC.h"
#include "MPU6050.h"
#include "SPL06_001.h"
#include "FreeRTOS.h"
#include "task.h"
#include "custom.h"
#include "gg_utils.h"
#if WATCH_USE_NEW_UI
#include "assets/fonts/ui_clock.h"
#endif
#include "lcd.h"
#include "lcd_init.h"
#include "main.h"
#include <stdarg.h>

#define TOUCH_Y_OFFSET_PX     (-15)  /* 负值向上，正值向下 */
#define SCREEN_IDLE_TIMEOUT_MS 15000U
#define DISPLAY_PERIOD_MS      15U
#define TOUCH_PERIOD_MS        10U
#define DRAW_LINES             20U

gg_ui_t guider_ui;
static _Alignas(LV_DRAW_BUF_ALIGN) uint16_t draw_buffer[2][LCD_W * DRAW_LINES];
static uint8_t LCD_Light = 50U;
static lv_indev_t *touch_input;

#if WATCH_SHOW_FPS
static struct {
    lv_obj_t *label;
    lv_area_t area;
    uint32_t start_ms, frames;
    bool has_content;
} fps;

static void init_fps(void)
{
    fps.label = lv_label_create(lv_layer_sys());
    lv_obj_remove_flag(fps.label, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(fps.label, 64, 18);
    lv_obj_align(fps.label, LV_ALIGN_TOP_LEFT, 16, 4);
    lv_obj_set_style_bg_opa(fps.label, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(fps.label, lv_color_black(), 0);
    lv_obj_set_style_text_color(fps.label, lv_color_hex(0x86EB85), 0);
    lv_obj_set_style_text_align(fps.label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_update_layout(fps.label);
    lv_obj_get_coords(fps.label, &fps.area);
    /* LVGL 为字形留出额外绘制范围，排除自刷新时也要算上这圈像素。 */
    int32_t extra = 0;
    lv_obj_send_event(fps.label, LV_EVENT_REFR_EXT_DRAW_SIZE, &extra);
    lv_area_increase(&fps.area, extra, extra);
}
#endif

/* 双缓冲下，LVGL 画好下一块后才等上一块 DMA 完成。 */
static void wait_display(lv_display_t *display)
{
    (void)display;
    LCD_Wait_Pixels();
}

static void flush_display(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    /* SPI1 固定为 8 位，RGB565 按高字节在前发送。 */
    uint32_t count = lv_area_get_size(area);
    bool last = lv_display_flush_is_last(display);
    lv_draw_sw_rgb565_swap(pixels, count);
    LCD_Set_Window(area->x1, area->y1, area->x2, area->y2);
    if (last) {
        /* 整帧传完再计帧，确保熄屏和唤醒命令不会打断最后一块。 */
        LCD_Write_Pixels(pixels, count * sizeof(uint16_t));
        lv_display_flush_ready(display);
    } else {
        LCD_Write_Pixels_Async(pixels, count * sizeof(uint16_t));
    }
#if WATCH_SHOW_FPS
    /* 只有帧率标签重绘时不计数，其他区域与标签一起刷新时仍算一帧。 */
    if (area->x1 < fps.area.x1 || area->y1 < fps.area.y1 ||
        area->x2 > fps.area.x2 || area->y2 > fps.area.y2)
        fps.has_content = true;
    if (last) {
        if (fps.has_content) ++fps.frames;
        fps.has_content = false;
    }
#endif
}

static void read_touch(lv_indev_t *indev, lv_indev_data_t *data)
{
    static lv_point_t last_point;
    CST816_Info touch;
    (void)indev;

    data->state = LV_INDEV_STATE_RELEASED;
    const unsigned raw_y_limit = LCD_H - LV_MIN(TOUCH_Y_OFFSET_PX, 0);
    if (CST816_ReadTouch(&touch) && touch.X_Pos < LCD_W && touch.Y_Pos < raw_y_limit) {
        int32_t y = (int32_t)touch.Y_Pos + TOUCH_Y_OFFSET_PX;
        last_point.x = touch.X_Pos;
        last_point.y = LV_CLAMP(0, y, LCD_H - 1);
        data->state = LV_INDEV_STATE_PRESSED;
    }
    data->point = last_point;
}

static void brightness_changed(lv_event_t *event)
{
    int32_t value = lv_slider_get_value(lv_event_get_current_target_obj(event));
    if (value >= 5 && value <= 100 && value != LCD_Light) {
        LCD_Light = value;
        LCD_Set_Light(LCD_Light);
    }
}

/* 比较控件现有文本，避免无变化时重新分配字符串、布局和刷屏。 */
static void update_label(lv_obj_t *label, const char *format, ...)
{
#if WATCH_USE_NEW_UI
    char text[32]; /* 最长一列是三个带符号的 int16_t。 */
#else
    char text[128];
#endif
    va_list args;
    va_start(args, format);
    lv_vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if (lv_strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

static void refresh_clock(gg_main_t *page)
{
    static const char *const weekdays[] = {"MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN"};
    WatchCalendar_t now;
    if (SetTime_Read(&now) != HAL_OK) return;
#if WATCH_USE_NEW_UI
    UI_ClockSet(page->clock, now.time.Hours, now.time.Minutes);
    if (now.date.WeekDay >= 1U && now.date.WeekDay <= 7U)
        update_label(page->riqi, "%s %02u-%02u", weekdays[now.date.WeekDay - 1U],
                     (unsigned)now.date.Month, (unsigned)now.date.Date);
#else
    update_label(page->clock, "%02u:%02u", (unsigned)now.time.Hours, (unsigned)now.time.Minutes);
    if (now.date.WeekDay >= 1U && now.date.WeekDay <= 7U)
        update_label(page->riqi, "%02u-%02u  %s", (unsigned)now.date.Month, (unsigned)now.date.Date,
                     weekdays[now.date.WeekDay - 1U]);
#endif
}

/* 表盘和温湿度页共用一帧数据。临界区内只复制样本，不调用 LVGL。 */
static void refresh_environment(lv_timer_t *timer)
{
    (void)timer;
    gg_main_t *home = &guider_ui.main;
    gg_Temp_Humidity_t *detail = &guider_ui.Temp_Humidity;
    lv_obj_t *screen = lv_screen_active();
    if (!screen) return;
    const void *page = lv_obj_get_user_data(screen);
    if (page != &home->screen && page != &detail->screen) return;

    taskENTER_CRITICAL();
    AHT21_Sample_t sample = AHT21_Sample;
    taskEXIT_CRITICAL();

    int temp = sample.temperature_x10;
    const char *sign = temp < 0 ? "-" : "";
    int magnitude = temp < 0 ? -temp : temp;
    unsigned humidity = sample.humidity_x10;
    if (page == &home->screen) {
        refresh_clock(home);
        if (!sample.valid) {
#if WATCH_USE_NEW_UI
            update_label(home->wendu_label_4, "--°");
            update_label(home->shidu_label_4, "--%%");
#endif
            return;
        }
        update_label(home->wendu_label_4, "%s%d°", sign, magnitude / 10);
        update_label(home->shidu_label_4, "%u%%", humidity / 10U);
#if !WATCH_USE_NEW_UI
        lv_arc_set_value(home->wendu, magnitude / 10);
        lv_arc_set_value(home->shidu, humidity / 10U);
#endif
    } else if (sample.valid) {
#if WATCH_USE_NEW_UI
        update_label(detail->label_1, "%s%d.%d°C", sign, magnitude / 10, magnitude % 10);
        update_label(detail->label_2, "%u.%u%%", humidity / 10U, humidity % 10U);
    } else {
        update_label(detail->label_1, "--.-°C");
        update_label(detail->label_2, "--.-%%");
#else
        update_label(detail->label_2, "Temp:  %s%d.%d°\n\nHumidity:  %u.%u%%",
                     sign, magnitude / 10, magnitude % 10, humidity / 10U, humidity % 10U);
    } else {
        update_label(detail->label_2, "Temp:  --.-°\n\nHumidity:  --.-%%");
#endif
    }
}

#if WATCH_USE_NEW_UI
static void update_axes(lv_obj_t *label, const int16_t axes[3], bool valid)
{
    if (valid) update_label(label, "%d\n%d\n%d", axes[0], axes[1], axes[2]);
    else update_label(label, "--\n--\n--");
}
#else
static void format_axes(char *text, size_t capacity, const int16_t axes[3], uint8_t valid)
{
    if (valid)
        lv_snprintf(text, capacity, "X: %d\nY: %d\nZ: %d", axes[0], axes[1], axes[2]);
    else
        lv_snprintf(text, capacity, "X: --\nY: --\nZ: --");
}
#endif

static void refresh_active_page(lv_timer_t *timer)
{
    (void)timer;
#if WATCH_SHOW_FPS
    /* 复用 200 ms 页面定时器，按实际经过的毫秒数计算，兼容滴答回绕。 */
    uint32_t now = lv_tick_get();
    uint32_t elapsed = now - fps.start_ms;
    if (elapsed >= 1000U) {
        unsigned rate = (fps.frames * 1000U + elapsed / 2U) / elapsed;
        update_label(fps.label, "FPS %u", rate);
        fps.start_ms = now;
        fps.frames = 0U;
    }
#endif
    gg_ui_t *ui = &guider_ui;
    lv_obj_t *screen = lv_screen_active();
    if (!screen) return;
    /* GUI Guider 把 screen 成员的地址写入 user_data，页面重建后仍能识别。 */
    const void *page = lv_obj_get_user_data(screen);
    if (page == &ui->Attitude_Solving.screen) {
        taskENTER_CRITICAL();
        MPU6050_Sample_t sample = MPU6050_Sample;
        taskEXIT_CRITICAL();
#if WATCH_USE_NEW_UI
        update_axes(ui->Attitude_Solving.label_1_copy1, sample.accel, sample.valid);
        update_axes(ui->Attitude_Solving.label_2_copy, sample.gyro, sample.valid);
#else
        lv_obj_t *label = ui->Attitude_Solving.label_2_copy;
        if (sample.valid)
            update_label(label, "Xacc = %d\nYacc = %d\nZacc = %d\nXgyro = %d\nYgyro = %d\nZgyro = %d",
                         sample.accel[0], sample.accel[1], sample.accel[2],
                         sample.gyro[0], sample.gyro[1], sample.gyro[2]);
        else
            update_label(label, "Xacc = xx\nYacc = xx\nZacc = xx\nXgyro = xx\nYgyro = xx\nZgyro = xx");
#endif
    } else if (page == &ui->Barometer_Measure.screen) {
        taskENTER_CRITICAL();
        SPL06_001_Sample_t sample = SPL06_001_Sample;
        taskEXIT_CRITICAL();
        lv_obj_t *label = ui->Barometer_Measure.label_2_copy;
        int pa = sample.pressure_pa;
#if WATCH_USE_NEW_UI
        if (sample.valid) update_label(label, "%d.%02d", pa / 100, pa % 100);
        else update_label(label, "--");
#else
        if (sample.valid) update_label(label, "Pressure\n%d.%02d hPa", pa / 100, pa % 100);
        else update_label(label, "Pressure\n-- hPa");
#endif
    } else if (page == &ui->Magnetic_Measure.screen) {
        taskENTER_CRITICAL();
        LSM303DLHC_Sample_t sample = LSM303DLHC_Sample;
        taskEXIT_CRITICAL();
#if WATCH_USE_NEW_UI
        update_axes(ui->Magnetic_Measure.label_1_copy1, sample.mag, sample.mag_valid);
        update_axes(ui->Magnetic_Measure.label_2_copy, sample.accel, sample.accel_valid);
#else
        char mag[40], accel[40];
        format_axes(mag, sizeof(mag), sample.mag, sample.mag_valid);
        format_axes(accel, sizeof(accel), sample.accel, sample.accel_valid);
        update_label(ui->Magnetic_Measure.label_2_copy, "Mag raw\n%s\nAccel mg\n%s", mag, accel);
#endif
    } else if (page == &ui->Heart_Rate_Measure.screen) {
        taskENTER_CRITICAL();
        EM7028_Sample_t sample = EM7028_Sample;
        taskEXIT_CRITICAL();
        lv_obj_t *label = ui->Heart_Rate_Measure.label_2_copy;
#if WATCH_USE_NEW_UI
        if (sample.valid) update_label(label, "%u", (unsigned)sample.optical_raw);
        else update_label(label, "--");
#else
        if (sample.valid) update_label(label, "Optical raw\n%u", (unsigned)sample.optical_raw);
        else update_label(label, "Optical raw\n--");
#endif
    } else {
        Countdown_Refresh();
    }
}

/* 开机和唤醒时先画完首帧，再开始统计。 */
static void redraw_display(lv_display_t *display)
{
    refresh_environment(NULL);
#if WATCH_SHOW_FPS
    lv_label_set_text_static(fps.label, "FPS --");
#endif
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(display);
#if WATCH_SHOW_FPS
    fps.start_ms = lv_tick_get();
    fps.frames = 0U;
#endif
}

/* 只从 LVGL 任务调用。触摸按下时 LVGL 会自行更新活动时间。 */
void Watch_Display_UpdatePower(bool key1_activity)
{
    lv_display_t *display = lv_display_get_default();
    if (key1_activity) lv_display_trigger_activity(display);
    if (lv_display_get_inactive_time(display) < SCREEN_IDLE_TIMEOUT_MS) return;

    LCD_Close_Light();
    LCD_WR_REG(0x28);
    Watch_Power_Sleep();

    lv_display_trigger_activity(display);
    lv_indev_wait_release(touch_input);
    Countdown_Expired();
    Countdown_Refresh();
    redraw_display(display);
    LCD_WR_REG(0x29);
    LCD_Set_Light(LCD_Light);
}

void Watch_Display_Init(void)
{
    LCD_Init();
    CST816_Init();
    lv_init();
    lv_tick_set_cb(HAL_GetTick);

    lv_display_t *display = lv_display_create(LCD_W, LCD_H);
    if (!display) Error_Handler();
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, draw_buffer[0], draw_buffer[1], sizeof(draw_buffer[0]),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display, flush_display);
    lv_display_set_flush_wait_cb(display, wait_display);
    lv_timer_set_period(lv_display_get_refr_timer(display), DISPLAY_PERIOD_MS);
    lv_timer_set_period(lv_anim_get_timer(), DISPLAY_PERIOD_MS);

    touch_input = lv_indev_create();
    if (!touch_input) Error_Handler();
    lv_indev_set_type(touch_input, LV_INDEV_TYPE_POINTER);
    lv_indev_set_display(touch_input, display);
    lv_indev_set_read_cb(touch_input, read_touch);
    lv_timer_set_period(lv_indev_get_read_timer(touch_input), TOUCH_PERIOD_MS);

    setup_ui(&guider_ui);
    custom_init(&guider_ui);
#if WATCH_SHOW_FPS
    init_fps();
#endif
    lv_obj_add_event_cb(guider_ui.main.xiala_slider_1, brightness_changed, LV_EVENT_VALUE_CHANGED, NULL);
    lv_timer_create(refresh_environment, 1000U, NULL);
    lv_timer_create(refresh_active_page, 200U, NULL);
    redraw_display(display);
    LCD_Set_Light(LCD_Light);
    LCD_Open_Light();
    lv_display_trigger_activity(display);
}

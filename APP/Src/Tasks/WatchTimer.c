#include "WatchTimer.h"
#include "FreeRTOS.h"
#include "cmsis_os2.h"
#include "watch_display.h"
#include "watch_widgets.h"
#include "gui_guider.h"
#include "assets/fonts/gg_font.h"
#if WATCH_USE_NEW_UI
#include "screens/ui_timer.h"
#endif

extern osTimerId_t StopwatchTimerHandle;
extern osTimerId_t CountdownTimerHandle;

/* 计时状态只由 LVGL 任务读写。软件定时器回调只发线程标志。 */
static enum { WATCH_IDLE, WATCH_RUNNING, WATCH_PAUSED } watch_state;
static uint32_t watch_started, watch_elapsed;
static lv_obj_t *watch_screen, *watch_value, *watch_toggle;

static bool countdown_running;
static uint32_t countdown_started, countdown_ticks;
static unsigned selected_seconds = 60U;
static lv_obj_t *countdown_screen, *edit_panel, *minutes, *seconds;
static lv_obj_t *countdown_value, *countdown_toggle;
static unsigned shown_seconds;
static gg_ui_t *ui;
static int32_t menu_scroll;

static lv_obj_t *new_screen(const char *title)
{
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
#if WATCH_USE_NEW_UI
    UI_EditorTitle(screen, title);
#else
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101518), 0);
    lv_obj_set_style_text_color(screen, lv_color_white(), 0);
    lv_obj_t *label = lv_label_create(screen);
    lv_label_set_text_static(label, title);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 18);
#endif
    return screen;
}

#if !WATCH_USE_NEW_UI
static lv_obj_t *button(lv_obj_t *screen, const char *text, int width, int x, int y,
                        lv_event_cb_t clicked, void *data)
{
    lv_obj_t *key = Watch_Button(screen, text, width, clicked, data);
    lv_obj_align(key, LV_ALIGN_BOTTOM_MID, x, y);
    lv_obj_set_style_radius(key, 8, 0);
    return key;
}
#endif

static void go_back(lv_event_t *event)
{
    lv_obj_t *target = lv_event_get_user_data(event);
    if (!target) {
        /* 重建列表前先腾出滚轮等控件占用的 LVGL 堆。 */
        lv_obj_clean(lv_screen_active());
        if (!ui->right.screen) setup_right(ui);
        target = ui->right.screen;
        lv_obj_update_layout(target);
        lv_obj_scroll_to_y(target, menu_scroll, LV_ANIM_OFF);
    }
    lv_screen_load_anim(target, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

static lv_obj_t *open_from_menu(lv_event_t *event, const char *title)
{
    ui = lv_event_get_user_data(event);
    menu_scroll = lv_obj_get_scroll_y(ui->right.screen);
    lv_obj_null_on_delete(&ui->right.screen);
    lv_obj_t *screen = new_screen(title);
    lv_screen_load_anim(screen, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
    return screen;
}

static void show_elapsed(uint32_t ticks)
{
    uint32_t ms = ticks * portTICK_PERIOD_MS;
#if WATCH_USE_NEW_UI
    /* 20 ms 刷新一次的文本由 LVGL 任务独占，避免每帧释放并分配字符串。 */
    static char elapsed[16];
    lv_snprintf(elapsed, sizeof(elapsed), "%02u:%02u.%03u", (unsigned)(ms / 60000U),
                (unsigned)(ms / 1000U % 60U), (unsigned)(ms % 1000U));
    lv_label_set_text_static(watch_value, elapsed);
#else
    lv_label_set_text_fmt(watch_value, "%02u:%02u.%03u", (unsigned)(ms / 60000U),
                          (unsigned)(ms / 1000U % 60U), (unsigned)(ms % 1000U));
#endif
}

void Stopwatch_Refresh(void)
{
    if (watch_state == WATCH_RUNNING) {
        show_elapsed(watch_elapsed + (osKernelGetTickCount() - watch_started));
    } else if (osTimerIsRunning(StopwatchTimerHandle)) {
        /* 启动命令尚未执行就离页时，收到最后一次通知后补停。 */
        osTimerStop(StopwatchTimerHandle);
    }
}

static void freeze_watch(void)
{
    if (watch_state == WATCH_RUNNING) {
        watch_elapsed += osKernelGetTickCount() - watch_started;
        osTimerStop(StopwatchTimerHandle);
    }
}

static void toggle_watch(lv_event_t *event)
{
    (void)event;
    if (watch_state == WATCH_RUNNING) {
        freeze_watch();
        watch_state = WATCH_PAUSED;
        lv_label_set_text_static(watch_toggle, "Resume");
    } else {
        uint32_t now = osKernelGetTickCount();
        if (osTimerStart(StopwatchTimerHandle, pdMS_TO_TICKS(20U)) != osOK) {
            lv_label_set_text_static(watch_value, "Timer unavailable");
            return;
        }
        if (watch_state == WATCH_IDLE) watch_elapsed = 0U;
        watch_started = now;
        watch_state = WATCH_RUNNING;
        lv_label_set_text_static(watch_toggle, "Pause");
    }
    show_elapsed(watch_elapsed);
}

static void end_watch(lv_event_t *event)
{
    (void)event;
    freeze_watch();
    watch_state = WATCH_IDLE;
    lv_label_set_text_static(watch_toggle, "Start");
    show_elapsed(watch_elapsed);
}

static void leave_watch(lv_event_t *event)
{
    (void)event;
    freeze_watch();
    watch_state = WATCH_IDLE;
    watch_elapsed = 0U;
}

void Stopwatch_Open(lv_event_t *event)
{
    watch_screen = open_from_menu(event, "Stopwatch");
    lv_obj_null_on_delete(&watch_screen);
    lv_obj_add_event_cb(watch_screen, leave_watch, LV_EVENT_SCREEN_UNLOAD_START, NULL);
#if WATCH_USE_NEW_UI
    watch_toggle = UI_StopwatchCreate(watch_screen, &watch_value, toggle_watch, end_watch, go_back);
    show_elapsed(0U);
#else
    watch_value = lv_label_create(watch_screen);
    lv_obj_set_style_text_font(watch_value, &lv_font_montserratMedium_18, 0);
    lv_obj_align(watch_value, LV_ALIGN_CENTER, 0, -26);
    show_elapsed(0U);
    watch_toggle = button(watch_screen, "Start", 96, -54, -66, toggle_watch, NULL);
    button(watch_screen, "End", 96, 54, -66, end_watch, NULL);
    button(watch_screen, "Back", 204, 0, -14, go_back, NULL);
#endif
}

#if !WATCH_USE_NEW_UI
static lv_obj_t *duration_roller(const char *unit, int x, unsigned value)
{
    lv_obj_t *label = lv_label_create(edit_panel);
    lv_label_set_text_static(label, unit);
    lv_obj_align(label, LV_ALIGN_TOP_MID, x, 0);
    lv_obj_t *roller = Watch_Roller(edit_panel, 59U, value);
    lv_roller_set_visible_row_count(roller, 3);
    lv_obj_set_width(roller, 74);
    lv_obj_align(roller, LV_ALIGN_BOTTOM_MID, x, 0);
    return roller;
}
#endif

/* 复用页面刷新周期。只在可见的倒计时数字变化时重绘。 */
void Countdown_Refresh(void)
{
    if (!countdown_running || !countdown_screen || countdown_screen != lv_screen_active()) return;
    unsigned sec = (Countdown_RemainingMs() + 999U) / 1000U;
    if (sec == shown_seconds) return;
    shown_seconds = sec;
    lv_label_set_text_fmt(countdown_value, "%02u:%02u", sec / 60U, sec % 60U);
}

static void countdown_controls(void)
{
    lv_obj_set_flag(edit_panel, LV_OBJ_FLAG_HIDDEN, countdown_running);
    lv_obj_set_flag(countdown_value, LV_OBJ_FLAG_HIDDEN, !countdown_running);
    lv_label_set_text_static(countdown_toggle, countdown_running ? "Stop" : "Start");
    shown_seconds = UINT32_MAX;
    Countdown_Refresh();
}

static void toggle_countdown(lv_event_t *event)
{
    (void)event;
    if (countdown_running) {
        /* 到时与点击同时发生时，优先显示到时提醒。 */
        if (Countdown_RemainingMs() == 0U) return;
        countdown_running = false;
        osTimerStop(CountdownTimerHandle);
    } else {
        selected_seconds = lv_roller_get_selected(minutes) * 60U + lv_roller_get_selected(seconds);
        if (!selected_seconds) return;
        countdown_ticks = pdMS_TO_TICKS(selected_seconds * 1000U);
        countdown_started = osKernelGetTickCount();
        if (osTimerStart(CountdownTimerHandle, countdown_ticks) != osOK) {
            lv_label_set_text_static(countdown_toggle, "Retry");
            return;
        }
        countdown_running = true;
    }
    countdown_controls();
}

void Countdown_Open(lv_event_t *event)
{
    countdown_screen = open_from_menu(event, "Countdown");
    lv_obj_null_on_delete(&countdown_screen);
#if WATCH_USE_NEW_UI
    edit_panel = UI_DurationPicker(countdown_screen, selected_seconds, &minutes, &seconds);
    countdown_toggle = UI_CountdownCreate(countdown_screen, &countdown_value, toggle_countdown, go_back);
#else
    edit_panel = lv_obj_create(countdown_screen);
    lv_obj_remove_style_all(edit_panel);
    lv_obj_remove_flag(edit_panel, LV_OBJ_FLAG_SCROLLABLE);
    /* 下边缘不动，给滚轮上方的 Min / Sec 多留 28 像素。 */
    lv_obj_set_size(edit_panel, 210, 136);
    lv_obj_align(edit_panel, LV_ALIGN_CENTER, 0, -29);

    minutes = duration_roller("Min", -50, selected_seconds / 60U);
    seconds = duration_roller("Sec", 50, selected_seconds % 60U);
    countdown_value = lv_label_create(countdown_screen);
    lv_obj_set_style_text_font(countdown_value, &lv_font_Alatsi_48, 0);
    lv_obj_align(countdown_value, LV_ALIGN_CENTER, 0, -15);
    button(countdown_screen, "Back", 96, -54, -18, go_back, NULL);
    countdown_toggle = button(countdown_screen, "Start", 96, 54, -18, toggle_countdown, NULL);
#endif
    countdown_controls();
}

void Stopwatch_PauseForSleep(void)
{
    if (watch_state == WATCH_RUNNING) toggle_watch(NULL);
}

uint32_t Countdown_RemainingMs(void)
{
    if (!countdown_running) return UINT32_MAX;
    uint32_t elapsed = osKernelGetTickCount() - countdown_started;
    return elapsed < countdown_ticks ? (countdown_ticks - elapsed) * portTICK_PERIOD_MS : 0U;
}

void Countdown_RestoreMs(uint32_t remaining)
{
    countdown_started = osKernelGetTickCount();
    countdown_ticks = pdMS_TO_TICKS(remaining);
    if (!countdown_ticks) {
        osTimerStop(CountdownTimerHandle);
    } else {
        /* 队列暂满时给 timer daemon 运行机会，按最新余量重新提交。 */
        uint32_t left;
        while ((left = Countdown_RemainingMs()) != 0U &&
               osTimerStart(CountdownTimerHandle, pdMS_TO_TICKS(left)) != osOK)
            osDelay(1U);
    }
}

void Countdown_Expired(void)
{
    /* 停止或重新开始后可能还会收到旧通知，使用当前起点复核。 */
    if (Countdown_RemainingMs() != 0U) return;
    countdown_running = false;
    lv_obj_t *previous = lv_display_get_screen_loading(NULL);
    if (!previous) previous = lv_screen_active();
    bool close_tool = previous == countdown_screen || previous == watch_screen;
    lv_obj_t *alert = new_screen("Countdown");
#if WATCH_USE_NEW_UI
    UI_TimerAlert(alert, go_back, close_tool ? NULL : previous);
#else
    lv_obj_t *message = lv_label_create(alert);
    lv_label_set_text_static(message, "Time's up!");
    lv_obj_align(message, LV_ALIGN_CENTER, 0, -12);
    button(alert, "OK", 136, 0, -24, go_back, close_tool ? NULL : previous);
#endif
    lv_screen_load_anim(alert, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, close_tool);
    lv_indev_wait_release(lv_indev_get_next(NULL));
    Watch_Display_UpdatePower(true);
}

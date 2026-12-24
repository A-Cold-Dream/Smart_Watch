#include "ui.h"
#include "ui_theme.h"
#include "events/gg_event.h"

void setup_ui(gg_ui_t *ui)
{
    setup_layer_sys(ui);
    setup_layer_top(ui);
    setup_layer_bottom(ui);
    setup_main(ui);
    /* 首屏替换 LVGL 的默认空白页。 */
    lv_screen_load_anim(ui->main.screen, LV_SCREEN_LOAD_ANIM_NONE, 0, 0, true);
}

/* 手势回调尚在遍历事件列表时不能删除当前页。LVGL 任务只排队一次切页。 */
static gg_screen_load_cfg_t pending;
static lv_obj_t *source;

static void switch_page(void *data)
{
    static int32_t menu_y;
    gg_ui_t *ui = data;
    const gg_screen_load_cfg_t *cfg = &pending;
    lv_obj_t *old = lv_screen_active();
    bool interrupted = old != source;
    source = NULL;
    /* 倒计时提醒抢占了原页面时，取消未执行的跳转。 */
    if (interrupted || lv_display_get_screen_loading(NULL) || old == *cfg->scr) return;
    if (old == ui->right.screen) menu_y = lv_obj_get_scroll_y(old);
    if (!*cfg->scr) cfg->setup_fn(ui);
    if (!*cfg->scr) return;
    if (cfg->scr == &ui->right.screen && old != ui->main.screen) {
        lv_obj_update_layout(*cfg->scr);
        lv_obj_scroll_to_y(*cfg->scr, menu_y, LV_ANIM_OFF);
    }

    bool release = old != ui->main.screen;
    if (release) {
        lv_obj_t **slot = lv_obj_get_user_data(old);
        if (slot) lv_obj_null_on_delete(slot);
    }
    lv_screen_load_anim(*cfg->scr, cfg->anim_type, cfg->time, cfg->delay, release);
}

void gg_load_screen_animation(gg_ui_t *ui, const gg_screen_load_cfg_t *cfg)
{
    if (source || lv_display_get_screen_loading(NULL)) return;
    source = lv_screen_active();
    pending = *cfg;
    if (lv_async_call(switch_page, ui) != LV_RESULT_OK) source = NULL;
}

void UI_BackToMenu(lv_event_t *event)
{
    gg_ui_t *ui = lv_event_get_user_data(event);
    const gg_screen_load_cfg_t cfg = {.scr = &ui->right.screen, .setup_fn = setup_right};
    gg_load_screen_animation(ui, &cfg);
}

/* 开机 setup_ui() 和左右页面返回时使用同一个表盘入口。 */
void setup_main(gg_ui_t *ui)
{
    gg_main_t *home = &ui->main;
    home->screen = lv_obj_create(NULL);
    lv_obj_set_user_data(home->screen, &home->screen);
    lv_obj_remove_flag(home->screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(home->screen, UI_BLACK, 0);
    lv_obj_set_style_text_color(home->screen, UI_WHITE, 0);

    UI_HomeCreate(home);
    UI_ControlCreate(home);
    gg_event_init_main(ui);
}

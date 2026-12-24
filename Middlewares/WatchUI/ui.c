#include "ui.h"
#include "ui_theme.h"
#include "events/gg_event.h"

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

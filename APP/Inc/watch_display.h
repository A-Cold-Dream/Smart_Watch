#ifndef WATCH_DISPLAY_H
#define WATCH_DISPLAY_H

#include <stdbool.h>

/* 左上角实时帧率，1 开启，0 关闭。 */
#ifndef WATCH_SHOW_FPS
#define WATCH_SHOW_FPS 1
#endif

void Watch_Display_Init(void);
void Watch_Display_UpdatePower(bool key1_activity);

#endif

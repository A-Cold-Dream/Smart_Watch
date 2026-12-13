#ifndef __SETTIME_H
#define __SETTIME_H

#include "rtc.h"
#include "lvgl.h"

typedef struct {
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;
} WatchCalendar_t;

HAL_StatusTypeDef SetTime_Read(WatchCalendar_t *calendar);
void SetTime_Open(lv_event_t *event);

#endif

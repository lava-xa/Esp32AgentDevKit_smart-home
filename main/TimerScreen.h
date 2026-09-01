#ifndef TIMER_SCREEN_H
#define TIMER_SCREEN_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void timer_screen_open_key(lv_event_t *event);
void timer_screen_back_key(lv_event_t *event);
void timer_screen_start_pause_key(lv_event_t *event);
void timer_screen_reset_key(lv_event_t *event);
void timer_screen_duration_changed(lv_event_t *event);
void timer_screen_loaded(lv_event_t *event);
bool timer_screen_alarm_is_active(void);
esp_err_t timer_screen_start_minutes(uint32_t minutes);

#ifdef __cplusplus
}
#endif

#endif

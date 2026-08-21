#ifndef _UI_EVENTS_H
#define _UI_EVENTS_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

void settings_key(lv_event_t *event);
void rotation_screen(lv_event_t *event);
void TextInput2(lv_event_t *event);
void keyboardValue(lv_event_t *event);
void configwifi_key(lv_event_t *event);
void wifi_scan_key(lv_event_t *event);
void wifi_selection_key(lv_event_t *event);
void settings_wifi_tab_key(lv_event_t *event);
void settings_device_tab_key(lv_event_t *event);
void settings_voice_tab_key(lv_event_t *event);
void settings_background_tab_key(lv_event_t *event);
void volume_slider_key(lv_event_t *event);
void brightness_slider_key(lv_event_t *event);
void service_discovery_scan_key(lv_event_t *event);
void settings_keyboard_done_key(lv_event_t *event);
void background_choice_key(lv_event_t *event);

#ifdef __cplusplus
}
#endif

#endif

#ifndef CONVERSATION_SCREEN_H
#define CONVERSATION_SCREEN_H

#include "esp_err.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void conversation_screen_open_key(lv_event_t *event);
void conversation_screen_back_key(lv_event_t *event);
void conversation_screen_mic_key(lv_event_t *event);
void conversation_screen_loaded(lv_event_t *event);
/** Thread-safe wake action: show this screen and start microphone input. */
esp_err_t conversation_screen_open_and_start_recording(void);

#ifdef __cplusplus
}
#endif

#endif

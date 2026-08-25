#include "ConversationScreen.h"

#include <stdint.h>
#include <stdio.h>

#include "DeviceSettings.h"
#include "VoiceStream.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "qmsd_gui.h"
#include "ui_code/ui.h"

#define UI_TEXT_BUFFER_BYTES 2048

static const char *TAG = "CONVERSATION";
static lv_timer_t *s_refresh_timer;
static voice_stream_state_t s_last_state = (voice_stream_state_t)-1;
static uint32_t s_last_text_revision = UINT32_MAX;
/* The GUI update task has a small stack. Keep response buffers in static RAM. */
static char s_user_text_buffer[UI_TEXT_BUFFER_BYTES];
static char s_assistant_text_buffer[UI_TEXT_BUFFER_BYTES];
static char s_status_buffer[80];

static void refresh_conversation(lv_timer_t *timer)
{
    (void)timer;
    if (ui_ConversationScreen == NULL || ui_ConversationStatusLabel == NULL ||
        ui_ConversationMicButton == NULL) {
        return;
    }

    voice_stream_state_t state = voice_stream_get_state();
    uint32_t revision = voice_stream_get_text_revision();
    if (revision != s_last_text_revision) {
        voice_stream_copy_user_text(s_user_text_buffer,
                                    sizeof(s_user_text_buffer));
        voice_stream_copy_assistant_text(s_assistant_text_buffer,
                                         sizeof(s_assistant_text_buffer));
        lv_label_set_text(ui_ConversationUserText,
                          s_user_text_buffer[0] != '\0'
                              ? s_user_text_buffer
                              : "Tap the microphone and speak.");
        lv_label_set_text(ui_ConversationAssistantText,
                          s_assistant_text_buffer[0] != '\0'
                              ? s_assistant_text_buffer
                              : "The reply will appear here.");
        s_last_text_revision = revision;
    }

    if (state == s_last_state) {
        return;
    }
    s_last_state = state;

    const char *status = "Ready";
    const char *mic_caption = "Tap to talk";
    uint32_t color = 0x6B57C8;
    bool microphone_enabled = true;
    char server_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES];
    uint16_t server_port = 0;
    device_settings_get_voice_server(server_ip, sizeof(server_ip),
                                     &server_port);

    switch (state) {
    case VOICE_STREAM_STATE_WAITING_FOR_WIFI:
        status = "Wi-Fi is not connected";
        mic_caption = "Tap to retry";
        color = 0xE39A25;
        break;
    case VOICE_STREAM_STATE_CONNECTING:
        if (server_ip[0] == '\0') {
            snprintf(s_status_buffer, sizeof(s_status_buffer),
                     "Discovering services...");
        } else {
            snprintf(s_status_buffer, sizeof(s_status_buffer),
                     "Connecting to %s:%u...", server_ip,
                     (unsigned)server_port);
        }
        status = s_status_buffer;
        mic_caption = "Connecting";
        color = 0xE39A25;
        microphone_enabled = false;
        break;
    case VOICE_STREAM_STATE_RECORDING:
        status = "Listening - tap again when finished";
        mic_caption = "Finish";
        color = 0xE34B55;
        break;
    case VOICE_STREAM_STATE_FINISHING_RECORDING:
        status = "Sending audio...";
        mic_caption = "Please wait";
        color = 0xE39A25;
        microphone_enabled = false;
        break;
    case VOICE_STREAM_STATE_WAITING_RESPONSE:
        status = "Thinking...";
        mic_caption = "Please wait";
        color = 0xE39A25;
        microphone_enabled = false;
        break;
    case VOICE_STREAM_STATE_PLAYING:
        status = "Playing reply...";
        mic_caption = "Playing";
        color = 0x2188C9;
        microphone_enabled = false;
        break;
    case VOICE_STREAM_STATE_SERVER_UNAVAILABLE:
        status = "Voice server is offline";
        mic_caption = "Tap to retry";
        color = 0xE39A25;
        break;
    case VOICE_STREAM_STATE_STOPPING:
        status = "Stopping...";
        mic_caption = "Please wait";
        color = 0x7395AA;
        microphone_enabled = false;
        break;
    case VOICE_STREAM_STATE_AUDIO_ERROR:
        status = "Audio error";
        mic_caption = "Tap to retry";
        color = 0xE34B55;
        break;
    case VOICE_STREAM_STATE_PROTOCOL_ERROR:
        status = "Server response error";
        mic_caption = "Tap to retry";
        color = 0xE34B55;
        break;
    case VOICE_STREAM_STATE_IDLE:
    default:
        if (server_ip[0] == '\0') {
            snprintf(s_status_buffer, sizeof(s_status_buffer),
                     "Ready - services scan automatically");
        } else {
            snprintf(s_status_buffer, sizeof(s_status_buffer), "Ready - %s:%u",
                     server_ip, (unsigned)server_port);
        }
        status = s_status_buffer;
        break;
    }

    lv_label_set_text(ui_ConversationStatusLabel, status);
    lv_label_set_text(ui_ConversationMicCaption, mic_caption);
    lv_obj_set_style_bg_color(ui_ConversationMicButton, lv_color_hex(color), 0);
    if (microphone_enabled) {
        lv_obj_clear_state(ui_ConversationMicButton, LV_STATE_DISABLED);
    } else {
        lv_obj_add_state(ui_ConversationMicButton, LV_STATE_DISABLED);
    }
}

static void open_conversation_screen(void)
{
    ESP_LOGI(TAG, "Opening conversation screen (GUI stack watermark=%u)",
             (unsigned)uxTaskGetStackHighWaterMark(NULL));
    if (ui_ConversationScreen == NULL) {
        ui_Conversation_screen_init();
    }
    if (s_refresh_timer == NULL) {
        s_refresh_timer = lv_timer_create(refresh_conversation, 200, NULL);
    }
    s_last_state = (voice_stream_state_t)-1;
    s_last_text_revision = UINT32_MAX;
    refresh_conversation(NULL);
    ESP_LOGI(TAG, "Conversation screen ready (GUI stack watermark=%u)",
             (unsigned)uxTaskGetStackHighWaterMark(NULL));

    /*
     * WakeNet remains armed while the conversation screen is idle.  If a wake
     * word is detected there, loading the already-active screen with an
     * animation leaves LVGL without a valid transition target and the panel
     * becomes white.  The screen is already visible, so only start a
     * transition when navigation is actually required.
     */
    if (lv_scr_act() != ui_ConversationScreen) {
        lv_scr_load_anim(ui_ConversationScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT,
                         180, 0, false);
    } else {
        ESP_LOGI(TAG, "Conversation screen is already active; skipping reload");
    }
}

void conversation_screen_open_key(lv_event_t *event)
{
    (void)event;
    open_conversation_screen();
}

esp_err_t conversation_screen_open_and_start_recording(void)
{
    if (qmsd_gui_lock(pdMS_TO_TICKS(1000)) != 0) {
        ESP_LOGE(TAG, "Unable to lock GUI for wake action");
        return ESP_ERR_TIMEOUT;
    }
    open_conversation_screen();
    qmsd_gui_unlock();

    esp_err_t result = voice_stream_start_recording();
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Unable to start wake-triggered voice turn: %s",
                 esp_err_to_name(result));
    }
    return result;
}

void conversation_screen_back_key(lv_event_t *event)
{
    (void)event;
    voice_stream_cancel();
    lv_scr_load_anim(ui_Screen1, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 180, 0, false);
}

void conversation_screen_mic_key(lv_event_t *event)
{
    (void)event;
    if (voice_stream_is_recording()) {
        voice_stream_finish_recording();
    } else if (!voice_stream_is_active()) {
        esp_err_t result = voice_stream_start_recording();
        if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) {
            ESP_LOGE(TAG, "Unable to start voice turn: %s",
                     esp_err_to_name(result));
        }
    }
    s_last_state = (voice_stream_state_t)-1;
    refresh_conversation(NULL);
}

void conversation_screen_loaded(lv_event_t *event)
{
    (void)event;
    s_last_state = (voice_stream_state_t)-1;
    s_last_text_revision = UINT32_MAX;
    refresh_conversation(NULL);
}

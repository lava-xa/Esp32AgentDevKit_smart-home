#include "TimerScreen.h"

#include <stdbool.h>
#include <stdint.h>

#include "AudioPipeline.h"
#include "HomeScreen.h"
#include "VoiceStream.h"
#include "WakeWord.h"
#include "esp_g711.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "qmsd_gui.h"
#include "ui_code/ui.h"

#define TIMER_REFRESH_MS 200
#define TIMER_DEFAULT_SECONDS (5U * 60U)
#define TIMER_ALARM_TASK_STACK 6144
#define TIMER_ALARM_TASK_PRIORITY 5
#define TIMER_AUDIO_FRAME_BYTES 160
#define TIMER_BEEP_FRAMES 15
#define TIMER_SILENCE_FRAMES 8

#define TIMER_ACCENT_COLOR 0x2188C9
#define TIMER_PAUSED_COLOR 0xE39A25
#define TIMER_FINISHED_COLOR 0xE34B55

static const char *TAG = "TIMER";

typedef enum {
    TIMER_STATE_IDLE,
    TIMER_STATE_RUNNING,
    TIMER_STATE_PAUSED,
    TIMER_STATE_FINISHED,
} timer_state_t;

static timer_state_t s_state = TIMER_STATE_IDLE;
static lv_timer_t *s_refresh_timer;
static uint32_t s_duration_seconds = TIMER_DEFAULT_SECONDS;
static uint32_t s_remaining_seconds = TIMER_DEFAULT_SECONDS;
static int64_t s_deadline_us;
static volatile bool s_alarm_task_running;

static void ensure_timer_screen(void);

static uint32_t read_selected_duration(void)
{
    if (ui_TimerHoursRoller == NULL || ui_TimerMinutesRoller == NULL ||
        ui_TimerSecondsRoller == NULL) {
        return TIMER_DEFAULT_SECONDS;
    }

    uint32_t hours = lv_roller_get_selected(ui_TimerHoursRoller);
    uint32_t minutes = lv_roller_get_selected(ui_TimerMinutesRoller);
    uint32_t seconds = lv_roller_get_selected(ui_TimerSecondsRoller);
    return hours * 3600U + minutes * 60U + seconds;
}

static uint32_t calculate_remaining(void)
{
    if (s_state != TIMER_STATE_RUNNING) {
        return s_remaining_seconds;
    }

    int64_t remaining_us = s_deadline_us - esp_timer_get_time();
    if (remaining_us <= 0) {
        return 0;
    }
    return (uint32_t)((remaining_us + 999999) / 1000000);
}

static void set_picker_enabled(bool enabled)
{
    lv_obj_t *rollers[] = {
        ui_TimerHoursRoller,
        ui_TimerMinutesRoller,
        ui_TimerSecondsRoller,
    };
    for (size_t i = 0; i < sizeof(rollers) / sizeof(rollers[0]); ++i) {
        if (rollers[i] == NULL) {
            continue;
        }
        if (enabled) {
            lv_obj_clear_state(rollers[i], LV_STATE_DISABLED);
        } else {
            lv_obj_add_state(rollers[i], LV_STATE_DISABLED);
        }
    }
}

static void update_home_timer_indicator(void)
{
    if (ui_TimerButton == NULL) {
        return;
    }

    uint32_t color = TIMER_ACCENT_COLOR;
    bool highlighted = true;
    switch (s_state) {
    case TIMER_STATE_RUNNING:
        color = TIMER_ACCENT_COLOR;
        break;
    case TIMER_STATE_PAUSED:
        color = TIMER_PAUSED_COLOR;
        break;
    case TIMER_STATE_FINISHED:
        color = TIMER_FINISHED_COLOR;
        break;
    case TIMER_STATE_IDLE:
    default:
        highlighted = false;
        break;
    }

    lv_obj_set_style_border_width(ui_TimerButton, highlighted ? 3 : 0, 0);
    if (highlighted) {
        lv_obj_set_style_border_color(ui_TimerButton, lv_color_hex(color), 0);
    }
}

static void alarm_task(void *argument)
{
    (void)argument;
    home_screen_wake_display();

    /* Never take over I2S while a voice turn is still recording or playing. */
    while (voice_stream_is_active()) {
        vTaskDelay(pdMS_TO_TICKS(200));
    }

    esp_err_t result = wake_word_suspend(3000);
    if (result == ESP_OK) {
        player_pipeline_handle_t player = player_pipeline_open();
        if (player != NULL) {
            static const int16_t tone_wave[8] = {
                0, 8485, 12000, 8485, 0, -8485, -12000, -8485,
            };
            uint8_t frame[TIMER_AUDIO_FRAME_BYTES];
            player_pipeline_run(player);

            for (int beep = 0; beep < 3; ++beep) {
                for (int frame_index = 0; frame_index < TIMER_BEEP_FRAMES;
                     ++frame_index) {
                    for (int sample = 0; sample < TIMER_AUDIO_FRAME_BYTES;
                         ++sample) {
                        int tone_sample =
                            frame_index * TIMER_AUDIO_FRAME_BYTES + sample;
                        int envelope = 256;
                        if (tone_sample < 80) {
                            envelope = tone_sample * 256 / 80;
                        } else if (tone_sample >=
                                   TIMER_BEEP_FRAMES *
                                           TIMER_AUDIO_FRAME_BYTES -
                                       80) {
                            envelope =
                                (TIMER_BEEP_FRAMES * TIMER_AUDIO_FRAME_BYTES -
                                 tone_sample - 1) *
                                256 / 80;
                        }
                        int16_t pcm = (int16_t)(
                            tone_wave[tone_sample & 7] * envelope / 256);
                        frame[sample] = esp_g711a_encode(pcm);
                    }
                    if (player_pipeline_write(player, (char *)frame,
                                              sizeof(frame)) != 0) {
                        ESP_LOGW(TAG, "Unable to queue alarm tone");
                        break;
                    }
                }

                if (beep < 2) {
                    uint8_t silence = esp_g711a_encode(0);
                    for (int frame_index = 0;
                         frame_index < TIMER_SILENCE_FRAMES; ++frame_index) {
                        for (size_t sample = 0; sample < sizeof(frame);
                             ++sample) {
                            frame[sample] = silence;
                        }
                        player_pipeline_write(player, (char *)frame,
                                              sizeof(frame));
                    }
                }
            }

            if (!player_pipeline_finish(player, 5000)) {
                ESP_LOGW(TAG, "Alarm playback timed out");
            }
            player_pipeline_close(player);
        }
        wake_word_resume();
    } else {
        ESP_LOGW(TAG, "Alarm could not acquire audio output: %s",
                 esp_err_to_name(result));
    }

    s_alarm_task_running = false;
    vTaskDelete(NULL);
}

static void start_alarm(void)
{
    if (s_alarm_task_running) {
        return;
    }
    s_alarm_task_running = true;
    if (xTaskCreate(alarm_task, "timer_alarm", TIMER_ALARM_TASK_STACK, NULL,
                    TIMER_ALARM_TASK_PRIORITY, NULL) != pdPASS) {
        s_alarm_task_running = false;
        ESP_LOGE(TAG, "Unable to create timer alarm task");
    }
}

static void refresh_timer(lv_timer_t *timer)
{
    (void)timer;
    if (ui_TimerTimeLabel == NULL) {
        return;
    }

    if (s_state == TIMER_STATE_RUNNING) {
        s_remaining_seconds = calculate_remaining();
        if (s_remaining_seconds == 0) {
            s_state = TIMER_STATE_FINISHED;
            s_deadline_us = 0;
            ESP_LOGI(TAG, "Timer finished");
            start_alarm();
        }
    }

    uint32_t hours = s_remaining_seconds / 3600U;
    uint32_t minutes = (s_remaining_seconds % 3600U) / 60U;
    uint32_t seconds = s_remaining_seconds % 60U;
    lv_label_set_text_fmt(ui_TimerTimeLabel, "%02u:%02u:%02u",
                          (unsigned)hours, (unsigned)minutes,
                          (unsigned)seconds);

    int progress = 0;
    if (s_duration_seconds > 0) {
        progress = (int)(((uint64_t)s_remaining_seconds * 1000U) /
                         s_duration_seconds);
    }
    if (s_state == TIMER_STATE_FINISHED) {
        progress = 0;
    }
    lv_arc_set_value(ui_TimerProgressArc, progress);

    const char *status = "Set a duration";
    const char *button_text = LV_SYMBOL_PLAY "  START";
    uint32_t color = TIMER_ACCENT_COLOR;
    bool picker_enabled = true;
    switch (s_state) {
    case TIMER_STATE_RUNNING:
        status = "Counting down";
        button_text = LV_SYMBOL_PAUSE "  PAUSE";
        picker_enabled = false;
        break;
    case TIMER_STATE_PAUSED:
        status = "Paused";
        button_text = LV_SYMBOL_PLAY "  RESUME";
        color = TIMER_PAUSED_COLOR;
        picker_enabled = false;
        break;
    case TIMER_STATE_FINISHED:
        status = "Time's up!";
        button_text = LV_SYMBOL_PLAY "  START AGAIN";
        color = TIMER_FINISHED_COLOR;
        break;
    case TIMER_STATE_IDLE:
    default:
        break;
    }

    lv_label_set_text(ui_TimerStatusLabel, status);
    lv_label_set_text(ui_TimerStartLabel, button_text);
    lv_obj_set_style_bg_color(ui_TimerStartButton, lv_color_hex(color), 0);
    lv_obj_set_style_arc_color(ui_TimerProgressArc, lv_color_hex(color),
                               LV_PART_INDICATOR);
    set_picker_enabled(picker_enabled);
    update_home_timer_indicator();
}

bool timer_screen_alarm_is_active(void)
{
    return s_alarm_task_running;
}

static void ensure_timer_screen(void)
{
    if (ui_TimerScreen == NULL) {
        ui_Timer_screen_init();
    }
    if (s_refresh_timer == NULL) {
        s_refresh_timer = lv_timer_create(refresh_timer, TIMER_REFRESH_MS, NULL);
    }
}

esp_err_t timer_screen_start_minutes(uint32_t minutes)
{
    if (minutes < 1 || minutes > 60) {
        return ESP_ERR_INVALID_ARG;
    }
    if (qmsd_gui_lock(pdMS_TO_TICKS(1000)) != 0) {
        ESP_LOGE(TAG, "Unable to lock GUI for voice timer command");
        return ESP_ERR_TIMEOUT;
    }

    ensure_timer_screen();
    uint32_t seconds = minutes * 60U;
    s_duration_seconds = seconds;
    s_remaining_seconds = seconds;
    s_deadline_us = esp_timer_get_time() + (int64_t)seconds * 1000000LL;
    s_state = TIMER_STATE_RUNNING;

    lv_roller_set_selected(ui_TimerHoursRoller, minutes / 60U, LV_ANIM_OFF);
    lv_roller_set_selected(ui_TimerMinutesRoller, minutes % 60U, LV_ANIM_OFF);
    lv_roller_set_selected(ui_TimerSecondsRoller, 0, LV_ANIM_OFF);
    refresh_timer(NULL);
    if (lv_scr_act() != ui_TimerScreen) {
        lv_scr_load_anim(ui_TimerScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0,
                         false);
    }
    qmsd_gui_unlock();

    ESP_LOGI(TAG, "Voice command started a %u-minute timer",
             (unsigned)minutes);
    return ESP_OK;
}

void timer_screen_open_key(lv_event_t *event)
{
    (void)event;
    ensure_timer_screen();
    refresh_timer(NULL);
    lv_scr_load_anim(ui_TimerScreen, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0,
                     false);
}

void timer_screen_back_key(lv_event_t *event)
{
    (void)event;
    lv_scr_load_anim(ui_Screen1, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 180, 0, false);
}

void timer_screen_start_pause_key(lv_event_t *event)
{
    (void)event;
    if (s_state == TIMER_STATE_RUNNING) {
        s_remaining_seconds = calculate_remaining();
        if (s_remaining_seconds == 0) {
            s_state = TIMER_STATE_FINISHED;
            start_alarm();
        } else {
            s_state = TIMER_STATE_PAUSED;
        }
        s_deadline_us = 0;
    } else if (s_state == TIMER_STATE_PAUSED) {
        s_deadline_us = esp_timer_get_time() +
                        (int64_t)s_remaining_seconds * 1000000LL;
        s_state = TIMER_STATE_RUNNING;
    } else {
        uint32_t selected = read_selected_duration();
        if (selected == 0) {
            lv_label_set_text(ui_TimerStatusLabel,
                              "Set at least one second");
            return;
        }
        s_duration_seconds = selected;
        s_remaining_seconds = selected;
        s_deadline_us = esp_timer_get_time() +
                        (int64_t)selected * 1000000LL;
        s_state = TIMER_STATE_RUNNING;
        ESP_LOGI(TAG, "Timer started for %u seconds", (unsigned)selected);
    }
    refresh_timer(NULL);
}

void timer_screen_reset_key(lv_event_t *event)
{
    (void)event;
    s_state = TIMER_STATE_IDLE;
    s_deadline_us = 0;
    s_duration_seconds = read_selected_duration();
    s_remaining_seconds = s_duration_seconds;
    refresh_timer(NULL);
}

void timer_screen_duration_changed(lv_event_t *event)
{
    (void)event;
    if (s_state != TIMER_STATE_IDLE && s_state != TIMER_STATE_FINISHED) {
        return;
    }
    s_state = TIMER_STATE_IDLE;
    s_duration_seconds = read_selected_duration();
    s_remaining_seconds = s_duration_seconds;
    refresh_timer(NULL);
}

void timer_screen_loaded(lv_event_t *event)
{
    (void)event;
    refresh_timer(NULL);
}

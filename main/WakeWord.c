#include "WakeWord.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "AudioPipeline.h"
#include "ConversationScreen.h"
#include "HomeScreen.h"
#include "TimerScreen.h"
#include "audio_element.h"
#include "audio_pipeline.h"
#include "board.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "i2s_stream.h"
#include "raw_stream.h"
#include "recorder_sr.h"

#define WAKE_SAMPLE_RATE_HZ 16000
#define WAKE_CAPTURE_BITS 32
#define WAKE_READ_MAX_SAMPLES 1024
#define WAKE_MANAGER_STACK_SIZE 12288
#define WAKE_MANAGER_PRIORITY 6
#define WAKE_CAPTURE_READ_TIMEOUT_MS 100
#define WAKE_PROMPT_FRAME_BYTES 160
#define WAKE_PROMPT_BYTES_PER_SECOND 8000
#define WAKE_PROMPT_DRAIN_MARGIN_MS 2000
#define TIMER_COMMAND_MIN_MINUTES 1
#define TIMER_COMMAND_MAX_MINUTES 60
#define LOCAL_COMMAND_HOME_ASSISTANT 100

#define WAKE_EVENT_SUSPEND_REQUEST BIT0
#define WAKE_EVENT_PAUSED BIT1
#define WAKE_EVENT_TRIGGERED BIT2
#define WAKE_EVENT_READY BIT3
#define WAKE_EVENT_FAILED BIT4
#define WAKE_EVENT_RESUME BIT5
#define WAKE_EVENT_TIMER_COMMAND BIT6

static const char *TAG = "WAKE_WORD";

typedef struct {
    audio_pipeline_handle_t pipeline;
    audio_element_handle_t i2s_reader;
    audio_element_handle_t raw_reader;
    bool i2s_registered;
    bool raw_registered;
    bool running;
} wake_capture_t;

static wake_capture_t s_capture;
static recorder_sr_handle_t s_sr_handle;
static recorder_sr_iface_t *s_sr_iface;
static EventGroupHandle_t s_events;
static SemaphoreHandle_t s_capture_mutex;
static int32_t *s_i2s_samples;
static portMUX_TYPE s_start_lock = portMUX_INITIALIZER_UNLOCKED;
static portMUX_TYPE s_command_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_started;
static volatile bool s_shutting_down;
static uint32_t s_pending_timer_minutes;

extern const uint8_t wake_prompt_start[]
    asm("_binary_wake_prompt_g711a_start");
extern const uint8_t wake_prompt_end[]
    asm("_binary_wake_prompt_g711a_end");

static void wake_capture_close_locked(void)
{
    if (s_capture.pipeline != NULL && s_capture.running) {
        audio_pipeline_stop(s_capture.pipeline);
        esp_err_t result = audio_pipeline_wait_for_stop_with_ticks(
            s_capture.pipeline, pdMS_TO_TICKS(1000));
        if (result != ESP_OK) {
            ESP_LOGW(TAG, "Wake capture did not stop cleanly: %s",
                     esp_err_to_name(result));
        }
        audio_pipeline_terminate(s_capture.pipeline);
        s_capture.running = false;
    }

    if (s_capture.pipeline != NULL) {
        if (s_capture.i2s_registered) {
            audio_pipeline_unregister(s_capture.pipeline,
                                      s_capture.i2s_reader);
        }
        if (s_capture.raw_registered) {
            audio_pipeline_unregister(s_capture.pipeline,
                                      s_capture.raw_reader);
        }
        audio_pipeline_deinit(s_capture.pipeline);
    }
    if (s_capture.raw_reader != NULL) {
        audio_element_deinit(s_capture.raw_reader);
    }
    if (s_capture.i2s_reader != NULL) {
        audio_element_deinit(s_capture.i2s_reader);
    }
    memset(&s_capture, 0, sizeof(s_capture));
}

static void wake_capture_close(void)
{
    if (s_capture_mutex == NULL) {
        return;
    }
    if (xSemaphoreTake(s_capture_mutex, portMAX_DELAY) == pdTRUE) {
        wake_capture_close_locked();
        xSemaphoreGive(s_capture_mutex);
    }
}

static esp_err_t wake_capture_open(void)
{
    if (s_capture_mutex == NULL ||
        xSemaphoreTake(s_capture_mutex, portMAX_DELAY) != pdTRUE) {
        return ESP_FAIL;
    }
    if (s_capture.pipeline != NULL) {
        xSemaphoreGive(s_capture_mutex);
        return ESP_OK;
    }

    esp_err_t result = ESP_FAIL;
    audio_pipeline_cfg_t pipeline_cfg = DEFAULT_AUDIO_PIPELINE_CONFIG();
    s_capture.pipeline = audio_pipeline_init(&pipeline_cfg);
    if (s_capture.pipeline == NULL) {
        goto finished;
    }

    i2s_stream_cfg_t i2s_cfg = I2S_STREAM_CFG_DEFAULT_WITH_PARA(
        CODEC_ADC_I2S_PORT, WAKE_SAMPLE_RATE_HZ, WAKE_CAPTURE_BITS,
        AUDIO_STREAM_READER);
    i2s_cfg.type = AUDIO_STREAM_READER;
    i2s_cfg.out_rb_size = 8 * 1024;
    /* IDF5 I2S stream requires the element buffer size to be 12-byte aligned. */
    i2s_cfg.buffer_len = 2040;
    i2s_stream_set_channel_type(&i2s_cfg, I2S_CHANNEL_TYPE_ONLY_LEFT);
    s_capture.i2s_reader = i2s_stream_init(&i2s_cfg);
    if (s_capture.i2s_reader == NULL) {
        goto finished;
    }

    raw_stream_cfg_t raw_cfg = RAW_STREAM_CFG_DEFAULT();
    raw_cfg.type = AUDIO_STREAM_WRITER;
    raw_cfg.out_rb_size = 8 * 1024;
    s_capture.raw_reader = raw_stream_init(&raw_cfg);
    if (s_capture.raw_reader == NULL) {
        goto finished;
    }
    audio_element_set_input_timeout(
        s_capture.raw_reader,
        pdMS_TO_TICKS(WAKE_CAPTURE_READ_TIMEOUT_MS));

    if (audio_pipeline_register(s_capture.pipeline, s_capture.i2s_reader,
                                "wake_i2s") != ESP_OK) {
        goto finished;
    }
    s_capture.i2s_registered = true;
    if (audio_pipeline_register(s_capture.pipeline, s_capture.raw_reader,
                                "wake_raw") != ESP_OK) {
        goto finished;
    }
    s_capture.raw_registered = true;

    const char *link_tags[] = {"wake_i2s", "wake_raw"};
    if (audio_pipeline_link(s_capture.pipeline, link_tags, 2) != ESP_OK ||
        audio_pipeline_run(s_capture.pipeline) != ESP_OK) {
        goto finished;
    }
    s_capture.running = true;
    result = ESP_OK;

finished:
    if (result != ESP_OK) {
        wake_capture_close_locked();
    }
    xSemaphoreGive(s_capture_mutex);
    return result;
}

/* Convert the codec's left-aligned 32-bit I2S words to the 16-bit PCM AFE expects. */
static int wake_audio_read(void *buffer, int buffer_size, void *user_ctx,
                           TickType_t ticks)
{
    (void)user_ctx;
    (void)ticks;
    if (buffer == NULL || buffer_size < (int)sizeof(int16_t) ||
        s_capture_mutex == NULL || s_i2s_samples == NULL) {
        return 0;
    }

    if (xSemaphoreTake(s_capture_mutex, pdMS_TO_TICKS(250)) != pdTRUE) {
        return 0;
    }

    int converted_bytes = 0;
    if (s_capture.raw_reader != NULL && s_capture.running) {
        size_t requested_samples = (size_t)buffer_size / sizeof(int16_t);
        if (requested_samples > WAKE_READ_MAX_SAMPLES) {
            requested_samples = WAKE_READ_MAX_SAMPLES;
        }
        int received = raw_stream_read(
            s_capture.raw_reader, (char *)s_i2s_samples,
            (int)(requested_samples * sizeof(int32_t)));
        if (received > 0) {
            size_t sample_count = (size_t)received / sizeof(int32_t);
            int16_t *pcm = (int16_t *)buffer;
            for (size_t i = 0; i < sample_count; ++i) {
                pcm[i] = (int16_t)(s_i2s_samples[i] >> 16);
            }
            converted_bytes = (int)(sample_count * sizeof(int16_t));
        }
    } else if (s_shutting_down) {
        converted_bytes = buffer_size & ~((int)sizeof(int16_t) - 1);
        memset(buffer, 0, (size_t)converted_bytes);
    }

    xSemaphoreGive(s_capture_mutex);
    /* recorder_sr requires non-negative partial reads while capture is paused. */
    return converted_bytes;
}

static esp_err_t local_command_monitor(recorder_sr_result_t *result,
                                       void *user_ctx)
{
    (void)user_ctx;
    if (result == NULL || s_events == NULL) {
        return ESP_OK;
    }

    if (result->type == LOCAL_COMMAND_HOME_ASSISTANT) {
        ESP_LOGI(TAG,
                 "Recognized local Home Assistant command, phrase=%d, "
                 "probability=%.3f, text=%s",
                 result->info.mn_info.phrase_id, result->info.mn_info.prob,
                 result->info.mn_info.str);
        xEventGroupSetBits(s_events, WAKE_EVENT_TRIGGERED);
        return ESP_OK;
    }
    if (result->type < TIMER_COMMAND_MIN_MINUTES ||
        result->type > TIMER_COMMAND_MAX_MINUTES) {
        return ESP_OK;
    }

    uint32_t minutes = (uint32_t)result->type;
    portENTER_CRITICAL(&s_command_lock);
    s_pending_timer_minutes = minutes;
    portEXIT_CRITICAL(&s_command_lock);
    ESP_LOGI(TAG,
             "Recognized local timer command: %u minute(s), phrase=%d, "
             "probability=%.3f, text=%s",
             (unsigned)minutes, result->info.mn_info.phrase_id,
             result->info.mn_info.prob, result->info.mn_info.str);
    xEventGroupSetBits(s_events, WAKE_EVENT_TIMER_COMMAND);
    return ESP_OK;
}

static void play_wake_prompt(void)
{
    uint8_t frame[WAKE_PROMPT_FRAME_BYTES];
    size_t prompt_size = (size_t)(wake_prompt_end - wake_prompt_start);
    if (prompt_size == 0) {
        ESP_LOGW(TAG, "Embedded wake prompt is empty");
        return;
    }

    player_pipeline_handle_t player = player_pipeline_open();
    if (player == NULL) {
        ESP_LOGW(TAG, "Unable to create wake prompt player");
        return;
    }

    player_pipeline_run(player);
    ESP_LOGI(TAG, "Playing %.2f-second wake prompt",
             (double)prompt_size / WAKE_PROMPT_BYTES_PER_SECOND);
    for (size_t offset = 0; offset < prompt_size;
         offset += WAKE_PROMPT_FRAME_BYTES) {
        size_t remaining = prompt_size - offset;
        size_t frame_size = remaining < sizeof(frame) ? remaining : sizeof(frame);
        memset(frame, 0xD5, sizeof(frame));
        memcpy(frame, wake_prompt_start + offset, frame_size);
        if (player_pipeline_write(player, (char *)frame,
                                  sizeof(frame)) != 0) {
            ESP_LOGW(TAG, "Unable to queue wake prompt audio");
            break;
        }
    }
    uint32_t playback_timeout_ms =
        (uint32_t)((prompt_size * 1000U) / WAKE_PROMPT_BYTES_PER_SECOND) +
        WAKE_PROMPT_DRAIN_MARGIN_MS;
    if (!player_pipeline_finish(player, playback_timeout_ms)) {
        ESP_LOGW(TAG, "Wake prompt playback timed out");
    }
    player_pipeline_close(player);
}

static void suspend_listener(void)
{
    if (s_sr_handle != NULL && s_sr_iface != NULL) {
        s_sr_iface->afe_suspend(s_sr_handle, true);
    }
    wake_capture_close();
}

static esp_err_t resume_listener(void)
{
    esp_err_t result = wake_capture_open();
    if (result == ESP_OK && s_sr_handle != NULL && s_sr_iface != NULL) {
        result = s_sr_iface->afe_suspend(s_sr_handle, false);
    }
    return result;
}

static void wait_for_resume(void)
{
    xEventGroupSetBits(s_events, WAKE_EVENT_PAUSED);
    while ((xEventGroupGetBits(s_events) & WAKE_EVENT_SUSPEND_REQUEST) != 0) {
        xEventGroupWaitBits(s_events, WAKE_EVENT_RESUME, pdTRUE, pdFALSE,
                            portMAX_DELAY);
    }
    xEventGroupClearBits(s_events, WAKE_EVENT_PAUSED);
}

static void wake_manager_task(void *argument)
{
    (void)argument;
    recorder_sr_cfg_t config = DEFAULT_RECORDER_SR_CFG();
    config.multinet_init = true;
    config.mn_language = ESP_MN_CHINESE;
    config.input_order[0] = DAT_CH_0;
    config.input_order[1] = DAT_CH_IDLE;
    config.input_order[2] = DAT_CH_IDLE;
    config.input_order[3] = DAT_CH_IDLE;
    config.afe_cfg.aec_init = false;
    config.afe_cfg.se_init = true;
    config.afe_cfg.vad_init = true;
    config.afe_cfg.wakenet_init = false;
    config.afe_cfg.afe_mode = SR_MODE_LOW_COST;
    config.afe_cfg.memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM;
    config.afe_cfg.pcm_config.total_ch_num = 1;
    config.afe_cfg.pcm_config.mic_num = 1;
    config.afe_cfg.pcm_config.ref_num = 0;
    config.afe_cfg.pcm_config.sample_rate = WAKE_SAMPLE_RATE_HZ;

    s_i2s_samples = heap_caps_malloc(
        WAKE_READ_MAX_SAMPLES * sizeof(int32_t),
        MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_i2s_samples == NULL) {
        ESP_LOGE(TAG, "Unable to allocate wake capture buffer");
        goto failed;
    }

    s_sr_handle = recorder_sr_create(&config, &s_sr_iface);
    if (s_sr_handle == NULL || s_sr_iface == NULL) {
        ESP_LOGE(TAG, "Unable to initialize ESP-SR/WakeNet");
        goto failed;
    }
    if (s_sr_iface->base.set_read_cb(s_sr_handle, wake_audio_read, NULL) !=
            ESP_OK ||
        s_sr_iface->set_mn_monitor(s_sr_handle, local_command_monitor, NULL) !=
            ESP_OK) {
        ESP_LOGE(TAG, "Unable to configure ESP-SR callbacks");
        goto failed;
    }

    bool suspend_requested =
        (xEventGroupGetBits(s_events) & WAKE_EVENT_SUSPEND_REQUEST) != 0;
    if (!suspend_requested && wake_capture_open() != ESP_OK) {
        ESP_LOGE(TAG, "Unable to start 16 kHz wake capture");
        goto failed;
    }
    if (s_sr_iface->base.enable(s_sr_handle, true) != ESP_OK) {
        ESP_LOGE(TAG, "Unable to start ESP-SR worker tasks");
        goto failed;
    }
    if (suspend_requested) {
        s_sr_iface->afe_suspend(s_sr_handle, true);
    }

    xEventGroupSetBits(s_events, WAKE_EVENT_READY);
    ESP_LOGI(TAG,
             "MultiNet7 direct commands ready at 16 kHz; say 'Hi Lexin' "
             "for Home Assistant, or directly set a 1-60 minute timer");

    while (true) {
        EventBits_t bits = xEventGroupGetBits(s_events);
        if ((bits & WAKE_EVENT_SUSPEND_REQUEST) != 0) {
            portENTER_CRITICAL(&s_command_lock);
            s_pending_timer_minutes = 0;
            portEXIT_CRITICAL(&s_command_lock);
            xEventGroupClearBits(
                s_events, WAKE_EVENT_TRIGGERED | WAKE_EVENT_TIMER_COMMAND);
            suspend_listener();
            wait_for_resume();
            if (resume_listener() != ESP_OK) {
                ESP_LOGE(TAG, "Unable to resume wake-word capture");
                goto failed;
            }
            continue;
        }

        bits = xEventGroupWaitBits(
            s_events,
            WAKE_EVENT_SUSPEND_REQUEST | WAKE_EVENT_TRIGGERED |
                WAKE_EVENT_TIMER_COMMAND,
            pdFALSE, pdFALSE, portMAX_DELAY);
        if ((bits & WAKE_EVENT_SUSPEND_REQUEST) != 0) {
            continue;
        }
        if ((bits & WAKE_EVENT_TRIGGERED) != 0) {
            xEventGroupClearBits(
                s_events, WAKE_EVENT_TRIGGERED | WAKE_EVENT_TIMER_COMMAND);
            suspend_listener();
            home_screen_wake_display();
            play_wake_prompt();

            /* Keep local recognition paused while the voice turn owns I2S0. */
            xEventGroupSetBits(
                s_events, WAKE_EVENT_SUSPEND_REQUEST | WAKE_EVENT_PAUSED);
            esp_err_t voice_result =
                conversation_screen_open_and_start_recording();
            if (voice_result != ESP_OK) {
                wake_word_resume();
            }
            wait_for_resume();

            xEventGroupClearBits(
                s_events, WAKE_EVENT_TRIGGERED | WAKE_EVENT_TIMER_COMMAND);
            if (resume_listener() != ESP_OK) {
                ESP_LOGE(TAG, "Unable to rearm local speech recognition");
                goto failed;
            }
            ESP_LOGI(TAG, "MultiNet7 direct commands rearmed");
            continue;
        }

        if ((bits & WAKE_EVENT_TIMER_COMMAND) == 0) {
            continue;
        }

        uint32_t minutes;
        portENTER_CRITICAL(&s_command_lock);
        minutes = s_pending_timer_minutes;
        s_pending_timer_minutes = 0;
        portEXIT_CRITICAL(&s_command_lock);
        xEventGroupClearBits(
            s_events, WAKE_EVENT_TRIGGERED | WAKE_EVENT_TIMER_COMMAND);

        suspend_listener();
        esp_err_t timer_result = timer_screen_start_minutes(minutes);
        if (timer_result == ESP_OK) {
            play_wake_prompt();
        } else {
            ESP_LOGE(TAG, "Unable to start voice timer: %s",
                     esp_err_to_name(timer_result));
        }
        if (resume_listener() != ESP_OK) {
            ESP_LOGE(TAG, "Unable to rearm local speech recognition");
            goto failed;
        }
        ESP_LOGI(TAG, "MultiNet7 direct commands rearmed");
    }

failed:
    wake_capture_close();
    if (s_sr_handle != NULL) {
        /* Let recorder_sr's blocked feed/fetch tasks drain and exit cleanly. */
        s_shutting_down = true;
        recorder_sr_destroy(s_sr_handle);
        s_sr_handle = NULL;
        s_sr_iface = NULL;
        s_shutting_down = false;
    }
    if (s_i2s_samples != NULL) {
        heap_caps_free(s_i2s_samples);
        s_i2s_samples = NULL;
    }
    xEventGroupClearBits(s_events, WAKE_EVENT_READY | WAKE_EVENT_PAUSED |
                                       WAKE_EVENT_TIMER_COMMAND);
    xEventGroupSetBits(s_events, WAKE_EVENT_FAILED);
    vTaskDelete(NULL);
}

esp_err_t wake_word_start(void)
{
    portENTER_CRITICAL(&s_start_lock);
    if (s_started) {
        portEXIT_CRITICAL(&s_start_lock);
        return ESP_OK;
    }
    s_started = true;
    portEXIT_CRITICAL(&s_start_lock);

    s_events = xEventGroupCreate();
    s_capture_mutex = xSemaphoreCreateMutex();
    if (s_events == NULL || s_capture_mutex == NULL) {
        if (s_events != NULL) {
            vEventGroupDelete(s_events);
            s_events = NULL;
        }
        if (s_capture_mutex != NULL) {
            vSemaphoreDelete(s_capture_mutex);
            s_capture_mutex = NULL;
        }
        portENTER_CRITICAL(&s_start_lock);
        s_started = false;
        portEXIT_CRITICAL(&s_start_lock);
        return ESP_ERR_NO_MEM;
    }

    if (xTaskCreate(wake_manager_task, "wake_manager",
                    WAKE_MANAGER_STACK_SIZE, NULL, WAKE_MANAGER_PRIORITY,
                    NULL) != pdPASS) {
        vEventGroupDelete(s_events);
        vSemaphoreDelete(s_capture_mutex);
        s_events = NULL;
        s_capture_mutex = NULL;
        portENTER_CRITICAL(&s_start_lock);
        s_started = false;
        portEXIT_CRITICAL(&s_start_lock);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t wake_word_suspend(uint32_t timeout_ms)
{
    EventGroupHandle_t events = s_events;
    if (events == NULL) {
        return ESP_OK;
    }

    EventBits_t current = xEventGroupGetBits(events);
    if ((current & WAKE_EVENT_FAILED) != 0) {
        return ESP_OK;
    }
    xEventGroupClearBits(events, WAKE_EVENT_RESUME);
    xEventGroupSetBits(events, WAKE_EVENT_SUSPEND_REQUEST);
    EventBits_t bits = xEventGroupWaitBits(
        events, WAKE_EVENT_PAUSED | WAKE_EVENT_FAILED,
        pdFALSE, pdFALSE, pdMS_TO_TICKS(timeout_ms));
    if ((bits & WAKE_EVENT_FAILED) != 0) {
        xEventGroupClearBits(events, WAKE_EVENT_SUSPEND_REQUEST);
        return ESP_OK;
    }
    if ((bits & WAKE_EVENT_PAUSED) == 0) {
        ESP_LOGE(TAG, "Timed out while releasing wake-word audio resources");
        xEventGroupClearBits(events, WAKE_EVENT_SUSPEND_REQUEST);
        xEventGroupSetBits(events, WAKE_EVENT_RESUME);
        return ESP_ERR_TIMEOUT;
    }
    return ESP_OK;
}

void wake_word_resume(void)
{
    EventGroupHandle_t events = s_events;
    if (events == NULL) {
        return;
    }
    xEventGroupClearBits(events, WAKE_EVENT_SUSPEND_REQUEST);
    xEventGroupSetBits(events, WAKE_EVENT_RESUME);
}

#include "VoiceStream.h"

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "AudioPipeline.h"
#include "DeviceSettings.h"
#include "ServiceDiscovery.h"
#include "TimerScreen.h"
#include "WakeWord.h"
#include "WifiConfig.h"
#include "esp_heap_caps.h"
#include "esp_g711.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_vad.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "netinet/tcp.h"

#define VOICE_FRAME_BYTES 160
#define VOICE_TASK_STACK_SIZE 12288
#define VOICE_TASK_PRIORITY 6
#define CONNECT_TIMEOUT_SECONDS 3
#define RESPONSE_TIMEOUT_SECONDS 120
#define MAX_RECORDING_SECONDS 30
#define SILENCE_TIMEOUT_SECONDS 3
#define VAD_SAMPLE_RATE_HZ 8000
#define VAD_FRAME_MS 20
#define VAD_FRAME_SAMPLES ((VAD_SAMPLE_RATE_HZ * VAD_FRAME_MS) / 1000)
#define VOICE_TEXT_BYTES 2048
#define MAX_RESPONSE_FRAME_BYTES (64 * 1024)

#if VOICE_FRAME_BYTES != VAD_FRAME_SAMPLES
#error "VOICE_FRAME_BYTES must contain one 20 ms G.711A frame"
#endif

static const char *TAG = "VOICE_STREAM";

static portMUX_TYPE s_state_lock = portMUX_INITIALIZER_UNLOCKED;
static volatile voice_stream_state_t s_state = VOICE_STREAM_STATE_IDLE;
static volatile bool s_task_active;
static volatile bool s_finish_requested;
static volatile bool s_cancel_requested;
static volatile int s_active_socket = -1;

static SemaphoreHandle_t s_text_mutex;
static char s_user_text[VOICE_TEXT_BYTES];
static char s_assistant_text[VOICE_TEXT_BYTES];
static volatile uint32_t s_text_revision;

static void set_state(voice_stream_state_t state)
{
    s_state = state;
}

static void set_text(char *destination, const char *text)
{
    if (s_text_mutex != NULL &&
        xSemaphoreTake(s_text_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        strlcpy(destination, text != NULL ? text : "", VOICE_TEXT_BYTES);
        s_text_revision++;
        xSemaphoreGive(s_text_mutex);
    }
}

static void clear_conversation(void)
{
    if (s_text_mutex != NULL &&
        xSemaphoreTake(s_text_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        s_user_text[0] = '\0';
        s_assistant_text[0] = '\0';
        s_text_revision++;
        xSemaphoreGive(s_text_mutex);
    }
}

static int connect_with_timeout(const char *server_ip, uint16_t server_port)
{
    int socket_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    if (socket_fd < 0) {
        ESP_LOGE(TAG, "Unable to create socket: errno %d", errno);
        return -1;
    }

    struct sockaddr_in destination = {
        .sin_family = AF_INET,
        .sin_port = htons(server_port),
    };
    if (inet_pton(AF_INET, server_ip, &destination.sin_addr) != 1) {
        close(socket_fd);
        return -1;
    }

    int original_flags = fcntl(socket_fd, F_GETFL, 0);
    if (original_flags < 0 ||
        fcntl(socket_fd, F_SETFL, original_flags | O_NONBLOCK) < 0) {
        close(socket_fd);
        return -1;
    }

    int result = connect(socket_fd, (struct sockaddr *)&destination,
                         sizeof(destination));
    if (result < 0 && errno != EINPROGRESS) {
        close(socket_fd);
        return -1;
    }

    if (result < 0) {
        fd_set write_set;
        FD_ZERO(&write_set);
        FD_SET(socket_fd, &write_set);
        struct timeval timeout = {
            .tv_sec = CONNECT_TIMEOUT_SECONDS,
            .tv_usec = 0,
        };
        result = select(socket_fd + 1, NULL, &write_set, NULL, &timeout);
        if (result <= 0) {
            close(socket_fd);
            return -1;
        }

        int socket_error = 0;
        socklen_t error_length = sizeof(socket_error);
        if (getsockopt(socket_fd, SOL_SOCKET, SO_ERROR, &socket_error,
                       &error_length) < 0 || socket_error != 0) {
            close(socket_fd);
            return -1;
        }
    }

    if (fcntl(socket_fd, F_SETFL, original_flags) < 0) {
        close(socket_fd);
        return -1;
    }

    const int enabled = 1;
    struct timeval io_timeout = {
        .tv_sec = 1,
        .tv_usec = 0,
    };
    setsockopt(socket_fd, IPPROTO_TCP, TCP_NODELAY, &enabled,
               sizeof(enabled));
    setsockopt(socket_fd, SOL_SOCKET, SO_KEEPALIVE, &enabled,
               sizeof(enabled));
    setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO, &io_timeout,
               sizeof(io_timeout));
    setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &io_timeout,
               sizeof(io_timeout));
    return socket_fd;
}

static bool send_all(int socket_fd, const uint8_t *data, size_t length)
{
    size_t sent_total = 0;
    while (sent_total < length && !s_cancel_requested) {
        int sent = send(socket_fd, data + sent_total, length - sent_total, 0);
        if (sent > 0) {
            sent_total += (size_t)sent;
        } else if (sent < 0 && (errno == EINTR || errno == EAGAIN ||
                               errno == EWOULDBLOCK)) {
            continue;
        } else {
            return false;
        }
    }
    return sent_total == length;
}

static bool receive_exact(int socket_fd, uint8_t *data, size_t length)
{
    size_t received_total = 0;
    TickType_t deadline = xTaskGetTickCount() +
                          pdMS_TO_TICKS(RESPONSE_TIMEOUT_SECONDS * 1000);
    while (received_total < length && !s_cancel_requested) {
        int received = recv(socket_fd, data + received_total,
                            length - received_total, 0);
        if (received > 0) {
            received_total += (size_t)received;
            continue;
        }
        if (received == 0) {
            return false;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            if ((int32_t)(xTaskGetTickCount() - deadline) >= 0) {
                return false;
            }
            continue;
        }
        return false;
    }
    return received_total == length;
}

static bool discard_payload(int socket_fd, uint32_t length)
{
    uint8_t scratch[256];
    while (length > 0) {
        size_t part = length < sizeof(scratch) ? length : sizeof(scratch);
        if (!receive_exact(socket_fd, scratch, part)) {
            return false;
        }
        length -= part;
    }
    return true;
}

static bool feed_playback(player_pipeline_handle_t player,
                          uint8_t pending_frame[VOICE_FRAME_BYTES],
                          size_t *pending_length,
                          const uint8_t *data, size_t length)
{
    while (length > 0) {
        size_t available = VOICE_FRAME_BYTES - *pending_length;
        size_t copy_length = length < available ? length : available;
        memcpy(pending_frame + *pending_length, data, copy_length);
        *pending_length += copy_length;
        data += copy_length;
        length -= copy_length;

        if (*pending_length == VOICE_FRAME_BYTES) {
            if (player_pipeline_write(player, (char *)pending_frame,
                                      VOICE_FRAME_BYTES) != 0) {
                return false;
            }
            *pending_length = 0;
        }
    }
    return true;
}

static void close_active_socket(int socket_fd)
{
    if (socket_fd >= 0) {
        shutdown(socket_fd, SHUT_RDWR);
        close(socket_fd);
    }
    s_active_socket = -1;
}

static bool receive_server_response(int socket_fd,
                                    player_pipeline_handle_t *player_out)
{
    uint8_t pending_audio[VOICE_FRAME_BYTES];
    size_t pending_audio_length = 0;
    bool done = false;

    while (!s_cancel_requested && !done) {
        uint8_t header[8];
        if (!receive_exact(socket_fd, header, sizeof(header))) {
            set_text(s_assistant_text, "Server closed the response early.");
            set_state(VOICE_STREAM_STATE_PROTOCOL_ERROR);
            return false;
        }

        uint32_t network_length;
        memcpy(&network_length, header + 4, sizeof(network_length));
        uint32_t payload_length = ntohl(network_length);
        if (payload_length > MAX_RESPONSE_FRAME_BYTES) {
            set_text(s_assistant_text, "Server response frame is too large.");
            set_state(VOICE_STREAM_STATE_PROTOCOL_ERROR);
            return false;
        }

        if (memcmp(header, "DONE", 4) == 0) {
            if (!discard_payload(socket_fd, payload_length)) {
                return false;
            }
            done = true;
            continue;
        }

        if (memcmp(header, "AUDO", 4) == 0) {
            if (*player_out == NULL) {
                *player_out = player_pipeline_open();
                if (*player_out == NULL) {
                    set_text(s_assistant_text, "Unable to start speaker.");
                    set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
                    return false;
                }
                player_pipeline_run(*player_out);
            }
            set_state(VOICE_STREAM_STATE_PLAYING);
            uint8_t audio_chunk[VOICE_FRAME_BYTES * 4];
            uint32_t remaining = payload_length;
            while (remaining > 0) {
                size_t part = remaining < sizeof(audio_chunk)
                                  ? remaining
                                  : sizeof(audio_chunk);
                if (!receive_exact(socket_fd, audio_chunk, part) ||
                    !feed_playback(*player_out, pending_audio,
                                   &pending_audio_length, audio_chunk, part)) {
                    set_text(s_assistant_text, "Audio playback failed.");
                    set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
                    return false;
                }
                remaining -= part;
            }
            continue;
        }

        if (memcmp(header, "USER", 4) == 0 ||
            memcmp(header, "TEXT", 4) == 0 ||
            memcmp(header, "ERRO", 4) == 0) {
            if (payload_length >= VOICE_TEXT_BYTES) {
                set_text(s_assistant_text, "Server text is too long.");
                set_state(VOICE_STREAM_STATE_PROTOCOL_ERROR);
                return false;
            }
            char text[VOICE_TEXT_BYTES];
            if (!receive_exact(socket_fd, (uint8_t *)text, payload_length)) {
                return false;
            }
            text[payload_length] = '\0';
            if (memcmp(header, "USER", 4) == 0) {
                set_text(s_user_text, text);
            } else {
                set_text(s_assistant_text, text);
                if (memcmp(header, "ERRO", 4) == 0) {
                    set_state(VOICE_STREAM_STATE_PROTOCOL_ERROR);
                }
            }
            continue;
        }

        ESP_LOGW(TAG, "Ignoring unknown response frame %.4s", header);
        if (!discard_payload(socket_fd, payload_length)) {
            return false;
        }
    }

    if (*player_out != NULL && pending_audio_length > 0) {
        memset(pending_audio + pending_audio_length, 0xD5,
               VOICE_FRAME_BYTES - pending_audio_length);
        if (player_pipeline_write(*player_out, (char *)pending_audio,
                                  VOICE_FRAME_BYTES) != 0) {
            return false;
        }
    }
    return done;
}

static void voice_stream_task(void *argument)
{
    (void)argument;
    int socket_fd = -1;
    recorder_pipeline_handle_t recorder = NULL;
    player_pipeline_handle_t player = NULL;
    vad_handle_t vad = NULL;
    bool completed = false;
    bool speech_detected = false;
    TickType_t last_speech_tick = 0;
    char server_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES];
    uint16_t server_port = 0;
    int16_t vad_pcm[VAD_FRAME_SAMPLES];

    uint8_t *capture_buffer = heap_caps_malloc(VOICE_FRAME_BYTES,
                                               MALLOC_CAP_SPIRAM |
                                                   MALLOC_CAP_8BIT);
    if (capture_buffer == NULL) {
        set_text(s_assistant_text, "Not enough memory for microphone audio.");
        set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
        goto task_finished;
    }

    if (!wifi_config_is_connected()) {
        set_text(s_assistant_text, "Wi-Fi is not connected.");
        set_state(VOICE_STREAM_STATE_WAITING_FOR_WIFI);
        goto task_finished;
    }

    service_discovery_snapshot_t discovery;
    service_discovery_get_snapshot(&discovery);
    device_settings_get_voice_server(server_ip, sizeof(server_ip),
                                     &server_port);
    if (discovery.state == SERVICE_DISCOVERY_SCANNING) {
        set_text(s_assistant_text, "Discovering voice server...");
        service_discovery_wait_for_voice_server(13000);
    } else if (server_ip[0] == '\0') {
        set_text(s_assistant_text, "Discovering voice server...");
        service_discovery_start();
        service_discovery_wait_for_voice_server(13000);
    }
    if (s_cancel_requested) {
        goto task_finished;
    }
    device_settings_get_voice_server(server_ip, sizeof(server_ip),
                                     &server_port);
    if (server_ip[0] == '\0') {
        set_text(s_assistant_text,
                 "No smart-home voice server was found on this network.");
        set_state(VOICE_STREAM_STATE_SERVER_UNAVAILABLE);
        goto task_finished;
    }

    set_state(VOICE_STREAM_STATE_CONNECTING);
    socket_fd = connect_with_timeout(server_ip, server_port);
    if (socket_fd < 0) {
        ESP_LOGW(TAG, "Voice server %s:%u is unavailable", server_ip,
                 (unsigned)server_port);
        set_text(s_assistant_text, "Refreshing service discovery...");
        service_discovery_start();
        service_discovery_wait_for_voice_server(13000);
        if (s_cancel_requested) {
            goto task_finished;
        }
        device_settings_get_voice_server(server_ip, sizeof(server_ip),
                                         &server_port);
        socket_fd = connect_with_timeout(server_ip, server_port);
        if (socket_fd < 0) {
            set_text(s_assistant_text, "Voice server is offline.");
            set_state(VOICE_STREAM_STATE_SERVER_UNAVAILABLE);
            goto task_finished;
        }
    }
    s_active_socket = socket_fd;

    uint8_t mac[6] = {0};
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    char handshake[128];
    int handshake_length = snprintf(
        handshake, sizeof(handshake),
        "EVS2 device_id=%02x%02x%02x%02x%02x%02x codec=G711A rate=8000 channels=1 frame_ms=20\n",
        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    if (handshake_length <= 0 || handshake_length >= sizeof(handshake) ||
        !send_all(socket_fd, (const uint8_t *)handshake,
                  (size_t)handshake_length)) {
        set_text(s_assistant_text, "Unable to initialize voice connection.");
        set_state(VOICE_STREAM_STATE_SERVER_UNAVAILABLE);
        goto task_finished;
    }

    recorder = recorder_pipeline_open();
    if (recorder == NULL) {
        set_text(s_assistant_text, "Unable to start microphone.");
        set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
        goto task_finished;
    }
    recorder_pipeline_run(recorder);
    set_state(VOICE_STREAM_STATE_RECORDING);
    ESP_LOGI(TAG, "Recording G.711A for %s:%u", server_ip,
             (unsigned)server_port);

    vad = vad_create(VAD_MODE_2);
    if (vad == NULL) {
        ESP_LOGW(TAG, "Unable to initialize VAD; automatic silence stop is disabled");
    }

    TickType_t recording_started = xTaskGetTickCount();
    while (!s_cancel_requested && !s_finish_requested) {
        int captured = recorder_pipeline_read(recorder, (char *)capture_buffer,
                                              VOICE_FRAME_BYTES);
        if (captured <= 0 ||
            !send_all(socket_fd, capture_buffer, (size_t)captured)) {
            set_text(s_assistant_text, "Voice connection was lost.");
            set_state(VOICE_STREAM_STATE_SERVER_UNAVAILABLE);
            goto task_finished;
        }

        TickType_t now = xTaskGetTickCount();
        if (vad != NULL && captured == VAD_FRAME_SAMPLES) {
            for (int i = 0; i < captured; ++i) {
                vad_pcm[i] = esp_g711a_decode(capture_buffer[i]);
            }

            if (vad_process(vad, vad_pcm, VAD_SAMPLE_RATE_HZ,
                            VAD_FRAME_MS) == VAD_SPEECH) {
                if (!speech_detected) {
                    ESP_LOGI(TAG, "Speech detected; waiting for %d seconds of silence",
                             SILENCE_TIMEOUT_SECONDS);
                }
                speech_detected = true;
                last_speech_tick = now;
            } else if (speech_detected &&
                       (now - last_speech_tick) >=
                           pdMS_TO_TICKS(SILENCE_TIMEOUT_SECONDS * 1000)) {
                ESP_LOGI(TAG, "Silence timeout reached; finishing recording");
                s_finish_requested = true;
                set_state(VOICE_STREAM_STATE_FINISHING_RECORDING);
            }
        }

        if ((now - recording_started) >=
            pdMS_TO_TICKS(MAX_RECORDING_SECONDS * 1000)) {
            s_finish_requested = true;
        }
    }

    if (s_cancel_requested) {
        goto task_finished;
    }

    set_state(VOICE_STREAM_STATE_FINISHING_RECORDING);
    recorder_pipeline_close(recorder);
    recorder = NULL;

    if (shutdown(socket_fd, SHUT_WR) != 0) {
        set_text(s_assistant_text, "Unable to finish recording upload.");
        set_state(VOICE_STREAM_STATE_SERVER_UNAVAILABLE);
        goto task_finished;
    }

    set_state(VOICE_STREAM_STATE_WAITING_RESPONSE);
    completed = receive_server_response(socket_fd, &player);
    if (completed && player != NULL) {
        player_pipeline_finish(player, 60000);
    }

task_finished:
    if (vad != NULL) {
        vad_destroy(vad);
    }
    if (recorder != NULL) {
        recorder_pipeline_close(recorder);
    }
    if (player != NULL) {
        player_pipeline_close(player);
    }
    close_active_socket(socket_fd);
    if (capture_buffer != NULL) {
        heap_caps_free(capture_buffer);
    }
    wake_word_resume();

    portENTER_CRITICAL(&s_state_lock);
    s_task_active = false;
    portEXIT_CRITICAL(&s_state_lock);

    if (s_cancel_requested || completed) {
        set_state(VOICE_STREAM_STATE_IDLE);
    }
    ESP_LOGI(TAG, "Voice turn finished (completed=%d)", completed);
    vTaskDelete(NULL);
}

esp_err_t voice_stream_start_recording(void)
{
    if (s_text_mutex == NULL) {
        s_text_mutex = xSemaphoreCreateMutex();
        if (s_text_mutex == NULL) {
            return ESP_ERR_NO_MEM;
        }
    }

    if (timer_screen_alarm_is_active()) {
        clear_conversation();
        set_text(s_assistant_text,
                 "The timer alarm is playing. Please try again shortly.");
        set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
        return ESP_ERR_INVALID_STATE;
    }

    portENTER_CRITICAL(&s_state_lock);
    if (s_task_active) {
        portEXIT_CRITICAL(&s_state_lock);
        return ESP_ERR_INVALID_STATE;
    }
    s_task_active = true;
    s_finish_requested = false;
    s_cancel_requested = false;
    portEXIT_CRITICAL(&s_state_lock);

    esp_err_t wake_result = wake_word_suspend(3000);
    if (wake_result != ESP_OK) {
        portENTER_CRITICAL(&s_state_lock);
        s_task_active = false;
        portEXIT_CRITICAL(&s_state_lock);
        set_text(s_assistant_text, "Unable to release the wake-word microphone.");
        set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
        return wake_result;
    }

    clear_conversation();
    set_state(wifi_config_is_connected()
                  ? VOICE_STREAM_STATE_CONNECTING
                  : VOICE_STREAM_STATE_WAITING_FOR_WIFI);
    if (xTaskCreate(voice_stream_task, "voice_turn", VOICE_TASK_STACK_SIZE,
                    NULL, VOICE_TASK_PRIORITY, NULL) != pdPASS) {
        portENTER_CRITICAL(&s_state_lock);
        s_task_active = false;
        portEXIT_CRITICAL(&s_state_lock);
        set_text(s_assistant_text, "Unable to create voice task.");
        set_state(VOICE_STREAM_STATE_AUDIO_ERROR);
        wake_word_resume();
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

void voice_stream_finish_recording(void)
{
    if (s_task_active && s_state == VOICE_STREAM_STATE_RECORDING) {
        s_finish_requested = true;
        set_state(VOICE_STREAM_STATE_FINISHING_RECORDING);
    }
}

void voice_stream_cancel(void)
{
    if (!s_task_active) {
        set_state(VOICE_STREAM_STATE_IDLE);
        return;
    }
    s_cancel_requested = true;
    set_state(VOICE_STREAM_STATE_STOPPING);
    int socket_fd = s_active_socket;
    if (socket_fd >= 0) {
        shutdown(socket_fd, SHUT_RDWR);
    }
}

bool voice_stream_is_active(void)
{
    return s_task_active;
}

bool voice_stream_is_recording(void)
{
    return s_task_active && s_state == VOICE_STREAM_STATE_RECORDING;
}

voice_stream_state_t voice_stream_get_state(void)
{
    return s_state;
}

uint32_t voice_stream_get_text_revision(void)
{
    return s_text_revision;
}

static void copy_text(const char *source, char *destination, size_t size)
{
    if (destination == NULL || size == 0) {
        return;
    }
    destination[0] = '\0';
    if (s_text_mutex != NULL &&
        xSemaphoreTake(s_text_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        strlcpy(destination, source, size);
        xSemaphoreGive(s_text_mutex);
    }
}

void voice_stream_copy_user_text(char *destination, size_t size)
{
    copy_text(s_user_text, destination, size);
}

void voice_stream_copy_assistant_text(char *destination, size_t size)
{
    copy_text(s_assistant_text, destination, size);
}

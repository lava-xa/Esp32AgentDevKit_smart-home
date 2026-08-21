#include "DeviceSettings.h"

#include <stdint.h>
#include <string.h>

#include "audio_hal.h"
#include "aw9523.h"
#include "board.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "qmsd_board.h"

#define DEFAULT_VOLUME 90
#define DEFAULT_BRIGHTNESS 50
#define MIN_BRIGHTNESS 10
#define SETTINGS_NVS_NAMESPACE "device_cfg"
#define VOICE_IP_NVS_KEY "voice_ip"

static const char *TAG = "DEVICE_SETTINGS";
static int s_volume = DEFAULT_VOLUME;
static int s_brightness = DEFAULT_BRIGHTNESS;
static bool s_display_dimmed;
static char s_voice_server_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES] =
    "";
static portMUX_TYPE s_settings_lock = portMUX_INITIALIZER_UNLOCKED;

static int clamp(int value, int minimum, int maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

void device_settings_set_volume(int value)
{
    value = clamp(value, 0, 100);
    audio_board_handle_t board = audio_board_get_handle();
    if (board == NULL || board->audio_hal == NULL) {
        ESP_LOGW(TAG, "Audio codec is not ready");
        return;
    }

    esp_err_t result = audio_hal_set_volume(board->audio_hal, value);
    if (result == ESP_OK) {
        s_volume = value;
    } else {
        ESP_LOGW(TAG, "Unable to set volume: %s", esp_err_to_name(result));
    }
}

static void apply_display_brightness(int value)
{
    uint8_t duty = (uint8_t)((value * 255 + 50) / 100);

    aw9523_led_set_duty(LCD_BL_0_PIN >> 4, LCD_BL_0_PIN & 0x0f, duty);
    aw9523_led_set_duty(LCD_BL_1_PIN >> 4, LCD_BL_1_PIN & 0x0f, duty);
    aw9523_led_set_duty(LCD_BL_2_PIN >> 4, LCD_BL_2_PIN & 0x0f, duty);
    aw9523_led_set_duty(LCD_BL_3_PIN >> 4, LCD_BL_3_PIN & 0x0f, duty);
    aw9523_led_set_duty(LCD_BL_4_PIN >> 4, LCD_BL_4_PIN & 0x0f, duty);
    aw9523_led_set_duty(LCD_BL_5_PIN >> 4, LCD_BL_5_PIN & 0x0f, duty);
}

void device_settings_set_brightness(int value)
{
    value = clamp(value, MIN_BRIGHTNESS, 100);
    s_brightness = value;
    apply_display_brightness(s_display_dimmed ? MIN_BRIGHTNESS : value);
}

void device_settings_set_display_dimmed(bool dimmed)
{
    if (s_display_dimmed == dimmed) {
        return;
    }

    s_display_dimmed = dimmed;
    int brightness = dimmed ? MIN_BRIGHTNESS : s_brightness;
    apply_display_brightness(brightness);
    ESP_LOGI(TAG, "Display brightness %s at %d%%",
             dimmed ? "dimmed" : "restored", brightness);
}

int device_settings_get_volume(void)
{
    return s_volume;
}

int device_settings_get_brightness(void)
{
    return s_brightness;
}

static bool service_ip_is_valid(const char *ip_address, size_t capacity)
{
    struct in_addr parsed_address;
    return ip_address != NULL && strnlen(ip_address, capacity) < capacity &&
           inet_pton(AF_INET, ip_address, &parsed_address) == 1 &&
           parsed_address.s_addr != INADDR_ANY;
}

esp_err_t device_settings_set_discovered_voice_server(
    const char *voice_server_ip)
{
    if (!service_ip_is_valid(voice_server_ip,
                             DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES)) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle;
    esp_err_t result = nvs_open(SETTINGS_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Unable to open voice settings: %s",
                 esp_err_to_name(result));
        return result;
    }

    result = nvs_set_str(handle, VOICE_IP_NVS_KEY, voice_server_ip);
    if (result == ESP_OK) {
        result = nvs_commit(handle);
    }
    nvs_close(handle);
    if (result != ESP_OK) {
        ESP_LOGE(TAG, "Unable to save voice settings: %s",
                 esp_err_to_name(result));
        return result;
    }

    portENTER_CRITICAL(&s_settings_lock);
    strlcpy(s_voice_server_ip, voice_server_ip, sizeof(s_voice_server_ip));
    portEXIT_CRITICAL(&s_settings_lock);
    ESP_LOGI(TAG, "Discovered voice server saved: %s:%u", voice_server_ip,
             DEVICE_SETTINGS_DEFAULT_VOICE_SERVER_PORT);
    return ESP_OK;
}

void device_settings_get_voice_server(char *ip_address, size_t ip_address_size,
                                      uint16_t *port)
{
    portENTER_CRITICAL(&s_settings_lock);
    if (ip_address != NULL && ip_address_size > 0) {
        strlcpy(ip_address, s_voice_server_ip, ip_address_size);
    }
    if (port != NULL) {
        *port = DEVICE_SETTINGS_DEFAULT_VOICE_SERVER_PORT;
    }
    portEXIT_CRITICAL(&s_settings_lock);
}

static void load_voice_server(void)
{
    nvs_handle_t handle;
    esp_err_t result = nvs_open(SETTINGS_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGI(TAG, "No discovered service endpoints saved yet");
        return;
    }
    if (result != ESP_OK) {
        ESP_LOGW(TAG, "Unable to load voice settings: %s",
                 esp_err_to_name(result));
        return;
    }

    char stored_ip[DEVICE_SETTINGS_VOICE_SERVER_IP_BYTES] = {0};
    size_t stored_ip_size = sizeof(stored_ip);
    esp_err_t ip_result = nvs_get_str(handle, VOICE_IP_NVS_KEY, stored_ip,
                                      &stored_ip_size);
    nvs_close(handle);

    if (ip_result == ESP_OK &&
        service_ip_is_valid(stored_ip, sizeof(stored_ip))) {
        portENTER_CRITICAL(&s_settings_lock);
        strlcpy(s_voice_server_ip, stored_ip, sizeof(s_voice_server_ip));
        portEXIT_CRITICAL(&s_settings_lock);
        ESP_LOGI(TAG, "Loaded discovered voice server %s:%u", stored_ip,
                 DEVICE_SETTINGS_DEFAULT_VOICE_SERVER_PORT);
    } else if (ip_result != ESP_ERR_NVS_NOT_FOUND) {
        ESP_LOGW(TAG, "Ignoring invalid saved voice server address");
    }
}

void device_settings_init(void)
{
    load_voice_server();
    device_settings_set_volume(DEFAULT_VOLUME);
    device_settings_set_brightness(DEFAULT_BRIGHTNESS);
}

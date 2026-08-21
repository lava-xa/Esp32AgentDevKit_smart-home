#include "HomeScreen.h"

#include <stdlib.h>
#include <time.h>

#include "DeviceSettings.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_netif_sntp.h"
#include "freertos/FreeRTOS.h"
#include "lvgl.h"
#include "qmsd_gui.h"
#include "ui_code/ui.h"

static const char *TAG = "HOME_SCREEN";
#define DISPLAY_IDLE_TIMEOUT_MS 60000
#define DISPLAY_IDLE_POLL_MS 250

static bool s_sntp_started;
static lv_timer_t *s_clock_timer;
static lv_timer_t *s_display_idle_timer;
static bool s_display_dimmed;
static bool s_use_image_background = true;
static uint32_t s_background_color = 0xDDF4FF;

void home_screen_set_background(bool use_image, lv_color_t color)
{
    s_use_image_background = use_image;
    s_background_color = lv_color_to32(color) & 0x00FFFFFF;
}

void home_screen_apply_background(void)
{
    lv_color_t color = lv_color_hex(s_background_color);
    if (ui_Screen1 != NULL) {
        lv_obj_set_style_bg_color(ui_Screen1, color, 0);
    }
    if (ui_Image1 != NULL) {
        if (s_use_image_background) {
            lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_add_flag(ui_Image1, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

bool home_screen_uses_image_background(void)
{
    return s_use_image_background;
}

lv_color_t home_screen_get_background_color(void)
{
    return lv_color_hex(s_background_color);
}

static void update_clock(lv_timer_t *timer)
{
    (void)timer;
    time_t now;
    struct tm time_info;
    time(&now);
    localtime_r(&now, &time_info);

    if (time_info.tm_year < (2020 - 1900)) {
        if (ui_DateLabel != NULL) {
            lv_label_set_text(ui_DateLabel, "Waiting for network time");
        }
        return;
    }

    char hours[3];
    char minutes[3];
    char date[32];
    strftime(hours, sizeof(hours), "%H", &time_info);
    strftime(minutes, sizeof(minutes), "%M", &time_info);
    strftime(date, sizeof(date), "%Y-%m-%d  %a", &time_info);
    if (ui_HourLabel != NULL) {
        lv_label_set_text(ui_HourLabel, hours);
    }
    if (ui_MinuteLabel != NULL) {
        lv_label_set_text(ui_MinuteLabel, minutes);
    }
    if (ui_DateLabel != NULL) {
        lv_label_set_text(ui_DateLabel, date);
    }
}

static void update_display_idle(lv_timer_t *timer)
{
    (void)timer;
    bool should_dim =
        lv_disp_get_inactive_time(NULL) >= DISPLAY_IDLE_TIMEOUT_MS;
    if (should_dim == s_display_dimmed) {
        return;
    }

    device_settings_set_display_dimmed(should_dim);
    s_display_dimmed = should_dim;
}

void home_screen_init(void)
{
    setenv("TZ", "CST-8", 1);
    tzset();

    if (s_clock_timer == NULL) {
        s_clock_timer = lv_timer_create(update_clock, 1000, NULL);
    }
    if (s_display_idle_timer == NULL) {
        s_display_idle_timer = lv_timer_create(
            update_display_idle, DISPLAY_IDLE_POLL_MS, NULL);
    }
    update_clock(NULL);
}

void home_screen_wake_display(void)
{
    if (qmsd_gui_lock(portMAX_DELAY) != 0) {
        ESP_LOGW(TAG, "Unable to lock GUI while waking display");
        return;
    }
    lv_disp_trig_activity(NULL);
    s_display_dimmed = false;
    qmsd_gui_unlock();

    device_settings_set_display_dimmed(false);
}

void home_screen_set_wifi_connected(bool connected)
{
    if (qmsd_gui_lock(pdMS_TO_TICKS(1000)) != 0) {
        return;
    }
    if (ui_Label1 != NULL) {
        lv_obj_set_style_text_color(ui_Label1,
                                    lv_color_hex(connected ? 0x1677C8 : 0x7395AA),
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (ui_WifiCrossLabel != NULL) {
        if (connected) {
            lv_obj_add_flag(ui_WifiCrossLabel, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(ui_WifiCrossLabel, LV_OBJ_FLAG_HIDDEN);
        }
    }
    qmsd_gui_unlock();
}

void home_screen_network_ready(void)
{
    home_screen_set_wifi_connected(true);

    if (!s_sntp_started) {
        esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
        esp_err_t result = esp_netif_sntp_init(&config);
        if (result == ESP_OK) {
            s_sntp_started = true;
        } else {
            ESP_LOGW(TAG, "SNTP initialization failed: %s", esp_err_to_name(result));
        }
    }
}

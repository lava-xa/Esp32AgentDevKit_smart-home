#include "WifiConfig.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "HomeScreen.h"
#include "ServiceDiscovery.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "qmsd_gui.h"
#include "ui_code/ui.h"

#define WIFI_CONNECTED_BIT BIT0
#define RTC_STARTED_BIT BIT1
#define WIFI_MAX_RETRY 6
#define WIFI_SCAN_MAX_AP 16
#define WIFI_SCAN_OPTIONS_SIZE 896

static const char *TAG = "WIFI_CONFIG";

EventGroupHandle_t s_wifi_event_group;

static esp_netif_t *s_wifi_netif;
static bool s_wifi_initialized;
static bool s_connect_requested;
static unsigned int s_retry_count;
static TaskHandle_t s_scan_update_task;
static char s_scan_ssids[WIFI_SCAN_MAX_AP][sizeof(((wifi_sta_config_t *)0)->ssid) + 1];
static size_t s_scan_count;
static char s_saved_ssid[sizeof(((wifi_sta_config_t *)0)->ssid) + 1];
static char s_saved_password[sizeof(((wifi_sta_config_t *)0)->password) + 1];

static void hide_connection_details_unlocked(bool show_keyboard)
{
    if (ui_WifiDetailsCard != NULL) {
        lv_obj_add_flag(ui_WifiDetailsCard, LV_OBJ_FLAG_HIDDEN);
    }
    if (show_keyboard && ui_Keyboard1 != NULL && ui_WifiPanel != NULL &&
        !lv_obj_has_flag(ui_WifiPanel, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_clear_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    }
}

static void show_connection_details_unlocked(const esp_netif_ip_info_t *ip_info)
{
    if (ip_info == NULL || ui_WifiDetailsCard == NULL ||
        ui_WifiDetailsLabel == NULL) {
        return;
    }

    wifi_ap_record_t ap_info = {0};
    char ssid[sizeof(ap_info.ssid) + 1] = {0};
    int rssi = 0;
    int channel = 0;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
        memcpy(ssid, ap_info.ssid, sizeof(ap_info.ssid));
        rssi = ap_info.rssi;
        channel = ap_info.primary;
    } else {
        snprintf(ssid, sizeof(ssid), "%s", s_saved_ssid[0] != '\0' ? s_saved_ssid : "Unknown");
    }

    lv_label_set_text_fmt(ui_WifiDetailsLabel,
                          "Wi-Fi connected\n"
                          "SSID: %s\n"
                          "IP: " IPSTR "\n"
                          "Gateway: " IPSTR "\n"
                          "Netmask: " IPSTR "\n"
                          "RSSI: %d dBm  CH: %d",
                          ssid,
                          IP2STR(&ip_info->ip),
                          IP2STR(&ip_info->gw),
                          IP2STR(&ip_info->netmask),
                          rssi, channel);
    if (ui_Keyboard1 != NULL) {
        lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    }
    if (ui_TextArea2 != NULL) {
        lv_obj_clear_state(ui_TextArea2, LV_STATE_FOCUSED);
    }
    lv_obj_clear_flag(ui_WifiDetailsCard, LV_OBJ_FLAG_HIDDEN);
}

static void show_connection_details(const esp_netif_ip_info_t *ip_info)
{
    if (qmsd_gui_lock(portMAX_DELAY) != 0) {
        return;
    }
    if (ui_Label5 != NULL) {
        lv_label_set_text(ui_Label5, "CONNECTED");
    }
    show_connection_details_unlocked(ip_info);
    qmsd_gui_unlock();
}

static void update_ui(const char *wifi_status, bool show_main_screen)
{
    if (qmsd_gui_lock(portMAX_DELAY) != 0) {
        return;
    }

    if (wifi_status != NULL && ui_Label5 != NULL) {
        lv_label_set_text(ui_Label5, wifi_status);
    }
    if (wifi_status != NULL && strcmp(wifi_status, "CONNECTED") != 0) {
        hide_connection_details_unlocked(strcmp(wifi_status, "TRY AGAIN") == 0);
    }
    if (show_main_screen && ui_Screen1 != NULL) {
        lv_scr_load_anim(ui_Screen1, LV_SCR_LOAD_ANIM_FADE_ON, 180, 0, false);
    }

    qmsd_gui_unlock();
}

static void connect_if_requested(void)
{
    if (!s_connect_requested) {
        return;
    }

    esp_err_t ret = esp_wifi_connect();
    if (ret != ESP_OK && ret != ESP_ERR_WIFI_CONN) {
        ESP_LOGE(TAG, "esp_wifi_connect failed: %s", esp_err_to_name(ret));
    }
}

static void update_scan_results(void)
{
    uint16_t record_count = 0;
    esp_err_t result = esp_wifi_scan_get_ap_num(&record_count);
    if (result != ESP_OK) {
        ESP_LOGW(TAG, "Unable to read scan count: %s", esp_err_to_name(result));
        return;
    }
    if (record_count > WIFI_SCAN_MAX_AP) {
        record_count = WIFI_SCAN_MAX_AP;
    }

    wifi_ap_record_t *records = calloc(record_count == 0 ? 1 : record_count,
                                       sizeof(wifi_ap_record_t));
    if (records == NULL) {
        return;
    }
    result = esp_wifi_scan_get_ap_records(&record_count, records);
    if (result != ESP_OK) {
        free(records);
        ESP_LOGW(TAG, "Unable to read scan results: %s", esp_err_to_name(result));
        return;
    }

    char options[WIFI_SCAN_OPTIONS_SIZE] = {0};
    size_t options_length = 0;
    size_t preferred_index = 0;
    bool preferred_found = false;
    s_scan_count = 0;
    memset(s_scan_ssids, 0, sizeof(s_scan_ssids));

    for (uint16_t i = 0; i < record_count && s_scan_count < WIFI_SCAN_MAX_AP; ++i) {
        char ssid[sizeof(records[i].ssid) + 1] = {0};
        memcpy(ssid, records[i].ssid, sizeof(records[i].ssid));
        if (ssid[0] == '\0') {
            continue;
        }

        bool duplicate = false;
        for (size_t existing = 0; existing < s_scan_count; ++existing) {
            if (strcmp(s_scan_ssids[existing], ssid) == 0) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            continue;
        }

        memcpy(s_scan_ssids[s_scan_count], ssid, sizeof(s_scan_ssids[s_scan_count]) - 1);
        char display_ssid[sizeof(ssid)];
        memcpy(display_ssid, ssid, sizeof(display_ssid));
        for (size_t c = 0; display_ssid[c] != '\0'; ++c) {
            if (display_ssid[c] == '\n' || display_ssid[c] == '\r') {
                display_ssid[c] = ' ';
            }
        }

        const char *security = records[i].authmode == WIFI_AUTH_OPEN ? "  OPEN" : "";
        int written = snprintf(options + options_length,
                               sizeof(options) - options_length,
                               "%s%s  %d dBm%s",
                               options_length == 0 ? "" : "\n",
                               display_ssid, records[i].rssi, security);
        if (written < 0 || (size_t)written >= sizeof(options) - options_length) {
            break;
        }
        options_length += (size_t)written;

        if (strcmp(ssid, s_saved_ssid) == 0) {
            preferred_index = s_scan_count;
            preferred_found = true;
        }
        ++s_scan_count;
    }
    free(records);

    if (qmsd_gui_lock(pdMS_TO_TICKS(1000)) != 0) {
        return;
    }
    if (ui_WifiDropdown != NULL) {
        lv_dropdown_set_options(ui_WifiDropdown,
                                s_scan_count == 0 ? "No networks found" : options);
        if (preferred_found) {
            lv_dropdown_set_selected(ui_WifiDropdown, preferred_index);
        } else if (ui_TextArea2 != NULL) {
            lv_textarea_set_text(ui_TextArea2, "");
        }
    }
    if (ui_Label3 != NULL) {
        lv_label_set_text_fmt(ui_Label3, "%u network%s found",
                              (unsigned int)s_scan_count,
                              s_scan_count == 1 ? "" : "s");
    }
    qmsd_gui_unlock();
}

static void scan_update_task(void *arg)
{
    (void)arg;
    update_scan_results();
    s_scan_update_task = NULL;
    vTaskDelete(NULL);
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    (void)arg;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        connect_if_requested();
        return;
    }

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = event_data;
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        home_screen_set_wifi_connected(false);

        if (!s_connect_requested) {
            return;
        }

        if (s_retry_count < WIFI_MAX_RETRY) {
            ++s_retry_count;
            ESP_LOGW(TAG, "Wi-Fi disconnected (reason=%d), retry %u/%u",
                     event != NULL ? event->reason : 0,
                     s_retry_count, WIFI_MAX_RETRY);
            update_ui("CONNECTING...", false);
            connect_if_requested();
        } else {
            s_connect_requested = false;
            ESP_LOGW(TAG, "Wi-Fi unavailable; automatic retries stopped");
            update_ui("TRY AGAIN", false);
        }
        return;
    }

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_SCAN_DONE) {
        if (s_scan_update_task == NULL &&
            xTaskCreate(scan_update_task, "wifi_scan_ui", 4096, NULL, 4,
                        &s_scan_update_task) != pdPASS) {
            s_scan_update_task = NULL;
            ESP_LOGE(TAG, "Failed to create Wi-Fi scan result task");
        }
        return;
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = event_data;
        s_retry_count = 0;
        s_connect_requested = true;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);

        ESP_LOGI(TAG, "Connected, IP: " IPSTR, IP2STR(&event->ip_info.ip));
        show_connection_details(&event->ip_info);
        home_screen_network_ready();
        esp_err_t discovery_result = service_discovery_start();
        if (discovery_result != ESP_OK &&
            discovery_result != ESP_ERR_INVALID_STATE) {
            ESP_LOGW(TAG, "Unable to start service discovery: %s",
                     esp_err_to_name(discovery_result));
        }
    }
}

esp_err_t wifi_config_init(void)
{
    if (s_wifi_initialized) {
        return ESP_OK;
    }

    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL) {
        return ESP_ERR_NO_MEM;
    }

    s_wifi_netif = esp_netif_create_default_wifi_sta();
    if (s_wifi_netif == NULL) {
        return ESP_FAIL;
    }

    wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_wifi_init(&init_config);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                     wifi_event_handler, NULL);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                     wifi_event_handler, NULL);
    if (ret != ESP_OK) {
        return ret;
    }

    ret = esp_wifi_set_storage(WIFI_STORAGE_FLASH);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) {
        return ret;
    }

    wifi_config_t saved_config = {0};
    if (esp_wifi_get_config(WIFI_IF_STA, &saved_config) == ESP_OK &&
        saved_config.sta.ssid[0] != '\0') {
        s_connect_requested = true;
        ESP_LOGI(TAG, "Connecting with saved Wi-Fi configuration");
    } else {
        ESP_LOGI(TAG, "No saved Wi-Fi configuration; waiting for user input");
        home_screen_set_wifi_connected(false);
    }

    s_wifi_initialized = true;
    return esp_wifi_start();
}

esp_err_t wifi_config_connect(const char *ssid, const char *password)
{
    if (!s_wifi_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    if (ssid == NULL || password == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const size_t ssid_length = strnlen(ssid, sizeof(((wifi_sta_config_t *)0)->ssid) + 1);
    const size_t password_length = strnlen(password, sizeof(((wifi_sta_config_t *)0)->password) + 1);
    if (ssid_length == 0 || ssid_length > sizeof(((wifi_sta_config_t *)0)->ssid) ||
        password_length > sizeof(((wifi_sta_config_t *)0)->password)) {
        return ESP_ERR_INVALID_ARG;
    }

    wifi_config_t config = {0};
    memcpy(config.sta.ssid, ssid, ssid_length);
    memcpy(config.sta.password, password, password_length);
    config.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    config.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    config.sta.threshold.authmode = password_length == 0 ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    config.sta.pmf_cfg.capable = true;
    config.sta.pmf_cfg.required = false;

    s_connect_requested = false;
    xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    esp_wifi_disconnect();

    esp_err_t ret = esp_wifi_set_config(WIFI_IF_STA, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to save Wi-Fi configuration: %s", esp_err_to_name(ret));
        return ret;
    }

    memset(s_saved_ssid, 0, sizeof(s_saved_ssid));
    memset(s_saved_password, 0, sizeof(s_saved_password));
    memcpy(s_saved_ssid, ssid, ssid_length);
    memcpy(s_saved_password, password, password_length);

    s_retry_count = 0;
    s_connect_requested = true;
    ESP_LOGI(TAG, "Connecting to SSID: %s", ssid);

    ret = esp_wifi_connect();
    if (ret == ESP_ERR_WIFI_CONN) {
        return ESP_OK;
    }
    return ret;
}

esp_err_t wifi_config_scan(void)
{
    if (!s_wifi_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    s_scan_count = 0;
    memset(s_scan_ssids, 0, sizeof(s_scan_ssids));
    if (ui_Label3 != NULL) {
        lv_label_set_text(ui_Label3, "Scanning nearby Wi-Fi...");
    }
    if (ui_WifiDropdown != NULL) {
        lv_dropdown_set_options(ui_WifiDropdown, "Scanning...");
    }

    wifi_scan_config_t scan_config = {
        .show_hidden = false,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
    };
    esp_err_t result = esp_wifi_scan_start(&scan_config, false);
    if (result != ESP_OK) {
        ESP_LOGW(TAG, "Wi-Fi scan could not start: %s", esp_err_to_name(result));
        if (ui_Label3 != NULL) {
            lv_label_set_text(ui_Label3, "Scan busy - tap refresh");
        }
    }
    return result;
}

bool wifi_config_is_connected(void)
{
    return s_wifi_event_group != NULL &&
           (xEventGroupGetBits(s_wifi_event_group) & WIFI_CONNECTED_BIT) != 0;
}

void wifi_config_screen_loaded(void)
{
    if (!s_wifi_initialized || ui_TextArea2 == NULL) {
        return;
    }

    memset(s_saved_ssid, 0, sizeof(s_saved_ssid));
    memset(s_saved_password, 0, sizeof(s_saved_password));
    wifi_config_t saved_config = {0};
    if (esp_wifi_get_config(WIFI_IF_STA, &saved_config) == ESP_OK &&
        saved_config.sta.ssid[0] != '\0') {
        memcpy(s_saved_ssid, saved_config.sta.ssid, sizeof(saved_config.sta.ssid));
        memcpy(s_saved_password, saved_config.sta.password, sizeof(saved_config.sta.password));
        lv_textarea_set_text(ui_TextArea2, s_saved_password);
    } else {
        lv_textarea_set_text(ui_TextArea2, "");
    }

    if (wifi_config_is_connected()) {
        esp_netif_ip_info_t ip_info = {0};
        if (s_wifi_netif != NULL && esp_netif_get_ip_info(s_wifi_netif, &ip_info) == ESP_OK) {
            if (ui_Label5 != NULL) {
                lv_label_set_text(ui_Label5, "CONNECTED");
            }
            show_connection_details_unlocked(&ip_info);
        }
    } else {
        hide_connection_details_unlocked(true);
        if (ui_Label5 != NULL) {
            lv_label_set_text(ui_Label5, "CONNECT");
        }
    }
    wifi_config_scan();
}

void configwifi_key(lv_event_t *event)
{
    (void)event;

    uint16_t selected = lv_dropdown_get_selected(ui_WifiDropdown);
    if (selected >= s_scan_count) {
        lv_label_set_text(ui_Label5, "SELECT WI-FI");
        return;
    }

    const char *ssid = s_scan_ssids[selected];
    const char *password = lv_textarea_get_text(ui_TextArea2);
    hide_connection_details_unlocked(false);
    lv_label_set_text(ui_Label5, "CONNECTING...");
    esp_err_t ret = wifi_config_connect(ssid, password);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Unable to connect: %s", esp_err_to_name(ret));
        lv_label_set_text(ui_Label5, "INVALID SETTINGS");
    }
}

void wifi_selection_key(lv_event_t *event)
{
    (void)event;
    uint16_t selected = lv_dropdown_get_selected(ui_WifiDropdown);
    if (selected >= s_scan_count) {
        return;
    }
    lv_textarea_set_text(ui_TextArea2,
                         strcmp(s_scan_ssids[selected], s_saved_ssid) == 0
                             ? s_saved_password
                             : "");
    bool selected_current_network = wifi_config_is_connected() &&
                                    strcmp(s_scan_ssids[selected], s_saved_ssid) == 0;
    if (!selected_current_network) {
        hide_connection_details_unlocked(true);
    }
    lv_label_set_text(ui_Label5, selected_current_network ? "CONNECTED" : "CONNECT");
}

void wifi_scan_key(lv_event_t *event)
{
    (void)event;
    wifi_config_scan();
}

void settings_key(lv_event_t *event)
{
    (void)event;

    lv_scr_load_anim(ui_configwifi, LV_SCR_LOAD_ANIM_MOVE_LEFT, 180, 0, false);
}

#include "WifiConfig.h"
#include "DeviceSettings.h"
#include "HomeScreen.h"
#include "ServiceDiscovery.h"
#include "esp_err.h"
#include "lvgl.h"
#include "ui_code/ui.h"

#define SETTINGS_ACCENT_COLOR 0x2188C9
#define SETTINGS_TEXT_COLOR 0x174A68
#define BACKGROUND_LIGHT_BLUE 0xDDF4FF
#define BACKGROUND_PINK 0xFFDDEB
#define BACKGROUND_GREEN 0xDDF4E4
#define BACKGROUND_YELLOW 0xFFF3C4

static lv_obj_t *s_selected_background_button;
static lv_timer_t *s_service_discovery_timer;
static uint32_t s_service_discovery_revision = UINT32_MAX;

typedef enum {
    SETTINGS_TAB_WIFI,
    SETTINGS_TAB_DEVICE,
    SETTINGS_TAB_VOICE,
    SETTINGS_TAB_BACKGROUND,
} settings_tab_t;

static void set_tab_active(lv_obj_t *button, lv_obj_t *label, bool active)
{
    lv_obj_set_style_bg_color(button,
                              lv_color_hex(active ? SETTINGS_ACCENT_COLOR : 0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(button, active ? LV_OPA_COVER : LV_OPA_70, 0);
    lv_obj_set_style_text_color(label,
                                lv_color_hex(active ? 0xFFFFFF : SETTINGS_TEXT_COLOR), 0);
}

static void set_tabs_active(settings_tab_t active_tab)
{
    set_tab_active(ui_WifiTabButton, ui_WifiTabLabel, active_tab == SETTINGS_TAB_WIFI);
    set_tab_active(ui_DeviceTabButton, ui_DeviceTabLabel, active_tab == SETTINGS_TAB_DEVICE);
    set_tab_active(ui_VoiceTabButton, ui_VoiceTabLabel, active_tab == SETTINGS_TAB_VOICE);
    set_tab_active(ui_BackgroundTabButton, ui_BackgroundTabLabel,
                   active_tab == SETTINGS_TAB_BACKGROUND);
}

static void set_background_choice_selected(lv_obj_t *button, bool selected)
{
    lv_obj_set_style_border_color(button,
                                  lv_color_hex(selected ? SETTINGS_ACCENT_COLOR : 0xFFFFFF), 0);
    lv_obj_set_style_border_width(button, selected ? 4 : 2, 0);
}

static void update_background_selection(void)
{
    bool use_image = home_screen_uses_image_background();
    lv_color_t color = home_screen_get_background_color();
    lv_obj_t *selected = ui_BackgroundLogoButton;

    if (!use_image && color.full == lv_color_hex(BACKGROUND_LIGHT_BLUE).full) {
        selected = ui_BackgroundBlueButton;
    } else if (!use_image && color.full == lv_color_hex(BACKGROUND_PINK).full) {
        selected = ui_BackgroundPinkButton;
    } else if (!use_image && color.full == lv_color_hex(BACKGROUND_GREEN).full) {
        selected = ui_BackgroundGreenButton;
    } else if (!use_image && color.full == lv_color_hex(BACKGROUND_YELLOW).full) {
        selected = ui_BackgroundYellowButton;
    }

    if (s_selected_background_button == selected) {
        return;
    }
    if (s_selected_background_button != NULL) {
        set_background_choice_selected(s_selected_background_button, false);
    }
    set_background_choice_selected(selected, true);
    s_selected_background_button = selected;
}

static void show_wifi_settings(bool start_scan)
{
    set_tabs_active(SETTINGS_TAB_WIFI);
    lv_obj_clear_flag(ui_WifiPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_DevicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_BackgroundPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_RefreshButton, LV_OBJ_FLAG_HIDDEN);
    if (lv_obj_has_flag(ui_WifiDetailsCard, LV_OBJ_FLAG_HIDDEN)) {
        lv_keyboard_set_mode(ui_Keyboard1, LV_KEYBOARD_MODE_TEXT_LOWER);
        lv_keyboard_set_textarea(ui_Keyboard1, ui_TextArea2);
        lv_obj_clear_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    }
    if (start_scan) {
        wifi_config_scan();
    }
}

static void refresh_service_discovery(lv_timer_t *timer)
{
    (void)timer;
    if (ui_ServiceDiscoveryStatusLabel == NULL || ui_VoicePanel == NULL ||
        lv_obj_has_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN)) {
        return;
    }

    service_discovery_snapshot_t snapshot;
    service_discovery_get_snapshot(&snapshot);
    if (snapshot.revision == s_service_discovery_revision) {
        return;
    }
    s_service_discovery_revision = snapshot.revision;

    const char *voice_ip = snapshot.voice_server_ip[0] != '\0'
                               ? snapshot.voice_server_ip
                               : "Not found";
    const char *summary = "Ready";
    switch (snapshot.state) {
    case SERVICE_DISCOVERY_SCANNING:
        summary = "Scanning this Wi-Fi network...";
        break;
    case SERVICE_DISCOVERY_NOT_FOUND:
        summary = "No compatible 8765 server replied";
        break;
    case SERVICE_DISCOVERY_NO_WIFI:
        summary = "Connect Wi-Fi before scanning";
        break;
    case SERVICE_DISCOVERY_IDLE:
        summary = snapshot.voice_server_ip[0] != '\0'
                      ? "Saved result (scan will refresh it)"
                      : "Waiting to scan";
        break;
    case SERVICE_DISCOVERY_READY:
    default:
        break;
    }

    lv_label_set_text_fmt(ui_ServiceDiscoveryStatusLabel,
                          "%s\n\nVoice server  %s:8765",
                          summary, voice_ip);
}

void rotation_screen(lv_event_t *event)
{
    (void)event;
    show_wifi_settings(false);
    wifi_config_screen_loaded();
}

void keyboardValue(lv_event_t *event)
{
    (void)event;
}

void settings_wifi_tab_key(lv_event_t *event)
{
    (void)event;
    show_wifi_settings(true);
}

void settings_device_tab_key(lv_event_t *event)
{
    (void)event;
    set_tabs_active(SETTINGS_TAB_DEVICE);
    lv_obj_add_flag(ui_WifiPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_BackgroundPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_RefreshButton, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_DevicePanel, LV_OBJ_FLAG_HIDDEN);

    int volume = device_settings_get_volume();
    int brightness = device_settings_get_brightness();
    lv_slider_set_value(ui_VolumeSlider, volume, LV_ANIM_OFF);
    lv_slider_set_value(ui_BrightnessSlider, brightness, LV_ANIM_OFF);
    lv_label_set_text_fmt(ui_VolumeValueLabel, "%d%%", volume);
    lv_label_set_text_fmt(ui_BrightnessValueLabel, "%d%%", brightness);
}

void settings_voice_tab_key(lv_event_t *event)
{
    (void)event;
    if (ui_ServiceScanButton == NULL) {
        ui_voice_settings_panel_init();
    }
    set_tabs_active(SETTINGS_TAB_VOICE);
    lv_obj_add_flag(ui_WifiPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_DevicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_BackgroundPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_RefreshButton, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN);
    if (s_service_discovery_timer == NULL) {
        s_service_discovery_timer = lv_timer_create(
            refresh_service_discovery, 300, NULL);
    }
    s_service_discovery_revision = UINT32_MAX;
    refresh_service_discovery(NULL);

    service_discovery_snapshot_t snapshot;
    service_discovery_get_snapshot(&snapshot);
    if (snapshot.state == SERVICE_DISCOVERY_IDLE ||
        snapshot.state == SERVICE_DISCOVERY_NO_WIFI) {
        service_discovery_start();
    }
}

void settings_background_tab_key(lv_event_t *event)
{
    (void)event;
    set_tabs_active(SETTINGS_TAB_BACKGROUND);
    lv_obj_add_flag(ui_WifiPanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_DevicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ui_RefreshButton, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(ui_BackgroundPanel, LV_OBJ_FLAG_HIDDEN);

    update_background_selection();
}

void settings_keyboard_done_key(lv_event_t *event)
{
    (void)event;
    lv_obj_add_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
}

void service_discovery_scan_key(lv_event_t *event)
{
    (void)event;
    esp_err_t result = service_discovery_start();
    if (result != ESP_OK && result != ESP_ERR_INVALID_STATE) {
        lv_label_set_text(ui_ServiceDiscoveryStatusLabel,
                          "Unable to start LAN scan");
        return;
    }
    s_service_discovery_revision = UINT32_MAX;
    refresh_service_discovery(NULL);
}

void volume_slider_key(lv_event_t *event)
{
    (void)event;
    int value = lv_slider_get_value(ui_VolumeSlider);
    lv_label_set_text_fmt(ui_VolumeValueLabel, "%d%%", value);
    device_settings_set_volume(value);
}

void brightness_slider_key(lv_event_t *event)
{
    (void)event;
    int value = lv_slider_get_value(ui_BrightnessSlider);
    lv_label_set_text_fmt(ui_BrightnessValueLabel, "%d%%", value);
    device_settings_set_brightness(value);
}

void background_choice_key(lv_event_t *event)
{
    lv_obj_t *target = lv_event_get_target(event);
    bool use_image = false;
    lv_color_t color;

    if (target == ui_BackgroundLogoButton) {
        use_image = true;
        color = lv_color_hex(BACKGROUND_LIGHT_BLUE);
    } else if (target == ui_BackgroundBlueButton) {
        color = lv_color_hex(BACKGROUND_LIGHT_BLUE);
    } else if (target == ui_BackgroundPinkButton) {
        color = lv_color_hex(BACKGROUND_PINK);
    } else if (target == ui_BackgroundGreenButton) {
        color = lv_color_hex(BACKGROUND_GREEN);
    } else if (target == ui_BackgroundYellowButton) {
        color = lv_color_hex(BACKGROUND_YELLOW);
    } else {
        return;
    }

    home_screen_set_background(use_image, color);
    if (ui_configwifi != NULL) {
        lv_obj_set_style_bg_color(ui_configwifi, color, 0);
    }
    update_background_selection();
}

void TextInput2(lv_event_t *event)
{
    (void)event;
    if (ui_WifiDetailsCard != NULL) {
        lv_obj_add_flag(ui_WifiDetailsCard, LV_OBJ_FLAG_HIDDEN);
    }
    if (ui_Keyboard1 != NULL) {
        lv_obj_clear_flag(ui_Keyboard1, LV_OBJ_FLAG_HIDDEN);
    }
    lv_keyboard_set_textarea(ui_Keyboard1, ui_TextArea2);
}

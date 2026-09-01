#include "ui.h"
#include "HomeScreen.h"
#include "ConversationScreen.h"
#include "TimerScreen.h"

lv_obj_t *ui_SplashScreen;
lv_obj_t *ui_Screen1;
lv_obj_t *ui_Image1;
lv_obj_t *ui_Button1;
lv_obj_t *ui_Label1;
lv_obj_t *ui_Label2;
lv_obj_t *ui_HourLabel;
lv_obj_t *ui_MinuteLabel;
lv_obj_t *ui_DateLabel;
lv_obj_t *ui_WifiStateLabel;
lv_obj_t *ui_WifiCrossLabel;
lv_obj_t *ui_SettingsButton;
lv_obj_t *ui_TimerButton;
lv_obj_t *ui_VoiceButton;
lv_obj_t *ui_VoiceCaption;

lv_obj_t *ui_TimerScreen;
lv_obj_t *ui_TimerBackButton;
lv_obj_t *ui_TimerStatusLabel;
lv_obj_t *ui_TimerProgressArc;
lv_obj_t *ui_TimerTimeLabel;
lv_obj_t *ui_TimerPickerPanel;
lv_obj_t *ui_TimerHoursRoller;
lv_obj_t *ui_TimerMinutesRoller;
lv_obj_t *ui_TimerSecondsRoller;
lv_obj_t *ui_TimerStartButton;
lv_obj_t *ui_TimerStartLabel;
lv_obj_t *ui_TimerResetButton;

lv_obj_t *ui_ConversationScreen;
lv_obj_t *ui_ConversationBackButton;
lv_obj_t *ui_ConversationStatusLabel;
lv_obj_t *ui_ConversationBody;
lv_obj_t *ui_ConversationUserText;
lv_obj_t *ui_ConversationAssistantText;
lv_obj_t *ui_ConversationMicButton;
lv_obj_t *ui_ConversationMicCaption;

lv_obj_t *ui_configwifi;
lv_obj_t *ui_TextArea1;
lv_obj_t *ui_TextArea2;
lv_obj_t *ui_WifiDropdown;
lv_obj_t *ui_Keyboard1;
lv_obj_t *ui_Button3;
lv_obj_t *ui_Label3;
lv_obj_t *ui_Label4;
lv_obj_t *ui_Label5;
lv_obj_t *ui_BackButton;
lv_obj_t *ui_RefreshButton;
lv_obj_t *ui_WifiDetailsCard;
lv_obj_t *ui_WifiDetailsLabel;
lv_obj_t *ui_WifiTabButton;
lv_obj_t *ui_WifiTabLabel;
lv_obj_t *ui_DeviceTabButton;
lv_obj_t *ui_DeviceTabLabel;
lv_obj_t *ui_VoiceTabButton;
lv_obj_t *ui_VoiceTabLabel;
lv_obj_t *ui_BackgroundTabButton;
lv_obj_t *ui_BackgroundTabLabel;
lv_obj_t *ui_WifiPanel;
lv_obj_t *ui_DevicePanel;
lv_obj_t *ui_VoicePanel;
lv_obj_t *ui_BackgroundPanel;
lv_obj_t *ui_VolumeSlider;
lv_obj_t *ui_VolumeValueLabel;
lv_obj_t *ui_BrightnessSlider;
lv_obj_t *ui_BrightnessValueLabel;
lv_obj_t *ui_ServiceScanButton;
lv_obj_t *ui_ServiceScanLabel;
lv_obj_t *ui_ServiceDiscoveryStatusLabel;
lv_obj_t *ui_BackgroundLogoButton;
lv_obj_t *ui_BackgroundBlueButton;
lv_obj_t *ui_BackgroundPinkButton;
lv_obj_t *ui_BackgroundGreenButton;
lv_obj_t *ui_BackgroundYellowButton;
lv_obj_t *ui____initial_actions0;

static void splash_timeout(lv_timer_t *timer)
{
    lv_timer_del(timer);
    if (lv_scr_act() == ui_SplashScreen) {
        lv_scr_load_anim(ui_Screen1, LV_SCR_LOAD_ANIM_FADE_ON, 300, 0, true);
    }
}

void ui_event_SettingsButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        settings_key(event);
    }
}

void ui_event_Screen1(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_SCREEN_LOAD_START) {
        home_screen_apply_background();
    }
}

void ui_event_VoiceButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        conversation_screen_open_key(event);
    }
}

void ui_event_TimerButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        timer_screen_open_key(event);
    }
}

void ui_event_TimerBackButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        timer_screen_back_key(event);
    }
}

void ui_event_TimerStartButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        timer_screen_start_pause_key(event);
    }
}

void ui_event_TimerResetButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        timer_screen_reset_key(event);
    }
}

void ui_event_TimerRoller(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_VALUE_CHANGED) {
        timer_screen_duration_changed(event);
    }
}

void ui_event_TimerScreen(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_SCREEN_LOADED) {
        timer_screen_loaded(event);
    }
}

void ui_event_ConversationBackButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        conversation_screen_back_key(event);
    }
}

void ui_event_ConversationMicButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        conversation_screen_mic_key(event);
    }
}

void ui_event_ConversationScreen(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_SCREEN_LOADED) {
        conversation_screen_loaded(event);
    }
}

void ui_event_configwifi(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_SCREEN_LOADED) {
        rotation_screen(event);
    }
}

void ui_event_TextArea2(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        TextInput2(event);
    }
}

void ui_event_WifiDropdown(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_VALUE_CHANGED) {
        wifi_selection_key(event);
    }
}

void ui_event_Keyboard1(lv_event_t *event)
{
    lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        settings_keyboard_done_key(event);
    }
}

void ui_event_Button3(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        configwifi_key(event);
    }
}

void ui_event_BackButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        lv_scr_load_anim(ui_Screen1, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 180, 0, false);
    }
}

void ui_event_RefreshButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        wifi_scan_key(event);
    }
}

void ui_event_WifiTabButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        settings_wifi_tab_key(event);
    }
}

void ui_event_DeviceTabButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        settings_device_tab_key(event);
    }
}

void ui_event_VoiceTabButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        settings_voice_tab_key(event);
    }
}

void ui_event_BackgroundTabButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        settings_background_tab_key(event);
    }
}

void ui_event_VolumeSlider(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_VALUE_CHANGED) {
        volume_slider_key(event);
    }
}

void ui_event_BrightnessSlider(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_VALUE_CHANGED) {
        brightness_slider_key(event);
    }
}

void ui_event_ServiceScanButton(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        service_discovery_scan_key(event);
    }
}

void ui_event_BackgroundChoice(lv_event_t *event)
{
    if (lv_event_get_code(event) == LV_EVENT_CLICKED) {
        background_choice_key(event);
    }
}

void ui_init(void)
{
    lv_disp_t *display = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(display,
                                               lv_palette_main(LV_PALETTE_BLUE),
                                               lv_palette_main(LV_PALETTE_CYAN),
                                               false, LV_FONT_DEFAULT);
    lv_disp_set_theme(display, theme);

    ui_Splash_screen_init();
    ui_Screen1_screen_init();
    ui_configwifi_screen_init();
    ui____initial_actions0 = lv_obj_create(NULL);
    lv_disp_load_scr(ui_SplashScreen);
    lv_timer_create(splash_timeout, 1500, NULL);
}

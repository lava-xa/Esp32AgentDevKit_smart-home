#ifndef _SQUARELINE_PROJECT_UI_H
#define _SQUARELINE_PROJECT_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"
#include "ui_helpers.h"
#include "ui_events.h"

void ui_Splash_screen_init(void);
extern lv_obj_t *ui_SplashScreen;

void ui_Screen1_screen_init(void);
extern lv_obj_t *ui_Screen1;
extern lv_obj_t *ui_Image1;
extern lv_obj_t *ui_Button1;
extern lv_obj_t *ui_Label1;
extern lv_obj_t *ui_Label2;
extern lv_obj_t *ui_HourLabel;
extern lv_obj_t *ui_MinuteLabel;
extern lv_obj_t *ui_DateLabel;
extern lv_obj_t *ui_WifiStateLabel;
extern lv_obj_t *ui_WifiCrossLabel;
extern lv_obj_t *ui_SettingsButton;
extern lv_obj_t *ui_TimerButton;
extern lv_obj_t *ui_VoiceButton;
extern lv_obj_t *ui_VoiceCaption;

void ui_event_SettingsButton(lv_event_t *event);
void ui_event_Screen1(lv_event_t *event);
void ui_event_TimerButton(lv_event_t *event);
void ui_event_VoiceButton(lv_event_t *event);

void ui_Timer_screen_init(void);
extern lv_obj_t *ui_TimerScreen;
extern lv_obj_t *ui_TimerBackButton;
extern lv_obj_t *ui_TimerStatusLabel;
extern lv_obj_t *ui_TimerProgressArc;
extern lv_obj_t *ui_TimerTimeLabel;
extern lv_obj_t *ui_TimerPickerPanel;
extern lv_obj_t *ui_TimerHoursRoller;
extern lv_obj_t *ui_TimerMinutesRoller;
extern lv_obj_t *ui_TimerSecondsRoller;
extern lv_obj_t *ui_TimerStartButton;
extern lv_obj_t *ui_TimerStartLabel;
extern lv_obj_t *ui_TimerResetButton;

void ui_event_TimerBackButton(lv_event_t *event);
void ui_event_TimerStartButton(lv_event_t *event);
void ui_event_TimerResetButton(lv_event_t *event);
void ui_event_TimerRoller(lv_event_t *event);
void ui_event_TimerScreen(lv_event_t *event);

void ui_Conversation_screen_init(void);
extern lv_obj_t *ui_ConversationScreen;
extern lv_obj_t *ui_ConversationBackButton;
extern lv_obj_t *ui_ConversationStatusLabel;
extern lv_obj_t *ui_ConversationBody;
extern lv_obj_t *ui_ConversationUserText;
extern lv_obj_t *ui_ConversationAssistantText;
extern lv_obj_t *ui_ConversationMicButton;
extern lv_obj_t *ui_ConversationMicCaption;

void ui_event_ConversationBackButton(lv_event_t *event);
void ui_event_ConversationMicButton(lv_event_t *event);
void ui_event_ConversationScreen(lv_event_t *event);

void ui_configwifi_screen_init(void);
void ui_voice_settings_panel_init(void);
extern lv_obj_t *ui_configwifi;
extern lv_obj_t *ui_TextArea1;
extern lv_obj_t *ui_TextArea2;
extern lv_obj_t *ui_WifiDropdown;
extern lv_obj_t *ui_Keyboard1;
extern lv_obj_t *ui_Button3;
extern lv_obj_t *ui_Label3;
extern lv_obj_t *ui_Label4;
extern lv_obj_t *ui_Label5;
extern lv_obj_t *ui_BackButton;
extern lv_obj_t *ui_RefreshButton;
extern lv_obj_t *ui_WifiDetailsCard;
extern lv_obj_t *ui_WifiDetailsLabel;
extern lv_obj_t *ui_WifiTabButton;
extern lv_obj_t *ui_WifiTabLabel;
extern lv_obj_t *ui_DeviceTabButton;
extern lv_obj_t *ui_DeviceTabLabel;
extern lv_obj_t *ui_VoiceTabButton;
extern lv_obj_t *ui_VoiceTabLabel;
extern lv_obj_t *ui_BackgroundTabButton;
extern lv_obj_t *ui_BackgroundTabLabel;
extern lv_obj_t *ui_WifiPanel;
extern lv_obj_t *ui_DevicePanel;
extern lv_obj_t *ui_VoicePanel;
extern lv_obj_t *ui_BackgroundPanel;
extern lv_obj_t *ui_VolumeSlider;
extern lv_obj_t *ui_VolumeValueLabel;
extern lv_obj_t *ui_BrightnessSlider;
extern lv_obj_t *ui_BrightnessValueLabel;
extern lv_obj_t *ui_ServiceScanButton;
extern lv_obj_t *ui_ServiceScanLabel;
extern lv_obj_t *ui_ServiceDiscoveryStatusLabel;
extern lv_obj_t *ui_BackgroundLogoButton;
extern lv_obj_t *ui_BackgroundBlueButton;
extern lv_obj_t *ui_BackgroundPinkButton;
extern lv_obj_t *ui_BackgroundGreenButton;
extern lv_obj_t *ui_BackgroundYellowButton;
extern lv_obj_t *ui____initial_actions0;

void ui_event_configwifi(lv_event_t *event);
void ui_event_TextArea2(lv_event_t *event);
void ui_event_WifiDropdown(lv_event_t *event);
void ui_event_Keyboard1(lv_event_t *event);
void ui_event_Button3(lv_event_t *event);
void ui_event_BackButton(lv_event_t *event);
void ui_event_RefreshButton(lv_event_t *event);
void ui_event_WifiTabButton(lv_event_t *event);
void ui_event_DeviceTabButton(lv_event_t *event);
void ui_event_VoiceTabButton(lv_event_t *event);
void ui_event_BackgroundTabButton(lv_event_t *event);
void ui_event_VolumeSlider(lv_event_t *event);
void ui_event_BrightnessSlider(lv_event_t *event);
void ui_event_ServiceScanButton(lv_event_t *event);
void ui_event_BackgroundChoice(lv_event_t *event);

LV_IMG_DECLARE(ui_img_daobai_icon_png);
LV_IMG_DECLARE(ui_img_logo);

LV_FONT_DECLARE(ui_font_Big);
LV_FONT_DECLARE(ui_font_Medium);
LV_FONT_DECLARE(ui_font_Number);
LV_FONT_DECLARE(ui_font_Small);
LV_FONT_DECLARE(ui_font_Font22);
LV_FONT_DECLARE(ui_font_Font32);
LV_FONT_DECLARE(ui_font_Chinese14);

void ui_init(void);

#ifdef __cplusplus
}
#endif

#endif

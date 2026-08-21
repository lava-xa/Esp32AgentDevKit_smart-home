#include "../ui.h"

#define WIFI_BG_COLOR 0xDDF4FF
#define WIFI_TEXT_COLOR 0x174A68
#define WIFI_ACCENT_COLOR 0x2188C9

static void style_round_button(lv_obj_t *button)
{
    lv_obj_set_style_radius(button, 22, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_70, 0);
    lv_obj_set_style_shadow_width(button, 8, 0);
    lv_obj_set_style_shadow_opa(button, LV_OPA_20, 0);
    lv_obj_set_style_shadow_color(button, lv_color_hex(0x4B98C4), 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

static void style_panel(lv_obj_t *panel)
{
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
}

static void style_setting_card(lv_obj_t *card)
{
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(card, 20, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_bg_color(card, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_80, 0);
    lv_obj_set_style_shadow_width(card, 12, 0);
    lv_obj_set_style_shadow_opa(card, LV_OPA_20, 0);
    lv_obj_set_style_shadow_color(card, lv_color_hex(0x4B98C4), 0);
}

static void style_slider(lv_obj_t *slider)
{
    lv_obj_set_style_bg_color(slider, lv_color_hex(0xB8DDF0), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_bg_color(slider, lv_color_hex(WIFI_ACCENT_COLOR), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(slider, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0xFFFFFF), LV_PART_KNOB);
    lv_obj_set_style_shadow_width(slider, 8, LV_PART_KNOB);
    lv_obj_set_style_shadow_opa(slider, LV_OPA_30, LV_PART_KNOB);
    lv_obj_set_style_shadow_color(slider, lv_color_hex(0x347EA8), LV_PART_KNOB);
}

static lv_obj_t *create_background_choice(lv_obj_t *parent, const char *text,
                                          uint32_t color, lv_coord_t x, lv_coord_t y,
                                          lv_coord_t width, lv_coord_t height)
{
    lv_obj_t *button = lv_btn_create(parent);
    lv_obj_set_size(button, width, height);
    lv_obj_align(button, LV_ALIGN_TOP_MID, x, y);
    lv_obj_set_style_radius(button, 16, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(button, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(button, 2, 0);
    lv_obj_set_style_shadow_width(button, 8, 0);
    lv_obj_set_style_shadow_opa(button, LV_OPA_20, 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(label);
    return button;
}

void ui_configwifi_screen_init(void)
{
    ui_configwifi = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_configwifi, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_configwifi, lv_color_hex(WIFI_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_configwifi, LV_OPA_COVER, 0);

    ui_TextArea1 = NULL;

    ui_BackButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_BackButton, 44, 44);
    lv_obj_align(ui_BackButton, LV_ALIGN_TOP_LEFT, 12, 10);
    style_round_button(ui_BackButton);
    lv_obj_t *back_icon = lv_label_create(ui_BackButton);
    lv_label_set_text(back_icon, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(back_icon, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(back_icon);

    lv_obj_t *title = lv_label_create(ui_configwifi);
    lv_label_set_text(title, "Settings");
    lv_obj_set_style_text_font(title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    ui_RefreshButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_RefreshButton, 44, 44);
    lv_obj_align(ui_RefreshButton, LV_ALIGN_TOP_RIGHT, -12, 10);
    style_round_button(ui_RefreshButton);
    lv_obj_t *refresh_icon = lv_label_create(ui_RefreshButton);
    lv_label_set_text(refresh_icon, LV_SYMBOL_REFRESH);
    lv_obj_set_style_text_color(refresh_icon, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(refresh_icon);

    ui_WifiTabButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_WifiTabButton, 66, 40);
    lv_obj_align(ui_WifiTabButton, LV_ALIGN_TOP_MID, -108, 60);
    lv_obj_set_style_radius(ui_WifiTabButton, 14, 0);
    lv_obj_set_style_bg_color(ui_WifiTabButton, lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_WifiTabButton, LV_OPA_COVER, 0);
    lv_obj_clear_flag(ui_WifiTabButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_WifiTabLabel = lv_label_create(ui_WifiTabButton);
    lv_label_set_text(ui_WifiTabLabel, "Wi-Fi");
    lv_obj_set_style_text_font(ui_WifiTabLabel, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_WifiTabLabel, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ui_WifiTabLabel);

    ui_DeviceTabButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_DeviceTabButton, 66, 40);
    lv_obj_align(ui_DeviceTabButton, LV_ALIGN_TOP_MID, -36, 60);
    lv_obj_set_style_radius(ui_DeviceTabButton, 14, 0);
    lv_obj_set_style_bg_color(ui_DeviceTabButton, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui_DeviceTabButton, LV_OPA_70, 0);
    lv_obj_clear_flag(ui_DeviceTabButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_DeviceTabLabel = lv_label_create(ui_DeviceTabButton);
    lv_label_set_text(ui_DeviceTabLabel, "Device");
    lv_obj_set_style_text_font(ui_DeviceTabLabel, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_DeviceTabLabel, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(ui_DeviceTabLabel);

    ui_VoiceTabButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_VoiceTabButton, 66, 40);
    lv_obj_align(ui_VoiceTabButton, LV_ALIGN_TOP_MID, 36, 60);
    lv_obj_set_style_radius(ui_VoiceTabButton, 14, 0);
    lv_obj_set_style_bg_color(ui_VoiceTabButton, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui_VoiceTabButton, LV_OPA_70, 0);
    lv_obj_clear_flag(ui_VoiceTabButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_VoiceTabLabel = lv_label_create(ui_VoiceTabButton);
    lv_label_set_text(ui_VoiceTabLabel, "Voice");
    lv_obj_set_style_text_font(ui_VoiceTabLabel, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_VoiceTabLabel, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(ui_VoiceTabLabel);

    ui_BackgroundTabButton = lv_btn_create(ui_configwifi);
    lv_obj_set_size(ui_BackgroundTabButton, 66, 40);
    lv_obj_align(ui_BackgroundTabButton, LV_ALIGN_TOP_MID, 108, 60);
    lv_obj_set_style_radius(ui_BackgroundTabButton, 14, 0);
    lv_obj_set_style_bg_color(ui_BackgroundTabButton, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui_BackgroundTabButton, LV_OPA_70, 0);
    lv_obj_clear_flag(ui_BackgroundTabButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_BackgroundTabLabel = lv_label_create(ui_BackgroundTabButton);
    lv_label_set_text(ui_BackgroundTabLabel, "Theme");
    lv_obj_set_style_text_font(ui_BackgroundTabLabel, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_BackgroundTabLabel, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_center(ui_BackgroundTabLabel);

    ui_WifiPanel = lv_obj_create(ui_configwifi);
    lv_obj_set_size(ui_WifiPanel, 320, 376);
    lv_obj_align(ui_WifiPanel, LV_ALIGN_TOP_MID, 0, 104);
    style_panel(ui_WifiPanel);

    ui_Label3 = lv_label_create(ui_WifiPanel);
    lv_label_set_text(ui_Label3, "Scanning nearby Wi-Fi...");
    lv_obj_set_style_text_font(ui_Label3, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(ui_Label3, lv_color_hex(0x52778D), 0);
    lv_obj_align(ui_Label3, LV_ALIGN_TOP_MID, 0, 0);

    ui_WifiDropdown = lv_dropdown_create(ui_WifiPanel);
    lv_obj_set_size(ui_WifiDropdown, 284, 44);
    lv_obj_align(ui_WifiDropdown, LV_ALIGN_TOP_MID, 0, 22);
    lv_dropdown_set_options(ui_WifiDropdown, "Scanning...");
    lv_obj_set_style_radius(ui_WifiDropdown, 14, 0);
    lv_obj_set_style_border_width(ui_WifiDropdown, 0, 0);
    lv_obj_set_style_bg_color(ui_WifiDropdown, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_color(ui_WifiDropdown, lv_color_hex(WIFI_TEXT_COLOR), 0);

    ui_Label4 = lv_label_create(ui_WifiPanel);
    lv_label_set_text(ui_Label4, "PASSWORD");
    lv_obj_set_style_text_font(ui_Label4, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_Label4, lv_color_hex(0x52778D), 0);
    lv_obj_align(ui_Label4, LV_ALIGN_TOP_LEFT, 22, 69);

    ui_TextArea2 = lv_textarea_create(ui_WifiPanel);
    lv_obj_set_size(ui_TextArea2, 284, 44);
    lv_obj_align(ui_TextArea2, LV_ALIGN_TOP_MID, 0, 84);
    lv_textarea_set_text(ui_TextArea2, "");
    lv_textarea_set_placeholder_text(ui_TextArea2, "Wi-Fi password");
    lv_textarea_set_one_line(ui_TextArea2, true);
    lv_textarea_set_password_mode(ui_TextArea2, true);
    lv_obj_set_style_radius(ui_TextArea2, 14, 0);
    lv_obj_set_style_border_width(ui_TextArea2, 0, 0);
    lv_obj_set_style_bg_color(ui_TextArea2, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_color(ui_TextArea2, lv_color_hex(WIFI_TEXT_COLOR), 0);

    ui_Button3 = lv_btn_create(ui_WifiPanel);
    lv_obj_set_size(ui_Button3, 284, 48);
    lv_obj_align(ui_Button3, LV_ALIGN_TOP_MID, 0, 138);
    lv_obj_set_style_radius(ui_Button3, 16, 0);
    lv_obj_set_style_bg_color(ui_Button3, lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_Button3, LV_OPA_COVER, 0);
    lv_obj_clear_flag(ui_Button3, LV_OBJ_FLAG_SCROLLABLE);

    ui_Label5 = lv_label_create(ui_Button3);
    lv_label_set_text(ui_Label5, "CONNECT");
    lv_obj_set_style_text_font(ui_Label5, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(ui_Label5, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ui_Label5);

    ui_WifiDetailsCard = lv_obj_create(ui_WifiPanel);
    lv_obj_set_size(ui_WifiDetailsCard, 284, 164);
    lv_obj_align(ui_WifiDetailsCard, LV_ALIGN_TOP_MID, 0, 198);
    style_setting_card(ui_WifiDetailsCard);
    lv_obj_set_style_pad_all(ui_WifiDetailsCard, 12, 0);
    lv_obj_add_flag(ui_WifiDetailsCard, LV_OBJ_FLAG_HIDDEN);

    ui_WifiDetailsLabel = lv_label_create(ui_WifiDetailsCard);
    lv_label_set_text(ui_WifiDetailsLabel, "Wi-Fi connected");
    lv_obj_set_width(ui_WifiDetailsLabel, 260);
    lv_obj_set_style_text_font(ui_WifiDetailsLabel, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(ui_WifiDetailsLabel, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(ui_WifiDetailsLabel, LV_ALIGN_TOP_LEFT, 0, 0);

    ui_DevicePanel = lv_obj_create(ui_configwifi);
    lv_obj_set_size(ui_DevicePanel, 304, 366);
    lv_obj_align(ui_DevicePanel, LV_ALIGN_TOP_MID, 0, 108);
    style_panel(ui_DevicePanel);
    lv_obj_add_flag(ui_DevicePanel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *volume_card = lv_obj_create(ui_DevicePanel);
    lv_obj_set_size(volume_card, 284, 140);
    lv_obj_align(volume_card, LV_ALIGN_TOP_MID, 0, 12);
    style_setting_card(volume_card);

    lv_obj_t *volume_title = lv_label_create(volume_card);
    lv_label_set_text(volume_title, "Volume");
    lv_obj_set_style_text_font(volume_title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(volume_title, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(volume_title, LV_ALIGN_TOP_LEFT, 8, 6);

    ui_VolumeValueLabel = lv_label_create(volume_card);
    lv_label_set_text(ui_VolumeValueLabel, "90%");
    lv_obj_set_style_text_font(ui_VolumeValueLabel, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(ui_VolumeValueLabel, lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_align(ui_VolumeValueLabel, LV_ALIGN_TOP_RIGHT, -8, 6);

    ui_VolumeSlider = lv_slider_create(volume_card);
    lv_obj_set_size(ui_VolumeSlider, 240, 14);
    lv_obj_align(ui_VolumeSlider, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_slider_set_range(ui_VolumeSlider, 0, 100);
    lv_slider_set_value(ui_VolumeSlider, 90, LV_ANIM_OFF);
    style_slider(ui_VolumeSlider);

    lv_obj_t *volume_hint = lv_label_create(volume_card);
    lv_label_set_text(volume_hint, "Slide left / right");
    lv_obj_set_style_text_font(volume_hint, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(volume_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(volume_hint, LV_ALIGN_BOTTOM_MID, 0, -4);

    lv_obj_t *brightness_card = lv_obj_create(ui_DevicePanel);
    lv_obj_set_size(brightness_card, 284, 140);
    lv_obj_align(brightness_card, LV_ALIGN_TOP_MID, 0, 174);
    style_setting_card(brightness_card);

    lv_obj_t *brightness_title = lv_label_create(brightness_card);
    lv_label_set_text(brightness_title, "Screen brightness");
    lv_obj_set_style_text_font(brightness_title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(brightness_title, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(brightness_title, LV_ALIGN_TOP_LEFT, 8, 6);

    ui_BrightnessValueLabel = lv_label_create(brightness_card);
    lv_label_set_text(ui_BrightnessValueLabel, "50%");
    lv_obj_set_style_text_font(ui_BrightnessValueLabel, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(ui_BrightnessValueLabel, lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_align(ui_BrightnessValueLabel, LV_ALIGN_TOP_RIGHT, -8, 6);

    ui_BrightnessSlider = lv_slider_create(brightness_card);
    lv_obj_set_size(ui_BrightnessSlider, 240, 14);
    lv_obj_align(ui_BrightnessSlider, LV_ALIGN_BOTTOM_MID, 0, -30);
    lv_slider_set_range(ui_BrightnessSlider, 10, 100);
    lv_slider_set_value(ui_BrightnessSlider, 50, LV_ANIM_OFF);
    style_slider(ui_BrightnessSlider);

    lv_obj_t *brightness_hint = lv_label_create(brightness_card);
    lv_label_set_text(brightness_hint, "Slide left / right");
    lv_obj_set_style_text_font(brightness_hint, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(brightness_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(brightness_hint, LV_ALIGN_BOTTOM_MID, 0, -4);

    lv_obj_t *apply_hint = lv_label_create(ui_DevicePanel);
    lv_label_set_text(apply_hint, "Changes apply immediately");
    lv_obj_set_style_text_font(apply_hint, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(apply_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(apply_hint, LV_ALIGN_BOTTOM_MID, 0, -16);

    ui_VoicePanel = lv_obj_create(ui_configwifi);
    lv_obj_set_size(ui_VoicePanel, 304, 366);
    lv_obj_align(ui_VoicePanel, LV_ALIGN_TOP_MID, 0, 108);
    style_panel(ui_VoicePanel);
    lv_obj_add_flag(ui_VoicePanel, LV_OBJ_FLAG_HIDDEN);

    ui_BackgroundPanel = lv_obj_create(ui_configwifi);
    lv_obj_set_size(ui_BackgroundPanel, 304, 366);
    lv_obj_align(ui_BackgroundPanel, LV_ALIGN_TOP_MID, 0, 108);
    style_panel(ui_BackgroundPanel);
    lv_obj_add_flag(ui_BackgroundPanel, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *background_card = lv_obj_create(ui_BackgroundPanel);
    lv_obj_set_size(background_card, 284, 340);
    lv_obj_align(background_card, LV_ALIGN_TOP_MID, 0, 12);
    style_setting_card(background_card);

    lv_obj_t *background_title = lv_label_create(background_card);
    lv_label_set_text(background_title, "Home background");
    lv_obj_set_style_text_font(background_title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(background_title, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(background_title, LV_ALIGN_TOP_LEFT, 8, 6);

    lv_obj_t *background_hint = lv_label_create(background_card);
    lv_label_set_text(background_hint, "Choose an image or a preset color");
    lv_obj_set_style_text_font(background_hint, &ui_font_Small, 0);
    lv_obj_set_style_text_color(background_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(background_hint, LV_ALIGN_TOP_LEFT, 8, 38);

    ui_BackgroundLogoButton = create_background_choice(background_card, "Use logo.png",
                                                        0xEAF3F8, 0, 62, 244, 48);
    lv_obj_set_style_border_color(ui_BackgroundLogoButton,
                                  lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_set_style_border_width(ui_BackgroundLogoButton, 4, 0);

    ui_BackgroundBlueButton = create_background_choice(background_card, "Light blue",
                                                        0xDDF4FF, -62, 126, 116, 76);
    ui_BackgroundPinkButton = create_background_choice(background_card, "Pink",
                                                        0xFFDDEB, 62, 126, 116, 76);
    ui_BackgroundGreenButton = create_background_choice(background_card, "Green",
                                                         0xDDF4E4, -62, 218, 116, 76);
    ui_BackgroundYellowButton = create_background_choice(background_card, "Yellow",
                                                          0xFFF3C4, 62, 218, 116, 76);

    ui_Keyboard1 = lv_keyboard_create(ui_configwifi);
    lv_obj_set_size(ui_Keyboard1, 304, 180);
    lv_obj_align(ui_Keyboard1, LV_ALIGN_BOTTOM_MID, 0, -6);
    lv_keyboard_set_textarea(ui_Keyboard1, ui_TextArea2);
    lv_obj_set_style_radius(ui_Keyboard1, 16, 0);
    lv_obj_set_style_bg_color(ui_Keyboard1, lv_color_hex(0xC5E9FA), 0);

    lv_obj_add_event_cb(ui_BackButton, ui_event_BackButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_RefreshButton, ui_event_RefreshButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_WifiTabButton, ui_event_WifiTabButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_DeviceTabButton, ui_event_DeviceTabButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_VoiceTabButton, ui_event_VoiceTabButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundTabButton, ui_event_BackgroundTabButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_WifiDropdown, ui_event_WifiDropdown, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TextArea2, ui_event_TextArea2, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Keyboard1, ui_event_Keyboard1, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_Button3, ui_event_Button3, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_VolumeSlider, ui_event_VolumeSlider, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BrightnessSlider, ui_event_BrightnessSlider, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundLogoButton, ui_event_BackgroundChoice, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundBlueButton, ui_event_BackgroundChoice, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundPinkButton, ui_event_BackgroundChoice, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundGreenButton, ui_event_BackgroundChoice, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_BackgroundYellowButton, ui_event_BackgroundChoice, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_configwifi, ui_event_configwifi, LV_EVENT_ALL, NULL);
}

void ui_voice_settings_panel_init(void)
{
    if (ui_VoicePanel == NULL || ui_ServiceScanButton != NULL) {
        return;
    }

    lv_obj_t *voice_card = lv_obj_create(ui_VoicePanel);
    lv_obj_set_size(voice_card, 284, 340);
    lv_obj_align(voice_card, LV_ALIGN_TOP_MID, 0, 12);
    style_setting_card(voice_card);
    /* Avoid a large temporary software-shadow buffer on the GUI task. */
    lv_obj_set_style_shadow_width(voice_card, 0, 0);

    lv_obj_t *voice_title = lv_label_create(voice_card);
    lv_label_set_text(voice_title, "Voice server");
    lv_obj_set_style_text_font(voice_title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(voice_title, lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(voice_title, LV_ALIGN_TOP_LEFT, 8, 4);

    lv_obj_t *voice_hint = lv_label_create(voice_card);
    lv_label_set_text(voice_hint, "Automatic LAN discovery");
    lv_obj_set_style_text_font(voice_hint, &ui_font_Small, 0);
    lv_obj_set_style_text_color(voice_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(voice_hint, LV_ALIGN_TOP_LEFT, 8, 34);

    ui_ServiceDiscoveryStatusLabel = lv_label_create(voice_card);
    lv_label_set_text(ui_ServiceDiscoveryStatusLabel,
                      "Waiting to scan\n\nVoice server  Not found:8765");
    lv_obj_set_width(ui_ServiceDiscoveryStatusLabel, 248);
    lv_obj_set_style_text_font(ui_ServiceDiscoveryStatusLabel,
                               &ui_font_Medium, 0);
    lv_obj_set_style_text_color(ui_ServiceDiscoveryStatusLabel,
                                lv_color_hex(WIFI_TEXT_COLOR), 0);
    lv_obj_align(ui_ServiceDiscoveryStatusLabel, LV_ALIGN_TOP_LEFT, 8, 76);

    ui_ServiceScanButton = lv_btn_create(voice_card);
    lv_obj_set_size(ui_ServiceScanButton, 248, 48);
    lv_obj_align(ui_ServiceScanButton, LV_ALIGN_TOP_MID, 0, 206);
    lv_obj_set_style_radius(ui_ServiceScanButton, 16, 0);
    lv_obj_set_style_bg_color(ui_ServiceScanButton,
                              lv_color_hex(WIFI_ACCENT_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_ServiceScanButton, LV_OPA_COVER, 0);
    lv_obj_clear_flag(ui_ServiceScanButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_ServiceScanLabel = lv_label_create(ui_ServiceScanButton);
    lv_label_set_text(ui_ServiceScanLabel, "SCAN AGAIN");
    lv_obj_set_style_text_font(ui_ServiceScanLabel, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(ui_ServiceScanLabel, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ui_ServiceScanLabel);

    lv_obj_t *token_hint = lv_label_create(voice_card);
    lv_label_set_text(token_hint,
                      "ASR, MCP and tools run on the server.\nConfigure Home Assistant in its WebUI.");
    lv_obj_set_width(token_hint, 248);
    lv_obj_set_style_text_align(token_hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(token_hint, &ui_font_Small, 0);
    lv_obj_set_style_text_color(token_hint, lv_color_hex(0x52778D), 0);
    lv_obj_align(token_hint, LV_ALIGN_TOP_MID, 0, 270);

    lv_obj_add_event_cb(ui_ServiceScanButton, ui_event_ServiceScanButton,
                        LV_EVENT_ALL, NULL);
}

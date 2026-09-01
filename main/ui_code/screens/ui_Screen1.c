#include "../ui.h"

#define HOME_BG_COLOR 0xDDF4FF
#define HOME_TEXT_COLOR 0x174A68

static lv_point_t s_timer_minute_hand[] = {{13, 13}, {13, 5}};
static lv_point_t s_timer_hour_hand[] = {{13, 13}, {20, 13}};

static void style_home_round_button(lv_obj_t *button)
{
    lv_obj_set_size(button, 52, 52);
    lv_obj_set_style_radius(button, 26, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_70, 0);
    lv_obj_set_style_shadow_width(button, 12, 0);
    lv_obj_set_style_shadow_opa(button, LV_OPA_20, 0);
    lv_obj_set_style_shadow_color(button, lv_color_hex(0x4B98C4), 0);
    lv_obj_set_style_border_width(button, 0, 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

void ui_Screen1_screen_init(void)
{
    ui_Screen1 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Screen1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_Screen1, lv_color_hex(HOME_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_Screen1, LV_OPA_COVER, 0);

    ui_Image1 = lv_img_create(ui_Screen1);
    lv_img_set_src(ui_Image1, &ui_img_logo);
    lv_obj_center(ui_Image1);
    lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(ui_Image1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_move_background(ui_Image1);
    ui_Label2 = NULL;

    ui_Button1 = lv_btn_create(ui_Screen1);
    lv_obj_align(ui_Button1, LV_ALIGN_TOP_LEFT, 14, 14);
    style_home_round_button(ui_Button1);
    lv_obj_clear_flag(ui_Button1, LV_OBJ_FLAG_CLICKABLE);

    ui_Label1 = lv_label_create(ui_Button1);
    lv_label_set_text(ui_Label1, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(ui_Label1, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(ui_Label1, lv_color_hex(0x7395AA), 0);
    lv_obj_center(ui_Label1);

    ui_WifiCrossLabel = lv_label_create(ui_Screen1);
    lv_label_set_text(ui_WifiCrossLabel, LV_SYMBOL_CLOSE);
    lv_obj_set_style_text_color(ui_WifiCrossLabel, lv_color_hex(0xE53935), 0);
    lv_obj_set_style_text_font(ui_WifiCrossLabel, LV_FONT_DEFAULT, 0);
    lv_obj_align(ui_WifiCrossLabel, LV_ALIGN_TOP_LEFT, 55, 49);

    ui_WifiStateLabel = NULL;

    ui_TimerButton = lv_btn_create(ui_Screen1);
    lv_obj_align(ui_TimerButton, LV_ALIGN_TOP_MID, 0, 14);
    style_home_round_button(ui_TimerButton);

    lv_obj_t *timer_face = lv_obj_create(ui_TimerButton);
    lv_obj_set_size(timer_face, 28, 28);
    lv_obj_center(timer_face);
    lv_obj_set_style_radius(timer_face, 14, 0);
    lv_obj_set_style_bg_opa(timer_face, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(timer_face, 2, 0);
    lv_obj_set_style_border_color(timer_face, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_set_style_pad_all(timer_face, 0, 0);
    lv_obj_clear_flag(timer_face,
                      LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *minute_hand = lv_line_create(timer_face);
    lv_line_set_points(minute_hand, s_timer_minute_hand, 2);
    lv_obj_set_style_line_width(minute_hand, 2, 0);
    lv_obj_set_style_line_rounded(minute_hand, true, 0);
    lv_obj_set_style_line_color(minute_hand, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_clear_flag(minute_hand, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *hour_hand = lv_line_create(timer_face);
    lv_line_set_points(hour_hand, s_timer_hour_hand, 2);
    lv_obj_set_style_line_width(hour_hand, 2, 0);
    lv_obj_set_style_line_rounded(hour_hand, true, 0);
    lv_obj_set_style_line_color(hour_hand, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_clear_flag(hour_hand, LV_OBJ_FLAG_CLICKABLE);

    ui_SettingsButton = lv_btn_create(ui_Screen1);
    lv_obj_align(ui_SettingsButton, LV_ALIGN_TOP_RIGHT, -14, 14);
    style_home_round_button(ui_SettingsButton);

    lv_obj_t *settings_icon = lv_label_create(ui_SettingsButton);
    lv_label_set_text(settings_icon, LV_SYMBOL_SETTINGS);
    lv_obj_set_style_text_color(settings_icon, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_center(settings_icon);

    ui_HourLabel = lv_label_create(ui_Screen1);
    lv_label_set_text(ui_HourLabel, "00");
    lv_obj_set_style_text_font(ui_HourLabel, &ui_font_Number, 0);
    lv_obj_set_style_text_color(ui_HourLabel, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_align(ui_HourLabel, LV_ALIGN_TOP_LEFT, 35, 145);

    lv_obj_t *colon = lv_label_create(ui_Screen1);
    lv_label_set_text(colon, ":");
    lv_obj_set_style_text_font(colon, &ui_font_Font32, 0);
    lv_obj_set_style_text_color(colon, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_align(colon, LV_ALIGN_TOP_MID, 0, 171);

    ui_MinuteLabel = lv_label_create(ui_Screen1);
    lv_label_set_text(ui_MinuteLabel, "00");
    lv_obj_set_style_text_font(ui_MinuteLabel, &ui_font_Number, 0);
    lv_obj_set_style_text_color(ui_MinuteLabel, lv_color_hex(HOME_TEXT_COLOR), 0);
    lv_obj_align(ui_MinuteLabel, LV_ALIGN_TOP_RIGHT, -35, 145);

    ui_DateLabel = lv_label_create(ui_Screen1);
    lv_label_set_text(ui_DateLabel, "Waiting for network time");
    lv_obj_set_style_text_font(ui_DateLabel, &ui_font_Big, 0);
    lv_obj_set_style_text_color(ui_DateLabel, lv_color_hex(0x426B82), 0);
    lv_obj_align(ui_DateLabel, LV_ALIGN_TOP_MID, 0, 270);

    ui_VoiceButton = lv_btn_create(ui_Screen1);
    lv_obj_set_size(ui_VoiceButton, 60, 60);
    lv_obj_align(ui_VoiceButton, LV_ALIGN_BOTTOM_MID, 0, -22);
    lv_obj_set_style_radius(ui_VoiceButton, 30, 0);
    lv_obj_set_style_bg_color(ui_VoiceButton, lv_color_hex(0x6B57C8), 0);
    lv_obj_set_style_bg_opa(ui_VoiceButton, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ui_VoiceButton, 3, 0);
    lv_obj_set_style_border_color(ui_VoiceButton, lv_color_hex(0xBEB2F2), 0);
    lv_obj_clear_flag(ui_VoiceButton, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *voice_mic = lv_obj_create(ui_VoiceButton);
    lv_obj_set_size(voice_mic, 14, 24);
    lv_obj_align(voice_mic, LV_ALIGN_CENTER, 0, -5);
    lv_obj_set_style_radius(voice_mic, 7, 0);
    lv_obj_set_style_bg_opa(voice_mic, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(voice_mic, 2, 0);
    lv_obj_set_style_border_color(voice_mic, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_pad_all(voice_mic, 0, 0);
    lv_obj_clear_flag(voice_mic, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(voice_mic, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *voice_stem = lv_obj_create(ui_VoiceButton);
    lv_obj_set_size(voice_stem, 3, 8);
    lv_obj_align(voice_stem, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_radius(voice_stem, 1, 0);
    lv_obj_set_style_bg_color(voice_stem, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(voice_stem, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(voice_stem, 0, 0);
    lv_obj_set_style_pad_all(voice_stem, 0, 0);
    lv_obj_clear_flag(voice_stem, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(voice_stem, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *voice_base = lv_obj_create(ui_VoiceButton);
    lv_obj_set_size(voice_base, 18, 3);
    lv_obj_align(voice_base, LV_ALIGN_CENTER, 0, 15);
    lv_obj_set_style_radius(voice_base, 1, 0);
    lv_obj_set_style_bg_color(voice_base, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(voice_base, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(voice_base, 0, 0);
    lv_obj_set_style_pad_all(voice_base, 0, 0);
    lv_obj_clear_flag(voice_base, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(voice_base, LV_OBJ_FLAG_CLICKABLE);

    ui_VoiceCaption = NULL;

    lv_obj_add_event_cb(ui_Screen1, ui_event_Screen1, LV_EVENT_SCREEN_LOAD_START, NULL);
    lv_obj_add_event_cb(ui_SettingsButton, ui_event_SettingsButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TimerButton, ui_event_TimerButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_VoiceButton, ui_event_VoiceButton, LV_EVENT_ALL, NULL);
}

#include "../ui.h"

#define VOICE_BG_COLOR 0xF1ECFF
#define VOICE_TEXT_COLOR 0x30245B
#define VOICE_MUTED_COLOR 0x71668D
#define VOICE_ACCENT_COLOR 0x6B57C8

static void style_round_button(lv_obj_t *button)
{
    lv_obj_set_style_radius(button, 22, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_80, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_border_color(button, lv_color_hex(0xD5CCF4), 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

static void create_microphone_icon(lv_obj_t *parent)
{
    lv_obj_t *capsule = lv_obj_create(parent);
    lv_obj_set_size(capsule, 14, 24);
    lv_obj_align(capsule, LV_ALIGN_CENTER, 0, -5);
    lv_obj_set_style_radius(capsule, 7, 0);
    lv_obj_set_style_bg_opa(capsule, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(capsule, 2, 0);
    lv_obj_set_style_border_color(capsule, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_pad_all(capsule, 0, 0);
    lv_obj_clear_flag(capsule, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *stem = lv_obj_create(parent);
    lv_obj_set_size(stem, 3, 8);
    lv_obj_align(stem, LV_ALIGN_CENTER, 0, 10);
    lv_obj_set_style_radius(stem, 1, 0);
    lv_obj_set_style_bg_color(stem, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(stem, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(stem, 0, 0);
    lv_obj_set_style_pad_all(stem, 0, 0);
    lv_obj_clear_flag(stem, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *base = lv_obj_create(parent);
    lv_obj_set_size(base, 18, 3);
    lv_obj_align(base, LV_ALIGN_CENTER, 0, 15);
    lv_obj_set_style_radius(base, 1, 0);
    lv_obj_set_style_bg_color(base, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(base, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(base, 0, 0);
    lv_obj_set_style_pad_all(base, 0, 0);
    lv_obj_clear_flag(base, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
}

void ui_Conversation_screen_init(void)
{
    ui_ConversationScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_ConversationScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_ConversationScreen,
                              lv_color_hex(VOICE_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_ConversationScreen, LV_OPA_COVER, 0);

    ui_ConversationBackButton = lv_btn_create(ui_ConversationScreen);
    lv_obj_set_size(ui_ConversationBackButton, 44, 44);
    lv_obj_align(ui_ConversationBackButton, LV_ALIGN_TOP_LEFT, 12, 10);
    style_round_button(ui_ConversationBackButton);
    lv_obj_t *back_icon = lv_label_create(ui_ConversationBackButton);
    lv_label_set_text(back_icon, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(back_icon, lv_color_hex(VOICE_TEXT_COLOR), 0);
    lv_obj_center(back_icon);

    lv_obj_t *title = lv_label_create(ui_ConversationScreen);
    lv_label_set_text(title, "Voice Conversation");
    lv_obj_set_style_text_font(title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(VOICE_TEXT_COLOR), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 14, 20);

    ui_ConversationStatusLabel = lv_label_create(ui_ConversationScreen);
    lv_label_set_text(ui_ConversationStatusLabel, "Ready");
    lv_obj_set_width(ui_ConversationStatusLabel, 292);
    lv_obj_set_style_text_align(ui_ConversationStatusLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ui_ConversationStatusLabel, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(ui_ConversationStatusLabel,
                                lv_color_hex(VOICE_MUTED_COLOR), 0);
    lv_obj_align(ui_ConversationStatusLabel, LV_ALIGN_TOP_MID, 0, 64);

    ui_ConversationBody = lv_obj_create(ui_ConversationScreen);
    lv_obj_set_size(ui_ConversationBody, 292, 304);
    lv_obj_align(ui_ConversationBody, LV_ALIGN_TOP_MID, 0, 88);
    lv_obj_set_style_radius(ui_ConversationBody, 20, 0);
    lv_obj_set_style_border_width(ui_ConversationBody, 1, 0);
    lv_obj_set_style_border_color(ui_ConversationBody, lv_color_hex(0xD5CCF4), 0);
    lv_obj_set_style_bg_color(ui_ConversationBody, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui_ConversationBody, LV_OPA_90, 0);
    lv_obj_set_style_pad_all(ui_ConversationBody, 14, 0);
    lv_obj_set_style_pad_row(ui_ConversationBody, 7, 0);
    lv_obj_set_flex_flow(ui_ConversationBody, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(ui_ConversationBody, LV_DIR_VER);

    lv_obj_t *user_caption = lv_label_create(ui_ConversationBody);
    lv_label_set_text(user_caption, "YOU");
    lv_obj_set_style_text_font(user_caption, &ui_font_Small, 0);
    lv_obj_set_style_text_color(user_caption, lv_color_hex(VOICE_ACCENT_COLOR), 0);

    ui_ConversationUserText = lv_label_create(ui_ConversationBody);
    lv_label_set_text(ui_ConversationUserText, "Tap the microphone and speak.");
    lv_obj_set_width(ui_ConversationUserText, 258);
    lv_label_set_long_mode(ui_ConversationUserText, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(ui_ConversationUserText, &ui_font_Chinese14, 0);
    lv_obj_set_style_text_color(ui_ConversationUserText,
                                lv_color_hex(VOICE_TEXT_COLOR), 0);

    lv_obj_t *divider = lv_obj_create(ui_ConversationBody);
    lv_obj_set_size(divider, 258, 1);
    lv_obj_set_style_bg_color(divider, lv_color_hex(0xDED8F1), 0);
    lv_obj_set_style_bg_opa(divider, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(divider, 0, 0);
    lv_obj_set_style_pad_all(divider, 0, 0);
    lv_obj_clear_flag(divider, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *assistant_caption = lv_label_create(ui_ConversationBody);
    lv_label_set_text(assistant_caption, "ASSISTANT");
    lv_obj_set_style_text_font(assistant_caption, &ui_font_Small, 0);
    lv_obj_set_style_text_color(assistant_caption, lv_color_hex(0x2188C9), 0);

    ui_ConversationAssistantText = lv_label_create(ui_ConversationBody);
    lv_label_set_text(ui_ConversationAssistantText, "The reply will appear here.");
    lv_obj_set_width(ui_ConversationAssistantText, 258);
    lv_label_set_long_mode(ui_ConversationAssistantText, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(ui_ConversationAssistantText, &ui_font_Chinese14, 0);
    lv_obj_set_style_text_color(ui_ConversationAssistantText,
                                lv_color_hex(VOICE_TEXT_COLOR), 0);

    ui_ConversationMicButton = lv_btn_create(ui_ConversationScreen);
    lv_obj_set_size(ui_ConversationMicButton, 62, 62);
    lv_obj_align(ui_ConversationMicButton, LV_ALIGN_BOTTOM_MID, 0, -17);
    lv_obj_set_style_radius(ui_ConversationMicButton, 31, 0);
    lv_obj_set_style_bg_color(ui_ConversationMicButton,
                              lv_color_hex(VOICE_ACCENT_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_ConversationMicButton, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ui_ConversationMicButton, 3, 0);
    lv_obj_set_style_border_color(ui_ConversationMicButton,
                                  lv_color_hex(0xBEB2F2), 0);
    lv_obj_clear_flag(ui_ConversationMicButton, LV_OBJ_FLAG_SCROLLABLE);
    create_microphone_icon(ui_ConversationMicButton);

    ui_ConversationMicCaption = lv_label_create(ui_ConversationScreen);
    lv_label_set_text(ui_ConversationMicCaption, "Tap to talk");
    lv_obj_set_width(ui_ConversationMicCaption, 100);
    lv_obj_set_style_text_align(ui_ConversationMicCaption, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ui_ConversationMicCaption, &ui_font_Small, 0);
    lv_obj_set_style_text_color(ui_ConversationMicCaption,
                                lv_color_hex(VOICE_MUTED_COLOR), 0);
    lv_obj_align(ui_ConversationMicCaption, LV_ALIGN_BOTTOM_MID, 0, -1);

    lv_obj_add_event_cb(ui_ConversationBackButton,
                        ui_event_ConversationBackButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ConversationMicButton,
                        ui_event_ConversationMicButton, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_ConversationScreen,
                        ui_event_ConversationScreen, LV_EVENT_ALL, NULL);
}

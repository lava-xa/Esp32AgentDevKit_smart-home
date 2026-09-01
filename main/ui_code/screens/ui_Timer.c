#include "../ui.h"

#define TIMER_BG_COLOR 0xEAF7FD
#define TIMER_TEXT_COLOR 0x174A68
#define TIMER_MUTED_COLOR 0x52778D
#define TIMER_ACCENT_COLOR 0x2188C9

static const char *s_hour_options =
    "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";
static const char *s_minute_second_options =
    "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59";

static void style_round_button(lv_obj_t *button)
{
    lv_obj_set_style_radius(button, 22, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_80, 0);
    lv_obj_set_style_border_width(button, 1, 0);
    lv_obj_set_style_border_color(button, lv_color_hex(0xB9DDEB), 0);
    lv_obj_clear_flag(button, LV_OBJ_FLAG_SCROLLABLE);
}

static lv_obj_t *create_time_roller(lv_obj_t *parent, const char *options,
                                    lv_coord_t x)
{
    lv_obj_t *roller = lv_roller_create(parent);
    lv_roller_set_options(roller, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(roller, 3);
    lv_obj_set_size(roller, 72, 72);
    lv_obj_align(roller, LV_ALIGN_TOP_MID, x, 6);
    lv_obj_set_style_radius(roller, 14, 0);
    lv_obj_set_style_border_width(roller, 0, 0);
    lv_obj_set_style_bg_color(roller, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(roller, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(roller, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(roller, lv_color_hex(TIMER_MUTED_COLOR), 0);
    lv_obj_set_style_bg_color(roller, lv_color_hex(TIMER_ACCENT_COLOR),
                              LV_PART_SELECTED);
    lv_obj_set_style_text_color(roller, lv_color_hex(0xFFFFFF),
                                LV_PART_SELECTED);
    return roller;
}

static void create_picker_caption(lv_obj_t *parent, const char *text,
                                  lv_coord_t x)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &ui_font_Small, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(TIMER_MUTED_COLOR), 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, x, 82);
}

void ui_Timer_screen_init(void)
{
    ui_TimerScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_TimerScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_TimerScreen, lv_color_hex(TIMER_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_TimerScreen, LV_OPA_COVER, 0);

    ui_TimerBackButton = lv_btn_create(ui_TimerScreen);
    lv_obj_set_size(ui_TimerBackButton, 44, 44);
    lv_obj_align(ui_TimerBackButton, LV_ALIGN_TOP_LEFT, 12, 10);
    style_round_button(ui_TimerBackButton);
    lv_obj_t *back_icon = lv_label_create(ui_TimerBackButton);
    lv_label_set_text(back_icon, LV_SYMBOL_LEFT);
    lv_obj_set_style_text_color(back_icon, lv_color_hex(TIMER_TEXT_COLOR), 0);
    lv_obj_center(back_icon);

    lv_obj_t *title = lv_label_create(ui_TimerScreen);
    lv_label_set_text(title, "Timer");
    lv_obj_set_style_text_font(title, &ui_font_Font22, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(TIMER_TEXT_COLOR), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    ui_TimerStatusLabel = lv_label_create(ui_TimerScreen);
    lv_label_set_text(ui_TimerStatusLabel, "Set a duration");
    lv_obj_set_width(ui_TimerStatusLabel, 280);
    lv_obj_set_style_text_align(ui_TimerStatusLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ui_TimerStatusLabel, &ui_font_Medium, 0);
    lv_obj_set_style_text_color(ui_TimerStatusLabel,
                                lv_color_hex(TIMER_MUTED_COLOR), 0);
    lv_obj_align(ui_TimerStatusLabel, LV_ALIGN_TOP_MID, 0, 67);

    ui_TimerProgressArc = lv_arc_create(ui_TimerScreen);
    lv_obj_set_size(ui_TimerProgressArc, 190, 190);
    lv_obj_align(ui_TimerProgressArc, LV_ALIGN_TOP_MID, 0, 88);
    lv_arc_set_range(ui_TimerProgressArc, 0, 1000);
    lv_arc_set_value(ui_TimerProgressArc, 1000);
    lv_arc_set_rotation(ui_TimerProgressArc, 270);
    lv_arc_set_bg_angles(ui_TimerProgressArc, 0, 360);
    lv_obj_set_style_arc_width(ui_TimerProgressArc, 14, LV_PART_MAIN);
    lv_obj_set_style_arc_color(ui_TimerProgressArc, lv_color_hex(0xC9E7F2),
                               LV_PART_MAIN);
    lv_obj_set_style_arc_width(ui_TimerProgressArc, 14, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ui_TimerProgressArc,
                               lv_color_hex(TIMER_ACCENT_COLOR),
                               LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(ui_TimerProgressArc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_clear_flag(ui_TimerProgressArc,
                      LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    ui_TimerTimeLabel = lv_label_create(ui_TimerScreen);
    lv_label_set_text(ui_TimerTimeLabel, "00:05:00");
    lv_obj_set_width(ui_TimerTimeLabel, 170);
    lv_obj_set_style_text_align(ui_TimerTimeLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(ui_TimerTimeLabel, &ui_font_Font32, 0);
    lv_obj_set_style_text_color(ui_TimerTimeLabel,
                                lv_color_hex(TIMER_TEXT_COLOR), 0);
    lv_obj_align(ui_TimerTimeLabel, LV_ALIGN_TOP_MID, 0, 164);

    ui_TimerPickerPanel = lv_obj_create(ui_TimerScreen);
    lv_obj_set_size(ui_TimerPickerPanel, 292, 108);
    lv_obj_align(ui_TimerPickerPanel, LV_ALIGN_TOP_MID, 0, 292);
    lv_obj_set_style_radius(ui_TimerPickerPanel, 18, 0);
    lv_obj_set_style_border_width(ui_TimerPickerPanel, 1, 0);
    lv_obj_set_style_border_color(ui_TimerPickerPanel,
                                  lv_color_hex(0xB9DDEB), 0);
    lv_obj_set_style_bg_color(ui_TimerPickerPanel, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(ui_TimerPickerPanel, LV_OPA_70, 0);
    lv_obj_set_style_pad_all(ui_TimerPickerPanel, 0, 0);
    lv_obj_clear_flag(ui_TimerPickerPanel, LV_OBJ_FLAG_SCROLLABLE);

    ui_TimerHoursRoller = create_time_roller(ui_TimerPickerPanel,
                                             s_hour_options, -90);
    ui_TimerMinutesRoller = create_time_roller(ui_TimerPickerPanel,
                                               s_minute_second_options, 0);
    ui_TimerSecondsRoller = create_time_roller(ui_TimerPickerPanel,
                                               s_minute_second_options, 90);
    lv_roller_set_selected(ui_TimerMinutesRoller, 5, LV_ANIM_OFF);
    create_picker_caption(ui_TimerPickerPanel, "HOUR", -90);
    create_picker_caption(ui_TimerPickerPanel, "MIN", 0);
    create_picker_caption(ui_TimerPickerPanel, "SEC", 90);

    ui_TimerStartButton = lv_btn_create(ui_TimerScreen);
    lv_obj_set_size(ui_TimerStartButton, 184, 50);
    lv_obj_align(ui_TimerStartButton, LV_ALIGN_BOTTOM_LEFT, 12, -14);
    lv_obj_set_style_radius(ui_TimerStartButton, 17, 0);
    lv_obj_set_style_bg_color(ui_TimerStartButton,
                              lv_color_hex(TIMER_ACCENT_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_TimerStartButton, LV_OPA_COVER, 0);
    lv_obj_clear_flag(ui_TimerStartButton, LV_OBJ_FLAG_SCROLLABLE);
    ui_TimerStartLabel = lv_label_create(ui_TimerStartButton);
    lv_label_set_text(ui_TimerStartLabel, LV_SYMBOL_PLAY "  START");
    lv_obj_set_style_text_font(ui_TimerStartLabel, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(ui_TimerStartLabel, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(ui_TimerStartLabel);

    ui_TimerResetButton = lv_btn_create(ui_TimerScreen);
    lv_obj_set_size(ui_TimerResetButton, 100, 50);
    lv_obj_align(ui_TimerResetButton, LV_ALIGN_BOTTOM_RIGHT, -12, -14);
    style_round_button(ui_TimerResetButton);
    lv_obj_t *reset_label = lv_label_create(ui_TimerResetButton);
    lv_label_set_text(reset_label, LV_SYMBOL_REFRESH "  RESET");
    lv_obj_set_style_text_font(reset_label, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(reset_label, lv_color_hex(TIMER_TEXT_COLOR), 0);
    lv_obj_center(reset_label);

    lv_obj_add_event_cb(ui_TimerBackButton, ui_event_TimerBackButton,
                        LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TimerStartButton, ui_event_TimerStartButton,
                        LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TimerResetButton, ui_event_TimerResetButton,
                        LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_TimerHoursRoller, ui_event_TimerRoller,
                        LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_TimerMinutesRoller, ui_event_TimerRoller,
                        LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_TimerSecondsRoller, ui_event_TimerRoller,
                        LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(ui_TimerScreen, ui_event_TimerScreen,
                        LV_EVENT_SCREEN_LOADED, NULL);
}

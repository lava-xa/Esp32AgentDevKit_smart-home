#include "../ui.h"

#define SPLASH_BG_COLOR 0x000000

void ui_Splash_screen_init(void)
{
    ui_SplashScreen = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_SplashScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_SplashScreen, lv_color_hex(SPLASH_BG_COLOR), 0);
    lv_obj_set_style_bg_opa(ui_SplashScreen, LV_OPA_COVER, 0);

    lv_obj_t *brand = lv_label_create(ui_SplashScreen);
    lv_label_set_text(brand, "MaiMai");
    lv_obj_set_style_text_font(brand, &ui_font_Font32, 0);
    lv_obj_set_style_text_color(brand, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_letter_space(brand, 3, 0);
    lv_obj_center(brand);
}

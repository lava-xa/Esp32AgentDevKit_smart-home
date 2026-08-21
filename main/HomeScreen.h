#ifndef HOME_SCREEN_H
#define HOME_SCREEN_H

#include <stdbool.h>
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

void home_screen_init(void);
/** Reset idle time and restore the user's configured screen brightness. */
void home_screen_wake_display(void);
void home_screen_network_ready(void);
void home_screen_set_wifi_connected(bool connected);
void home_screen_set_background(bool use_image, lv_color_t color);
void home_screen_apply_background(void);
bool home_screen_uses_image_background(void);
lv_color_t home_screen_get_background_color(void);

#ifdef __cplusplus
}
#endif

#endif

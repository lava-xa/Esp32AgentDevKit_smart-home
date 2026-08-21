#include "../ui.h"

#define LOGO_WIDTH 320
#define LOGO_HEIGHT 480
#define LOGO_DATA_SIZE (LOGO_WIDTH * LOGO_HEIGHT * 2)

extern const uint8_t logo_rgb565_start[] asm("_binary_logo_rgb565_bin_start");

const lv_img_dsc_t ui_img_logo = {
    .header.always_zero = 0,
    .header.w = LOGO_WIDTH,
    .header.h = LOGO_HEIGHT,
    .data_size = LOGO_DATA_SIZE,
    .header.cf = LV_IMG_CF_TRUE_COLOR,
    .data = logo_rgb565_start,
};

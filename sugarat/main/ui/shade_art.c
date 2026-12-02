#include "shade_art.h"

#include "art_asset.h"
#include "ui_theme.h"

enum { ART_STRIDE = UI_SIZE * sizeof(uint16_t), ART_BYTES = UI_SIZE * ART_STRIDE };

#if defined(ESP_PLATFORM)
extern const uint8_t wing_pixels[] asm("_binary_shade_wings_rgb565_start");
#else
_Alignas(LV_DRAW_BUF_ALIGN) static uint8_t wing_pixels[ART_BYTES];
#endif

/* Expanded once from the original wing print with LVGL's RGB565 resampler. */
static const lv_image_dsc_t wing_art = {
    .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
               .w = UI_SIZE, .h = UI_SIZE, .stride = ART_STRIDE},
    .data_size = ART_BYTES, .data = wing_pixels,
};

void sa_shade_background(lv_obj_t *page)
{
#if !defined(ESP_PLATFORM)
    if (!ui_read_art(SUGARAT_ART_DIR "/shade_wings.rgb565", wing_pixels, sizeof(wing_pixels))) return;
#endif
    lv_obj_t *image = lv_image_create(page);
    lv_image_set_src(image, &wing_art);
    lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(image, LV_OBJ_FLAG_IGNORE_LAYOUT);
}

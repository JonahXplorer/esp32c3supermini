#pragma once
#include "src/font/lv_font_fmt_txt.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(SUGARAT_NATIVE_AMOLED_UI)
#define SA_SMALL_FONT       (&lv_font_montserrat_14)
#define SA_BODY_FONT        (&lv_font_montserrat_16)
#define SA_TITLE_FONT       (&lv_font_montserrat_16)
#define SA_DIALOG_FONT      (&lv_font_montserrat_16)
#define SA_NUMBER_FONT      (&lv_font_montserrat_24)
#define SA_SHADE_TITLE_FONT (&lv_font_montserrat_24)
#else
/* Keep the hardware's Montserrat symbols available through LVGL's fallback chain. */
LV_FONT_DECLARE(sa_nunito_14)
LV_FONT_DECLARE(sa_nunito_16)
LV_FONT_DECLARE(sa_fredoka_24)
LV_FONT_DECLARE(sa_fredoka_28)
LV_FONT_DECLARE(sa_fredoka_40)

#define SA_SMALL_FONT  (&sa_nunito_14)
#define SA_BODY_FONT   (&sa_nunito_16)
#define SA_TITLE_FONT  (&sa_fredoka_24)
#define SA_NUMBER_FONT (&sa_fredoka_28)
#define SA_CODE_FONT        (&sa_fredoka_40)
#define SA_DIALOG_FONT      SA_TITLE_FONT
#define SA_SHADE_TITLE_FONT SA_TITLE_FONT
#endif

#ifdef __cplusplus
}
#endif

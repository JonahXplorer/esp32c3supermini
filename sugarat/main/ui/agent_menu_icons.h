#pragma once
#include "lvgl.h"

/* The secondary menus retain the AMOLED variant's built-in symbols. */
#if defined(SUGARAT_NATIVE_AMOLED_UI)
#define SA_ICON_BACK LV_SYMBOL_LEFT
#define SA_ICON_NEXT LV_SYMBOL_RIGHT
#define SA_ICON_SETTINGS LV_SYMBOL_SETTINGS
#define SA_ICON_MANUAL LV_SYMBOL_SHUFFLE
#define SA_ICON_MANUAL_ROW LV_SYMBOL_LIST
#define SA_ICON_NETWORK LV_SYMBOL_WIFI
#define SA_ICON_END LV_SYMBOL_CALL
#define SA_ICON_VOLUME LV_SYMBOL_VOLUME_MAX
#define SA_ICON_BRIGHTNESS LV_SYMBOL_EYE_OPEN
#define SA_ICON_CONVERSATIONS LV_SYMBOL_EDIT
#define SA_ICON_ADD LV_SYMBOL_PLUS
#define SA_ICON_REFRESH LV_SYMBOL_REFRESH
#define SA_ICON_REMOVE LV_SYMBOL_TRASH
#define SA_ICON_LIGHT LV_SYMBOL_EYE_OPEN
#define SA_ICON_CHECK LV_SYMBOL_OK
#define SA_MENU_ICON_FONT (&lv_font_montserrat_16)
#define SA_SHADE_ICON_FONT (&lv_font_montserrat_24)
#else
LV_FONT_DECLARE(sa_menu_icons_20)
LV_FONT_DECLARE(sa_menu_icons_28)
#define SA_MENU_ICON_FONT (&sa_menu_icons_20)
#define SA_SHADE_ICON_FONT (&sa_menu_icons_28)
#define SA_ICON_BACK "\xee\x80\x80"
#define SA_ICON_NEXT "\xee\x80\x81"
#define SA_ICON_SETTINGS "\xee\x80\x82"
#define SA_ICON_MANUAL "\xee\x80\x83"
#define SA_ICON_MANUAL_ROW SA_ICON_MANUAL
#define SA_ICON_NETWORK "\xee\x80\x84"
#define SA_ICON_END "\xee\x80\x85"
#define SA_ICON_VOLUME "\xee\x80\x86"
#define SA_ICON_BRIGHTNESS "\xee\x80\x87"
#define SA_ICON_CONVERSATIONS "\xee\x80\x88"
#define SA_ICON_ADD "\xee\x80\x89"
#define SA_ICON_REFRESH "\xee\x80\x8a"
#define SA_ICON_REMOVE "\xee\x80\x8b"
#define SA_ICON_LIGHT "\xee\x80\x8c"
#define SA_ICON_CHECK "\xee\x80\x8d"
#endif

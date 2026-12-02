#pragma once

#if defined(SUGARAT_NATIVE_AMOLED_UI)
/* Resolve the shared widget roles to the AMOLED palette on that board. */
#define SA_PAPER            PANEL
#define SA_INK              TEXT
#define SA_MUTED            MUTED
#define SA_LINE             EDGE
#define SA_TRACK            TRACK
#define SA_LEVEL_TRACK      PANEL
#define SA_LEVEL_ICON_BG    BG
#define SA_LEVEL_ICON       TEXT
#define SA_ADJUSTMENT_RADIUS 20
#define SA_SLIDER_KNOB      TEXT
#define SA_ANGLE_SLIDER     TEAL
#define SA_SPEED_SLIDER     LILAC
#define SA_DIALOG_SCRIM     BG
#define SA_DIALOG_OPA       LV_OPA_80
#define SA_CANCEL_FILL      EDGE
#define SA_PRIMARY_FILL     TEAL
#define SA_PRIMARY_TEXT     INK
#define SA_SHADE_TITLE_INK  TEXT
#define SA_VOLUME_FILL      TEAL
#define SA_BRIGHTNESS_FILL  UI_LEVEL_BRIGHTNESS_RGB
#define SA_STATUS           TEAL
#define SA_AMBER_INK        AMBER
#define SA_DANGER           RED
#else
/* Sugar At paper, indigo and the matte control-center swatches (sRGB). */
enum {
    SA_PAPER = 0xF6F3E9,
    SA_INK = 0x142F48,
    SA_NAVY = 0x123352,
    SA_MUTED = 0x55666C,
    SA_LINE = 0xC5C9C4,
    SA_BLUE = 0xB5CBD6,
    SA_SAGE = 0xD1D6AD,
    SA_ROSE = 0xE8BEB3,
    SA_DANGER = 0x914B45,
    SA_TRACK = 0xDEDFD7,
    SA_SHADE = 0x19394E,
    SA_SHADE_TOP = 0x32576B,
    SA_SHADE_DISABLED = 0x294858,
    SA_SHADE_MUTED = 0xB8CBD2,
    SA_TILE_PAPER = 0xE8E6DD,
    SA_SLIDER = 0x6C91A1,
    SA_STATUS = 0x42686D,
    SA_AMBER_INK = 0x86602D,
};

#define SA_LEVEL_TRACK      SA_TRACK
#define SA_LEVEL_ICON_BG    SA_PAPER
#define SA_LEVEL_ICON       SA_NAVY
#define SA_ADJUSTMENT_RADIUS 0
#define SA_SLIDER_KNOB      SA_NAVY
#define SA_ANGLE_SLIDER     SA_SLIDER
#define SA_SPEED_SLIDER     SA_SLIDER
#define SA_DIALOG_SCRIM     SA_INK
#define SA_DIALOG_OPA       LV_OPA_50
#define SA_CANCEL_FILL      SA_PAPER
#define SA_PRIMARY_FILL     SA_NAVY
#define SA_PRIMARY_TEXT     SA_PAPER
#define SA_SHADE_TITLE_INK  SA_PAPER
#define SA_VOLUME_FILL      SA_BLUE
#define SA_BRIGHTNESS_FILL  SA_SAGE
#endif

#include "home_screen.h"
#include "art_asset.h"
#include "ui_theme.h"
#include "brand_fonts.h"

#include <stdlib.h>
#include <string.h>

enum {
    IDLE_BYTES = UI_SIZE * UI_SIZE * 2,
    CORE_BYTES = UI_REACTOR_LIGHT_SIZE * UI_REACTOR_LIGHT_SIZE * 3,
    RING_BYTES = UI_REACTOR_RING_SIZE * UI_REACTOR_RING_SIZE * 3,
};

#if defined(ESP_PLATFORM)
extern const uint8_t idle_pixels[] asm("_binary_reactor_idle_rgb565_start");
extern const uint8_t core_pixels[] asm("_binary_reactor_core_rgb565a8_start");
extern const uint8_t ring_pixels[] asm("_binary_reactor_ring_rgb565a8_start");
#else
_Alignas(LV_DRAW_BUF_ALIGN) static uint8_t idle_pixels[IDLE_BYTES];
_Alignas(LV_DRAW_BUF_ALIGN) static uint8_t core_pixels[CORE_BYTES];
_Alignas(LV_DRAW_BUF_ALIGN) static uint8_t ring_pixels[RING_BYTES];
#endif

static const lv_image_dsc_t idle_art = {
    .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565,
               .w = UI_SIZE, .h = UI_SIZE, .stride = UI_SIZE * 2},
    .data_size = IDLE_BYTES, .data = idle_pixels,
};

static const lv_image_dsc_t core_art = {
    .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565A8,
               .w = UI_REACTOR_LIGHT_SIZE, .h = UI_REACTOR_LIGHT_SIZE, .stride = UI_REACTOR_LIGHT_SIZE * 2},
    .data_size = CORE_BYTES, .data = core_pixels,
};

static const lv_image_dsc_t ring_art = {
    .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_RGB565A8,
               .w = UI_REACTOR_RING_SIZE, .h = UI_REACTOR_RING_SIZE, .stride = UI_REACTOR_RING_SIZE * 2},
    .data_size = RING_BYTES, .data = ring_pixels,
};

typedef struct {
    lv_obj_t *image;
    uint8_t opacity;
    uint8_t target;
} reactor_light_t;

struct home_screen {
    lv_obj_t *root, *header;
    reactor_light_t core_light, ring_light;
    lv_obj_t *notice, *title, *code, *hint;
    bool visible;
};

static void apply_light(void *context, int32_t opacity)
{
    reactor_light_t *light = context;
    if (light->opacity == opacity) return;
    light->opacity = (uint8_t)opacity;
    lv_obj_set_style_image_opa(light->image, light->opacity, 0);
}

static void set_light(reactor_light_t *light, uint8_t target, bool visible, uint32_t rise_ms, uint32_t fall_ms)
{
    if (light->target == target) return;
    light->target = target;
    if (!visible) return;
    lv_anim_delete(light, apply_light);
    if (light->opacity == target) return;
    lv_anim_t motion;
    lv_anim_init(&motion);
    lv_anim_set_var(&motion, light);
    lv_anim_set_exec_cb(&motion, apply_light);
    lv_anim_set_values(&motion, light->opacity, target);
    lv_anim_set_duration(&motion, target > light->opacity ? rise_ms : fall_ms);
    lv_anim_set_path_cb(&motion, lv_anim_path_ease_out);
    lv_anim_start(&motion);
}

static void update_lights(home_screen_t *s, const home_snapshot_t *snapshot)
{
    const unsigned level = snapshot->level > 20 ? 20 : snapshot->level;
    uint8_t core = LV_OPA_TRANSP;
    uint8_t ring = LV_OPA_TRANSP;
    if (snapshot->call_active) {
        core = UI_REACTOR_CORE_LISTEN;
        if (snapshot->state == HOME_SPEAKING) {
            core = UI_REACTOR_CORE_REPLY;
            ring = (uint8_t)(UI_REACTOR_RING_REPLY + level * (UI_REACTOR_RING_PEAK - UI_REACTOR_RING_REPLY) / 20);
        } else if (snapshot->state == HOME_LISTENING) {
            ring = (uint8_t)(level * UI_REACTOR_RING_LISTEN / 20);
        }
    }
    set_light(&s->core_light, core, s->visible, UI_REACTOR_CORE_RISE_MS,
              snapshot->call_active ? UI_REACTOR_CORE_EASE_MS : UI_REACTOR_SHUTDOWN_MS);
    set_light(&s->ring_light, ring, s->visible, UI_REACTOR_RING_RISE_MS,
              snapshot->call_active ? UI_REACTOR_RING_EASE_MS : UI_REACTOR_SHUTDOWN_MS);
}

static lv_obj_t *make_light(lv_obj_t *parent, const lv_image_dsc_t *art)
{
    lv_obj_t *image = lv_image_create(parent);
    lv_image_set_src(image, art);
    lv_obj_set_pos(image, UI_CENTER - art->header.w / 2, UI_REACTOR_CENTER_Y - art->header.h / 2);
    lv_obj_set_style_image_opa(image, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE);
    return image;
}

static lv_obj_t *plain(lv_obj_t *parent, int x, int y, int w, int h)
{
    lv_obj_t *object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_size(object, w, h);
    return object;
}

static lv_obj_t *notice_label(lv_obj_t *notice, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(notice);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

static void set_hidden(lv_obj_t *object, bool hidden)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN) != hidden) {
        lv_obj_update_flag(object, LV_OBJ_FLAG_HIDDEN, hidden);
    }
}

static void set_text(lv_obj_t *label, const char *text)
{
    if (!text) text = "";
    if (strcmp(lv_label_get_text(label), text)) lv_label_set_text(label, text);
    set_hidden(label, !text[0]);
}

home_screen_t *home_screen_create(lv_obj_t *parent, home_action_cb_t on_action, void *context)
{
    (void)on_action;
    (void)context;
#if !defined(ESP_PLATFORM)
    if (!ui_read_art(SUGARAT_ART_DIR "/reactor_idle.rgb565", idle_pixels, sizeof(idle_pixels)) ||
        !ui_read_art(SUGARAT_ART_DIR "/reactor_core.rgb565a8", core_pixels, sizeof(core_pixels)) ||
        !ui_read_art(SUGARAT_ART_DIR "/reactor_ring.rgb565a8", ring_pixels, sizeof(ring_pixels))) return NULL;
#endif
    home_screen_t *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->visible = true;
    s->root = plain(parent, 0, 0, UI_SIZE, UI_SIZE);

    lv_obj_t *background = lv_image_create(s->root);
    lv_image_set_src(background, &idle_art);
    lv_obj_remove_flag(background, LV_OBJ_FLAG_CLICKABLE);
    s->core_light.image = make_light(s->root, &core_art);
    s->ring_light.image = make_light(s->root, &ring_art);

    s->notice = plain(s->root, 0, 0, UI_REACTOR_NOTICE_W, LV_SIZE_CONTENT);
    lv_obj_align(s->notice, LV_ALIGN_CENTER, 0, -4);
    lv_obj_set_style_radius(s->notice, UI_REACTOR_NOTICE_RADIUS, 0);
    lv_obj_set_style_bg_color(s->notice, lv_color_hex(UI_REACTOR_NOTICE_RGB), 0);
    lv_obj_set_style_bg_opa(s->notice, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(s->notice, UI_REACTOR_NOTICE_H_PAD, 0);
    lv_obj_set_style_pad_ver(s->notice, UI_REACTOR_NOTICE_V_PAD, 0);
    lv_obj_set_style_shadow_width(s->notice, 14, 0);
    lv_obj_set_style_shadow_offset_y(s->notice, 5, 0);
    lv_obj_set_style_shadow_color(s->notice, lv_color_hex(UI_REACTOR_NOTICE_SHADE_RGB), 0);
    lv_obj_set_style_shadow_opa(s->notice, LV_OPA_30, 0);
    lv_obj_set_style_pad_row(s->notice, UI_GAP, 0);
    lv_obj_set_flex_flow(s->notice, LV_FLEX_FLOW_COLUMN);
    s->title = notice_label(s->notice, SA_TITLE_FONT, lv_color_hex(UI_REACTOR_NOTICE_TITLE_RGB));
    s->code = notice_label(s->notice, SA_NUMBER_FONT, lv_color_hex(UI_REACTOR_NOTICE_CODE_RGB));
    lv_obj_set_style_text_letter_space(s->code, 2, 0);
    s->hint = notice_label(s->notice, SA_SMALL_FONT, lv_color_hex(UI_REACTOR_NOTICE_HINT_RGB));
    lv_obj_add_flag(s->notice, LV_OBJ_FLAG_HIDDEN);

    s->header = plain(s->root, 0, 0, UI_SIZE, UI_HEADER_H);
    lv_obj_t *handle = plain(s->header, UI_CENTER - UI_REACTOR_HANDLE_W / 2, UI_REACTOR_HANDLE_Y,
                             UI_REACTOR_HANDLE_W, UI_REACTOR_HANDLE_H);
    lv_obj_set_style_radius(handle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(handle, lv_color_hex(UI_REACTOR_GRAB_RGB), 0);
    lv_obj_set_style_bg_opa(handle, LV_OPA_70, 0);
    return s;
}

void home_screen_update(home_screen_t *s, const home_snapshot_t *snapshot)
{
    if (snapshot->show_notice) {
        set_text(s->title, snapshot->title);
        set_text(s->code, snapshot->activation_code);
        set_text(s->hint, snapshot->hint);
    }
    set_hidden(s->notice, !snapshot->show_notice);
    update_lights(s, snapshot);
}

void home_screen_set_visible(home_screen_t *s, bool visible)
{
    if (s->visible == visible) return;
    s->visible = visible;
    if (visible) {
        apply_light(&s->core_light, s->core_light.target);
        apply_light(&s->ring_light, s->ring_light.target);
    } else {
        lv_anim_delete(&s->core_light, apply_light);
        lv_anim_delete(&s->ring_light, apply_light);
    }
}

lv_obj_t *home_screen_header(home_screen_t *s) { return s->header; }

void home_screen_destroy(home_screen_t *s)
{
    if (!s) return;
    home_screen_set_visible(s, false);
    lv_obj_delete(s->root);
    free(s);
}

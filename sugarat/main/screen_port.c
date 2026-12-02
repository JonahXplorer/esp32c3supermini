#include "screen_port.h"

#include "board.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "lvgl.h"
#include "ui_theme.h"

enum {
    FRAME_PIXELS = SCREEN_SIZE * SCREEN_SIZE,
    TX_STACK_BYTES = 4096,
    REACTOR_STATS_FRAMES = 120,
    FULL_STATS_FRAMES = 16,
};
_Static_assert(sizeof(uint32_t) % LV_DRAW_BUF_STRIDE_ALIGN == 0,
               "The LCD expects tightly packed RGB565 rows");

static const char *TAG = "sugarat_display";
/* Partial invalidation with full-size storage: LVGL can fit a complete screen
 * in one submission and still draw only the area affected by an animation. */
static EXT_RAM_BSS_ATTR _Alignas(LV_DRAW_BUF_ALIGN) uint16_t draw_a[FRAME_PIXELS];
static EXT_RAM_BSS_ATTR _Alignas(LV_DRAW_BUF_ALIGN) uint16_t draw_b[FRAME_PIXELS];

typedef struct {
    lv_area_t area;
    uint8_t *pixels;
    int64_t render_started_us, submitted_us;
} frame_job_t;

static StaticQueue_t tx_queue;
static uint8_t tx_storage[sizeof(frame_job_t)];
static QueueHandle_t frames;
static StaticSemaphore_t tx_semaphore;
static SemaphoreHandle_t transfer_done;
static StaticTask_t tx_tcb;
static _Alignas(16) StackType_t tx_stack[TX_STACK_BYTES];
/* Read and written only by the UI task. The worker signals through the semaphore. */
static bool transfer_pending;
static int64_t render_start_us;
typedef struct {
    uint32_t frames, draw_us, send_us, max_us;
} refresh_stats_t;
static refresh_stats_t reactor_stats, full_stats;

static uint32_t tick_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

static void align_window(lv_event_t *event)
{
    lv_area_t *area = lv_event_get_param(event);
    // An even pixel count keeps each RGB565 row word aligned for the LCD SPI bus.
    area->x1 &= ~1;
    area->x2 |= 1;
}

static void render_begin(lv_event_t *event)
{
    (void)event;
    render_start_us = esp_timer_get_time();
}

static void record_refresh(const frame_job_t *job, const int64_t done_us)
{
    const lv_area_t *area = &job->area;
    const bool full = lv_area_get_width(area) == SCREEN_SIZE && lv_area_get_height(area) == SCREEN_SIZE;
    const bool reactor = area->x1 >= UI_REACTOR_LIGHT_ORIGIN - 2 && area->y1 >= UI_REACTOR_LIGHT_ORIGIN - 2 &&
                         area->x2 <= UI_SIZE - UI_REACTOR_LIGHT_ORIGIN + 1 &&
                         area->y2 <= UI_SIZE - UI_REACTOR_LIGHT_ORIGIN + 1 &&
                         lv_area_get_width(area) >= UI_REACTOR_RING_SIZE &&
                         lv_area_get_height(area) >= UI_REACTOR_RING_SIZE;
    if (!full && !reactor) return;

    refresh_stats_t *stats = full ? &full_stats : &reactor_stats;
    const uint32_t draw = (uint32_t)(job->submitted_us - job->render_started_us);
    const uint32_t send = (uint32_t)(done_us - job->submitted_us);
    stats->draw_us += draw;
    stats->send_us += send;
    if (draw + send > stats->max_us) stats->max_us = draw + send;
    if (++stats->frames < (full ? FULL_STATS_FRAMES : REACTOR_STATS_FRAMES)) return;
    ESP_LOGI(TAG, "%s refresh: draw_avg=%lu us send_avg=%lu us total_max=%lu us (%lu frames)",
             full ? "Full screen" : "Reactor", (unsigned long)(stats->draw_us / stats->frames),
             (unsigned long)(stats->send_us / stats->frames),
             (unsigned long)stats->max_us, (unsigned long)stats->frames);
    *stats = (refresh_stats_t){0};
}

static void transmit_frame(const frame_job_t *job)
{
    const lv_area_t *area = &job->area;
    const int width = lv_area_get_width(area);
    const int height = lv_area_get_height(area);
    // LVGL hands us a packed rectangle that it won't reuse until signalled.
    lv_draw_sw_rgb565_swap(job->pixels, width * height);
    const esp_err_t err = sugarat_display_write(area->x1, area->y1, width, height, job->pixels);
    const int64_t done_us = esp_timer_get_time();
    xSemaphoreGive(transfer_done);
    if (err == ESP_OK) record_refresh(job, done_us);
    else ESP_LOGE(TAG, "Display flush failed: %s", esp_err_to_name(err));
}

static void display_tx(void *context)
{
    (void)context;
    frame_job_t job;
    while (true) {
        if (xQueueReceive(frames, &job, portMAX_DELAY) == pdTRUE) transmit_frame(&job);
    }
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    const frame_job_t job = {.area = *area, .pixels = pixels, .render_started_us = render_start_us,
                             .submitted_us = esp_timer_get_time()};
    if (xQueueSend(frames, &job, portMAX_DELAY) == pdTRUE) {
        transfer_pending = true;
    } else {
        ESP_LOGE(TAG, "Failed to queue display frame");
        lv_display_flush_ready(display);
    }
}

static void wait_flush(lv_display_t *display)
{
    (void)display;
    if (transfer_pending) {
        xSemaphoreTake(transfer_done, portMAX_DELAY);
        transfer_pending = false;
    }
    // LVGL clears the flushing flag when this callback returns.
}

void screen_port_wait_idle(void)
{
    lv_display_t *display = lv_display_get_default();
    wait_flush(display);
    lv_display_flush_ready(display);
}

static void read_touch(lv_indev_t *input, lv_indev_data_t *data)
{
    (void)input;
    static lv_point_t last_point;
    static lv_indev_state_t last_state = LV_INDEV_STATE_RELEASED;
    bool pressed;
    int x, y;
    if (sugarat_touch_read(&pressed, &x, &y) == ESP_OK) {
        last_state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
        if (pressed) {
            last_point = (lv_point_t){.x = x, .y = y};
        }
    }
    data->point = last_point;
    data->state = last_state;
}

esp_err_t screen_port_init(bool touch_ready)
{
    lv_init();
    lv_tick_set_cb(tick_ms);
    lv_display_t *display = lv_display_create(SCREEN_SIZE, SCREEN_SIZE);
    if (!display) {
        return ESP_ERR_NO_MEM;
    }
    lv_display_set_theme(display, NULL);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display, draw_a, draw_b, sizeof(draw_a), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_add_event_cb(display, align_window, LV_EVENT_INVALIDATE_AREA, NULL);
    lv_display_add_event_cb(display, render_begin, LV_EVENT_RENDER_START, NULL);
    lv_display_set_flush_cb(display, flush);
    lv_display_set_flush_wait_cb(display, wait_flush);
    lv_timer_ready(lv_display_get_refr_timer(display));

    if (touch_ready) {
        lv_indev_t *input = lv_indev_create();
        if (!input) {
            return ESP_ERR_NO_MEM;
        }
        lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(input, read_touch);
    }
    frames = xQueueCreateStatic(1, sizeof(frame_job_t), tx_storage, &tx_queue);
    transfer_done = xSemaphoreCreateBinaryStatic(&tx_semaphore);
    if (!frames || !transfer_done ||
        !xTaskCreateStatic(display_tx, "sugarat_lcd", sizeof(tx_stack), NULL, 2, tx_stack, &tx_tcb)) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "PSRAM display double buffer: 2 x %u bytes", (unsigned)sizeof(draw_a));
    return ESP_OK;
}

/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Replaced for the offline seal-card milestone from Waveshare's
 * examples/esp-idf/02_lvgl_demo_v9/main/main.c at
 * e86eff98e8b63d84285a5c8a5b39cca1adde7815.
 */
#include "seal_controller.h"
#include "seal_runtime.h"

#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>

#define SEAL_INPUT_QUEUE_LENGTH 32U
#define SEAL_UI_POLL_MS 20U
#define SEAL_CONTROLLER_STACK 4096U
#define SEAL_CONTROLLER_PRIORITY 5U

static const char *const TAG = "seal_card";

typedef struct {
    lv_obj_t *screen;
    seal_snapshot_t latest_snapshot;
    bool has_snapshot;
    seal_presentation_t rendered_presentation;
    uint32_t rendered_generation;
    uint32_t visible_generation;
} seal_ui_t;

static QueueHandle_t s_input_queue;
static QueueHandle_t s_snapshot_queue;
static esp_timer_handle_t s_event_timer;
static seal_input_event_t s_timer_event;
static portMUX_TYPE s_adapter_mux = portMUX_INITIALIZER_UNLOCKED;
static seal_ui_t s_ui;
static uint32_t s_callback_drop_count;
static bool s_touch_enqueue_pending;
static seal_input_event_t s_pending_touch;
static bool s_timeout_enqueue_deferred;
static seal_input_event_t s_deferred_timeout;
static bool (*volatile s_interruption_seam)(void);

static uint64_t monotonic_ms(void)
{
    return (uint64_t)esp_timer_get_time() / UINT64_C(1000);
}

static bool enqueue_input(seal_input_event_t event)
{
    if (xQueueSend(s_input_queue, &event, 0) != pdPASS) {
        ESP_LOGE(TAG, "event queue full: %s", seal_input_name(event.kind));
        return false;
    }
    return true;
}

static bool enqueue_input_from_callback(seal_input_event_t event)
{
    if (xQueueSend(s_input_queue, &event, 0) == pdPASS) {
        return true;
    }

    // Callback stays constant-time; the serialized task reports the drop.
    taskENTER_CRITICAL(&s_adapter_mux);
    ++s_callback_drop_count;
    taskEXIT_CRITICAL(&s_adapter_mux);
    return false;
}

static uint32_t visible_offer_generation(void)
{
    uint32_t generation;
    taskENTER_CRITICAL(&s_adapter_mux);
    generation = s_ui.visible_generation;
    taskEXIT_CRITICAL(&s_adapter_mux);
    return generation;
}

// Retained as the production synthetic injection seam despite having no M1
// runtime producer or on-screen control (FSM-007, UI-007).
bool seal_runtime_inject_interruption(void)
{
    const uint32_t generation = visible_offer_generation();
    if (generation == 0) {
        return false;
    }
    return enqueue_input((seal_input_event_t){
        .kind = SEAL_INPUT_SYNTHETIC_INTERRUPTION,
        .timestamp_ms = monotonic_ms(),
        .generation = generation,
    });
}

static void timer_callback(void *argument)
{
    (void)argument;
    seal_input_event_t event;
    bool defer_timeout = false;

    taskENTER_CRITICAL(&s_adapter_mux);
    event = s_timer_event;
    const uint64_t due_ms = event.timestamp_ms;
    event.timestamp_ms = monotonic_ms();
    if (event.kind == SEAL_INPUT_OFFER_TIMEOUT &&
        s_touch_enqueue_pending &&
        s_pending_touch.generation == event.generation &&
        s_pending_touch.timestamp_ms < due_ms) {
        s_deferred_timeout = event;
        s_timeout_enqueue_deferred = true;
        defer_timeout = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);

    if (!defer_timeout) {
        (void)enqueue_input_from_callback(event);
    }
}

static esp_err_t event_timer_init(void)
{
    const esp_timer_create_args_t args = {
        .callback = timer_callback,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "seal_event",
    };
    const esp_err_t error = esp_timer_create(&args, &s_event_timer);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "timer create failed: %s", esp_err_to_name(error));
    }
    return error;
}

static bool stop_event_timer(void)
{
    const esp_err_t error = esp_timer_stop(s_event_timer);
    if (error == ESP_OK || error == ESP_ERR_INVALID_STATE) {
        return true;
    }
    ESP_LOGE(TAG, "timer stop failed: %s", esp_err_to_name(error));
    return false;
}

static bool schedule_input(seal_input_event_t event, uint64_t due_ms)
{
    if (!stop_event_timer()) {
        return false;
    }

    taskENTER_CRITICAL(&s_adapter_mux);
    s_timer_event = event;
    s_timer_event.timestamp_ms = due_ms;
    taskEXIT_CRITICAL(&s_adapter_mux);

    const uint64_t now_ms = monotonic_ms();
    const uint64_t delay_us = due_ms > now_ms
                                  ? (due_ms - now_ms) * UINT64_C(1000)
                                  : UINT64_C(1);
    const esp_err_t error = esp_timer_start_once(s_event_timer, delay_us);
    if (error != ESP_OK) {
        ESP_LOGE(TAG,
                 "timer start failed for %s: %s",
                 seal_input_name(event.kind),
                 esp_err_to_name(error));
        return false;
    }
    return true;
}

static void set_visible_generation(uint32_t generation)
{
    taskENTER_CRITICAL(&s_adapter_mux);
    s_ui.visible_generation = generation;
    taskEXIT_CRITICAL(&s_adapter_mux);
}

static void configure_black_screen(lv_obj_t *screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_scrollbar_mode(screen, LV_SCROLLBAR_MODE_OFF);
    lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
}

static void render_dark(void)
{
    lv_obj_clean(s_ui.screen);
    configure_black_screen(s_ui.screen);
    set_visible_generation(0);
}

static void render_offer(uint32_t generation)
{
    lv_obj_clean(s_ui.screen);
    configure_black_screen(s_ui.screen);

    lv_obj_t *const card = lv_obj_create(s_ui.screen);
    lv_obj_set_size(card, LV_PCT(86), LV_PCT(52));
    lv_obj_center(card);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x111111), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(0x343434), 0);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_radius(card, 28, 0);
    lv_obj_set_style_pad_all(card, 24, 0);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *const headline = lv_label_create(card);
    lv_label_set_text(headline, SEAL_OFFER_HEADLINE);
    lv_obj_set_width(headline, LV_PCT(100));
    lv_obj_set_style_text_color(headline, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(headline, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_align(headline, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(headline, LV_ALIGN_CENTER, 0, -28);
    lv_obj_remove_flag(headline, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *const instruction = lv_label_create(card);
    lv_label_set_text(instruction, SEAL_OFFER_INSTRUCTION);
    lv_obj_set_width(instruction, LV_PCT(100));
    lv_obj_set_style_text_color(instruction, lv_color_hex(0xB8B8B8), 0);
    lv_obj_set_style_text_font(instruction, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(instruction, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(instruction, LV_ALIGN_CENTER, 0, 30);
    lv_obj_remove_flag(instruction, LV_OBJ_FLAG_CLICKABLE);

    set_visible_generation(generation);
}

static void render_sealed(void)
{
    lv_obj_clean(s_ui.screen);
    configure_black_screen(s_ui.screen);

    lv_obj_t *const label = lv_label_create(s_ui.screen);
    lv_label_set_text(label, SEAL_CONFIRMATION_TEXT);
    lv_obj_set_style_text_color(label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_obj_center(label);
    lv_obj_remove_flag(label, LV_OBJ_FLAG_CLICKABLE);
    set_visible_generation(0);
}

static void render_snapshot(const seal_snapshot_t *snapshot,
                            seal_presentation_t presentation)
{
    switch (presentation) {
    case SEAL_PRESENTATION_DARK:
        render_dark();
        if ((snapshot->state == SEAL_STATE_FULFILLED ||
             snapshot->state == SEAL_STATE_DECLINED) &&
            bsp_display_backlight_off() != ESP_OK) {
            ESP_LOGE(TAG, "display brightness off failed");
        }
        break;
    case SEAL_PRESENTATION_OFFER:
        render_offer(snapshot->generation);
        break;
    case SEAL_PRESENTATION_SEALED:
        render_sealed();
        break;
    }

    s_ui.rendered_presentation = presentation;
    s_ui.rendered_generation = snapshot->generation;
}

static void ui_timer_callback(lv_timer_t *timer)
{
    (void)timer;
    seal_snapshot_t incoming;

    // Latest-value mailbox: bounded work and no controller/domain mutation.
    if (xQueueReceive(s_snapshot_queue, &incoming, 0) == pdPASS) {
        s_ui.latest_snapshot = incoming;
        s_ui.has_snapshot = true;
    }
    if (!s_ui.has_snapshot) {
        return;
    }

    const seal_presentation_t presentation = seal_snapshot_presentation_at(
        &s_ui.latest_snapshot, monotonic_ms());
    if (presentation != s_ui.rendered_presentation ||
        (presentation == SEAL_PRESENTATION_OFFER &&
         s_ui.latest_snapshot.generation != s_ui.rendered_generation)) {
        render_snapshot(&s_ui.latest_snapshot, presentation);
    }
}

static void touch_release_callback(lv_event_t *event)
{
    (void)event;
    seal_input_event_t release;
    seal_input_event_t deferred_timeout;
    bool has_deferred_timeout;

    // TIM-008: publish the captured release as in-flight before leaving the
    // adapter critical section. A racing deadline callback then delegates its
    // enqueue to this producer, preserving release-before-timeout FIFO order.
    taskENTER_CRITICAL(&s_adapter_mux);
    release = (seal_input_event_t){
        .kind = SEAL_INPUT_TAP_RELEASE,
        .timestamp_ms = monotonic_ms(),
        .generation = s_ui.visible_generation,
    };
    s_pending_touch = release;
    s_touch_enqueue_pending = true;
    taskEXIT_CRITICAL(&s_adapter_mux);

    (void)enqueue_input_from_callback(release);

    taskENTER_CRITICAL(&s_adapter_mux);
    s_touch_enqueue_pending = false;
    has_deferred_timeout = s_timeout_enqueue_deferred;
    deferred_timeout = s_deferred_timeout;
    s_timeout_enqueue_deferred = false;
    taskEXIT_CRITICAL(&s_adapter_mux);

    if (has_deferred_timeout) {
        (void)enqueue_input_from_callback(deferred_timeout);
    }
}

static bool ui_start(void)
{
    if (bsp_display_start() == NULL) {
        return false;
    }
    if (bsp_display_lock(UINT32_MAX) != ESP_OK) {
        return false;
    }

    s_ui.screen = lv_obj_create(NULL);
    if (s_ui.screen == NULL) {
        bsp_display_unlock();
        return false;
    }
    configure_black_screen(s_ui.screen);
    lv_obj_add_flag(s_ui.screen, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(s_ui.screen,
                        touch_release_callback,
                        LV_EVENT_SHORT_CLICKED,
                        NULL);
    lv_screen_load(s_ui.screen);
    s_ui.rendered_presentation = SEAL_PRESENTATION_DARK;
    s_ui.rendered_generation = 1;
    set_visible_generation(0);
    if (lv_timer_create(ui_timer_callback, SEAL_UI_POLL_MS, NULL) == NULL) {
        bsp_display_unlock();
        return false;
    }

    bsp_display_unlock();
    return true;
}

static void process_effect(const seal_effect_t *effect)
{
    switch (effect->kind) {
    case SEAL_EFFECT_PUBLISH_SNAPSHOT:
        // Every transition snapshot ends the previous state's timed
        // obligation; a following schedule effect rearms this same handle.
        (void)stop_event_timer();
        if (xQueueOverwrite(s_snapshot_queue, &effect->snapshot) != pdPASS) {
            ESP_LOGE(TAG, "snapshot mailbox unavailable");
        }
        break;
    case SEAL_EFFECT_ENQUEUE_EVENT:
        (void)enqueue_input(effect->event);
        break;
    case SEAL_EFFECT_SCHEDULE_EVENT:
        (void)schedule_input(effect->event, effect->due_ms);
        break;
    }
}

static void controller_task(void *argument)
{
    (void)argument;
    seal_controller_t controller;
    seal_controller_init(&controller);

    for (;;) {
        seal_input_event_t event;
        if (xQueueReceive(s_input_queue, &event, portMAX_DELAY) != pdPASS) {
            continue;
        }
        uint32_t dropped;
        taskENTER_CRITICAL(&s_adapter_mux);
        dropped = s_callback_drop_count;
        s_callback_drop_count = 0;
        taskEXIT_CRITICAL(&s_adapter_mux);
        if (dropped != 0) {
            ESP_LOGE(TAG, "callback event drops: %" PRIu32, dropped);
        }
        const seal_effects_t effects = seal_controller_handle(&controller, event);
        for (size_t index = 0; index < effects.count; ++index) {
            process_effect(&effects.items[index]);
        }
    }
}

void app_main(void)
{
    // Make the internal seam available to a debugger/test harness without
    // creating an automatic, hardware, serial, or visible interruption source.
    s_interruption_seam = seal_runtime_inject_interruption;
    s_input_queue = xQueueCreate(SEAL_INPUT_QUEUE_LENGTH,
                                 sizeof(seal_input_event_t));
    s_snapshot_queue = xQueueCreate(1, sizeof(seal_snapshot_t));
    if (s_input_queue == NULL || s_snapshot_queue == NULL) {
        ESP_LOGE(TAG, "queue initialization failed");
        return;
    }
    if (event_timer_init() != ESP_OK) {
        ESP_LOGE(TAG, "timer initialization failed");
        return;
    }
    if (xTaskCreate(controller_task,
                    "seal_controller",
                    SEAL_CONTROLLER_STACK,
                    NULL,
                    SEAL_CONTROLLER_PRIORITY,
                    NULL) != pdPASS) {
        ESP_LOGE(TAG, "controller initialization failed");
        return;
    }
    if (!ui_start()) {
        ESP_LOGE(TAG, "display initialization failed");
        return;
    }

    // TIM-001: t0 is captured only after the initial black UI was committed.
    (void)enqueue_input((seal_input_event_t){
        .kind = SEAL_INPUT_UI_STARTED,
        .timestamp_ms = monotonic_ms(),
        .generation = 1,
    });
}

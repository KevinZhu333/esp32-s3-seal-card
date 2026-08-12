/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * Replaced for the seal-card milestones from Waveshare's
 * examples/esp-idf/02_lvgl_demo_v9/main/main.c at
 * e86eff98e8b63d84285a5c8a5b39cca1adde7815.
 */
#include "seal_controller.h"
#include "seal_protocol.h"

#include "bsp/display.h"
#include "bsp/esp-bsp.h"
#include "esp_crt_bundle.h"
#include "esp_err.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_websocket_client.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "lvgl.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SEAL_INPUT_QUEUE_LENGTH 32U
#define SEAL_UI_POLL_MS 20U
#define SEAL_CONTROLLER_STACK 4096U
#define SEAL_CONTROLLER_PRIORITY 5U
#define SEAL_WSS_SEND_TIMEOUT_MS 1000U
#define SEAL_WSS_URI_MAX_BYTES 255U
#define SEAL_BEARER_MAX_BYTES 128U

static const char *const TAG = "seal_card";

typedef struct {
    lv_obj_t *screen;
    seal_snapshot_t latest_snapshot;
    bool has_snapshot;
    seal_presentation_t rendered_presentation;
    uint32_t rendered_generation;
    uint32_t visible_generation;
} seal_ui_t;

typedef struct {
    seal_offer_admission_t admission;
    esp_websocket_client_handle_t websocket;
    bool terminal;
    bool terminal_diagnostic_pending;
    bool websocket_start_signaled;
    bool websocket_started;
    bool websocket_connected;
    bool websocket_stop_attempted;
    bool decision_resolved;
    bool decision_attempted;
    uint32_t generation;
    uint32_t expiry_signaled_generation;
} seal_network_t;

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
static seal_network_t s_network = {.generation = 1};
static const char *volatile s_wifi_ssid = CONFIG_SEAL_WIFI_SSID;
static const char *volatile s_wifi_password = CONFIG_SEAL_WIFI_PASSWORD;
static const char *volatile s_wss_uri = CONFIG_SEAL_WSS_URI;
static const char *volatile s_wss_bearer_token =
    CONFIG_SEAL_WSS_BEARER_TOKEN;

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

static void signal_transport_terminal_from_callback(bool connection_closed,
                                                     bool enqueue_expiry)
{
    bool signal = false;
    bool expiry_reserved = false;
    uint32_t generation = 0;

    taskENTER_CRITICAL(&s_adapter_mux);
    if (connection_closed) {
        s_network.websocket_connected = false;
    }
    if (!s_network.terminal && !s_network.decision_resolved &&
        !s_network.decision_attempted) {
        s_network.terminal = true;
        s_network.terminal_diagnostic_pending = true;
        generation = s_network.generation;
        if (enqueue_expiry && s_network.admission.admitted) {
            s_network.expiry_signaled_generation = generation;
            expiry_reserved = true;
        }
        signal = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);

    if (signal &&
        !enqueue_input_from_callback((seal_input_event_t){
            .kind = expiry_reserved ? SEAL_INPUT_CANDIDATE_EXPIRED
                                    : SEAL_INPUT_NETWORK_READY,
            .timestamp_ms = monotonic_ms(),
            .generation = generation,
        }) && expiry_reserved) {
        taskENTER_CRITICAL(&s_adapter_mux);
        if (s_network.expiry_signaled_generation == generation) {
            s_network.expiry_signaled_generation = 0;
        }
        taskEXIT_CRITICAL(&s_adapter_mux);
    }
}

static void wifi_event_callback(void *argument,
                                esp_event_base_t event_base,
                                int32_t event_id,
                                void *event_data)
{
    (void)argument;
    (void)event_data;

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        bool signal = false;
        uint32_t generation = 0;
        taskENTER_CRITICAL(&s_adapter_mux);
        if (!s_network.terminal && !s_network.websocket_start_signaled) {
            s_network.websocket_start_signaled = true;
            generation = s_network.generation;
            signal = true;
        }
        taskEXIT_CRITICAL(&s_adapter_mux);
        if (signal) {
            if (!enqueue_input_from_callback((seal_input_event_t){
                .kind = SEAL_INPUT_NETWORK_READY,
                .timestamp_ms = monotonic_ms(),
                .generation = generation,
            })) {
                taskENTER_CRITICAL(&s_adapter_mux);
                if (s_network.generation == generation &&
                    !s_network.websocket_started) {
                    s_network.websocket_start_signaled = false;
                }
                taskEXIT_CRITICAL(&s_adapter_mux);
                signal_transport_terminal_from_callback(false, false);
            }
        }
    } else if (event_base == WIFI_EVENT &&
               event_id == WIFI_EVENT_STA_DISCONNECTED) {
        signal_transport_terminal_from_callback(true, true);
    }
}

static void websocket_event_callback(void *argument,
                                     esp_event_base_t event_base,
                                     int32_t event_id,
                                     void *event_data)
{
    (void)argument;
    (void)event_base;

    if (event_id == WEBSOCKET_EVENT_CONNECTED) {
        taskENTER_CRITICAL(&s_adapter_mux);
        if (!s_network.terminal) {
            s_network.websocket_connected = true;
        }
        taskEXIT_CRITICAL(&s_adapter_mux);
        return;
    }

    if (event_id == WEBSOCKET_EVENT_DATA) {
        const esp_websocket_event_data_t *const data = event_data;
        if (data == NULL) {
            signal_transport_terminal_from_callback(false, false);
            return;
        }

        // O-M3-001: control frames belong to the managed client, not the
        // application protocol boundary. Its public header exports these
        // opcodes and continues control handling after this callback returns.
        if (data->op_code == WS_TRANSPORT_OPCODES_PING ||
            data->op_code == WS_TRANSPORT_OPCODES_PONG) {
            return;
        }
        if (data->op_code == WS_TRANSPORT_OPCODES_CLOSE) {
            signal_transport_terminal_from_callback(true, true);
            return;
        }

        bool ignore_application_data;
        taskENTER_CRITICAL(&s_adapter_mux);
        ignore_application_data = s_network.terminal ||
                                  s_network.admission.admitted;
        taskEXIT_CRITICAL(&s_adapter_mux);
        if (ignore_application_data) {
            return;
        }
        if (data->data_len < 0 || data->payload_len < 0 ||
            data->payload_offset < 0) {
            signal_transport_terminal_from_callback(false, false);
            return;
        }

        const seal_protocol_frame_t frame = {
            .data = (const uint8_t *)data->data_ptr,
            .data_length = (size_t)data->data_len,
            .payload_length = (size_t)data->payload_len,
            .payload_offset = (size_t)data->payload_offset,
            .opcode = data->op_code,
            .final = data->fin,
        };
        const uint64_t admitted_ms = monotonic_ms();
        bool admitted = false;
        uint32_t generation = 0;

        taskENTER_CRITICAL(&s_adapter_mux);
        if (!s_network.terminal &&
            seal_protocol_admit_offer(&s_network.admission, frame)) {
            generation = s_network.generation;
            admitted = true;
        }
        taskEXIT_CRITICAL(&s_adapter_mux);

        if (!admitted) {
            signal_transport_terminal_from_callback(false, false);
            return;
        }
        if (!enqueue_input_from_callback((seal_input_event_t){
                .kind = SEAL_INPUT_CANDIDATE_READY,
                .timestamp_ms = admitted_ms,
                .generation = generation,
            })) {
            signal_transport_terminal_from_callback(false, false);
        }
        return;
    }

    if (event_id == WEBSOCKET_EVENT_ERROR ||
        event_id == WEBSOCKET_EVENT_DISCONNECTED ||
        event_id == WEBSOCKET_EVENT_CLOSED) {
        signal_transport_terminal_from_callback(
            event_id == WEBSOCKET_EVENT_DISCONNECTED ||
                event_id == WEBSOCKET_EVENT_CLOSED,
            true);
    }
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

static bool m3_configuration_valid(void)
{
    const size_t ssid_length = strlen(s_wifi_ssid);
    const size_t password_length = strlen(s_wifi_password);
    const size_t uri_length = strlen(s_wss_uri);
    const size_t bearer_length = strlen(s_wss_bearer_token);

    return ssid_length > 0 && ssid_length <= sizeof(((wifi_config_t *)0)->sta.ssid) &&
           password_length > 0 &&
           password_length < sizeof(((wifi_config_t *)0)->sta.password) &&
           uri_length > strlen("wss://") &&
           uri_length <= SEAL_WSS_URI_MAX_BYTES &&
           strncmp(s_wss_uri, "wss://", strlen("wss://")) == 0 &&
           bearer_length > 0 && bearer_length <= SEAL_BEARER_MAX_BYTES;
}

static bool start_wifi_once(void)
{
    if (!m3_configuration_valid() || esp_netif_init() != ESP_OK ||
        esp_event_loop_create_default() != ESP_OK ||
        esp_netif_create_default_wifi_sta() == NULL) {
        return false;
    }

    const wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    if (esp_wifi_init(&init) != ESP_OK ||
        esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK ||
        esp_event_handler_register(WIFI_EVENT,
                                   WIFI_EVENT_STA_DISCONNECTED,
                                   wifi_event_callback,
                                   NULL) != ESP_OK ||
        esp_event_handler_register(IP_EVENT,
                                   IP_EVENT_STA_GOT_IP,
                                   wifi_event_callback,
                                   NULL) != ESP_OK ||
        esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK) {
        return false;
    }

    wifi_config_t configuration = {0};
    memcpy(configuration.sta.ssid,
           s_wifi_ssid,
           strlen(s_wifi_ssid));
    memcpy(configuration.sta.password,
           s_wifi_password,
           strlen(s_wifi_password));
    if (esp_wifi_set_config(WIFI_IF_STA, &configuration) != ESP_OK ||
        esp_wifi_start() != ESP_OK || esp_wifi_connect() != ESP_OK) {
        return false;
    }
    return true;
}

static bool start_websocket_once(void)
{
    taskENTER_CRITICAL(&s_adapter_mux);
    const bool permitted = !s_network.terminal && !s_network.websocket_started;
    if (permitted) {
        s_network.websocket_started = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);
    if (!permitted) {
        return false;
    }

    char authorization_value[sizeof("Bearer ") + SEAL_BEARER_MAX_BYTES];
    const int header_length = snprintf(authorization_value,
                                       sizeof(authorization_value),
                                       "Bearer %s",
                                       s_wss_bearer_token);
    if (header_length <= 0 || (size_t)header_length >=
                                  sizeof(authorization_value)) {
        return false;
    }

    const esp_websocket_client_config_t configuration = {
        .uri = s_wss_uri,
        .disable_auto_reconnect = true,
        .enable_close_reconnect = false,
        .buffer_size = SEAL_PROTOCOL_MAX_FRAME_BYTES,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .network_timeout_ms = 5000,
    };
    const esp_websocket_client_handle_t client =
        esp_websocket_client_init(&configuration);
    const bool configured =
        client != NULL &&
        esp_websocket_client_append_header(client,
                                           "Authorization",
                                           authorization_value) == ESP_OK &&
        esp_websocket_register_events(client,
                                      WEBSOCKET_EVENT_ANY,
                                      websocket_event_callback,
                                      NULL) == ESP_OK;
    memset(authorization_value, 0, sizeof(authorization_value));
    if (!configured) {
        return false;
    }

    taskENTER_CRITICAL(&s_adapter_mux);
    s_network.websocket = client;
    taskEXIT_CRITICAL(&s_adapter_mux);
    const esp_err_t error = esp_websocket_client_start(client);
    return error == ESP_OK;
}

static void mark_transport_terminal_from_owner(void)
{
    taskENTER_CRITICAL(&s_adapter_mux);
    if (!s_network.terminal) {
        s_network.terminal = true;
        s_network.terminal_diagnostic_pending = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);
}

static void record_controller_state(const seal_controller_t *controller)
{
    taskENTER_CRITICAL(&s_adapter_mux);
    s_network.generation = controller->domain.generation;
    if (controller->domain.state == SEAL_STATE_ACCEPTED ||
        controller->domain.state == SEAL_STATE_DECLINED ||
        controller->domain.state == SEAL_STATE_FULFILLED) {
        s_network.decision_resolved = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);
}

static void enqueue_pending_expiry(const seal_controller_t *controller)
{
    bool enqueue = false;
    const uint32_t generation = controller->domain.generation;
    taskENTER_CRITICAL(&s_adapter_mux);
    if (s_network.terminal && s_network.admission.admitted &&
        !s_network.decision_resolved &&
        (controller->domain.state == SEAL_STATE_READY ||
         controller->domain.state == SEAL_STATE_OFFERED) &&
        s_network.expiry_signaled_generation != generation) {
        s_network.expiry_signaled_generation = generation;
        enqueue = true;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);

    if (enqueue &&
        !enqueue_input((seal_input_event_t){
            .kind = SEAL_INPUT_CANDIDATE_EXPIRED,
            .timestamp_ms = monotonic_ms(),
            .generation = generation,
        })) {
        taskENTER_CRITICAL(&s_adapter_mux);
        if (s_network.expiry_signaled_generation == generation) {
            s_network.expiry_signaled_generation = 0;
        }
        taskEXIT_CRITICAL(&s_adapter_mux);
    }
}

static void finish_terminal_transport(void)
{
    bool report = false;
    bool stop = false;
    esp_websocket_client_handle_t client = NULL;

    taskENTER_CRITICAL(&s_adapter_mux);
    report = s_network.terminal_diagnostic_pending;
    s_network.terminal_diagnostic_pending = false;
    if (s_network.terminal && s_network.websocket_connected &&
        !s_network.websocket_stop_attempted) {
        s_network.websocket_stop_attempted = true;
        stop = true;
        client = s_network.websocket;
    }
    taskEXIT_CRITICAL(&s_adapter_mux);

    if (report) {
        ESP_LOGE(TAG, "M3 transport stopped");
    }
    if (stop && client != NULL) {
        (void)esp_websocket_client_stop(client);
    }
}

static void attempt_decision_once(const seal_controller_t *controller)
{
    seal_decision_t decision;
    if (controller->domain.state == SEAL_STATE_FULFILLED) {
        decision = SEAL_DECISION_ACCEPTED;
    } else if (controller->domain.state == SEAL_STATE_DECLINED) {
        decision = SEAL_DECISION_DECLINED;
    } else {
        return;
    }

    esp_websocket_client_handle_t client;
    taskENTER_CRITICAL(&s_adapter_mux);
    if (s_network.decision_attempted) {
        taskEXIT_CRITICAL(&s_adapter_mux);
        return;
    }
    s_network.decision_attempted = true;
    client = s_network.websocket;
    taskEXIT_CRITICAL(&s_adapter_mux);

    size_t length = 0;
    const char *const payload = seal_protocol_decision(decision, &length);
    if (payload == NULL || client == NULL ||
        esp_websocket_client_send_text(client,
                                       payload,
                                       (int)length,
                                       pdMS_TO_TICKS(
                                           SEAL_WSS_SEND_TIMEOUT_MS)) !=
            (int)length) {
        ESP_LOGE(TAG, "M3 result unsent");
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

        enqueue_pending_expiry(&controller);
        bool expiry_pending;
        taskENTER_CRITICAL(&s_adapter_mux);
        expiry_pending = s_network.terminal &&
                         s_network.admission.admitted &&
                         !s_network.decision_resolved &&
                         !s_network.decision_attempted &&
                         (controller.domain.state == SEAL_STATE_READY ||
                          controller.domain.state == SEAL_STATE_OFFERED);
        taskEXIT_CRITICAL(&s_adapter_mux);
        if (expiry_pending &&
            (event.kind != SEAL_INPUT_CANDIDATE_EXPIRED ||
             event.generation != controller.domain.generation)) {
            finish_terminal_transport();
            continue;
        }

        const seal_effects_t effects = seal_controller_handle(&controller, event);
        record_controller_state(&controller);
        for (size_t index = 0; index < effects.count; ++index) {
            process_effect(&effects.items[index]);
        }
        if (event.kind == SEAL_INPUT_NETWORK_READY && !start_websocket_once()) {
            mark_transport_terminal_from_owner();
        }
        attempt_decision_once(&controller);
        enqueue_pending_expiry(&controller);
        finish_terminal_transport();
    }
}

void app_main(void)
{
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

    if (!start_wifi_once()) {
        mark_transport_terminal_from_owner();
        finish_terminal_transport();
    }
}

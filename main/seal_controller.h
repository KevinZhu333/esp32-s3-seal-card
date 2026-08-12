// SPDX-License-Identifier: Apache-2.0
#ifndef SEAL_CONTROLLER_H
#define SEAL_CONTROLLER_H

#include "seal_domain.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SEAL_OFFER_DELAY_MS UINT64_C(3000)
#define SEAL_OFFER_WINDOW_MS UINT64_C(20000)
#define SEAL_TAP_MIN_MS UINT64_C(50)
#define SEAL_TAP_MAX_MS UINT64_C(500)
#define SEAL_CONFIRMATION_MS UINT64_C(1000)

#define SEAL_OFFER_HEADLINE "3 open loops today"
#define SEAL_OFFER_INSTRUCTION "Double-tap to seal"
#define SEAL_CONFIRMATION_TEXT "Sealed"

typedef enum {
    SEAL_INPUT_UI_STARTED = 0,
    SEAL_INPUT_NETWORK_READY,
    SEAL_INPUT_CANDIDATE_READY,
    SEAL_INPUT_OFFER_DUE,
    SEAL_INPUT_TAP_RELEASE,
    SEAL_INPUT_OFFER_TIMEOUT,
    SEAL_INPUT_SYNTHETIC_INTERRUPTION,
    SEAL_INPUT_LOCAL_COMPLETE,
    SEAL_INPUT_REQUEUE,
    SEAL_INPUT_CONFIRMATION_EXPIRED,
    SEAL_INPUT_CANDIDATE_EXPIRED,
    SEAL_INPUT_COUNT
} seal_input_kind_t;

typedef struct {
    seal_input_kind_t kind;
    uint64_t timestamp_ms;
    uint32_t generation;
} seal_input_event_t;

typedef enum {
    SEAL_PRESENTATION_DARK = 0,
    SEAL_PRESENTATION_OFFER,
    SEAL_PRESENTATION_SEALED
} seal_presentation_t;

typedef struct {
    seal_state_t state;
    uint32_t generation;
    seal_presentation_t presentation;
    uint64_t visible_until_ms;
} seal_snapshot_t;

typedef enum {
    SEAL_EFFECT_PUBLISH_SNAPSHOT = 0,
    SEAL_EFFECT_ENQUEUE_EVENT,
    SEAL_EFFECT_SCHEDULE_EVENT
} seal_effect_kind_t;

typedef struct {
    seal_effect_kind_t kind;
    seal_snapshot_t snapshot;
    seal_input_event_t event;
    uint64_t due_ms;
} seal_effect_t;

#define SEAL_MAX_EFFECTS 4U

typedef struct {
    seal_effect_t items[SEAL_MAX_EFFECTS];
    size_t count;
} seal_effects_t;

// ARCH-004: only the serialized owner may mutate this object.
typedef struct {
    seal_domain_model_t domain;
    bool ui_started;
    uint64_t offer_due_ms;
    uint64_t offer_deadline_ms;
    bool first_tap_pending;
    uint64_t first_tap_ms;
    uint32_t first_tap_generation;
    bool decision_latched;
    bool confirmation_visible;
    uint64_t confirmation_until_ms;
} seal_controller_t;

void seal_controller_init(seal_controller_t *controller);
seal_effects_t seal_controller_handle(seal_controller_t *controller,
                                      seal_input_event_t event);
seal_snapshot_t seal_controller_snapshot(const seal_controller_t *controller);
seal_presentation_t seal_snapshot_presentation_at(const seal_snapshot_t *snapshot,
                                                  uint64_t now_ms);
const char *seal_input_name(seal_input_kind_t kind);

#endif

// SPDX-License-Identifier: Apache-2.0
#include "seal_controller.h"

#include <string.h>

static void clear_offer_ephemera(seal_controller_t *controller)
{
    controller->first_tap_pending = false;
    controller->first_tap_ms = 0;
    controller->first_tap_generation = 0;
    controller->offer_deadline_ms = 0;
}

static void add_effect(seal_effects_t *effects, seal_effect_t effect)
{
    if (effects->count < SEAL_MAX_EFFECTS) {
        effects->items[effects->count++] = effect;
    }
}

static void add_snapshot_effect(const seal_controller_t *controller,
                                seal_effects_t *effects)
{
    add_effect(effects, (seal_effect_t){
                            .kind = SEAL_EFFECT_PUBLISH_SNAPSHOT,
                            .snapshot = seal_controller_snapshot(controller),
                        });
}

static void add_event_effect(seal_effects_t *effects,
                             seal_effect_kind_t kind,
                             seal_input_kind_t event_kind,
                             uint64_t timestamp_ms,
                             uint32_t generation)
{
    add_effect(effects, (seal_effect_t){
                            .kind = kind,
                            .event = {
                                .kind = event_kind,
                                .timestamp_ms = timestamp_ms,
                                .generation = generation,
                            },
                            .due_ms = timestamp_ms,
                        });
}

static bool reduce(seal_controller_t *controller,
                   seal_domain_event_kind_t kind,
                   uint32_t generation)
{
    const seal_domain_result_t result = seal_domain_reduce(
        controller->domain,
        (seal_domain_event_t){
            .kind = kind,
            .generation = generation,
        });
    controller->domain = result.model;
    return result.changed;
}

static void decline_if_due(seal_controller_t *controller,
                           seal_effects_t *effects,
                           seal_input_event_t event)
{
    if (event.generation != controller->domain.generation ||
        controller->domain.state != SEAL_STATE_OFFERED ||
        event.timestamp_ms < controller->offer_deadline_ms) {
        return;
    }

    if (reduce(controller, SEAL_DOMAIN_OFFER_TIMEOUT, event.generation)) {
        controller->decision_latched = true;
        clear_offer_ephemera(controller);
        add_snapshot_effect(controller, effects);
    }
}

void seal_controller_init(seal_controller_t *controller)
{
    memset(controller, 0, sizeof(*controller));
    controller->domain = seal_domain_initial();
}

seal_snapshot_t seal_controller_snapshot(const seal_controller_t *controller)
{
    seal_snapshot_t snapshot = {
        .state = controller->domain.state,
        .generation = controller->domain.generation,
        .presentation = SEAL_PRESENTATION_DARK,
        .visible_until_ms = 0,
    };

    if (controller->domain.state == SEAL_STATE_OFFERED) {
        snapshot.presentation = SEAL_PRESENTATION_OFFER;
    } else if (controller->domain.state == SEAL_STATE_FULFILLED &&
               controller->confirmation_visible) {
        snapshot.presentation = SEAL_PRESENTATION_SEALED;
        snapshot.visible_until_ms = controller->confirmation_until_ms;
    }

    return snapshot;
}

seal_presentation_t seal_snapshot_presentation_at(const seal_snapshot_t *snapshot,
                                                  uint64_t now_ms)
{
    // TIM-005/TIM-007: a delayed UI drain may never resurrect stale Sealed UI.
    if (snapshot->presentation == SEAL_PRESENTATION_SEALED &&
        now_ms >= snapshot->visible_until_ms) {
        return SEAL_PRESENTATION_DARK;
    }
    return snapshot->presentation;
}

seal_effects_t seal_controller_handle(seal_controller_t *controller,
                                      seal_input_event_t event)
{
    seal_effects_t effects = {0};

    if (event.kind >= SEAL_INPUT_COUNT) {
        return effects;
    }

    switch (event.kind) {
    case SEAL_INPUT_UI_STARTED:
        if (!controller->ui_started &&
            controller->domain.state == SEAL_STATE_DRAFT) {
            controller->ui_started = true;
            add_snapshot_effect(controller, &effects);
        }
        break;

    case SEAL_INPUT_NETWORK_READY:
        break;

    case SEAL_INPUT_CANDIDATE_READY:
        if (controller->ui_started &&
            reduce(controller, SEAL_DOMAIN_CANDIDATE_READY, event.generation)) {
            controller->offer_due_ms = event.timestamp_ms + SEAL_OFFER_DELAY_MS;
            add_snapshot_effect(controller, &effects);
            add_event_effect(&effects,
                             SEAL_EFFECT_SCHEDULE_EVENT,
                             SEAL_INPUT_OFFER_DUE,
                             controller->offer_due_ms,
                             controller->domain.generation);
        }
        break;

    case SEAL_INPUT_OFFER_DUE:
        if (event.generation == controller->domain.generation &&
            controller->domain.state == SEAL_STATE_READY &&
            event.timestamp_ms >= controller->offer_due_ms &&
            reduce(controller, SEAL_DOMAIN_OFFER_DUE, event.generation)) {
            controller->decision_latched = false;
            controller->first_tap_pending = false;
            controller->confirmation_visible = false;
            controller->offer_deadline_ms =
                event.timestamp_ms + SEAL_OFFER_WINDOW_MS;
            add_snapshot_effect(controller, &effects);
            add_event_effect(&effects,
                             SEAL_EFFECT_SCHEDULE_EVENT,
                             SEAL_INPUT_OFFER_TIMEOUT,
                             controller->offer_deadline_ms,
                             controller->domain.generation);
        }
        break;

    case SEAL_INPUT_TAP_RELEASE: {
        if (event.generation != controller->domain.generation ||
            controller->domain.state != SEAL_STATE_OFFERED ||
            controller->decision_latched) {
            break;
        }

        // TIM-008: at and after the exact deadline, acceptance is closed and
        // timeout commits directly. Production adapters serialize an earlier
        // captured release ahead of the deadline timer event.
        if (event.timestamp_ms >= controller->offer_deadline_ms) {
            decline_if_due(controller, &effects, event);
            break;
        }

        if (!controller->first_tap_pending ||
            controller->first_tap_generation != event.generation) {
            controller->first_tap_pending = true;
            controller->first_tap_ms = event.timestamp_ms;
            controller->first_tap_generation = event.generation;
            break;
        }

        if (event.timestamp_ms < controller->first_tap_ms) {
            break;
        }

        const uint64_t interval_ms =
            event.timestamp_ms - controller->first_tap_ms;
        if (interval_ms < SEAL_TAP_MIN_MS) {
            // TIM-003: bounce neither decides nor replaces the first release.
            break;
        }
        if (interval_ms > SEAL_TAP_MAX_MS) {
            // The expired release does nothing; this release starts a new pair.
            controller->first_tap_ms = event.timestamp_ms;
            break;
        }

        controller->decision_latched = true;
        controller->first_tap_pending = false;
        if (reduce(controller, SEAL_DOMAIN_DOUBLE_TAP, event.generation)) {
            clear_offer_ephemera(controller);
            add_snapshot_effect(controller, &effects);
            // FSM-005/ARCH-006: completion is serialized through the same queue.
            add_event_effect(&effects,
                             SEAL_EFFECT_ENQUEUE_EVENT,
                             SEAL_INPUT_LOCAL_COMPLETE,
                             event.timestamp_ms,
                             controller->domain.generation);
        }
        break;
    }

    case SEAL_INPUT_OFFER_TIMEOUT:
        decline_if_due(controller, &effects, event);
        break;

    case SEAL_INPUT_SYNTHETIC_INTERRUPTION:
        if (event.generation != controller->domain.generation ||
            controller->domain.state != SEAL_STATE_OFFERED ||
            controller->decision_latched) {
            break;
        }
        if (event.timestamp_ms >= controller->offer_deadline_ms) {
            decline_if_due(controller, &effects, event);
            break;
        }
        controller->decision_latched = true;
        if (reduce(controller, SEAL_DOMAIN_INTERRUPTION, event.generation)) {
            clear_offer_ephemera(controller);
            add_snapshot_effect(controller, &effects);
            add_event_effect(&effects,
                             SEAL_EFFECT_ENQUEUE_EVENT,
                             SEAL_INPUT_REQUEUE,
                             event.timestamp_ms,
                             event.generation);
        }
        break;

    case SEAL_INPUT_LOCAL_COMPLETE:
        if (event.generation == controller->domain.generation &&
            reduce(controller, SEAL_DOMAIN_LOCAL_COMPLETE, event.generation)) {
            clear_offer_ephemera(controller);
            controller->confirmation_visible = true;
            controller->confirmation_until_ms =
                event.timestamp_ms + SEAL_CONFIRMATION_MS;
            add_snapshot_effect(controller, &effects);
            add_event_effect(&effects,
                             SEAL_EFFECT_SCHEDULE_EVENT,
                             SEAL_INPUT_CONFIRMATION_EXPIRED,
                             controller->confirmation_until_ms,
                             controller->domain.generation);
        }
        break;

    case SEAL_INPUT_REQUEUE:
        if (event.generation == controller->domain.generation &&
            reduce(controller, SEAL_DOMAIN_REQUEUE, event.generation)) {
            clear_offer_ephemera(controller);
            controller->decision_latched = false;
            controller->confirmation_visible = false;
            controller->confirmation_until_ms = 0;
            controller->offer_due_ms = event.timestamp_ms + SEAL_OFFER_DELAY_MS;
            add_snapshot_effect(controller, &effects);
            add_event_effect(&effects,
                             SEAL_EFFECT_SCHEDULE_EVENT,
                             SEAL_INPUT_OFFER_DUE,
                             controller->offer_due_ms,
                             controller->domain.generation);
        }
        break;

    case SEAL_INPUT_CONFIRMATION_EXPIRED:
        if (event.generation == controller->domain.generation &&
            controller->domain.state == SEAL_STATE_FULFILLED &&
            controller->confirmation_visible &&
            event.timestamp_ms >= controller->confirmation_until_ms) {
            controller->confirmation_visible = false;
            add_snapshot_effect(controller, &effects);
        }
        break;

    case SEAL_INPUT_CANDIDATE_EXPIRED:
        if (event.generation == controller->domain.generation &&
            reduce(controller,
                   SEAL_DOMAIN_CANDIDATE_EXPIRED,
                   event.generation)) {
            controller->decision_latched = true;
            clear_offer_ephemera(controller);
            controller->offer_due_ms = 0;
            controller->confirmation_visible = false;
            controller->confirmation_until_ms = 0;
            add_snapshot_effect(controller, &effects);
        }
        break;

    case SEAL_INPUT_COUNT:
        break;
    }

    return effects;
}

const char *seal_input_name(seal_input_kind_t kind)
{
    static const char *const names[SEAL_INPUT_COUNT] = {
        "UI_STARTED",
        "NETWORK_READY",
        "CANDIDATE_READY",
        "OFFER_DUE",
        "TAP_RELEASE",
        "OFFER_TIMEOUT",
        "SYNTHETIC_INTERRUPTION",
        "LOCAL_COMPLETE",
        "REQUEUE",
        "CONFIRMATION_EXPIRED",
        "CANDIDATE_EXPIRED",
    };
    return kind < SEAL_INPUT_COUNT ? names[kind] : "INVALID";
}

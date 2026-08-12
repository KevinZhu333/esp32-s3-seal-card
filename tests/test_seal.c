// SPDX-License-Identifier: Apache-2.0
#include "seal_controller.h"
#include "seal_domain.h"
#include "seal_protocol.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression)                                                       \
    do {                                                                        \
        if (!(expression)) {                                                    \
            fprintf(stderr,                                                     \
                    "CHECK failed at %s:%d: %s\n",                            \
                    __FILE__,                                                   \
                    __LINE__,                                                   \
                    #expression);                                               \
            return false;                                                       \
        }                                                                       \
    } while (0)

static seal_input_event_t input(seal_input_kind_t kind,
                                uint64_t timestamp_ms,
                                uint32_t generation)
{
    return (seal_input_event_t){
        .kind = kind,
        .timestamp_ms = timestamp_ms,
        .generation = generation,
    };
}

static const seal_effect_t *find_effect(const seal_effects_t *effects,
                                        seal_effect_kind_t kind,
                                        seal_input_kind_t event_kind)
{
    for (size_t index = 0; index < effects->count; ++index) {
        if (effects->items[index].kind == kind &&
            (kind == SEAL_EFFECT_PUBLISH_SNAPSHOT ||
             effects->items[index].event.kind == event_kind)) {
            return &effects->items[index];
        }
    }
    return NULL;
}

static bool boot_to_ready(seal_controller_t *controller,
                          uint64_t admission_ms,
                          seal_effect_t *offer_schedule)
{
    seal_controller_init(controller);
    CHECK(controller->domain.state == SEAL_STATE_DRAFT);
    CHECK(controller->domain.generation == 1);

    const seal_effects_t started = seal_controller_handle(
        controller, input(SEAL_INPUT_UI_STARTED, 0, 1));
    CHECK(controller->domain.state == SEAL_STATE_DRAFT);
    CHECK(started.count == 1);
    CHECK(find_effect(&started,
                      SEAL_EFFECT_ENQUEUE_EVENT,
                      SEAL_INPUT_CANDIDATE_READY) == NULL);

    const seal_effects_t ready = seal_controller_handle(
        controller,
        input(SEAL_INPUT_CANDIDATE_READY, admission_ms, 1));
    CHECK(controller->domain.state == SEAL_STATE_READY);
    const seal_effect_t *schedule = find_effect(
        &ready, SEAL_EFFECT_SCHEDULE_EVENT, SEAL_INPUT_OFFER_DUE);
    CHECK(schedule != NULL);
    CHECK(schedule->due_ms == admission_ms + SEAL_OFFER_DELAY_MS);
    *offer_schedule = *schedule;
    return true;
}

static bool boot_to_offer(seal_controller_t *controller,
                          uint64_t admission_ms,
                          seal_effect_t *timeout_schedule)
{
    seal_effect_t offer_schedule;
    CHECK(boot_to_ready(controller, admission_ms, &offer_schedule));

    const seal_effects_t early = seal_controller_handle(
        controller,
        input(SEAL_INPUT_OFFER_DUE, offer_schedule.due_ms - 1, 1));
    CHECK(early.count == 0);
    CHECK(controller->domain.state == SEAL_STATE_READY);

    const seal_effects_t offered = seal_controller_handle(
        controller, offer_schedule.event);
    CHECK(controller->domain.state == SEAL_STATE_OFFERED);
    const seal_effect_t *schedule = find_effect(
        &offered, SEAL_EFFECT_SCHEDULE_EVENT, SEAL_INPUT_OFFER_TIMEOUT);
    CHECK(schedule != NULL);
    CHECK(schedule->due_ms == admission_ms + SEAL_OFFER_DELAY_MS +
                                  SEAL_OFFER_WINDOW_MS);
    *timeout_schedule = *schedule;
    return true;
}

// VER-002, FSM-002..FSM-005, FSM-010, TIM-001, TIM-005, AC-M1-02.
static bool test_VER_002_normal_journey_and_exact_once(void)
{
    seal_controller_t controller;
    seal_effect_t timeout_schedule;
    CHECK(boot_to_offer(&controller, 1000, &timeout_schedule));
    CHECK(controller.offer_deadline_ms == 24000);

    seal_effects_t effects = seal_controller_handle(
        &controller, input(SEAL_INPUT_TAP_RELEASE, 5000, 1));
    CHECK(effects.count == 0);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);

    effects = seal_controller_handle(
        &controller, input(SEAL_INPUT_TAP_RELEASE, 5050, 1));
    CHECK(controller.domain.state == SEAL_STATE_ACCEPTED);
    const seal_effect_t *complete = find_effect(
        &effects, SEAL_EFFECT_ENQUEUE_EVENT, SEAL_INPUT_LOCAL_COMPLETE);
    CHECK(complete != NULL);
    const seal_input_event_t complete_event = complete->event;
    CHECK(seal_controller_snapshot(&controller).presentation ==
          SEAL_PRESENTATION_DARK);

    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 5100, 1))
              .count == 0);
    CHECK(seal_controller_handle(&controller, timeout_schedule.event).count ==
          0);

    effects = seal_controller_handle(&controller, complete_event);
    CHECK(controller.domain.state == SEAL_STATE_FULFILLED);
    const seal_effect_t *confirmation_timer = find_effect(
        &effects,
        SEAL_EFFECT_SCHEDULE_EVENT,
        SEAL_INPUT_CONFIRMATION_EXPIRED);
    CHECK(confirmation_timer != NULL);
    const seal_input_event_t confirmation_event = confirmation_timer->event;
    CHECK(confirmation_timer->due_ms == 6050);
    seal_snapshot_t snapshot = seal_controller_snapshot(&controller);
    CHECK(snapshot.presentation == SEAL_PRESENTATION_SEALED);
    CHECK(seal_snapshot_presentation_at(&snapshot, 6049) ==
          SEAL_PRESENTATION_SEALED);
    CHECK(seal_snapshot_presentation_at(&snapshot, 6050) ==
          SEAL_PRESENTATION_DARK);

    CHECK(seal_controller_handle(&controller, complete_event).count == 0);
    CHECK(seal_controller_handle(
              &controller,
              input(SEAL_INPUT_SYNTHETIC_INTERRUPTION, 5500, 1))
              .count == 0);

    effects = seal_controller_handle(&controller, confirmation_event);
    CHECK(controller.domain.state == SEAL_STATE_FULFILLED);
    CHECK(seal_controller_snapshot(&controller).presentation ==
          SEAL_PRESENTATION_DARK);
    CHECK(effects.count == 1);
    CHECK(seal_controller_handle(&controller, confirmation_event).count ==
          0);
    return true;
}

// VER-003, FSM-006, UI-003, UI-006, TIM-002, TIM-006..TIM-008.
static bool test_VER_003_timeout_single_tap_and_deadline(void)
{
    seal_controller_t controller;
    seal_effect_t timeout_schedule;
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(timeout_schedule.due_ms == 23000);

    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 10000, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_OFFER_TIMEOUT, 22999, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);

    const seal_effects_t declined = seal_controller_handle(
        &controller, timeout_schedule.event);
    CHECK(controller.domain.state == SEAL_STATE_DECLINED);
    CHECK(declined.count == 1);
    const seal_snapshot_t dark = seal_controller_snapshot(&controller);
    CHECK(dark.presentation == SEAL_PRESENTATION_DARK);

    CHECK(seal_controller_handle(&controller, timeout_schedule.event).count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 23001, 1))
              .count == 0);

    // A second release at the exact deadline is never accepted; timeout wins.
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 22500, 1))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 23000, 1))
              .count == 1);
    CHECK(controller.domain.state == SEAL_STATE_DECLINED);

    // A strictly pre-deadline second release is accepted. The production
    // adapter guarantees this event enters FIFO before the timeout event.
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 22500, 1))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 22999, 1))
              .count == 2);
    CHECK(controller.domain.state == SEAL_STATE_ACCEPTED);
    CHECK(seal_controller_handle(&controller, timeout_schedule.event).count ==
          0);
    return true;
}

// VER-003, FSM-007, FSM-009, ARCH-006, TIM-001, TIM-008.
static bool test_VER_003_interruption_requeue_and_stale_generation(void)
{
    seal_controller_t controller;
    seal_effect_t first_timeout;
    CHECK(boot_to_offer(&controller, 0, &first_timeout));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4000, 1))
              .count == 0);

    seal_effects_t effects = seal_controller_handle(
        &controller,
        input(SEAL_INPUT_SYNTHETIC_INTERRUPTION, 5000, 1));
    CHECK(controller.domain.state == SEAL_STATE_ABORTED);
    const seal_effect_t *requeue = find_effect(
        &effects, SEAL_EFFECT_ENQUEUE_EVENT, SEAL_INPUT_REQUEUE);
    CHECK(requeue != NULL);
    const seal_input_event_t requeue_event = requeue->event;
    CHECK(seal_controller_snapshot(&controller).presentation ==
          SEAL_PRESENTATION_DARK);
    CHECK(seal_controller_handle(
              &controller,
              input(SEAL_INPUT_SYNTHETIC_INTERRUPTION, 5001, 1))
              .count == 0);

    effects = seal_controller_handle(&controller, requeue_event);
    CHECK(controller.domain.state == SEAL_STATE_READY);
    CHECK(controller.domain.generation == 2);
    CHECK(!controller.first_tap_pending);
    CHECK(!controller.decision_latched);
    const seal_effect_t *new_offer = find_effect(
        &effects, SEAL_EFFECT_SCHEDULE_EVENT, SEAL_INPUT_OFFER_DUE);
    CHECK(new_offer != NULL);
    const seal_input_event_t new_offer_event = new_offer->event;
    CHECK(new_offer->due_ms == 8000);
    CHECK(new_offer->event.generation == 2);

    CHECK(seal_controller_handle(&controller, first_timeout.event).count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 7000, 2))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_READY);

    effects = seal_controller_handle(&controller, new_offer_event);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);
    CHECK(controller.domain.generation == 2);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 8050, 2))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 8100, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 8100, 2))
              .count == 2);
    CHECK(controller.domain.state == SEAL_STATE_ACCEPTED);
    return true;
}

static bool offered_pair_at_interval(uint64_t interval_ms,
                                     seal_state_t expected_state)
{
    seal_controller_t controller;
    seal_effect_t timeout_schedule;
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4000, 1))
              .count == 0);
    (void)seal_controller_handle(
        &controller,
        input(SEAL_INPUT_TAP_RELEASE, 4000 + interval_ms, 1));
    CHECK(controller.domain.state == expected_state);
    return true;
}

// VER-003, UI-004, TIM-003: inclusive 50/500 ms, exclusive 49/501 ms.
static bool test_VER_003_gesture_interval_boundaries(void)
{
    CHECK(offered_pair_at_interval(49, SEAL_STATE_OFFERED));
    CHECK(offered_pair_at_interval(50, SEAL_STATE_ACCEPTED));
    CHECK(offered_pair_at_interval(500, SEAL_STATE_ACCEPTED));
    CHECK(offered_pair_at_interval(501, SEAL_STATE_OFFERED));

    seal_controller_t controller;
    seal_effect_t timeout_schedule;
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4000, 1))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4049, 1))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4050, 1))
              .count == 2);
    CHECK(controller.domain.state == SEAL_STATE_ACCEPTED);

    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4000, 1))
              .count == 0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4501, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_OFFERED);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4551, 1))
              .count == 2);
    CHECK(controller.domain.state == SEAL_STATE_ACCEPTED);
    return true;
}

// VER-009, MSG-001..MSG-005, ARCH-011: exact allocation-free protocol.
static bool test_VER_009_fixed_protocol_and_rejections(void)
{
    static const uint8_t exact[] =
        "{\"type\":\"offer\",\"offer_id\":\"demo-1\",\"open_loops\":3}";
    static const uint8_t whitespace[] =
        "{ \"type\":\"offer\",\"offer_id\":\"demo-1\",\"open_loops\":3}";
    static const uint8_t extra_field[] =
        "{\"type\":\"offer\",\"offer_id\":\"demo-1\",\"open_loops\":3,\"x\":0}";
    static const uint8_t wrong_type[] =
        "{\"type\":\"decision\",\"offer_id\":\"demo-1\",\"open_loops\":3}";
    static const uint8_t wrong_value[] =
        "{\"type\":\"offer\",\"offer_id\":\"demo-2\",\"open_loops\":3}";
    uint8_t boundary[SEAL_PROTOCOL_MAX_FRAME_BYTES + 1] = {0};
    const size_t exact_length = sizeof(exact) - 1;
    const seal_protocol_frame_t valid = {
        .data = exact,
        .data_length = exact_length,
        .payload_length = exact_length,
        .payload_offset = 0,
        .opcode = SEAL_PROTOCOL_TEXT_OPCODE,
        .final = true,
    };

    seal_offer_admission_t admission = {0};
    CHECK(seal_protocol_admit_offer(&admission, valid));
    CHECK(admission.admitted);
    CHECK(!seal_protocol_admit_offer(&admission, valid));
    CHECK(!seal_protocol_admit_offer(NULL, valid));

#define REJECT(frame_value)                                                     \
    do {                                                                        \
        seal_offer_admission_t rejected = {0};                                  \
        CHECK(!seal_protocol_admit_offer(&rejected, (frame_value)));            \
        CHECK(!rejected.admitted);                                              \
    } while (0)

    seal_protocol_frame_t frame = valid;
    frame.data = NULL;
    REJECT(frame);
    frame = valid;
    frame.opcode = 2;
    REJECT(frame);
    frame = valid;
    frame.final = false;
    REJECT(frame);
    frame = valid;
    frame.payload_offset = 1;
    REJECT(frame);
    frame = valid;
    frame.data_length = exact_length - 1;
    frame.payload_length = exact_length;
    REJECT(frame);
    frame = valid;
    frame.data_length = exact_length - 1;
    frame.payload_length = exact_length - 1;
    REJECT(frame);
    frame = valid;
    frame.data = boundary;
    frame.data_length = SEAL_PROTOCOL_MAX_FRAME_BYTES;
    frame.payload_length = SEAL_PROTOCOL_MAX_FRAME_BYTES;
    REJECT(frame);
    frame.data_length = SEAL_PROTOCOL_MAX_FRAME_BYTES + 1;
    frame.payload_length = SEAL_PROTOCOL_MAX_FRAME_BYTES + 1;
    REJECT(frame);

    const uint8_t *unequal[] = {whitespace, extra_field, wrong_type, wrong_value};
    const size_t unequal_lengths[] = {
        sizeof(whitespace) - 1,
        sizeof(extra_field) - 1,
        sizeof(wrong_type) - 1,
        sizeof(wrong_value) - 1,
    };
    for (size_t index = 0; index < sizeof(unequal) / sizeof(unequal[0]);
         ++index) {
        frame = valid;
        frame.data = unequal[index];
        frame.data_length = unequal_lengths[index];
        frame.payload_length = unequal_lengths[index];
        REJECT(frame);
    }
#undef REJECT

    size_t length = 0;
    const char *decision = seal_protocol_decision(SEAL_DECISION_ACCEPTED,
                                                  &length);
    CHECK(decision != NULL);
    CHECK(length <= SEAL_PROTOCOL_MAX_FRAME_BYTES);
    CHECK(length == strlen(
                        "{\"type\":\"decision\",\"offer_id\":\"demo-1\","
                        "\"outcome\":\"accepted\"}"));
    CHECK(memcmp(decision,
                 "{\"type\":\"decision\",\"offer_id\":\"demo-1\","
                 "\"outcome\":\"accepted\"}",
                 length) == 0);

    decision = seal_protocol_decision(SEAL_DECISION_DECLINED, &length);
    CHECK(decision != NULL);
    CHECK(length <= SEAL_PROTOCOL_MAX_FRAME_BYTES);
    CHECK(length == strlen(
                        "{\"type\":\"decision\",\"offer_id\":\"demo-1\","
                        "\"outcome\":\"declined\"}"));
    CHECK(memcmp(decision,
                 "{\"type\":\"decision\",\"offer_id\":\"demo-1\","
                 "\"outcome\":\"declined\"}",
                 length) == 0);
    CHECK(seal_protocol_decision(SEAL_DECISION_COUNT, &length) == NULL);
    CHECK(length == 0);
    CHECK(seal_protocol_decision(SEAL_DECISION_ACCEPTED, NULL) == NULL);
    return true;
}

// VER-009, FSM-008/FSM-012, TIM-009: admission timing and terminal expiry.
static bool test_VER_009_cloud_admission_and_expiry(void)
{
    seal_controller_t controller;
    seal_effect_t offer_schedule;
    CHECK(boot_to_ready(&controller, 7000, &offer_schedule));
    CHECK(offer_schedule.due_ms == 10000);

    seal_effects_t effects = seal_controller_handle(
        &controller,
        input(SEAL_INPUT_CANDIDATE_EXPIRED, 8000, 1));
    CHECK(controller.domain.state == SEAL_STATE_EXPIRED);
    CHECK(effects.count == 1);
    CHECK(effects.items[0].kind == SEAL_EFFECT_PUBLISH_SNAPSHOT);
    CHECK(effects.items[0].snapshot.presentation == SEAL_PRESENTATION_DARK);
    CHECK(controller.offer_due_ms == 0);
    CHECK(!controller.first_tap_pending);
    CHECK(seal_controller_handle(&controller, offer_schedule.event).count == 0);
    CHECK(seal_controller_handle(
              &controller,
              input(SEAL_INPUT_CANDIDATE_EXPIRED, 8001, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_EXPIRED);

    seal_effect_t timeout_schedule;
    CHECK(boot_to_offer(&controller, 0, &timeout_schedule));
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 4000, 1))
              .count == 0);
    CHECK(controller.first_tap_pending);
    effects = seal_controller_handle(
        &controller,
        input(SEAL_INPUT_CANDIDATE_EXPIRED, 5000, 1));
    CHECK(controller.domain.state == SEAL_STATE_EXPIRED);
    CHECK(effects.count == 1);
    CHECK(effects.items[0].kind == SEAL_EFFECT_PUBLISH_SNAPSHOT);
    CHECK(effects.items[0].snapshot.presentation == SEAL_PRESENTATION_DARK);
    CHECK(!controller.first_tap_pending);
    CHECK(controller.offer_deadline_ms == 0);
    CHECK(seal_controller_handle(&controller, timeout_schedule.event).count ==
          0);
    CHECK(seal_controller_handle(
              &controller, input(SEAL_INPUT_TAP_RELEASE, 5050, 1))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_EXPIRED);

    CHECK(boot_to_ready(&controller, 0, &offer_schedule));
    CHECK(seal_controller_handle(
              &controller,
              input(SEAL_INPUT_CANDIDATE_EXPIRED, 1000, 2))
              .count == 0);
    CHECK(controller.domain.state == SEAL_STATE_READY);
    return true;
}

// FSM-001, FSM-008..FSM-010, ARCH-001: pure exhaustive reducer checks.
static bool test_FSM_pure_reducer_stale_invalid_and_terminal(void)
{
    CHECK(SEAL_STATE_COUNT == 8);
    CHECK(strcmp(seal_domain_state_name(SEAL_STATE_DRAFT), "DRAFT") == 0);
    CHECK(strcmp(seal_domain_state_name(SEAL_STATE_EXPIRED), "EXPIRED") == 0);

    for (seal_state_t state = SEAL_STATE_DRAFT; state < SEAL_STATE_COUNT;
         state = (seal_state_t)(state + 1)) {
        for (seal_domain_event_kind_t kind = SEAL_DOMAIN_CANDIDATE_READY;
             kind < SEAL_DOMAIN_EVENT_COUNT;
             kind = (seal_domain_event_kind_t)(kind + 1)) {
            const seal_domain_model_t model = {
                .state = state,
                .generation = 10,
            };
            const seal_domain_result_t stale = seal_domain_reduce(
                model,
                (seal_domain_event_t){.kind = kind, .generation = 9});
            CHECK(!stale.changed);
            CHECK(stale.model.state == state);
            CHECK(stale.model.generation == 10);

            const bool allowed =
                (state == SEAL_STATE_DRAFT &&
                 kind == SEAL_DOMAIN_CANDIDATE_READY) ||
                (state == SEAL_STATE_READY && kind == SEAL_DOMAIN_OFFER_DUE) ||
                (state == SEAL_STATE_READY &&
                 kind == SEAL_DOMAIN_CANDIDATE_EXPIRED) ||
                (state == SEAL_STATE_OFFERED &&
                 (kind == SEAL_DOMAIN_DOUBLE_TAP ||
                  kind == SEAL_DOMAIN_OFFER_TIMEOUT ||
                  kind == SEAL_DOMAIN_INTERRUPTION ||
                  kind == SEAL_DOMAIN_CANDIDATE_EXPIRED)) ||
                (state == SEAL_STATE_ACCEPTED &&
                 kind == SEAL_DOMAIN_LOCAL_COMPLETE) ||
                (state == SEAL_STATE_ABORTED && kind == SEAL_DOMAIN_REQUEUE);
            const seal_domain_result_t current = seal_domain_reduce(
                model,
                (seal_domain_event_t){.kind = kind, .generation = 10});
            CHECK(current.changed == allowed);
            if (!allowed) {
                CHECK(current.model.state == state);
                CHECK(current.model.generation == 10);
            }
        }
    }
    return true;
}

// UI-001..UI-007, TIM-004..TIM-007, FSM-011, SEC-001.
static bool test_UI_snapshot_fixed_copy_sealed_and_dark(void)
{
    CHECK(strcmp(SEAL_OFFER_HEADLINE, "3 open loops today") == 0);
    CHECK(strcmp(SEAL_OFFER_INSTRUCTION, "Double-tap to seal") == 0);
    CHECK(strcmp(SEAL_CONFIRMATION_TEXT, "Sealed") == 0);
    CHECK(SEAL_CONFIRMATION_MS >= 800);
    CHECK(SEAL_CONFIRMATION_MS <= 1200);
    CHECK(SEAL_CONFIRMATION_MS < 10000);

    seal_controller_t controller;
    seal_controller_init(&controller);
    for (seal_state_t state = SEAL_STATE_DRAFT; state < SEAL_STATE_COUNT;
         state = (seal_state_t)(state + 1)) {
        controller.domain.state = state;
        controller.domain.generation = 7;
        controller.confirmation_visible = state == SEAL_STATE_FULFILLED;
        controller.confirmation_until_ms = 1000;
        const seal_snapshot_t snapshot = seal_controller_snapshot(&controller);
        if (state == SEAL_STATE_OFFERED) {
            CHECK(snapshot.presentation == SEAL_PRESENTATION_OFFER);
            CHECK(seal_snapshot_presentation_at(&snapshot, UINT64_MAX) ==
                  SEAL_PRESENTATION_OFFER);
        } else if (state == SEAL_STATE_FULFILLED) {
            CHECK(snapshot.presentation == SEAL_PRESENTATION_SEALED);
            CHECK(seal_snapshot_presentation_at(&snapshot, 999) ==
                  SEAL_PRESENTATION_SEALED);
            CHECK(seal_snapshot_presentation_at(&snapshot, 1000) ==
                  SEAL_PRESENTATION_DARK);
        } else {
            CHECK(snapshot.presentation == SEAL_PRESENTATION_DARK);
        }
    }
    return true;
}

typedef bool (*test_function_t)(void);

typedef struct {
    const char *name;
    test_function_t function;
} test_case_t;

int main(void)
{
    static const test_case_t tests[] = {
        {"VER-002 normal journey and exact once",
         test_VER_002_normal_journey_and_exact_once},
        {"VER-003 timeout, single tap, and deadline",
         test_VER_003_timeout_single_tap_and_deadline},
        {"VER-003 interruption, requeue, and stale generation",
         test_VER_003_interruption_requeue_and_stale_generation},
        {"VER-003 gesture interval boundaries",
         test_VER_003_gesture_interval_boundaries},
        {"VER-009 fixed protocol and rejections",
         test_VER_009_fixed_protocol_and_rejections},
        {"VER-009 cloud admission and expiry",
         test_VER_009_cloud_admission_and_expiry},
        {"FSM pure reducer stale, invalid, and terminal",
         test_FSM_pure_reducer_stale_invalid_and_terminal},
        {"UI snapshot, fixed copy, sealed, and dark",
         test_UI_snapshot_fixed_copy_sealed_and_dark},
    };

    for (size_t index = 0; index < sizeof(tests) / sizeof(tests[0]); ++index) {
        printf("[ RUN      ] %s\n", tests[index].name);
        if (!tests[index].function()) {
            printf("[  FAILED  ] %s\n", tests[index].name);
            return 1;
        }
        printf("[       OK ] %s\n", tests[index].name);
    }
    printf("[  PASSED  ] %zu tests\n", sizeof(tests) / sizeof(tests[0]));
    return 0;
}

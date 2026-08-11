// SPDX-License-Identifier: Apache-2.0
#ifndef SEAL_DOMAIN_H
#define SEAL_DOMAIN_H

#include <stdbool.h>
#include <stdint.h>

// FSM-001: this is the complete milestone-one domain state vocabulary.
typedef enum {
    SEAL_STATE_DRAFT = 0,
    SEAL_STATE_READY,
    SEAL_STATE_OFFERED,
    SEAL_STATE_ACCEPTED,
    SEAL_STATE_DECLINED,
    SEAL_STATE_ABORTED,
    SEAL_STATE_FULFILLED,
    SEAL_STATE_EXPIRED,
    SEAL_STATE_COUNT
} seal_state_t;

// FSM-008: no event exists that produces EXPIRED in milestone one.
typedef enum {
    SEAL_DOMAIN_CANDIDATE_READY = 0,
    SEAL_DOMAIN_OFFER_DUE,
    SEAL_DOMAIN_DOUBLE_TAP,
    SEAL_DOMAIN_LOCAL_COMPLETE,
    SEAL_DOMAIN_OFFER_TIMEOUT,
    SEAL_DOMAIN_INTERRUPTION,
    SEAL_DOMAIN_REQUEUE,
    SEAL_DOMAIN_EVENT_COUNT
} seal_domain_event_kind_t;

typedef struct {
    seal_state_t state;
    uint32_t generation;
} seal_domain_model_t;

typedef struct {
    seal_domain_event_kind_t kind;
    uint32_t generation;
} seal_domain_event_t;

typedef struct {
    seal_domain_model_t model;
    bool changed;
} seal_domain_result_t;

seal_domain_model_t seal_domain_initial(void);
seal_domain_result_t seal_domain_reduce(seal_domain_model_t current,
                                        seal_domain_event_t event);
const char *seal_domain_state_name(seal_state_t state);

#endif

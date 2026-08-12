// SPDX-License-Identifier: Apache-2.0
#include "seal_domain.h"

#include <limits.h>

seal_domain_model_t seal_domain_initial(void)
{
    return (seal_domain_model_t){
        .state = SEAL_STATE_DRAFT,
        .generation = 1,
    };
}

seal_domain_result_t seal_domain_reduce(seal_domain_model_t current,
                                        seal_domain_event_t event)
{
    seal_domain_result_t result = {
        .model = current,
        .changed = false,
    };

    // FSM-009/TIM-008: a generation mismatch is always stale.
    if (event.generation != current.generation) {
        return result;
    }

    switch (event.kind) {
    case SEAL_DOMAIN_CANDIDATE_READY:
        if (current.state == SEAL_STATE_DRAFT) {
            result.model.state = SEAL_STATE_READY;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_OFFER_DUE:
        if (current.state == SEAL_STATE_READY) {
            result.model.state = SEAL_STATE_OFFERED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_DOUBLE_TAP:
        if (current.state == SEAL_STATE_OFFERED) {
            result.model.state = SEAL_STATE_ACCEPTED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_LOCAL_COMPLETE:
        if (current.state == SEAL_STATE_ACCEPTED) {
            result.model.state = SEAL_STATE_FULFILLED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_OFFER_TIMEOUT:
        if (current.state == SEAL_STATE_OFFERED) {
            result.model.state = SEAL_STATE_DECLINED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_INTERRUPTION:
        if (current.state == SEAL_STATE_OFFERED) {
            result.model.state = SEAL_STATE_ABORTED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_REQUEUE:
        if (current.state == SEAL_STATE_ABORTED &&
            current.generation < UINT32_MAX) {
            result.model.state = SEAL_STATE_READY;
            result.model.generation = current.generation + 1;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_CANDIDATE_EXPIRED:
        if (current.state == SEAL_STATE_READY ||
            current.state == SEAL_STATE_OFFERED) {
            result.model.state = SEAL_STATE_EXPIRED;
            result.changed = true;
        }
        break;
    case SEAL_DOMAIN_EVENT_COUNT:
        break;
    }

    return result;
}

const char *seal_domain_state_name(seal_state_t state)
{
    static const char *const names[SEAL_STATE_COUNT] = {
        "DRAFT",
        "READY",
        "OFFERED",
        "ACCEPTED",
        "DECLINED",
        "ABORTED",
        "FULFILLED",
        "EXPIRED",
    };

    return state < SEAL_STATE_COUNT ? names[state] : "INVALID";
}

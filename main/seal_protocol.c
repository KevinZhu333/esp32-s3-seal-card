// SPDX-License-Identifier: Apache-2.0
#include "seal_protocol.h"

#include <string.h>

static const char s_offer[] =
    "{\"type\":\"offer\",\"offer_id\":\"demo-1\",\"open_loops\":3}";
static const char s_accepted[] =
    "{\"type\":\"decision\",\"offer_id\":\"demo-1\",\"outcome\":\"accepted\"}";
static const char s_declined[] =
    "{\"type\":\"decision\",\"offer_id\":\"demo-1\",\"outcome\":\"declined\"}";

bool seal_protocol_admit_offer(seal_offer_admission_t *admission,
                               seal_protocol_frame_t frame)
{
    if (admission == NULL || admission->admitted || frame.data == NULL ||
        frame.opcode != SEAL_PROTOCOL_TEXT_OPCODE || !frame.final ||
        frame.payload_offset != 0 ||
        frame.payload_length > SEAL_PROTOCOL_MAX_FRAME_BYTES ||
        frame.data_length != frame.payload_length ||
        frame.data_length != sizeof(s_offer) - 1 ||
        memcmp(frame.data, s_offer, sizeof(s_offer) - 1) != 0) {
        return false;
    }

    admission->admitted = true;
    return true;
}

const char *seal_protocol_decision(seal_decision_t decision, size_t *length)
{
    if (length == NULL) {
        return NULL;
    }
    if (decision == SEAL_DECISION_ACCEPTED) {
        *length = sizeof(s_accepted) - 1;
        return s_accepted;
    }
    if (decision == SEAL_DECISION_DECLINED) {
        *length = sizeof(s_declined) - 1;
        return s_declined;
    }
    *length = 0;
    return NULL;
}

// SPDX-License-Identifier: Apache-2.0
#ifndef SEAL_PROTOCOL_H
#define SEAL_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SEAL_PROTOCOL_MAX_FRAME_BYTES 256U
#define SEAL_PROTOCOL_TEXT_OPCODE UINT8_C(1)

typedef struct {
    const uint8_t *data;
    size_t data_length;
    size_t payload_length;
    size_t payload_offset;
    uint8_t opcode;
    bool final;
} seal_protocol_frame_t;

typedef struct {
    bool admitted;
} seal_offer_admission_t;

typedef enum {
    SEAL_DECISION_ACCEPTED = 0,
    SEAL_DECISION_DECLINED,
    SEAL_DECISION_COUNT
} seal_decision_t;

bool seal_protocol_admit_offer(seal_offer_admission_t *admission,
                               seal_protocol_frame_t frame);
const char *seal_protocol_decision(seal_decision_t decision, size_t *length);

#endif

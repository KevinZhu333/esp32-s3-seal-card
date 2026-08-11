// SPDX-License-Identifier: Apache-2.0
#ifndef SEAL_RUNTIME_H
#define SEAL_RUNTIME_H

#include <stdbool.h>

// FSM-007/UI-007: an internal injection seam, deliberately not a UI control.
bool seal_runtime_inject_interruption(void);

#endif

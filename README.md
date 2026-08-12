# ESP32-S3 Seal Card

Standalone ESP-IDF firmware for a one-bit, ephemeral seal-card prototype on the
Waveshare ESP32-S3-Touch-AMOLED-1.75C.

The first milestone is deliberately offline and synthetic: after startup, one
card offers “3 open loops today” and accepts only a double-tap while visible.
It has no launcher, feed, history, networking, real task data, audio, or cloud
integration.

## Current status

**Partial / Unverified** — the offline firmware, host tests, ESP-IDF 6.0.2
build, normal board boot, visible success path, single-tap no-op, and timeout
path have been observed. Exact physical timing tolerances and gesture boundaries
remain uninstrumented.

Foundational demo rule: prefer deleting or reducing code over adding
abstractions or speculative flexibility. Keep only complexity required by the
current contract.

## Sources of truth

- [Product decisions](docs/idea.md)
- [Stable requirements](docs/spec.md)
- [Architecture and implementation truth](docs/design.md)
- [Official upstream pin and attribution](docs/upstream.md)
- [Manual three-role workflow](docs/workflow.md)
- [Current implementation result](docs/handoffs/implementation-result.md)

Firmware work begins only from Waveshare's official minimal ESP-IDF LVGL 9
example at the commit recorded in `docs/upstream.md`. This repository never
imports from or pushes to the separate `myProject3` application.

# ESP32-S3 Seal Card

Standalone ESP-IDF firmware for a one-bit, ephemeral seal-card prototype on the
Waveshare ESP32-S3-Touch-AMOLED-1.75C.

The first milestone is deliberately offline and synthetic: one card offers
“3 open loops today” and accepts only a double-tap while visible. Milestone
three is the approved next slice: a tiny new endpoint sends that same synthetic
offer over authenticated WSS and receives one accepted/declined result. The
demo still has no launcher, feed, history, real task data, audio, persistence,
or backend integration.

## Current status

- **M1:** Partial / Unverified — qualitative device behavior passed; exact
  physical timing and gesture boundaries remain uninstrumented.
- **M2:** Implemented / Unverified — terminal presentation passed physically;
  comparative input-power evidence was unavailable.
- **M3:** Implemented / Unverified — the endpoint, firmware transport, local
  tests, and integrated build exist; deployment and physical WSS remain
  required.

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

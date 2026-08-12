# Milestone-two electrical-dark decision record

**Authority:** approved by the user on 2026-08-12 and promoted into
`docs/spec.md`. This file preserves the proposal and approval record; the spec
is the active normative contract. Approval authorizes the orchestrator's bounded
manual implementation handoff, not orchestrator firmware work, flashing,
committing, pushing, or verification claims.

## Question and smallest hypothesis

Can the existing offline seal-card become measurably lower-power after its
terminal black presentation with one public managed-BSP call and no new power
framework?

The approved implementation hypothesis is:

1. Preserve the complete milestone-one journey and domain behavior.
2. Render terminal black as today.
3. From the existing UI-owned rendering path, call
   `bsp_display_backlight_off()` once per resolved run.
4. Remain dark until reset or power cycle.

Foundational `P-005` simplicity governs every choice: prefer deletion and
direct control flow, retain no machinery for a hypothetical fallback, and stop
if this one-call hypothesis is insufficient.

The BSP function sets CO5300 display brightness to zero with command `0x51`.
That is a candidate mechanism, not proof that the panel is off, asleep, or on a
disabled rail.

## Promoted normative requirements

These IDs are active in `docs/spec.md`; wording there controls if this record
ever becomes stale.

- **PWR-001:** Milestone two shall preserve the milestone-one card copy,
  states, transitions, gesture boundaries, offer and timeout timing, sealed
  confirmation, privacy boundary, and offline-only behavior.
- **PWR-002:** While the current state is unresolved, especially while
  `OFFERED`, firmware shall not request terminal display power reduction.
- **PWR-003:** After `FULFILLED` confirmation ends or `DECLINED` renders black,
  firmware shall request `bsp_display_backlight_off()` exactly once for the
  resolved run. Initial `DRAFT`/`READY` black and interruption/requeue black
  shall not trigger it.
- **PWR-004:** A failed brightness-off request shall leave the UI visually
  black, produce at most one non-private diagnostic, and shall not retry,
  restart, or alter the domain result.
- **PWR-005:** Terminal electrical dark shall have no application wake path.
  Touches do nothing; reset or power cycle begins a new run.
- **ARCH-007:** Display-output policy shall remain outside the pure domain
  reducer and shall be derived from the existing terminal state and dark
  presentation in the LVGL-owning UI path. No new domain state or event is
  authorized.
- **ARCH-008:** The implementation shall use only the existing managed BSP
  public API. It shall not import AXP2101 code, write PMU/charger registers,
  switch board rails, obtain private display handles, vendor or patch a BSP,
  replace display initialization, use panel `DISPOFF`, add a power task or
  manager, use LVGL adapter sleep, or enter MCU light/deep sleep.
- **VER-007:** “Electrical dark” may be reported only when external board-input
  measurement under the protocol below shows a repeatable material reduction
  from the milestone-one black-only baseline. Source inspection, a successful
  call, logs, black pixels, build success, or internal telemetry are not power
  evidence.
- **VER-008:** If the measurement gate is performed and fails, the milestone
  status shall be `Blocked`; implementation shall not add a second mechanism
  without a newly approved product decision.

## Promoted acceptance conditions

| ID | Condition |
| --- | --- |
| AC-M2-01 — preserved journey | Existing milestone-one host tests pass unchanged in behavioral meaning, the clean ESP-IDF 6.0.2 build passes with the pinned components, and inspection finds no product/FSM/timing expansion. |
| AC-M2-02 — bounded mechanism | The complete behavioral change is one terminal, UI-owned public-BSP brightness-off action using the existing render-change gate, plus one direct error report; no excluded mechanism or speculative layer exists. |
| AC-M2-03 — active offer | On the board, initial black, the offer, double-tap success, confirmation, timeout, and terminal black remain as previously observed; the full unresolved offer remains visible. |
| AC-M2-04 — electrical evidence | Using the same board, supply voltage, cable, instrument, ESP-IDF/component configuration, and settled sampling method, with firmware differing only by the reviewed M2 change, collect three 30-second M1 black-only samples and three 30-second M2 terminal-dark samples. Every M2 result must be lower than every M1 result by more than the instrument's stated uncertainty, and the M2 mean board-input power must be at least 5% lower than the M1 mean. Record raw values, units, instrument, setup, and arithmetic. |
| AC-M2-05 — honest result | If AC-M2-04 is unavailable, remain `Implemented / Unverified`; if it is performed and fails, report `Blocked`. Never relabel brightness zero as panel-off, sleep, or rail-off evidence. |

The measurement uses an external inline meter or bench supply. Firmware must not
gain PMU telemetry solely to verify this slice. Flashing both comparison builds
and any physical measurement require separate action-specific user approval.

## Explicit exclusions

- AXP2101 output, charger, IRQ, or battery-gauge configuration.
- Panel-handle extraction, `DISPOFF`, panel deinit/reinit, or custom BSP work.
- LVGL pause/auto-sleep, ESP-IDF power management, light sleep, deep sleep, and
  touch/button/IMU wake.
- Battery UI, charging policy, IMU, audio, networking, real task data, storage,
  authentication, OTA, launcher, feed, settings, or history.
- Any mechanism added merely because the one-call hypothesis might fail.

## Approval record

The user approved promotion of DEC-014–DEC-020, PWR-001–PWR-005,
ARCH-007–ARCH-008, VER-007–VER-008, and AC-M2-01–AC-M2-05 with the exact message
`APPROVE M2 ELECTRICAL-DARK CONTRACT PROMOTION`. The orchestrator may now
prepare the bounded Sol Extra High implementation prompt. Flashing, committing,
and pushing still require their own later approvals.
